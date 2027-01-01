#pragma once
#ifndef SPOTLIGHT_DIM_A_COLOR_PLANE_V_C_MOHAN
#define SPOTLIGHT_DIM_A_COLOR_PLANE_V_C_MOHAN

// dims a color plane 

template <typename finc>
void dimplaneRGB(finc* dp, const finc* sp, int pitch,
						int wd, int ht, float dim);

template <typename finc>
void dimplaneYUV(finc* dp, const finc* sp, int pitch,
	int wd, int ht, float dim, finc limit);

template <typename finc>
void YUVspotLight(finc* dp, const finc* sp, int pitch,
	int x, int y, int r, int wd, int ht, int subW, int subH,
	finc gray, finc color);

template <typename finc>
void RGBspotLight(finc* dp, const finc* sp, int pitch,
	int x, int y, int r, int wd, int ht, finc color);


//---------------------------------------------------------------
template <typename finc>
void dimplaneRGB(finc* dp, const finc* sp, int pitch,
	int wd, int ht, float dim)
{
	for (int h = 0; h < ht; h++)
	{
		for (int w = 0; w < wd; w++)
		{
			dp[w] = (finc)(sp[w] * dim);
		}
		dp += pitch;
		sp += pitch;
	}
}

template <typename finc>
void dimplaneYUV(finc* dp, const finc* sp, int pitch,
	int wd, int ht, float dim, finc limit)
{
	for (int h = 0; h < ht; h++)
	{
		for (int w = 0; w < wd; w++)
		{
			dp[w] = (finc)((sp[w] - limit) * dim + limit);
		}
		dp += pitch;
		sp += pitch;
	}
}
//------------------------------------------------------------
template <typename finc>
void RGBspotLight(finc* dp, const finc* sp, int pitch,
	int x, int y, int r, int wd, int ht, finc color)
{
	int sx = (int)std::clamp((int64_t)x - r, (int64_t)0, (int64_t)wd);
	int ex = (int)std::clamp((int64_t)x + r + 1, (int64_t)0, (int64_t)wd);
	int sy = (int)std::clamp((int64_t)y - r, (int64_t)0, (int64_t)ht);
	int ey = (int)std::clamp((int64_t)y + r + 1, (int64_t)0, (int64_t)ht);
	int64_t rsq = (int64_t)r * r;

	for (int h = sy; h < ey; h++)
	{
		int64_t hsq = ((int64_t)h - y) * ((int64_t)h - y);

		for (int w = sx; w < ex; w++)
		{
			if (hsq + ((int64_t)w - x) * ((int64_t)w - x) <= rsq)
			{				
				finc col = *(sp + (h * pitch + w));
				if ( color < col)
				{

					*(dp + h * pitch + w) = color;
				}
				else
				{
					*(dp + h * pitch + w) = col;
				}
			}
		}
	}

}
//--------------------------------------------------------------------------------------------------
template <typename finc>
void YUVspotLight(finc* dp, const finc* sp, int pitch,
	int x, int y, int r, int wd, int ht, int subW, int subH,
	finc gray, finc color)
{	
	// x, y, r , wd, ht are values for y plane. 
	// gray will be 0 for y and some value for u, v
	int sx = (int)std::clamp((int64_t)x - r, (int64_t)0, (int64_t)wd) >> subW;
	int ex = (int)((std::clamp((int64_t)x + r + 1, (int64_t)0, (int64_t)wd)
		+ (1 << subW) - 1) >> subW);
	int sy = (int)std::clamp((int64_t)y - r, (int64_t)0, (int64_t)ht) >> subH;
	int ey = (int)((std::clamp((int64_t)y + r + 1, (int64_t)0, (int64_t)ht)
		+ (1 << subH) - 1) >> subH);
	// initialize pointers

	int64_t rsq = (int64_t)r * r;

	//finc yuv[] = { yuvCol[3 * colFlag], yuvCol[3 * colFlag + 1], yuvCol[3 * colFlag + 2] };

	for (int h = sy; h < ey; h++)
	{
		int64_t dy = ((int64_t)h << subH) - y;
		int64_t hsq = dy * dy;

		for (int w = sx; w < ex; w++)
		{
			int64_t dx = ((int64_t)w << subW) - x;
			int64_t wsq = dx * dx;

			if (hsq + wsq <= rsq)
			{				
				finc col = *(sp + h * pitch + w);
				*(dp + h * pitch + w)
					= col >= gray && color > gray ||  
					 col <= gray && color < gray ? (col + color)/2
					:(col);				
			}
		}
	}

}

#endif

