"""Functional smoke tests for the autoloaded VCM VapourSynth API v4 plugin."""
import vapoursynth as vs
import numpy as np

core = vs.core


def test_plugin_loaded():
    assert hasattr(core, "vcm"), "vcm plugin not autoloaded"
    expected = [
        "Amp", "Fan", "Hist", "Median", "GBlur", "MBlur", "Neural", "Variance",
        "SaltPepper", "Veed", "Mean",
        "F1Quiver", "F1QClean", "F1QLimit", "F2Quiver", "F2QLimit",
        "F2QBlur", "F2QSharp", "F2QCorr", "F2QBokeh",
        "Rotate", "DeBarrel", "Reform", "Fisheye",
        "ColorBox", "Grid", "Pattern", "Jitter", "DeJitter", "Bokeh",
        "StepFilter", "Circles",
    ]
    for name in expected:
        assert hasattr(core.vcm, name), f"Missing filter vcm.{name}"
    print(f"All {len(expected)} VCM filters registered under VapourSynth API v4.")


def test_non_fftw_filters():
    src = core.std.BlankClip(width=64, height=64, format=vs.YUV444P8,
                             color=[128, 128, 128], length=2)
    # ColorBox
    cb = core.vcm.ColorBox()
    f = cb.get_frame(0)
    assert f.width == cb.width and f.height == cb.height

    # GBlur
    gb = core.vcm.GBlur(src, ksize=3, sd=1.0)
    arr = np.asarray(gb.get_frame(0)[0])
    assert arr.shape == (64, 64) and np.allclose(arr, 128, atol=1)

    # Grid
    gr = core.vcm.Grid(src, lineint=16)
    arr_gr = np.asarray(gr.get_frame(0)[0])
    assert arr_gr.shape == (64, 64)

    # Mean
    mn = core.vcm.Mean(src, grid=3)
    arr_mn = np.asarray(mn.get_frame(0)[0])
    assert arr_mn.shape == (64, 64)

    # Rotate
    rt = core.vcm.Rotate(src, src, angle=45.0)
    arr_rt = np.asarray(rt.get_frame(0)[0])
    assert arr_rt.shape == (64, 64)

    # StepFilter
    sf = core.vcm.StepFilter(src)
    assert np.asarray(sf.get_frame(0)[0]).shape == (64, 64)

    # Circles
    ci = core.vcm.Circles(src)
    assert np.asarray(ci.get_frame(0)[0]).shape == (64, 64)

    print("Core non-FFTW VCM filter smoke tests PASSED.")


if __name__ == "__main__":
    test_plugin_loaded()
    test_non_fftw_filters()
