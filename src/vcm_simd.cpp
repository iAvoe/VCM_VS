// VCM - scalar reference kernels, runtime CPU detection, and dispatch.

#include "vcm_simd.h"
#include <math.h>

// Scalar references stay out of line and are built without auto-vectorization.
// Full rows, exceptional SIMD groups and tails then use the same FP operations.
#if defined(_MSC_VER)
#define VCM_SCALAR_REFERENCE __declspec(noinline)
#elif defined(__GNUC__) || defined(__clang__)
#define VCM_SCALAR_REFERENCE __attribute__((noinline))
#else
#define VCM_SCALAR_REFERENCE
#endif

VCM_SCALAR_REFERENCE void VcmAffineClampFloatRowScalar(const float *src, float *dst, int width,
                                  float mul, float add, float lo, float hi) {
    for (int x = 0; x < width; ++x) {
        const float v = src[x] * mul + add;
        dst[x] = v < lo ? lo : (v > hi ? hi : v);
    }
}

VCM_SCALAR_REFERENCE void VcmMulFloatRowScalar(const float *src, const float *wt, float *dst,
                          int width) {
    for (int x = 0; x < width; ++x) {
        dst[x] = src[x] * wt[x];
    }
}

VCM_SCALAR_REFERENCE void VcmComplexMulRealRowScalar(const float *cpx, const float *gain, float *dst,
                                int count) {
    for (int i = 0; i < count; ++i) {
        const float g = gain[i];
        dst[2 * i] = cpx[2 * i] * g;
        dst[2 * i + 1] = cpx[2 * i + 1] * g;
    }
}

VCM_SCALAR_REFERENCE void VcmConvolveHFloatRowScalar(const float *src, const float *kern, int ksize,
                                float *dst, int width) {
    for (int x = 0; x < width; ++x) {
        float acc = 0.0f;
        for (int k = 0; k < ksize; ++k) {
            acc += src[x + k] * kern[k];
        }
        dst[x] = acc;
    }
}

VCM_SCALAR_REFERENCE void VcmBlendFloatRowScalar(const float *a, const float *b, float *dst,
                            int width, float alpha) {
    const float inv = 1.0f - alpha;
    for (int x = 0; x < width; ++x) {
        dst[x] = a[x] * alpha + b[x] * inv;
    }
}

VCM_SCALAR_REFERENCE void VcmAbsDiffFloatRowScalar(const float *a, const float *b, float *dst,
                              int width) {
    for (int x = 0; x < width; ++x) {
        const float d = a[x] - b[x];
        dst[x] = d < 0.0f ? -d : d;
    }
}

VCM_SCALAR_REFERENCE void VcmScaleU8ToFloatRowScalar(const uint8_t *src, float *dst, int width,
                                float scale) {
    for (int x = 0; x < width; ++x) {
        dst[x] = static_cast<float>(src[x]) * scale;
    }
}

VCM_SCALAR_REFERENCE void VcmScaleFloatToU8RowScalar(const float *src, uint8_t *dst, int width,
                                float scale, float offset) {
    for (int x = 0; x < width; ++x) {
        float v = src[x] * scale + offset;
        // Match SIMD max(v, 0)/min(v, 255) behaviour for NaN as well.
        if (!(v >= 0.0f)) v = 0.0f;
        if (v > 255.0f) v = 255.0f;
        dst[x] = static_cast<uint8_t>(v + 0.5f);
    }
}

#undef VCM_SCALAR_REFERENCE

// ---------------------------------------------------------------------------
// Runtime CPU detection & kernel selection

static const VcmKernels kScalar = {
    "C",
    nullptr,
    nullptr,
    nullptr,
    nullptr,
    nullptr,
    nullptr,
    nullptr,
    nullptr
};

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)

#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#include <immintrin.h>

static int DetectX86Level() {
    int info[4];
    __cpuid(info, 0);
    const int maxLeaf = info[0];
    if (maxLeaf < 1) return 0;
    __cpuid(info, 1);
    const bool osxsave = (info[2] & (1 << 27)) != 0;
    const bool avx = (info[2] & (1 << 28)) != 0;
    if (!osxsave || !avx) return 0;
    if ((_xgetbv(0) & 0x6) != 0x6) return 0;
    if (maxLeaf < 7) return 1;
    __cpuidex(info, 7, 0);
    return (info[1] & (1 << 5)) ? 2 : 1;
}
#else
static int DetectX86Level() {
    __builtin_cpu_init();
    if (__builtin_cpu_supports("avx2")) return 2;
    if (__builtin_cpu_supports("avx")) return 1;
    return 0;
}
#endif

static const VcmKernels kAvx = {
    "AVX",
    VcmAffineClampFloatRowAvx,
    VcmMulFloatRowAvx,
    VcmComplexMulRealRowAvx,
    VcmConvolveHFloatRowAvx,
    VcmBlendFloatRowAvx,
    VcmAbsDiffFloatRowAvx,
    nullptr,
    nullptr
};

static const VcmKernels kAvx2 = {
    "AVX2",
    VcmAffineClampFloatRowAvx2,
    VcmMulFloatRowAvx2,
    VcmComplexMulRealRowAvx2,
    VcmConvolveHFloatRowAvx2,
    VcmBlendFloatRowAvx2,
    VcmAbsDiffFloatRowAvx2,
    VcmScaleU8ToFloatRowAvx2,
    VcmScaleFloatToU8RowAvx2
};

const VcmKernels *VcmSelectKernels() {
    static const int level = DetectX86Level();
    return level == 2 ? &kAvx2 : (level == 1 ? &kAvx : &kScalar);
}

#elif defined(__aarch64__) || defined(_M_ARM64)

static const VcmKernels kNeon = {
    "NEON",
    VcmAffineClampFloatRowNeon,
    VcmMulFloatRowNeon,
    VcmComplexMulRealRowNeon,
    VcmConvolveHFloatRowNeon,
    VcmBlendFloatRowNeon,
    VcmAbsDiffFloatRowNeon,
    VcmScaleU8ToFloatRowNeon,
    VcmScaleFloatToU8RowNeon
};

const VcmKernels *VcmSelectKernels() { return &kNeon; }

#else

const VcmKernels *VcmSelectKernels() { return &kScalar; }

#endif

// ---------------------------------------------------------------------------
// Full-row convenience wrappers

void VcmAffineClampFloatRow(const float *src, float *dst, int width, float mul,
                            float add, float lo, float hi) {
    const VcmKernels *k = VcmSelectKernels();
    int done = k->affineClampFloatRow
                   ? k->affineClampFloatRow(src, dst, width, mul, add, lo, hi)
                   : 0;
    if (done < width)
        VcmAffineClampFloatRowScalar(src + done, dst + done, width - done, mul,
                                     add, lo, hi);
}

void VcmMulFloatRow(const float *src, const float *wt, float *dst, int width) {
    const VcmKernels *k = VcmSelectKernels();
    int done = k->mulFloatRow ? k->mulFloatRow(src, wt, dst, width) : 0;
    if (done < width)
        VcmMulFloatRowScalar(src + done, wt + done, dst + done, width - done);
}

void VcmComplexMulRealRow(const float *cpx, const float *gain, float *dst,
                          int count) {
    const VcmKernels *k = VcmSelectKernels();
    int done = k->complexMulRealRow
                   ? k->complexMulRealRow(cpx, gain, dst, count)
                   : 0;
    if (done < count)
        VcmComplexMulRealRowScalar(cpx + 2 * done, gain + done, dst + 2 * done,
                                   count - done);
}

void VcmConvolveHFloatRow(const float *src, const float *kern, int ksize,
                          float *dst, int width) {
    const VcmKernels *k = VcmSelectKernels();
    int done = k->convolveHFloatRow
                   ? k->convolveHFloatRow(src, kern, ksize, dst, width)
                   : 0;
    if (done < width)
        VcmConvolveHFloatRowScalar(src + done, kern, ksize, dst + done,
                                   width - done);
}

void VcmBlendFloatRow(const float *a, const float *b, float *dst, int width,
                      float alpha) {
    const VcmKernels *k = VcmSelectKernels();
    int done = k->blendFloatRow ? k->blendFloatRow(a, b, dst, width, alpha) : 0;
    if (done < width)
        VcmBlendFloatRowScalar(a + done, b + done, dst + done, width - done,
                               alpha);
}

void VcmAbsDiffFloatRow(const float *a, const float *b, float *dst, int width) {
    const VcmKernels *k = VcmSelectKernels();
    int done = k->absDiffFloatRow ? k->absDiffFloatRow(a, b, dst, width) : 0;
    if (done < width)
        VcmAbsDiffFloatRowScalar(a + done, b + done, dst + done, width - done);
}

void VcmScaleU8ToFloatRow(const uint8_t *src, float *dst, int width,
                          float scale) {
    const VcmKernels *k = VcmSelectKernels();
    int done = k->scaleU8ToFloatRow
                   ? k->scaleU8ToFloatRow(src, dst, width, scale)
                   : 0;
    if (done < width)
        VcmScaleU8ToFloatRowScalar(src + done, dst + done, width - done, scale);
}

void VcmScaleFloatToU8Row(const float *src, uint8_t *dst, int width,
                          float scale, float offset) {
    const VcmKernels *k = VcmSelectKernels();
    int done = k->scaleFloatToU8Row
                   ? k->scaleFloatToU8Row(src, dst, width, scale, offset)
                   : 0;
    if (done < width)
        VcmScaleFloatToU8RowScalar(src + done, dst + done, width - done, scale,
                                   offset);
}
