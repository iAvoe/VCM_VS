// Lite version of fftw header based on fftw3.h.
// Supports both static linking against libfftw3f (VCM_STATIC_FFTW, default)
// and legacy delayed dynamic loading (dlopen / LoadLibrary).
#ifndef __FFTWLITE_H__
#define __FFTWLITE_H__

#include <stddef.h>

#ifdef VCM_STATIC_FFTW
#include <fftw3.h>
#else
typedef float fftwf_complex[2];
typedef struct fftwf_plan_s *fftwf_plan;
#define FFTW_MEASURE (0U)
#define FFTW_ESTIMATE (1U << 6)
#define FFTW_DESTROY_INPUT (1U << 0)
#endif

typedef fftwf_complex *(*fftwf_malloc_proc)(size_t n);
typedef void (*fftwf_free_proc)(void *ptr);

// 1D transforms
typedef fftwf_plan (*fftwf_plan_dft_r2c_1d_proc)(int wbest, float *in, fftwf_complex *out, int flags);
typedef fftwf_plan (*fftwf_plan_dft_c2r_1d_proc)(int wbest, fftwf_complex *out, float *in, int flags);

// 2D transforms
typedef fftwf_plan (*fftwf_plan_dft_r2c_2d_proc)(int winy, int winx, float *in, fftwf_complex *out, int flags);
typedef fftwf_plan (*fftwf_plan_dft_c2r_2d_proc)(int winy, int winx, fftwf_complex *out, float *in, int flags);
typedef fftwf_plan (*fftwf_plan_dft_2d_proc)(int winy, int winx, fftwf_complex *in, fftwf_complex *out, int inv, int flags);

typedef void (*fftwf_destroy_plan_proc)(fftwf_plan);
typedef void (*fftwf_execute_dft_r2c_proc)(fftwf_plan, float *realdata, fftwf_complex *fftsrc);
typedef void (*fftwf_execute_dft_c2r_proc)(fftwf_plan, fftwf_complex *fftsrc, float *realdata);
typedef void (*fftwf_execute_proc)(fftwf_plan);

typedef int (*fftwf_init_threads_proc)(void);
typedef void (*fftwf_plan_with_nthreads_proc)(int nthreads);
typedef void (*fftwf_cleanup_threads_proc)(void);
typedef void (*fftwf_cleanup_proc)(void);

#endif // __FFTWLITE_H__