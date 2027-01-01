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
        np.testing.assert_array_equal(np.asarray(saved.get_frame(0)[0]),
                                      np.asarray(loaded.get_frame(0)[0]))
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


def test_spatial_computation_and_plane_selection():
    src = core.std.BlankClip(width=40, height=42, format=vs.GRAYS,
                             color=[0.0], length=1)

    def impulse(n, f):
        result = f.copy()
        np.asarray(result[0])[20, 20] = 1.0
        return result

    src = core.std.ModifyFrame(src, src, impulse)
    blurred = np.asarray(core.vcm.GBlur(src, ksize=3, sd=1.0).get_frame(0)[0])
    np.testing.assert_allclose(blurred[19:22, 19:22],
                               blurred[19:22, 19:22][::-1, ::-1], atol=1e-7, rtol=0)
    assert np.count_nonzero(blurred) == 9
    for kind in (1, 2, 3):
        result = np.asarray(core.vcm.MBlur(src, type=kind, x=2, y=1).get_frame(0)[0])
        assert np.isfinite(result).all()
        np.testing.assert_array_equal(result[18:23, 18:23], result[18:23, 18:23][::-1, ::-1])
        assert abs(float(result.sum()) - 1.0) < 1e-6

    rgb = core.std.BlankClip(width=64, height=64, format=vs.RGB24,
                             color=[96, 96, 96], length=1)

    def noisy_rgb(n, f):
        result = f.copy()
        for plane in range(3):
            np.asarray(result[plane])[32, 32] = 255
            np.asarray(result[plane])[31, 31] = 0
        return result

    rgb = core.std.ModifyFrame(rgb, rgb, noisy_rgb)
    for name, options in (("Median", {"plane": [1, 0, 0]}),
                           ("F2QSharp", {"rgb": [1, 0, 0]})):
        frame = getattr(core.vcm, name)(rgb, **options).get_frame(0)
        assert not np.array_equal(np.asarray(frame[0]), np.asarray(rgb.get_frame(0)[0]))
        for plane in (1, 2):
            np.testing.assert_array_equal(np.asarray(frame[plane]), np.asarray(rgb.get_frame(0)[plane]))

    for fmt, peak in ((vs.GRAY8, 255), (vs.GRAY16, 65535)):
        for level in (0, peak):
            flat = core.std.BlankClip(width=32, height=32, format=fmt,
                                      color=[level], length=1)
            for name in ("SaltPepper", "Veed"):
                frame = getattr(core.vcm, name)(flat).get_frame(0)
                assert np.all(np.asarray(frame[0]) == level), (name, fmt, level)

    for add in (0, 1):
        for segments in ((0, 0), (17, 0), (17, 16), (16, 16)):
            flat = core.std.BlankClip(width=64, height=64, format=vs.GRAY16,
                                      color=[1000], length=1)
            result = core.vcm.StepFilter(flat, add=add, boost=2.0,
                                         segmenthor=segments[0], segmentvert=segments[1]).get_frame(0)
            rows = np.asarray(result[0])
            active = rows if segments[1] == 0 else rows[8:57]
            assert np.all(active == 2000), (add, segments, np.unique(active))
        black = core.std.BlankClip(flat, color=[0])
        assert np.all(np.asarray(core.vcm.StepFilter(black, add=add).get_frame(0)[0]) == 0)

    # Boundary reference rectangles are valid, including the full source frame.
    assert core.vcm.Variance(flat, lx=0, ty=0, wd=64, ht=64).get_frame(0).width == 64


def test_generators_and_segmentation_edges():
    for size in (1, 8, 33, 65):
        src = core.std.BlankClip(width=size, height=size, format=vs.GRAY8,
                                 color=[128], length=3)
        for style in (0, 1, 2):
            assert core.vcm.Grid(src, style=style).get_frame(0).width == size
        for kind in (1, 2):
            clip = core.vcm.Jitter(src, type=kind, stat=1)
            np.testing.assert_array_equal(np.asarray(clip.get_frame(0)[0]), np.asarray(clip.get_frame(2)[0]))
        assert core.vcm.Jitter(src).get_frame(0).width == size
        for kind in (3, 4, 5):
            assert core.vcm.Pattern(src, type=kind).get_frame(0).height == size

    rgb = core.std.BlankClip(width=128, height=128, format=vs.RGB24, color=[0, 0, 0], length=1)
    red = core.vcm.Pattern(rgb, type=1, x=64, y=64, bgr=[0, 0, 255]).get_frame(0)
    assert [np.asarray(red[p])[64, 64] for p in range(3)] == [255, 0, 0]
    red = core.vcm.Circles(rgb, rgb=[255, 0, 0]).get_frame(0)
    assert np.any(np.asarray(red[0]) == 255)
    assert not np.any(np.asarray(red[2]))
    sub = core.std.BlankClip(width=128, height=128, format=vs.YUV420P10, length=1)
    assert core.vcm.Circles(sub).get_frame(0).width == 128
    for fmt in (vs.YUV444P8, vs.YUV420P10, vs.YUV444PS):
        frame = core.vcm.ColorBox(format=fmt, nbw=11, nbh=11).get_frame(0)
        assert frame.width == 640
        assert np.isfinite(np.asarray(frame[1])).all()

    flat = core.std.BlankClip(width=64, height=64, format=vs.GRAYS, color=[1.0], length=1)
    odd_wavelength = core.vcm.Pattern(flat, type=3, wl=5, x=32, y=32, overlay=0.5).get_frame(0)
    rows, columns = np.indices((64, 64))
    phase = (((rows - 32) ** 2 + (columns - 32) ** 2) // (5 * 5 // 4)) % 5
    expected = 1.0 - (1.0 + np.cos(2 * np.pi * phase / 5)) * 0.25
    np.testing.assert_allclose(np.asarray(odd_wavelength[0]), expected, atol=1e-7, rtol=0)

    for fmt, size in ((vs.GRAY8, 33), (vs.YUV420P10, 34), (vs.GRAYS, 33)):
        src = core.std.BlankClip(width=size, height=size, format=fmt, length=1)
        assert core.vcm.Amp(src, sh=[0, 0, 0], sm=[1, 1, 1]).get_frame(0).width == size
    src = core.std.BlankClip(width=9, height=9, format=vs.GRAYS, length=1)

    def with_nan(n, f):
        result = f.copy()
        np.asarray(result[0])[4, 4] = np.nan
        return result

    nonfinite = core.std.ModifyFrame(src, src, with_nan)
    assert core.vcm.Amp(nonfinite, sh=[0], sm=[1]).get_frame(0).width == 9


def test_additional_geometry_and_frequency_paths():
    src = core.std.BlankClip(width=128, height=128, format=vs.YUV420P10,
                             color=[512, 256, 768], length=3)
    background = core.std.BlankClip(src, color=[0, 512, 512])
    quad = [0.0, 0.0, 1.0, 0.0, 1.0, 1.0, 0.0, 1.0]
    for quality in range(4):
        result = core.vcm.Reform(src, background, quad=quad, intq=quality).get_frame(0)
        for plane, expected in enumerate((512, 256, 768)):
            assert np.all(np.asarray(result[plane]) == expected), (quality, plane)
    frequency_blur = core.vcm.F2QBlur(src, x=2, y=1).get_frame(0)
    assert frequency_blur.width == 128
    for plane in range(3):
        assert np.isfinite(np.asarray(frequency_blur[plane])).all()
    for fmt, colors, border in (
        (vs.YUV444P16, [32768, 16384, 49152], [4096, 32768, 32768]),
        (vs.YUV444PS, [0.5, -0.25, 0.25], [0.0, 0.0, 0.0]),
    ):
        fish = core.std.BlankClip(width=256, height=256, format=fmt, color=colors, length=1)
        for origin in ({}, {"xo": 0, "yo": 0}):
            result = core.vcm.Fisheye(fish, frad=64, q=4, **origin).get_frame(0)
            for plane in range(3):
                assert np.isfinite(np.asarray(result[plane])).all()
                if not origin:
                    assert np.all(np.asarray(result[plane])[0] == border[plane])
    src = core.std.BlankClip(src, format=vs.YUV444PS, color=[0.5, -0.25, 0.25])
    result = core.vcm.F1QClean(src).get_frame(0)
    for plane, expected in enumerate((0.5, -0.25, 0.25)):
        np.testing.assert_allclose(np.asarray(result[plane]), expected, atol=1e-6)
    sharp = core.std.BlankClip(src, format=vs.RGB24, color=[100, 100, 100])
    blur = core.std.BlankClip(sharp, color=[20, 30, 40])
    for name in ("Bokeh", "F2QBokeh"):
        for grid in (3, 15, 16):
            result = getattr(core.vcm, name)(sharp, blur, grid=grid).get_frame(0)
            for plane, expected in enumerate((20, 30, 40)):
                assert np.all(np.asarray(result[plane]) == expected), (name, grid, plane)
    f1 = core.vcm.F1Quiver(src, filter=[0, 100, 512, 1], test=1, strow=120)
    assert f1.get_frame(0).width == 128
    for test in (0, 1):
        for ham in (0, 1):
            assert core.vcm.F2Quiver(src, fspec=[1, 2, 100, 200, 2], test=test, ham=ham).get_frame(0).height == 128
    assert core.vcm.F2QLimit(src, fspec=[100, 100, 50]).get_frame(0).width == 128
    with tempfile.TemporaryDirectory() as directory:
        correlation = core.vcm.F2QCorr(src, src, txt=1, filename=str(Path(directory) / "shifts.txt"))
        try:
            for frame in (2, 0, 1):
                assert correlation.get_frame(frame).width == 128
        finally:
            del correlation
        assert " n 0\t" in (Path(directory) / "shifts.txt").read_text()


def test_parameter_and_format_validation():
    src = core.std.BlankClip(width=128, height=128, format=vs.YUV444P8, length=1)
    for value in (float("nan"), float("inf"), -float("inf")):
        cases = (
            ("Fan", {"plus": value}), ("Fan", {"minus": value}),
            ("GBlur", {"sd": value}), ("Mean", {"tol": value}),
            ("StepFilter", {"boost": value}), ("DeJitter", {"thresh": value}),
            ("Circles", {"dim": value}), ("Pattern", {"type": 3, "overlay": value}),
            ("Rotate", {"bkg": src, "angle": value}),
            ("DeBarrel", {"abc": [value, 0.0, 0.0]}),
            ("Fisheye", {"fov": value}),
            ("Bokeh", {"clipb": src, "thresh": value}),
            ("F2QBokeh", {"clipb": src, "thresh": value}),
            ("F2QSharp", {"wn": value}),
        )
        for name, options in cases:
            try:
                getattr(core.vcm, name)(src, **options)
            except vs.Error:
                pass
            else:
                raise AssertionError((name, "accepted nonfinite parameter", options))

    # Tolerances use the documented fractional range at the public entry point.
    assert core.vcm.Fan(src, plus=0.03, minus=0.04).get_frame(0).width == 128
    half_format = core.query_video_format(vs.YUV, vs.FLOAT, 16, 0, 0).id
    half = core.std.BlankClip(src, format=half_format)
    for name, options in (
        ("GBlur", {}), ("MBlur", {}), ("Median", {}), ("SaltPepper", {}),
        ("Veed", {}), ("Fan", {}), ("Variance", {"lx": 0, "ty": 0, "wd": 32, "ht": 32}),
        ("F2QSharp", {}), ("F2QCorr", {"bclip": half}),
    ):
        try:
            getattr(core.vcm, name)(half, **options)
        except vs.Error:
            pass
        else:
            raise AssertionError((name, "accepted unsupported half-float samples"))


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
    test_spatial_computation_and_plane_selection()
    test_generators_and_segmentation_edges()
    test_additional_geometry_and_frequency_paths()
    test_parameter_and_format_validation()
    print("Full-source review regression checks PASSED.")
