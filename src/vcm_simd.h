// VCM - SIMD row kernels (x86-64/x86: AVX2, AVX; AArch64: NEON)
//
// Each kernel reproduces the scalar reference loops with strict IEEE math
// (no fused multiply-add, -ffp-contract=off / /fp:precise), so the scalar
// fallback and every SIMD level produce identical output.
// A kernel processes whole vectors and returns the number of samples produced;
// the caller finishes the tail with the scalar reference. A null function
// pointer means "scalar only".
//
// This header is included by translation units compiled with a fixed ISA
// (-mavx2, /arch:AVX2, ...). It must stay free of inline functions and C++
// library headers so wide-encoded copies never leak into the rest of the binary.

#ifndef VCM_SIMD_H
#define VCM_SIMD_H

#include <stdint.h>
#include <stddef.h>

typedef int (*VcmAffineClampFloatRowFn)(const float *src, float *dst, int width,
                                        float mul, float add, float lo,
                                        float hi);
typedef int (*VcmMulFloatRowFn)(const float *src, const float *wt, float *dst,
                                int width);
typedef int (*VcmComplexMulRealRowFn)(const float *cpx, const float *gain,
                                      float *dst, int count);
typedef int (*VcmConvolveHFloatRowFn)(const float *src, const float *kern,
                                      int ksize, float *dst, int width);
typedef int (*VcmBlendFloatRowFn)(const float *a, const float *b, float *dst,
                                  int width, float alpha);
typedef int (*VcmAbsDiffFloatRowFn)(const float *a, const float *b, float *dst,
                                    int width);
typedef int (*VcmScaleU8ToFloatRowFn)(const uint8_t *src, float *dst, int width,
                                      float scale);
typedef int (*VcmScaleFloatToU8RowFn)(const float *src, uint8_t *dst, int width,
                                      float scale, float offset);

// Scalar reference implementations (also used for row tails).
void VcmAffineClampFloatRowScalar(const float *src, float *dst, int width,
                                  float mul, float add, float lo, float hi);
void VcmMulFloatRowScalar(const float *src, const float *wt, float *dst,
                          int width);
void VcmComplexMulRealRowScalar(const float *cpx, const float *gain, float *dst,
                                int count);
void VcmConvolveHFloatRowScalar(const float *src, const float *kern, int ksize,
                                float *dst, int width);
void VcmBlendFloatRowScalar(const float *a, const float *b, float *dst,
                            int width, float alpha);
void VcmAbsDiffFloatRowScalar(const float *a, const float *b, float *dst,
                              int width);
void VcmScaleU8ToFloatRowScalar(const uint8_t *src, float *dst, int width,
                                float scale);
void VcmScaleFloatToU8RowScalar(const float *src, uint8_t *dst, int width,
                                float scale, float offset);

struct VcmKernels {
    const char *name;
    VcmAffineClampFloatRowFn affineClampFloatRow;
    VcmMulFloatRowFn mulFloatRow;
    VcmComplexMulRealRowFn complexMulRealRow;
    VcmConvolveHFloatRowFn convolveHFloatRow;
    VcmBlendFloatRowFn blendFloatRow;
    VcmAbsDiffFloatRowFn absDiffFloatRow;
    VcmScaleU8ToFloatRowFn scaleU8ToFloatRow;
    VcmScaleFloatToU8RowFn scaleFloatToU8Row;
};

// Selects the best kernel table supported by the current CPU.
const VcmKernels *VcmSelectKernels();

// Convenience full-row wrappers (SIMD body + scalar tail).
void VcmAffineClampFloatRow(const float *src, float *dst, int width, float mul,
                            float add, float lo, float hi);
void VcmMulFloatRow(const float *src, const float *wt, float *dst, int width);
void VcmComplexMulRealRow(const float *cpx, const float *gain, float *dst,
                          int count);
void VcmConvolveHFloatRow(const float *src, const float *kern, int ksize,
                          float *dst, int width);
void VcmBlendFloatRow(const float *a, const float *b, float *dst, int width,
                      float alpha);
void VcmAbsDiffFloatRow(const float *a, const float *b, float *dst, int width);
void VcmScaleU8ToFloatRow(const uint8_t *src, float *dst, int width,
                          float scale);
void VcmScaleFloatToU8Row(const float *src, uint8_t *dst, int width,
                          float scale, float offset);

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
int VcmAffineClampFloatRowAvx(const float *src, float *dst, int width,
                              float mul, float add, float lo, float hi);
int VcmMulFloatRowAvx(const float *src, const float *wt, float *dst, int width);
int VcmComplexMulRealRowAvx(const float *cpx, const float *gain, float *dst,
                            int count);
int VcmConvolveHFloatRowAvx(const float *src, const float *kern, int ksize,
                            float *dst, int width);
int VcmBlendFloatRowAvx(const float *a, const float *b, float *dst, int width,
                        float alpha);
int VcmAbsDiffFloatRowAvx(const float *a, const float *b, float *dst,
                          int width);

int VcmAffineClampFloatRowAvx2(const float *src, float *dst, int width,
                               float mul, float add, float lo, float hi);
int VcmMulFloatRowAvx2(const float *src, const float *wt, float *dst,
                       int width);
int VcmComplexMulRealRowAvx2(const float *cpx, const float *gain, float *dst,
                             int count);
int VcmConvolveHFloatRowAvx2(const float *src, const float *kern, int ksize,
                             float *dst, int width);
int VcmBlendFloatRowAvx2(const float *a, const float *b, float *dst, int width,
                         float alpha);
int VcmAbsDiffFloatRowAvx2(const float *a, const float *b, float *dst,
                           int width);
int VcmScaleU8ToFloatRowAvx2(const uint8_t *src, float *dst, int width,
                              float scale);
int VcmScaleFloatToU8RowAvx2(const float *src, uint8_t *dst, int width,
                              float scale, float offset);
#endif

#if defined(__aarch64__) || defined(_M_ARM64)
int VcmAffineClampFloatRowNeon(const float *src, float *dst, int width,
                               float mul, float add, float lo, float hi);
int VcmMulFloatRowNeon(const float *src, const float *wt, float *dst,
                       int width);
int VcmComplexMulRealRowNeon(const float *cpx, const float *gain, float *dst,
                             int count);
int VcmConvolveHFloatRowNeon(const float *src, const float *kern, int ksize,
                             float *dst, int width);
int VcmBlendFloatRowNeon(const float *a, const float *b, float *dst, int width,
                         float alpha);
int VcmAbsDiffFloatRowNeon(const float *a, const float *b, float *dst,
                           int width);
int VcmScaleU8ToFloatRowNeon(const uint8_t *src, float *dst, int width,
                              float scale);
int VcmScaleFloatToU8RowNeon(const float *src, uint8_t *dst, int width,
                              float scale, float offset);
#endif

#endif // VCM_SIMD_H
