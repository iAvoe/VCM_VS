// VCM - AArch64 NEON row kernels.
// Baseline on AArch64: no extra compiler flags needed.

#include "vcm_simd.h"
#include <arm_neon.h>
#include <string.h>

int VcmAffineClampFloatRowNeon(const float *src, float *dst, int width,
                               float mul, float add, float lo, float hi) {
    const float32x4_t vmul = vdupq_n_f32(mul);
    const float32x4_t vadd = vdupq_n_f32(add);
    const float32x4_t vlo = vdupq_n_f32(lo);
    const float32x4_t vhi = vdupq_n_f32(hi);
    int x = 0;
    for (; x + 4 <= width; x += 4) {
        float32x4_t v = vaddq_f32(vmulq_f32(vld1q_f32(src + x), vmul), vadd);
        // FCMGT/FCLTQ return false for NaN, keeping it unchanged like scalar.
        v = vbslq_f32(vcltq_f32(v, vlo), vlo, v);
        v = vbslq_f32(vcgtq_f32(v, vhi), vhi, v);
        if (vminvq_u32(vceqq_f32(v, v)) == 0)
            VcmAffineClampFloatRowScalar(src + x, dst + x, 4, mul, add, lo, hi);
        else
            vst1q_f32(dst + x, v);
    }
    return x;
}

int VcmMulFloatRowNeon(const float *src, const float *wt, float *dst,
                       int width) {
    int x = 0;
    for (; x + 4 <= width; x += 4) {
        const float32x4_t product = vmulq_f32(vld1q_f32(src + x), vld1q_f32(wt + x));
        if (vminvq_u32(vceqq_f32(product, product)) == 0)
            VcmMulFloatRowScalar(src + x, wt + x, dst + x, 4);
        else
            vst1q_f32(dst + x, product);
    }
    return x;
}

int VcmComplexMulRealRowNeon(const float *cpx, const float *gain, float *dst,
                             int count) {
    int i = 0;
    for (; i + 4 <= count; i += 4) {
        float32x4x2_t v = vld2q_f32(cpx + 2 * i);
        float32x4_t g = vld1q_f32(gain + i);
        v.val[0] = vmulq_f32(v.val[0], g);
        v.val[1] = vmulq_f32(v.val[1], g);
        const uint32x4_t ordered = vandq_u32(vceqq_f32(v.val[0], v.val[0]),
                                            vceqq_f32(v.val[1], v.val[1]));
        if (vminvq_u32(ordered) == 0)
            VcmComplexMulRealRowScalar(cpx + 2 * i, gain + i, dst + 2 * i, 4);
        else
            vst2q_f32(dst + 2 * i, v);
    }
    return i;
}

int VcmConvolveHFloatRowNeon(const float *src, const float *kern, int ksize,
                             float *dst, int width) {
    int x = 0;
    for (; x + 4 <= width; x += 4) {
        float32x4_t acc = vdupq_n_f32(0.0f);
        for (int k = 0; k < ksize; ++k) {
            float32x4_t s = vld1q_f32(src + x + k);
            float32x4_t w = vdupq_n_f32(kern[k]);
            acc = vaddq_f32(acc, vmulq_f32(s, w));
        }
        if (vminvq_u32(vceqq_f32(acc, acc)) == 0)
            VcmConvolveHFloatRowScalar(src + x, kern, ksize, dst + x, 4);
        else
            vst1q_f32(dst + x, acc);
    }
    return x;
}

int VcmBlendFloatRowNeon(const float *a, const float *b, float *dst, int width,
                         float alpha) {
    const float32x4_t va = vdupq_n_f32(alpha);
    const float32x4_t vb = vdupq_n_f32(1.0f - alpha);
    int x = 0;
    for (; x + 4 <= width; x += 4) {
        float32x4_t pa = vmulq_f32(vld1q_f32(a + x), va);
        float32x4_t pb = vmulq_f32(vld1q_f32(b + x), vb);
        const float32x4_t sum = vaddq_f32(pa, pb);
        if (vminvq_u32(vceqq_f32(sum, sum)) == 0)
            VcmBlendFloatRowScalar(a + x, b + x, dst + x, 4, alpha);
        else
            vst1q_f32(dst + x, sum);
    }
    return x;
}

int VcmAbsDiffFloatRowNeon(const float *a, const float *b, float *dst,
                           int width) {
    const float32x4_t zero = vdupq_n_f32(0.0f);
    int x = 0;
    for (; x + 4 <= width; x += 4) {
        float32x4_t d = vsubq_f32(vld1q_f32(a + x), vld1q_f32(b + x));
        // Scalar uses (d < 0 ? -d : d); keep NaN payload/sign identical.
        if (vminvq_u32(vceqq_f32(d, d)) == 0)
            VcmAbsDiffFloatRowScalar(a + x, b + x, dst + x, 4);
        else
            vst1q_f32(dst + x, vbslq_f32(vcltq_f32(d, zero), vnegq_f32(d), d));
    }
    return x;
}

int VcmScaleU8ToFloatRowNeon(const uint8_t *src, float *dst, int width,
                             float scale) {
    const float32x4_t vscale = vdupq_n_f32(scale);
    int x = 0;
    for (; x + 4 <= width; x += 4) {
        uint32_t tmp;
        memcpy(&tmp, src + x, sizeof(tmp));
        uint8x8_t u8 = vreinterpret_u8_u32(vdup_n_u32(tmp));
        uint16x4_t u16 = vget_low_u16(vmovl_u8(u8));
        uint32x4_t u32 = vmovl_u16(u16);
        float32x4_t f32 = vcvtq_f32_u32(u32);
        vst1q_f32(dst + x, vmulq_f32(f32, vscale));
    }
    return x;
}

int VcmScaleFloatToU8RowNeon(const float *src, uint8_t *dst, int width,
                             float scale, float offset) {
    const float32x4_t vscale = vdupq_n_f32(scale);
    const float32x4_t voff = vdupq_n_f32(offset);
    const float32x4_t vzero = vdupq_n_f32(0.0f);
    const float32x4_t v255 = vdupq_n_f32(255.0f);
    const float32x4_t vhalf = vdupq_n_f32(0.5f);
    int x = 0;
    for (; x + 4 <= width; x += 4) {
        float32x4_t v = vaddq_f32(vmulq_f32(vld1q_f32(src + x), vscale), voff);
        v = vmaxq_f32(v, vzero);
        v = vminq_f32(v, v255);
        v = vaddq_f32(v, vhalf);
        uint32x4_t u32 = vcvtq_u32_f32(v);
        uint16x4_t u16 = vqmovn_u32(u32);
        uint8x8_t u8 = vqmovn_u16(vcombine_u16(u16, u16));
        uint32_t packed = vget_lane_u32(vreinterpret_u32_u8(u8), 0);
        dst[x + 0] = (uint8_t)(packed & 0xffu);
        dst[x + 1] = (uint8_t)((packed >> 8) & 0xffu);
        dst[x + 2] = (uint8_t)((packed >> 16) & 0xffu);
        dst[x + 3] = (uint8_t)((packed >> 24) & 0xffu);
    }
    return x;
}
