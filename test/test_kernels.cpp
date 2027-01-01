// Host-independent SIMD kernel test: verifies every kernel level supported by
// the current CPU against the scalar reference implementation across aligned and
// unaligned (tail) lengths.

#include "vcm_simd.h"
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <vector>

static bool nearEq(float a, float b, float eps = 1e-6f) {
    return std::fabs(a - b) <= eps;
}

static int failures = 0;

static void checkFloatVec(const char *name, const std::vector<float> &ref,
                          const std::vector<float> &got, float eps = 1e-6f) {
    if (ref.size() != got.size()) {
        std::fprintf(stderr, "FAIL %s: size mismatch\n", name);
        ++failures;
        return;
    }
    for (size_t i = 0; i < ref.size(); ++i) {
        if (!nearEq(ref[i], got[i], eps)) {
            std::fprintf(stderr, "FAIL %s[%zu]: ref=%.8f got=%.8f\n", name, i,
                         ref[i], got[i]);
            ++failures;
            return;
        }
    }
}

static void checkU8Vec(const char *name, const std::vector<uint8_t> &ref,
                       const std::vector<uint8_t> &got) {
    for (size_t i = 0; i < ref.size(); ++i) {
        if (ref[i] != got[i]) {
            std::fprintf(stderr, "FAIL %s[%zu]: ref=%u got=%u\n", name, i,
                         ref[i], got[i]);
            ++failures;
            return;
        }
    }
}

int main() {
    const VcmKernels *k = VcmSelectKernels();
    std::printf("Selected SIMD level: %s\n", k->name);

    const int widths[] = {1, 3, 4, 7, 8, 9, 15, 16, 23, 64, 131};
    for (int w : widths) {
        std::vector<float> a(w), b(w), ref(w), got(w);
        std::vector<uint8_t> u8in(w), u8ref(w), u8got(w);
        for (int i = 0; i < w; ++i) {
            a[i] = (static_cast<float>(i * 37 % 256) - 100.0f) * 0.03125f;
            b[i] = (static_cast<float>(i * 53 % 256) + 1.0f) * 0.015625f;
            u8in[i] = static_cast<uint8_t>((i * 29 + 11) & 0xFF);
        }

        // AffineClamp
        VcmAffineClampFloatRowScalar(a.data(), ref.data(), w, 1.3f, -0.2f,
                                     -1.0f, 1.5f);
        VcmAffineClampFloatRow(a.data(), got.data(), w, 1.3f, -0.2f, -1.0f,
                               1.5f);
        checkFloatVec("affineClamp", ref, got);

        // Mul
        VcmMulFloatRowScalar(a.data(), b.data(), ref.data(), w);
        VcmMulFloatRow(a.data(), b.data(), got.data(), w);
        checkFloatVec("mul", ref, got);

        // Blend
        VcmBlendFloatRowScalar(a.data(), b.data(), ref.data(), w, 0.35f);
        VcmBlendFloatRow(a.data(), b.data(), got.data(), w, 0.35f);
        checkFloatVec("blend", ref, got);

        // AbsDiff
        VcmAbsDiffFloatRowScalar(a.data(), b.data(), ref.data(), w);
        VcmAbsDiffFloatRow(a.data(), b.data(), got.data(), w);
        checkFloatVec("absDiff", ref, got);

        // ScaleU8ToFloat
        VcmScaleU8ToFloatRowScalar(u8in.data(), ref.data(), w, 1.0f / 255.0f);
        VcmScaleU8ToFloatRow(u8in.data(), got.data(), w, 1.0f / 255.0f);
        checkFloatVec("u8ToFloat", ref, got);

        // ScaleFloatToU8
        VcmScaleFloatToU8RowScalar(a.data(), u8ref.data(), w, 50.0f, 128.0f);
        VcmScaleFloatToU8Row(a.data(), u8got.data(), w, 50.0f, 128.0f);
        checkU8Vec("floatToU8", u8ref, u8got);

        // ComplexMulReal
        std::vector<float> cpx(w * 2), cref(w * 2), cgot(w * 2);
        for (int i = 0; i < w * 2; ++i)
            cpx[i] = static_cast<float>((i * 19) % 100) * 0.1f - 5.0f;
        VcmComplexMulRealRowScalar(cpx.data(), b.data(), cref.data(), w);
        VcmComplexMulRealRow(cpx.data(), b.data(), cgot.data(), w);
        checkFloatVec("complexMulReal", cref, cgot);

        // ConvolveH
        const int ksize = 5;
        const float kern[ksize] = {0.0625f, 0.25f, 0.375f, 0.25f, 0.0625f};
        std::vector<float> padded(w + ksize, 0.25f);
        for (int i = 0; i < w; ++i) padded[i + 2] = a[i];
        VcmConvolveHFloatRowScalar(padded.data(), kern, ksize, ref.data(), w);
        VcmConvolveHFloatRow(padded.data(), kern, ksize, got.data(), w);
        checkFloatVec("convolveH", ref, got);
    }

    if (failures == 0) {
        std::printf("All VCM SIMD kernel tests PASSED.\n");
        return 0;
    }
    std::fprintf(stderr, "%d test(s) FAILED.\n", failures);
    return 1;
}
