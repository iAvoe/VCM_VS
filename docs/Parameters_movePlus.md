# movePlus

Author: V. C. Mohan. Original documentation dated 30 December 2016.

This plugin has three functions, which move pixels to new locations either for correcting distortions or rotating. These functions were originally coded as individual plugins for AviSynth. Due to recent changes in AviSynth+ capabilities, they were put together, modified and updated.

> The referenced images are to be found, they do not exist in the release files nor avisynth.nl

## Function index

- [Turn](#turn)
- [Reform](#reform)
- [Barrel](#barrel)

## Conventions

- All three functions are thread-safe (`MT_NICE_FILTER`).
- All three functions accept bit depths 8 to 16, as well as float formats, subject to the format restrictions given for each function.
- `clip` is the input clip. A dash in the default column means no default is given in the original documentation.

## Turn

Turn rotates a frame, or a selected part of it, about a specified fulcrum (rotation axis). It displays the rotated disc within a specified rectangle. Thus, a thin strip can be rotated about an axis situated outside it, appearing as cartwheeling. Either the original clip or a different clip can be used as the background, or a chosen colour can be painted in areas not undergoing rotation.

The quality of processing `q` can be nearest-neighbour, bilinear, Lagrange, or Lanczos interpolation. Location precision `p` in quantiles can be specified.

Most parameters can be varied linearly over the clip, from the starting input frame to the ending input frame. Initial and end values are paired as follows:
- `r` / `er`: initial and end radius of the rotating disc.
- `angle` / `eangle`: initial and end rotation angle.
- `x` / `ex`, `y` / `ey`: initial and end rotation-axis coordinates.
- `lx` / `elx`, `rx` / `rx`, `ty` / `ety`, `by` / `eby`: initial and end rectangle bounds (the end right-x row is named `rx` in the original documentation).

It checks that at least part of the rotating area is within the frame. Although part of the rotating disc can be located outside the frame by choosing axis coordinates beyond the frame boundary, this makes little sense, as parts of the display will go blank. However, the radius of the disc can be chosen larger to ensure the full frame is rotated.

The original documentation accepts RGB, YUY2 and planar YUV formats in all AviSynth+ bit depths.

| Parameter | Type | Default | Meaning and constraints |
|---|---|---|---|
| `clip` | clip | — | Input clip. |
| `bg` | clip | — | Background clip.<br /> If not specified, the original clip is used as background. |
| `r` | integer | Half of the frame diagonal | Initial radius of the rotating disc.<br /> Must be greater than 0. |
| `angle` | float | 45 | Initial angle of rotation in degrees.<br /> No limit.<br /> Positive values are clockwise. |
| `x` | float | `width/2` | Initial x coordinate of the rotation axis.<br /> At least part of the disc should be in the frame. |
| `y` | float | `height/2` | Initial y coordinate of the rotation axis.<br /> At least part of the disc should be in the frame. |
| `q` | integer | 3 (Bicubic) | Interpolation type: 1 nearest neighbour,<br /> 2 bilinear,<br /> 3 bicubic,<br /> 4 Lanczos 6×6 point. |
| `er` | integer | `r` | End radius of the rotating disc.<br /> Must be greater than 0. |
| `eangle` | float | `angle` | End angle of rotation in degrees.<br /> No limit.<br /> The original documentation states “-ve clockwise” for this parameter. |
| `ex` | float | `x` | End x coordinate of the rotation axis.<br /> At least part of the disc should be in the frame. |
| `ey` | float | `y` | End y coordinate of the rotation axis.<br /> At least part of the disc should be in the frame. |
| `lx` | integer | 0 | Initial left x coordinate of the rectangle to display.<br /> Should be in the frame. |
| `rx` | integer | `width - 1` | Initial right x coordinate of the rectangle to display.<br /> Should be in the frame. |
| `ty` | integer | 0 | Initial top y coordinate of the rectangle to display.<br /> Should be in the frame. |
| `by` | integer | `height - 1` | Initial bottom y coordinate of the rectangle to display.<br /> Should be in the frame. |
| `elx` | integer | `lx` | End left x coordinate of the rectangle to display.<br /> Should be in the frame. |
| `rx` | integer | `rx` | End right x coordinate of the rectangle to display, as named in the original documentation.<br /> Should be in the frame. |
| `ety` | integer | `ty` | End top y coordinate of the rectangle to display.<br /> Should be in the frame. |
| `eby` | integer | `by` | End bottom y coordinate of the rectangle to display.<br /> Should be in the frame. |
| `p` | integer | 50 | Location percentile accuracy.<br /> Should be 5 to 100. |
| `p` | integer | 4 | Location precision to be maintained.<br /> Should be 2 to 10.<br /> The original documentation lists `p` twice, with these two different descriptions and defaults. |
| `norm` | boolean | `false` | Whether coordinates are normalised. |

### Examples

```avs
im1 = imagereader(................).converttoRGB24()
r1 = Turn(im1, q = 0, angle = 240, eangle = 4800, lx = 100, rx = 400, ty = 200, by = 250)
r2 = Turn(im1, q = 2, angle = 240, x = 210.4, y = 188.6, r = 140)
```

![r1](Turn0.jpeg)

![r2](Turned0.jpeg)

## Reform

Reform uses matrix algebra for transformations. It has two modes: rectangle to quadrilateral and quadrilateral to rectangle. Lanczos, cubic, linear, or nearest-point interpolation methods can be selected. Coordinates can be specified in floating-point real or normalised form.

While there are no limits for specifying parameters, it must be ensured that the specified parameters do not twist or fold the quadrilateral. The accuracy of the transform deteriorates with higher deviation of the quad from a rectangle. In the table of parameters, R stands for rectangle and Q stands for quadrilateral. The quadrilateral coordinates need to be specified in clockwise order, starting from the corner the top-left corner of the rectangle transforms to.

For specifying coordinates correctly, the author's Grid plugin can be used.

The original documentation accepts RGB, planar and YUY2 formats for all bit depths supported by AviSynth+. It is thread-safe (`MT_NICE_FILTER`).

| Parameter | Type | Default | Meaning and constraints |
|---|---|---|---|
| `clip` | clip | — | Clip to be skewed into a quadrilateral or deskewed into a rectangle. |
| — | clip | — | Background clip.<br /> The original documentation gives this row no parameter name. |
| `resize` | string | `"cubic"` | Resize interpolation to use: `"lanczos"`, `"cubic"`, `"line"` or `"point"`. |
| `qx` | float | 0 | Q left-top x coordinate.<br /> No limit given. |
| `qy` | float | 0 | Q left-top y coordinate.<br /> No limit given. |
| `qx1` | float | Frame width − 1 | Q right-top x coordinate.<br /> No limit given. |
| `qy1` | float | 0 | Q right-top y coordinate.<br /> No limit given. |
| `qx2` | float | Frame width − 1 | Q right-bottom x coordinate.<br /> No limit given. |
| `qy2` | float | Height − 1 | Q right-bottom y coordinate.<br /> No limit given. |
| `qx3` | float | 0 | Q left-bottom x coordinate.<br /> No limit given. |
| `qy3` | float | Frame height − 1 | Q left-bottom y coordinate.<br /> No limit given. |
| `lx` | float | 0 | R left x coordinate.<br /> No limit given. |
| `rx` | float | Frame width − 1 | R right x coordinate.<br /> No limit given. |
| `ty` | float | 0 | R top y coordinate.<br /> No limit given. |
| `by` | float | Frame height − 1 | R bottom y coordinate.<br /> No limit given. |
| `qr` | boolean | `true` | Whether to convert quadrilateral to rectangle.<br /> `true` for Q to R, `false` for R to Q. |
| `norm` | boolean | `false` | Whether normalised coordinates are specified.<br /> `true` for normalised, `false` for real. |

### Examples

```avs
ColorBars().converttoRGB32()
bg = blankclip(last)
Reform(last, bg, qr = false, norm = false, qx = 80, qy = 270, qx1 = 320, qy1 = 50, qx2 = 650, qy2 = 320, qx3 = 100, qy3 = 400)
Reform(last, last, qr = true, norm = false, qx = 80, qy = 270, qx1 = 320, qy1 = 50, qx2 = 650, qy2 = 320, qx3 = 100, qy3 = 400)
```

The following is a suitably modified interesting script due to Martin53 (September 2012), from the quad plugin thread. By commenting out either call — or both — the power of the plugin can be viewed.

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

## Barrel

Barrel corrects barrel-type or pincushion-type distortions in an image that result from a camera lens projecting an image onto a flat film or sensor array. Perspective distortions are not compensated by this plugin; for correcting perspective distortion, the Reform function of this plugin should be used. This plugin can also correct for distortions which are different along the x and y directions.

In test mode, a distorted matrix of dots is overlaid on the specified frame.

Input formats RGB, Y, or YUV444 only are acceptable. All bit depths are handled. This function is thread-safe (`MT_NICE_FILTER`).

A polynomial with four coefficients is used to correct the distortion. `a`, `b` and `c` are the coefficients to be specified, and the fourth, `d`, is computed internally. These parameters mainly depend upon the lens of the camera, focal length of the lens and setting of zoom.

For many high-definition still photographic cameras, databases are available on the web. But for video cameras there is no such database. The possible reasons are: 1. Video camera resolution is limited; 2. The camera and/or subjects move, and therefore such distortions are not noticeable. However, due to the advent of HD video cameras and the consequent increased usage of tripods, one may attempt to correct for such distortions.

By using test mode, the values of the coefficients can be arrived at. For a particular camera and setting of focus, these coefficients will remain the same. In test mode, the number of steps, the range of each of the coefficients, etc., are specified. Then a clip with the selected frame of the input clip as background is overlaid with dots which lie along distorted lines. Each increment of the output frame alters these coefficients by a step. This display may aid in selecting proper coefficients.

On some images, unequal vertical and horizontal distortions are noticeable, as in cinemascope. A parameter `vh` can be used. This specifies the ratio of vertical to horizontal distortion.

- `a + b + c` should not exceed 1.0 or be less than −1.0.
- Input clip: RGB and planar formats only.
- After correction, one may need to crop the image at the edges.
- Barrel or pincushion distortion correction must be done on an uncropped image, or on a symmetrically cropped image, as it assumes the centre of distortion to be the centre of the frame.

| Parameter | Type | Default | Meaning and constraints |
|---|---|---|---|
| `clip` | clip | — | Input clip.<br /> RGB or planar format only.<br /> The original documentation gives this row no parameter name. |
| `a` | float | 0.005 | Coefficient `a` (xa in independent mode and start value in test mode).<br /> Between −0.5 and 0.5. |
| `b` | float | 0.005 | Coefficient `b` (xb in independent mode and start value in test mode).<br /> Between −0.5 and 0.5. |
| `c` | float | 0.005 | Coefficient `c` (xc in independent mode and start value in test mode).<br /> Between −0.5 and 0.5. |
| `pin` | boolean | `false` | Whether to correct pincushion or barrel distortion.<br /> `true` for pin, `false` for barrel. |
| `vh` | float | 1.0 | Vertical-to-horizontal distortion ratio.<br /> Between 0.1 and 10. |
| `test` | boolean | `false` | Whether in test mode.<br /> `true` for test, `false` for normal. |
| `ea` | float | 0.05 | End value of coefficient `a` in test mode (xea in independent mode).<br /> Between −0.5 and 0.5. |
| `eb` | float | 0.05 | End value of coefficient `b` in test mode (xeb in independent mode).<br /> Between −0.5 and 0.5. |
| `ec` | float | 0.05 | End value of coefficient `c` in test mode (xec in independent mode).<br /> Between −0.5 and 0.5. |
| `nsteps` | integer | 20 | Number of steps for variation (in test mode only).<br /> Between 0 and 100. |
| `frame` | int | 0 | Input frame number for overlay (in test mode only).<br /> Within the input clip. |
| `color` | int | 0 | Colour of dots in test mode and of left-out borders in normal mode.<br /> In RRGGBB format. |
| `ind` | boolean | `false` | Whether x and y have independent coefficients.<br /> `true` for independent, `false` for pincushion or barrel. |
| `ypin` | boolean | `false` | Whether the Y direction has pincushion distortion.<br /> `true` for pincushion, `false` for barrel. |
| `ya` | float | 0.05 | Value of coefficient `ya` (start value in test mode).<br /> Between −0.5 and 0.5. |
| `yb` | float | 0.05 | Value of coefficient `yb` (start value in test mode).<br /> Between −0.5 and 0.5. |
| `yc` | float | 0.05 | Value of coefficient `yc` (start value in test mode).<br /> Between −0.5 and 0.5. |
| `yea` | float | 0.05 | End value of coefficient `ya` (in test mode only).<br /> Between −0.5 and 0.5. |
| `yeb` | float | 0.05 | End value of coefficient `yb` (in test mode only).<br /> Between −0.5 and 0.5. |
| `yec` | float | 0.05 | End value of coefficient `yc` (in test mode only).<br /> Between −0.5 and 0.5. |

### Examples

```avs
blankclip(width = 720, height = 480, pixel_type = "RGB32", color = $ffffff, length = 10)
grid()
pin = Barrel(a = 0.005, b = 0.005, c = 0.005, pin = false)
bar = Barrel(a = 0.005, b = 0.005, c = 0.005, pin = true)

# Test for an image with independent distortions:
Barrel(test = true, pin = false, ind = true, a = 0.05, b = 0.011, c = 0.001, ea = .02, eb = 0.012, ec = 0.001, ya = 0.1, yb = 0.011, yc = 0.001, yea = 0.01, yeb = 0.005, yec = 0.005, ypin = true, color = $ffffff)

Barrel(im, a = 0.005, b = 0.005, c = 0.005, pin = false, test = true, color = $ffffff)
```

Barrel distortion example:

![Barrel distortion](Barrel0.jpeg)

Pin-cushion distortion example:

![Pin-cushion distortion](Pin0.jpeg)

Pin cushion and barrel simultaneous. Use `ind = true` to correct:

![Pin cushion and barrel simultaneous](pinAndBarrel0.jpeg)

With the following script, dots are displayed:

![Barrel test dots](barreltest0.png)

## Links

- [AviSynth](http://www.avisynth.nl)
