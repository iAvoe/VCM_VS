//---------------------------------------------------------------------
#ifndef HISTOGRAMADJUSTHELPER_CPP_V_C_MOHAN
#define HISTOGRAMADJUSTHELPER_CPP_V_C_MOHAN
// declarations
void getHistFromTable (const int* tbl,const int npoints, int nv, float * buf);
int  getHistCummTable(int* tbl, int npoints, int nv, float * buf);
void sigmaHist(float *buf, float  *buf2, int nval);
template <typename finc>
finc clamper(float val, finc min, finc max);


// as some values are bits per sample dependant could not use template
void getHistFromWindow8 ( const uint8_t * fp,int fpitch, 
				int nb, int wd, int ht, float * buf);

void getHistFromWindow16 ( const uint16_t * fp,int fpitch, 
				int nb, int wd, int ht, float * buf);

void getHistFromWindowf ( const float * fp,int fpitch, 
				int nb, int wd, int ht, float * buf);
//-----------------------------------------------------------------
void fillAdjustedValues8(const uint8_t * sp, uint8_t * dp, int pitch,
						int wd, int ht, int nb, float * buf, int limit );

void fillAdjustedValues16(const uint16_t * sp, uint16_t * dp, int pitch,
						int wd, int ht, int nb, float * buf, int limit );

void fillAdjustedValuesf(const float * sp, float * dp, int pitch,
						int wd, int ht, int nb, float * buf, int limit );
void fillMatchedValues8(const uint8_t * sp, uint8_t * dp, int pitch,
						int wd, int ht, int nb, float * hbuf,float * mbuf, int limit );
void fillMatchedValues16(const uint16_t * sp, uint16_t * dp, int pitch,
						int wd, int ht, int nb, float * hbuf,float * mbuf, int limit );
void fillMatchedValuesf(const float * sp, float * dp, int pitch,
						int wd, int ht, int nb, float * hbuf,float * mbuf, int limit );
int getMatchedValue( const float * mbuf, float val, int max);

template <typename finc>
finc clamper( float val, finc min, finc max);
	
/***************************************************************/
//------------------------------------------------------------------------------
int  getHistCummTable(int* tbl, int npoints, int nv, float * buf)
{
	int right = 0;
	for (int bin = 0; bin < nv; bin++)
	{
		float level = bin * 100.0f / (nv - 1);
		while (right < npoints && tbl[right] < level)
			right += 2;

		float level0 = right == 0 ? 0.0f : (float)tbl[right - 2];
		float cpop0 = right == 0 ? 0.0f : tbl[right - 1] * 0.01f;
		float level1 = right == npoints ? 100.0f : (float)tbl[right];
		float cpop1 = right == npoints ? 1.0f : tbl[right + 1] * 0.01f;
		buf[bin] = level0 == level1 ? cpop1
			: cpop0 + (level - level0) * (cpop1 - cpop0) / (level1 - level0);
	}
	float total = buf[nv - 1];
	if (total <= 0.0f)
		return 0;
	for (int bin = 0; bin < nv; bin++)
		buf[bin] /= total;
	return nv;
}

//..............................................................................

void getHistFromWindow8 ( const uint8_t * fp,int fpitch, 
				int nb, int wd, int ht, float * buf)
{
		// populates buf with a normalized histogram. 
	
		// normalized increment for each count
	float norminc = 1.0f / ((float)wd * ht);
		// zero out buffer
	for(int h = 0; h < 1 << nb; h ++)
		
			buf[h] = 0;		
	
		// populate with count * norminc for each intensity value
	for(int h = 0; h < ht; h ++)
	{
		for(int w = 0; w < wd; w ++)
		{

			buf[ fp[ w] ] += norminc;
		}

		fp += fpitch;
	}
		

}
//....................................................................
void getHistFromWindow16 ( const uint16_t * fp, int fpitch, 
						int nb, int wd, int ht, float * buf)
{
		// populates buf with a normalized histogram.
	// normalized increment for each count
	float norminc = 1.0f / ((float)wd * ht);
	int shift =  nb - 12;
	if( nb <= 12)
	{		
		// zero out buffer
		for(int n = 0; n < 1 << nb; n ++)
		
			buf[n] = 0;	
	
		// populate with count * norminc for each intensity value
		for(int h = 0; h < ht; h ++)
		{
			for(int w = 0; w < wd; w ++)
			{

				buf[ fp[ w]  ] += norminc;
			}

			fp += fpitch;
		}
	}
	else
	{		
		// zero out buffer
		for(int n = 0; n < 4096; n ++)
		
			buf[n] = 0;	
	
		// populate with count * norminc for each intensity value
		for(int h = 0; h < ht; h ++)
		{
			for(int w = 0; w < wd; w ++)
			{

				buf[ fp[ w] >> shift] += norminc;
			}

			fp += fpitch;
		}
	}

}
//..............................................................................
static inline int histogramFloatIndex(float value, int lastBin)
{
	if (!(value > 0.0f))
		return 0;
	if (value >= 1.0f)
		return lastBin;
	return (int)(value * lastBin);
}

void getHistFromWindowf ( const float * fp, int fpitch, 
				int nb, int wd, int ht, float * buf)
{
		// populates buf with a normalized histogram. 
	int max = (1 << nb) - 1;
		// normalized increment for each count
	float norminc = 1.0f / ((float)wd * ht);
		// zero out buffer
	for(int h = 0; h < (1 << nb); h ++)
		
			buf[h] = 0.0f;
		
//	int index;;
		// populate with count * norminc for each intensity value
	for(int h = 0; h < ht; h ++)
	{
		for(int w = 0; w < wd; w ++)
		{
		//	index = fp[ w] * max;	// as Y values are 0 to 1.0, we should get 0 to 4096
		
			buf[histogramFloatIndex(fp[w], max)] += norminc;
		}

		fp += fpitch;
	}		

}

//-------------------------------------------------------------------------------------
			// fill in front end
void getHistFromTable (const int* tbl,const int npoints,const int nv, float * buf)
{
	int right = 2;
	float sum = 0.0f;
	for (int bin = 0; bin < nv; bin++)
	{
		float level = bin * 100.0f / (nv - 1);
		while (right < npoints && tbl[right] < level)
			right += 2;
		if (level <= tbl[0])
			buf[bin] = (float)tbl[1];
		else if (right == npoints)
			buf[bin] = (float)tbl[npoints - 1];
		else
			buf[bin] = tbl[right - 1] + (level - tbl[right - 2])
				* (tbl[right + 1] - tbl[right - 1]) / (tbl[right] - tbl[right - 2]);
		sum += buf[bin];
	}
	// The constructor rejects tables with no population.
	for (int bin = 0; bin < nv; bin++)
		buf[bin] /= sum;
}
					
//..............................................................................

		
void sigmaHist(float *buf, float  *buf2, int index)
{
	// makes a progressive sum 	and normalizes
//	float sum = buf[0];
//	int index = nb == 0? 4096 : 1 << nb;
	buf2[0] = buf[0];

	for( int i = 1; i < index; i++)
	{
		
	
		buf2[i] = buf2[i -1] + buf[i]; 


	}

	// normalize buffer

	for(int i = 0; i < index; i ++)
	{
		buf2[i] /= buf2[index - 1];
	}

}
//-----------------------------------------------------------------------------------
template <typename finc>
finc clamper( float val, finc min, finc max)
{
	return val < min? 0 : val > max? max : val;
}
//-----------------------------------------------------------------------------------
void fillAdjustedValues8(const uint8_t * sp, uint8_t * dp, int pitch,
						int wd, int ht, int nb, float * buf, int limit )
{
	for( int h = 0; h <  ht; h ++)
	{
		for ( int w =  0; w <  wd; w ++)
		{
			uint8_t temp = buf[sp[w]] * 255;
			dp[w] = sp[w] + ((temp - sp[w] ) * (100 - limit)) / 100; 
			
		}

		dp += pitch;
		sp += pitch;
	}

}


//------------------------------------------------------------------------------
void fillAdjustedValues16(const uint16_t * sp, uint16_t * dp, int pitch,
						int wd, int ht, int nb, float * buf, int limit )
{
	int max = nb <= 12 ? (1 << nb) - 1 : 4095;
	if (nb <= 12)
	{
		for( int h = 0; h <  ht; h ++)
		{
			for ( int w =  0; w <  wd; w ++)
			{
				
				uint16_t temp = buf[sp[w]] * max;
				dp[w] = sp[w] + ((temp - sp[w] ) * (100 - limit)) / 100; 
				
			}

			dp += pitch;
			sp += pitch;
		}
	}

	else
	{
		for( int h = 0; h <  ht; h ++)
		{
			for ( int w =  0; w <  wd; w ++)
			{
				uint16_t temp = buf[sp[w] >> (nb - 12)] * ((1 << nb) - 1);
				
				dp[w] = sp[w] + ((temp - sp[w] ) * (100 - limit)) / 100; 
				
			}

			dp += pitch;
			sp += pitch;
		}
	}

}

//------------------------------------------------------------------------------
void fillAdjustedValuesf(const float * sp, float * dp, int pitch,
						int wd, int ht, int nb, float * buf, int limit )
{
	int max = (1 << nb) - 1;
//	buf += 2048;
	float mult = (100.0f - limit) / 100.0f;
	for( int h = 0; h <  ht; h ++)
	{
		for ( int w =  0; w <  wd; w ++)
		{
			
			float temp = buf[histogramFloatIndex(sp[w], max)];
			dp[w] = sp[w] + (temp - sp[w] ) * mult;
			
		}

		dp += pitch;
		sp += pitch;
	}

}

//-------------------------------------------------------------------------------------------------------------------------

int getMatchedValue( const float * mbuf, float val, int max)
{
	const float *match = std::lower_bound(mbuf, mbuf + max, val);
	return match == mbuf + max ? max - 1 : (int)(match - mbuf);
}

//--------------------------------------------------------------------------------------
void fillMatchedValues8(const uint8_t * sp, uint8_t * dp, int pitch,
						int wd, int ht, int nb, float * hbuf,float * mbuf, int limit )
{
	int max = 256;
	
	float temp;
	if ( nb <= 12)
	{
		for( int h = 0; h <  ht; h ++)
		{
			for ( int w =  0; w <  wd; w ++)
			{
				temp = hbuf[ sp[w] ];
				uint8_t val = getMatchedValue( mbuf, temp, max) ;
		
				dp[w] = sp[w] + ((val -sp[w]  ) * (100 - limit)) / 100;
			}

			dp += pitch;
			sp += pitch;
		}
	}
}
//--------------------------------------------------------------------------------------
void fillMatchedValues16(const uint16_t * sp, uint16_t * dp, int pitch,
						int wd, int ht, int nb, float * hbuf,float * mbuf, int limit )
{
	int max = nb <= 12 ? 1 << nb : 4096;
	float mult = 1.0f / max;
	float temp;
	if ( nb <= 12)
	{
		for( int h = 0; h <  ht; h ++)
		{
			for ( int w =  0; w <  wd; w ++)
			{
				temp = hbuf[ sp[w] ];
				uint16_t val = getMatchedValue( mbuf, temp, max) ;
		
				dp[w] = sp[w] + (( val -sp[w]  ) * (100 - limit)) / 100;
			}

			dp += pitch;
			sp += pitch;
		}
	}

	else
	{
		for( int h = 0; h <  ht; h ++)
		{
			for ( int w =  0; w <  wd; w ++)
			{
				temp = hbuf[sp[w] >> (nb - 12) ];
				uint16_t val = getMatchedValue(mbuf, temp, max) * ((1 << nb) - 1) / (max - 1);
		
				dp[w] =  sp[w] + (( val - sp[w] ) * (100 - limit)) / 100;
			}

			dp += pitch;
			sp += pitch;
		}
	}

}
//--------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------
void fillMatchedValuesf(const float * sp, float * dp, int pitch,
						int wd, int ht, int nb, float * hbuf,float * mbuf, int limit )
{
	int max = 4096;
	float mult = 1.0f / (max - 1);
	float temp;

	for( int h = 0; h <  ht; h ++)
	{
		for ( int w =  0; w <  wd; w ++)
		{
			temp = hbuf[histogramFloatIndex(sp[w], max - 1)];
			float val = (getMatchedValue( mbuf,temp,max) * mult);
		
			dp[w] = sp[w] + ((val - sp[w]  ) * (100 - limit)) / 100;
		}

		dp += pitch;
		sp += pitch;
	}

}
//--------------------------------------------------------------------------------------------------------
#endif
