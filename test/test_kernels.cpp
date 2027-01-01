// Compare every host-supported SIMD implementation and the public dispatch
// wrappers with the scalar reference, including tails and exceptional samples.

#include "vcm_simd.h"
#include <array>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>

static int failures = 0;
static const int capacity = 320;
using FloatBuffer = std::array<float, capacity>;
using ByteBuffer = std::array<uint8_t, capacity>;

static uint32_t floatBits(float value) {
    uint32_t bits;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static float fromBits(uint32_t bits) {
    float value;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

template <typename T>
static void checkBuffer(const char *operation, const std::array<T, capacity> &ref,
                        const std::array<T, capacity> &got) {
    for (int i = 0; i < capacity; ++i) {
        if (std::memcmp(&ref[i], &got[i], sizeof(T)) != 0) {
            std::fprintf(stderr, "FAIL %s[%d]: ref=0x%08x got=0x%08x\n",
                         operation, i, static_cast<unsigned>(ref[i]),
                         static_cast<unsigned>(got[i]));
            ++failures;
            return;
        }
    }
}

template <>
void checkBuffer<float>(const char *operation, const FloatBuffer &ref,
                         const FloatBuffer &got) {
    for (int i = 0; i < capacity; ++i) {
        if (floatBits(ref[i]) != floatBits(got[i])) {
            std::fprintf(stderr, "FAIL %s[%d]: ref=0x%08x got=0x%08x\n",
                         operation, i, floatBits(ref[i]), floatBits(got[i]));
            ++failures;
            return;
        }
    }
}

template <typename Tail>
static void finishRow(int done, int width, Tail scalarTail) {
    if (done < 0 || done > width) {
        std::fprintf(stderr, "FAIL invalid SIMD prefix %d for width %d\n", done, width);
        ++failures;
        return;
    }
    scalarTail(done);
}

// Adapters let the same checks exercise the normal public entry points.
static const VcmKernels wrappers = {
    "dispatch",
    [](const float *s, float *d, int w, float m, float a, float lo, float hi) {
        VcmAffineClampFloatRow(s, d, w, m, a, lo, hi);
        return w;
    },
    [](const float *s, const float *g, float *d, int w) {
        VcmMulFloatRow(s, g, d, w);
        return w;
    },
    [](const float *s, const float *g, float *d, int w) {
        VcmComplexMulRealRow(s, g, d, w);
        return w;
    },
    [](const float *s, const float *k, int n, float *d, int w) {
        VcmConvolveHFloatRow(s, k, n, d, w);
        return w;
    },
    [](const float *a, const float *b, float *d, int w, float alpha) {
        VcmBlendFloatRow(a, b, d, w, alpha);
        return w;
    },
    [](const float *a, const float *b, float *d, int w) {
        VcmAbsDiffFloatRow(a, b, d, w);
        return w;
    },
    [](const uint8_t *s, float *d, int w, float scale) {
        VcmScaleU8ToFloatRow(s, d, w, scale);
        return w;
    },
    [](const float *s, uint8_t *d, int w, float scale, float offset) {
        VcmScaleFloatToU8Row(s, d, w, scale, offset);
        return w;
    }
};

static void testKernels(const VcmKernels &kernels) {
    std::printf("Testing %s\n", kernels.name);
    const int initialFailures = failures;
    const int widths[] = {0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 23,
                          31, 32, 33, 63, 64, 65, 127, 128, 131};
    const uint32_t special[] = {
        0x00000000, 0x80000000, 0x00000001, 0x80000001,
        0x007fffff, 0x00800000, 0x7f7fffff, 0xff7fffff,
        0x7f800000, 0xff800000, 0x7fc12345, 0xffc23456,
        0x3f800001, 0xbf800001, 0x3effffff, 0x3f000001
    };

    for (int scenario = 0; scenario < 3; ++scenario) {
        alignas(32) FloatBuffer a, b, complex;
        alignas(32) ByteBuffer bytes;
        for (int i = 0; i < capacity; ++i) {
            a[i] = (static_cast<float>(i * 37 % 256) - 100.0f) * 0.03125f;
            b[i] = (static_cast<float>(i * 53 % 256) + 1.0f) * 0.015625f;
            if (scenario == 1) {
                a[i] = fromBits(special[i % 16]);
                b[i] = fromBits(special[(i * 5 + 3) % 16]);
            } else if (scenario == 2) {
                a[i] = (i % 259 - 2) + (i % 2 ? 0.49998474f : 0.50001526f);
            }
            complex[i] = a[i];
            bytes[i] = static_cast<uint8_t>((i * 29 + 11) & 255);
        }

        for (int offset : {0, 1, 3, 7}) {
            for (int width : widths) {
                alignas(32) FloatBuffer ref, got;
                ref.fill(-12345.0f);
                got = ref;
                ByteBuffer byteRef, byteGot;
                byteRef.fill(0xa5);
                byteGot = byteRef;
                const float *src = a.data() + offset;
                const float *gain = b.data() + offset;
                float *expected = ref.data() + offset;
                float *actual = got.data() + offset;
                const int before = failures;

                VcmAffineClampFloatRowScalar(src, expected, width, 1.3f, -0.2f, -1.0f, 1.5f);
                int done = kernels.affineClampFloatRow
                    ? kernels.affineClampFloatRow(src, actual, width, 1.3f, -0.2f, -1.0f, 1.5f) : 0;
                finishRow(done, width, [&](int n) {
                    VcmAffineClampFloatRowScalar(src + n, actual + n, width - n, 1.3f, -0.2f, -1.0f, 1.5f);
                });
                checkBuffer("affineClamp", ref, got);

                VcmMulFloatRowScalar(src, gain, expected, width);
                done = kernels.mulFloatRow ? kernels.mulFloatRow(src, gain, actual, width) : 0;
                finishRow(done, width, [&](int n) {
                    VcmMulFloatRowScalar(src + n, gain + n, actual + n, width - n);
                });
                checkBuffer("mul", ref, got);

                for (float alpha : {0.0f, 0.35f, 1.0f}) {
                    VcmBlendFloatRowScalar(src, gain, expected, width, alpha);
                    done = kernels.blendFloatRow ? kernels.blendFloatRow(src, gain, actual, width, alpha) : 0;
                    finishRow(done, width, [&](int n) {
                        VcmBlendFloatRowScalar(src + n, gain + n, actual + n, width - n, alpha);
                    });
                    checkBuffer("blend", ref, got);
                }

                VcmAbsDiffFloatRowScalar(src, gain, expected, width);
                done = kernels.absDiffFloatRow ? kernels.absDiffFloatRow(src, gain, actual, width) : 0;
                finishRow(done, width, [&](int n) {
                    VcmAbsDiffFloatRowScalar(src + n, gain + n, actual + n, width - n);
                });
                checkBuffer("absDiff", ref, got);

                const uint8_t *byteSrc = bytes.data() + offset;
                VcmScaleU8ToFloatRowScalar(byteSrc, expected, width, 1.0f / 255.0f);
                done = kernels.scaleU8ToFloatRow ? kernels.scaleU8ToFloatRow(byteSrc, actual, width, 1.0f / 255.0f) : 0;
                finishRow(done, width, [&](int n) {
                    VcmScaleU8ToFloatRowScalar(byteSrc + n, actual + n, width - n, 1.0f / 255.0f);
                });
                checkBuffer("u8ToFloat", ref, got);

                for (float scale : {1.0f, 50.0f}) {
                    uint8_t *expectedBytes = byteRef.data() + offset;
                    uint8_t *actualBytes = byteGot.data() + offset;
                    VcmScaleFloatToU8RowScalar(src, expectedBytes, width, scale, 0.0f);
                    done = kernels.scaleFloatToU8Row ? kernels.scaleFloatToU8Row(src, actualBytes, width, scale, 0.0f) : 0;
                    finishRow(done, width, [&](int n) {
                        VcmScaleFloatToU8RowScalar(src + n, actualBytes + n, width - n, scale, 0.0f);
                    });
                    checkBuffer("floatToU8", byteRef, byteGot);
                }

                for (int size : {0, 1, 5}) {
                    const float kernel[] = {0.0625f, 0.25f, 0.375f, 0.25f, 0.0625f};
                    VcmConvolveHFloatRowScalar(src, kernel, size, expected, width);
                    done = kernels.convolveHFloatRow ? kernels.convolveHFloatRow(src, kernel, size, actual, width) : 0;
                    finishRow(done, width, [&](int n) {
                        VcmConvolveHFloatRowScalar(src + n, kernel, size, actual + n, width - n);
                    });
                    checkBuffer("convolveH", ref, got);
                }

                const float *complexSrc = complex.data() + offset;
                VcmComplexMulRealRowScalar(complexSrc, gain, expected, width);
                done = kernels.complexMulRealRow ? kernels.complexMulRealRow(complexSrc, gain, actual, width) : 0;
                finishRow(done, width, [&](int n) {
                    VcmComplexMulRealRowScalar(complexSrc + 2 * n, gain + n, actual + 2 * n, width - n);
                });
                checkBuffer("complexMulReal", ref, got);

                // FFT filters multiply their complex buffer in place.
                ref = complex;
                got = complex;
                VcmComplexMulRealRowScalar(ref.data() + offset, gain, expected, width);
                done = kernels.complexMulRealRow ? kernels.complexMulRealRow(actual, gain, actual, width) : 0;
                finishRow(done, width, [&](int n) {
                    VcmComplexMulRealRowScalar(actual + 2 * n, gain + n, actual + 2 * n, width - n);
                });
                checkBuffer("complexMulReal in place", ref, got);

                if (failures != before) {
                    std::fprintf(stderr, "level=%s scenario=%d width=%d offset=%d\n",
                                 kernels.name, scenario, width, offset);
                    return;
                }
            }
        }
    }
    if (failures == initialFailures)
        std::printf("%s bit-exact checks PASSED\n", kernels.name);
}

int main() {
    const VcmKernels *selected = VcmSelectKernels();
    std::printf("Selected SIMD level: %s\n", selected->name);
    const VcmKernels scalar = {"C", nullptr, nullptr, nullptr, nullptr,
                              nullptr, nullptr, nullptr, nullptr};
    std::vector<const VcmKernels *> levels = {&scalar, &wrappers};

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
    const VcmKernels avx = {"AVX", VcmAffineClampFloatRowAvx,
        VcmMulFloatRowAvx, VcmComplexMulRealRowAvx, VcmConvolveHFloatRowAvx,
        VcmBlendFloatRowAvx, VcmAbsDiffFloatRowAvx, nullptr, nullptr};
    if (std::strcmp(selected->name, "AVX2") == 0)
        levels.push_back(&avx);
#endif
    if (std::strcmp(selected->name, "C") != 0)
        levels.push_back(selected);
    for (const VcmKernels *kernels : levels)
        testKernels(*kernels);

    if (failures) {
        std::fprintf(stderr, "%d test(s) FAILED.\n", failures);
        return 1;
    }
    std::printf("All VCM SIMD kernel tests PASSED.\n");
    return 0;
}
