# VCM (VapourSynth API v4)

Port of V.C. Mohan's **VCM** VapourSynth filter collection from API V3 to V4.

**Features**

- **API v4** — `VapourSynthPluginInit2`, `createVideoFilter`, `map*`
- **Runtime SIMD kernels**
  - AVX / AVX2 on x86 & x86-64
  - NEON on AArch64
- **Statically linked FFTW3f** — no runtime library needed for any filter
- **Pip wheel packaging**

## Filters (32)

- **Denoising / blur / modification (11)** — `Amp` `Fan` `Hist` `Median` `GBlur` `MBlur` `Neural` `Variance` `SaltPepper` `Veed` `Mean`
- **Frequency domain (9, static FFTW3f)** — `F1Quiver` `F1QClean` `F1QLimit` `F2Quiver` `F2QLimit` `F2QBlur` `F2QSharp` `F2QCorr` `F2QBokeh`
- **Geometric / movement (4)** — `Rotate` `DeBarrel` `Reform` `Fisheye`
- **Miscellaneous / generators (8)** — `ColorBox` `Grid` `Pattern` `Jitter` `DeJitter` `Bokeh` `StepFilter` `Circles`

## Build from Source

Requires a static single-precision FFTW3 (`libfftw3f.a` / `fftw3f.lib`). Build it from the bundled `fftw-3.3.11.tar.gz` if needed (same source CI uses). If it is not on the default search path, point `fftw_dir` at a prefix containing `include/fftw3.h` and `lib/`:

```bash
pip install meson ninja
meson setup build -Dfftw_dir=<fftw-prefix>
meson compile -C build
meson test -C build --print-errorlogs
```

### Windows (one-click)

`build.bat` extracts the FFTW tarball, builds a static FFTW3f (`/MT`, full SIMD), builds `vcm.dll` via Meson, and runs the kernel test. Idempotent — reuses an existing FFTW prefix.

### Pip wheel

```bash
pip install build meson-python ninja
python -m build --wheel
```

## FFTW3f

Single-precision FFTW3 is statically linked by default, so no FFTW library is needed at runtime on any platform (Windows / macOS / Linux).

> To disable static linking: `-Dstatic_fftw=false` (falls back to runtime dynamic loading).

## Project Layout

| Path | Description |
|------|-------------|
| `src/vcm.cpp` | API v4 frontend: plugin init, filter registration, includes all filter sources |
| `src/vcm_vs4_compat.h` | v3 → v4 compatibility layer: FFTW3f bindings, aligned allocation, function adapters |
| `src/fftwlite.h` | FFTW3f binding switch (static vs dynamic) |
| `src/vcm_simd.h` / `src/vcm_simd.cpp` | SIMD interface, runtime CPU detection, scalar reference kernels, dispatch |
| `src/vcm_x86_avx*.cpp`, `src/vcm_neon.cpp` | SIMD row kernels (no FMA, strict IEEE order) |
| `src/mod*.cpp`, `src/move*.cpp`, `src/F*.cpp`, … | The 32 filter implementations, compiled into `vcm.cpp` via `#include` |
| `meson.build`, `meson_options.txt`, `pyproject.toml` | Build system, options (`static_fftw`, `fftw_dir`) and wheel definition |
| `.github/workflows/build.yml` | CI: builds static FFTW3f from the bundled tarball, tests and packages for five platforms |
| `test/` | Kernel consistency test (`meson test`) and end-to-end VapourSynth tests (`test_vcm.py`) |
| `vapoursynth/` | Bundled VapourSynth API 4 headers |
| `fftw-3.3.11.tar.gz` | Bundled FFTW source archive used by CI (no network access needed) |
| `vcm_old.dll` | Original VCM plugin binary for VapourSynth API v3; reference only, not part of the build |

## Fix History

The port went through eight rounds of review and hardening. Full details (per-fix records, verification logs, bug status) in [docs/CHANGELOG.md](docs/CHANGELOG.md).

- **Round 1 — Validation, safety & build**
  - Parameter validation: removed `!!` coercions that defeated range checks:
    - `mapGetInt` reads now go through `int64ToIntS`, so truncation cannot bypass validation
  - Bounds, leak and logic fixes across the filter set:
    - e.g. `Fan` right-edge OOB, `Bokeh`/`DeBarrel` NULL checks and leaks, `SaltPepper` default handling
  - Uninitialized-variable fixes for UB and compiler warnings
  - Build:
    - added one-click `build.bat`
    - fixed the MSVC `/MT` vs FFTW CMP0091 issue in CI
- **Round 2 — Full re-review sweep**
  - `int64ToIntS` saturation sweep: 58 sites across 14 files
  - `Hist`: fixed argument-name typo `fm` → `mf` (the user's frame number was silently ignored)
  - `DeJitter`: two out-of-bounds fixes on narrow frames
- **Round 3 — Geometry & API v4 initialization**
  - `Fisheye` / `FisheyePart`: fully initialize `VSVideoInfo`; fixed near-point fallback coordinate
  - `DeBarrel`: LUT row offsets corrected (odd-width heap OOB)
  - `Rotate` / `Reform`: validate background-clip dimensions
- **Round 4 — NEON, float inputs & FFTW thread-safety**
  - `vcm_neon.cpp`: broken float clamp (discarded return values) and 4-byte tail over-read
  - `WSSegment`: float inputs handled via sorted runs instead of integer grey levels
  - `FisheyeMethods` / `Fisheye` / `FisheyePart`:
    - `asin` domain guards, interpolation bounds, allocation NULL checks
  - Static FFTW plan creation/destruction serialized with a mutex
- **Round 5 — N1–N3 (found during re-verification)**
  - `Fisheye` default `q=1` wrongly rejected by an over-eager NULL check
  - `Reform` and `FQSharp` mishandled `mapNumElements == -1` for omitted optional arguments
- **Round 6 — DeJitter / DeBarrel / allocation-failure paths**
  - `DeJitter`: default `jmax` preserved; neutral chroma fill corrected.
  - `DeBarrel`: output borders initialized via `copyFrame`
    - coefficient allocation-failure cleanup added
- **Round 7 — Histogram processing**
  - Bounded binary-search matching, full-range high-depth scaling, disjoint window tiles, reference-depth handling, half-float rejection
- **Round 8 — Neural lifecycle and model loading**
  - Training frame errors, trainer-window bounds, overflow-safe validation, weight ownership and file parsing
  - F1QClean/F1QLimit buffer and FFT plan failure cleanup

All findings from the Round 2–5 reviews (10 geometry findings + N1–N3) are fixed and covered by regression tests.

## Verification

- **Kernel test (`meson test`)**
  - scalar versus the selected host SIMD implementation passes the current comparisons on Windows x86-64
  - float comparisons currently allow `1e-6` tolerance. Exhaustive bit-exact verification and AArch64 NEON execution remain pending
- **`build.bat`**
  - clean MSVC build
  - `vcm.dll` self-contained (imports only `KERNEL32.dll`, no FFTW/CRT DLLs)
- **End-to-end (`test/test_vcm.py`)**
  - all 32 filters registered, regressions passed
    - smoke
    - geometry (`DeBarrel` odd sizes, `Fisheye` test mode, `Reform` rect)
    - `DeJitter` defaults/chroma
    - histogram (8/10/16-bit, float, windowed)
- **FFTW probes**
  - `F2QBlur` / `F1QClean` / `F2QSharp` / `F2QCorr` / `F2QBokeh` produce correct output
  - missing required args are rejected
- **Pending**
  - Linux/macOS/AArch64 execution, allocator-failure integration checks

### Round 8 Checks

The quick-scan findings were checked against the source and the public API entry points.

- **Fixed training-frame failure handling.** Both frame fetches are checked before pointer access. Scoped frame references release whichever fetch succeeded, including during allocation exceptions.
- **Fixed training-window validation.** Existing source bounds checks have been extended to the trainer dimensions, positive training-case counts and bounded kernel dimensions. Width/height products now use 64-bit arithmetic where needed. Half-float and variable-format inputs are rejected before unsupported pointer access.
- **Fixed weight ownership.** `neuralFree` releases the weight array. Initialization errors use the same cleanup path, with the instance zero-initialized before any allocation.
- **Fixed save-failure cleanup.** The old code had already released `buf`, `offsets` and both training frames before opening the output file. The error path leaked `sumerr` and weights. Training scratch arrays now use scoped vectors and initialization errors release instance-owned weights and node references. Stream write/close errors are also reported.
- **Fixed model parsing.** Every header and weight extraction is checked. String tokens use `std::string`, avoiding the unbounded extraction into `char[256]`. Kernel dimensions are bounded before multiplication, the declared color family and bit depth must match, and the literal `bias` token and finite numeric values are validated. Truncated files and invalid weights now report errors.
- **Rotate required-angle check passed.** `angle:float` is required in `vcm.cpp`. VapourSynth rejects an omitted argument before calling `rotateCreate`, so its NULL error pointer does not bypass this validation. The existing comment describes a generic optional-property convention.
- **Initialization ownership reviewed.** F1QClean, F2Quiver and FQSharp explicitly free their nodes and instance on reported init errors. Adding unconditional create-side cleanup would double-free them. Neural now uses create-side cleanup consistently. F1QClean/F1QLimit additionally had unchecked allocation/plan results, which are now checked with safe partial cleanup. Broader failure injection across all filters remains pending.
- **FQSharp allocation comment corrected.** The half-spectrum allocation contains `fqsize` bins. Removed the stale `+1` safeguard claim.
- **Model format documented in code.** The writer emits the `bias` marker. The reader now verifies this marker explicitly.
- **Additional subsampled-format crash fixed.** Neural allocated a one-row scratch video frame using the input format. YUV420 requires even frame heights and aborted during frame creation. Replaced this frame with bounded per-call stack arrays for at most 225 kernel samples and one bias node. Added RGB24, YUV420P10 and GRAYS training/output cases.

MSVC build and link passed, and the Meson kernel test passed 1/1. The complete runtime suite passed with added Neural training, save/load, center-only model, failed-frame, failed-save, malformed/truncated model, oversized-kernel and smaller-trainer cases. F1QClean/F1QLimit normal creation and missing Rotate angle were also exercised. Allocation failure and heap-leak instrumentation remain pending.

## Known Issues

- **FFTW AVX2+FMA flag override (GCC only)**
  - FFTW's CMakeLists overwrites `-mavx2` with `-mfma` for AVX2 codelets, tripping its AVX2 sanity check
  - Dormant on MSVC; would break a Linux CI build with `ENABLE_AVX2=ON`
  - Fix if needed: merge the flags in the tarball's CMakeLists
- **Compile warnings**
  - unused variables and one `C4244` narrowing conversion in `F2QuiverSpectralDisplay.h`
  - intentional, not addressed
- **Partial test coverage**
  - most frequency-domain filters still rely on manual probes rather than automated tests
- **Intentionally preserved quirks**
  - F2Q filter formulas
  - GridHelper coefficients
  - F2Quiver log LUT
  - colorBox float chroma `-128/255` mapping
  - `moveDeBarrel` `dots=0`

## Remaining Works

- **Pixel-filter computation review** still outstanding for:
  - `modBokeh`
  - `Pattern`
  - `Grid`
  - `Jitter`
  - `Circles`
  - `colorBox`
  - `modNeural`
  - `modVeed`
  - `StepFilter`
  - `Mean`
- **Full audits not done**
  - SIMD-vs-scalar bit-exactness beyond the kernel test, and the FFT domain
  - Note: the Round 4 plan mutex covers the **static** build only:
    - the dynamic fallback (`-Dstatic_fftw=false`) still creates/destroys plans without serialization
- **Runtime coverage**
  - Linux/macOS and AArch64 execution pending
- **`modFan` tolerance truncation**
  - `plus`/`minus` computed as `tol * (1 << nbits)` truncated to uint8/uint16 (e.g. `0.02 * 256 = 5.12 → 5`)
  - Inherited behavior, unchanged

## License

1. GPL-3.0-or-later (original VCM plugin by V.C. Mohan, 2015–2021).
2. I do not consider myself the author of this project. The code for this project was primarily written using the AI model Qwen4-35b-a3b-GSQ-RCO-Q4_k_s (vibe coding).
3. I was mainly responsible for planning, documentation, research, and testing; I did not write any code.
