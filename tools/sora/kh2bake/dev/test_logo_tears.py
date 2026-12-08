"""Dev test (s324 logo) of astc4.py and logo_tears.py's own drawing, on made-up pictures (no game or KINGDOM HEARTS data):
the ASTC encoder's blocks decode (by the decoder port) to what it scored, the integer-sequence trits round-trip, the
polygon coverage, the Y and the narrowing. The decoder itself was checked bit for bit against runtime/tex_astc.c on TotK's own
logo textures (s324, dev only: S324_HELPER_LOGO.md).
    python tools/sora/kh2bake/dev/test_logo_tears.py      (numpy + Pillow: the bake kit's python or a dev python)"""
import os
import random
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import numpy as np  # noqa: E402

import astc4  # noqa: E402
import logo_tears  # noqa: E402


def premult_psnr(a, b):
    a, b = a.astype(np.float64), b.astype(np.float64)
    pa = np.concatenate([a[..., :3] * a[..., 3:] / 255, a[..., 3:]], 2)
    pb = np.concatenate([b[..., :3] * b[..., 3:] / 255, b[..., 3:]], 2)
    mse = ((pa - pb) ** 2).mean()
    return 99.0 if mse == 0 else 10 * np.log10(255 ** 2 / mse)


def test_ise():
    rnd = random.Random(5)
    for q in (astc4.QUANT_4, astc4.QUANT_8, 13, 19, astc4.QUANT_256):   # plain bits, QUANT_48 + QUANT_192 trits
        levels = len(astc4.CUNQ[q]) if q in astc4.CUNQ else (256 if q == astc4.QUANT_256 else len(astc4.WUNQ[q]))
        for n in (1, 3, 5, 8, 13):
            vals = [rnd.randrange(levels) for _ in range(n)]
            v, bits = astc4._ise_encode(vals, q)
            assert bits == astc4.ise_bitcount(n, q) or not astc4.Q_TRITS[q], (q, n, bits)
            assert astc4._ise_decode(v, 0, n, q) == vals, (q, vals)


def test_codec():
    h, w = 37, 42                      # not a multiple of 4: the edge blocks
    yy, xx = np.mgrid[0:h, 0:w]
    pics = {
        "clear": np.zeros((h, w, 4), np.uint8),
        "solid": np.full((h, w, 4), (200, 40, 90, 255), np.uint8),
        "grey ramp + alpha edge": np.dstack([np.full((h, w), 255)] * 3 + [np.clip((xx - 15) * 40, 0, 255)]).astype(np.uint8),
        "colour ramp": np.dstack([xx * 6, yy * 6, 255 - xx * 5, np.full((h, w), 255)]).clip(0, 255).astype(np.uint8),
        "colour + alpha disc": np.dstack([xx * 6, 120 + yy * 3, np.full((h, w), 60),
                                          np.clip(255 - ((xx - 20) ** 2 + (yy - 18) ** 2) * 2, 0, 255)]).clip(0, 255).astype(np.uint8),
    }
    for name, img in pics.items():
        blocks = astc4.encode_image(img, True)
        assert len(blocks) == 16 * ((w + 3) // 4) * ((h + 3) // 4)
        back = astc4.decode_image(blocks, w, h, True)
        p = premult_psnr(img, back)
        assert p > 33, (name, p)
        if name in ("clear", "solid"):
            assert (back == img).all(), name


def test_draw():
    sq = logo_tears.poly_cover([[(1, 1), (3, 1), (3, 3), (1, 3)]], 4, 4)
    assert abs(sq.sum() - 4.0) < 1e-9 and sq[1:3, 1:3].min() == 1.0 and sq[0].max() == 0
    half = logo_tears.poly_cover([[(0, 0), (2, 0), (2, 1.5), (0, 1.5)]], 2, 2)
    assert np.allclose(half, [[1, 1], [0.5, 0.5]])
    y = logo_tears.make_Y()
    assert y.shape == (logo_tears.SUB_ROWS[1] - logo_tears.SUB_ROWS[0] + 1, 13, 4)
    rows = np.nonzero(y[..., 3].max(1) > 0)[0]
    assert rows.min() == 191 - logo_tears.SUB_ROWS[0] and rows.max() <= 207 - logo_tears.SUB_ROWS[0], rows
    top = y[191 - logo_tears.SUB_ROWS[0] + 2, :, 3]
    assert top[:5].max() > 200 and top[9:12].max() > 100 and top[6:8].max() < 60, "two arms apart at the top"
    band = np.zeros((4, 10, 4))
    band[..., :3] = 255
    band[:, ::2, 3] = 255
    out = logo_tears.resample_x(band, 5)
    assert out.shape == (4, 5, 4) and np.allclose(out[..., 3], 127.5) and np.allclose(out[..., :3], 255)


def main():
    test_ise()
    test_codec()
    test_draw()
    print("test_logo_tears: OK")


if __name__ == "__main__":
    main()
