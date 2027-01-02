# Frequency-domain filters guide

[中文](FrequencyDomain_ZH.md) · [Parameter reference](Parameters.md)

This page is a companion explanation for the frequency-domain filters in [Parameters.md](Parameters.md). It explains the shared mental model and how to read their parameters. For defaults, types, and exact ranges, use the parameter reference; this page does not duplicate its tables.

**Scope**: the current API v4 VCM_VS filters (`F1Quiver`, `F1QClean`, `F1QLimit`, `F2Quiver`, `F2QLimit`, `F2QBlur`, `F2QSharp`, `F2QCorr`, `F2QBokeh`). Similar or identically named filters in the legacy manyPlus documentation (such as `F1QTest` and `F2Qlimit`) may have different parameters and limits; do not apply this page to them directly.

## Unified mental model

The frequency-domain filters fall into two families:

- **F1 series: per-row 1D frequency domain**
  - **Processing**: analyzes or filters each row horizontally.
  - **Scale**: `0–512`, where `512` corresponds to the Nyquist frequency.
  - **Use cases**: row-spectrum peaks, horizontal periodic noise, and per-row frequency-domain design.
    - Examples: analog ghosting, scan-line banding, inkjet banding noise.
  - **Filters**: `F1Quiver`, `F1QClean`, `F1QLimit`.

- **F2 series: 2D frequency domain**
  - **Processing**: analyzes or filters the whole frame in 2D frequency space.
  - **Coordinates**: the full transform dimension is `512` units, with a half-axis limit of `256` (some old error messages still say `250`; rely on `256`).
  - **Use cases**: 2D frequency-domain design, PSF blur/inverse filtering, 2D peak limiting, cross-correlation, and frequency-domain sharpness selection.
    - Examples: diagonal moiré, sensor grid noise, motion-blur recovery, lens bokeh transitions.
  - **Filters**: `F2Quiver`, `F2QLimit`, `F2QBlur`, `F2QSharp`, `F2QCorr`, `F2QBokeh`.

**Common constraints**

- **Input format**: dimensions must be nonzero and constant, in RGB, YUV, or Gray.
  - `F2QBokeh` requires RGB, YUV444, or Gray.
  - `F2QCorr` additionally requires two clips with constant and identical format, dimensions, and frame count.
- **Parameter style**: parameters specify **frequency/gain rules, geometric regions, limit percentages, PSF models, or selection thresholds**, rather than raw spectrum arrays.
- **Test mode**: `test != 0` usually enters spectrum/test display mode; `gamma` is read only in test mode.
  - `F1Quiver` test mode also requires `H ≥ 80`.
- **Homomorphic processing**: `morph != 0` enables homomorphic filtering. See *What “homomorphic filtering” means here* below.

## Filter selection table

| Filter     | Purpose                                                                                                           | Key parameters / reading                                                                                                                                                                                                                                                    |
|------------|-------------------------------------------------------------------------------------------------------------------|-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `F1Quiver` | Per-row frequency-domain filtering or spectrum inspection (e.g., horizontal banding)                              | Core parameter `filter`: with `custom=1`, use `[frequency, gain percentage]` pairs; in normal mode, use quadruples `[type, frequency, third, degree]` (`type=0` attenuates an interval, `1` cuts high frequencies, `2` cuts low frequencies, `3` band-pass, `4` band-stop). |
| `F1QClean` | Suppresses row-spectrum peaks in a specified frequency interval (e.g., inkjet banding noise)                      | `span` sets neighborhood width;<br /> `fromf`/`upto` set the frequency interval (valid ranges depend on `span`).                                                                                                                                                                  |
| `F1QLimit` | Limits specified row-spectrum peaks (e.g., fixed-frequency hum interference)                                      | `span` is the search span, `limit` is the limit percentage, and `freqs` gives 1–10 frequency points.                                                                                                                                                                        |
| `F2Quiver` | Chains 2D frequency-domain filters (e.g., diagonal/mesh patterns)                                                 | `fspec` is 1–12 five-tuples `[symmetry, type, a, b, degree]`: `symmetry` selects circular/horizontal/vertical/angular-sector/point;<br /> `type` selects low-cut/high-cut/band-pass/band-stop/notch.<br /> Always supply all five fields.                                               |
| `F2QLimit` | Limits peaks near specified 2D frequency coordinates (e.g., periodic grid dots)                                   | `fspec` is 1–20 triples `[horizontal frequency, vertical frequency, limit percentage]`: horizontal `0–255`, vertical `−256–255`, limit `0–99`.<br /> `warn`: 0 accept all,<br /> 1 reject frequency origin point,<br /> 2 also reject frequency axes.                                          |
| `F2QBlur`  | Applies a linear or circular PSF in frequency space (e.g., simulated drag/defocus)                                | `line` selects linear vs. circular;<br /> `x`/`y` give linear endpoints or circular radius (cannot both be zero).                                                                                                                                                                 |
| `F2QSharp` | Inverse filtering using a linear or circular blur model (e.g., motion deblurring)                                 | `line` selects the model;<br /> `wn` white-noise regularization;<br /> `x`/`y` PSF coordinates;<br /> `scale` inverse-filter scale;<br /> `ham`/`frad` control the Hamming window.                                                                                                                  |
| `F2QCorr`  | Cross-correlates two clips to measure displacement (e.g., frame-to-frame shift alignment)                         | `bclip` is the second input; only when `txt != 0` does it write a text file, and `filename/sf/ef/every` are read only in that mode.                                                                                                                                         |
| `F2QBokeh` | Selects between the original and blurred clip based on frequency-domain sharpness (e.g., depth-of-field blending) | `clipb` is the blurred clip;<br /> `grid` is the analysis grid;<br /> `thresh` is the sharpness threshold;<br /> `rgb`/`yuv` select detection channels.                                                                                                                                       |

**Summary**

- **Dimensions**: F1 works on row-direction frequency; F2 works on 2D frequency.
- **Response vs. peaks**: Quiver designs responses; Clean/Limit clean up or limit peaks.
- **Models vs. analysis**: F2QBlur/F2QSharp are PSF and inverse-filtering tools; F2QCorr/F2QBokeh are analysis/selection tools.

## Unified parameter reading

The frequency-domain parameters fall into five categories:

- **Filter-design parameters**
  - Filters: `F1Quiver.filter`, `F2Quiver.fspec`, `F2QLimit.fspec`.
  - Reading: frequency coordinate + geometric symmetry + filter type + degree/bandwidth/angle.
  - Array length limits and field counts:
    - `F1Quiver`: at most 16 quadruples in normal mode, or 32 pairs in custom mode.
    - `F2Quiver`: at most 12 five-tuples.
    - `F2QLimit`: at most 20 triples.

Reading the grouped parameters field by field:

- `F1Quiver.filter` — custom pairs `[frequency, gain_percent]`:
  - `frequency`: 0–512, strictly increasing across pairs.
  - `gain_percent`: 1–100.
- `F1Quiver.filter` — ordinary quartets `[type, frequency, third, degree]`:
  - `type`: `0` attenuates an interval, `1` low pass (cuts high frequencies), `2` high pass (cuts low frequencies), `3` band pass, `4` inverse band pass.
  - `frequency`: 1–512.
  - `third`: under `type 0`, the interval end (`frequency`–512); under types 3–4, bandwidth percent (1–100); types 1–2 ignore it.
  - `degree`: 1–12.
- `F2Quiver.fspec` — five-tuples `[symmetry, type, a, b, degree]`:
  - `symmetry`: `1` circular, `2` horizontal, `3` vertical, `4` angular fan, `5` point.
  - `type`: `1` low cut, `2` high cut, `3` band pass, `4` band reject, `5` notch.
  - `a`: symmetries 1–3 with types 1, 2 or 5 take 0–255; with types 3–4, `0 ≤ a < b ≤ 256`; symmetry 4 uses angles (see `Parameters.md`); symmetry 5 uses a signed point coordinate (−256–256).
  - `b`: upper band end or angle for types 3–4, second point coordinate for symmetry 5, otherwise present but unused.
  - `degree`: 1–24.
- `F2QLimit.fspec` — triples `[horizontal_frequency, vertical_frequency, limit_percent]`:
  - `horizontal_frequency`: 0–255.
  - `vertical_frequency`: −256–255.
  - `limit_percent`: 0–99.

- **Peak cleaning/limiting parameters**
  - `F1QClean`: `span`, `fromf`, `upto`.
  - `F1QLimit`: `span`, `limit`, `freqs`.
  - `F2QLimit`: `grid`, `inner`, `warn`, `fspec`.
  - Note: valid ranges often depend on `span` or `grid`; treat them as relative limits.

- **PSF / inverse-filter parameters**
  - Shared (`F2QBlur`, `F2QSharp`): `line`, `x`, `y`.
    - Valid ranges for `x` and `y` depend on linear vs. circular mode, and they cannot both be zero.
  - `F2QSharp` only: `wn`, `scale`, `ham`, `frad`.

- **Mode and display parameters**
  - `morph`: homomorphic processing.
  - `test`: test/spectrum display.
  - `gamma`: read only in test mode; its range differs between F1 and F2.
  - `F2QCorr.txt`: only when nonzero does it enter text-file recording mode; the other recording parameters are read only in that mode.

- **Channel-selection parameters**
  - Filters: `F2QSharp` and `F2QBokeh` (`rgb`/`yuv`).
  - Rules: arrays follow R/G/B or Y/U/V order; missing entries repeat the last entry or use documented defaults, and at least one channel must be enabled.

**Common pitfalls**

- **Scale mismatch**: F1 `frequency` uses the `0–512` row-spectrum scale; F2 uses a 2D coordinate system (in `F2QLimit`, horizontal is `0–255` and vertical is `−256–255`).
- **Legacy `F1QClean` half scale**: the legacy manyPlus `F1QClean` used `0–256`, rejecting `upto` above `256 - span/2`. The current version uses `0–512` (see `Parameters.md`). Migrate by doubling `from`/`upto` and approximately doubling `span` (nearest odd value, at most 63).
- **No `F2QClean` half-scale issue**: there is no `F2QClean` in either version; `F2QLimit` is the 2D analogue, and its `fspec` coordinates use the same `0–255` / `−256–255` scale in both versions — do not double them. Only `grid`/`inner` changed meaning (legacy: direct FFT-bin offsets; current: 512-scale values).
- **Full tuple length**: `F2Quiver` five-tuples must always contain all five fields, even when some fields are unused in the current design.
- **Outdated error text**: the old `F2QLimit` message stating “five entries per group” is outdated; the current format is triples.
- **Absolute validation**: `F2QCorr` explicit `cx`/`cy` values are validated by absolute value and stored internally as positive search ranges.
- **Mode constraints**: `F1Quiver` custom-mode frequencies must be strictly increasing (with gains as percentages); in normal mode, `degree` is `1–12`.

## What “homomorphic filtering” means here

In the documentation, `F1Quiver` and `F2Quiver` have a `morph` parameter described as “nonzero enables homomorphic processing.” Here, “homomorphic” means **homomorphic filtering** (unrelated to mathematical morphology).

Homomorphic filtering targets a multiplicative model:

$$
f(x,y)=i(x,y)\cdot r(x,y)
$$

where $i$ represents an illumination/low-frequency multiplicative component and $r$ represents a reflectance/detail component. Because linear filters struggle to separate multiplicative components directly, the standard approach is:

1. **Log transform**: convert multiplication into addition:
   $$
   \log f=\log i+\log r
   $$
2. **Forward transform**: move to the frequency domain.
3. **Filter**: multiply by a frequency-domain filter $H(u,v)$.
4. **Inverse transform**: return to the spatial domain.
5. **Exponentiate**: restore the image.

Thus, `morph=1` is an option of `F1Quiver`/`F2Quiver` that **performs the frequency-domain filtering in the log domain**, allowing you to handle multiplicative illumination/reflectance components, compress dynamic range, or enhance details.
  - Examples: lifting backlit shadows, enhancing detail in dark regions, correcting uneven lighting.
