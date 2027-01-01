
# VCM (VapourSynth API v4)

Port of V.C. Mohan's **VCM** VapourSynth filter collection from API V3 to V4, featuring:

**API v4**
- `VapourSynthPluginInit2`
- `createVideoFilter`
- `map*`

**Runtime SIMD kernels**
- AVX2 & AVX on x86-64/x86
- NEON on AArch64

**Statically linked FFTW3f**
- No runtime library needed for any filter

**Pip wheel packaging**

## Registered Filters (32)

**Denoising / Blur / Modification**
- `Amp`
- `Fan`
- `Hist`
- `Median`
- `GBlur`
- `MBlur`
- `Neural`
- `Variance`
- `SaltPepper`
- `Veed`
- `Mean`

**Frequency Domain (statically linked FFTW3f)**
- `F1Quiver`
- `F1QClean`
- `F1QLimit`
- `F2Quiver`
- `F2QLimit`
- `F2QBlur`
- `F2QSharp`
- `F2QCorr`
- `F2QBokeh`

**Geometric / Movement**
- `Rotate`
- `DeBarrel`
- `Reform`
- `Fisheye`

**Miscellaneous / Generators**
- `ColorBox`
- `Grid`
- `Pattern`
- `Jitter`
- `DeJitter`
- `Bokeh`
- `StepFilter`
- `Circles`

## Build from Source

Requires a static single-precision FFTW3 (`libfftw3f.a` / `fftw3f.lib`). If needed, build it from the bundled `fftw-3.3.11.tar.gz` — the same source CI uses.

If the file is not on the default search path, point `fftw_dir` at a prefix containing `include/fftw3.h` and `lib/`:

```bash
pip install meson ninja
meson setup build -Dfftw_dir=<fftw-prefix>
meson compile -C build
meson test -C build --print-errorlogs
```

### Build pip wheel

```bash
pip install build meson-python ninja
python -m build --wheel
```

## FFTW3f (Frequency-Domain Filters)

Single-precision FFTW3 is statically linked into the plugin by default, so there are no dependencies compared to the original filter.

> To disable static link during build, use: `-Dstatic_fftw=false`

| Platform    | FFTW3f Library Used                | Installation (already satisfied)                                            |
| ----------- | ---------------------------------- | --------------------------------------------------------------------------- |
| **Windows** | `libfftw3f-3.dll` / `fftw3f-3.dll` | ~~Place `libfftw3f-3.dll` in your `PATH` or VapourSynth plugins directory~~ |
| **macOS**   | `libfftw3f.dylib`                  | ~~Install using `brew install fftw`~~                                       |
| **Linux**   | `libfftw3f.so.3`                   | ~~Install using `sudo apt install libfftw3-single3`~~                       |

## File Description

| File                                                 | Description                                                                                                                      |
|------------------------------------------------------|----------------------------------------------------------------------------------------------------------------------------------|
| `src/vcm.cpp`                                        | VapourSynth API v4 frontend: `VapourSynthPluginInit2`, filter registration, `#include`s all filter sources                       |
| `src/vcm_vs4_compat.h`                               | API v3 → v4 compatibility layer: static FFTW3f bindings or legacy runtime dynamic loading, aligned allocation, function adapters |
| `src/fftwlite.h`                                     | Lite FFTW3f header: static (`fftw3.h`) or dynamic (function-pointer) binding switch                                              |
| `src/vcm_simd.h` / `src/vcm_simd.cpp`                | Kernel interface, runtime CPU detection (`DetectX86Level`), scalar reference kernels, dispatch                                   |
| `src/vcm_x86_avx.cpp`                                | x86 / x86-64 AVX row kernels (no FMA, strict IEEE order)                                                                         |
| `src/vcm_x86_avx2.cpp`                               | x86 / x86-64 AVX2 row kernels (no FMA, strict IEEE order)                                                                        |
| `src/vcm_neon.cpp`                                   | AArch64 NEON row kernels                                                                                                         |
| `src/mod*.cpp`, `src/move*.cpp`, `src/F*.cpp`, …     | The 32 filter implementations, compiled into `vcm.cpp` via `#include`                                                            |
| `meson.build`, `meson_options.txt`, `pyproject.toml` | Build system, options (`static_fftw`, `fftw_dir`) and Python wheel definition                                                    |
| `.github/workflows/build.yml`                        | CI: build static FFTW3f from the bundled tarball, test and package for five platforms                                            |
| `test/`                                              | Kernel consistency test (`meson test`) and end-to-end VapourSynth tests (`test_vcm.py`)                                          |
| `vapoursynth/`                                       | Bundled VapourSynth API 4 headers (`VapourSynth4.h`, `VSHelper4.h`)                                                              |
| `fftw-3.3.11.tar.gz`                                 | Bundled FFTW source archive; CI builds static libfftw3f from it (no network access needed)                                       |
| `vcm_old.dll`                                        | Original VCM plugin binary for VapourSynth API v3, reference only, not part of the build                                         |

## Fixes Applied

File names refer to `src/`. The following sections record the fixes and their verification history.

### Round 1: Parameter validation & type safety

Several filters coerced `mapGetInt` results with `!!` — which defeats the range check that follows — or truncated the `int64` return to `int`, letting out-of-range values slip past validation.

- Removed `!!`, restored real range checks: `modVariance` (`uv`), `FQSharp` (`line`), `modAmplitude` (`connect4`).
- Switched to `int64ToIntS` so truncation cannot bypass the 0–N check: `modSaltPepper` (`planes`), `modVeed` (`planes`), `moveRotate` (`intq`), `moveReform` (`norm`, `q2r`), `Grid` (colors), `Circles` (`rgb[]`).
- Added missing validation: `StepFilter`.
- Kept as intentionally lenient booleans (no downstream range check, so `!!` is a harmless boolean coercion): `Jitter` `stat`, `Pattern` `spk`/`stat`, `moveReform` `soft`, `moveDeBarrel` `pin`/`test`, `modAmplitude` `useclip`.

### Round 1: Filter logic, bounds & memory safety

- `modSaltPepper`: the `avg` default of `true` was being overridden by the `temp == 0` branch; restructured into an if / else-if / else chain.
- `Circles`: the `rgb[]` channel loop read a single index for all three channels; now indexed per channel (`i`).
- `modBokeh`: added a `circleLUT` NULL check in `bokehInit` (freeing `srcA`) and `free(d)` on the `count` error path — fixes a leak.
- `moveDeBarrel`: added an `xyAndQ` NULL check in `debarrelInit`.
- `modFan`: fixed a right-edge out-of-bounds read caused by the `op += span2 * kb` center offset.
- `modHistogram`: type handling, windowed-pass dimension-adequacy check, and `node[1]` release safety (NULL-initialized, freed on the create side, no double-free on the init error path).
- `Fisheye`: max16 shift. `modMBlur`: LUT. Also `modGBlur`, `Mean`, `moveReform` (default rect), and `Pattern`/`Grid` out-of-bounds.
- Frequency-domain filters & helpers hardened: `F1QClean`, `F1Quiver`, `F2QBokeh`, `F2QLimit`, `F2Quiver`, `F2QuiverSpectralDisplay.h`, `FQBlur`, `FQCorrelation`, `FQDomainHelper.h`, `FQSharp`, `modNeural`, `interpolationMethods.h`, `statsAndOffsets.h`.
- SIMD / dispatch: `vcm.cpp`, `vcm_simd.cpp`, `vcm_x86_avx.cpp`, `vcm_x86_avx2.cpp`, `vcm_neon.cpp`.

### Round 1: Undefined behavior & compiler warnings

- `moveDeBarrel`: initialized `qx` / `qy` / `index` in `getFrame` (clears `-Wmaybe-uninitialized`; the values are always assigned on validated paths).
- `FisheyeMethods.h`: initialized `focal` in `getFocalLength`, and added identity fallbacks in `getSourceCoord` (method other than 1/2) and `getSourceXY` (default), so `xy` is never left uninitialized.

### Round 1: Build system — FFTW auto-build & MSVC CRT

- Added **`build.bat`** — one-click Windows/MSVC build: auto-extracts `fftw-3.3.11.tar.gz`, builds a static FFTW3f (`/MT`, full SIMD SSE2/AVX/AVX2), builds `vcm.dll` with Meson (static link), then runs the kernel test. Idempotent (reuses an existing FFTW prefix).
- **`.github/workflows/build.yml`**: added `-DCMAKE_POLICY_DEFAULT_CMP0091=NEW`. FFTW's `cmake_minimum_required(VERSION 3.0)` leaves CMP0091 OLD, which silently ignores `CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded` — FFTW would build as `/MD` and fail to link against the `/MT` VCM build (`__imp_clock` unresolved). The flag makes `/MT` effective on MSVC; it is a no-op on GCC/clang.

### Round 2: full re-review sweep (validation, Dejitter bounds, Hist arg name)

A second full-project pass (focused on computation & validation) found and fixed:

- **`int64ToIntS` saturation sweep — 58 sites, 14 files.** The first pass fixed the `!!mapGetInt` pattern, but many other sites assigned the `int64` result of `mapGetInt` *directly* to `int` fields — the same truncation-based validation bypass (e.g. `2^32+5` truncates to `5` and passes the range check). All such direct assignments now go through `int64ToIntS` (saturates to `INT_MAX`/`INT_MIN`, so out-of-range values are rejected by the existing checks): `modMBlur` (type/x/y), `Grid` (lineint/bold/vbold/style, plus 3 harmless color-presence probes), `modBokeh` (grid), `moveRotate` (lx/wd/ty/ht/axx/axy), `Jitter` (type/wl/jmax), `moveReform` (intq), `modHistogram` (type/table[]/mf/limit), `modFan` (span/edge/uv), `modGBlur` (ksize), `modVeed` (rad/str/plimit[]/mlimit[]), `modVariance` (lx/ty/wd/ht/fn/xgrid/ygrid), `modSaltPepper` (tol), `modNeural` (xpts/ypts/rgb/tlx/tty/trx/tby/iter/bestof/wset), `Pattern` (type/x/y/bgr[]/rad/orient/wl).
- **`modHistogram`: argument-name typo `"fm"` → `"mf"`.** The registered argument is `mf` (see `vcm.cpp`), but create read `"fm"`, so the lookup always failed and the user's frame number was silently ignored (always default 0). The range check against `numFrames` now actually applies.
- **`Dejitter`: two out-of-bounds fixes.**
  - `shift += wsyn` was not re-clamped: on narrow frames (width < ~54) `shift + wsyn` could exceed the row width and `fillColor` would write *before* the row start (negative index). Now clamped to `width`.
  - `getShift` now scans `min(jmax, width)`, bounding the default scan range on narrow frames. The constructor requires constant format and dimensions through `isConstantVideoFormat`.

### Round 3: geometry & API-v4 initialization bugs

- **`Fisheye` test mode:** initialize the complete output `VSVideoInfo` by copying the input info before applying the normal-mode output dimensions. Test mode now retains valid input format, frame rate, frame count, and dimensions.
- **`FisheyePart`:** likewise copies the complete input `VSVideoInfo`; all modes now pass initialized metadata to `createVideoFilter`.
- **`DeBarrel`:** corrected all LUT row offsets to multiply by `(width / 2)`, matching the allocation and per-row width. This removes the odd-width heap out-of-bounds access in LUT construction, test rendering, and normal rendering.
- **Allocation failure handling:** added NULL checks for the Fisheye/FisheyePart LUT allocations and releases the constructor-owned node/data when initialization reports an error.
- **`FisheyePart` near-point fallback:** samples the mapped source coordinate `x`, rather than incorrectly using output coordinate `w`.
- **`Rotate` / `Reform` background clips:** reject background clips whose dimensions differ from the source, preventing writes based on source dimensions into a smaller destination. `Reform` also now explicitly requires constant format for both clips.

### Round 4: NEON SIMD, WSSegment float, Fisheye bounds/domain, missed `int64ToIntS`, and FFTW planner thread-safety

- **`src/vcm_neon.cpp` (two real bugs found during SIMD audit):**
  - `VcmAffineClampFloatRowNeon`: the two `vbslq_f32(...)` calls discarded their return values instead of assigning back to `v`, so clamping was completely broken on AArch64. Fixed by assigning `v = vbslq_f32(...)`.
  - `VcmScaleU8ToFloatRowNeon`: `vld1_u8(src + x)` reads 8 bytes when the loop only guarantees 4 bytes remaining (`x + 4 <= width`), causing a 4-byte out-of-bounds over-read on tails. Replaced with a 4-byte `memcpy` into `uint32_t` + `vreinterpret_u8_u32(vdup_n_u32(tmp))`.
- **`src/WSSegment.cpp`:** replaced the integer grey-level loop (`for (int g = gmin; g <= gmax; g++)`, which truncated float inputs to ints and skipped all non-integer values) with iteration over distinct sorted runs in `pixelsort[gstart .. gend)`. Works identically for integer and float inputs, avoids redundant rescans, and guards `psize <= 0`.
- **`src/FisheyeMethods.h`:** added `vcm_clamp_unit` (`[-1, 1]`) and `vcm_clamp_sin_tan` (`[-0.9999999, 0.9999999]`) guards on `asin(...)` arguments in `getOutputRadius` and `getSourceXY` cases 1–10 to prevent NaN/Inf and UB `(int)floor(NaN)` casts. Also guarded `denom` against near-zero division in barrel/pincushion/division models.
- **`src/Fisheye.cpp`:**
  - Rejected `d->oRadius <= 0` before `vs_aligned_malloc`.
  - Added NULL check for `d->iCoeff` after `setInterpolationScheme` (freeing `d->xyAndQ` on failure).
  - Fixed eccentric-origin interpolation bounds check to use `VSMIN(d->origin_x, swidth - 1 - d->origin_x)` / `VSMIN(d->origin_y, sheight - 1 - d->origin_y)` instead of `swidth / 2` / `sheight / 2`.
- **`src/FisheyePart.cpp`:**
  - Added NULL check for `d->iCoeff` after `setInterpolationScheme` (freeing `d->xyAndQ` on failure).
  - Fixed boundary gap where `x == span2 + 1` or `y == span2 + 1` fell through both branches and left output pixels uninitialized (`else if (...)` → `else`).
- **`src/ReformHelper.cpp`:** removed unused `finc min, finc max` parameters from the `PutNearestPointvalue` forward declaration to match its definition.
- **`src/colorBox.cpp` & `src/modBokeh.cpp`:** replaced the 5 missed `(int)vsapi->mapGetInt(...)` truncating casts with `int64ToIntS(...)` (`luma`, `nbw`, `nbh`, `rgb[]`, `yuv[]`).
- **`src/vcm_vs4_compat.h`:** serialized static FFTW3f `plan_dft_*` and `destroy_plan` calls with a `std::mutex` to prevent race conditions during concurrent filter creation/destruction.

### Round 6 continued review

- Fixed `DeJitter` overwriting the default `jmax=40` with the failed optional-property read's zero result. The supplied value is now assigned only when present. Default calls now perform the same detection as explicit `jmax=40` calls.
- Corrected integer YUV chroma fill in `DeJitter` to the neutral midpoint, 128 for 8-bit and `1 << (bitsPerSample - 1)` for higher depths. The previous values tinted the exposed right edge.
- Guarded coefficient initialization after allocation in `setInterpolationScheme` for bilinear, cubic and Lanczos modes. Allocation failure now returns NULL to the existing Fisheye callers safely. Added the corresponding DeBarrel error path with LUT, node and instance cleanup. Quality 1 retains its intentional NULL coefficient buffer.
- Initialized DeBarrel normal-mode output with `copyFrame`. Its symmetric loops leave the first row/column untouched on even dimensions and both outer edges untouched on odd dimensions. These pixels now retain their input values. Also calculated the output center with the destination stride.
- Added regression checks to `test/test_vcm.py` for Fisheye full/partial paths and qualities 1–4, test mode, Reform's omitted rectangle, DeBarrel identity over every pixel at 256 and 257 square, DeJitter defaults and neutral chroma at 8/10/16 bits, narrow-frame shift clamping, and F2QSharp RGB/YUV default plane selection on nonuniform input.

## Verification

### Round 1 — Automated

- [X] Kernel test (`meson test`)
  - Scalar versus the SIMD implementations available on the test host passed bit-exact checks. Local Windows x86-64 results cover x86 SIMD. AArch64 NEON execution remains pending.

### Round 1 — End-to-end (MSVC plugin loaded into VapourSynth)

- [X] Smoke test (`test/test_vcm.py`)
  - all **32 filters registered**; non-FFTW filters produce correct frames
- [X] FFTW filter probe
  - `F2QBlur`, `F1QClean`, `F2QSharp` → correct 256×256 output;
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

#### 3

- [X] GCC C++17 syntax checks passed (plugin TU & x86 SIMD TUs)
- [X] No native link or runtime tests were possible in that environment (no Meson / VapourSynth runtime there)

#### 4

- [X] `g++ -std=c++17 -O2 -fsyntax-only src/vcm.cpp` OK
- [X] Kernel test (AVX2 vs scalar) OK
- [X] Standalone unit tests for the WSSegment rewrite (float input, two basins) and FisheyeMethods (all 12 methods, `fov=170`, `rix=1.5`, all outputs finite) OK
- [X] AArch64 NEON and end-to-end tests skipped

### Re-verification & runtime probes (this session — full MSVC/Meson environment)

- [X] Every Round 3–4 fix checked against the source (all present & correct)
- [X] Full `build.bat` (MSVC /MT + static FFTW + Meson):
  - Compiles
  - Links `vcm.dll`
  - Kernel test 1/1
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
- Format-validation rejections seen while probing (`F2QBokeh`/`DeBarrel`/`Fisheye` requiring YUV444, `Fisheye` frad ≥ 64, etc.) are correct behavior, not bugs.

### Round 6 verification

- MSVC `build.bat` build and link passed. Meson kernel test passed, 1/1. Existing compiler conversion warnings remain.
- Loaded `build-msvc/vcm.dll` explicitly with `core.std.LoadPlugin` and ran `test/test_vcm.py`. Registration, smoke tests and the added geometry, DeJitter and FFTW default-plane regressions passed.
- Injected an allocator returning NULL into a standalone MSVC test of `setInterpolationScheme`. Qualities 1–4 returned NULL safely and preserved the expected span values.
- The Round 5 N1–N3 paths now have passing runtime regression checks. Full-image DeBarrel identity checks cover the initialized borders as well as the processed interior.

## Speculative Problems

Identified but NOT fixed — these need further review, are environment-specific, or are intentionally left as-is. (Living list; append as found.)

- **FFTW AVX2+FMA flag override (GCC + AVX2 only).** FFTW's `CMakeLists.txt` sets `COMPILE_FLAGS` for the AVX2 codelets twice; the standalone FMA block overwrites `-mavx2` with `-mfma`, tripping the `without avx2 support` sanity check. **Dormant on MSVC** (`/arch:FMA` is invalid → `HAVE_FMA=false`), so `build.bat` and Windows CI are unaffected. **Would break a Linux CI** build (GCC + `ENABLE_AVX2=ON`). Fix if needed: merge the flags in the tarball's CMakeLists (`"${AVX2_FLAG} ${FMA_FLAG}"`) or disable AVX2 there. Not applied (CI-specific; not verified on Linux here).
- **`libfftw3f-3.dll` (former repo root)**: deleted — the build statically links FFTW, so the DLL was unused. The dynamic-loading fallback (`-Dstatic_fftw=false`) still exists in `vcm_vs4_compat.h` for platforms without a static FFTW (see also the plan-mutex note under Unfinished Checks).
- **Stale `build/` directory** (earlier MinGW / dynamic-FFTW build) is superseded by `build-msvc/`; can be removed.
- **Compile warnings:** numerous unused-variable warnings (non-fatal) and a `C4244` float→int narrowing conversion in `F2QuiverSpectralDisplay.h` (intentional, display code). Not addressed.
- **Test coverage remains partial.** `test_vcm.py` now exercises F2QSharp RGB/YUV plane defaults in addition to the spatial and geometry checks. Other frequency-domain filters still rely on the earlier manual probes.
- **Intentionally preserved quirks (likely by design, not bugs):** the F2QFilters frequency-domain formulas, GridHelper coefficients, the F2Quiver log LUT, colorBox float chroma `-128/255` mapping, and `moveDeBarrel` `dots=0`.

## Bug Status

### Round 2 geometry findings — all fixed

All ten findings from the Round 2 geometry/motion review have been fixed (Round 3 / Round 4 above) and re-verified line-by-line against the source in this session:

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

- **N1 (high — Round 4 regression): `Fisheye` / `FisheyePart` normal mode is broken for the default `q=1`.** `setInterpolationScheme(q=1, …)` *by design* returns `NULL` (q=1 uses `bestOfNine`/near-point, no interpolation coefficients needed — `interpolationMethods.h` L402–407), but the unconditional `if (!d->iCoeff) → "interpolation buffer allocation failed"` check added in Round 4 (`Fisheye.cpp` L143–149, `FisheyePart.cpp` L85–91) rejects that legitimate NULL. `q` defaults to 1, so **every default-parameter Fisheye/FisheyePart call in normal (non-test) mode now fails**. Probe: q=1 FAIL, q=2/3/4 OK, test-mode OK. **Fixed (Round 5):** changed check to `if (!d->iCoeff && d->q != 1)` in both `src/Fisheye.cpp` and `src/FisheyePart.cpp`.
- **N2 (medium): `Reform` rejects an omitted `rect` even though `rect:float[]:opt` is registered.** `mapNumElements` returns **-1** for a missing key (`VapourSynth4.h` L416: "returns -1 if a key doesn't exist"), but `moveReform.cpp` L495 tests `temp == 0` for the default-rect path → -1 falls into the `temp != 4` branch → error. Probe: no-rect FAIL, rect(4)+quad(8) OK. **Fixed (Round 5):** changed `if (temp == 0)` to `if (temp <= 0)` in `src/moveReform.cpp`. Full audit of all 19 `mapNumElements` sites: `modMedian` (`<= 0`), `modBokeh`/`F2QBokeh` (`< 1`) handle -1 correctly; `Grid` is err-guarded; required-arg sites (`fspec`/`filter`/`freqs`/`sh`/`sm`/`quad`) can never see -1; `modHistogram`'s `m < 4` check correctly errors when `table` is omitted for type 3/4.
- **N3 (medium): `FQSharp` with omitted `rgb`/`yuv` silently disables all planes.** Same -1 semantics: `FQSharp.cpp` L468/L504 test `ntemp == 0` (intent: default = process all planes), so -1 falls into the else branch, reads the missing key (err set) and sets every `plane[i]` false → the filter becomes a silent no-op instead of processing all planes. **Fixed (Round 5):** changed `ntemp == 0` to `ntemp <= 0` at both sites in `src/FQSharp.cpp`, and moved the `for (int i = 1; i < 3; i++)` propagation loop inside the `else` branch so the omitted `yuv` default stays `[true, false, false]` instead of being overwritten to `[true, true, true]`. (Cosmetic: FQSharp's error messages say "F2QSharp" — copy-paste leftover.)

## Unfinished Checks

Work started but not completed in the final round:

- **Pixel-filter re-audit cancelled.** The review pass covering `modHistogram`, `modBokeh`, `Pattern`, `Grid`, `Jitter`, `Circles`, `colorBox`, `modNeural`, `modVeed`, `StepFilter`, `Mean` etc. was interrupted. These files received the Round 2 argument-parsing sweep, but their *computation* internals were not re-audited this round.
- **FFT-domain and SIMD/dispatch systematic audits remain outstanding.** The dedicated review passes were cancelled before producing triaged findings; Round 4 nevertheless fixed two NEON kernel bugs and the static-FFTW plan-creation race, and this session re-verified both fixes in source — but a full SIMD-vs-scalar bit-exactness audit (beyond the kernel test) and a full FFT-domain audit are still not done. Note: the Round 4 plan mutex covers the **static** build only; the dynamic-loading fallback (`-Dstatic_fftw=false`) still creates/destroys plans without serialization.
- **Runtime coverage and platforms.** Round 6 MSVC build, kernel checks and the expanded runtime suite passed. Linux/macOS and AArch64 execution, allocation-failure integration paths, and a comprehensive audit of every filter remain outstanding.
- **`modFan` tolerance conversion (noted, unchanged):** `plus`/`minus` are computed as `tol * (1 << nbits)` and truncated to uint8/uint16 (e.g. `0.02 * 256 = 5.12 → 5`). Original behavior.

## License

1. GPL-3.0-or-later (original VCM plugin by V.C. Mohan, 2015–2021).
2. I do not consider myself the author of this project. The code for this project was primarily written using the AI model Qwen4-35b-a3b-GSQ-RCO-Q4_k_s (vibe coding).
3. I was mainly responsible for planning, documentation, research, and testing; I did not write any code.
