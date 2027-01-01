/******************************************************************************
Circles filter plugin for Vapoursynth+ 32/64 bit version
Circles draws concentric circles with given origin coordinates and marks in bold specified diameter. 
 Thread agnostic (operates under multi thread mode)
 Author V.C.Mohan

 10 Sep 2021
Copyright (C) <2021>  <V.C.Mohan>

	This program is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, version 3 of the License.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	A copy of the GNU General Public License is at
	see <http://www.gnu.org/licenses/>.

	For details of how to contact author see <http://www.avisynth.nl/users/vcmohan/vcmohan.html>


********************************************************************************/

//#include "windows.h"
//#include <stdint.h>const finc* sp,
// #define _USE_MATH_DEFINES
//#include "math.h"
//#include "InterpolationPack.h"
//
//#include "VapourSynth4.h"
//

//-------------------------------------------------------------------------
typedef struct {
	VSNode* node;
	const VSVideoInfo* vi;

	// circles origin coordinates
	int origin_y;
	int origin_x;	
	int dots;	// dot density 1 for 16, 2 for 12, 3 for 8, 4 for 4.	
	float dim;	// imaged dimmed to this level
	int64_t fdia;	// circle with this diameter will be high lighted
	int cint;	// interval between circles
	int ddensity;	// pixel interval of dots of
	unsigned char col[16];		// color components for fill
	unsigned char bgr[3];
} CirclesData;




/*--------------------------------------------------
 * The following is the implementation
 * of the defined functions.
 --------------------------------------------------*/
 //Here is the acutal constructor code used

static void VS_CC circlesInit(const VSMap *in, VSMap* out, void** instanceData, VSNode* node, VSCore* core, const VSAPI* vsapi)
{
	CirclesData* d = (CirclesData*)*instanceData;
	// setVideoInfo removed in API v4

	int ht = d->vi->height;
	int wd = d->vi->width;
	const VSVideoFormat* fi = &d->vi->format;
	int nbytes = fi->bytesPerSample;
	int nbits = fi->bitsPerSample;
	
	d->ddensity = (5 - d->dots) * 16;
	//uint8_t bgr[] = { 0,0,0 };
	uint8_t  yuv[3];
	BGR8_YUV(yuv, d->bgr, 8);
	uint8_t* bgr = d->bgr;

	for (int k = 0; k < 3; k++)
	{
		if (nbytes == 1)
		{
			if (fi->colorFamily == cfRGB)
				d->col[k] = bgr[2 - k];
			else
				d->col[k] = yuv[k];
		}
		else if (nbytes == 2)
		{
			if (fi->colorFamily == cfRGB)
				*((uint16_t*)d->col + k) = (uint16_t)(bgr[2 - k] << (nbits - 8));
			else
				*((uint16_t*)d->col + k) = (uint16_t)(yuv[k] << (nbits - 8));
		}
		else // float
		{
			if (fi->colorFamily == cfRGB)
				*((float*)d->col + k) = (float)(bgr[2 - k] / 255.0f);
			else
			{
				if (k == 0)
					*((float*)d->col + k) = (float)((yuv[k] - 16) / 220.0f);
				else
					*((float*)d->col + k) = (float)((yuv[k] - 128) / 220.0f);
			}
		}

	}
}

//------------------------------------------------------------------------------------------------

static const VSFrame* VS_CC circlesGetFrame(int n, int activationReason, void *instanceData,
	void** frameData, VSFrameContext* frameCtx, VSCore* core, const VSAPI* vsapi)
{
	CirclesData* d = (CirclesData*)instanceData;

	if (activationReason == arInitial)
	{
		vsapi->requestFrameFilter(n, d->node, frameCtx);
	}
	else if (activationReason == arAllFramesReady)
	{
		const VSFrame* src = vsapi->getFrameFilter(n, d->node, frameCtx);
		VSFrame* dst;
		const VSVideoFormat* fi = &d->vi->format;
		int height = vsapi->getFrameHeight(src, 0);
		int width = vsapi->getFrameWidth(src, 0);
		int nbits = fi->bitsPerSample;
		int nbytes = fi->bytesPerSample;
		//will not process A plane
		int np = fi->numPlanes > 3 ? 3 : fi->numPlanes;
		
		int kb = 1;

			// get src on which dots will be overlain			
		dst = vsapi->copyFrame(src, core);
		

		for (int p = 0; p < np; p++)
		{

			const uint8_t* sp = vsapi->getReadPtr(src, p);
			uint8_t* dp = vsapi->getWritePtr(dst, p);
			int pitch = vsapi->getStride(src, p) / nbytes;
			int subW = p > 0 && fi->colorFamily == cfYUV ? fi->subSamplingW : 0;
			int subH = p > 0 && fi->colorFamily == cfYUV ? fi->subSamplingH : 0;
			
			if ( fi->colorFamily == cfRGB)
			{
					if (nbytes == 1)
						dimplaneRGB(dp,sp, pitch, width, height, d->dim);
					else if (nbytes == 2)
						dimplaneRGB((uint16_t*)dp, (uint16_t*)sp, pitch, width, height, d->dim);
					else if (nbytes == 4)
						dimplaneRGB((float*)dp, (float *)sp, pitch, width, height, d->dim);
			}
			else if (p == 0 && fi->colorFamily == cfYUV)
			{
				if (nbytes == 1)
				{
					uint8_t limit = 16;
					dimplaneYUV(dp, sp, pitch, width, height, d->dim, limit);
				}
				else if (nbytes == 2)
				{
					uint16_t limit = (uint16_t)(16 << (nbits - 8));
					dimplaneYUV((uint16_t*)dp, (uint16_t*)sp, pitch, width, height, d->dim, limit);
				}
				else if (nbytes == 4)
				{
					float limit = 0.0f;
					dimplaneYUV((float*)dp, (float*)sp, pitch, width, height, d->dim, limit);
				}
			}
			int64_t fdmax = VSMAX(VSMAX(std::abs((int64_t)d->origin_y - height), std::abs((int64_t)d->origin_y)),
				VSMAX(std::abs((int64_t)d->origin_x - width), std::abs((int64_t)d->origin_x)));
			// draw concentric circles
			for (int64_t fd = 0; fd <= fdmax; fd += d->cint)
			{
				int inc = fd == 0 ? 1 : 6 - d->dots;
				int64_t frad = fd == 0 ? d->fdia / 2 : fd;

				for (int alfa = 1; alfa < 90; alfa += inc)
				{
					double cosalfa = cos(alfa * M_PI / 180);
					double sinalfa = sin(alfa * M_PI / 180);

					int64_t x = (int64_t)(frad * cosalfa);
					int64_t y = (int64_t)(frad * sinalfa);

					for (int i = -1; i < 2; i += 2)
					{
						for (int j = -1; j < 2; j += 2)
						{
							int64_t w = d->origin_x + x * j;
							int64_t h = d->origin_y + y * i;
							if (w >= 0 && w < width && h >= 0 && h < height)
							{
								w >>= subW;
								h >>= subH;
								if (nbytes == 1)
									*(dp + h * pitch + w) = d->col[p];

								else if (nbytes == 2)
									*((uint16_t*)dp + h * pitch + w) = *((uint16_t*)d->col + p);
								else if (nbytes == 4)
									*((float*)dp + h * pitch + w) = *((float*)d->col + p);
							}
						}
					}
				}
			}			
				
		}
		vsapi->freeFrame(src);
		return dst;
	}
	return 0;
}

/***************************************************************/
static void VS_CC circlesFree(void* instanceData, VSCore* core, const VSAPI* vsapi)
{
	CirclesData* d = (CirclesData*)instanceData;
	vsapi->freeNode(d->node);
	
	free(d);
}

static void VS_CC circlesCreate(const VSMap* in, VSMap* out, void* userData,
	VSCore* core, const VSAPI* vsapi)
{
	CirclesData d{};
	CirclesData* data;
	int err;
	int temp;

	// Get a clip reference from the input arguments. This must be freed later.
	d.node = vsapi->mapGetNode(in, "clip", 0, 0);
	d.vi = vsapi->getVideoInfo(d.node);

	// In this first version we only want to handle 8bit integer formats. Note that
	// vi->format can be 0 if the input clip can change format midstream.
	if (!isConstantVideoFormat(d.vi) || d.vi->width == 0 || d.vi->height == 0
		|| (d.vi->format.colorFamily != cfYUV && d.vi->format.colorFamily != cfGray
			&& d.vi->format.colorFamily != cfRGB))
	{
		vsapi->mapSetError(out, "Circles: only RGB, Yuv or Gray color constant formats and const frame dimensions input supported");
		vsapi->freeNode(d.node);
		return;
	}
	

	if (d.vi->format.sampleType == stFloat && d.vi->format.bitsPerSample == 16)
	{
		vsapi->mapSetError(out, "Circles: half float input not allowed.");
		vsapi->freeNode(d.node);
		return;
	}

	// If a property read fails for some reason (index out of bounds/wrong type)
	// then err will have flags set to indicate why and 0 will be returned. This
	// can be very useful to know when having optional arguments. Since we have
	// strict checking because of what we wrote in the argument string, the only
	// reason this could fail is when the value wasn't set by the user.
	// And when it's not set we want it to default to enabled.	
	
	d.origin_x = int64ToIntS(vsapi->mapGetInt(in, "xo", 0, &err));
	if (err)
		d.origin_x = d.vi->width / 2;

	d.origin_y = int64ToIntS(vsapi->mapGetInt(in, "yo", 0, &err));
	if (err)
		d.origin_y = d.vi->height / 2;

	d.fdia = (int64_t)int64ToIntS(vsapi->mapGetInt(in, "frad", 0, &err)) * 2;
	if (err)
		d.fdia = (int64_t)VSMIN(d.vi->width, d.vi->height) * 2;

	else if (d.fdia < 128 )
	{
		vsapi->mapSetError(out, "Circles: frad must be at least 64  ");
		vsapi->freeNode(d.node);
		return;
	}
	if ( (d.origin_x + d.fdia < 0 || d.origin_x - d.fdia > d.vi->width) 
		|| (d.origin_y + d.fdia < 0 || d.origin_y - d.fdia > d.vi->height))
	{
		vsapi->mapSetError(out, "Circles: fdia and origin takes the fisheye image outside frame  ");
			vsapi->freeNode(d.node);
			return;
	}
	d.cint = int64ToIntS(vsapi->mapGetInt(in, "cint", 0, &err));
	if (err)
		d.cint = 50;

	else if (d.cint < 10 || d.cint > VSMAX(d.vi->width, d.vi->height) / 2 )
	{
		vsapi->mapSetError(out, "Circles: cint must be at least 10 and not more than half of max dimension of frame");
		vsapi->freeNode(d.node);
		return;
	}
	
	d.dots = int64ToIntS(vsapi->mapGetInt(in, "dots", 0, &err));
	if (err)
		d.dots = 2;
	else if (d.dots < 1 || d.dots > 4)
	{
		vsapi->mapSetError(out, "Circles: dots must be 1 to 4 only ");
		vsapi->freeNode(d.node);
		return;
	}

	d.dim = (float)(1.0 - vsapi->mapGetFloat(in, "dim", 0, &err));
	if (err)
		d.dim = 0.25f;
	if (!std::isfinite(d.dim) || d.dim < 0.0f || d.dim > 1.0f)
	{
		vsapi->mapSetError(out, "Circles: dim must be from 0 to 1.0 only ");
		vsapi->freeNode(d.node);
		return;
	}
	for (int i = 0; i < 3; i++)
	{
		temp = int64ToIntS(vsapi->mapGetInt(in, "rgb", i, &err));
		if (err)
			d.bgr[2 - i] = (uint8_t)255;
		else if (temp < 0 || temp > 255)
		{
			vsapi->mapSetError(out, "Circles: rgb array values must be from 0 to 255 only ");
			vsapi->freeNode(d.node);
			return;
		}
		else d.bgr[2 - i] = (uint8_t)temp;
	}
	
	// I usually keep the filter data struct on the stack and don't allocate it
// until all the input validation is done.
	data = vcm_alloc_filter_data(d, out, vsapi, {d.node});
	if (!data) return;

	{ void *_vcm_inst = data; circlesInit(in, out, &_vcm_inst, nullptr, core, vsapi); if (vsapi->mapGetError(out)) return; }
	{ VSFilterDependency deps[] = { { data->node, rpGeneral } }; vsapi->createVideoFilter(out, "Circles", data->vi, circlesGetFrame, circlesFree, fmParallel, deps, 1, data, core); }

}

// registerFunc("Circles", "clip:clip;xo:int:opt;yo:int:opt;fdia:int:opt;cint:int:opt;dots:int:opt;rgb:int[]:opt;dim:float:opt;", circlesCreate, 0, plugin);


