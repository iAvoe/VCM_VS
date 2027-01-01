# VCM Port — Detailed Fix & Verification History

Full record of the review/hardening rounds for the API v3 → v4 port.
For a summary, see [../README.md](../README.md).

## Fixes Applied

File names refer to `src/`. The following sections record the fixes and their verification history.

### Round 1: Parameter validation & type safety

Several filters coerced `mapGetInt` results with `!!` — which defeats the range check that follows — or truncated the `int64` return to `int`, letting out-of-range values slip past validation.

- Removed `!!`, restored real range checks: `modVariance` (`uv`), `FQSharp` (`line`), `modAmplitude` (`connect4`).
- Switched to `int64ToIntS` so truncation cannot bypass the 0–N check:
  - `modSaltPepper` (`planes`), `modVeed` (`planes`)
  - `moveRotate` (`intq`), `moveReform` (`norm`, `q2r`)
  - `Grid` (colors), `Circles` (`rgb[]`)
- Added missing validation: `StepFilter`.
- Kept as intentionally lenient booleans — no downstream range check, so `!!` is a harmless boolean coercion:
  - `Jitter` `stat`, `Pattern` `spk`/`stat`, `moveReform` `soft`
  - `moveDeBarrel` `pin`/`test`, `modAmplitude` `useclip`

### Round 1: Filter logic, bounds & memory safety

- `modSaltPepper`: the `avg` default of `true` was being overridden by the `temp == 0` branch; restructured into an if / else-if / else chain.
- `Circles`: the `rgb[]` channel loop read a single index for all three channels; now indexed per channel (`i`).
- `modBokeh`: added a `circleLUT` NULL check in `bokehInit` (freeing `srcA`) and `free(d)` on the `count` error path — fixes a leak.
- `moveDeBarrel`: added an `xyAndQ` NULL check in `debarrelInit`.
- `modFan`: fixed a right-edge out-of-bounds read caused by the `op += span2 * kb` center offset.
- `modHistogram`: type handling, windowed-pass dimension-adequacy check, and `node[1]` release safety:
  - `node[1]` is NULL-initialized and freed on the create side — no double-free on the init error path.
- `Fisheye`: max16 shift. `modMBlur`: LUT. Also `modGBlur`, `Mean`, `moveReform` (default rect), and `Pattern`/`Grid` out-of-bounds.
- Frequency-domain filters & helpers hardened:
  - `F1QClean`, `F1Quiver`, `F2QBokeh`, `F2QLimit`, `F2Quiver`, `F2QuiverSpectralDisplay.h`
  - `FQBlur`, `FQCorrelation`, `FQDomainHelper.h`, `FQSharp`, `modNeural`
  - `interpolationMethods.h`, `statsAndOffsets.h`
- SIMD / dispatch: `vcm.cpp`, `vcm_simd.cpp`, `vcm_x86_avx.cpp`, `vcm_x86_avx2.cpp`, `vcm_neon.cpp`.

### Round 1: Undefined behavior & compiler warnings

- `moveDeBarrel`: initialized `qx` / `qy` / `index` in `getFrame` (clears `-Wmaybe-uninitialized`):
  - The values are always assigned on validated paths.
- `FisheyeMethods.h`: initialized `focal` in `getFocalLength` and added identity fallbacks so `xy` is never left uninitialized:
  - `getSourceCoord` (method other than 1/2)
  - `getSourceXY` (default)

### Round 1: Build system — FFTW auto-build & MSVC CRT

- Added **`build.bat`** — one-click Windows/MSVC build:
  - Auto-extracts `fftw-3.3.11.tar.gz`, builds a static FFTW3f (`/MT`, full SIMD SSE2/AVX/AVX2)
  - Builds `vcm.dll` with Meson (static link), then runs the kernel test
  - Idempotent (reuses an existing FFTW prefix)
- **`.github/workflows/build.yml`**: added `-DCMAKE_POLICY_DEFAULT_CMP0091=NEW`:
  - FFTW's `cmake_minimum_required(VERSION 3.0)` leaves CMP0091 OLD, which silently ignores `CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded`
  - FFTW would build as `/MD` and fail to link against the `/MT` VCM build (`__imp_clock` unresolved)
  - The flag makes `/MT` effective on MSVC; it is a no-op on GCC/clang

### Round 2: full re-review sweep (validation, Dejitter bounds, Hist arg name)

A second full-project pass (focused on computation & validation) found and fixed:

- **`int64ToIntS` saturation sweep — 58 sites, 14 files.**
  - The first pass fixed the `!!mapGetInt` pattern, but many other sites assigned the `int64` result of `mapGetInt` *directly* to `int` fields:
    - The same truncation-based validation bypass — e.g. `2^32+5` truncates to `5` and passes the range check.
  - All such direct assignments now go through `int64ToIntS`:
    - Saturates to `INT_MAX`/`INT_MIN`, so out-of-range values are rejected by the existing checks
    - `modMBlur` (type/x/y), `Grid` (lineint/bold/vbold/style + 3 harmless color-presence probes), `modBokeh` (grid)
    - `moveRotate` (lx/wd/ty/ht/axx/axy), `Jitter` (type/wl/jmax), `moveReform` (intq)
    - `modHistogram` (type/table[]/mf/limit), `modFan` (span/edge/uv), `modGBlur` (ksize)
    - `modVeed` (rad/str/plimit[]/mlimit[]), `modVariance` (lx/ty/wd/ht/fn/xgrid/ygrid)
    - `modSaltPepper` (tol), `modNeural` (xpts/ypts/rgb/tlx/tty/trx/tby/iter/bestof/wset), `Pattern` (type/x/y/bgr[]/rad/orient/wl)
- **`modHistogram`: argument-name typo `"fm"` → `"mf"`.**
  - The registered argument is `mf` (see `vcm.cpp`), but create read `"fm"`, so the lookup always failed.
  - The user's frame number was silently ignored (always default 0); the range check against `numFrames` now actually applies.
- **`Dejitter`: two out-of-bounds fixes.**
  - `shift += wsyn` was not re-clamped:
    - On narrow frames (width < ~54) `shift + wsyn` could exceed the row width, and `fillColor` would write *before* the row start (negative index).
    - Now clamped to `width`.
  - `getShift` now scans `min(jmax, width)`, bounding the default scan range on narrow frames.
  - The constructor requires constant format and dimensions through `isConstantVideoFormat`.

### Round 3: geometry & API-v4 initialization bugs

- **`Fisheye` test mode:** initialize the complete output `VSVideoInfo` by copying the input info before applying the normal-mode output dimensions.
  - Test mode now retains valid input format, frame rate, frame count, and dimensions.
- **`FisheyePart`:** likewise copies the complete input `VSVideoInfo`.
  - All modes now pass initialized metadata to `createVideoFilter`.
- **`DeBarrel`:** corrected all LUT row offsets to multiply by `(width / 2)`, matching the allocation and per-row width.
  - This removes the odd-width heap out-of-bounds access in LUT construction, test rendering, and normal rendering.
- **Allocation failure handling:** added NULL checks for the Fisheye/FisheyePart LUT allocations:
  - Releases the constructor-owned node/data when initialization reports an error.
- **`FisheyePart` near-point fallback:** samples the mapped source coordinate `x`, rather than incorrectly using output coordinate `w`.
- **`Rotate` / `Reform` background clips:** reject background clips whose dimensions differ from the source:
  - Prevents writes based on source dimensions into a smaller destination.
  - `Reform` also now explicitly requires constant format for both clips.

### Round 4: NEON SIMD, WSSegment float, Fisheye bounds/domain, missed `int64ToIntS`, and FFTW planner thread-safety

- **`src/vcm_neon.cpp` (two real bugs found during SIMD audit):**
  - `VcmAffineClampFloatRowNeon`: the two `vbslq_f32(...)` calls discarded their return values instead of assigning back to `v`:
    - Clamping was completely broken on AArch64. Fixed by assigning `v = vbslq_f32(...)`.
  - `VcmScaleU8ToFloatRowNeon`: `vld1_u8(src + x)` reads 8 bytes when the loop only guarantees 4 bytes remaining (`x + 4 <= width`):
    - A 4-byte out-of-bounds over-read on tails. Replaced with a 4-byte `memcpy` into `uint32_t` + `vreinterpret_u8_u32(vdup_n_u32(tmp))`.
- **`src/WSSegment.cpp`:** replaced the integer grey-level loop (`for (int g = gmin; g <= gmax; g++)`):
  - The old loop truncated float inputs to ints and skipped all non-integer values.
  - Now iterates over distinct sorted runs in `pixelsort[gstart .. gend)`.
  - Works identically for integer and float inputs, avoids redundant rescans, and guards `psize <= 0`.
- **`src/FisheyeMethods.h`:** added `vcm_clamp_unit` (`[-1, 1]`) and `vcm_clamp_sin_tan` (`[-0.9999999, 0.9999999]`) guards on `asin(...)` arguments:
  - Applied in `getOutputRadius` and `getSourceXY` cases 1–10 to prevent NaN/Inf and UB `(int)floor(NaN)` casts.
  - Also guarded `denom` against near-zero division in barrel/pincushion/division models.
- **`src/Fisheye.cpp`:**
  - Rejected `d->oRadius <= 0` before `vs_aligned_malloc`.
  - Added NULL check for `d->iCoeff` after `setInterpolationScheme` (freeing `d->xyAndQ` on failure).
  - Fixed eccentric-origin interpolation bounds check:
    - Uses `VSMIN(d->origin_x, swidth - 1 - d->origin_x)` / `VSMIN(d->origin_y, sheight - 1 - d->origin_y)` instead of `swidth / 2` / `sheight / 2`.
- **`src/FisheyePart.cpp`:**
  - Added NULL check for `d->iCoeff` after `setInterpolationScheme` (freeing `d->xyAndQ` on failure).
  - Fixed boundary gap where `x == span2 + 1` or `y == span2 + 1` fell through both branches:
    - Output pixels were left uninitialized; changed `else if (...)` → `else`.
- **`src/ReformHelper.cpp`:** matched the `PutNearestPointvalue` forward declaration to its definition:
  - Removed unused `finc min, finc max` parameters.
- **`src/colorBox.cpp` & `src/modBokeh.cpp`:** replaced the 5 missed `(int)vsapi->mapGetInt(...)` truncating casts with `int64ToIntS(...)`:
  - Affected: `luma`, `nbw`, `nbh`, `rgb[]`, `yuv[]`.
- **`src/vcm_vs4_compat.h`:** serialized static FFTW3f `plan_dft_*` and `destroy_plan` calls with a `std::mutex`:
  - Prevents race conditions during concurrent filter creation/destruction.

### Round 5: N1–N3 (discovered during re-verification)

See the Bug Status section below for the full N1–N3 descriptions and fixes.

### Round 6 continued review

- Fixed `DeJitter` overwriting the default `jmax=40` with the failed optional-property read's zero result:
  - The supplied value is now assigned only when present.
  - Default calls now perform the same detection as explicit `jmax=40` calls.
- Corrected integer YUV chroma fill in `DeJitter` to the neutral midpoint:
  - 128 for 8-bit and `1 << (bitsPerSample - 1)` for higher depths.
  - The previous values tinted the exposed right edge.
- Guarded coefficient initialization after allocation in `setInterpolationScheme` for bilinear, cubic and Lanczos modes:
  - Allocation failure now returns NULL to the existing Fisheye callers safely.
  - Added the corresponding DeBarrel error path with LUT, node and instance cleanup.
  - Quality 1 retains its intentional NULL coefficient buffer.
- Initialized DeBarrel normal-mode output with `copyFrame`:
  - Its symmetric loops leave the first row/column untouched on even dimensions, and both outer edges untouched on odd dimensions.
  - These pixels now retain their input values.
  - Also calculated the output center with the destination stride.
- Added regression checks to `test/test_vcm.py`:
  - Fisheye full/partial paths and qualities 1–4, test mode
  - Reform's omitted rectangle; DeBarrel identity over every pixel at 256 and 257 square
  - DeJitter defaults and neutral chroma at 8/10/16 bits; narrow-frame shift clamping
  - F2QSharp RGB/YUV default plane selection on nonuniform input

### Round 7 histogram processing

- Replaced the histogram matcher's `1 / probability` starting index with bounded binary search of the target cumulative distribution:
  - Small probabilities previously indexed beyond the allocation.
  - The old search could choose a bin below the requested cumulative probability.
- Corrected high-depth integer equalization and matching to scale to the full sample maximum:
  - A 16-bit cumulative probability of 1 previously converted 65536 to `uint16_t`.
  - Matching previously limited white to 65520.
- Unified float histogram indexing over bins 0–4095, including the 1.0 endpoint:
  - Negative values, infinities and NaNs now produce bounded lookup indices.
  - Float output arithmetic retains its IEEE behavior for non-finite source values.
- Rebuilt population-table interpolation in percentage coordinates, with floating-point arithmetic and endpoint coverage.
- Rebuilt cumulative-table interpolation using the current segment's population values and one write per bin:
  - Cumulative distributions are normalized at their last bin.
  - Tables with zero total population report an error before normalization.
- Reference clips now receive a histogram allocation sized for their own bit depth:
  - Their CDF is resampled at the source histogram's normalized levels.
  - The old direct write into the source-sized buffer could overflow it or leave entries uninitialized when depths differed.
- Replaced overlapping window-output bounds with disjoint output tiles and clamped surrounding histogram windows:
  - Fills every output pixel, including high-depth frames between 200 and 255 pixels and partial final tiles.
  - Window sizes remain 64 or 128 and tile sizes remain one quarter of the window width.
  - Windowed matching now uses the requested target CDF for types 2–4.
- Rejected half-float source/reference frames before the 32-bit float processing path:
  - It previously read two-byte samples through four-byte pointers.
  - Added a frame error message to the temporary histogram allocation-failure path.

## Verification

### Round 1 — Automated

- [X] Kernel test (`meson test`)
  - The original scalar/SIMD test used `1e-6` float tolerance. Round 9 introduced exact bit-pattern comparisons for every supported host ISA.
  - Local Windows x86-64 results cover x86 SIMD. AArch64 NEON execution remains pending.

### Round 1 — End-to-end (MSVC plugin loaded into VapourSynth)

- [X] Smoke test (`test/test_vcm.py`)
  - all **32 filters registered**; non-FFTW filters produce correct frames
- [X] FFTW filter probe
  - `F2QBlur`, `F1QClean`, `F2QSharp` → correct 256×256 output
  - `F2QLimit` correctly rejects a missing required `fspec` (arg validation works)
- [X] `vcm.dll` is self-contained:
  - imports only `KERNEL32.dll` (no MinGW runtime, no FFTW DLL, no dynamic CRT)
- [X] FFTW built with SIMD (768 SIMD object files; SSE2/AVX/AVX2 codelets)
- [X] `build.bat` clean
  - FFTW from tarball → VCM → test, exit 0

### Round 2

- [X] Full rebuild via `build.bat` after the sweep:
  - compiles clean, kernel test 1/1
- The VS smoke test and FFTW probe were not re-run this round (build + kernel test only)
  - The sweep touches argument parsing/clamping, not pixel paths; the Dejitter and Hist changes are bounds/argument fixes

### Round 3–4 (recorded in their own environments)

#### Round 3

- [X] GCC C++17 syntax checks passed (plugin TU & x86 SIMD TUs)
- [X] No native link or runtime tests were possible in that environment (no Meson / VapourSynth runtime there)

#### Round 4

- [X] `g++ -std=c++17 -O2 -fsyntax-only src/vcm.cpp` OK
- [X] Kernel test (AVX2 vs scalar) OK
- [X] Standalone unit tests:
  - WSSegment rewrite (float input, two basins)
  - FisheyeMethods (all 12 methods, `fov=170`, `rix=1.5`, all outputs finite)
- [X] AArch64 NEON and end-to-end tests skipped

### Re-verification & runtime probes (full MSVC/Meson environment)

- [X] Every Round 3–4 fix checked against the source (all present & correct)
- [X] Full `build.bat` (MSVC /MT + static FFTW + Meson):
  - Compiles, links `vcm.dll`, kernel test 1/1
- [X] Smoke test (`test_vcm.py`)
  - 32 filters registered; non-FFTW smoke test OK
- [X] Runtime probes (256×256 YUV444)
  - `F2QBlur` / `F1QClean` / `F2QSharp` / `F2QCorr` / `F2QBokeh` OK (mutex-protected plan creation works)
  - `Rotate` OK with same-size bkg
  - `DeBarrel` OK **including odd 257×257** (Round 3 OOB fix effective at runtime)
  - `Fisheye` **test-mode** OK (vi fix effective)
  - `Reform` OK with rect+quad

**Others**

- The probes also exposed the 3 new bugs **N1–N3** under Bug Status.
- Format-validation rejections seen while probing are correct behavior, not bugs:
  - e.g. `F2QBokeh`/`DeBarrel`/`Fisheye` requiring YUV444, `Fisheye` frad ≥ 64

### Round 6 verification

- MSVC `build.bat` build and link passed. Meson kernel test passed, 1/1. Existing compiler conversion warnings remain.
- Loaded `build-msvc/vcm.dll` explicitly with `core.std.LoadPlugin` and ran `test/test_vcm.py`:
  - Registration, smoke tests and the added geometry, DeJitter and FFTW default-plane regressions passed.
- Injected an allocator returning NULL into a standalone MSVC test of `setInterpolationScheme`:
  - Qualities 1–4 returned NULL safely and preserved the expected span values.
- The Round 5 N1–N3 paths now have passing runtime regression checks.
  - Full-image DeBarrel identity checks cover the initialized borders as well as the processed interior.

### Round 7 verification

- MSVC `build.bat` build and link passed. The existing SIMD kernel test passed, 1/1.
- The complete `test/test_vcm.py` runtime suite passed with the explicitly loaded local plugin:
  - Histogram assertions cover:
    - 8/10/16-bit and float endpoints
    - equalization and matching in whole-frame and windowed modes
    - all pixels of a 203 by 207 frame; black/white matching targets
    - population and cumulative tables; normalization of partial cumulative endpoints
    - mixed reference depths, zero-population errors, half-float rejection
- Table output is checked against a NumPy interpolation/CDF/search reference, allowing one integer level for floating-point accumulation differences.
- Local execution covers Windows x86-64. Cross-platform builds and allocator-failure integration checks remain pending.

## Bug Status

### Round 2 geometry findings — all fixed

All ten findings from the Round 2 geometry/motion review have been fixed (Round 3 / Round 4 above) and re-verified line-by-line against the source:

| # | Finding | Fixed by |
|---|---------|----------|
| 1 | `Fisheye` test mode: uninitialized `VSVideoInfo` passed to `createVideoFilter` | Round 3 |
| 2 | `FisheyePart`: `VSVideoInfo` never initialized (all modes) | Round 3 |
| 3 | `DeBarrel`: odd-width heap OOB (LUT row-offset precedence `h*width/2` vs allocation `(width/2)*(height/2)`) | Round 3 |
| 4 | `FisheyePart` near-point branch sampled with output column `w` instead of source `x` | Round 3 |
| 5 | `WSSegment`: float input walked as integer grey levels | Round 4 |
| 6 | `Fisheye`: eccentric-origin interpolation bounds used `swidth/2` | Round 4 |
| 7 | Fisheye/FisheyePart allocation NULL checks (LUT + `iCoeff`) | Round 3+4 (but see N1) |
| 8 | `ReformHelper` declaration/definition signature mismatch | Round 4 |
| 9 | `FisheyeMethods` `asin` domain → NaN / UB | Round 4 |
| 10 | `Rotate`/`Reform`: bkg dimensions not validated | Round 3 |

### Round 5: N1–N3 fixed

Discovered while re-verifying Rounds 3/4 and running runtime probes. All three fixes are present in source and passed MSVC runtime regression checks in Round 6.

- **N1: `Fisheye` / `FisheyePart` normal mode is broken for the default `q=1`.**
  - `setInterpolationScheme(q=1, …)` *by design* returns `NULL`:
    - q=1 uses `bestOfNine`/near-point, no interpolation coefficients needed (`interpolationMethods.h`)
  - but the unconditional `if (!d->iCoeff)` check added in Round 4 (`Fisheye.cpp`) rejects that legitimate NULL:
    - reports "interpolation buffer allocation failed"
  - `q` defaults to 1, so every default-parameter Fisheye/FisheyePart call in normal (non-test) mode fails.
  - Probe: q=1 FAIL, q=2/3/4 OK, test-mode OK.
  - **Fixed (Round 5):** changed check to `if (!d->iCoeff && d->q != 1)` in both `src/Fisheye.cpp` and `src/FisheyePart.cpp`.
- **N2: `Reform` rejects an omitted `rect` even though `rect:float[]:opt` is registered.**
  - `mapNumElements` returns **-1** for a missing key — `VapourSynth4.h` L416: "returns -1 if a key doesn't exist"
  - but `moveReform.cpp` tests `temp == 0` for the default-rect path:
    - -1 falls into the `temp != 4` branch → error.
  - Probe: no-rect FAIL, rect(4)+quad(8) OK.
  - **Fixed (Round 5):** changed `if (temp == 0)` to `if (temp <= 0)` in `src/moveReform.cpp`.
  - Full audit of all 19 `mapNumElements` sites:
    - `modMedian` (`<= 0`), `modBokeh`/`F2QBokeh` (`< 1`) handle -1 correctly
    - `Grid` is err-guarded; required-arg sites (`fspec`/`filter`/`freqs`/`sh`/`sm`/`quad`) can never see -1
    - `modHistogram`'s `m < 4` check correctly errors when `table` is omitted for type 3/4
- **N3: `FQSharp` with omitted `rgb`/`yuv` silently disables all planes.**
  - Same -1 semantics: `FQSharp.cpp` L468/L504 test `ntemp == 0` (intent: default = process all planes):
    - -1 falls into the else branch, reads the missing key (err set) and sets every `plane[i]` false:
      - The filter becomes a silent no-op instead of processing all planes.
  - **Fixed (Round 5):** changed `ntemp == 0` to `ntemp <= 0` at both sites in `src/FQSharp.cpp`:
    - Moved the `for (int i = 1; i < 3; i++)` propagation loop inside the `else` branch:
       - The omitted `yuv` default stays `[true, false, false]` instead of being overwritten to `[true, true, true]`.

## Round 8 Neural and initialization checks

- Checked failed training-frame fetches before pointer access and scoped both frame references for cleanup on every return and allocation exception.
- Preserved existing source-window validation and extended it to the trainer dimensions and positive case counts. Bounded kernel dimensions before multiplication and used 64-bit window/case arithmetic. Rejected unsupported half-float and variable-format source clips.
- Released Neural weights during destruction and centralized reported initialization failure cleanup in the create callback. Temporary training arrays use scoped vectors. The saved error-history size is checked before multiplication and allocation.
- Checked output stream failures as well as file opening. The old failed-save path had already released the training frames and two scratch arrays, but leaked the error-history array and weights.
- Replaced fixed character-buffer extraction with string tokens. Checked every model header and weight extraction, the bitdepth/bias markers, color family, dimensions, node count and finite values. Truncated or malformed files return an error with all instance resources released.
- Verified Rotate's required `angle` registration rejects omission before the callback. F1QClean, F2Quiver and FQSharp already perform init-side cleanup on reported errors. A universal create-side free would duplicate cleanup.
- Found and fixed unchecked F1QClean/F1QLimit factor-buffer, FFT buffer and plan failures. Both constructors zero-initialize partial state, and partial destruction checks plan handles.
- Corrected FQSharp's stale allocation safeguard comment.
- Additional runtime testing found that Neural created a one-row scratch frame in the input format, causing a fatal VapourSynth error for YUV420. Replaced it with bounded per-call stack arrays. RGB24, YUV420P10 and GRAYS training/output checks cover the normal paths.
- MSVC build/link and Meson kernel test passed. The full runtime suite passed, including Neural training/save/read, known center-only weights, malformed/truncated files, failed training frames, failed save opening, invalid kernels and smaller trainer clips. F1QClean/F1QLimit normal creation and missing Rotate angle checks also passed.
- Heap-leak instrumentation, allocator/FFT planning failure injection and other platforms remain pending. The current SIMD float test uses tolerance comparisons, so its passing result alone does not establish bit-exactness.

## Round 9 complete project-source review

All 61 files in `src/`, both VapourSynth API headers, the build definitions and the test files were read and checked against their callers. Per-file coverage and verification scope are recorded in [CODE_REVIEW.md](CODE_REVIEW.md).

### Spatial filters and generators

- GBlur reads each convolution pass from separate scratch storage and processes the final valid window position.
- MBlur centers rectangular kernels, scales chroma extents per axis and builds symmetric line offsets with signed rounding. Integer mean accumulation uses a wider accumulator.
- Median uses complete adaptive-ring extrema, a valid `nth_element` end iterator, bounded scratch storage, ordered NaN handling and the requested plane masks.
- SaltPepper keeps threshold arithmetic signed and uses the full float chroma range. Veed normalizes its sampled Gaussian kernel. Mean uses the magnitude of negative float averages for tolerance.
- Variance accepts reference rectangles ending at the frame boundary and processes the final valid local window. Failed reference-frame fetches and empty chroma reference areas are checked.
- Amp owns typed segmentation buffers, orders NaNs, advances sorted runs and checks border neighbors and reference-clip dimensions.
- StepFilter applies boost once in each correction path, handles zero means, uses the multiplicative limit threshold and covers the final sliding-window position.
- Pattern initializes default wavelength and plane colors, handles float RGB spikes and uses wide distance arithmetic. Jitter honors its default type and static mode, initializes speed and releases fetched frames.
- Grid bounds dash tails and small-frame ticks. Circles uses RGB plane order and subsampled coordinates. ColorBox bounds intermediate integer conversion.
- Neural uses the selected RGB training plane, saves enough decimal digits for float round trips and covers the final valid inference window.
- **Fan API correction** changes `plus` and `minus` from integer registration to floating-point registration, matching their implementation and documented range 0.0–0.5.

### Geometry and shared helpers

- Corrected the perspective matrix coefficient in `UnitSq2Quad` and checked finite matrices and inverses.
- Reform retains fractional translation, covers the last output row/column, checks subsampled sampling bounds and releases failed interpolation setup.
- Rotate uses bounded angle normalization, finite parameters and floor-based fractional source coordinates.
- Fisheye initializes full output borders and LUT entries, bounds mapped coordinates and radius conversions, and guards integer shifts in float paths. DeBarrel rejects nonfinite coefficients and guards its float-path shifts.
- Shared RGB conversion follows VapourSynth planar order. Legacy color helpers use signed chroma arithmetic, bounded casts, matching declarations and a valid byte-order macro.
- Shared dimming applies the luma offset before integer conversion. Spotlight helpers include the final row/column and use wide circle arithmetic. Symmetric paint checks use destination coordinates.
- The legacy sharpening helper compiles with matching template declarations and retains fractional output. Hamming window traversal applies each coefficient once and includes axes and outer edges in active and legacy implementations.

### FFT, ownership and SIMD

- F2QBokeh advances padding rows, declares and requests both input dependencies, uses the selected RGB detection channels and checks initialization allocations.
- F2QSharp uses the requested RGB planes and rejects half-float/nonfinite parameters. F1QClean processes signed float chroma and sorts exceptional values consistently.
- F2QCorr retains its text stream through instance destruction so out-of-order frame requests remain valid, reports write failures and releases dynamic-library handles.
- Added factor-buffer, display-buffer and partial-plan checks across the FFT constructors. Constructors use checked instance allocation with explicit node ownership.
- SIMD arithmetic producing NaNs uses the scalar reference for that vector group. Within each tested compiler build, SIMD and scalar results match in NaN sign and payload.
- Scalar references stay out of line and compile with auto-vectorization disabled, keeping NaN propagation consistent between whole rows and scalar tails at release optimization levels.
- Native tests compare float bit patterns across every ISA supported by the host. Added helper regressions for projection corners, motion offsets, Hamming windows, color bounds, dimming and legacy templates.
- Both Linux CI FFTW builds combine AVX2 and FMA flags. The original CMake property overwrite was reproduced with GCC and corrected DFT/RDFT codelet compilation passed.

### Verification and behavior changes

- MSVC `build.bat` and both Meson tests passed, 2/2. The complete local VapourSynth runtime suite passed, including all nine FFT filters.
- MSVC and GCC/MinGW passed scalar, dispatch, AVX and AVX2 bit-pattern tests. GCC also passed complete plugin translation-unit syntax checks and the helper regressions.
- A temporary MSVC AddressSanitizer harness passed 155 constructor success/failure trials with mocked VSAPI ownership tracking and injected instance/aligned/FFTW allocation and plan failures.
- Output changes include separable Gaussian convolution, centered/symmetric motion kernels, normalized Veed kernels, local-window endpoint coverage, selected RGB planes, generator defaults, perspective mapping, dimming and corrected StepFilter boost. Fan accepts fractional tolerance arguments.
- Linux/macOS/AArch64 execution, NEON results, wheel installation, exhaustive frame-processing failure injection and FFTW internal arithmetic review remain pending. Historical compiler warnings are present.
