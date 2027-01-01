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


def test_geometry_defaults_and_borders():
    src = core.std.BlankClip(width=256, height=256, format=vs.YUV444P8,
                             color=[96, 80, 160], length=1)
    for origin in ({}, {"xo": 0, "yo": 0}):
        frame = core.vcm.Fisheye(src, frad=64, test=1, **origin).get_frame(0)
        assert frame.width == 256 and frame.height == 256
        for quality in range(1, 5):
            frame = core.vcm.Fisheye(src, frad=64, q=quality, **origin).get_frame(0)
            assert frame.width > 0 and frame.height > 0
    quad = [0.0, 0.0, 1.0, 0.0, 1.0, 1.0, 0.0, 1.0]
    default_rect = core.vcm.Reform(src, src, quad=quad).get_frame(0)
    explicit_rect = core.vcm.Reform(src, src, quad=quad,
                                   rect=[0.0, 0.0, 1.0, 1.0]).get_frame(0)
    for plane in range(3):
        np.testing.assert_array_equal(np.asarray(default_rect[plane]),
                                      np.asarray(explicit_rect[plane]))
    for size in (256, 257):
        clip = core.std.BlankClip(src, width=size, height=size, color=[96, 80, 160])
        result = core.vcm.DeBarrel(clip, abc=[0.0, 0.0, 0.0]).get_frame(0)
        for plane, value in enumerate((96, 80, 160)):
            assert np.all(np.asarray(result[plane]) == value)


def test_dejitter_defaults_and_chroma():
    for fmt, peak, neutral in ((vs.YUV444P8, 255, 128),
                               (vs.YUV444P10, 1023, 512),
                               (vs.YUV444P16, 65535, 32768)):
        src = core.std.BlankClip(width=256, height=16, format=fmt,
                                 color=[peak, neutral // 2, neutral // 2], length=1)

        def add_leading_black(n, f):
            result = f.copy()
            np.asarray(result[0])[:, :5] = 0
            return result

        src = core.std.ModifyFrame(src, src, add_leading_black)
        default = core.vcm.DeJitter(src, wsyn=0).get_frame(0)
        explicit = core.vcm.DeJitter(src, jmax=40, wsyn=0).get_frame(0)
        for plane in range(3):
            np.testing.assert_array_equal(np.asarray(default[plane]),
                                          np.asarray(explicit[plane]))
        assert np.all(np.asarray(default[0])[:, :-5] == peak)
        assert np.all(np.asarray(default[0])[:, -5:] == 0)
        for plane in (1, 2):
            assert np.all(np.asarray(default[plane])[:, -5:] == neutral)

    narrow = core.std.BlankClip(width=16, height=16, format=vs.YUV444P8,
                                color=[255, 64, 192], length=1)

    def add_narrow_leading_black(n, f):
        result = f.copy()
        np.asarray(result[0])[:, :2] = 0
        return result

    narrow = core.std.ModifyFrame(narrow, narrow, add_narrow_leading_black)
    frame = core.vcm.DeJitter(narrow, jmax=4, wsyn=40).get_frame(0)
    for plane, value in enumerate((0, 128, 128)):
        assert np.all(np.asarray(frame[plane]) == value)


def test_sharp_default_planes():
    for fmt, keyword, planes in ((vs.RGB24, "rgb", [1, 1, 1]),
                                  (vs.YUV444P8, "yuv", [1, 0, 0])):
        src = core.std.BlankClip(width=64, height=64, format=fmt,
                                 color=[96, 96, 96], length=1)

        def add_impulse(n, f):
            result = f.copy()
            for plane in range(3):
                np.asarray(result[plane])[32, 32] = 192
            return result

        src = core.std.ModifyFrame(src, src, add_impulse)
        default = core.vcm.F2QSharp(src).get_frame(0)
        explicit = core.vcm.F2QSharp(src, **{keyword: planes}).get_frame(0)
        for plane in range(3):
            np.testing.assert_array_equal(np.asarray(default[plane]),
                                          np.asarray(explicit[plane]))
        assert not np.array_equal(np.asarray(default[0]), np.asarray(src.get_frame(0)[0]))


if __name__ == "__main__":
    test_plugin_loaded()
    test_non_fftw_filters()
    test_geometry_defaults_and_borders()
    test_dejitter_defaults_and_chroma()
    test_sharp_default_planes()
    print("Geometry, DeJitter and FFTW plane-default regressions PASSED.")
