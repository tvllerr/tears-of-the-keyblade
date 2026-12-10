"""Dev test (s324 logo; s324 loadlogo: bc4.py + logo_load.py) of astc4.py and logo_tears.py's own drawing, on made-up pictures (no game or KINGDOM HEARTS data):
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
import bc4  # noqa: E402
import logo_load  # noqa: E402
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


def test_bc4():
    """(s324 loadlogo) bc4.py: the two palette modes, flat blocks exact, a soft mask close, the decoder reads what it wrote"""
    p = bc4.palette(np.array([255, 10]), np.array([0, 250]))
    assert list(p[0]) == [255, 0, 219, 182, 146, 109, 73, 36], p[0]        # r0 > r1: 8 levels
    assert list(p[1]) == [10, 250, 58, 106, 154, 202, 0, 255], p[1]        # r0 <= r1: 6 levels + 0 + 255
    h, w = 23, 30                                                           # edge blocks
    yy, xx = np.mgrid[0:h, 0:w]
    for name, img in {"zero": np.zeros((h, w)), "flat": np.full((h, w), 77), "full": np.full((h, w), 255),
                      "disc": np.clip(255 - ((xx - 14) ** 2 + (yy - 11) ** 2) * 3, 0, 255),
                      "edge": np.where(xx > 13, 255, 0)}.items():
        img = img.astype(np.uint8)
        data = bc4.encode_image(img)
        assert len(data) == 8 * ((w + 3) // 4) * ((h + 3) // 4), name
        back = bc4.decode_image(data, w, h)
        err = np.abs(back.astype(int) - img)
        if name in ("zero", "flat", "full", "edge"):
            assert err.max() == 0, (name, err.max())
        assert err.mean() < 2 and err.max() <= 16, (name, err.mean(), err.max())
        assert bc4.encode_image(img) == data, "deterministic"


def test_load():
    """(s324 loadlogo) logo_load.py on made-up pictures: LoK's mask weighting, the glow model, the region rule (TotK's mask
    outside it), the outline as a change (no change = TotK's texels), changed blocks, the padding kept"""
    W, H = logo_load.W, logo_load.H
    rgba = np.zeros((2, 2, 4), np.uint8)
    rgba[0, 0] = (255, 255, 255, 255)
    rgba[0, 1] = (255, 255, 255, 128)
    rgba[1, 0] = (0, 0, 0, 255)
    m = logo_load.mask_of(rgba)
    assert abs(m[0, 0] - 1) < 1e-12 and abs(m[0, 1] - 128 / 255) < 1e-12 and m[1, 0] == 0 and m[1, 1] == 0, m
    a, p = logo_load.glow_model(np.zeros((40, 40)))
    assert a.max() == 0 and p.max() == 0, "no mask, no glow"
    mm = np.zeros((40, 40))
    mm[15:25, 15:25] = 1
    a, p = logo_load.glow_model(mm)
    assert (a[15:25, 15:25] == 1).all() and (p[15:25, 15:25] == 0).all(), "the mask black and opaque"
    assert a[20, 12] > a[20, 8] > a[20, 4] > 0 and np.allclose(a[mm == 0], p[mm == 0]), "a white glow fading out"
    old = np.zeros((H, W, 4), np.uint8)
    new = old.copy()
    new[100:110, 50:60] = (255, 255, 255, 255)
    sword = np.zeros((H, W), bool)
    sword[20:30, 200:210] = True
    old_m8 = np.full((H, W), 9, np.uint8)
    m8, region = logo_load.make_mask(old_m8, old, new, sword)
    assert (m8[100:110, 50:60] == 255).all() and (m8[20:30, 200:210] == 0).all(), "inside the region: the new picture"
    assert region[98, 55] and not region[97, 55] and region[25, 198] and not region[25, 197], "grown by 2"
    assert (m8[~region] == 9).all(), "outside: TotK's own mask"
    old_o = np.zeros((H, W, 4), np.uint8)
    old_o[..., 3] = (np.arange(W)[None, :] % 251).astype(np.uint8)
    old_o[..., :3] = 200
    same = logo_load.make_outline(old_o, old_m8, old_m8)
    assert (same == old_o).all(), "no change: TotK's outline exactly"
    o8 = logo_load.make_outline(old_o, old_m8, m8)
    ch = logo_load.changed_blocks(o8, old_o)
    assert ch[26, 13] and not ch[0, 0] and not ch[74, 82], "only blocks near the change"
    # an outline that IS the model of its mask (as TotK's is, within 0.004): the change gives the model of the new mask
    ma, mp = logo_load.glow_model(old_m8 / 255.0)
    mo = np.dstack([np.where(ma > 0, mp / np.maximum(ma, 1e-9), 0)] * 3 + [ma])
    mo = np.clip(np.round(mo * 255), 0, 255).astype(np.uint8)
    o8 = logo_load.make_outline(mo, old_m8, m8)
    assert o8[104, 54, 3] == 255 and o8[104, 54, :3].max() <= 1, ("the new mask texel: black, opaque", o8[104, 54])
    assert o8[104, 47, 3] > 60 and o8[104, 47, :3].min() > 200 and o8[104, 47, 3] > o8[104, 43, 3], (
        "beside it: the white glow, fading out", o8[104, 47], o8[104, 43])
    hb, wb = (H + 3) // 4, (W + 3) // 4
    raw = bytes((k * 31 + 7) & 0xFF for k in range(logo_load.MASK[2]))
    lin = logo_load.swz.deswizzle(raw, wb, hb, 8, 3).reshape(hb, wb, 8)
    assert logo_load.reswizzle(raw, lin, 8, 3) == raw, "same blocks: the same bytes, padding included"


def main():
    test_ise()
    test_codec()
    test_draw()
    test_bc4()
    test_load()
    print("test_logo_tears: OK")


if __name__ == "__main__":
    main()
