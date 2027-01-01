# Source review coverage

This review follows commit `55b43c0`. All 61 files in `src/` have received a complete source read, including the legacy helper implementations. Each entry records the functions, callers, sample formats, bounds and ownership inspected. The build and test files have also been reviewed. The verification results below describe the executed checks and their platform scope.

## Plugin sources

- [x] `src/Circles.cpp` — RGB order, chroma coordinates, circle arithmetic and instance ownership.
- [x] `src/colorBox.cpp` — format selection, box dimensions, cached frames and bounded color conversions.
- [x] `src/colorconverter.h` — conversion callers, signed chroma differences, output ranges, declarations and byte-order macros.
- [x] `src/ConvertBGRforInput.h` — integer and float planar RGB order and YUV conversion callers.
- [x] `src/Dejitter.cpp` — defaults, shift bounds, sync width, chroma fill and finite thresholds.
- [x] `src/F1QClean.cpp` — both public constructors, frequency ranges, sorting, float chroma, buffers and partial plans.
- [x] `src/F1Quiver.cpp` — filter parsing, test rows, spectrum allocation, transforms and failure cleanup.
- [x] `src/F2QBokeh.cpp` — zero padding, RGB detection, second-clip scheduling, grid LUTs and FFT ownership.
- [x] `src/F2QFilters.h` — specification dispatch, dimensions, array traversal and the existing filter formulas.
- [x] `src/F2QLimit.cpp` — specifications, local grids, warning paths and partial FFT plan cleanup.
- [x] `src/F2Quiver.cpp` — parameter/default paths, spectrum panels, ruler bounds, LUTs and FFT lifetime.
- [x] `src/F2QuiverFilters.h` — legacy formulas and traversal. Compiled in the helper test's legacy namespace.
- [x] `src/F2QuiverSpectralDisplay.h` — spectrum normalization, panel dimensions, ruler writes and callers.
- [x] `src/Factorize.cpp` — legacy FFT dimension factorization, caller preconditions and inclusion status.
- [x] `src/fftwlite.h` — FFTW types, declarations and static/dynamic binding selection.
- [x] `src/fillPlaneWithVal.h` — row traversal, sample strides and all fill callers.
- [x] `src/Fisheye.cpp` — full-circle dispatch, projection ranges, LUT initialization, borders, interpolation and cleanup.
- [x] `src/FisheyeMethods.h` — projection methods, trigonometric domains and output-radius conversion.
- [x] `src/FisheyePart.cpp` — partial-circle LUTs, mapped coordinates, every-pixel output and interpolation margins.
- [x] `src/FourFoldSymmetricMarking.h` — symmetric offsets, interpolation callers and destination paint bounds.
- [x] `src/FQBlur.cpp` — luma/chroma FFT dimensions, PSFs, shared buffers and partial allocation/plan failures.
- [x] `src/FQCorrelation.cpp` — two inputs, search bounds, text lifetime, out-of-order frames and dynamic-library release.
- [x] `src/FQDomainHelper.h` — dimension helpers, filter builders, padding, output clamps, PSFs and Hamming window traversal.
- [x] `src/FQSharp.cpp` — plane masks, format/finite-parameter validation, PSF inversion, Hamming inclusion and FFT lifetime.
- [x] `src/FQSharphelper.cpp` — legacy declarations, template instantiation, zero-length PSF, fractional output and window traversal.
- [x] `src/Grid.cpp` — all styles, planar colors, subsampling, small frames and parameter ranges.
- [x] `src/GridHelper.cpp` — dash tails, tick extents, coordinate offsets and conversion callers.
- [x] `src/hammingCodeInsert.cpp` — both inclusion sites, FFT buffer shapes, inverse/forward execution and scaling.
- [x] `src/interpolationMethods.h` — coefficient generation, allocation failures, interpolation taps, quantiles and integer NaN clamps.
- [x] `src/Jitter.cpp` — default type, speed, static mode, waveform indexing, shifts and frame references.
- [x] `src/Mean.cpp` — neighborhood offsets, sample formats, negative float chroma and frame-error cleanup.
- [x] `src/modAmplitude.cpp` — segmentation inputs, typed scratch ownership, plane strides, sorting and allocation exceptions.
- [x] `src/modBokeh.cpp` — reference frame, circular LUT, selected RGB detection and small-frame processing.
- [x] `src/modFan.cpp` — moving window, edge decisions, formats and public tolerance types.
- [x] `src/modGBlur.cpp` — kernel normalization, separate convolution input/output, full window bounds and scratch lifetime.
- [x] `src/modHistogram.cpp` — modes, reference ownership, table parsing, formats and output tile coverage.
- [x] `src/modHistogramHelper.cpp` — histogram indexing, CDF normalization, matching and sample-count arithmetic.
- [x] `src/modMBlur.cpp` — all kernel types, centering, chroma scaling, margins and parameter validation.
- [x] `src/modMedian.cpp` — adaptive rings, extrema lengths, median selection, plane masks and LUT lifetime.
- [x] `src/modNeural.cpp` — training and inference loops, RGB selection, model precision, parsing and exception cleanup.
- [x] `src/modSaltPepper.cpp` — neighbor thresholds, unsigned arithmetic, plane modes and float chroma tolerance.
- [x] `src/modVariance.cpp` — reference rectangles, chroma extents, statistics, valid window endpoints and frame errors.
- [x] `src/modVeed.cpp` — kernel normalization, separable passes, limits, planes and allocation cleanup.
- [x] `src/moveDeBarrel.cpp` — coefficients, LUT layout, initialized output, float shifts and coefficient failures.
- [x] `src/moveReform.cpp` — projection callers, fractional translation, subsampling, output coverage and interpolation allocation.
- [x] `src/moveRotate.cpp` — angle normalization, finite arithmetic, negative fractional coordinates and interpolation ownership.
- [x] `src/Pattern.cpp` — all generator types, colors, wavelength defaults, float RGB spikes and coordinate arithmetic.
- [x] `src/ReformHelper.cpp` — legacy declarations, nearest-point sampling and interpolation callers.
- [x] `src/spotlightDim.h` — dimming conversions, spotlight bounds, subsampling and wide radius arithmetic.
- [x] `src/Squircles.h` — normalized coordinate domains and the Fisheye square-to-disc caller.
- [x] `src/statsAndOffsets.h` — symmetric linear offsets, rectangular/circular grids and mean accumulation.
- [x] `src/StepFilter.cpp` — global/local corrections, boost, zero means, limits and window coverage.
- [x] `src/UnitSq2Quad_matrix.cpp` — perspective coefficients, inverse, singular inputs and finite results.
- [x] `src/vcm.cpp` — inclusion graph and all 32 API v4 registrations, including argument types.
- [x] `src/vcm_neon.cpp` — vector widths, loads/stores, tails, conversion semantics and scalar NaN fallback.
- [x] `src/vcm_simd.cpp` — out-of-line scalar references, OS/CPU feature checks, dispatch and all row wrappers.
- [x] `src/vcm_simd.h` — kernel signatures, ISA declarations and full-row contracts.
- [x] `src/vcm_vs4_compat.h` — allocation ownership, binding macros, dynamic-library lifetime and planner serialization.
- [x] `src/vcm_x86_avx.cpp` — all vector bodies, alignment, arithmetic order and scalar NaN fallback.
- [x] `src/vcm_x86_avx2.cpp` — all vector bodies, byte conversion packing, tails and scalar NaN fallback.
- [x] `src/WSSegment.cpp` — sorted runs, NaNs, edge neighbors, queues and pointer-to-coordinate conversion.

## Build and tests

- [x] `build.bat` — MSVC environment, static FFTW, runtime selection and incremental build/test entry point.
- [x] `meson.build` — separate ISA libraries, strict FP flags, static/dynamic dependencies, installation and both native tests.
- [x] `meson_options.txt` — option defaults and their consumers.
- [x] `pyproject.toml` — Meson packaging metadata, wheel arguments and dependencies.
- [x] `.github/workflows/build.yml` — platform matrix, FFTW build flags, native tests, wheel tests and packaging.
- [x] `test/test_kernels.cpp` — bit-pattern comparison, each supported host ISA, wrappers, guards and exceptional samples.
- [x] `test/test_helpers.cpp` — projection, offsets, Hamming window, color conversion, dimming and legacy template regressions.
- [x] `test/test_vcm.py` — all registered filters and runtime regressions through the Python API.

## Dependencies and references

- [x] `vapoursynth/VapourSynth4.h` — API v4 declarations, frame/node ownership, map errors and scheduling contracts.
- [x] `vapoursynth/VSHelper4.h` — format checks, saturated integers, aligned allocation and plane copying.

The FFTW archive's CMake integration and API bindings were inspected. A GCC AVX2 flag failure was reproduced and corrected in both Linux CI build paths. FFTW's internal transform implementations remain outside this project-source review. The bundled API v3 DLL and HTML documentation supplied behavioral and parameter references.

`Factorize.cpp`, `FQSharphelper.cpp`, `F2QuiverFilters.h` and `ReformHelper.cpp` are legacy variants outside the plugin's active inclusion graph. The helper test compiles them in a separate namespace and exercises the corrected legacy input/output templates. `hammingCodeInsert.cpp` is included inside both active FFT filter initializers.

## Verification

- MSVC C++17 `/MT` static-FFTW build passed through `build.bat`. Meson passed both native tests, 2/2.
- Scalar, automatic dispatch, AVX and AVX2 passed bit-pattern comparisons within each MSVC and GCC/MinGW build on the Windows x86-64 host. MSVC uses `/fp:precise`. GCC uses `-ffp-contract=off`, including release `-O3` checks. Scalar references stay out of line with auto-vectorization disabled. Cases cover widths 0–131, aligned and offset buffers, scalar tails, output guards, in-place complex multiplication, rounding boundaries, signed zero, subnormals, infinities and quiet NaNs.
- The complete VapourSynth runtime suite passed with the explicitly loaded local DLL. It covers all 32 registrations, spatial calculations, generator defaults, plane selection, geometry, histogram modes, Neural models, all nine FFT filters, invalid formats and nonfinite parameters.
- A temporary MSVC AddressSanitizer harness called all 32 constructors using a mocked VSAPI. It also covered matching Hist, subsampled Median/F2QBlur, full-circle Fisheye, reference-clip Amp and Lanczos DeBarrel. All 155 success/failure trials passed while tracking instance allocations, aligned buffers, FFTW buffers/plans, node references and fetched frames. This harness injects C/aligned/FFTW allocation and plan failures. The helper regressions also passed under AddressSanitizer.
- GCC/MinGW passed plugin translation-unit syntax checks and ran both native test executables successfully. FFTW AVX2 DFT/RDFT codelets compiled with the combined `-mavx2 -mfma` flags after the original single-flag failure was reproduced.

Linux, macOS and AArch64 execution, NEON bit-pattern results, wheel installation, exhaustive allocation/exception injection and full FFTW internal arithmetic review remain pending. Historical conversion and unused-variable compiler warnings are still present.
