// VCM - AVX row kernels (compiled with -mavx -mssse3 / /arch:AVX).
// No FMA, strict IEEE order matching scalar reference.

#include "vcm_simd.h"
#include <immintrin.h>

int VcmAffineClampFloatRowAvx(const float *src, float *dst, int width,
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

int VcmMulFloatRowAvx(const float *src, const float *wt, float *dst,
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

int VcmComplexMulRealRowAvx(const float *cpx, const float *gain, float *dst,
                            int count) {
    int i = 0;
    for (; i + 4 <= count; i += 4) {
        // Load 4 complex pairs: (r0, i0, r1, i1, r2, i2, r3, i3)
        __m256 v = _mm256_loadu_ps(cpx + 2 * i);
        // Load 4 real gains: (g0, g1, g2, g3) and duplicate each pair.
        __m128 g = _mm_loadu_ps(gain + i);
        __m128 g_lo = _mm_unpacklo_ps(g, g); // g0, g0, g1, g1
        __m128 g_hi = _mm_unpackhi_ps(g, g); // g2, g2, g3, g3
        __m256 vg = _mm256_set_m128(g_hi, g_lo);
        const __m256 product = _mm256_mul_ps(v, vg);
        if (_mm256_movemask_ps(_mm256_cmp_ps(product, product, _CMP_UNORD_Q)))
            VcmComplexMulRealRowScalar(cpx + 2 * i, gain + i, dst + 2 * i, 4);
        else
            _mm256_storeu_ps(dst + 2 * i, product);
    }
    return i;
}

int VcmConvolveHFloatRowAvx(const float *src, const float *kern, int ksize,
                            float *dst, int width) {
    int x = 0;
    for (; x + 8 <= width; x += 8) {
        __m256 acc = _mm256_setzero_ps();
        for (int k = 0; k < ksize; ++k) {
            __m256 s = _mm256_loadu_ps(src + x + k);
            __m256 w = _mm256_set1_ps(kern[k]);
            acc = _mm256_add_ps(acc, _mm256_mul_ps(s, w));
        }
        // Use the reference for NaN outputs so multiple NaN operands retain
        // the same payload regardless of register allocation or instruction ISA.
        if (_mm256_movemask_ps(_mm256_cmp_ps(acc, acc, _CMP_UNORD_Q)))
            VcmConvolveHFloatRowScalar(src + x, kern, ksize, dst + x, 8);
        else
            _mm256_storeu_ps(dst + x, acc);
    }
    return x;
}

int VcmBlendFloatRowAvx(const float *a, const float *b, float *dst, int width,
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

int VcmAbsDiffFloatRowAvx(const float *a, const float *b, float *dst,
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
