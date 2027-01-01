// Regression checks for shared math and legacy helpers outside the plugin graph.
#define _USE_MATH_DEFINES
#include <array>
#include <cstdio>
#include <vector>
#include "vcm_vs4_compat.h"
#include "colorconverter.h"
#include "ConvertBGRforInput.h"
#include "interpolationMethods.h"
#include "FourFoldSymmetricMarking.h"
#include "statsAndOffsets.h"
#include "UnitSq2Quad_matrix.cpp"
#include "spotlightDim.h"
#define NYQUIST 512
#include "FQDomainHelper.h"

namespace legacy {
#include "Factorize.cpp"
#include "FQSharphelper.cpp"
#include "F2QuiverFilters.h"
#include "ReformHelper.cpp"
}

static int failures = 0;

static void check(bool condition, const char *name) {
    if (!condition) {
        std::fprintf(stderr, "FAIL %s\n", name);
        ++failures;
    }
}

static void testProjection() {
    float quad[4][2] = {{0.1f, 0.2f}, {0.9f, 0.1f}, {0.8f, 0.8f}, {0.2f, 0.9f}};
    float matrix[3][3], inverse[3][3];
    check(UnitSq2Quad(matrix, inverse, quad) == 0, "perspective matrix creation");
    const float corners[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    for (int i = 0; i < 4; ++i) {
        const float u = corners[i][0], v = corners[i][1];
        const float z = u * matrix[0][2] + v * matrix[1][2] + matrix[2][2];
        const float x = (u * matrix[0][0] + v * matrix[1][0] + matrix[2][0]) / z;
        const float y = (u * matrix[0][1] + v * matrix[1][1] + matrix[2][1]) / z;
        check(std::fabs(x - quad[i][0]) < 1e-6f && std::fabs(y - quad[i][1]) < 1e-6f,
              "perspective corner mapping");
        const float iz = x * inverse[0][2] + y * inverse[1][2] + inverse[2][2];
        check(std::fabs((x * inverse[0][0] + y * inverse[1][0] + inverse[2][0]) / iz - u) < 1e-6f,
              "inverse perspective x");
        check(std::fabs((x * inverse[0][1] + y * inverse[1][1] + inverse[2][1]) / iz - v) < 1e-6f,
              "inverse perspective y");
    }
    quad[0][0] = std::numeric_limits<float>::infinity();
    check(UnitSq2Quad(matrix, inverse, quad) == -1, "nonfinite projection rejection");
}

static void testOffsetsAndWindow() {
    int offsets[201];
    for (int x : {-5, -2, 0, 2, 5}) {
        for (int y : {-5, -1, 0, 1, 5}) {
            const int count = makeLinearLUT(offsets, 64, x, y);
            for (int i = 0; i < count; ++i)
                check(offsets[i] == -offsets[count - 1 - i], "symmetric motion offsets");
        }
    }
    std::vector<int> repeatedOffsets(40401, 0);
    const uint16_t white = 65535;
    check(getMeanValue(&white, repeatedOffsets.data(), (int)repeatedOffsets.size()) == white,
          "16-bit mean accumulation");

    for (int radius : {0, 3}) {
        std::array<float, 17 * 19> window;
        window.fill(1.0f);
        F2QhammingWindowing(window.data(), 17, 17, 19, radius);
        for (int h = 0; h < 19; ++h) {
            for (int w = 0; w < 17; ++w) {
                const int square = (h - 9) * (h - 9) + (w - 8) * (w - 8);
                const float expected = square > radius * radius ? 0.0f
                    : radius == 0 ? 1.0f : (float)(0.46 + 0.54 * std::cos(M_PI * std::sqrt((float)square) / radius));
                check(window[h * 17 + w] == expected, "window axes and outer edges");
            }
        }
    }
}

static void testColorsAndBounds() {
    check(RGB2BGR(0x123456) == 0x563412, "RGB byte-order macro");
    const uint8_t redYuv[] = {81, 90, 240};
    uint8_t bgr[3];
    YUV8BGR(bgr, redYuv);
    check(bgr[2] >= 250 && bgr[0] <= 1 && bgr[1] <= 1, "signed chroma subtraction");
    uint8_t extremeYuv[] = {0, 0, 0};
    BGRfromYUV(bgr, extremeYuv);
    check(bgr[0] == 0 && bgr[2] == 0, "bounded 8-bit color conversion");
    const uint16_t highDepthYuv[] = {0, 0, 0};
    uint16_t highDepthBgr[3];
    YUV16BGR(highDepthBgr, highDepthYuv, 10);
    check(highDepthBgr[0] == 0 && highDepthBgr[2] == 0 && highDepthBgr[1] <= 1023,
          "bounded high-depth color conversion");
    float floatYuv[] = {1.0f, -0.5f, 0.5f};
    YUV_BGR8(bgr, floatYuv, 32);
    floatYuv[0] = std::numeric_limits<float>::quiet_NaN();
    YUV_BGR8(bgr, floatYuv, 32);
    check(Clamp(floatYuv[0], (uint8_t)0, (uint8_t)255) == 0, "NaN integer clamp");

    VSVideoFormat format{};
    format.colorFamily = cfRGB;
    format.bytesPerSample = 4;
    format.bitsPerSample = 32;
    alignas(float) uint8_t color[16];
    const uint8_t redBgr[] = {0, 0, 255};
    convertBGRforInputFormat(color, redBgr, &format);
    const float *rgb = reinterpret_cast<const float *>(color);
    check(rgb[0] == 1.0f && rgb[1] == 0.0f && rgb[2] == 0.0f, "RGB planar channel order");

    std::array<uint8_t, 121> canvas{};
    paint4FoldSymIfChecks(canvas.data() + 24, 11, 1, 5, 5, 2, 2, 4, 4, 0, 0, (uint8_t)255);
    check(std::all_of(canvas.begin(), canvas.end(), [](uint8_t value) { return value == 0; }),
          "paint bounds use destination coordinates");
    paint4FoldSymIfChecks(canvas.data() + 24, 11, 1, 5, 5, 2, 2, 1, 1, 20, 20, (uint8_t)255);
    check(std::count(canvas.begin(), canvas.end(), 255) == 4, "valid symmetric paint");

    const uint8_t source[] = {0, 16, 235};
    uint8_t dimmed[3];
    dimplaneYUV(dimmed, source, 3, 3, 1, 0.75f, (uint8_t)16);
    check(dimmed[0] == 4 && dimmed[1] == 16 && dimmed[2] == 180,
          "dim YUV below the luma offset");
    const uint8_t bright[] = {255, 255, 255, 255};
    uint8_t spot[4] = {};
    RGBspotLight(spot, bright, 2, 1, 1, 0, 2, 2, (uint8_t)25);
    check(spot[3] == 25, "RGB spotlight final row and column");
    YUVspotLight(spot, bright, 2, 1, 1, 0, 2, 2, 0, 0, (uint8_t)128, (uint8_t)200);
    check(spot[3] == 227, "YUV spotlight final row and column");
}

static void testLegacyHelpers() {
    std::array<float, 25> psf;
    check(legacy::DrawPSF(psf.data(), true, 0, 0, 5, 5) == 1 && psf[12] == 1.0f,
          "legacy zero-length PSF");
    const float values[] = {0.25f, 0.5f, 0.75f};
    float padded[16], output[3];
    legacy::getRealInput(padded, values, 3, 3, 1, 4, 8, 2, false);
    check(padded[0] == 0.25f && padded[2] == 0.75f && padded[7] == 0 && padded[15] == 0,
          "legacy input padding");
    legacy::getRealOutput(padded, output, 3, 3, 1, 8, 4, true, 0.0f, 1.0f);
    check(output[0] == 0.25f && output[1] == 0.5f, "legacy fractional output");
}

int main() {
    testProjection();
    testOffsetsAndWindow();
    testColorsAndBounds();
    testLegacyHelpers();
    if (failures) return 1;
    std::printf("All VCM helper regression tests PASSED.\n");
    return 0;
}
