"""Functional smoke tests for the autoloaded VCM VapourSynth API v4 plugin."""
import vapoursynth as vs
import numpy as np
import tempfile
from pathlib import Path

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


def test_histogram_endpoints_tables_and_windows():
    for fmt, peak, neutral in ((vs.YUV444P8, 255, 128),
                               (vs.YUV444P10, 1023, 512),
                               (vs.YUV444P16, 65535, 32768),
                               (vs.YUV444PS, 1.0, 0.0)):
        src = core.std.BlankClip(width=203, height=207, format=fmt,
                                 color=[peak / 2 if fmt == vs.YUV444PS else peak // 2,
                                        neutral, neutral], length=1)
        reference = core.std.BlankClip(src, color=[peak, neutral, neutral])
        black_reference = core.std.BlankClip(src, color=[0, neutral, neutral])
        for window in (0, 1):
            equalized = core.vcm.Hist(src, window=window).get_frame(0)
            matched = core.vcm.Hist(src, type=2, clipm=reference,
                                    window=window).get_frame(0)
            for frame in (equalized, matched):
                assert np.all(np.asarray(frame[0]) == peak)
                for plane in (1, 2):
                    assert np.all(np.asarray(frame[plane]) == neutral)
            white = core.vcm.Hist(reference, type=2, clipm=reference,
                                  window=window).get_frame(0)
            assert np.all(np.asarray(white[0]) == peak)
            black = core.vcm.Hist(src, type=2, clipm=black_reference,
                                  window=window).get_frame(0)
            assert np.all(np.asarray(black[0]) == 0)

    ramp = core.std.BlankClip(width=256, height=16, format=vs.YUV444P8,
                              color=[0, 128, 128], length=1)

    def fill_ramp(n, f):
        result = f.copy()
        np.asarray(result[0])[:] = np.arange(256, dtype=np.uint8)
        return result

    ramp = core.std.ModifyFrame(ramp, ramp, fill_ramp)
    levels = np.linspace(0.0, 100.0, 256)
    source_cdf = np.arange(1, 257) / 256.0
    for mode, table in ((3, [0, 0, 40, 100, 75, 25, 100, 0]),
                         (4, [0, 0, 25, 10, 75, 80, 100, 100]),
                         (4, [10, 25, 70, 75, 90, 100]),
                         (4, [0, 0, 100, 50])):
        x, y = table[::2], table[1::2]
        if mode == 3:
            target_cdf = np.cumsum(np.interp(levels, x, y))
        else:
            if x[0] > 0:
                x, y = [0] + x, [0] + y
            if x[-1] < 100:
                x, y = x + [100], y + [100]
            target_cdf = np.interp(levels, x, y)
        target_cdf /= target_cdf[-1]
        expected = np.searchsorted(target_cdf, source_cdf).clip(0, 255)
        actual = np.asarray(core.vcm.Hist(ramp, type=mode, table=table).get_frame(0)[0])
        assert np.max(np.abs(actual.astype(int) - expected)) <= 1

    # Different reference depths must use their own histogram allocation.
    for source_fmt, source_peak in ((vs.YUV444P8, 255), (vs.YUV444P16, 65535)):
        src = core.std.BlankClip(width=32, height=32, format=source_fmt, length=1)
        for reference_fmt, reference_peak in ((vs.YUV444P8, 255),
                                               (vs.YUV444P16, 65535),
                                               (vs.YUV444PS, 1.0)):
            ref = core.std.BlankClip(width=32, height=32, format=reference_fmt,
                                     color=[reference_peak, 0, 0], length=1)
            result = core.vcm.Hist(src, type=2, clipm=ref).get_frame(0)
            assert np.all(np.asarray(result[0]) == source_peak)

    for mode in (3, 4):
        try:
            core.vcm.Hist(ramp, type=mode, table=[0, 0, 100, 0])
        except vs.Error:
            pass
        else:
            raise AssertionError("Hist accepted a table with no population")

    half_format = core.query_video_format(vs.YUV, vs.FLOAT, 16, 0, 0).id
    half = core.std.BlankClip(width=32, height=32, format=half_format, length=1)
    for clip, options in ((half, {}), (ramp, {"type": 2, "clipm": half})):
        try:
            core.vcm.Hist(clip, **options)
        except vs.Error:
            pass
        else:
            raise AssertionError("Hist accepted unsupported half-float samples")


def test_neural_training_and_weight_files():
    src = core.std.BlankClip(width=128, height=128, format=vs.GRAY8,
                             color=[96], length=1)

    def expect_error(operation):
        try:
            operation()
        except vs.Error:
            return
        raise AssertionError("Neural accepted invalid input")

    trained = core.vcm.Neural(src, tclip=src, iter=1)
    assert np.asarray(trained.get_frame(0)[0]).shape == (128, 128)
    for fmt in (vs.RGB24, vs.YUV420P10, vs.GRAYS):
        training = core.std.BlankClip(width=128, height=128, format=fmt, length=1)
        assert core.vcm.Neural(training, tclip=training, iter=1).get_frame(0).width == 128
    smaller = core.std.BlankClip(src, width=32, height=32)
    expect_error(lambda: core.vcm.Neural(src, tclip=smaller, iter=1))
    expect_error(lambda: core.vcm.Neural(src, tclip=src, tlx=120, trx=10,
                                        tty=120, tby=10, iter=1))
    expect_error(lambda: core.vcm.Neural(src, tclip=src, xpts=2**32 - 1,
                                        ypts=2**32 - 1, iter=1))
    expect_error(lambda: core.vcm.Neural(src, tclip=src, xpts=121,
                                        ypts=1, iter=1))

    def fail_frame(n, f):
        raise vs.Error("injected training frame failure")

    failing = core.std.ModifyFrame(src, src, fail_frame)
    expect_error(lambda: core.vcm.Neural(src, tclip=failing, iter=1))
    expect_error(lambda: core.vcm.Neural(failing, tclip=src, iter=1))

    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "weights.txt"
        saved = core.vcm.Neural(src, tclip=src, txt="save", fname=str(path), iter=1)
        assert saved.get_frame(0).width == 128
        loaded = core.vcm.Neural(src, txt="read", fname=str(path))
        assert loaded.get_frame(0).height == 128
        header = "vcMod_Neural_xpts_ypts_inodes_and_Weights\nGREY bitdepth 8\n3 3 10\nbias 1\n"
        # A center-only kernel supplies a known, exact result for file loading.
        weights = [0, 0, 0, 0, 1, 0, 0, 0, 0, 0]
        valid = header + " ".join(map(str, weights))
        path.write_text(valid)
        result = core.vcm.Neural(src, txt="read", fname=str(path)).get_frame(0)
        assert np.all(np.asarray(result[0]) == 96)
        for invalid in ("", header, header + "0 " * 9,
                        header + "0 " * 9 + "invalid", header + "0 " * 9 + "nan",
                        valid.replace("bias", "wrong"), valid.replace("GREY", "RGB"),
                        valid.replace("bitdepth 8", "bitdepth 16"),
                        valid.replace("3 3 10", "2147483647 2147483647 10"),
                        valid.replace("3 3 10", "-3 -3 10"), "x" * 1024):
            path.write_text(invalid)
            expect_error(lambda: core.vcm.Neural(src, txt="read", fname=str(path)))
        expect_error(lambda: core.vcm.Neural(src, tclip=src, txt="save",
                                            fname=str(Path(directory) / "missing" / "weights"), iter=1))

    # Required arguments are validated by VapourSynth before the create callback.
    expect_error(lambda: core.vcm.Rotate(src, src))
    for name, options in (("F1QClean", {}), ("F1QLimit", {"freqs": [100]})):
        assert getattr(core.vcm, name)(src, **options).get_frame(0).width == 128


if __name__ == "__main__":
    test_plugin_loaded()
    test_non_fftw_filters()
    test_geometry_defaults_and_borders()
    test_dejitter_defaults_and_chroma()
    test_sharp_default_planes()
    print("Geometry, DeJitter and FFTW plane-default regressions PASSED.")
    test_histogram_endpoints_tables_and_windows()
    print("Histogram endpoint, table, window and reference-depth regressions PASSED.")
    test_neural_training_and_weight_files()
    print("Neural training, failure and weight-file regressions PASSED.")
