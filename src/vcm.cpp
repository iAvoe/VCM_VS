/*---------------------------------------------------------------------------------------
vcm is a vapoursynth plugin and has several functions that modify, move pixel values. Also
It has frequency domain functions as well as some utility and test functions.
 included functions are:
 a). functions that modify pixel values to reduce noise or introduce blur:
     Amp, Variance, Hist, GBlur, MBlur, Median, SaltPepper, Veed, Fan, Neural, Mean
 b). functions that move pixels:
     DeBarrel, Rotate, Reform, DeJitter, Fisheye
 c). functions of miscellaneous nature:
     Jitter, Pattern, Grid, Bokeh, ColorBox, StepFilter, Circles
 d). functions that use Freq Domain (FFTW3f late-bound):
     F1Quiver, F1QClean, F1QLimit, F2Quiver, F2QLimit, F2QBlur, F2QCorr, F2QSharp, F2QBokeh

Original Author: V.C. Mohan (2015-2021)
Ported to VapourSynth API v4 with cross-platform FFTW3f loading and SIMD kernels.
License: GPL-3.0-or-later
-----------------------------------------------------------------------------*/
#include <stdlib.h>
#include <algorithm>
#include <queue>
#include <fstream>
#define _USE_MATH_DEFINES
#include <math.h>
#include <vector>
#include <stack>
#include <functional>
#include <ctime>
#include <string>
#include <mutex>

#include "vcm_vs4_compat.h"
static std::mutex g_mutex;

#include "WSSegment.cpp"
#include "modHistogramHelper.cpp"

#include "UnitSq2Quad_matrix.cpp"
#include "interpolationMethods.h"
#include "colorconverter.h"
#include "statsAndOffsets.h"
#include "ConvertBGRforInput.h"
#include "Squircles.h"
#include "FisheyeMethods.h"
#include "FourFoldSymmetricMarking.h"

#include "fftwlite.h"
#include "fillPlaneWithVal.h"
#define NYQUIST 512
#define ADDSAFE 64
#include "F2QFilters.h"
#include "F2QuiverSpectralDisplay.h"
#include "FQDomainHelper.h"
#include "spotlightDim.h"

#include "colorBox.cpp"
#include "Grid.cpp"
#include "Pattern.cpp"
#include "Jitter.cpp"
#include "Dejitter.cpp"
#include "Circles.cpp"

#include "F1Quiver.cpp"
#include "F2Quiver.cpp"
#include "FQBlur.cpp"
#include "FQSharp.cpp"
#include "FQCorrelation.cpp"
#include "F2QBokeh.cpp"
#include "F2QLimit.cpp"
#include "F1QClean.cpp"

#include "moveRotate.cpp"
#include "moveDeBarrel.cpp"
#include "moveReform.cpp"
#include "Fisheye.cpp"

#include "Mean.cpp"
#include "modFan.cpp"
#include "modAmplitude.cpp"
#include "modHistogram.cpp"
#include "modMedian.cpp"

#include "modGBlur.cpp"
#include "modMBlur.cpp"
#include "modVariance.cpp"
#include "modSaltPepper.cpp"
#include "modVeed.cpp"
#include "modNeural.cpp"
#include "modBokeh.cpp"
#include "StepFilter.cpp"


VS_EXTERNAL_API(void) VapourSynthPluginInit2(VSPlugin *plugin, const VSPLUGINAPI *vspapi)
{
    vspapi->configPlugin(
        "in.vcmohan.cm",
        "vcm",
        "VapourSynth Plugin by vcmohan (API v4 port with SIMD)",
        VS_MAKE_VERSION(2, 0),
        VAPOURSYNTH_API_VERSION,
        0,
        plugin
    );

    const char *clipOut = "clip:vnode;";

    vspapi->registerFunction("Amp", "clip:vnode;useclip:int:opt;sclip:vnode:opt;connect4:int:opt;sh:int[];sm:int[];", clipOut, amplitudeCreate, 0, plugin);
    vspapi->registerFunction("Fan", "clip:vnode;span:int:opt;edge:int:opt;plus:float:opt;minus:float:opt;uv:int:opt;", clipOut, fanCreate, 0, plugin);
    vspapi->registerFunction("Hist", "clip:vnode;clipm:vnode:opt;type:int:opt;table:int[]:opt;mf:int:opt;window:int:opt;limit:int:opt;", clipOut, histogramadjustCreate, 0, plugin);
    vspapi->registerFunction("Median", "clip:vnode;maxgrid:int:opt;plane:int[]:opt;", clipOut, adaptivemedianCreate, 0, plugin);
    vspapi->registerFunction("GBlur", "clip:vnode;ksize:int:opt;sd:float:opt;", clipOut, gblurCreate, 0, plugin);
    vspapi->registerFunction("MBlur", "clip:vnode;type:int:opt;x:int:opt;y:int:opt;", clipOut, mblurCreate, 0, plugin);
    vspapi->registerFunction("Neural", "clip:vnode;txt:data:opt;fname:data:opt;tclip:vnode:opt;xpts:int:opt;ypts:int:opt;tlx:int:opt;tty:int:opt;trx:int:opt;tby:int:opt;iter:int:opt;bestof:int:opt;wset:int:opt;rgb:int:opt;", clipOut, neuralCreate, 0, plugin);
    vspapi->registerFunction("Variance", "clip:vnode;lx:int;wd:int;ty:int;ht:int;fn:int:opt;uv:int:opt;xgrid:int:opt;ygrid:int:opt;", clipOut, varianceCreate, 0, plugin);
    vspapi->registerFunction("SaltPepper", "clip:vnode;planes:int[]:opt;tol:int:opt;avg:int:opt;", clipOut, saltpepperCreate, 0, plugin);
    vspapi->registerFunction("Veed", "clip:vnode;str:int:opt;rad:int:opt;planes:int[]:opt;plimit:int[]:opt;mlimit:int[]:opt;", clipOut, veedCreate, 0, plugin);
    vspapi->registerFunction("Mean", "clip:vnode;grid:int:opt;tol:float:opt;", clipOut, meanCreate, 0, plugin);

    vspapi->registerFunction("F1Quiver", "clip:vnode;filter:int[];morph:int:opt;custom:int:opt;test:int:opt;strow:int:opt;nrows:int:opt;gamma:float:opt;", clipOut, f1quiverCreate, 0, plugin);
    vspapi->registerFunction("F1QClean", "clip:vnode;span:int:opt;fromf:int:opt;upto:int:opt;", clipOut, f1qcleanCreate, 0, plugin);
    vspapi->registerFunction("F1QLimit", "clip:vnode;span:int:opt;limit:int:opt;freqs:int[];", clipOut, f1qlimitCreate, 0, plugin);
    vspapi->registerFunction("F2Quiver", "clip:vnode;frad:int:opt;ham:int:opt;test:int:opt;morph:int:opt;gamma:float:opt;fspec:int[];", clipOut, f2quiverCreate, 0, plugin);
    vspapi->registerFunction("F2QLimit", "clip:vnode;grid:int:opt;inner:int:opt;warn:int:opt;fspec:int[];", clipOut, f2qlimitCreate, 0, plugin);
    vspapi->registerFunction("F2QBlur", "clip:vnode;line:int:opt;x:int:opt;y:int:opt;", clipOut, f2qblurCreate, 0, plugin);
    vspapi->registerFunction("F2QSharp", "clip:vnode;line:int:opt;wn:float:opt;x:int:opt;y:int:opt;frad:int:opt;ham:int:opt;scale:float:opt;rgb:int[]:opt;yuv:int[]:opt;", clipOut, f2qsharpCreate, 0, plugin);
    vspapi->registerFunction("F2QCorr", "clip:vnode;bclip:vnode;cx:int:opt;cy:int:opt;txt:int:opt;filename:data:opt;sf:int:opt;ef:int:opt;every:int:opt;", clipOut, f2qcorrCreate, 0, plugin);
    vspapi->registerFunction("F2QBokeh", "clip:vnode;clipb:vnode;grid:int:opt;thresh:float:opt;rgb:int[]:opt;yuv:int[]:opt;", clipOut, f2qbokehCreate, 0, plugin);

    vspapi->registerFunction("Rotate", "clip:vnode;bkg:vnode;angle:float;dinc:float:opt;lx:int:opt;wd:int:opt;ty:int:opt;ht:int:opt;axx:int:opt;axy:int:opt;intq:int:opt;", clipOut, rotateCreate, 0, plugin);
    vspapi->registerFunction("DeBarrel", "clip:vnode;abc:float[];method:int:opt;pin:int:opt;q:int:opt;test:int:opt;dots:int:opt;dim:float:opt;", clipOut, debarrelCreate, 0, plugin);
    vspapi->registerFunction("Reform", "clip:vnode;bkg:vnode;intq:int:opt;norm:int:opt;rect:float[]:opt;quad:float[];q2r:int:opt;", clipOut, reformCreate, 0, plugin);
    vspapi->registerFunction("Fisheye", "clip:vnode;method:int:opt;xo:int:opt;yo:int:opt;frad:int:opt;sqr:int:opt;rix:float:opt;fov:float:opt;test:int:opt;dim:float:opt;q:int:opt;dots:int:opt;", clipOut, fisheyeCreate, 0, plugin);

    vspapi->registerFunction("ColorBox", "format:int:opt;luma:int:opt;nbw:int:opt;nbh:int:opt;", clipOut, colorBoxCreate, 0, plugin);
    vspapi->registerFunction("Grid", "clip:vnode;lineint:int:opt;bold:int:opt;vbold:int:opt;color:int[]:opt;bcolor:int[]:opt;vbcolor:int[]:opt;style:int:opt;", clipOut, gridCreate, 0, plugin);
    vspapi->registerFunction("Pattern", "clip:vnode;type:int:opt;orient:int:opt;spk:int:opt;spike:float:opt;wl:int:opt;x:int:opt;y:int:opt;rad:int:opt;stat:int:opt;overlay:float:opt;bgr:int[]:opt;", clipOut, patternCreate, 0, plugin);
    vspapi->registerFunction("Jitter", "clip:vnode;type:int:opt;jmax:int:opt;dense:data:opt;wl:int:opt;stat:int:opt;speed:data:opt;", clipOut, jitterCreate, 0, plugin);
    vspapi->registerFunction("DeJitter", "clip:vnode;jmax:int:opt;wsyn:int:opt;thresh:float:opt;", clipOut, dejitterCreate, 0, plugin);
    vspapi->registerFunction("Bokeh", "clip:vnode;clipb:vnode;grid:int:opt;thresh:float:opt;rgb:int[]:opt;yuv:int[]:opt;", clipOut, bokehCreate, 0, plugin);
    vspapi->registerFunction("StepFilter", "clip:vnode;add:int:opt;boost:float:opt;segmenthor:int:opt;segmentvert:int:opt;limit:int:opt;", clipOut, stepfilterCreate, 0, plugin);
    vspapi->registerFunction("Circles", "clip:vnode;xo:int:opt;yo:int:opt;frad:int:opt;cint:int:opt;dots:int:opt;rgb:int[]:opt;dim:float:opt;", clipOut, circlesCreate, 0, plugin);
}
