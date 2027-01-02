# VCM parameter reference

[中文](Parameters-ZH.md) · [README](../README.md)

This reference describes all 32 functions registered in the current API v4 source. Names, types and required arguments follow `src/vcm.cpp`. Defaults and constraints follow each constructor and its processing code. Numeric bounds are inclusive unless an inequality says otherwise. Some legacy error messages contain different bounds.

## Filter index

- [Amp](#amp), [Fan](#fan), [Hist](#hist), [Median](#median), [GBlur](#gblur), [MBlur](#mblur), [Neural](#neural), [Variance](#variance), [SaltPepper](#saltpepper), [Veed](#veed), [Mean](#mean)
- [F1Quiver](#f1quiver), [F1QClean](#f1qclean), [F1QLimit](#f1qlimit), [F2Quiver](#f2quiver), [F2QLimit](#f2qlimit), [F2QBlur](#f2qblur), [F2QSharp](#f2qsharp), [F2QCorr](#f2qcorr), [F2QBokeh](#f2qbokeh)
- [Rotate](#rotate), [DeBarrel](#debarrel), [Reform](#reform), [Fisheye](#fisheye)
- [ColorBox](#colorbox), [Grid](#grid), [Pattern](#pattern), [Jitter](#jitter), [DeJitter](#dejitter), [Bokeh](#bokeh), [StepFilter](#stepfilter), [Circles](#circles)

## Conventions

- Call filters through `core.vcm`, for example `core.vcm.Fan(clip, plus=0.02, minus=0.02)`.
- `vnode` means a VapourSynth `VideoNode`. Every function except `ColorBox` requires `clip`. This common argument is omitted from the tables below.
- `int[]` and `float[]` accept Python lists. Array positions describe individual channels or specification fields. Plane masks use channel order R, G, B for RGB and Y, U, V for YUV. They contain flags for each plane, rather than plane indices.
- A dash in the default column means the argument is required. “Required when” describes a constructor requirement on an otherwise optional registered argument. Parameters with a stated reading condition retain their defaults outside that branch.
- Integer boolean parameters marked “nonzero” accept any nonzero integer as true. Other boolean parameters explicitly list `0–1`.
- Coordinates and kernel dimensions use pixels. `W`, `H` and `N` mean input width, height and frame count. Integer divisions truncate. Frame numbers start at zero.
- Float thresholds must be finite where checked. Use integer planar formats or 32-bit float, subject to the restrictions below. Half-float input is rejected. Floating RGB/Gray/luma normally use 0–1 and YUV chroma is centered on zero. Filters apply their existing sample scaling, independent of frame range metadata.
- Constant format and dimensions are required by the FFT, geometric, histogram, training and test-pattern filters that validate them. `Jitter`, `DeJitter`, `DeBarrel`, `Fisheye`, `Bokeh` and `F2QBokeh` require full-resolution planes, including YUV444.

## Denoising, blur and modification

### Amp

Local sharpening and smoothing. RGB, YUV and Gray are supported.

| Parameter  | Type  | Default        | Meaning and constraints                                                                                                                          |
|------------|-------|----------------|--------------------------------------------------------------------------------------------------------------------------------------------------|
| `useclip`  | int   | 0              | Nonzero enables the auxiliary clip.                                                                                                              |
| `sclip`    | vnode | — when enabled | Required when `useclip` is nonzero.<br /> Must have the same constant video information as `clip`, including format, dimensions and frame count. |
| `connect4` | int   | 1              | 0–1.<br /> Select 4-connected neighbors with 1, 8-connected with 0.                                                                              |
| `sh`       | int[] | —              | 1–3 sharpening values, each −5–5.<br /> Missing channels repeat the last value.<br /> Zero disables sharpening for that plane.                   |
| `sm`       | int[] | —              | 1–3 smoothing values, each 0–10.<br /> Missing channels repeat the last value.<br /> Zero disables smoothing for that plane.                     |

At least one value across `sh` and `sm` must be nonzero. The `sm` validator accepts 10 despite an error message mentioning 5.

### Fan

Horizontal adaptive noise filtering.

| Parameter | Type  | Default | Meaning and constraints                                |
|-----------|-------|---------|--------------------------------------------------------|
| `span`    | int   | 5       | Odd integer, 3–51.<br /> Horizontal neighborhood size. |
| `edge`    | int   | 1       | 0–1.<br /> Edge-preservation switch.                   |
| `plus`    | float | 0.02    | 0–0.5.<br /> Positive sample tolerance.                |
| `minus`   | float | 0.02    | 0–0.5.<br /> Negative sample tolerance.                |
| `uv`      | int   | 1       | 0–1.<br /> Enable YUV chroma processing.               |

`plus` and `minus` are registered as floats. Integer tolerances are truncated after multiplication by `2**bitsPerSample`, including multiplication by 256 for 8-bit input. Float input uses the tolerances directly.

### Hist

Luma histogram equalization or matching. Constant YUV or Gray input is required.

`table` pairs are `[luma_percent, population_percent]`:
- `luma_percent`: 0–100. Values strictly increase across pairs.
- `population_percent`: 0–100. Type 3 requires a positive population sum; type 4 requires nondecreasing cumulative populations.

| Parameter | Type  | Default         | Meaning and constraints                                                                                                                                                                                                                                                                                                     |
|-----------|-------|-----------------|-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `type`    | int   | 1               | 1 equalization,<br /> 2 reference-frame matching,<br /> 3 population-table matching,<br /> 4 cumulative-population matching.                                                                                                                                                                                                |
| `clipm`   | vnode | `clip`          | Read for type 2.<br /> Matching clip must be constant YUV.                                                                                                                                                                                                                                                                  |
| `mf`      | int   | 0               | Read for type 2.<br /> Reference frame in `clipm`,<br /> 0 through its last frame.                                                                                                                                                                                                                                          |
| `table`   | int[] | — for types 3–4 | 2–20 pairs `[luma_percent, population_percent, ...]`.<br /> Luma values strictly increase within 0–100.<br /> Population values are 0–100.<br /> Type 3 requires a positive population sum.<br /> Type 4 requires nondecreasing cumulative populations and a positive final value in the interpolated cumulative histogram. |
| `window`  | int   | 0               | 0–1.<br /> Enable local window processing.<br /> Falls back to full-frame processing when either dimension is below 200.                                                                                                                                                                                                    |
| `limit`   | int   | 0               | 0–99.<br /> Percentage adjustment limiter.<br /> Zero permits full adjustment.                                                                                                                                                                                                                                              |

### Median

Adaptive median filtering.

| Parameter | Type  | Default                           | Meaning and constraints                                                                                                                                                                          |
|-----------|-------|-----------------------------------|--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `maxgrid` | int   | 5                                 | Odd integer, 3–11.<br /> Maximum adaptive window size.                                                                                                                                           |
| `plane`   | int[] | RGB/Gray `[1,1,1]`, YUV `[1,0,0]` | If supplied, at least 3 entries.<br /> The first 3 are read and must each be 0–1, with at least one enabled.<br /> Additional entries are ignored.<br /> Gray has only its first physical plane. |

### GBlur

Gaussian blur.

| Parameter | Type  | Default | Meaning and constraints                       |
|-----------|-------|---------|-----------------------------------------------|
| `ksize`   | int   | 5       | Odd integer, 3–11.<br /> Kernel size.         |
| `sd`      | float | 1.5     | Finite value ≥0.01.<br /> Standard deviation. |

For integer input, the combination must retain an effective outer kernel weight at the input bit depth. A combination rejected as ineffective needs a smaller `ksize` or larger `sd`.

### MBlur

Spatial motion or focal blur.

| Parameter | Type | Default | Meaning and constraints                                     |
|-----------|------|---------|-------------------------------------------------------------|
| `type`    | int  | 1       | 1 linear,<br /> 2 rectangular,<br /> 3 circular focal blur. |
| `x`       | int  | 5       | −100–100.<br /> Horizontal blur extent.                     |
| `y`       | int  | `x`     | −100–100.<br /> Vertical blur extent.                       |

`x` and `y` must not both be zero. Linear and rectangular modes use their absolute extents. Circular mode uses `abs(x)` as the radius and ignores `y`.

### Neural

Train a local neural filter or load saved weights. Constant RGB, YUV or Gray input is required.

| Parameter | Type  | Default         | Meaning and constraints                                                                                                           |
|-----------|-------|-----------------|-----------------------------------------------------------------------------------------------------------------------------------|
| `txt`     | data  | `"none"`        | `"none"` trains, `"save"` trains and writes a model, `"read"` loads a model.                                                      |
| `fname`   | data  | — for read/save | Model file path, required for `"read"` and `"save"`.<br /> Stored in a 200-byte filename buffer.                                  |
| `tclip`   | vnode | — for training  | Required for `"none"` and `"save"`.<br /> Same constant pixel format as `clip`.<br /> The training rectangle must fit both clips. |
| `xpts`    | int   | 3               | Training only.<br /> Positive odd horizontal kernel size, at most 225.                                                            |
| `ypts`    | int   | `xpts`          | Training only.<br /> Positive odd vertical kernel size, at most 225.<br /> Product `xpts*ypts` must be 9–225.                     |
| `tlx`     | int   | `xpts`          | Training rectangle left coordinate.<br /> At least `xpts/2`.                                                                      |
| `tty`     | int   | `ypts`          | Training rectangle top coordinate.<br /> At least `ypts/2`.                                                                       |
| `trx`     | int   | `W-xpts`        | Training rectangle right bound.<br /> At most `min(W, trainer_width)-xpts/2`.                                                     |
| `tby`     | int   | `H-ypts`        | Training rectangle bottom bound.<br /> At most `min(H, trainer_height)-ypts/2`.                                                   |
| `iter`    | int   | 200             | Training only.<br /> Iterations, ≥1.                                                                                              |
| `bestof`  | int   | 1               | Training only.<br /> Number of weight sets, 1–10.                                                                                 |
| `wset`    | int   | 0               | Training only, 0–1.<br /> Use a time-based random seed with 1.                                                                    |
| `rgb`     | int   | 1               | RGB training only.<br /> Channel 0 red,<br /> 1 green,<br /> 2 blue.                                                              |

The training rectangle uses width `trx-tlx` and height `tby-tty`. Each must accommodate the kernel, and its area must be at least 10,000 pixels. Training uses the initial source/training frames during initialization. In read mode the file supplies the kernel and weights.

The text model starts with `vcMod_Neural_xpts_ypts_inodes_and_Weights`, followed by the family token `RGB`, `YUV` or `GREY`, `bitdepth` and the matching bit depth, then `xpts ypts inodes`, `bias` and a finite bias value, followed by `inodes` finite weights. `inodes` must equal `xpts*ypts+1`. The same kernel-size constraints apply when loading. Models saved by the filter also contain trailing training diagnostics.

### Variance

Adjust local variance using a rectangle from a reference frame. Constant input is required.

| Parameter | Type | Default | Meaning and constraints                                                                            |
|-----------|------|---------|----------------------------------------------------------------------------------------------------|
| `lx`      | int  | —       | Reference rectangle left, 0 ≤ `lx` < W.                                                            |
| `wd`      | int  | —       | Positive rectangle width, `lx+wd` ≤ W.                                                             |
| `ty`      | int  | —       | Reference rectangle top, 0 ≤ `ty` < H.                                                             |
| `ht`      | int  | —       | Positive rectangle height, `ty+ht` ≤ H.                                                            |
| `fn`      | int  | 0       | Reference frame, 0–N−1.                                                                            |
| `uv`      | int  | 1       | 0–1.<br /> Include chroma.<br /> The reference rectangle must contain chroma samples when enabled. |
| `xgrid`   | int  | 5       | Explicit values must satisfy 3 ≤ `xgrid` < W.<br /> Local window width.                            |
| `ygrid`   | int  | 5       | Explicit values must satisfy 3 ≤ `ygrid` < H.<br /> Local window height.                           |

### SaltPepper

Remove isolated bright and dark impulses.

| Parameter | Type  | Default   | Meaning and constraints                                                                                                                                                          |
|-----------|-------|-----------|----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `planes`  | int[] | `[3,3,3]` | First 3 entries are read, missing entries default to 3.<br /> Each is 0 bypass,<br /> 1 salt,<br /> 2 pepper,<br /> 3 both.<br /> At least one applicable plane must be enabled. |
| `tol`     | int   | 3         | 0–5.<br /> Tolerance in units of 1/200 of sample range, truncated for integer samples.                                                                                           |
| `avg`     | int   | 1         | 0–1.<br /> Replace using the neighbor average with 1, the corresponding extremum with 0.                                                                                         |

### Veed

Gaussian-weighted denoising with asymmetric tolerances.

| Parameter | Type  | Default   | Meaning and constraints                                                                                                      |
|-----------|-------|-----------|------------------------------------------------------------------------------------------------------------------------------|
| `str`     | int   | 5         | 1–8.<br /> Gaussian strength.                                                                                                |
| `rad`     | int   | 5         | 1–8.<br /> Neighborhood radius.                                                                                              |
| `planes`  | int[] | `[1,1,1]` | First 3 entries are read, each 0–1.<br /> Missing entries default to 1.<br /> At least one applicable plane must be enabled. |
| `plimit`  | int[] | `[3,3,3]` | First 3 entries, each 0–10.<br /> Missing entries default to 3.<br /> Positive tolerance.                                    |
| `mlimit`  | int[] | `[3,3,3]` | Same rules, negative tolerance.                                                                                              |

Tolerances use `2**bits/200` per unit for integer input and `1/200` for float input. The constructor rejects `rad`/`str` combinations whose outer Gaussian weight falls below `2/255`.

### Mean

Neighborhood mean filtering with tolerance.

| Parameter | Type  | Default | Meaning and constraints                              |
|-----------|-------|---------|------------------------------------------------------|
| `grid`    | int   | 5       | Odd integer, 3–11.<br /> Window size.                |
| `tol`     | float | 0.05    | Finite, 0.01–1.0.<br /> Normalized sample tolerance. |

## Frequency-domain filters

These filters require constant RGB, YUV or Gray input with nonzero dimensions. The current source defines `NYQUIST=512`. F1 frequencies run on a 0–512 scale with 512 at Nyquist. F2 coordinates use 512 units per full transform dimension, so their half-axis limit is 256. Some error strings still mention 250.

> Overview of F1/F2 families, parameter patterns, and what `morph` means: [Frequency-domain filters explained](FrequencyDomain.md).

### F1Quiver

Row-wise frequency filtering or spectrum inspection.

| Parameter | Type  | Default                   | Meaning and constraints                                                                                      |
|-----------|-------|---------------------------|--------------------------------------------------------------------------------------------------------------|
| `filter`  | int[] | —                         | At most 64 integers.<br /> Custom mode uses 1–32 pairs, ordinary mode uses 1–16 quartets, as detailed below. |
| `morph`   | int   | 0                         | Nonzero enables homomorphic processing.                                                                      |
| `custom`  | int   | 0                         | Nonzero selects custom frequency/gain pairs.                                                                 |
| `test`    | int   | 0                         | Nonzero displays spectra and the designed response.<br /> Requires H ≥80.                                    |
| `strow`   | int   | 0                         | First analysis row, 0–H−1.                                                                                   |
| `nrows`   | int   | `max(1,min(H/2,H-strow))` | Analysis row count, ≥1 and `strow+nrows` ≤ H.                                                                |
| `gamma`   | float | 0.05                      | Read in test mode.<br /> Finite, 0.00001–1.0.<br /> Spectrum display scaling.                                |

Custom pairs are `[frequency, gain_percent]`:
- `frequency`: 0–512. Frequencies strictly increase across pairs.
- `gain_percent`: 1–100, including a strictly positive lower bound.

Ordinary quartets are `[type, frequency, third, degree]`:
- `type`
  - `0` attenuates a frequency interval
  - `1` Low pass (cuts high frequencies)
  - `2` High pass (cuts low frequencies)
  - `3` Band pass
  - `4` Inverse band pass (blocks a band).
- `frequency`: 1–512.
- `third`
  - Under `type 0`, the interval end, from `frequency` through 512.
  - Under `type 3–4`, bandwidth percent, 1–100.
  - Types 1–2 ignore the 3rd field.
- `degree`: 1–12.

### F1QClean

Suppress row-spectrum peaks over a frequency interval.

| Parameter | Type | Default    | Meaning and constraints                                       |
|-----------|------|------------|---------------------------------------------------------------|
| `span`    | int  | 5          | Odd integer, 3–63.<br /> Spectral neighborhood span.          |
| `fromf`   | int  | 30         | Explicit values must be between `10+span/2` and `245-span/2`. |
| `upto`    | int  | `502-span` | Explicit values must be between `fromf+span` and `502-span`.  |

> **Scale differs from legacy manyPlus `F1QClean`:** this version uses the full
> `0–512` Nyquist scale, whereas the legacy AviSynth version used the half scale
> `0–256` (its `upto` was rejected above `256 - span/2`, with the error
> “upto value must be less than 256 minus half of span”). To migrate a legacy
> call, double `from`, `upto` and approximately double `span` — `span` must be
> an odd integer in `3–63`, so take the odd value nearest to twice the legacy
> `span`; legacy `span > 31` cannot be reproduced exactly. Copying legacy
> values unchanged would clean only half the intended frequency range.

### F1QLimit

Limit selected row-spectrum peaks.

| Parameter | Type  | Default | Meaning and constraints                                       |
|-----------|-------|---------|---------------------------------------------------------------|
| `span`    | int   | 15      | Odd integer, 3–63.<br /> Spectral search span.                |
| `limit`   | int   | 50      | 0–99.<br /> Limiting percentage.                              |
| `freqs`   | int[] | —       | 1–10 frequencies, each from `10+span/2` through `502-span/2`. |

### F2Quiver

Cascade two-dimensional frequency filters.

| Parameter | Type  | Default | Meaning and constraints                                                               |
|-----------|-------|---------|---------------------------------------------------------------------------------------|
| `frad`    | int   | 32      | Read when `ham` is enabled. 10–50, spatial window radius as a percentage of min(W,H). |
| `ham`     | int   | 0       | Nonzero enables Hamming windowing.                                                    |
| `test`    | int   | 0       | Nonzero enables spectral display.                                                     |
| `morph`   | int   | 0       | Nonzero enables homomorphic processing.                                               |
| `gamma`   | float | 0.05    | Test mode only.<br /> Finite, 0.00001–5.0.                                            |
| `fspec`   | int[] | —       | 1–12 groups of 5 integers `[symmetry,type,a,b,degree]`.                               |

Each `fspec` group is `[symmetry, type, a, b, degree]`:
- `symmetry`
  - `1` circular
  - `2` horizontal
  - `3` vertical
  - `4` angular fan
  - `5` point
- `type`
  - `1` low cut
  - `2` high cut
  - `3` band pass
  - `4` band reject
  - `5` notch
- `a`
  - Symmetries 1–3 with types 1, 2 or 5: 0–255.
  - Symmetries 1–3 with types 3–4: `0 ≤ a < b ≤ 256`.
  - Symmetry 4 (angles in degrees): types 1, 2 and 5 require `a` in 1–89 or 91–179; types 3–4 require `a` in 1–88 or 91–178, `a < b ≤179`, and if `a <89` then `b ≤89`.
  - Symmetry 5: signed point coordinate, −256–256.
- `b`
  - Band types 3–4 under symmetries 1–3: the upper end, with `a < b ≤ 256`.
  - Symmetry 4: the upper angle, subject to the `a` rules above.
  - Symmetry 5: signed point coordinate, −256–256.
  - Types 1, 2 and 5 under symmetries 1–3: present but unused.
- `degree`: 1–24.
- All groups contain five fields, including fields unused by the selected design.

### F2QLimit

Limit spectral peaks near selected 2D coordinates.

| Parameter | Type  | Default   | Meaning and constraints                                                                                                                                                            |
|-----------|-------|-----------|------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `grid`    | int   | 10        | 1–50.<br /> Search-region size in F2 frequency units.                                                                                                                              |
| `inner`   | int   | `grid/10` | 0–`grid`.<br /> Inner limiting region.                                                                                                                                             |
| `warn`    | int   | 1         | 0–2.<br /> 0: Accept all.<br /> 1: Reject frequency origin point (search regions containing the origin).<br /> 2: Also reject frequency axes (search regions meeting either axis). |
| `fspec`   | int[] | —         | 1–20 triplets `[horizontal_frequency,vertical_frequency,limit_percent]`.<br /> Horizontal 0–255, vertical −256–255, limit 0–99.                                                    |

Each `fspec` triplet is `[horizontal_frequency, vertical_frequency, limit_percent]`:
- `horizontal_frequency`: 0–255.
- `vertical_frequency`: −256–255.
- `limit_percent`: 0–99.

The implementation validates the scaled search region during initialization. Its error message describing groups of five is outdated.

> **No `F2QClean`, and no half-scale difference:** unlike `F1QClean`, there is
> no 2D `F2QClean`; `F2QLimit` is the 2D analogue. Its `fspec` frequency
> coordinates use the same `0–255` / `−256–255` scale in legacy manyPlus
> `F2Qlimit` and in this version, so they are **not doubled** when migrating.
> The difference is `grid`/`inner`: legacy values were used directly as FFT-bin
> offsets (`grid` 1–40, `inner` 0–5), whereas this version converts them from
> the 512 scale (`grid` 1–50, `inner` 0–`grid`) and clamps the search/limit
> windows. Legacy `fspec` allowed at most 12 triplets and `y` only to ±255.

### F2QBlur

Apply a linear or circular point-spread function in the frequency domain.

| Parameter | Type | Default | Meaning and constraints                                                                                                  |
|-----------|------|---------|--------------------------------------------------------------------------------------------------------------------------|
| `line`    | int  | 1       | Nonzero selects linear blur, zero selects circular blur.                                                                 |
| `x`       | int  | 2       | Explicit values 0–W/8 for linear mode, 1–W/8 for circular mode.<br /> Linear endpoint coordinate or circular PSF radius. |
| `y`       | int  | 2       | Explicit values −H/8 through H/8.<br /> Vertical linear endpoint coordinate; ignored in circular mode.                   |

`x` and `y` must not both be zero.

### F2QSharp

Inverse filtering using a linear or circular blur model.

| Parameter | Type  | Default   | Meaning and constraints                                                                                                                   |
|-----------|-------|-----------|-------------------------------------------------------------------------------------------------------------------------------------------|
| `line`    | int   | 0         | 0–1.<br /> Select linear model with 1, circular with 0.                                                                                   |
| `wn`      | float | 0.05      | Finite, 0.0001–0.99.<br /> White-noise regularization.                                                                                    |
| `x`       | int   | 2         | Explicit values 0–W/8 for linear mode, 1–W/8 for circular mode.<br /> Linear endpoint coordinate or circular PSF radius.                  |
| `y`       | int   | 2         | Explicit values −H/8 through H/8.<br /> Vertical linear endpoint coordinate; ignored in circular mode.<br /> Both extents cannot be zero. |
| `frad`    | int   | 30        | Read when `ham` is nonzero. 10–50 percent of the smaller frame dimension.                                                                 |
| `ham`     | int   | 0         | Nonzero enables Hamming windowing.                                                                                                        |
| `scale`   | float | 0.45      | Finite, 0.000001–1000000.<br /> Inverse-filter scale.                                                                                     |
| `rgb`     | int[] | `[1,1,1]` | RGB only, at most 3 flags.<br /> Nonzero enables a plane.<br /> Missing entries repeat the preceding flag.                                |
| `yuv`     | int[] | `[1,0,0]` | YUV only, same array rules.<br /> Gray processes luma.                                                                                    |

### F2QCorr

Cross-correlate two clips. Both must have the same constant format, dimensions and frame count.

| Parameter  | Type  | Default                                | Meaning and constraints                                                                                          |
|------------|-------|----------------------------------------|------------------------------------------------------------------------------------------------------------------|
| `bclip`    | vnode | —                                      | Second clip.                                                                                                     |
| `txt`      | int   | 0                                      | Nonzero writes displacement measurements to a text file.<br /> All remaining options are read only in this mode. |
| `cx`       | int   | `max(1,min(20,W/8))`                   | Explicit absolute value 1–W/8.<br /> Stored as a positive horizontal search extent.                              |
| `cy`       | int   | `max(1,min(cx,H/8))`                   | Uses the resolved positive `cx`.<br /> Explicit absolute value 1–H/8.                                            |
| `filename` | data  | — when `txt` is enabled                | Output text path.<br /> The file is opened for writing during initialization.                                    |
| `sf`       | int   | 0                                      | First recorded frame, 0–N−1.                                                                                     |
| `ef`       | int   | N−1                                    | Last recorded frame, `sf`–N−1.                                                                                   |
| `every`    | int   | `1 if ef-sf<=1000 else (ef-sf)/1000+1` | Positive record interval, at least the default value computed from the selected frame range.                     |

### F2QBokeh

Frequency-based sharp/blurred clip selection. Constant RGB, YUV444 or Gray input is required.

| Parameter | Type  | Default   | Meaning and constraints                                                                                                  |
|-----------|-------|-----------|--------------------------------------------------------------------------------------------------------------------------|
| `clipb`   | vnode | —         | Blurred input, same format and dimensions as `clip`.                                                                     |
| `grid`    | int   | 16        | 3–64.<br /> Analysis-grid size.                                                                                          |
| `thresh`  | float | 0.45      | Finite, 0–1.<br /> Sharpness selection threshold.                                                                        |
| `rgb`     | int[] | `[1,1,1]` | RGB detection mask, at most 3 entries, each 0–1.<br /> Missing entries repeat the last flag.<br /> At least one enabled. |
| `yuv`     | int[] | `[1,1,1]` | YUV detection mask, same rules.<br /> Gray uses its single plane.                                                        |

## Geometry and movement

### Rotate

Rotate an input window onto a background. Both clips require the same constant format and dimensions.

| Parameter | Type  | Default | Meaning and constraints                                                                                                                          |
|-----------|-------|---------|--------------------------------------------------------------------------------------------------------------------------------------------------|
| `bkg`     | vnode | —       | Background clip.                                                                                                                                 |
| `angle`   | float | —       | Finite initial rotation angle in degrees.<br /> Positive angles rotate content counterclockwise on screen.                                       |
| `dinc`    | float | 0       | Finite angle increment per frame, degrees/frame.<br /> Frame n uses `(angle+n*dinc) mod 360`.                                                    |
| `lx`      | int   | 0       | Window left, 0–W−2.                                                                                                                              |
| `wd`      | int   | W−lx    | Window width ≥2, `lx+wd` ≤ W.                                                                                                                    |
| `ty`      | int   | 0       | Window top, 0–H−2.                                                                                                                               |
| `ht`      | int   | H−ty    | Window height ≥2, `ty+ht` ≤ H.                                                                                                                   |
| `axx`     | int   | lx+wd/2 | Rotation-axis x coordinate.                                                                                                                      |
| `axy`     | int   | ty+ht/2 | Rotation-axis y coordinate.                                                                                                                      |
| `intq`    | int   | 2       | 0 nearest,<br /> 1 bilinear 2×2,<br /> 2 cubic 4×4,<br /> 3 Lanczos 6×6.<br /> Subsampled planes and edge samples fall back to nearest sampling. |

### DeBarrel

Radial distortion correction. Constant RGB, YUV444 or Gray input is required.

| Parameter | Type    | Default | Meaning and constraints                                                                                                                           |
|-----------|---------|---------|---------------------------------------------------------------------------------------------------------------------------------------------------|
| `abc`     | float[] | —       | Exactly 3 finite coefficients `[a,b,c]`.<br /> Method 1 requires each 0–0.5 and their sum ≤1.<br /> Method 2 uses only c, requiring `0 ≤ c <0.5`. |
| `method`  | int     | 2       | 1 Brown–Conrady model,<br /> 2 division model.                                                                                                    |
| `pin`     | int     | 0       | Nonzero selects pincushion correction.<br /> Default selects barrel correction.                                                                   |
| `q`       | int     | 1       | 1–4. 1 nine-point selection,<br /> 2 bilinear,<br /> 3 cubic,<br /> 4 Lanczos.                                                                    |
| `test`    | int     | 0       | Nonzero enables test dots and dimming.                                                                                                            |
| `dots`    | int     | 2       | Test mode only, 0–4.<br /> Larger values give closer test dots.<br /> The validator accepts zero.                                                 |
| `dim`     | float   | 0.25    | Test mode only, finite 0–1.<br /> Dimming amount, multiplier `1-dim`.                                                                             |

### Reform

Map a convex quadrilateral to a rectangle or reverse the mapping. Both clips require the same constant format and dimensions.

| Parameter | Type    | Default     | Meaning and constraints                                                                                                                                                                                                       |
|-----------|---------|-------------|-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `bkg`     | vnode   | —           | Background retained where source sampling falls outside the image.                                                                                                                                                            |
| `intq`    | int     | 2           | 0–3, same interpolation choices as Rotate.                                                                                                                                                                                    |
| `norm`    | int     | 1           | 0–1. 1 interprets supplied coordinates in normalized units, multiplying x by W−1 and y by H−1. 0 uses pixels.                                                                                                                 |
| `rect`    | float[] | Whole frame | If supplied, exactly `[x0,y0,x1,y1]`, opposite corners.<br /> Width and height must be nonzero.                                                                                                                               |
| `quad`    | float[] | —           | Exactly 8 finite values `[x0,y0,x1,y1,x2,y2,x3,y3]`, clockwise corners corresponding to top-left, top-right, bottom-right, bottom-left.<br /> Must pass convexity and nondegeneracy checks and yield an invertible transform. |
| `q2r`     | int     | 1           | 0–1. 1 maps quad to rect,<br /> 0 maps rect to quad.                                                                                                                                                                          |

The default rectangle covers `(0,0)` through `(W−1,H−1)` independently of `norm`. Normalized coordinates may extend outside 0–1. The error text for `norm` reverses its actual meaning. `soft` is absent from the public registration.

### Fisheye

Correct a fish-eye projection. Constant RGB, YUV444 or Gray input is required. Normal processing can change the output dimensions to a square derived from the projection. Test mode preserves input dimensions.

| Parameter | Type  | Default                                    | Meaning and constraints                                                                                                                                                                                                                                                                                                                                                                                                                                                                    |
|-----------|-------|--------------------------------------------|--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `method`  | int   | 3                                          | 1 orthographic,<br /> 2 linear,<br /> 3 equisolid,<br /> 4 panoramic,<br /> 5 radial.                                                                                                                                                                                                                                                                                                                                                                                                      |
| `xo`      | int   | W/2                                        | Fish-eye center x.                                                                                                                                                                                                                                                                                                                                                                                                                                                                         |
| `yo`      | int   | H/2                                        | Fish-eye center y.                                                                                                                                                                                                                                                                                                                                                                                                                                                                         |
| `frad`    | int   | `max(abs(xo),abs(W-xo),abs(yo),abs(H-yo))` | Radius.<br /> Explicit values must be ≥64.<br /> Radius ≤INT_MAX/2 and W×H ≤INT_MAX/4.<br /> The fish-eye region must intersect the frame.                                                                                                                                                                                                                                                                                                                                                 |
| `sqr`     | int   | 1                                          | Nonzero enables square-to-disc coordinate mapping.                                                                                                                                                                                                                                                                                                                                                                                                                                         |
| `rix`     | float | 1.15                                       | Finite, 1–1.5.<br /> Refraction-like scaling, not a measured lens refractive index:<br /> in methods 1–5, `sin α = sin θ / rix`, where `θ = atan(r_out / focal)` is the corrected perspective angle and `α` is the fisheye angle;<br /> `r_in` is then computed from `α` by the method's projection (`f·sin α`, `f·α`, `2f·sin(α/2)`, `2f·tan(α/2)` or `f·tan α`).<br /> `rix = 1` gives `α = θ`; larger values give a smaller `α` for a given `θ` and a larger output radius.<br /> `asin` arguments are clamped. |
| `fov`     | float | 120                                        | Finite, 40–170 degrees.<br /> Field of view.                                                                                                                                                                                                                                                                                                                                                                                                                                               |
| `test`    | int   | 0                                          | Nonzero enables test dots and dimming.                                                                                                                                                                                                                                                                                                                                                                                                                                                     |
| `dim`     | float | 0.25                                       | Test mode only.<br /> Finite, 0–1.<br /> Dimming amount, multiplier `1-dim`.                                                                                                                                                                                                                                                                                                                                                                                                               |
| `q`       | int   | 1                                          | Normal mode only, 1–4. 1 nine-point selection,<br /> 2 bilinear,<br /> 3 cubic,<br /> 4 Lanczos.                                                                                                                                                                                                                                                                                                                                                                                           |
| `dots`    | int   | 2                                          | Test mode only, 1–4.<br /> Larger values give closer dots.                                                                                                                                                                                                                                                                                                                                                                                                                                 |

**Output resolution**

Depends on whether to use the full-circle or partial-circle path
- Full-circle requires `xo − frad ≥ 0`, `xo + frad < W`, `yo − frad ≥ 0` and `yo + frad < H` (strict `<`)
- Otherwise, if the fisheye circle at least partially intersects the frame, the partial-circle path is used; if it does not intersect at all, an error is returned
- Partial-circle output always keeps the input `W × H`, as does full-circle test mode

> Full-circle, non-test output is a square of side `2·oRadius`.
> 
> Let `φ = fov·π/360` (half-FOV, in radians).
> 
> Focal length `f` is `frad / sin φ` (method 1), `frad / φ` (2), `frad / (2·sin(φ/2))` (3), `frad / (2·tan(φ/2))` (4) or `frad / tan φ` (5).
> 
> Then `α = atan(frad / f)`, `θ = asin(clamp(sin α · rix, ±0.9999999))` and `oRadius = (int)(f · tan θ)` (truncated); `oRadius ≤ 0` is an error.
> 
> `sqr` changes the coordinate mapping, not the size.

## Generators and other filters

### ColorBox

Generate a 640×480, 24 fps, 100-frame YUV test clip. This function has no input clip.

| Parameter | Type | Default       | Meaning and constraints                                                   |
|-----------|------|---------------|---------------------------------------------------------------------------|
| `format`  | int  | `vs.YUV444P8` | Valid VapourSynth YUV format ID, integer or 32-bit float.                 |
| `luma`    | int  | 40            | 1–99.<br /> Base luma percentage, with random downward variation per box. |
| `nbw`     | int  | 6             | 2–12.<br /> Number of boxes horizontally.                                 |
| `nbh`     | int  | 4             | 2–12.<br /> Number of boxes vertically.                                   |

### Grid

Overlay a grid or centered rulers.

| Parameter | Type  | Default   | Meaning and constraints                                                                 |
|-----------|-------|-----------|-----------------------------------------------------------------------------------------|
| `lineint` | int   | 10        | 4–100 pixels.<br /> Basic line spacing.                                                 |
| `bold`    | int   | 5         | ≥1.<br /> Bold-line spacing multiplier.                                                 |
| `vbold`   | int   | 2         | ≥1.<br /> Extra-bold spacing multiplier, applied to `bold*lineint`.                     |
| `color`   | int[] | `[0,0,0]` | At most 3 values, 0–255, in R,G,B order.<br /> Missing channels become zero.            |
| `bcolor`  | int[] | `color`   | Bold-line RGB color, same array rules.                                                  |
| `vbcolor` | int[] | `bcolor`  | Extra-bold-line RGB color, same array rules.                                            |
| `style`   | int   | 0         | 0 top-left-origin grid,<br /> 1 centered grid,<br /> 2 centered coordinate rulers only. |

### Pattern

Overlay a test pattern. Constant RGB, YUV or Gray input is required. Types 3–5 affect only luma for YUV.

| Parameter | Type  | Default         | Meaning and constraints                                                                                                                                 |
|-----------|-------|-----------------|---------------------------------------------------------------------------------------------------------------------------------------------------------|
| `type`    | int   | 4               | 1 point,<br /> 2 disc,<br /> 3 zcos,<br /> 4 sine,<br /> 5 step.                                                                                        |
| `orient`  | int   | 1               | Types 3–5 only. 1 concentric,<br /> 2 vertical,<br /> 3 horizontal,<br /> 4 diagonal.                                                                   |
| `spk`     | int   | 0               | Type 2 only.<br /> Nonzero adds a central spike.                                                                                                        |
| `spike`   | float | 0.1             | Read when type 2 and `spk` is nonzero.<br /> Finite, `0.01 < spike ≤0.99`.                                                                              |
| `wl`      | int   | 16              | Types 3–5 only.<br /> Wavelength, 4–min(W,H)/2.                                                                                                         |
| `x`       | int   | W/2             | Pattern center x.<br /> Types 1–2 require 0 ≤x <W.                                                                                                      |
| `y`       | int   | H/2             | Pattern center y.<br /> Types 1–2 require 0 ≤y <H.                                                                                                      |
| `rad`     | int   | 80              | Type 2 only.<br /> Disc radius, 4–min(W,H).                                                                                                             |
| `stat`    | int   | 1               | Types 3–5 only.<br /> Nonzero keeps the pattern static, zero moves it with frame number.                                                                |
| `overlay` | float | 0.1             | Types 3–5 only.<br /> Finite, 0.004–1.0.<br /> Overlay strength.                                                                                        |
| `bgr`     | int[] | `[255,255,255]` | Types 1–2 only.<br /> First 3 values in B,G,R order, 0–255.<br /> Missing first value defaults to 255, later missing values repeat the preceding value. |

### Jitter

Create horizontal row displacement. Constant RGB, YUV444 or Gray input is required.

| Parameter | Type | Default       | Meaning and constraints                                                                                                                              |
|-----------|------|---------------|------------------------------------------------------------------------------------------------------------------------------------------------------|
| `type`    | int  | 1             | 1 random,<br /> 2 sinusoidal jitter.                                                                                                                 |
| `jmax`    | int  | `max(1,W/16)` | Explicit values 8–W/4.<br /> Maximum horizontal displacement.                                                                                        |
| `dense`   | data | `"med"`       | `"high"`, `"med"`, `"low"`.<br /> Random-jitter row density.                                                                                         |
| `wl`      | int  | `max(1,H/8)`  | Read for type 2.<br /> Explicit values 8–H.<br /> Sine wavelength.                                                                                   |
| `stat`    | int  | 0             | Nonzero fixes the jitter pattern.                                                                                                                    |
| `speed`   | data | `"med"`       | Read when `stat=0`.<br /> `"high"`, `"med"`, `"low"`.<br /> In sine mode the implementation advances by wl/16, wl/8 or wl/4 per frame, respectively. |

### DeJitter

Detect line-start synchronization and correct horizontal jitter. Constant RGB, YUV444 or Gray input is required.

| Parameter | Type  | Default | Meaning and constraints                                                                       |
|-----------|-------|---------|-----------------------------------------------------------------------------------------------|
| `jmax`    | int   | 40      | Explicit values 1–W/4.<br /> Maximum detection range, further clamped to W during processing. |
| `wsyn`    | int   | 20      | 0–40.<br /> Synchronization width skipped after detecting a displacement.                     |
| `thresh`  | float | 0.08    | Finite, 0.01–0.5.<br /> Detection threshold, scaled by `2**bits` for integer samples.         |

### Bokeh

Spatial sharpness-based selection between `clip` and a blurred clip. Constant RGB, YUV444 or Gray input is required.

| Parameter | Type  | Default   | Meaning and constraints                                                                                                 |
|-----------|-------|-----------|-------------------------------------------------------------------------------------------------------------------------|
| `clipb`   | vnode | —         | Blurred clip with the same format and dimensions.                                                                       |
| `grid`    | int   | 16        | 2–64.<br /> Analysis-grid size.                                                                                         |
| `thresh`  | float | 0.45      | Finite, 0–1.<br /> Sharpness selection threshold.                                                                       |
| `rgb`     | int[] | `[1,1,1]` | RGB detection mask, at most 3 values, each 0–1.<br /> Missing entries repeat the last flag.<br /> At least one enabled. |
| `yuv`     | int[] | `[1,1,1]` | YUV detection mask, same rules.<br /> Gray uses its single plane.                                                       |

### StepFilter

Segment-based step/edge filtering.

| Parameter     | Type  | Default | Meaning and constraints                                     |
|---------------|-------|---------|-------------------------------------------------------------|
| `add`         | int   | 1       | Nonzero adds the filtered response to the source.           |
| `boost`       | float | 1.0     | Finite, 0.5–5.0.<br /> Response gain.                       |
| `segmenthor`  | int   | 60      | Explicit values 0 or 16–W/2.<br /> Horizontal segment size. |
| `segmentvert` | int   | 60      | Explicit values 0 or 16–H/2.<br /> Vertical segment size.   |
| `limit`       | int   | 0       | Nonzero enables output limiting.                            |

### Circles

Dim the image and overlay concentric dotted circles. Constant RGB, YUV or Gray input is required.

| Parameter | Type  | Default         | Meaning and constraints                                                                                                                                         |
|-----------|-------|-----------------|-----------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `xo`      | int   | W/2             | Center x.                                                                                                                                                       |
| `yo`      | int   | H/2             | Center y.                                                                                                                                                       |
| `frad`    | int   | min(W,H)        | Highlighted radius.<br /> Explicit values ≥64.<br /> The constructor rejects positions satisfying `xo+2*frad<0`, `xo-2*frad>W`, `yo+2*frad<0` or `yo-2*frad>H`. |
| `cint`    | int   | 50              | Explicit values 10–max(W,H)/2.<br /> Concentric radius interval.                                                                                                |
| `dots`    | int   | 2               | 1–4.<br /> Dot density, larger values give closer dots.                                                                                                         |
| `rgb`     | int[] | `[255,255,255]` | First 3 values in R,G,B order, 0–255.<br /> Missing channels default to 255.                                                                                    |
| `dim`     | float | 0.75            | Finite, 0–1.<br /> Dimming amount.<br /> The stored multiplier is `1-dim`, defaulting to 0.25.                                                                  |

## Current interface details

Fan accepts fractional `plus` and `minus`. Hist reads the registered `mf` frame number. Neural checks the model `bias` marker, kernel dimensions and finite weights when loading. These behaviors are reflected in the tables above.

The public registry contains 32 functions. Internal names such as `FisheyePart` select an implementation path through `Fisheye`. Source-file API v3 registration examples and historical error messages can differ from the current public interface. The audit and change history provide additional implementation context. [Source registry](../src/vcm.cpp) · [Review](CODE_REVIEW.md) · [Changelog](CHANGELOG.md)
