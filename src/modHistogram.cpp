/*********************************************************************************************
HistogramAdjust filter plugin for vapoursynth by V.C.Mohan

	Full frame  or windowed equalization or matching Histograms.

	For matching either a table or a frame of a clip can be used.

	YUV  and Gray scale formats only are accepted as input.

	Thread safe.

	22 jun 2015 20 Aug 2020
	 Copyright (C) <2005-2020>  <V.C.Mohan>

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, version 3 of the License.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    A copy of the GNU General Public License is at
    http://www.gnu.org/licenses/.
	
 Author V.C.Mohan

 
*************************************************************************************************/ 
/*
#include <stdlib.h>
#include "vapoursynth.h"
#include "VSHelper4.h"
#include "HistogramAdjustHelper.cpp"
*/
typedef struct {
				VSNode *node[2];
				const VSVideoInfo *vi[2];
				int type;			// 1. equalize,2. match clip, 3 match %age table 4. match cummulative table
				int table[40];				// histogram values from this table  to be used for matching
				int nentries;
				int mf;				// frame number of example clip to be used for matching Histogram
				bool window;		// is windowed equalization required? true yes
		
				int limit;			// in windowed processing max %age increase allowed
		
				float *histbuf, *matchbuf;			// buffers to get frame, local and matching clip  histograms;
				float *lbuf, *cbuf;				// buffer for lookup table to match histograms

				

}HistogramAdjustData;

//-------------------------------------------------------------------------------------------------

static void VS_CC histogramadjustInit(const VSMap *in, VSMap *out, void **instanceData, VSNode *node, VSCore *core, const VSAPI *vsapi)
{
    HistogramAdjustData *d = (HistogramAdjustData *)*instanceData;
    // setVideoInfo removed in API v4

	int nb = d->vi[0]->format.bitsPerSample;
	int maxvalue = nb <= 12 ? 1 << nb : 4096;	// corresponds to 12 bit depth

	d->matchbuf = NULL;

	if ( d->type != 1)
		// not equalization
		d->matchbuf = vs_aligned_malloc <float>(sizeof( float) * maxvalue , 32);

	if (d->matchbuf == NULL && d->type != 1)
	{
		vsapi->mapSetError(out, "HistogramAdjust: memory allocation failed");
		return;
	}

	if (d->type == 2)	// matching with given frame of a clip
	{		
					// so get the frame of that clip		
		const VSFrame *matchf = vsapi->getFrame(d->mf, d->node[1], NULL, 0);

		if (matchf == NULL)
		{
			vsapi->mapSetError(out, "HistogramAdjust: could not get matching frame");
			return;
		}

        // The reason we query this on a per frame basis is because we want our filter
        // to accept clips with varying dimensions. If we reject such content using d->vi
        // would be better.
        const VSVideoFormat *matchfi = &d->vi[1]->format;
        int mht = vsapi->getFrameHeight(matchf, 0);
        int mwd = vsapi->getFrameWidth(matchf, 0);
		const uint8_t *mfp = vsapi->getReadPtr(matchf, 0);
        int m_stride = vsapi->getStride(matchf, 0);
		int pitch = m_stride / matchfi->bytesPerSample;
		int matchBins = matchfi->bitsPerSample <= 12 ? 1 << matchfi->bitsPerSample : 4096;
		float *referenceHist = vs_aligned_malloc<float>(sizeof(float) * matchBins, 32);
		if (!referenceHist)
		{
			vsapi->freeFrame(matchf);
			vsapi->mapSetError(out, "Hist: matching histogram allocation failed");
			return;
		}
            
		if (matchfi->sampleType == stInteger)
		{
			int mb = matchfi->bitsPerSample; 		

			if ( mb == 8)
			{
					// get its histogram
				getHistFromWindow8(mfp, pitch, mb,  mwd, mht, referenceHist);
			}

			else 
			{
				const uint16_t * mp = (const uint16_t *) mfp;				

				getHistFromWindow16( mp, pitch , mb, mwd, mht, referenceHist);
			}			
			
		}

		else		// floating format. limit bins to 4096
		{
			const float * mp = (const float *) mfp;
			
			getHistFromWindowf( mp, pitch , 12, mwd, mht, referenceHist);
		}

		sigmaHist(referenceHist, referenceHist, matchBins);
		// Sample the reference CDF at the source histogram's normalized levels.
		for (int bin = 0; bin < maxvalue; bin++)
		{
			float position = bin * (float)(matchBins - 1) / (maxvalue - 1);
			int lower = (int)position;
			int upper = VSMIN(lower + 1, matchBins - 1);
			d->matchbuf[bin] = referenceHist[lower]
				+ (referenceHist[upper] - referenceHist[lower]) * (position - lower);
		}
		vs_aligned_free(referenceHist);

		vsapi->freeFrame( matchf);			
	}
	else if (d->type == 3)		 
	{
		// construct histogram from table of luma and population %ages
		getHistFromTable(d->table, d->nentries, maxvalue, d->matchbuf);
		// progrssive sum. 
		sigmaHist(d->matchbuf, d->matchbuf, maxvalue);
	}
	else if (d->type == 4)
	{
		// construct histogram from table of luma and cummulative population %ages
		int count = getHistCummTable(d->table, d->nentries, maxvalue, d->matchbuf);

		if (count != maxvalue)
		{
			vsapi->mapSetError(out, "Hist: cumulative table must have positive population");
			return;
		}
		
	}
}

//-------------------------------------------------------------------------------------

static void VS_CC histogramadjustFree(void *instanceData, VSCore *core, const VSAPI *vsapi)
{
    HistogramAdjustData *d = (HistogramAdjustData *)instanceData;
    vsapi->freeNode(d->node[0]);
	if (d->node[1] != NULL)
		vsapi->freeNode(d->node[1]);
	if (d->matchbuf != NULL)
		vs_aligned_free (d->matchbuf);

    free(d);
}
//-------------------------------------------------------------------------------------

 // This is the main function that gets called when a frame should be produced-> It will in most cases get
// called several times to produce one frame. This state is being kept track of by the value of
// activationReason. The first call to produce a certain frame n is always arInitial. In this state
// you should request all input frames you need-> Always do it i ascending order to play nice with the
// upstream filters.
// Once all frames are ready the the filter will be called with arAllFramesReady. It is now time to
// do the actual processing.
static const VSFrame *VS_CC histogramadjustGetFrame
				(int n, int activationReason, void *instanceData, 
				void **frameData, VSFrameContext *frameCtx, 
				VSCore *core, const VSAPI *vsapi)
{
    HistogramAdjustData *d = (HistogramAdjustData *)instanceData;

    if (activationReason == arInitial) 
	{
        // Request the source frame on the first call
        vsapi->requestFrameFilter(n, d->node[0], frameCtx);
    }
	else if (activationReason == arAllFramesReady) 
	{
        const VSFrame *src = vsapi->getFrameFilter(n, d->node[0], frameCtx);
       
        const VSVideoFormat *fi = &d->vi[0]->format;

		int nbits = fi->bitsPerSample;
		
        VSFrame *dst = vsapi->newVideoFrame(fi, d->vi[0]->width, d->vi[0]->height, src, core);
		int fwidth;	// number of samples to get. Will be multiplied number of bytes per sample by NewVideoFrame
		if(fi->sampleType== stInteger)
		{
			fwidth = nbits > 12 ? 4096 : 1 << nbits;
			
		}
		else
			fwidth  = 4096;	// floating point
		
		float *histbuf = vs_aligned_malloc<float>(sizeof(float) * fwidth, 32);

		if (histbuf == NULL)
		{
			vsapi->freeFrame(src);
			vsapi->freeFrame(dst);
			vsapi->setFilterError("Hist: memory allocation failed", frameCtx);
			return NULL;
		}

		for(int plane = 0; plane < fi->numPlanes; plane ++)
		{
			const uint8_t *srcp = vsapi->getReadPtr(src, plane);
			int src_stride = vsapi->getStride(src, plane);
			uint8_t *dstp = vsapi->getWritePtr(dst, plane);
			int bht = vsapi->getFrameHeight(src, plane);            
			int bwd = vsapi->getFrameWidth(src, plane);
			int samplesize = fi->bytesPerSample; 
			int pitch = src_stride / samplesize;
			if (plane > 0  && fi->colorFamily == cfYUV)
			{
				vs_bitblt(dstp, src_stride, srcp, src_stride, bwd * samplesize, bht);

				continue;
			}
	
			bool windowed = false;
				// check whether frame dimensions are adequate for windowed processing
			if (d->window == 1 && bht >= 200 && bwd >= 200	)
			{			
				windowed = true;
			}
		
				// processing frame
			if( ! windowed)
			{
					// full frame processing
				if (fi->sampleType == stInteger)
				{
					int nb = fi->bitsPerSample;

					int maxval = fwidth;

					if(nb == 8)
					{
						const uint8_t * sp = (const uint8_t *)srcp;
						uint8_t * dp = (uint8_t *)dstp;				

						getHistFromWindow8( sp, pitch, nb,  bwd , bht , histbuf);

						sigmaHist(histbuf, histbuf, maxval);

						if (d->type == 1)
						{

							fillAdjustedValues8(sp , dp , pitch, bwd, bht, nb, histbuf,  d->limit );
						}
						else
							fillMatchedValues8(sp , dp , pitch , bwd, bht, nb, histbuf, d->matchbuf,  d->limit );

					}

					else
					{
						const uint16_t * sp =  (const uint16_t *)srcp;
						uint16_t * dp = (uint16_t *)dstp;					
					
						getHistFromWindow16(  sp, pitch , nb,  bwd , bht , histbuf);
					
						sigmaHist(histbuf, histbuf, maxval);

						if( d-> type == 1)
						{

							fillAdjustedValues16(sp , dp , pitch , bwd, bht, nb, histbuf,  d->limit );
						}
						else

							fillMatchedValues16(sp , dp , pitch , bwd, bht, nb, histbuf,  d->matchbuf,  d->limit );

					}
				}

				else	// floating point
				{
					int nb = 12;	// limit to 4096 values
				
					const float * sp = (const float *)srcp;
					float * dp = (float *) dstp;				

					getHistFromWindowf( sp, pitch , nb,  bwd , bht , histbuf);

					sigmaHist(histbuf, histbuf, 4096);

					if (d->type == 1)
					{

						fillAdjustedValuesf(sp , dp , pitch , bwd, bht, nb, histbuf,  d->limit );
					}

					else

						fillMatchedValuesf(sp , dp , pitch , bwd, bht, nb, histbuf, d->matchbuf,  d->limit );
				}
			}

			else //if (windowed)
			{
				int nb = fi->bitsPerSample;
					// window dimensions
				int wside =  nb > 10? 128 : 64;	// 128 x 128 or  64 x 64 ensure sufficient statistics
				int innerw = wside / 4;
				int margin = (wside - innerw) / 2;
				// Partition the output into disjoint tiles. Clamp each tile's
				// surrounding histogram window to the input frame.
				for (int w = 0; w < bwd; w += innerw)
				{
					for (int h = 0; h < bht; h += innerw)
					{
						int wd = VSMIN(innerw, bwd - w);
						int ht = VSMIN(innerw, bht - h);
						int offset = h * pitch + w;
						int windowX = VSMAX(0, VSMIN(w - margin, bwd - wside));
						int windowY = VSMAX(0, VSMIN(h - margin, bht - wside));
						int windowOffset = windowY * pitch + windowX;

						if (fi->sampleType == stInteger)
						{
							int nb = fi->bitsPerSample;				

							if(fi->bitsPerSample == 8)						
							{
								const uint8_t *sp = (const uint8_t *) srcp; 
								uint8_t *dp = (uint8_t *) dstp;

								getHistFromWindow8(sp + windowOffset, pitch, nb, wside, wside, histbuf);

								sigmaHist( histbuf, histbuf, 1 << nb );

								if (d->type == 1)
									fillAdjustedValues8(sp + offset, dp + offset, pitch, wd, ht, nb, histbuf, d->limit);
								else
									fillMatchedValues8(sp + offset, dp + offset, pitch, wd, ht, nb, histbuf, d->matchbuf, d->limit);

							}

							else
							{
								// 10 or 12 or 16 bit depth samples
								const uint16_t * sp = (const uint16_t *) srcp;
								uint16_t * dp = (uint16_t *) dstp;
								int nmax = nb <= 12 ? 1 << nb : 4096;
								getHistFromWindow16(sp + windowOffset, pitch, nb, wside, wside, histbuf);

								sigmaHist( histbuf, histbuf, nmax );
							
								if (d->type == 1)
									fillAdjustedValues16(sp + offset, dp + offset, pitch, wd, ht, nb, histbuf, d->limit);
								else
									fillMatchedValues16(sp + offset, dp + offset, pitch, wd, ht, nb, histbuf, d->matchbuf, d->limit);

							}
						}

						else
						{// floating point

							const float * sp = (const float *) srcp;
							float * dp = (float *) dstp;
							int nb = 12;

							getHistFromWindowf(sp + windowOffset, pitch, nb, wside, wside, histbuf);

							sigmaHist( histbuf, histbuf, 1 << nb );

							if (d->type == 1)
								fillAdjustedValuesf(sp + offset, dp + offset, pitch, wd, ht, nb, histbuf, d->limit);
							else
								fillMatchedValuesf(sp + offset, dp + offset, pitch, wd, ht, nb, histbuf, d->matchbuf, d->limit);
						}

					}	//for  int h

				}	// for int w
			}	// window

		}
	
		vsapi->freeFrame (src);	
		vs_aligned_free(histbuf);
		return dst;	
	}	// get frame

	return 0;
}


// Calls the constructor with the arguments provied->
// This function is responsible for validating arguments and creating a new filter
static void VS_CC histogramadjustCreate(const VSMap *in, 
					VSMap *out, void *userData, VSCore *core,
					const VSAPI *vsapi) 
{

    HistogramAdjustData d{};
    HistogramAdjustData *data;
//  VSNode *cref;
    int err;
	int temp;


    // Get a clip reference from the input arguments. This must be freed later.
    d.node[0] = vsapi->mapGetNode(in, "clip", 0, 0);
    d.vi[0] = vsapi->getVideoInfo(d.node[0]);
	d.node[1] = NULL;
    // In this first version we only want to handle 8 bit integer formats. Note that
    // vi->format can be 0 if the input clip can change format midstream.
    //if (!isConstantVideoFormat(d->vi) || d->vi->format.sampleType != stInteger || d->vi->format.bitsPerSample != 8) {
    //    vsapi->mapSetError(out, "HistogramAdjust: only constant format 8 bit integer input supported");
    //    vsapi->freeNode(d->node);
    //    return;

	if (!isConstantVideoFormat(d.vi[0]) )
	{
		vsapi->mapSetError(out,"hist accepts const  format clip only");
		vsapi->freeNode(d.node[0]);
		return;
    }

	if(  d.vi[0]->format.colorFamily != cfYUV && d.vi[0]->format.colorFamily != cfGray)
	{
		vsapi->mapSetError(out,"hist accepts YUV and Gray formats only");
		vsapi->freeNode(d.node[0]);
		return;
    }
	if (d.vi[0]->format.sampleType == stFloat && d.vi[0]->format.bitsPerSample != 32)
	{
		vsapi->mapSetError(out, "Hist: floating-point input must use 32-bit samples");
		vsapi->freeNode(d.node[0]);
		return;
	}

    // If a property read fails for some reason (index out of bounds/wrong type)
    // then err will have flags set to indicate why and 0 will be returned-> This
    // can be very useful to know when having optional arguments. Since we have
    // strict checking because of what we wrote in the argument string the only reason
    // this could fail is when the value wasn't set by the user.
    // And when it's not set we want it to default to enabled->
    d.type = int64ToIntS(vsapi->mapGetInt(in, "type",0, &err));
	if(err)
		d.type = 1;
	if(d.type < 1 || d.type > 4)
	{
		// 1 =  equalisation, 2 = match using table values 3 = match using a specified frame of matching clip
        vsapi->mapSetError(out, "hist: type can have value of 1 for equalization, 2 match with frame of mclip, 3.match table of luma and population %ages or 4 match with table of luma and cummulative population %ages.y");
        vsapi->freeNode(d.node[0]);
        return;
    }

	if (d.type == 3 || d.type == 4)
	{
		

		int m = vsapi->mapNumElements(in, "table");

		if ( m < 4 || (m & 1) != 0 || m > 40 )
		{
			vsapi->mapSetError(out,"hist atleast 2 and not more than 20 pairs   of table values for matching to be specified");
			vsapi->freeNode(d.node[0]);
			
			return;
		}

		for(int i = 0; i < m; i ++)
			d.table[i] = int64ToIntS(vsapi->mapGetInt(in, "table", i, 0));

		int population = 0;
		for( int i = 0, j = -1, k = 0; i < m; i += 2)
		{
			// check pairs of values
			if (d.type == 3)
			{
				if (d.table[i] <= j || d.table[i] > 100 || d.table[i + 1] < 0 || d.table[i + 1] > 100)
				{
					vsapi->mapSetError(out, "hist first member values of  pairs must be in ascending order and not more than 100. the second value of pair must be between 0 and 100");
					vsapi->freeNode(d.node[0]);
					return;
				}
			}

			else if (d.type == 4)
			{
				
				if (d.table[i] <= j || d.table[i] > 100 || d.table[i + 1] < k || d.table[i + 1] > 100)
				{
					vsapi->mapSetError(out, "hist  luma and cummulative populatio values of  pairs. Both must be in ascending order 0 to 100.");
					vsapi->freeNode(d.node[0]);
					return;
				}
				
			}

			j = d.table[i];
			k = d.table[i + 1];
			population += d.table[i + 1];
		}
		if (d.type == 3 && population == 0)
		{
			vsapi->mapSetError(out, "Hist: population table must contain a positive population");
			vsapi->freeNode(d.node[0]);
			return;
		}

		d.nentries = m;

	}	

	else if(d.type == 2)
	{		
		 d.node[1] = vsapi->mapGetNode(in, "clipm", 0, &err);
		
		 if (err)
		 {
			d.node[1] = vsapi->addNodeRef(d.node[0]);	// default use first clip only
			
		 }

		 d.vi[1] =  vsapi->getVideoInfo(d.node[1]);

		 if (!isConstantVideoFormat(d.vi[1]) )
		{
			vsapi->mapSetError(out,"hist accepts for matching const YUV  format clipm only");
			
			vsapi->freeNode(d.node[0]);
			vsapi->freeNode(d.node[1]);
			return;
		}	
		
		if(d.vi[1]->format.colorFamily != cfYUV)
		{
			vsapi->mapSetError(out,"hist accepts for matching clipm YUV  formats only. ");			
			vsapi->freeNode(d.node[0]);
			vsapi->freeNode(d.node[1]);
			return;
		}
		if (d.vi[1]->format.sampleType == stFloat && d.vi[1]->format.bitsPerSample != 32)
		{
			vsapi->mapSetError(out, "Hist: floating-point matching clip must use 32-bit samples");
			vsapi->freeNode(d.node[0]);
			vsapi->freeNode(d.node[1]);
			return;
		}
		
		// Registered argument name is "mf" (see registerFunction in vcm.cpp);
		// the old "fm" lookup always failed, silently ignoring the user's value.
		d.mf = int64ToIntS(vsapi->mapGetInt(in, "mf", 0, &err));
		
		if (err)
			d.mf = 0;

		if( d.mf < 0 || d.mf >= d.vi[1]->numFrames )
		{
			vsapi->mapSetError(out,"hist clip for matching have fewer frames than Frame number specified");
			
			vsapi->freeNode(d.node[0]);
			vsapi->freeNode(d.node[1]);
			return;
		}
	}
	temp = int64ToIntS(vsapi->mapGetInt(in, "window", 0, &err));

	if (err)

		d.window = false;	// default use full frame

	else if(temp < 0 || temp > 1)
	{
		vsapi->mapSetError(out,"hist window can have a value of 0 or 1 only ");
		
		vsapi->freeNode(d.node[0]);
		if (d.node[1] != NULL)
			vsapi->freeNode(d.node[1]);
		
		return;
	}
	if (temp == 0)
		d.window = false;
	else
		d.window = true;

		
	d.limit = int64ToIntS(vsapi->mapGetInt(in, "limit", 0, &err));

	if (err)
	
		d.limit  = 0;	// default 100% adjust fully

	
	if (d.limit < 0 || d.limit > 99 ) 
	{
        vsapi->mapSetError(out, "hist: limit a %age value  can be an integer from 0 to 99 only");
        
		vsapi->freeNode(d.node[0]);
		if (d.node[1] != NULL)
			vsapi->freeNode(d.node[1]);
        return;
    }

    // I usually keep the filter data struct on the stack and don't allocate it

    // until all the input validation is done.

  data = vcm_alloc_filter_data(d, out, vsapi, {d.node[0], d.node[1]});
  if (!data) return;

  

    // Create a new filter and returns a reference to it. Always pass on the in and out
    // arguments or unexpected things may happen. The name should be something that's
    // easy to connect to the filter, like its function name.
    // The three function pointers handle initialization, frame processing and filter destruction.
    // The filtermode is very important to get right as it controls how threading of the filter
    // is handled-> In general you should only use fmParallel whenever possible. This is if you
    // need to modify no shared data at all when the filter is running.
    // For more complicated filters fmParallelRequests is usually easier to achieve as an
    // be prefetched in parallel but the actual processing is serialized->
    // The others can be considered special cases where fmSerial is useful to source filters and
    // fmUnordered is useful when a filter's state may change even when deciding which frames to
    // prefetch (such as a cache filter).
    // If you filter is really fast (such as a filter that only resorts frames) you should set the
    // nfNoCache flag to make the caching work smoother.
    { void *_vcm_inst = data; histogramadjustInit(in, out, &_vcm_inst, nullptr, core, vsapi); if (vsapi->mapGetError(out)) { vsapi->freeNode(data->node[0]); if (data->node[1] != NULL) vsapi->freeNode(data->node[1]); if (data->matchbuf != NULL) vs_aligned_free(data->matchbuf); free(data); return; } }
    { VSFilterDependency deps[] = { { data->node[0], rpGeneral }, { data->node[1], rpGeneral } }; vsapi->createVideoFilter(out, "HistogramAdjust", data->vi[0], histogramadjustGetFrame, histogramadjustFree, fmParallel, deps, data->node[1] ? 2 : 1, data, core); }
   // return;


}

// This is the entry point that is called when a plugin is loaded-> You are only supposed
// to call the two provided functions here.
// configFunc sets the id, namespace, and long name of the plugin (the last 3 arguments
// never need to be changed for a normal plugin).
//
// id: Needs to be a "reverse" url and unique among all plugins.
//   It is inspired by how android packages identify themselves.
//   If you don't own a domain then make one up that's related
//   to the plugin name.
//
// namespace: Should only use [a-z_] and not be too long.
//
// full name: Any name that describes the plugin nicely.
//
// registerFunc is called once for each function you want to register. Function names
// should be PascalCase. The argument string has this format:
// name:type; or name:type:flag1:flag2....;
// All argument name should be lowercase and only use [a-z_].
// The valid types are int,float,data,clip,frame,func. [] can be appended to allow arrays
// of type to be passed (numbers:int[])
// The available flags are opt, to make an argument optional, empty, which controls whether
// or not empty arrays are accepted and link which will not be explained here.
/*
VS_EXTERNAL_API(void) VapourSynthPluginInit(VSConfigPlugin configFunc, VSRegisterFunction registerFunc, VSPlugin *plugin)
{
    configFunc("vc.mohan.histo", "cmv", "VapourSynth Histogram Adjuster", VAPOURSYNTH_API_VERSION, 1, plugin);
    registerFunc("hist", "clip:clip;clipm:clip:opt;type:int:opt;table:int[]:opt;mf:int:opt;window:int:opt;limit:int:opt", histogramadjustCreate, 0, plugin);
}
*/
