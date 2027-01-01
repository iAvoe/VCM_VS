// VCM VapourSynth API v4 & cross-platform compatibility layer.
// Provides:
//  - Static FFTW3f binding (default when built with -DVCM_STATIC_FFTW) or
//    cross-platform dynamic loading of FFTW3f (Windows DLL, macOS dylib, Linux .so)
//  - Cross-platform aligned allocation matching legacy vs_aligned_malloc/free
//  - Safe cross-platform string copy / fopen helpers
//  - Thin inline adapters for VapourSynth API v3 -> v4 renamed functions

#ifndef VCM_VS4_COMPAT_H
#define VCM_VS4_COMPAT_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <cmath>
#include <climits>
#include <limits>
#include <initializer_list>
#include <mutex>
#include <type_traits>

#include "VapourSynth4.h"
#include "VSHelper4.h"
#include "vcm_simd.h"
#include "fftwlite.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Legacy type aliases for minimal, readable diff against upstream VCM sources.
using VSNodeRef = VSNode;
using VSFrameRef = VSFrame;
using VSFormat = VSVideoFormat;

// Legacy helper aliases mapped onto VapourSynth 4 VSHelper4.
using vsh::int64ToIntS;
using vsh::isSameVideoInfo;
using vsh::isSameVideoFormat;
using vsh::isConstantVideoFormat;
using vsh::bitblt;

#ifndef VSMAX
#define VSMAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#ifndef VSMIN
#define VSMIN(a, b) ((a) < (b) ? (a) : (b))
#endif

// Aligned allocation matching VCM's template call style:
//   vs_aligned_malloc<T>(bytes, alignment)
template <typename T = void>
static inline T *vs_aligned_malloc(size_t size, size_t alignment) {
    return static_cast<T *>(vsh::vsh_aligned_malloc(size, alignment));
}

static inline void vs_aligned_free(void *ptr) {
    vsh::vsh_aligned_free(ptr);
}

// Constructors transfer their owned node references with the copied state.
template <typename T>
static T *vcm_alloc_filter_data(const T &state, VSMap *out, const VSAPI *vsapi,
                               std::initializer_list<VSNode *> nodes) {
    static_assert(std::is_trivially_copyable<T>::value, "Filter state must be trivially copyable");
    T *data = static_cast<T *>(malloc(sizeof(T)));
    if (!data) {
        for (VSNode *node : nodes)
            if (node) vsapi->freeNode(node);
        vsapi->mapSetError(out, "VCM: instance allocation failed");
        return nullptr;
    }
    *data = state;
    return data;
}

static inline void vs_bitblt(void *dstp, ptrdiff_t dst_stride, const void *srcp,
                             ptrdiff_t src_stride, size_t row_size,
                             size_t height) {
    vsh::bitblt(dstp, dst_stride, srcp, src_stride, row_size, height);
}

// Cross-platform safe strcpy / fopen
static inline void vcm_strcpy_s(char *dst, size_t dstSize, const char *src) {
    if (!dst || dstSize == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    size_t len = strlen(src);
    if (len >= dstSize) len = dstSize - 1;
    memcpy(dst, src, len);
    dst[len] = '\0';
}

static inline FILE *vcm_fopen(const char *path, const char *mode) {
#ifdef _WIN32
    FILE *fp = nullptr;
    if (fopen_s(&fp, path, mode) != 0) return nullptr;
    return fp;
#else
    return fopen(path, mode);
#endif
}

// ---------------------------------------------------------------------------
// Struct member declarations for FFTW3f function pointers (used by both static
// and dynamic modes so filter code stays clean and identical).
#define VCM_FFTW_PARAMS \
    VcmLibHandle hinstLib; \
    fftwf_free_proc fftwf_free; \
    fftwf_malloc_proc fftwf_malloc; \
    fftwf_plan_dft_r2c_1d_proc fftwf_plan_dft_r2c_1d; \
    fftwf_plan_dft_c2r_1d_proc fftwf_plan_dft_c2r_1d; \
    fftwf_plan_dft_r2c_2d_proc fftwf_plan_dft_r2c_2d; \
    fftwf_plan_dft_c2r_2d_proc fftwf_plan_dft_c2r_2d; \
    fftwf_destroy_plan_proc fftwf_destroy_plan; \
    fftwf_execute_proc fftwf_execute; \
    fftwf_execute_dft_r2c_proc fftwf_execute_dft_r2c; \
    fftwf_execute_dft_c2r_proc fftwf_execute_dft_c2r;

#ifdef VCM_STATIC_FFTW
// Static linking against libfftw3f (zero runtime DLL/.so/.dylib dependency).
using VcmLibHandle = void *;

static inline void vcm_free_lib(VcmLibHandle) {}

static inline fftwf_complex *vcm_fftwf_malloc(size_t n) {
    return reinterpret_cast<fftwf_complex *>(::fftwf_malloc(n));
}
static inline std::mutex &vcm_fftw_plan_mutex() {
    static std::mutex m;
    return m;
}
static inline fftwf_plan vcm_fftwf_plan_dft_r2c_1d(int n, float *in, fftwf_complex *out, int flags) {
    std::lock_guard<std::mutex> lock(vcm_fftw_plan_mutex());
    return ::fftwf_plan_dft_r2c_1d(n, in, out, static_cast<unsigned>(flags));
}
static inline fftwf_plan vcm_fftwf_plan_dft_c2r_1d(int n, fftwf_complex *in, float *out, int flags) {
    std::lock_guard<std::mutex> lock(vcm_fftw_plan_mutex());
    return ::fftwf_plan_dft_c2r_1d(n, in, out, static_cast<unsigned>(flags));
}
static inline fftwf_plan vcm_fftwf_plan_dft_r2c_2d(int ny, int nx, float *in, fftwf_complex *out, int flags) {
    std::lock_guard<std::mutex> lock(vcm_fftw_plan_mutex());
    return ::fftwf_plan_dft_r2c_2d(ny, nx, in, out, static_cast<unsigned>(flags));
}
static inline fftwf_plan vcm_fftwf_plan_dft_c2r_2d(int ny, int nx, fftwf_complex *in, float *out, int flags) {
    std::lock_guard<std::mutex> lock(vcm_fftw_plan_mutex());
    return ::fftwf_plan_dft_c2r_2d(ny, nx, in, out, static_cast<unsigned>(flags));
}
static inline void vcm_fftwf_destroy_plan(fftwf_plan p) {
    std::lock_guard<std::mutex> lock(vcm_fftw_plan_mutex());
    ::fftwf_destroy_plan(p);
}

#define VCM_LOAD_FFTW_FUNCS(d, ok)                                             \
    bool ok = true;                                                            \
    do {                                                                       \
        (d)->hinstLib = nullptr;                                               \
        (d)->fftwf_free = ::fftwf_free;                                        \
        (d)->fftwf_malloc = vcm_fftwf_malloc;                                  \
        (d)->fftwf_plan_dft_r2c_1d = vcm_fftwf_plan_dft_r2c_1d;                \
        (d)->fftwf_plan_dft_c2r_1d = vcm_fftwf_plan_dft_c2r_1d;                \
        (d)->fftwf_plan_dft_r2c_2d = vcm_fftwf_plan_dft_r2c_2d;                \
        (d)->fftwf_plan_dft_c2r_2d = vcm_fftwf_plan_dft_c2r_2d;                \
        (d)->fftwf_destroy_plan = vcm_fftwf_destroy_plan;                      \
        (d)->fftwf_execute = ::fftwf_execute;                                  \
        (d)->fftwf_execute_dft_r2c = ::fftwf_execute_dft_r2c;                  \
        (d)->fftwf_execute_dft_c2r = ::fftwf_execute_dft_c2r;                  \
    } while (0)

#else // Dynamic late-binding fallback

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
using VcmLibHandle = HMODULE;

static inline VcmLibHandle vcm_load_fftw_lib() {
    static const char *const kNames[] = {
        "libfftw3f-3.dll", "fftw3f-3.dll", "fftw3.dll", "fftw.dll", nullptr
    };
    for (int i = 0; kNames[i]; ++i) {
        HMODULE h = LoadLibraryA(kNames[i]);
        if (h) return h;
    }
    return nullptr;
}

static inline void *vcm_lib_sym(VcmLibHandle h, const char *name) {
    return h ? reinterpret_cast<void *>(GetProcAddress(h, name)) : nullptr;
}

static inline void vcm_free_lib(VcmLibHandle h) {
    if (h) FreeLibrary(h);
}
#else
#include <dlfcn.h>
using VcmLibHandle = void *;

static inline VcmLibHandle vcm_load_fftw_lib() {
    static const char *const kNames[] = {
#ifdef __APPLE__
        "libfftw3f.dylib",
        "libfftw3f.3.dylib",
        "/opt/homebrew/lib/libfftw3f.dylib",
        "/usr/local/lib/libfftw3f.dylib",
#else
        "libfftw3f.so.3",
        "libfftw3f.so",
#endif
        nullptr
    };
    for (int i = 0; kNames[i]; ++i) {
        void *h = dlopen(kNames[i], RTLD_LAZY | RTLD_LOCAL);
        if (h) return h;
    }
    return nullptr;
}

static inline void *vcm_lib_sym(VcmLibHandle h, const char *name) {
    return h ? dlsym(h, name) : nullptr;
}

static inline void vcm_free_lib(VcmLibHandle h) {
    if (h) dlclose(h);
}
#endif

#define VCM_LOAD_FFTW_FUNCS(d, ok)                                             \
    bool ok = true;                                                            \
    do {                                                                       \
        VcmLibHandle _lib = vcm_load_fftw_lib();                               \
        (d)->hinstLib = _lib;                                                  \
        if (_lib) {                                                            \
            (d)->fftwf_free = (fftwf_free_proc)vcm_lib_sym(_lib, "fftwf_free");\
            (d)->fftwf_malloc = (fftwf_malloc_proc)vcm_lib_sym(_lib, "fftwf_malloc"); \
            (d)->fftwf_plan_dft_r2c_1d = (fftwf_plan_dft_r2c_1d_proc)vcm_lib_sym(_lib, "fftwf_plan_dft_r2c_1d"); \
            (d)->fftwf_plan_dft_c2r_1d = (fftwf_plan_dft_c2r_1d_proc)vcm_lib_sym(_lib, "fftwf_plan_dft_c2r_1d"); \
            (d)->fftwf_plan_dft_r2c_2d = (fftwf_plan_dft_r2c_2d_proc)vcm_lib_sym(_lib, "fftwf_plan_dft_r2c_2d"); \
            (d)->fftwf_plan_dft_c2r_2d = (fftwf_plan_dft_c2r_2d_proc)vcm_lib_sym(_lib, "fftwf_plan_dft_c2r_2d"); \
            (d)->fftwf_destroy_plan = (fftwf_destroy_plan_proc)vcm_lib_sym(_lib, "fftwf_destroy_plan"); \
            (d)->fftwf_execute = (fftwf_execute_proc)vcm_lib_sym(_lib, "fftwf_execute"); \
            (d)->fftwf_execute_dft_r2c = (fftwf_execute_dft_r2c_proc)vcm_lib_sym(_lib, "fftwf_execute_dft_r2c"); \
            (d)->fftwf_execute_dft_c2r = (fftwf_execute_dft_c2r_proc)vcm_lib_sym(_lib, "fftwf_execute_dft_c2r"); \
        }                                                                      \
        if (!(d)->hinstLib || !(d)->fftwf_free || !(d)->fftwf_malloc ||        \
            !(d)->fftwf_plan_dft_r2c_1d || !(d)->fftwf_plan_dft_c2r_1d ||      \
            !(d)->fftwf_plan_dft_r2c_2d || !(d)->fftwf_plan_dft_c2r_2d ||      \
            !(d)->fftwf_destroy_plan || !(d)->fftwf_execute ||                 \
            !(d)->fftwf_execute_dft_r2c || !(d)->fftwf_execute_dft_c2r) {      \
            (ok) = false;                                                      \
        }                                                                      \
    } while (0)

#endif // VCM_STATIC_FFTW

#endif // VCM_VS4_COMPAT_H
