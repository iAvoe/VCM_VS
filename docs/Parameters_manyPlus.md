# manyPlus

Author: V. C. Mohan. Original documentation dated 10 November 2021.

This plugin is a consolidation of modPlus, movePlus, FQPlus, testInput and Grid into one, and the code has been updated. The frequency-domain filter functions use a `.lib` derived from the FFTW3 DLL. As that DLL is not thread-safe, but creates its own threads, those functions operate in `MT_SERIALIZED` state. The rest of the functions work in the image-space domain.

It is better to separate fields of interlaced video input. Not all functions check this, so it is left to the user's discretion. All functions can be used for bit depths 8 to 16 as well as float formats. Most (excepting the frequency-domain functions) are thread-safe (`MT_NICE_FILTER`, and a few are `MT_MULTI_INSTANCE`).

> The referenced images are to be found, they do not exist in the release files nor avisynth.nl

## Function index

### Image-space filters (formerly modPlus)

- [GBlur](#gblur), [Fan](#fan), [MBlur](#mblur), [Median](#median), [minvar](#minvar), [Morph](#morph), [Neural](#neural), [SaltPepper](#saltpepper), [SegAmp](#segamp), [TweakHist](#tweakhist), [Veed](#veed), [Mean](#mean)

### Geometry and movement (formerly movePlus)

- [Barrel](#barrel), [Reform](#reform), [Turn](#turn), [Fisheye](#fisheye), [IFishI](#ifishi)

### Frequency-domain filters

- [F1Quiver / F1QTest](#f1quiver--f1qtest), [F1QClean](#f1qclean), [F2Quiver / F2QTest](#f2quiver--f2qtest), [F2Qlimit](#f2qlimit), [F2QBlur](#f2qblur), [F2QCorrelation](#f2qcorrelation), [F2QSharp](#f2qsharp), [F2QBokeh](#f2qbokeh)

### Utilities

- [Bokeh](#bokeh), [DeJitter](#dejitter), [Grid](#grid), [Jitter](#jitter), [Pattern](#pattern), [Circles](#circles), [StepFilter](#stepfilter)

## Conventions

- `clip` is the input clip. A dash in the default column means the original documentation gives no default (`none`).
- Rows whose parameter has no name in the original documentation are shown as `—`; such arguments are positional.
- Frequency-domain functions require the FFTW3f 32-bit DLL, or the FFTW3f 64-bit DLL for 64-bit AviSynth+, to be in the path.
- Parameter names, types, defaults and limits below follow the legacy manyPlus HTML documentation, not the current VapourSynth `Parameters.md` interface.

## Image-space filters (formerly modPlus)

### GBlur

Due to various causes, noise is most often present on raw images. Generating masks or detecting edges using the noisy raw image is not satisfactory; the image is to be smoothed by a pre-process.

GBlur smooths an image using a separable symmetric matrix of convolution coefficients. The radius of the grid can be any number between 3 and 32. Given the size and standard deviation, the convolution weights are computed and applied. Input RGB and planar RGB have all 3 colours smoothed. In YUY2 or other YUV formats the luma (Y) values are smoothed. However, if `u` and/or `v` are made true, the corresponding planes of YUV444 format are also smoothed.

Packed RGB (8 and 16 bit), YUY2 and 8, 16 or 32-bit planar formats are supported. This is thread-safe (`MT_NICE_FILTER`).

| Parameter | Type    | Default | Meaning and constraints                                 |
|-----------|---------|---------|---------------------------------------------------------|
| `clip`    | clip    | —       | Input clip to be smoothed.                              |
| `rad`     | integer | 3       | Radius of grid to use.<br /> A number between 3 and 32. |
| `sd`      | float   | 1.5     | Standard deviation.<br /> Must be more than 0.          |
| `u`       | boolean | `false` | Whether U-plane smoothing is required.                  |
| `v`       | boolean | `false` | Whether V-plane smoothing is required.                  |

### Examples

```avs
GBlur()
GBlur(rad = 4, sd = 1.0, u = true, v = false)
```

### Fan

Regular frequency noise patterns are seen on some data. Some videos have white streaks. Such videos can be cleaned through Fan. Fan can also be used to filter random noise.

Fan filters one horizontal line after the next. So noise appearing as vertical to sub-vertical alignments can be processed. For data having horizontal or sub-horizontal alignments, process after `TurnLeft` and later `TurnRight`. If noise is regular and appears as waves, then `span` may encompass the full wavelength. For streaks it can be short.

If the edge option is selected, it tries to preserve edges. Otherwise some averaging may result. Tolerances on the plus side and minus side can be specified to minimise averaging. Only data which are beyond these tolerances from the average are modified. 1.0 corresponds to the maximum amplitude of input data.

Packed RGB (8 and 16 bit), YUY2 and 8, 16 or 32-bit planar formats are supported. This is thread-safe (`MT_NICE_FILTER`).

| Parameter | Type    | Default | Meaning and constraints                                        |
|-----------|---------|---------|----------------------------------------------------------------|
| `clip`    | clip    | —       | Input clip.                                                    |
| `edge`    | boolean | `true`  | Whether edges are to be preserved.                             |
| `span`    | integer | 5       | Span of filter.<br /> An odd number between 3 and `width / 4`. |
| `uv`      | boolean | `true`  | Whether U and V are also to be filtered.                       |
| `plus`    | float   | 0.02    | Plus tolerance. 0 to 0.5.                                      |
| `minus`   | float   | 0.02    | Minus tolerance. 0 to 0.5.                                     |

### Examples

```avs
Fan(a, span = 7, edge = true, uv = true, plus = 0.05, minus = 0.05)
```

### MBlur

For testing some of the plugins, a plugin that produces various types of blurred images was needed, and this was authored for that purpose; it may be useful to others. This plugin works on all colour planes of RGB format, and on luma of YUY2 and planar formats. If `uv` is set true, planar YUV444 formats' U and V are also blurred. This function is thread-safe (`MT_NICE_FILTER`).

MBlur blurs the image with either a linear (as seen in linear motion) or circular (as seen in out-of-focus images) PSF. For completeness it can also blur with a rectangular PSF. As borders remain unblurred, for any further work cropping borders is recommended.

The input clip preferably should be field-based.

| Parameter | Type    | Default  | Meaning and constraints                                                                                                                                                                                     |
|-----------|---------|----------|-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `clip`    | clip    | —        | Input clip.<br /> Preferably have the fields separated.                                                                                                                                                     |
| `x`       | integer | 5        | Blur end-point x coordinate, or radius of blur.<br /> For `"focus"`: 2 to 1/8 of the smaller window dimension.<br /> For `"line"`: −1/8 to 1/8 of frame width.<br /> For `"rect"`: 1 to 1/8 of frame width. |
| `y`       | integer | 5        | Blur end-point coordinate.<br /> For `"line"`: −1/8 to 1/8 of window height.<br /> For `"rect"`: 1 to 1/8 of frame height.                                                                                  |
| `blur`    | string  | `"line"` | Type of blur: `"line"`, `"focus"` or `"rect"`.                                                                                                                                                              |
| `uv`      | boolean | `false`  | Whether U and V are also to be processed.                                                                                                                                                                   |

### Examples

```avs
MBlur(blur = "focus", x = 6)
# or
MBlur(blur = "line", x = 6, y = -3)
# or
MBlur(blur = "rect", x = 6, y = 3, uv = true)
```

Below is an illustration of results. Top is input. Below are the blurred images with the script above.

![MBlur results](MBlur0.jpg)

### Median

This is an adaptive median filter for eliminating certain types of noise. It uses local statistics (minimum, maximum and median values) of a moving local grid, and changes grid size depending on local statistics.

Rules implemented for processing:

- Starting value of grid is 3, i.e. 3×3 pixels.
- Compute max, min and median of the grid.
- If the median is more than the minimum and less than the maximum: if the grid centre value is greater than the minimum and less than the maximum, the value is not changed; otherwise the centre value of the grid is replaced by the median.
- Else: if the grid size is less than `maxgrid`, it is increased to the next step and the process repeated; otherwise the centre value is unchanged.

As per theory: “Ordinary median filters perform well as long as the spatial density of impulsive noise is small. This median filter can suppress impulsive noise with larger probability. An additional benefit is this seeks to preserve detail while smoothing non-impulse noise, something that the traditional median filter does not do. The algorithm described has three purposes: 1. To remove salt and pepper (impulse) noise. 2. To smooth other noise which may not be impulsive. 3. To reduce distortion such as excessive thinning or thickening of object boundaries.”

This function works in all colour formats and bit depths supported by AviSynth+. It is thread-safe (`MT_NICE_FILTER`). In RGB colour spaces, all 3 colour values are processed. In case of YUY2 or planar, filtering of luma Y, or chroma U or chroma V is optional.

| Parameter | Type    | Default | Meaning and constraints                                       |
|-----------|---------|---------|---------------------------------------------------------------|
| `clip`    | clip    | —       | Input clip.                                                   |
| `maxgrid` | integer | 5       | Maximum size to which the grid can be increased. 3 to 11.     |
| `yy`      | bool    | `true`  | Whether the Y plane is to be processed (not for RGB formats). |
| `uu`      | bool    | `false` | Whether the U plane is to be processed (not for RGB formats). |
| `vv`      | bool    | `false` | Whether the V plane is to be processed (not for RGB formats). |

### Examples

```avs
Median()
a = converttoYUY2()
Median(a, maxgrid = 7, yy = false, uu = true, vv = true)
# Following script produced the images below
converttoRGB32()
adm1 = Median(yy = true, uu = true, vv = true, maxgrid = 7)
last + adm1 + subtract(last, adm1).Levels(125, 1, 135, 0, 255)
```

Input:

![Median input](AdaptiveMedian0.jpg)

Output:

![Median output](AdaptiveMedian1.jpg)

Difference, being noise removed:

![Median difference](AdaptiveMedian2.jpg)

### minvar

This is an adaptive local noise-reduction filter. It uses global variance of the noise, local mean and local variance in a moving grid of specified size. It tries to preserve edges as closely as possible.

It works in YUY2, planar and RGB colour spaces and for all bit depths supported by AviSynth+. This is thread-safe (`MT_NICE_FILTER`).

The window for computing global variance should be located in an area with least image grey-level (luma) variations, and as large as possible (10,000+ pixels), so that noise statistics are correctly estimated. Note that window coordinates must be specified.

The process tries to retain the sharpness of the image, though some blurring may be unavoidable. The process may be repeated a number of times to get the desired result. However, results depend on the window selected.

| Parameter | Type    | Default | Meaning and constraints                                                                                         |
|-----------|---------|---------|-----------------------------------------------------------------------------------------------------------------|
| `clip`    | clip    | —       | Input clip.                                                                                                     |
| `sf`      | integer | 0       | Frame number in which the specified window is located.<br /> Within the clip.                                   |
| `xgrid`   | integer | 5       | Number of pixels along the x axis in the moving grid. 3 to 9.                                                   |
| `ygrid`   | integer | `xgrid` | Number of pixels along the y axis in the moving grid. 3 to 9.                                                   |
| `lx`      | integer | —       | Window left x for computing global variance.<br /> Within the clip, less than `rx`.<br /> Must be specified.    |
| `ty`      | integer | —       | Window top y for computing global variance.<br /> Within the clip, less than `by`.<br /> Must be specified.     |
| `wd`      | integer | —       | Window width for computing global variance.<br /> `lx + wd` must be within the frame.<br /> Must be specified.  |
| `ht`      | integer | —       | Window height for computing global variance.<br /> `ty + ht` must be within the frame.<br /> Must be specified. |
| `uv`      | boolean | `true`  | Whether U and V of YUY2 and YUV formats are to be processed.                                                    |
| `a`       | boolean | `false` | Whether the A value of RGB formats is to be processed.                                                          |
| `show`    | boolean | `false` | Whether variance values are to be displayed as an error message.                                                |

### Examples

```avs
minvar()
minvar(sf = 35, lx = 220, wd = 245, ty = 322, ht = 150, uv = true)
```

![minvar input](grainnoise.png)

![minvar output](graindenoised0.jpg)

### Morph

Using morphology principles, the image is modified by “dilate”, “erode”, “close” or “open” procedures. This function can also do median filtering. A 3×3 structural element is used. Erode or dilate procedures can be repeated several times to get the effect of a larger structural element.

Several structural elements are built in and used by setting `str` to `"square"`, `"plus"`, `"x"`, `"y"`, `"z"`, `"H"`, `"-"`, `"l"`, `"l45"` or `"l135"`. If `str = "file"` is specified, then the definition of the structural element will be as given in a text file.

If a file is opted, then `file = "full path with name of text file"` must be specified. The text file's first entry must be the string `structure`. The second entry must be the number of x and y relative-coordinate pairs. A maximum of 15 pairs of values can be specified. Ensure that coordinates are not repeated and the origin `0 0` is included in the file as one of the pairs. Also be aware that as the size of structure increases, more and more border pixels may not be processed.

The input colour formats are YUY2, YUV 8 to 32-bit depths. This function operates on the luma plane and so RGB formats are not accepted.

It will be preferable to remove impulsive noise (salt and pepper) prior to input for all options except median. The median filter itself removes impulsive noise, so it can be used as a preprocessor.

It is thread-safe (`MT_NICE_FILTER`).

| Parameter | Type    | Default    | Meaning and constraints                                                                                |
|-----------|---------|------------|--------------------------------------------------------------------------------------------------------|
| `clip`    | clip    | —          | Input clip.                                                                                            |
| `opt`     | string  | `"dilate"` | Type of process opted: `"dilate"`, `"erode"`, `"open"`, `"close"` or `"median"`.                       |
| `iter`    | integer | 1          | Number of iterations. 1 to 6.<br /> Applicable for dilate and erode options only.                      |
| `str`     | string  | `"square"` | Structural element opted: `"square"`, `"plus"`, `"x"`, `"y"`, `"z"`, `"-"`, `"l"`, `"H"` or `"file"`.  |
| `file`    | string  | —          | Filename with full path.<br /> A valid file name with full path; must be specified for `str = "file"`. |

### Examples

```avs
# Pre-process to filter impulsive noise
Morph(opt = "median")
# Dilate repeated 2 times
Morph(opt = "dilate", iter = 2)
```

Example: top left dilate, right: erode, bottom left: open, right: close.

![Morph example](morph0.png)

Sample file option:

```avs
Morph(opt = "median", iter = 1, str = "file", file = "C:\avsfiles\structure.txt")
```

Sample file contents:

```text
structure
11
-2 2
-2 1
-2 0
-2 -1
-2 -2
-1 -2
-1 -1
-1 0
-1 1
-1 2
0 0
```

### Neural

If one has an input video and one frame of it processed to get a desired image (noise-free or some other feature), then a neural network can be trained on that particular input frame and output target frame to get internal processing to match. For example, if a 5×5 grid is used on that particular frame (with unknown weights) to get the target output, then Neural learns by training how to get the nearest output. It works only if the target frame is the result of linear processing of the input.

This Neural function assumes that the first frame of the input video was processed to get the `tfn` frame of the training clip. A window on the frame (that has all the range of amplitudes) is used for training. Starting with random weights for each input node, through the number of iterations the weights are adjusted with the Resilient algorithm. This training may take several seconds to a few minutes.

All named parameters should be specified by name, as the order in which they are shown here is different from the internal order.

After training, these weights are used to process the entire video, including the first frame. In case of RGB input, which colour component is used for training can be specified. For YUV formats, training is done on the Y component only. While all 3 components of RGB formats are processed, in case of YUV only Y is processed.

In some situations the error during each iteration may reach a local minimum and diverge. Best weights are stored for usage. In rare cases starting weights may not be suitable, in which case one can choose trying with several different starting weights and use those that give least error. Also instead of the inbuilt random numbers, a different seed can be used. However, it should be borne in mind that the time for learning will increase. Time is proportional to `xpts * ypts * window_size * iter * bestof`.

The training window needs to be as small as possible to minimise time, but needs to encompass all possible range of values. A minimum 100×100 is accepted. If the target frame was processed with an x × y grid, then `xpts` must be a minimum x and `ypts` be a minimum y.

Packed RGB (8 and 16 bit), YUY2 and 8, 10 to 16 or 32-bit planar formats are supported. This is thread-safe (`MT_NICE_FILTER`).

To save time in future for the same situation, the derived weights can be saved to a file. Instead of spending time on training, the saved weights can be read from the file and used. However, please be sure that the saved weights are valid in the present situation. This file also includes the number of target points, error at each iteration for each weight set. If reading from a previously saved file, parameters listed after `fname` need not be given.

| Parameter | Type    | Default         | Meaning and constraints                                                                                                                 |
|-----------|---------|-----------------|-----------------------------------------------------------------------------------------------------------------------------------------|
| `clip`    | clip    | —               | Input clip to be processed.                                                                                                             |
| `txt`     | string  | `"none"`        | Whether weights derived are to be saved for future, read from a past file, or not bothered: `"save"`, `"read"` and `"none"`.            |
| `fname`   | string  | —               | File name with full path to be used.<br /> A valid file for save and read options.                                                      |
| `train`   | clip    | —               | Training clip as target.                                                                                                                |
| `xpts`    | integer | 3               | Number of grid points along width. 1 to 225.<br /> `xpts * ypts` must not exceed 225 or be less than 9.                                 |
| `ypts`    | integer | `xpts`          | Number of grid points along height. 1 to 225.<br /> `xpts * ypts` must not exceed 225 or be less than 9.                                |
| `tlx`     | integer | `xpts`          | Top-left x coordinate of training window.<br /> `xpts / 2 + 1` to a reasonable value.                                                   |
| `tty`     | integer | `ypts`          | Top y coordinate of training window.<br /> `ypts / 2 + 1` to a reasonable value.                                                        |
| `trx`     | integer | `width - xpts`  | Top-right x coordinate of training window.<br /> `width - xpts / 2 + 1` to a reasonable value.<br /> Window width must be at least 100. |
| `tby`     | integer | `height - ypts` | Bottom y coordinate of training window.<br /> `height - ypts / 2 + 1` to a reasonable value.<br /> At least 100.                        |
| `iter`    | integer | 2000            | Number of iterations with each set of starting weights.<br /> A positive number.                                                        |
| `wset`    | boolean | `false`         | Whether a new seed is to be used to generate starting weights.                                                                          |
| `bestof`  | integer | 1               | Number of different starting weight sets. 1 to 10.                                                                                      |
| `rgb`     | integer | 1               | Colour to be used for training RGB data. 0 for red,<br /> 1 for green,<br /> 2 for blue.                                                |
| `tfn`     | integer | 0               | Frame number of the train clip to be used as target for the input clip frame zero.<br /> Must be within the train clip.                 |

### Examples

```avs
Neural(a, b, iter = 3000, wset = false, bestof = 1, tty = 100, tlx = 100, trx = 300, tby = 300, xpts = 7)
# Another, though trivial, example; takes a long time to train:
a = colorbars()
b = GBlur(a, rad = 7, sd = 2.0)
Neural(a, b, iter = 1000, bestof = 6, wset = false, tty = 100, tlx = 200, trx = 400, tby = 300, xpts = 7, txt = "save", fname = "C:\temp\neuralfile.txt")
```

### SaltPepper

Many images have impulse noise. If the impulse is positive it is known as salt, and if negative it is known as pepper. These are of one-pixel dimension. Removing such noise aids many other types of processing. There are many approaches to eliminate this type of noise. The function SaltPepper uses a morphology technique to identify such noise and replace those pixels by the average or minimum or maximum, whichever is appropriate, of the surrounding pixels.

An option to eliminate salt only, pepper only, or both types is provided.

Once the salt or pepper is identified it is replaced by the average value of the nearest 8 pixels. If `avg` is selected as false, then in the case of salt noise the highest value of the neighbourhood and for pepper the lowest value of neighbourhood pixels are used as replacement values.

Feedback loops can vary from 0 to 10. This works only if `avg` is true. The image is repeatedly processed using the previous output as input. Practically beyond a value of 5 no significant change occurs. As averaging is involved, some blurring occurs.

All AviSynth+ supported colour spaces — RGB, YUY2 and planar formats with 8, 16 or 32-bit depth — may be input. In case of YUY2 and planar formats, an option to process or not for U and V planes is provided. This function is thread-safe (`MT_NICE_FILTER`).

| Parameter  | Type    | Default  | Meaning and constraints                                                                                                                            |
|------------|---------|----------|----------------------------------------------------------------------------------------------------------------------------------------------------|
| `clip`     | clip    | —        | Input clip.                                                                                                                                        |
| `opt`      | string  | `"both"` | Option of process: `"salt"`, `"pepper"` or `"both"`.                                                                                               |
| `uv`       | boolean | `true`   | Whether UV processing is required.<br /> `true` for U, V process, `false` for not processing U, V.                                                 |
| `avg`      | boolean | `true`   | Whether to replace with the average value.<br /> `true` for average, `false` for max value of neighbourhood for salt and minimum value for pepper. |
| `feedback` | integer | 0        | Number of feedback loops in processing to be used.<br /> Applicable only if `avg` is true. 0 to 10.                                                |

### Examples

```avs
ds = SaltPepper(img, opt = "both", UV = true)
ds1 = SaltPepper(img, opt = "salt", UV = false, avg = false)
ds2 = SaltPepper(ds1, opt = "pepper", UV = true)
```

The image below: input is on the left and on the right is the output with the script `SaltPepper(img, opt = "both", UV = true, tol = 0, avg = true, feedback = 3)`.

![SaltPepper example](DeSaltPepper0.jpg)

### SegAmp

Image enhancement is attempted by segmenting using the Allen Soille algorithm for watershed and basin delineation. In general, watershed technique over-segments. To minimise this, the input may be preprocessed (with minvar or GBlur functions of this plugin, or other functions available for AviSynth+) to reduce segmentation.

This plugin smoothens within segments (basins) and/or accentuates (sharpens) the segment boundaries to visually enhance the image. For RGB or the Y plane of planar or YUY2 formats. `sm` is the smoothing factor with values between 0 and 10. `sh` is the sharpening factor with a value between −10 and 10. Both should not be simultaneously zero. `sh` values of −2 or so appear to yield better results.

Smoothing is done on R, G, B and Y colour, and can also be done on U, V of YUY2 and planar formats. Sharpening is always limited to Y values.

Segmentation can be done on the image of a different clip (`sclip`) and used for smoothing or sharpening. For instance, a blurred clip or denoised clip preferably should be used as the `sclip`.

This function is thread-safe (`MT_NICE_FILTER`).

| Parameter | Type    | Default | Meaning and constraints                                                                                                                               |
|-----------|---------|---------|-------------------------------------------------------------------------------------------------------------------------------------------------------|
| `clip`    | clip    | —       | Input clip.                                                                                                                                           |
| `sh`      | integer | 2       | Sharpening factor for RGB or Y values. −10 to 10; both `sh` and `sm` must not be 0 for RGB formats.<br /> Use a small value.                          |
| `sm`      | integer | 2       | Smoothing factor for RGB or Y plane. 0 to 10; both `sh` and `sm` must not be 0 for RGB formats.                                                       |
| `smu`     | integer | 2       | Smoothing factor for U plane (for YUY and YV12 only). 0 to 10.                                                                                        |
| `smv`     | integer | 2       | Smoothing factor for V plane (for YUY and YV12 only). 0 to 10.                                                                                        |
| `c4`      | boolean | `true`  | Whether nearest 4 or 8 are to be used for connectivity.<br /> `true` for connect 4, `false` for connect 8.                                            |
| `useclip` | bool    | `false` | Whether to use a different clip for segmenting.<br /> `true` for use clip, `false` for segment and process the same clip.                             |
| `sclip`   | clip    | —       | Clip for segmenting, if `useclip` is true.<br /> A valid clip, not the one at the first parameter.<br /> Need not be specified if `useclip` is false. |

### Examples

```avs
dn = denoise(......)
SegAmp(dn, useclip = false, sh = 0, sm = 10)
SegAmp(img, useclip = false, sh = -5, sm = 0)
inv1 = invert(dn)
SegAmp(img, useclip = true, sclip = inv1, sh = -1, sm = 10)
gb = gaussblur(img, size = 5, sd = 3.5)
SegAmp(dn, useclip = true, sclip = gb, sh = -5, sm = 4)
```

Below are illustrations of results. Top row are inputs. Left is the original image. Centre is the Gaussian-blurred image. Right is de-noised with minvar. Bottom row is the output using this plugin. Script used for this output:

```avs
sh0 = SegAmp(gb, useclip = false, sh = -6, sm = 10, smu = 0, smv = 0)
sh1 = SegAmp(dn, useclip = false, sh = -6, sm = 2, smu = 0, smv = 0)
sh2 = SegAmp(img, useclip = false, sh = 0, sm = 10)
s1 = stackhorizontal(img, gb, dn)
s2 = stackhorizontal(sh2, sh0, sh1)
stackvertical(s1, s2)
```

![SegAmp example](SegmentedAmp0.jpg)

### TweakHist

This function adjusts the histogram of a frame by either equalizing it or by matching with the histogram of another image, or with a given histogram table of values.

The function accepts RGB, YUY2 and planar colour formats. The clip to be processed and the clip to be used for matching need not have identical colour formats and dimensions. For example, the processing clip can be YV12, 720×480 pixels, while the matching clip is YUY2, 256×16 pixels. However, their bit depths must be the same.

If matching with given table values, then a matching clip need not be specified. The second parameter is a table of integer pairs `[luma_percent, population_percent]`:
- `luma_percent`: luma (intensity) value as % of maximum, 0–100, increasing monotonically.
- `population_percent`: % population (`type = 3`) or % cumulative population (`type = 4`) at this luma value. The table is normalised by the function and so approximate values are OK. Not more than 25 pairs can be specified. It will be possible to input by table any desired histogram shape. The plugin linearly interpolates and extrapolates to construct a full normalised histogram from these values. In case of RGB input, the selected colour histogram is tweaked (in case all 3 colour components of RGB input are to be tweaked, the function may be invoked in the script 3 times). For other formats only the Y value histogram is tweaked.

This function is thread-safe (`MT_NICE_FILTER`) and supports all AviSynth+ supported formats (except stacked formats).

| Parameter | Type    | Default    | Meaning and constraints                                                                                                                                                                                                                                                                                                       |
|-----------|---------|------------|-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `clip`    | clip    | —          | Input clip (histogram of which is to be tweaked).                                                                                                                                                                                                                                                                             |
| —         | —       | —          | Histogram table of values, to be specified only if `table` is true.<br /> A sequence of integer pairs: luma value % of maximum (0 to 100%, increasing monotonically) and % population or cumulative population at this luma value (non-negative; in case of `type = 4`, should monotonically increase and max value is 100%). |
| `type`    | integer | 1          | Type of process: 1 for equalization,<br /> 2 for matching with specified frame,<br /> 3 for matching with a given table of luma, population %ages,<br /> 4 for matching with a table of luma vs cumulative population %ages.                                                                                                  |
| `mclip`   | clip    | Dummy clip | Clip in which the image for matching is available.<br /> A valid clip to be specified for `type = 2` option.                                                                                                                                                                                                                  |
| `mf`      | integer | 0          | Frame number on clip for matching.<br /> Within the clip; may be specified for `type = 2` option.                                                                                                                                                                                                                             |
| `limit`   | integer | 100        | Limit on % of change in value from original for tweaking allowed. 1 to 100.                                                                                                                                                                                                                                                   |
| `rgb`     | integer | 1 (green)  | Colour of RGB input to process. 0: red, 1: green, 2: blue.                                                                                                                                                                                                                                                                    |

### Examples

```avs
TweakHist()
TweakHist(c, type = 2, mclip = mm, mf = 26)
TweakHist(c, 15, 2, 30, 12, 50, 33, 90, 12, 150, 35, 200, 10, type = 3, limit = 50)
TweakHist(20, 1, 150, 100, 255, 110, type = 4, limit = 70)
# RGB input. Repeated for each colour
TweakHist(limit = 70, rgb = 0)
TweakHist(limit = 70, rgb = 1)
TweakHist(limit = 50, rgb = 2)
```

### Veed

This function attempts to attenuate low-level noise seen on clips, specially MPEG sources, as a greenish sheen. The filtering is minimal.

The parameters `str`, `rad` and limits control the amount and type of noise attenuation. A limit of 1 to 10 provides normal filtering, limited to a change from the original by this value. An option of filtering only selected plane(s) is available. The filter is designed to be gentle even at its maximum and tries to preserve the original image and colour. This plugin works with all colour formats. The filter is thread-safe (`SetMTFilterMode("Veed", MT_NICE_FILTER)`).

| Parameter | Type    | Default | Meaning and constraints                                  |
|-----------|---------|---------|----------------------------------------------------------|
| `clip`    | clip    | —       | Input clip.                                              |
| `rad`     | integer | 4       | Radius of influence of the filtering operator. 1 to 8.   |
| `str`     | integer | 4       | Strength of influence of outer pixels. 1 to 10.          |
| `ry`      | boolean | `false` | Whether the red or Y plane is to be filtered.            |
| `gu`      | boolean | `true`  | Whether the green or U plane is to be filtered.          |
| `bv`      | boolean | `true`  | Whether the blue or V plane is to be filtered.           |
| `pry`     | integer | 2       | Limit of correction for red or Y. 0 to 10.               |
| `pgu`     | integer | 2       | Limit of correction for green or U. 0 to 10.             |
| `pbv`     | integer | 2       | Limit of correction for blue or V. 0 to 10.              |
| `fl`      | float   | 0.004   | In case of float data, multiplicand for limits. 0 to 10. |

### Examples

```avs
Veed()
Veed(ry = true, rad = 5)
```

On the left is input, in the middle is output and on the right is the difference of the two using Levels.

![Veed example](DeVeed0.jpg)

### Mean

Due to various causes, noise is most often present on raw images. Averaging over a surrounding grid can attenuate noise at the cost of blurring. Some control to preserve edges is provided. All formats and bit depths are accepted. An option for not processing of U and V planes is included. This can also be used as a preprocessed example for the SegAmp function.

This is thread-safe (`MT_NICE_FILTER`).

| Parameter | Type    | Default | Meaning and constraints                                    |
|-----------|---------|---------|------------------------------------------------------------|
| `clip`    | clip    | —       | Input clip to be smoothed.                                 |
| `grid`    | integer | 5       | Size of square grid.<br /> An odd number between 3 and 15. |
| `tol`     | float   | 0.1     | Tolerance.<br /> More than 0 to 1.0.                       |
| `uv`      | boolean | `true`  | U and V plane smoothing.                                   |

### Examples

```avs
Mean()
Mean(grid = 9, limit = 0.1, uv = false)
```

## Geometry and movement (formerly movePlus)

### Barrel

Extensively modified on 24 October 2021.

This plugin corrects barrel-type or pincushion-type distortions in an image that result from a camera lens projecting an image by bending rays, unlike what happens in a pinhole camera. The distortions due to perspective are not compensated by this plugin; for correcting perspective distortion one needs to use the Reform function of this plugin.

In test mode, a distorted matrix of dots is overlaid on the specified frame. These will be along lines which will be straightened. Best-fit parameters can be arrived at.

Input formats RGB, YUY2, Y or YUV are acceptable. All bit depths are handled. This function is thread-safe (`MT_NICE_FILTER`).

A polynomial with 4 coefficients is used to correct. `a`, `b` and `c` are the coefficients to be specified and the fourth, `d`, is computed internally. These parameters mainly depend upon the lens of the camera, focal length of lens and setting of zoom. Two methods of correction are implemented: 1. Brown–Conrady and 2. Division method.

For many high-definition still photographic cameras, databases are available on the web. But for video cameras there is no such database. The possible reasons are: 1. Video camera resolution is limited; 2. The camera and/or subjects move and therefore such distortions are not noticeable. However, due to the advent of HD video cameras and the consequent increased usage of tripods, one may attempt to correct for such distortions.

By the use of test mode, the values of the coefficients can be arrived at. For a particular camera and setting of focus, these coefficients will remain the same. In test mode the input clip frames are dimmed for better visibility and overlaid with dots which lie along distorted lines. This display may aid in selecting proper coefficients.

- `a + b + c` should not exceed 1.0.
- After correction one may need to crop the image at the edges.
- Barrel or pincushion distortion correction must be done on an uncropped image, or on a symmetrically cropped image, as it assumes the centre of distortion to be the centre of the frame.

| Parameter | Type    | Default | Meaning and constraints                                                                            |
|-----------|---------|---------|----------------------------------------------------------------------------------------------------|
| `clip`    | clip    | —       | Input clip.<br /> RGB or planar YUV444 or Y format only.                                           |
| `a`       | float   | 0.005   | Coefficient `a` (xa in independent mode and start value in test mode).<br /> Between 0.0 and 0.5.  |
| `b`       | float   | 0.005   | Coefficient `b` (xb in independent mode and start value in test mode).<br /> Between 0.0 and 0.5.  |
| `c`       | float   | 0.005   | Coefficient `c` (xc in independent mode and start value in test mode).<br /> Between 0.0 and 0.5.  |
| `pin`     | boolean | `false` | Whether to correct pincushion or barrel-type distortion.<br /> `true` for pin, `false` for barrel. |
| `method`  | integer | 1       | Method to be used. 1 or 2.                                                                         |
| `q`       | integer | 1       | Interpolation scheme: 1 Manipal,<br /> 2 bilinear,<br /> 3 bicubic 4×4,<br /> 4 Lanczos 6×6.       |
| `test`    | boolean | `false` | Whether in test mode.<br /> `true` for test, `false` for normal.                                   |
| `dim`     | float   | 0.5     | Dimming factor in test mode.<br /> Between 0 and 1.0.                                              |
| `dots`    | int     | 2       | Dot density (test mode only).<br /> Between 1 and 4.                                               |

### Examples

```avs
blankclip(width = 720, height = 480, pixel_type = "RGB32", color = $ffffff, length = 10)
grid()
Barrel(a = 0.005, b = 0.005, c = 0.005, pin = false)
Barrel(a = 0.005, b = 0.005, c = 0.005, pin = true)
```

Barrel distortion example:

![Barrel distortion](Barrel0.jpeg)

Pin-cushion distortion example:

![Pin cushion distortion](Pin0.jpeg)

With the following script, dots are displayed:

```avs
Barrel(im, a = 0.005, b = 0.005, c = 0.005, pin = false, test = true)
```

![Barrel test dots](barreltest0.png)

### Reform

Reform uses matrix algebra for transformations. This function accepts RGB, planar and YUY2 formats for all bit depths supported by AviSynth+. It is thread-safe (`MT_NICE_FILTER`).

Reform has two modes: rectangle to quadrilateral and quadrilateral to rectangle. Lanczos or cubic or linear or nearest-point interpolation methods can be opted. Coordinates can be specified in floating-point real or in normalised form.

While there are no limits for specifying coordinate values, it has to be ensured that they do not twist or fold the quadrilateral. The accuracy of transform deteriorates with higher deviation of quad from rectangle. In the table of parameters, R stands for rectangle and Q stands for quadrilateral. The quadrilateral coordinates need to be specified in clockwise order starting from the corner the top-left corner of the rectangle transforms to.

The Grid function can help specifying coordinates correctly.

| Parameter | Type    | Default          | Meaning and constraints                                                                           |
|-----------|---------|------------------|---------------------------------------------------------------------------------------------------|
| `clip`    | clip    | —                | Clip to be skewed into quadrilateral or deskewed into rectangle.                                  |
| —         | clip    | —                | Clip to be used as background.<br /> The original documentation gives this row no parameter name. |
| `resize`  | string  | `"cubic"`        | Interpolation method to be used: `"lanczos"`, `"cubic"`, `"line"` or `"point"`.                   |
| `qx`      | float   | 0                | Q left-top x coordinate.<br /> No limit given.                                                    |
| `qy`      | float   | 0                | Q left-top y coordinate.<br /> No limit given.                                                    |
| `qx1`     | float   | Frame width − 1  | Q right-top x coordinate.<br /> No limit given.                                                   |
| `qy1`     | float   | 0                | Q right-top y coordinate.<br /> No limit given.                                                   |
| `qx2`     | float   | Frame width − 1  | Q right-bottom x coordinate.<br /> No limit given.                                                |
| `qy2`     | float   | Height − 1       | Q right-bottom y coordinate.<br /> No limit given.                                                |
| `qx3`     | float   | 0                | Q left-bottom x coordinate.<br /> No limit given.                                                 |
| `qy3`     | float   | Frame height − 1 | Q left-bottom y coordinate.<br /> No limit given.                                                 |
| `lx`      | float   | 0                | R left x coordinate.<br /> No limit given.                                                        |
| `rx`      | float   | Frame width − 1  | R right x coordinate.<br /> No limit given.                                                       |
| `ty`      | float   | 0                | R top y coordinate.<br /> No limit given.                                                         |
| `by`      | float   | Frame height − 1 | R bottom y coordinate.<br /> No limit given.                                                      |
| `qr`      | boolean | `true`           | Whether quadrilateral-to-rectangle conversion.<br /> `true` for Q to R, `false` for R to Q.       |
| `norm`    | boolean | `false`          | Whether normalised coordinates are specified.<br /> `true` for normalised, `false` for real.      |

### Examples

```avs
ColorBars().converttoRGB32()
bg = blankclip(last)
Reform(last, bg, qr = false, norm = false, qx = 80, qy = 270, qx1 = 320, qy1 = 50, qx2 = 650, qy2 = 320, qx3 = 100, qy3 = 400)
Reform(last, last, qr = true, norm = false, qx = 80, qy = 270, qx1 = 320, qy1 = 50, qx2 = 650, qy2 = 320, qx3 = 100, qy3 = 400)
```

Below is a suitably modified interesting script due to Martin53 (September 2012) in the quad plugin thread. By commenting out either call, or both, the power of the plugin can be viewed.

```avs
ColorBars().converttoYV12()
bg = blankclip(last)
Subtitle("Flying Colorbars()", text_color = $d0c000, align = 5, size = 40)
ScriptClip("""
c = last

bg = blankclip(last)
h = height(bg) - 1
w = width(bg) - 1
t = 0.061 * (current_frame)
t2 = 0.127 * (current_frame)
a = 0.501 + 0.5 * sin(t / pi)
t1x = (-0.2 * cos(t2)) * w
t1y = (0.5 - 0.5 * cos(t2)) * h
t2x = (1.0 + 0.2 * cos(t2)) * w
t2y = (0.5 - 0.5 * cos(t2)) * h
t3x = (1.0 + 0.2 * cos(t2)) * w
t3y = (0.5 + 0.5 * cos(t2)) * h
t4x = (-0.2 * cos(t2)) * w
t4y = (0.5 + 0.5 * cos(t2)) * h
c1x = (0.5 + a * cos(t)) * w
c1y = (0.5 + a * sin(t)) * h
c2x = (0.5 - a * sin(t)) * w
c2y = (0.5 + a * cos(t)) * h
c3x = (0.5 - a * cos(t)) * w
c3y = (0.5 - a * sin(t)) * h
c4x = (0.5 + a * sin(t)) * w
c4y = (0.5 - a * cos(t)) * h
# Comment out the call having qr = true or qr = false, or have both running, to see the effect
Reform(c, bg, lx = t1x, rx = t2x, ty = t1y, by = t3y, qx = c1x, qy = c1y, qx1 = c2x, qy1 = c2y, qx2 = c3x, qy2 = c3y, qx3 = c4x, qy3 = c4y, resize = "point", qr = false)

# Reform(c, bg, lx = t1x, rx = t2x, ty = t1y, by = t3y, qx = c1x, qy = c1y, qx1 = c2x, qy1 = c2y, qx2 = c3x, qy2 = c3y, qx3 = c4x, qy3 = c4y, resize = "point", qr = true)

""")
```

### Turn

Turn rotates a frame, or a selected part of it, about the specified fulcrum. The function accepts all AviSynth+ supported RGB, YUY2 and planar YUV in all bit depths. This is thread-safe (`MT_NICE_FILTER`). It displays the rotated disc visible in a specified rectangle. Thus, a thin strip can be rotated about an axis situated outside it (appears as cartwheeling). Either the original clip or a different clip can be used as background.

The quality of processing `q` can be nearest-neighbour, bilinear, and Lanczos interpolation. Location precision `p` in quantiles can be specified.

Many of the parameters may be linearly varied over the clip length. The variation will be from the starting input frame to the ending input frame. It checks whether at least a part of the rotating area is within the frame. Even though a part of the rotating disc can be located outside the frame by choosing the axis coordinates beyond the frame boundary, it will not make much sense, as parts of the display will go blank. However, the radius of the disc can be chosen larger to ensure the full frame is rotated.

| Parameter | Type    | Default                   | Meaning and constraints                                                                                               |
|-----------|---------|---------------------------|-----------------------------------------------------------------------------------------------------------------------|
| `clip`    | clip    | —                         | Input clip.                                                                                                           |
| `bg`      | clip    | —                         | Clip for background.<br /> If not specified, the original clip is used as background.                                 |
| `r`       | integer | Half of diagonal of frame | Initial radius of rotating disc.<br /> More than 0.                                                                   |
| `angle`   | float   | 45                        | Initial angle of rotation in degrees.<br /> No limit.<br /> Positive is clockwise.                                    |
| `x`       | float   | `width / 2`               | Initial x coordinate of rotation axis.<br /> At least part of the disc should be in the frame.                        |
| `y`       | float   | `height / 2`              | Initial y coordinate of rotation axis.<br /> At least part of the disc should be in the frame.                        |
| `q`       | integer | 3 (Bicubic)               | Interpolation type: 1 nearest neighbour,<br /> 2 bilinear 2×2,<br /> 3 bicubic 4×4,<br /> 4 Lanczos 6×6.              |
| `er`      | integer | `r`                       | End radius of rotating disc.<br /> More than 0.                                                                       |
| `eangle`  | float   | `angle`                   | End angle of rotation in degrees.<br /> No limit.<br /> The original documentation states “−ve clockwise”.            |
| `ex`      | float   | `x`                       | End x coordinate of rotation axis.<br /> At least part of the disc should be in the frame.                            |
| `ey`      | float   | `y`                       | End y coordinate of rotation axis.<br /> At least part of the disc should be in the frame.                            |
| `lx`      | integer | 0                         | Initial left x coordinate of rectangle to display.<br /> Should be in the frame.                                      |
| `rx`      | integer | `width - 1`               | Initial right x coordinate of rectangle to display.<br /> Should be in the frame.                                     |
| `ty`      | integer | 0                         | Initial top y coordinate of rectangle to display.<br /> Should be in the frame.                                       |
| `by`      | integer | `height - 1`              | Initial bottom y coordinate of rectangle to display.<br /> Should be in the frame.                                    |
| `elx`     | integer | `lx`                      | End left x coordinate of rectangle to display.<br /> Should be in the frame.                                          |
| `rx`      | integer | `rx`                      | End right x coordinate of rectangle to display, as named in the original documentation.<br /> Should be in the frame. |
| `ety`     | integer | `ty`                      | End top y coordinate of rectangle to display.<br /> Should be in the frame.                                           |
| `eby`     | integer | `by`                      | End bottom y coordinate of rectangle to display.<br /> Should be in the frame.                                        |
| `p`       | integer | 4                         | Location percentile accuracy.<br /> Should be 2 to 10.                                                                |
| `norm`    | boolean | `false`                   | Are coordinates normalised?                                                                                           |

### Examples

```avs
im1 = imagereader(................).converttoRGB24()
r1 = Turn(im1, q = 0, angle = 240, eangle = 4800, lx = 100, rx = 400, ty = 200, by = 250)
r2 = Turn(im1, q = 2, angle = 240, x = 210.4, y = 188.6, r = 140)
```

Images examples:

r1:

![Turn r1](Turn0.jpeg)

r2:

![Turn r2](Turned0.jpeg)

### Fisheye

This plugin corrects fisheye-type distortions in an image that result from a camera lens projecting an image onto a flat film or sensor array. Distortion from use of a very wide-angle lens is termed fisheye. For fisheye processing, “Altera” Manipal dot net's 2008 paper was considered. In test mode, a distorted matrix of dots is overlaid on the specified frame. These will be along lines which will be corrected. Best-fit parameters can be arrived at.

Five types of fisheye distortion corrections are available:

1. Correction with orthogonal formulation output.
2. Correction with linear formulation output.
3. Correction with equi-solid formulation output.
4. Correction with panoramic formulation output.
5. Correction with radial formulation.

Input formats RGB, Y or YUV444 (no subsampling) only are acceptable. All bit depths are handled. This function is thread-safe (`MT_NICE_FILTER`).

This function operates in two modes decided automatically. If the fisheye image is fully within the input frame, then the output frame will be a square encompassing the corrected image centrally. Additionally, if the parameter `sqr` is set to true, the image will be converted to fit the square fully. In case the input fisheye image is present only partially in the frame, then the output frame size will be the same as input. Adding borders may be required to get the corrected image fully.

The parameters to be specified mainly depend upon the lens of the camera, field of view of the lens and size of image. To decide upon the coordinates of the origin and radius of the fisheye image, help of the Circles function of this plugin may be needed.

| Parameter | Type    | Default          | Meaning and constraints                                                                                                                                                                                                                                                                                                                                                                                                                                                                             |
|-----------|---------|------------------|-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `clip`    | clip    | —                | Input clip.<br /> RGB or planar YUV444 or Y format only.                                                                                                                                                                                                                                                                                                                                                                                                                                            |
| `xo`      | int     | Frame width / 2  | Image centre x coordinate.<br /> Can be outside the frame.                                                                                                                                                                                                                                                                                                                                                                                                                                          |
| `yo`      | int     | Frame height / 2 | Image centre y coordinate.<br /> Can be outside the frame.                                                                                                                                                                                                                                                                                                                                                                                                                                          |
| `q`       | int     | 1                | Type of interpolation: 1 Manipal scheme,<br /> 2 bilinear,<br /> 3 bicubic,<br /> 4 Lanczos 6×6.                                                                                                                                                                                                                                                                                                                                                                                                    |
| `test`    | boolean | `false`          | Whether in test mode.<br /> `true` for test, `false` for normal.                                                                                                                                                                                                                                                                                                                                                                                                                                    |
| `dots`    | int     | 2                | Density of dots in test mode. 1 to 4.                                                                                                                                                                                                                                                                                                                                                                                                                                                               |
| `method`  | int     | 3                | Type of correction scheme. 1 to 5.                                                                                                                                                                                                                                                                                                                                                                                                                                                                  |
| `sqr`     | boolean | `true`           | Whether output is to be fitted to square.<br /> Applicable only if the fisheye image is fully within the input frame.                                                                                                                                                                                                                                                                                                                                                                               |
| `dim`     | float   | 0.5              | Dim factor for ease of viewing over the image in test mode.<br /> Between 0.0 and 1.0.                                                                                                                                                                                                                                                                                                                                                                                                              |
| `fov`     | float   | 120              | Field of view of lens in degrees.<br /> Between 40 and 170.                                                                                                                                                                                                                                                                                                                                                                                                                                         |
| `rix`     | float   | 1.15             | Refraction-like scaling, not a measured lens refractive index.<br /> Positive value between 1.0 and 1.5.<br /> In methods 1–5, `sin α = sin θ / rix`, where `θ = atan(r_out / focal)` is the corrected perspective angle and `α` is the fisheye angle;<br /> `r_in` is then computed from `α` by the method's projection (`f·sin α`, `f·α`, `2f·sin(α/2)`, `2f·tan(α/2)` or `f·tan α`).<br /> `rix = 1` gives `α = θ`; larger values give a smaller `α` for a given `θ` and a larger output radius. |
| `frad`    | integer | Frame width / 2  | Radius of fisheye image.<br /> Between 64 and a value to ensure at least part of the fish is in frame.                                                                                                                                                                                                                                                                                                                                                                                              |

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
> Then `α = atan(frad / f)`, `θ = asin(sin α · rix)` and `oRadius = (int)(f · tan θ)` (truncated).
> 
> `sqr` changes the coordinate mapping, not the size.

### IFishI

This plugin corrects fisheye, barrel or pincushion-type distortions in an image that result from a camera lens projecting an image onto a flat film or sensor array. Distortion from use of a very wide-angle lens is termed fisheye. The distortions due to perspective are not compensated by this plugin; for correcting perspective distortion one needs to use the Reform function of this plugin. For fisheye processing, “Altera” Manipal dot net's 2008 paper was considered.

In test mode, a distorted matrix of dots is overlaid on the specified frame. These will be along lines which will be corrected. Best-fit parameters can be arrived at.

Ten methods of processing are available:

1. Correction of barrel-type distortion.
2. Correction of pincushion-type distortion.
3. Correction of fisheye distortion with orthogonal formulation output.
4. Correction of fisheye distortion with linear formulation output.
5. Correction of fisheye distortion with equi-solid formulation output.
6. Correction of fisheye distortion with panoramic formulation output.
7. Introduce fisheye distortion with orthogonal formulation.
8. Introduce fisheye distortion with linear formulation.
9. Introduce fisheye distortion with equi-solid formulation.
10. Introduce fisheye distortion with panoramic formulation.

Input formats RGB, Y or YUV444 (no subsampling) only are acceptable. All bit depths are handled. This function is thread-safe (`MT_NICE_FILTER`).

These parameters mainly depend upon the lens of the camera, focal length of lens and size of image. Prior to correction there may be a need to add borders, while after correction one may need to crop the image at the edges.

| Parameter | Type    | Default          | Meaning and constraints                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        |
|-----------|---------|------------------|------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `clip`    | clip    | —                | Input clip.<br /> RGB or planar YUV444 or Y format only.                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       |
| `xo`      | int     | Frame width / 2  | Image centre x coordinate.<br /> Can be outside the frame.                                                                                                                                                                                                                                                                                                                                                                                                                                                                                     |
| `yo`      | int     | Frame height / 2 | Image centre y coordinate.<br /> Can be outside the frame.                                                                                                                                                                                                                                                                                                                                                                                                                                                                                     |
| `q`       | int     | 1                | Type of interpolation: 1 Manipal scheme,<br /> 2 bilinear,<br /> 3 bicubic,<br /> 4 Lanczos 6×6.                                                                                                                                                                                                                                                                                                                                                                                                                                               |
| `test`    | boolean | `false`          | Whether in test mode.<br /> `true` for test, `false` for normal.                                                                                                                                                                                                                                                                                                                                                                                                                                                                               |
| `dots`    | int     | 2                | Density of dots in test mode. 1 to 4.                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                          |
| `method`  | int     | 5                | Type of correction scheme. 1 to 10.                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            |
| `dim`     | float   | 0.5              | Dim factor for ease of viewing over the image in test mode.<br /> Between 0.0 and 1.0.                                                                                                                                                                                                                                                                                                                                                                                                                                                         |
| `fk`      | float   | 2.5              | Focal length, later became VCM `Fisheye`'s `fov` degrees<br /> For fisheye methods 3–10, `focal = fdia / fk` (the same for every projection, unlike `Fisheye`'s method-specific `fov` formulas), so `fk = fdia / focal`; larger `fk` means a shorter focal length.<br /> For barrel/pincushion methods 1–2, `fk` is repurposed as a distortion-strength coefficient, scaled by `0.0001` in `1 ∓ fk·0.0001·r²/rNorm`.<br /> Positive value, usually between 2.0 and 3.0 (default 2.5 gives `focal = 0.4·fdia`); the code rejects only `fk < 0`. |
| `rix`     | float   | 1.15             | Refraction-like scaling, not a measured lens refractive index.<br /> Positive value between 1.0 and 1.5. Same relation as `Fisheye`: correcting fisheye uses `sin α = sin θ / rix` (`θ` = corrected perspective angle, `α` = fisheye angle),<br /> while generating fisheye reverses it to `sin θ = rix · sin α`, with `α` recovered from the fisheye radius by the method's projection and perspective radius `f·tan θ`.<br /> `rix = 1` gives `α = θ`.<br /> Unused by the barrel/pincushion methods.                                        |
| `fdia`    | integer | Frame width      | Diameter of fisheye image.<br /> Between 128 and a value to ensure at least part of the fish is in frame.                                                                                                                                                                                                                                                                                                                                                                                                                                      |

**Output resolution**

- Output always keeps the input `W × H`, in both test and normal modes and for all methods 1–10.
- Unlike `Fisheye`, there is no full-circle / partial-circle dispatch and no output-radius calculation; `fdia`, `fk` and `rix` only affect the coordinate mapping, not the size.

## Frequency-domain filters

All functions in this section operate in `MT_SERIALIZED` state and require the FFTW3f DLL (32-bit or 64-bit, as appropriate) to be in the path.

> **⚠️ FFTW DLL placement requirement**
> 
> The fequency functions load the FFTW DLL by bare filename (`libfftw3f-3.dll`, then `fftw3.dll`, then `fftw.dll`) via `LoadLibrary`.
> 
> Windows therefore searches only the AviSynth executable's directory, `System32`/`Windows`, and `PATH` — **not where `manyPlus.dll` resides**, and (under Safe DLL Search) not the current directory either. Loading `manyPlus.dll` by absolute path via `LoadPlugin` does not add its directory to the DLL search path. Putting the FFTW DLL next to `manyPlus.dll` is therefore **not** sufficient, and the call fails with:
>
> ```
> FreqDomain: Unable load any of libfftw3f-3.dll or fftw.dll or fftw3.dll
> ```
>
> To work around this, place the correctly bit-matched FFTW DLL next to the AviSynth executable (e.g. `avs2yuv.exe`), or add its directory to `PATH`.

### F1Quiver / F1QTest

The frequency-domain filter functions require the FFTW3f 32-bit DLL or, for 64-bit, the FFTW3f 64-bit DLL, to be in the path. F1Quiver filters the image row by row, in one-dimensional frequency domain. Filters can be either Gaussian, Butterworth, or custom-designed in the frequency domain. Noise that appears vertically or sub-vertically aligned (noise really is row-wise) is filtered.

The frequency values must correspond to what is indicated by the ruler in F1QTest.

Standard filters included are low cut (high pass), high cut (low pass), band stop, band pass and notch reject filters of either Gaussian or Butterworth type. Up to 15 of these standard filters can be cascaded. A filter can also be custom (user) designed instead of using the cascaded standard filters. The custom-designed filter is smoothed by a 5-point average.

Each standard filter is specified by a 4-integer set `[type, frequency, third, degree]`:
- `type`
  - `1` low cut (high pass)
  - `2` high cut (low pass)
  - `3` band pass
  - `4` band stop
  - `5` notch (reject)
  - `0` attenuates an interval (added in May 2021; see `third` below)
- `frequency`
  - For types 1–5, the 50% amplitude cut-off or notch centre frequency.
  - For `type 0`, `freq1`, the start of the attenuated interval.
- `third`
  - `freq2` for band pass or band stop, and must be specified even if not relevant.
  - For `type 0`, `freq2`, the end of the attenuated interval.
  - For types 1, 2 and 5, present but unused.
- `degree`
  - `0` selects a Gaussian filter; otherwise the sharpness degree of the Butterworth filter.
  - For `type 0`, attenuation between `freq1` and `freq2`: `0` means no attenuation, `1` is for 1/2, `2` for 1/3 and so on; `12` is for 1/13.

Up to 15 × 4 such values can be specified. Each filter cascades over the other.

Alternatively, by opting for Custom, the filter is specified by pairs `[frequency, amplitude_percent]`:
- `frequency`: must increase monotonically across pairs.
- `amplitude_percent`: the first amplitude is backward-propagated up to zero frequency, and the last pair's amplitude is propagated up to the Nyquist frequency.
- The custom filter is smoothed with a 5-point average.

F1QTest displays in the left half of the frame the averaged power spectrum of the specified row(s) in two panels, the top one with gamma scale and the specified filter profile. The lower panel shows the unscaled (only normalised) version. In the other half of the frame the remaining part of the input image is shown. A horizontal ruler with graduations (100s, 50s and 10s) assists in specifying frequency values. The spectral display will be the averaged spectrum of the starting row to the end row. This smooths out a lot of noise and brings out persistent frequencies.

Presence of sharp, high-amplitude objects (such as logos) can create severe ringing due to filtering. A sharp discontinuity requires all frequencies of the spectrum to be present. Any filtering that affects the balance can create undesirable ringing. If possible, cropping and rejoining after processing may be useful in those cases.

With the option `morph` set to true, homomorphic filtering can be done.

F1QTest and F1Quiver accept only planar YUV or packed RGB formats. F1QTest uses Y of YUV or G of RGB formats for analysis. F1Quiver, on the other hand, filters all 3 colours of RGB and, if opted, Y, U, V of YUV444 formats. For other YUV formats only Y is filtered. Parameters for both functions are identical (ignored by the functions if not needed, but will not raise error messages) so that just changing the name in the script facilitates switching between these two functions seamlessly.

| Parameter | Type             | Default    | Meaning and constraints                                                                                                                                                                  |
|-----------|------------------|------------|------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `clip`    | clip             | —          | Input clip.<br /> YUY2 not accepted.                                                                                                                                                     |
| —         | sets of integers | —          | Array of values.<br /> For “custom”, pairs of frequency and percentage amplitude must follow.<br /> Each standard filter has a set of 4 values.<br /> Need not be specified for F1QTest. |
| `custom`  | boolean          | `false`    | Is the filter of custom design?                                                                                                                                                          |
| `morph`   | boolean          | `false`    | Whether homomorphic filtering is to be done.                                                                                                                                             |
| `row`     | integer          | Top row    | Starting row number of frame to use for F1QTest.<br /> Ignored by F1Quiver.<br /> Within frame height.                                                                                   |
| `erow`    | integer          | `row + 50` | Ending row number of frame to use for F1QTest.<br /> Ignored by F1Quiver.<br /> Not less than `row` and within frame height.                                                             |
| `gamma`   | float            | 0.1        | Gamma value to be used for scaling the spectrum in F1QTest.<br /> Ignored by F1Quiver. 1.0 is no scaling.                                                                                |
| `uv`      | boolean          | `false`    | Whether planar U and V planes are also to be filtered.<br /> Ignored by F1QTest.                                                                                                         |

### Examples

```avs
F1QTest()
# F1QTest(25, 100, 34, 0, 42, 0, 54, 100, row = 155, erow = 250, custom = true, gamma = 0.2)
# F1Quiver(25, 100, 34, 0, 42, 0, 54, 100, custom = true)
F1Quiver(5, 39, 200, 1, uv = true)
# After TurnLeft(), one of the two following script lines can be used to solve
# the problem shown in thread stripes
a = F1Quiver(0, 21, 28, 12, 0, 70, 80, 6, 0, 120, 130, 4)
b = F1Quiver(0, 100, 20, 100, 25, 0, 30, 0, 38, 100, 40, 100, 60, 100, 75, 0, 82, 0, 87, 100, 100, 100, custom = true, morph = false)
```

In the image on the left is input, in the middle is F1Quiver output and on the right is the F1QTest display. The spikes in frequencies are to be attenuated and shown in the frequency spectrum. The white lines are the attenuations applied at step `a`.

![F1Quiver example](F1Quiver0.png)

### F1QClean

The frequency-domain filter functions require the FFTW3f 32-bit DLL or, for 64-bit, the FFTW3f 64-bit DLL, to be in the path.

F1QClean cleans or limits the frequency spectrum to eliminate noise. The positional frequency array depends on `option`:
- `option = 0`: exactly 2 values, `[from, upto]`. The spectrum between `from` and `upto` is examined within `span` at each frequency; if the median is more than the original value, it is substituted by the median value.
- `option = 1`: 1–10 individual spike frequencies. The maximum value within `span` around each frequency is limited to `limit` percent of the original.
An image is defined mostly by the low frequencies. As such, general cleaning of them may be avoided. Choose the first value as high as possible.

It processes row by row using a one-dimensional FFT. The frequency values must correspond to what is indicated by the ruler in F1QTest.

For input format of RGB or YUV444 all 3 planes are processed. In case of other YUV formats only Y is processed. YUY2 is not accepted.

| Parameter | Type             | Default | Meaning and constraints                                                                                                                                                                                                            |
|-----------|------------------|---------|------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `clip`    | clip             | —       | Input clip.<br /> YUY2 not accepted.                                                                                                                                                                                               |
| —         | sets of integers | —       | Array of values.<br /> For `option = 0`, only 2 values (`from` and `upto`) can be specified.<br /> In `option = 1`,<br /> 1 to 10 frequencies can be specified. 2 for `option = 0` and 1 to 10 for `option = 1` must be specified. |
| `option`  | integer          | 0       | Option for clean or limit. 0 or 1.                                                                                                                                                                                                 |
| `span`    | integer          | 7       | Span in which to examine. 5 to 49.                                                                                                                                                                                                 |
| `limit`   | integer          | 1       | Limiting %age for `option = 1`. 0 to 99.                                                                                                                                                                                           |

- **Frequency scale**
  - Scale: half-Nyquist `0–256`, not the full `0–512` scale used by the current VCM_VS `F1QClean`.
  - Bounds:
    - `option = 0`:
      - `from >= 1 + span/2`
      - `upto <= 256 - span/2`
        - Error wording: “upto value must be less than 256 minus half of span”.
      - `upto - from >= span/2`
    - `option = 1`: each frequency lies in `[span/2, 256 - span/2]`.
  - Integer-division evaluation:
    - Source: `Create_F1QClean` in `manyPlus_old/F1QClean.cpp`, using C++ `int` arithmetic.
    - Precedence: `/` binds before `+`/`-`, and `/` truncates.
      - `1 + span/2` means `1 + floor(span/2)`.
      - It is neither `(1 + span)/2` nor the real-number value `1 + span/2`.
    - Endpoints: checks reject only `<` / `>`, so equality passes despite the error wording (“more than” / “less than”).
    - Example, `span = 30`:
      - `span/2 = 15`
      - Effective `from` minimum: `1 + 15 = 16`
      - `from = 16` and `from = 17` pass; `from = 15` is rejected.
  - Migration to current VCM_VS:
    - Double `from`/`upto`.
    - Approximately double `span`: nearest odd value, at most `63`; legacy `span > 31` cannot be reproduced exactly.

### Examples

```avs
assumefieldbased()
F1q = F1QTest(5, 50, 60, 10)
F1QClean(126, 40, option = 0, span = 11)
# F1QClean(36, 60, 150, 170, 220, option = 1, span = 11, limit = 0)
# F1qa = F1QTest(5, 50, 60, 10)
# stackHorizontal(F1q, F1qa)
```

### F2Quiver / F2QTest

These functions operate in the frequency domain and require the FFTW3 32-bit DLL or, for 64-bit AviSynth+, the FFTW3 64-bit DLL. As these DLLs are not thread-safe, these functions operate in `MT_SERIALIZED` state.

F2QTest displays frequency spectra to enable deriving parameters to reduce undesirable regular noise. F2Quiver transforms the image into a 2D frequency domain, applies filters and transforms back into the image domain. Gaussian or Butterworth band-stop, low-cut, high-cut and notch filters are designed with circular, vertical, horizontal, point or line (fan) symmetry in the frequency domain. All these filters are available for homomorphic processing option as well.

Filter values specified must correspond to those seen in the F2QTest display. Frequency, depending on the type of filter, corresponds to the centre of notch frequency, highest frequency of low cut or lowest frequency of high cut, or lower frequency of a band, or lower angle of a fan filter, or x-frequency of a point. Similarly, the second frequency value corresponds to the high-frequency end of a band, or higher angle of fan, or y-frequency of a point. Even though disregarded by low cut, high cut or notch filters, a value must be specified at this position.

Homomorphic filtering: the input image can be considered as the multiplication of incident light and the reflectivity of objects. While incident light varies usually slowly, the reflectivity varies more quickly. Homomorphic filtering is done to separate these components and specifying an appropriate low cut (high pass) filter. Scaling may be needed.

Standard filters are specified by sets of 5 integers `[symmetry, type, a, b, degree]`:
- `symmetry`
  - `1` circular
  - `2` horizontal
  - `3` vertical
  - `4` linear fan
  - `5` point
- `type`
  - `1` low cut
  - `2` high cut
  - `3` band pass
  - `4` band stop
  - `5` notch
- `a` (`freq1` / `angle1` / x-coordinate)
  - Symmetries 1–3: frequency of low/high cut, notch frequency, or low frequency of a band.
  - Symmetry 4: `angle1` in degrees. The fan must wholly lie within 1–89 degrees or 91–179 degrees.
  - Symmetry 5: x-frequency coordinate of a point.
- `b` (`freq2` / `angle2` / y-coordinate)
  - Symmetries 1–3: high frequency of a band for types 3–4; present but unused for types 1, 2 and 5.
  - Symmetry 4: `angle2`. For band pass or reject, `a` must be less than `b`.
  - Symmetry 5: y-frequency coordinate of a point.
- `degree`: sharpness, 0–24. `0` selects a Gaussian filter; otherwise a Butterworth filter is designed.

Up to 12 such sets can be specified and they will be cascaded.

For symmetry 4, the fan filter is designed depending upon the input angles (for 1 to 89) in the 1st and 3rd quadrants, or (for 91 to 179) in the 2nd and 4th quadrants surrounding the origin. So a second fan filter may need to be specified to cover all quadrants if so desired.

Please note that all filters have diagonal quadrant symmetry, as the power spectrum behaves such. (First and third quadrants are similar, so also 2nd and 4th quadrants.)

F2QTest function is a visual display of the power spectrum, shown in the left half, and if a filter is specified (optional), it is shown in the right half of the screen. It should be noted that the horizontal and vertical frequencies must be related to the rulers provided. Depending on readability considerations, the ruler may have any of the graduations for frequency values of 100, 50 and 10, or 100 and 20. 100 has a long mark, 50 has a medium-length mark, while 20 or 10 have short marks.

Presence of sharp, high-amplitude objects (such as logos) may overwhelm the image frequencies and can make finding low-level noise frequencies difficult (using `morph = true` for test can bring these out clearly). As a sharp discontinuity requires all frequencies of the spectrum to be present, any filtering that affects the balance can create undesirable ringing. If possible, cropping and rejoining after processing may be useful in those cases.

A rescale facility is available. But AviSynth has better scaling functions. Where low frequencies and the value at the origin are affected, rescaling may be needed.

F2QTest and F2Quiver accept only planar YUV or packed RGB formats. F2QTest uses Y of YUV or G of RGB formats for deriving the frequency spectrum. F2Quiver, on the other hand, filters all 3 colours of RGB and, if opted (not recommended), YUV444 formats. For other YUV formats, U and V are not processed. Parameters for both functions are identical to facilitate easy switch-over between these two. (Parameters not used by a function are ignored and will not raise an error.)

| Parameter | Type             | Default | Meaning and constraints                                                                            |
|-----------|------------------|---------|----------------------------------------------------------------------------------------------------|
| `clip`    | clip             | —       | Input clip.                                                                                        |
| —         | sets of integers | —       | Array of values.<br /> For F2Quiver, at least one set must be specified.                           |
| `morph`   | boolean          | `false` | Is this a homomorphic process?                                                                     |
| `rescale` | boolean          | `false` | Is rescaling of output required?<br /> Ignored by F2QTest.                                         |
| `gamma`   | float            | 0.05    | Gamma value to be used for spectral display scaling.<br /> Ignored by F2Quiver. 1.0 is no scaling. |
| `uv`      | boolean          | `false` | Are U and V planes of YUV444 to be filtered?<br /> Ignored by F2QTest.                             |
| `ham`     | boolean          | `true`  | Is Hamming needed?<br /> Ignored by F2QTest.                                                       |
| `frad`    | float            | 30      | Radius of filter in image domain, as %age of the smaller frame dimension. 10 to 50.0.              |

### Examples

```avs
# F2Quiver(5, 5, 60, -35, 20, 1, 2, 120, 60, 8, 4, 1, 70, 80, 4, 3, 4, 40, 42, 18, morph = false, gamma = 0.04)
# F2QTest(5, 5, 60, -35, 20, 1, 2, 120, 60, 8, 4, 1, 70, 80, 4, 3, 4, 40, 42, 18, morph = false, gamma = 0.04)
# F2QTest(4, 5, 105, 160, 14)
```

Types of filter in frequency domain:

![F2QTest frequencies](F2QtestFreq.png)

### F2Qlimit

F2Qlimit transforms the image into the 2D frequency domain, attenuates at specified locations and transforms back into the image domain. This is easier to use than the more daunting but powerful F2Quiver function. This function operates in the frequency domain and requires the FFTW3 32-bit DLL or, for 64-bit AviSynth+, the FFTW3 64-bit DLL. As these DLLs are not thread-safe, this function operates in `MT_SERIALIZED` state.

Filter values specified must correspond to those seen in the F2QTest display. Filters are specified by sets of 3 integers `[x_frequency, y_frequency, retention_percent]`:
- `x_frequency`: frequency along width. Should be positive.
- `y_frequency`: frequency along height. As the spectrum is diagonally symmetrical, specify the corresponding frequency (plus or minus).
- `retention_percent`: %age of retention.

Up to 12 such sets can be specified and they will be cascaded.

The function searches the maximum value around this point within −`grid` to +`grid`. Frequency values in a square of `inner` are multiplied by %age / 100.

Please note that all filters have diagonal quadrant symmetry, as the power spectrum behaves such. (First and third quadrants are similar, so also 2nd and 4th quadrants.)

F2Qlimit accepts only planar YUV or packed RGB formats. F2Qlimit filters all 3 colours of RGB and Y of YUV formats.

| Parameter | Type               | Default | Meaning and constraints                                    |
|-----------|--------------------|---------|------------------------------------------------------------|
| `clip`    | clip               | —       | Input clip.                                                |
| —         | sets of 3 integers | —       | Array of values.<br /> At least one set must be specified. |
| `grid`    | int                | 10      | Grid size. 1 to 40.                                        |
| `inner`   | int                | 1       | Inner size. 0 to 5.                                        |

> **Frequency scale (legacy only):** `x_frequency` and `y_frequency` use the
> `0–255` / `−255–255` scale, the same scale as the current VCM_VS
> `F2QLimit` (which allows `y` from −256) — unlike legacy `F1QClean`, these
> coordinates are **not** on a half scale and must not be doubled when
> migrating. `grid` and `inner` are used directly as FFT-bin offsets here;
> the current version instead converts them from the 512 scale. There is no
> legacy `F2QClean`; `F2Qlimit` is the 2D analogue of `F1QClean`.

### Examples

```avs
# F2Qlimit(0, 25, 14, 0, 75, 15, 0, 140, 16, grid = 10, inner = 4)
```

### F2QBlur

F2QBlur operates in the frequency domain and requires the FFTW3 32-bit DLL for 32-bit AviSynth+ or the FFTW3 64-bit DLL for 64-bit AviSynth+. As these DLLs are not thread-safe, this function operates in `MT_SERIALIZED` state.

F2QBlur blurs the image in circular (as in out-of-focus) or linear (as due to motion) fashion, or as per a user-specified PSF (given in a text file).

In case of motion blur, the line is assumed to be symmetric about the origin; the end coordinates of the blur line `x` and `y` specified will be extended to −`x`, −`y` to get the full line. In case of out-of-focus blur, the `x` coordinate is the radius of blur.

All 3 colours of RGB formats are processed. In case of YUY2 only luma (Y) is blurred. In case of YUV formats Y and, for YUV444, if opted, U and V will also be blurred.

Alternatively, a user can input their own PSF in text format conforming strictly to the following:

1. Must have the number 1 in the first line.
2. Second line: the first integer is the number of values present in each row. The second value on this line is the number of rows. A maximum of 16×16 rows and columns can only be specified. Third line onwards: PSF values in rows and columns. The values are separated by space. Entries are in floating point.

| Parameter | Type    | Default  | Meaning and constraints                                                                                                                                                            |
|-----------|---------|----------|------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `clip`    | clip    | —        | Input clip.<br /> Must have the fields separated.                                                                                                                                  |
| `psf`     | string  | `"line"` | Whether the blur is linear as in motion blur, or out-of-focus type, or a PSF given in a text file: `"line"` for linear, `"focus"` for out-of-focus or `"file"` for user-specified. |
| `x`       | integer | 6        | Blur line right-end x coordinate, or radius of focus blur.<br /> The line is assumed symmetric about the origin. 2 to 1/8 frame width.                                             |
| `y`       | integer | 2        | Blur line right-end y coordinate.<br /> The line is assumed symmetric about the origin. −1/8th to 1/8th frame height.                                                              |
| `spike`   | float   | 2        | Value of spike to be added.<br /> Not implemented yet.                                                                                                                             |
| `txt`     | string  | —        | Full path and name of the text file in which the PSF is given.<br /> A valid file name must be specified for `psf = "file"`.                                                       |

### Examples

```avs
F2qb = F2QBlur(psf = "file", txt = "C:\avi_plugins\FQPlus\blurr.txt")
fqb1 = F2QBlur(psf = "line", x = 4)
fqb2 = F2QBlur(psf = "focus", x = 8)
fqb3 = F2QBlur(psf = "line", x = 8, y = 2)
fqb4 = F2QBlur(psf = "line", x = 12, y = -4)
fqb5 = F2QBlur(psf = "file", txt = "----")
```

Example text file:

```text
1
6 6
0 0 0 0 0.15 1.0
0 0 0 0.15 1.0 0.15
0 0 0.15 1.0 0.15 0
0 0.15 1.0 0.15 0 0
0.15 1.0 0.15 0 0 0
1.0 0.15 0 0 0 0
```

### F2QCorrelation

This function operates in the frequency domain and requires the FFTW3 32-bit DLL for 32-bit AviSynth+ or the FFTW3 64-bit DLL for 64-bit AviSynth+. As these DLLs are not thread-safe, this function operates in `MT_SERIALIZED` state.

F2QCorrelation has 2 input clips and displays centred correlation in the image domain. Gamma enables display in proper amplitude. The correlation maximum point coordinates, frame-wise, can be output in a txt file. This works only if `txt` is set true and a valid output file name with complete path is specified. Note the video file needs to be closed to get the full file output.

Only green colour of RGB formats is used; in case of other formats, the Y plane is used for correlation. It may be noted that internally the frame size may be increased for optimisation of FFT, and this optimised-size frame is output.

| Parameter | Type    | Default                | Meaning and constraints                                                                                                                         |
|-----------|---------|------------------------|-------------------------------------------------------------------------------------------------------------------------------------------------|
| `clip`    | clip    | —                      | Input reference A clip.<br /> Must have the fields separated.                                                                                   |
| —         | clip    | —                      | Input B clip.<br /> Must have identical format and dimensions of the A clip.<br /> The original documentation gives this row no parameter name. |
| `gamma`   | float   | 4.0                    | Gamma scaling for viewing convenience.                                                                                                          |
| `txt`     | boolean | `false`                | Whether a correlation text file is to be generated.                                                                                             |
| `file`    | string  | —                      | Full path and name of the text file to be generated.<br /> A valid file name must be specified if `txt` is set true.                            |
| `sf`      | int     | 0                      | Frame number from which the text file is to be output.<br /> Within the video.                                                                  |
| `ef`      | int     | End frame of video     | Frame number up to which the text file is to be output.<br /> Within the video and not less than `sf`.                                          |
| `every`   | int     | `(ef - sf) / 1000 + 1` | Intervals of frames for text output.<br /> Ensure not more than 1000 records are output.                                                        |

### Examples

```avs
# For text file output
F2QCorrelation(b, a, 4.0, true, txt = true, file = "C:\Documents\corr.txt")
# For visual output only
F2QCorrelation(b, a, 1.6, true)
```

Below is an illustration of output using the script:

```avs
loadplugin("......./F2QPlus.dll")
loadplugin("......../Grid.dll")
a = addborders(last, 0, 0, 160, 148)
b = addborders(last, 160, 148, 0, 0) # .invert()
F2QCorrelation(b, a, 4.0, true)
# Grid axis display to aid visual estimate
grid(grid = false, axis = true, color = $ff, bcolor = $ffff, vbcolor = $ffffff)
```

![F2QCorrelation example](F2QCorr0.png)

### F2QSharp

F2QSharp operates in the frequency domain and requires the FFTW3 32-bit DLL for 32-bit AviSynth+ or the FFTW3 64-bit DLL for 64-bit AviSynth+. As these DLLs are not thread-safe, this function operates in `MT_SERIALIZED` state.

Given the estimate of blur present, F2QSharp tries to sharpen the image through frequency-domain inversion.

In case of motion blur, the line is assumed to be symmetric about the origin; the end coordinates of the blur line `x` and `y` specified will be extended to −`x`, −`y` to get the full line. In case of out-of-focus blur, the `x` coordinate is the radius of blur.

All 3 colours (planes) of RGB formats and planar YUV444, if opted (set `uv` as true), are processed. Otherwise only luma (Y) is processed.

Inverting in the frequency domain can lead to instabilities, and to counter this white noise is added, which while stabilising reduces effectiveness, so one needs to experiment and compromise. The radius of the designed inversion filter in the spatial domain can be specified. By using a Hamming function, this reduces ringing at the expense of sharpening. These two operators have an effect on the processed amplitude of the image; experiment to arrive at the optimum scaling parameter for any particular situation.

For some situations, for a particular set of parameters, the result may be highly focussing in parts and in other parts amplitudes may be zero. One such condition is given in the examples. One must be careful about such situations. Sharpening larger blur can produce noticeable ringing, especially at edges of the image. Cropping the result may be a solution. As the exact blurring PSF was known in the examples, the results look good. In real life the blurring PSF is not known and so inversion is likely to fail.

The text file to read for user-input PSF must conform strictly to the following:

1. Must have the number 1 in the first line.
2. Second line: the first integer is the number of values present in each row. The second value on this line is the number of rows. A maximum of 16×16 rows and columns can only be specified. Third line onwards: PSF values in rows and columns. The values are separated by space. Entries are in floating point.

| Parameter | Type    | Default  | Meaning and constraints                                                                                                                                         |
|-----------|---------|----------|-----------------------------------------------------------------------------------------------------------------------------------------------------------------|
| `clip`    | clip    | —        | Input clip.<br /> Must have the fields separated.                                                                                                               |
| `psf`     | string  | `"line"` | Whether the blur is linear as in motion blur, or out-of-focus type, or a PSF given in a text file: `"line"` for linear, `"focus"` for out-of-focus or `"file"`. |
| `wn`      | float   | 0.05     | White noise to add. 0.0001 to 0.99.                                                                                                                             |
| `x`       | integer | 6        | Blur line right-end x coordinate, or radius of focus blur.<br /> The line is assumed symmetric about the origin. 2 to 1/8 frame width.                          |
| `y`       | integer | 2        | Blur line right-end y coordinate.<br /> The line is assumed symmetric about the origin. −1/8th to 1/8th frame height.                                           |
| `scale`   | float   | 1.0      | Scaling to be applied post-processing. 0.01 to 1000000.                                                                                                         |
| `frad`    | integer | 30       | Radius of filter in the spatial domain, as %age of the smaller of the frame dimensions. 10 to 50.                                                               |
| `ham`     | boolean | `true`   | Whether the Hamming function is to be used.                                                                                                                     |
| `uv`      | boolean | `false`  | Whether U, V planes are to be sharpened.                                                                                                                        |
| `txt`     | string  | —        | Full path and name of the text file in which the PSF is given.<br /> A valid file name must be specified for `psf = "file"`.                                    |

### Examples

These also demonstrate the artifacts produced and the need to select proper parameters:

```avs
f2Qs = F2QSharp(F2Qb, psf = "file", x = 6, y = 2, uv = true, wn = 0.05, scale = 0.4, fr = 20, txt = "C:\avi_plugins\FQPlus\blurr.txt")
# Effect of using Hamming window. Left top input, right blurred using
F2QBlur(psf = "focus", x = 18, y = 8, uv = true)
# Left bottom with
F2QSharp(F2Qb, psf = "focus", x = 18, y = 8, uv = false, wn = 0.05, scale = 0.4, fr = 20, ham = true)
# On bottom right with
F2QSharp(F2Qb, psf = "focus", x = 18, y = 8, uv = false, wn = 0.05, scale = 0.4, fr = 20, ham = false)
```

![F2QSharp example](FQSharp0.png)

Example text file:

```text
1
6 6
0 0 0 0 0.15 1.0
0 0 0 0.15 1.0 0.15
0 0 0.15 1.0 0.15 0
0 0.15 1.0 0.15 0 0
0.15 1.0 0.15 0 0 0
1.0 0.15 0 0 0 0
```

### F2QBokeh

F2QBokeh operates in the frequency domain and requires the FFTW3 32-bit DLL for 32-bit AviSynth+ or the FFTW3 64-bit DLL for 64-bit AviSynth+. As these DLLs are not thread-safe, this function operates in `MT_SERIALIZED` state. One can also use the Bokeh function of this plugin, which operates in the spatial domain only, for a similar application.

Photographs or videos of birds, animals, flowers etc., taken with high-end cameras usually keep lesser depth of field so that the object is well in focus and the background blurred beyond recognition. On the other hand most such videos taken by us do not look so good as the background is insufficiently blurred.

F2QBokeh requires an input image (clip) that is required to get the bokeh effect, and a clip containing a heavily blurred version of the first clip. It detects parts of the image in focus and out of focus. The in-focus parts are inserted into the blurred clip. The parameters `grid` and `thresh` distinguish between focus and out of focus and need critical adjustments. For the image used, the values of `grid` and `thresh` which were near acceptable were 8: 0.15, 16: 0.45, 24: 0.6, 32: 0.75, 48: 0.8, 64: 0.85. Better to experiment using either ScriptClip or Animate or ApplyRange functions of AviSynth+. As with other functions using grid, the border areas are left unprocessed. Suggest cropping later.

Only RGB, Y and YUV444 (no subsampling) formats are processed. Preferably the input should be field-separated. RGB formats give better results than YUV.

| Parameter | Type    | Default | Meaning and constraints                                                                                                            |
|-----------|---------|---------|------------------------------------------------------------------------------------------------------------------------------------|
| `clip`    | clip    | —       | Input clip.<br /> RGB, YUV444, Y.                                                                                                  |
| —         | clip    | —       | Heavily blurred clip.<br /> Identical format of the input clip.<br /> The original documentation gives this row no parameter name. |
| `grid`    | integer | 16      | Grid × grid size to be used for detection. 3 to 64.                                                                                |
| `thresh`  | float   | 0.45    | Threshold for distinguishing focus and out of focus. −1.0 to 1.0.                                                                  |

### Examples

```avs
avisource or imagereader etc;
imagereader("c:\images\Rose.jpg", end = 100)
converttoRGB24()
# Function does not check
assumefieldbased()
F2qb = F2QBlur(psf = "focus", x = 38)
# mb = MBlur(a, x = 24, y = 6, blur = "focus", uv = true)
# F2QBokeh(last, mb, grid = 16, thresh = 0.45)
f2b = F2QBokeh(last, f2qb, grid = 16, thresh = 0.4505)
fs = subtract(f2b, f2qb).Levels(127, 1, 129, 0, 255)
s = subtract(f2b, last).Levels(127, 1, 129, 0, 255)
stackHorizontal(s, fs)
b = stackHorizontal(f2b, s)
a = stackHorizontal(last, f2qb)
stackVertical(a, b)
convertbits(8)
reduceby2()
# Left top: input. Right top: blurred input. Left bottom: in-focus parts retained. Bottom right: difference input − output.
```

![F2QBokeh example](f2qbokeh0.png)

## Utilities

### Bokeh

Bokeh operates in the spatial domain. One can also use the F2QBokeh function of this plugin, which operates in the frequency domain using a different principle.

Photographs or videos of birds, animals, flowers etc., taken with high-end cameras usually keep lesser depth of field so that the object is well in focus and the background blurred beyond recognition. On the other hand most such videos taken by us do not look so good as the background is only slightly blurred.

Bokeh requires an input image (clip) that is required to get the bokeh effect, and a clip containing a heavily blurred version of this clip. It detects parts of the image in focus and out of focus. The in-focus parts are inserted into the blurred clip. The parameters `grid` and `thresh` distinguish between focus and out of focus and need critical adjustments.

Only RGB, Y and YUV444 (no subsampling) formats are processed. Preferably the input should be field-separated. RGB formats give better results than YUV.

`SetFilterMTMode("Bokeh", MT_MULTI_INSTANCE)`.

| Parameter | Type    | Default | Meaning and constraints                                                                                                            |
|-----------|---------|---------|------------------------------------------------------------------------------------------------------------------------------------|
| `clip`    | clip    | —       | Input clip.<br /> RGB, YUV444, Y.                                                                                                  |
| —         | clip    | —       | Heavily blurred clip.<br /> Identical format of the input clip.<br /> The original documentation gives this row no parameter name. |
| `grid`    | integer | 25      | Circle with grid as radius to be used for detection. 2 to 64.                                                                      |
| `thresh`  | float   | 0.1     | Threshold for distinguishing focus and out of focus. 0 to 1.0.                                                                     |
| `rgb`     | integer | 7       | If RGB format input, planes to be considered. 1 to 7.<br /> Add as required with r = 4, g = 2, b = 1.                              |
| `yuv`     | integer | 7       | If YUV format input, planes to be considered. 1 to 7.<br /> Add as required with y = 4, u = 2, v = 1.                              |

`rgb` and `yuv` are bit masks, not counts:
- `rgb`: add `r = 4`, `g = 2`, `b = 1` for each plane to consider (7 = all three).
- `yuv`: add `y = 4`, `u = 2`, `v = 1` for each plane to consider (7 = all three).

### Examples

To get the displayed image (parameters still to be optimised), the following script was used:

```avs
avisource or imagereader etc;
imagereader("c:\images\Rose.jpg", end = 100)
converttoRGB24()
# Function does not check
assumefieldbased()
# Uncomment any one of the next two lines
# mb = F2QBlur(psf = "focus", x = 16)
# mb = MBlur(a, x = 16, blur = "focus")
# Uncomment any one of the next two lines
# bk = Bokeh(last, m, grid = 3, thresh = 0.0175, rgb = 4, yuv = 1)
# bk = F2QBokeh(last, mb, grid = 16, thresh = 0.4505)
fs = subtract(bk, mb).Levels(127, 1, 129, 0, 255)
s = subtract(bk, last).Levels(127, 1, 129, 0, 255)
stackHorizontal(s, fs)
b = stackHorizontal(bk, s)
a = stackHorizontal(last, mb)
stackVertical(a, b)
convertbits(8)
reduceby2()
```

![Bokeh example](bokeh0.png)

### DeJitter

Some VHS tapes have time-sync problems, and the rows exhibit severe jitter. This plugin examines the specified window of each of the rows and tries to find the amount by which the pixels are out of alignment, adds the sync signal width and shifts, to put them in correct alignment. Dark scenes with luma less than 50 or so may give erroneous results. The resulting voids at the right ends of the rows are blackened.

RGB, YUY2 and planar formats are supported. In case of RGB, the minimum shift value determined for red, green and blue colours is used, and for YUY2 and planar formats the Y value is used to determine the shift required. The resulting blank ends are blackened.

| Parameter | Type    | Default | Meaning and constraints                               |
|-----------|---------|---------|-------------------------------------------------------|
| `clip`    | clip    | —       | Input clip.                                           |
| `jmax`    | integer | 32      | Maximum jitter in pixels.<br /> Within the clip, > 3. |
| `th`      | float   | 0.25    | Threshold value for detection. 0.005 to 0.5.          |
| `wsyn`    | integer | 10      | Sync signal width. 0 to frame width − `jmax`.         |

### Examples

```avs
DeJitter(last, jmax = 40, th = 80, wsyn = 8, extend = true)
```

Below is an example: on the left input, on the right is output:

![DeJitter example](DeJittered0.jpg)

### Grid

In several applications of video image processing, coordinates along width (x axis) and height (Y axis) need to be specified with a fair degree of accuracy. The Grid plugin facilitates this by superimposing a grid on the frame.

Grid lines are drawn as dotted lines, while those specified as bold are drawn as dashed lines and very bold ones are drawn as full lines. The colour of these lines can be specified.

If `grid` is set true (`axis = false`), then the top-left corner is used as the origin of the grid. If both `grid` and `axis` are set to true, then the frame centre is used as the origin of the grid. If only `axis` is set true, then graduated central axes lines are displayed.

RGB, YUY2 and all planar formats and bit depths supported by AviSynth+ (2237+ builds). It is thread-safe (`MT_NICE_FILTER`).

| Parameter | Type    | Default            | Meaning and constraints                                                                    |
|-----------|---------|--------------------|--------------------------------------------------------------------------------------------|
| `clip`    | clip    | —                  | Input clip.                                                                                |
| `sf`      | integer | 0                  | Grid display to start from frame number.<br /> Must be within the clip.                    |
| `ef`      | integer | Last frame of clip | Grid display to end on frame number.<br /> Must be within the clip and not less than `sf`. |
| `lineint` | integer | 10                 | Grid line (dotted) interval in pixels.<br /> Positive even number, not less than 4.        |
| `bold`    | integer | 5                  | Bold line (dashed) at every nth grid line.                                                 |
| `vbold`   | integer | 2                  | Very bold line (solid) at every nth bold line.                                             |
| `color`   | integer | 0                  | Colour of grid line.<br /> Specified as RRGGBB.                                            |
| `bcolor`  | integer | `color`            | Colour of bold line.<br /> Specified as RRGGBB.                                            |
| `vbcolor` | integer | `color`            | Colour of very bold line.<br /> Specified as RRGGBB.                                       |
| `grid`    | boolean | `true`             | Whether grid lines are to be displayed.                                                    |
| `axis`    | boolean | `false`            | Whether axis lines are to be displayed.                                                    |

### Examples

```avs
Grid(last, 24, 200, 25, 4, 5, $ff0000, $7f0000, $5f0000, true, false)
# For grid lines and very bold lines only (vbold = 1 ensures it)
Grid(last, 24, 200, 10, 10, 1)
Grid(last, 24, 200, color = 255)
# vbold lines will not be displayed as large value ensures out of frame
Grid(last, 24, 200, vbold = 7000)
Grid(last, 24, 200, grid = false, axis = true)
```

Example:

![Grid example](Grid0.jpg)

### Jitter

Function from the TestInput AviSynth+ version, is free to use under GPL 3 licence.

This function introduces jitter on input, akin to what is sometimes seen on VHS conversions due to hardware malfunction.

Types of jitter which can be introduced are random and sinusoidal. In case of random jitter, the density of occurrence can be specified. For sinusoidal type, the speed of movement from frame to frame can be specified.

| Parameter | Type    | Default      | Meaning and constraints                                                          |
|-----------|---------|--------------|----------------------------------------------------------------------------------|
| `clip`    | clip    | —            | Input clip.                                                                      |
| `type`    | string  | `"rand"`     | Type of pattern: `"rand"` and `"sine"`.                                          |
| `jmax`    | integer | 32           | Maximum amplitude of jitter.<br /> Between 4 and frame width / 4.                |
| `wl`      | integer | `height / 8` | Wavelength of sinusoid.<br /> Should be between 16 and frame height / 2.         |
| `speed`   | string  | `"med"`      | Speed of sinusoid moving frame to frame: `"slow"`, `"med"` and `"fast"`.         |
| `density` | string  | `"med"`      | Density of randomly jittered rows in a frame: `"sparse"`, `"med"` and `"dense"`. |

### Examples

```avs
# avisource("c:\.............rl.avi")
# colorbars()
jitter(type = "rand", jmax = 24, density = "dense")
jitter(type = "sine", jmax = 16, wl = 80, speed = "med")
```

### Pattern

This function creates some patterns on input, which may be useful to test software.

Types of patterns available are dirac, circular, step, zcos and sine.

- `dirac` makes a single pixel at the specified x, y location and colour. Default is the centre of the frame and white colour.
- `circular` creates a filled circle of specified radius and colour with centre at the specified x and y. Part of the circle must be at least visible. If `spk`, then x, y should be within the frame.
- `step` creates binary zones (step-like pattern) in the opted colour and orientation. The zone colour alternates between the input frame and the specified colour. If opted, it overlays this pattern on the input image.
- `zcos` creates a cosine-squared pattern in the specified colour and orientation. If opted, it overlays this pattern on the input image.
- `sine` creates a sinusoidal function of specified colour and orientation. If opted, it overlays this pattern on the input image.

The patterns slowly move in a video if `stat` is set to false (default), otherwise it remains constant.

| Parameter | Type           | Default      | Meaning and constraints                                                                            |
|-----------|----------------|--------------|----------------------------------------------------------------------------------------------------|
| `clip`    | clip           | —            | Input clip.                                                                                        |
| `type`    | string         | `"sine"`     | Type of pattern: `"dirac"`, `"circular"`, `"step"`, `"zcos"` and `"sine"`.                         |
| `x`       | integer        | `width / 2`  | x coordinate of pattern centre.<br /> For dirac, within the frame.<br /> Rest, a reasonable value. |
| `y`       | integer        | `height / 2` | y coordinate of dirac.<br /> Should be in the frame for dirac; other patterns, a reasonable value. |
| `r`       | integer        | `width / 8`  | Radius of circular pattern.<br /> At least part of the circle should be visible.                   |
| `wl`      | integer        | `width / 16` | Wavelength of patterns of step, zcos and sine.<br /> A reasonable value.                           |
| `orient`  | string         | `"circ"`     | Orientation of pattern: `"circ"`, `"vert"` and `"hor"`.                                            |
| `spk`     | boolean        | `false`      | Whether the centre of the “circular” pattern has a spike.                                          |
| `spike`   | floating point | `0.01f`      | Spike value. 0.004f to 0.99f.                                                                      |
| `overlay` | integer        | 90           | Overlay %age of input and pattern. 0 to 99; if 0, the colour value is used.                        |
| `stat`    | boolean        | `false`      | Is the pattern static in the video?                                                                |
| `color`   | integer        | `$ffffff`    | Colour of pattern if `overlay = 0`.<br /> In RRGGBB format.                                        |

### Examples

```avs
# avisource("c:\.............rl.avi")
# blankClip(color = 0)
# blankClip(color = $5500)
# Pattern()
# p = Pattern(type = "step", orient = "circ", x = -2000, y = 250, wl = 24, color = $ff77ff, overlay = 95)
# p = Pattern(type = "step", orient = "vert", x = 0, y = 250, wl = 64, color = $ff77ff)
# p = Pattern(type = "step", orient = "hor", x = 200, y = 0, wl = 64, color = $ff77ff)
# p = Pattern(type = "zcos", orient = "vert", x = -50, y = 250, wl = 64, color = $ff77ff, stat = true)
# p = Pattern(type = "zcos", orient = "hor", x = 200, y = 50, wl = 64, color = $ff77ff)
# p = Pattern(type = "zcos", orient = "circ", x = 2800, y = 50, wl = 124, color = $ff77ff, overlay = 50)
# p = Pattern(type = "sine", orient = "vert", x = 200, y = 250, wl = 64, color = $ff77ff)
# p = Pattern(type = "sine", orient = "hor", x = 200, y = 250, wl = 164, color = $ff77, stat = true)
# p = Pattern(type = "sine", orient = "circ", x = -200, y = 250, wl = 24, color = $ffffff, overlay = 90)
```

### Circles

This plugin draws concentric circles on a dimmed input image. A circle with a specified diameter will also be drawn and highlighted.

Input formats RGB, YUY2, Y or YUV are acceptable. All bit depths are handled. This function is thread-safe (`MT_NICE_FILTER`).

| Parameter | Type    | Default          | Meaning and constraints                                                                                            |
|-----------|---------|------------------|--------------------------------------------------------------------------------------------------------------------|
| `clip`    | clip    | —                | Input clip.<br /> All except half-float formats.                                                                   |
| `xo`      | int     | Frame width / 2  | Image centre x coordinate.<br /> Can be outside the frame.                                                         |
| `yo`      | int     | Frame height / 2 | Image centre y coordinate.<br /> Can be outside the frame.                                                         |
| `cint`    | int     | 50               | Interval between circles. 1 minimum, 10.                                                                           |
| `dots`    | int     | 2                | Density of dots. 1 to 4.                                                                                           |
| `dim`     | float   | 0.5              | Dim factor for ease of viewing over the image.<br /> Between 0.0 and 1.0.                                          |
| `color`   | integer | `0xffffff`       | Colour of dots.<br /> In 8-bit RGB format.                                                                         |
| `fdia`    | integer | Frame width      | Diameter of circle to be drawn and highlighted.<br /> Between 128 and a value to ensure at least part is in frame. |

### StepFilter

This filter attenuates regular horizontal sinusoidal or step-like additive noise seen in some VHS tape conversions. It can be used to correct images similar to an image in a Doom9 forum thread.

It works in YUY2, planar and RGB colour spaces and for all bit depths supported by AviSynth+. This is thread-safe (`MT_NICE_FILTER`).

Horizontal and vertical moving window size for computing statistics can be specified. Whether the noise is additive (mostly so) or multiplicative can also be specified. Some blurring may happen. Also some horizontal image segments may be affected. It is possible some high values were already clipped in the input. In such a case, if `clip` is set true, those values will not be corrected. Proper combination of `boost` and segment values yield satisfactory results.

| Parameter     | Type    | Default | Meaning and constraints                                              |
|---------------|---------|---------|----------------------------------------------------------------------|
| `clip`        | clip    | —       | Input clip.<br /> All colour formats.                                |
| `add`         | boolean | `true`  | Whether the noise is additive.                                       |
| `boost`       | float   | 1.0     | Multiply reference amplitude by this factor. 0.5 to 5.0.             |
| `segmenthor`  | integer | 64      | Horizontal segment size. 0 for full frame width, or 16 to width / 2. |
| `segmentvert` | integer | 64      | Vertical segment size. 0 for full frame height, or 16 to height / 2. |
| `clip`        | boolean | `true`  | Whether high values were clipped.                                    |

### Examples

```avs
StepFilter()
StepFilter(segmenthor = 128, segmentvert = 0)
```

## Links

- [AviSynth](http://www.avisynth.nl)

