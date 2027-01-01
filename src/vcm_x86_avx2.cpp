// VCM - AVX2 row kernels (compiled with -mavx2 / /arch:AVX2).
// No FMA, strict IEEE order matching scalar reference.

#include "vcm_simd.h"
#include <immintrin.h>

int VcmAffineClampFloatRowAvx2(const float *src, float *dst, int width,
                               float mul, float add, float lo, float hi) {
    const __m256 vmul = _mm256_set1_ps(mul);
    const __m256 vadd = _mm256_set1_ps(add);
    const __m256 vlo = _mm256_set1_ps(lo);
    const __m256 vhi = _mm256_set1_ps(hi);
    int x = 0;
    for (; x + 8 <= width; x += 8) {
        __m256 v = _mm256_add_ps(_mm256_mul_ps(_mm256_loadu_ps(src + x), vmul),
                                 vadd);
        // Ordered comparisons keep NaN unchanged, matching the scalar
        // conditional operator semantics (min/max would map NaN to a bound).
        const __m256 loMask = _mm256_cmp_ps(v, vlo, _CMP_LT_OQ);
        v = _mm256_blendv_ps(v, vlo, loMask);
        const __m256 hiMask = _mm256_cmp_ps(v, vhi, _CMP_GT_OQ);
        v = _mm256_blendv_ps(v, vhi, hiMask);
        if (_mm256_movemask_ps(_mm256_cmp_ps(v, v, _CMP_UNORD_Q)))
            VcmAffineClampFloatRowScalar(src + x, dst + x, 8, mul, add, lo, hi);
        else
            _mm256_storeu_ps(dst + x, v);
    }
    return x;
}

int VcmMulFloatRowAvx2(const float *src, const float *wt, float *dst,
                       int width) {
    int x = 0;
    for (; x + 8 <= width; x += 8) {
        __m256 a = _mm256_loadu_ps(src + x);
        __m256 b = _mm256_loadu_ps(wt + x);
        const __m256 product = _mm256_mul_ps(a, b);
        if (_mm256_movemask_ps(_mm256_cmp_ps(product, product, _CMP_UNORD_Q)))
            VcmMulFloatRowScalar(src + x, wt + x, dst + x, 8);
        else
            _mm256_storeu_ps(dst + x, product);
    }
    return x;
}

int VcmComplexMulRealRowAvx2(const float *cpx, const float *gain, float *dst,
                             int count) {
    int i = 0;
    for (; i + 4 <= count; i += 4) {
        __m256 v = _mm256_loadu_ps(cpx + 2 * i);
        __m128 g = _mm_loadu_ps(gain + i);
        __m128 g_lo = _mm_unpacklo_ps(g, g);
        __m128 g_hi = _mm_unpackhi_ps(g, g);
        __m256 vg = _mm256_set_m128(g_hi, g_lo);
        const __m256 product = _mm256_mul_ps(v, vg);
        if (_mm256_movemask_ps(_mm256_cmp_ps(product, product, _CMP_UNORD_Q)))
            VcmComplexMulRealRowScalar(cpx + 2 * i, gain + i, dst + 2 * i, 4);
        else
            _mm256_storeu_ps(dst + 2 * i, product);
    }
    return i;
}

int VcmConvolveHFloatRowAvx2(const float *src, const float *kern, int ksize,
                             float *dst, int width) {
    int x = 0;
    for (; x + 8 <= width; x += 8) {
        __m256 acc = _mm256_setzero_ps();
        for (int k = 0; k < ksize; ++k) {
            __m256 s = _mm256_loadu_ps(src + x + k);
            __m256 w = _mm256_set1_ps(kern[k]);
            acc = _mm256_add_ps(acc, _mm256_mul_ps(s, w));
        }
        // Match scalar NaN payload propagation when several terms are NaN.
        if (_mm256_movemask_ps(_mm256_cmp_ps(acc, acc, _CMP_UNORD_Q)))
            VcmConvolveHFloatRowScalar(src + x, kern, ksize, dst + x, 8);
        else
            _mm256_storeu_ps(dst + x, acc);
    }
    return x;
}

int VcmBlendFloatRowAvx2(const float *a, const float *b, float *dst, int width,
                         float alpha) {
    const __m256 va = _mm256_set1_ps(alpha);
    const __m256 vb = _mm256_set1_ps(1.0f - alpha);
    int x = 0;
    for (; x + 8 <= width; x += 8) {
        __m256 pa = _mm256_mul_ps(_mm256_loadu_ps(a + x), va);
        __m256 pb = _mm256_mul_ps(_mm256_loadu_ps(b + x), vb);
        const __m256 sum = _mm256_add_ps(pa, pb);
        if (_mm256_movemask_ps(_mm256_cmp_ps(sum, sum, _CMP_UNORD_Q)))
            VcmBlendFloatRowScalar(a + x, b + x, dst + x, 8, alpha);
        else
            _mm256_storeu_ps(dst + x, sum);
    }
    return x;
}

int VcmAbsDiffFloatRowAvx2(const float *a, const float *b, float *dst,
                           int width) {
    const __m256 signmask = _mm256_castsi256_ps(_mm256_set1_epi32(0x7FFFFFFF));
    const __m256 zero = _mm256_setzero_ps();
    int x = 0;
    for (; x + 8 <= width; x += 8) {
        __m256 d = _mm256_sub_ps(_mm256_loadu_ps(a + x), _mm256_loadu_ps(b + x));
        // Scalar uses (d < 0 ? -d : d); keep NaN payload/sign identical.
        const __m256 negMask = _mm256_cmp_ps(d, zero, _CMP_LT_OQ);
        const __m256 absd = _mm256_and_ps(d, signmask);
        if (_mm256_movemask_ps(_mm256_cmp_ps(d, d, _CMP_UNORD_Q)))
            VcmAbsDiffFloatRowScalar(a + x, b + x, dst + x, 8);
        else
            _mm256_storeu_ps(dst + x, _mm256_blendv_ps(d, absd, negMask));
    }
    return x;
}

int VcmScaleU8ToFloatRowAvx2(const uint8_t *src, float *dst, int width,
                             float scale) {
    const __m256 vscale = _mm256_set1_ps(scale);
    int x = 0;
    for (; x + 8 <= width; x += 8) {
        __m128i u8 = _mm_loadl_epi64(reinterpret_cast<const __m128i *>(src + x));
        __m256i i32 = _mm256_cvtepu8_epi32(u8);
        __m256 f32 = _mm256_cvtepi32_ps(i32);
        _mm256_storeu_ps(dst + x, _mm256_mul_ps(f32, vscale));
    }
    return x;
}

int VcmScaleFloatToU8RowAvx2(const float *src, uint8_t *dst, int width,
                             float scale, float offset) {
    const __m256 vscale = _mm256_set1_ps(scale);
    const __m256 voff = _mm256_set1_ps(offset);
    const __m256 vzero = _mm256_setzero_ps();
    const __m256 v255 = _mm256_set1_ps(255.0f);
    const __m256 vhalf = _mm256_set1_ps(0.5f);
    int x = 0;
    for (; x + 8 <= width; x += 8) {
        __m256 v = _mm256_add_ps(_mm256_mul_ps(_mm256_loadu_ps(src + x), vscale),
                                 voff);
        v = _mm256_max_ps(v, vzero);
        v = _mm256_min_ps(v, v255);
        v = _mm256_add_ps(v, vhalf);
        __m256i i32 = _mm256_cvttps_epi32(v);
        __m128i lo = _mm256_castsi256_si128(i32);
        __m128i hi = _mm256_extracti128_si256(i32, 1);
        __m128i i16 = _mm_packus_epi32(lo, hi);
        __m128i u8 = _mm_packus_epi16(i16, i16);
        _mm_storel_epi64(reinterpret_cast<__m128i *>(dst + x), u8);
    }
    return x;
}
