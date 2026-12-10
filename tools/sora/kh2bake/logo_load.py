"""(s324 loadlogo) Tears of the Keyblade's LOADING-screen logo, the way Legend of Kairi swaps BotW's loading logo (sw-a41 s135 /
sorabuild logo_build.py build_l2d: the loading mask Logo2D_00^d made from the new title logo, the Keyblade weighted by
luminance). Called by logo_tears.py after the title logo (same run, same art); nothing of it shipped.

TotK 1.4.3's loading screen (blyt/LoadingFade_00, panes N_LogoGauge_EN > P_LogoOutlineEN_00 > P_LogoEN_00) draws the western
logo from two 330x297 textures of timg/__Combined.bntx, on the same texel grid as the title's Logo_EN_S_Full_00^w (measured s324):
  Logo_EN_S_00^s       BC4 (0x1d01), block height 8, 90112 bytes: the logo's mask, which the screen fills as its gauge;
  Logo_EN_S_Outline^w  ASTC 4x4 sRGB (0x2d06), block height 8, 172032 bytes: the logo in black over a soft white glow.
Both are byte-identical in the Title and Common archives and in every romfs-patches* Common of the port (s324).

What this makes (both from the new title texels `new`, TotK's `old`, the sword's texels `sword` of logo_tears.compose):
  - the mask: LoK's build_l2d weighting, alpha * clip(lum / 0.95)^0.6 (no warp or blur: same grid), wherever the title changed
    (the sword, the Keyblade, the Z's bars, EYBLADE: REGION = those texels grown by 2); TotK's own mask everywhere else;
  - the outline: our fitted model of it (outline = the mask in black over a white glow clip(GLOW_GAIN * gauss(mask,
    GLOW_SIGMA)); on TotK's own mask it is within 0.004 of the real texture, mean over all texels, s324) applied as a CHANGE:
    TotK's outline + model(new mask) - model(TotK's mask), so every texel the change does not reach stays TotK's.
  - Only blocks whose texels changed are encoded again; every other block keeps TotK's bytes.
The decoded originals are checked against their SHA-256 (TotK 1.4.3), so every player gets the same textures.
"""
import hashlib
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "sorabuild", "logo"))      # Legend of Kairi's logo tools (the copy; read only)
import numpy as np  # noqa: E402

import astc4  # noqa: E402
import bc4  # noqa: E402
import bntx  # noqa: E402
import ndi_lite as ndi  # noqa: E402
import sarc  # noqa: E402
import swz  # noqa: E402

W, H = 330, 297
MASK = ("Logo_EN_S_00^s", 0x1D01, 90112)            # name, format, bytes (= runtime/sora_logo.h)
OUTLINE = ("Logo_EN_S_Outline^w", 0x2D06, 172032)
# sha256 of the decoded originals (mask: 330x297 L8; outline: 330x297x4 RGBA8), TotK 1.4.3, measured s324
MASK_SHA = "0bf7b40539521ff11765a0e97e37999357b90ca8b2c80e79715aac500953de3d"
OUTLINE_SHA = "157b4e3be495c1b79636fd16b02536062b5a18412465d61d841b72f8f42574b7"
GLOW_SIGMA, GLOW_GAIN = 4.25, 2.0                   # our fit on TotK's mask + outline (s324)
GROW = 2                                            # REGION = the changed texels grown by this many (4-neighbour) steps


def sha256(b):
    return hashlib.sha256(b).hexdigest()


def textures(arc):
    """-> {name: (absolute byte offset of its data, texture dict)} for MASK and OUTLINE, checked to be TotK 1.4.3's layout"""
    ents = sarc.parse(arc)[0]
    hit = [e for e in ents if e[0] == "timg/__Combined.bntx"]
    if not hit:
        raise ValueError("no timg/__Combined.bntx")
    _, bo, bs = hit[0]
    tex = {t["name"]: t for t in bntx.textures(arc[bo:bo + bs])}
    out = {}
    for name, fmt, size in (MASK, OUTLINE):
        t = tex.get(name)
        if not t or (t["w"], t["h"], t["fmt"], t["imgsz"], t["mips"]) != (W, H, fmt, size, 1):
            raise ValueError("%s is not TotK 1.4.3's texture (%s)" % (name, t and (t["w"], t["h"], hex(t["fmt"]), t["imgsz"])))
        out[name] = (bo + t["offs"][0], t)
    return out


def blocks_of(arc, at, t, bpb):
    wb, hb = (W + 3) // 4, (H + 3) // 4
    raw = arc[at:at + t["imgsz"]]
    lin = swz.deswizzle(raw, wb, hb, bpb, t["blk"])
    if swz.swizzle(lin, wb, hb, bpb, t["blk"]) != raw:
        raise ValueError("%s: block-linear round trip" % t["name"])
    return lin.reshape(hb, wb, bpb)


def reswizzle(raw, blocks, bpb, blk):
    """TotK's texture bytes raw with the (hb, wb, bpb) blocks written into their block-linear places (the padding past the
    picture keeps TotK's bytes)"""
    hb, wb = blocks.shape[:2]
    off, size = swz.layout(wb, hb, bpb, blk)
    out = np.frombuffer(raw, np.uint8).copy()
    assert len(out) == size
    out[off] = blocks.reshape(hb, wb * bpb)
    return out.tobytes()


def mask_of(rgba):
    """LoK's build_l2d weighting (sorabuild logo_build.py): alpha * clip(lum / 0.95, 0, 1) ** 0.6, 0..1"""
    im = rgba.astype(np.float64) / 255
    lum = im[..., 0] * .3 + im[..., 1] * .59 + im[..., 2] * .11
    return im[..., 3] * np.clip(lum / 0.95, 0, 1) ** 0.6


def glow_model(m):
    """the outline texture as our model sees it: m (0..1) in black over a white glow -> (alpha, premultiplied grey) 0..1"""
    g = np.clip(GLOW_GAIN * ndi.gaussian(m, GLOW_SIGMA), 0, 1)
    return m + g * (1 - m), g * (1 - m)


def changed_blocks(a, b):
    """(hb, wb) bool: blocks of 4x4 texels where a and b (h, w[, c]) differ"""
    hb, wb = (H + 3) // 4, (W + 3) // 4
    d = a != b
    if d.ndim == 3:
        d = d.any(2)
    pad = np.zeros((hb * 4, wb * 4), bool)
    pad[:H, :W] = d
    return pad.reshape(hb, 4, wb, 4).any((1, 3))


def make_mask(old_m8, old, new, sword):
    region = sword | (old != new).any(2)
    for _ in range(GROW):
        region = ndi.dilate4(region)
    m8 = np.where(region, np.clip(np.round(mask_of(new) * 255), 0, 255), old_m8).astype(np.uint8)
    return m8, region


def make_outline(old_o, old_m8, new_m8):
    a0 = old_o[..., 3].astype(np.float64) / 255
    p0 = a0 * old_o[..., :3].astype(np.float64).mean(2) / 255
    an, pn = glow_model(new_m8.astype(np.float64) / 255)
    ao, po = glow_model(old_m8.astype(np.float64) / 255)
    a1 = np.clip(a0 + an - ao, 0, 1)
    p1 = np.clip(p0 + pn - po, 0, a1)
    grey = np.where(a1 > 0, p1 / np.maximum(a1, 1e-9), old_o[..., 0] / 255.0)
    out = np.dstack([grey, grey, grey, a1])
    out = np.clip(np.round(out * 255), 0, 255).astype(np.uint8)
    # a texel the change rounds away keeps TotK's own value exactly (its grey too)
    same = (np.abs(an - ao) < 0.5 / 255) & (np.abs(pn - po) < 0.5 / 255)
    out[same] = old_o[same]
    return out


def encode_bc4(m8, old_blocks, old_m8):
    ch = changed_blocks(m8, old_m8)
    new = np.frombuffer(bc4.encode_image(m8), np.uint8).reshape(old_blocks.shape)
    return np.where(ch[..., None], new, old_blocks), int(ch.sum())


def encode_astc(img, old_blocks, old_img):
    ch = changed_blocks(img, old_img)
    out = old_blocks.copy()
    hb, wb = ch.shape
    pad = np.zeros((hb * 4, wb * 4, 4), np.int64)
    pad[:H, :W] = img
    pad[H:, :W] = img[H - 1:H]
    pad[:, W:] = pad[:, W - 1:W]
    for j, i in zip(*np.nonzero(ch)):
        blk, _ = astc4.encode_block(pad[j * 4:j * 4 + 4, i * 4:i * 4 + 4].reshape(16, 4), True)
        out[j, i] = np.frombuffer(blk, np.uint8)
    return out, int(ch.sum())


def build(arc, old, new, sword):
    """arc: the unpacked Title archive; old / new: the title logo's texels (TotK's, ours), sword: the sword's texels (bool).
    -> dict(mask=swizzled bytes, outline=swizzled bytes, mask_img, outline_img, old_mask, old_outline, region, stats)"""
    tex = textures(arc)
    wb, hb = (W + 3) // 4, (H + 3) // 4
    at_m, tm = tex[MASK[0]]
    at_o, to = tex[OUTLINE[0]]
    mb = blocks_of(arc, at_m, tm, 8)
    ob = blocks_of(arc, at_o, to, 16)
    old_m8 = bc4.decode_blocks(mb.tobytes(), wb, hb)[:H, :W]
    if sha256(old_m8.tobytes()) != MASK_SHA:
        raise ValueError("%s decodes to other texels than TotK 1.4.3's (%s)" % (MASK[0], sha256(old_m8.tobytes())))
    old_o = astc4.decode_image(ob.tobytes(), W, H, True)
    if sha256(old_o.tobytes()) != OUTLINE_SHA:
        raise ValueError("%s decodes to other texels than TotK 1.4.3's (%s)" % (OUTLINE[0], sha256(old_o.tobytes())))
    m8, region = make_mask(old_m8, old, new, sword)
    o8 = make_outline(old_o, old_m8, m8)
    mblk, nm = encode_bc4(m8, mb, old_m8)
    oblk, no = encode_astc(o8, ob, old_o)
    msw = reswizzle(arc[at_m:at_m + MASK[2]], mblk, 8, tm["blk"])
    osw = reswizzle(arc[at_o:at_o + OUTLINE[2]], oblk, 16, to["blk"])
    assert len(msw) == MASK[2] and len(osw) == OUTLINE[2]
    return dict(mask=msw, outline=osw, mask_img=m8, outline_img=o8, old_mask=old_m8, old_outline=old_o, region=region,
                at=(at_m, at_o), stats=(nm, no))


def patch(arc, res):
    """the archive with both new textures (dev checks)"""
    at_m, at_o = res["at"]
    out = bytearray(arc)
    out[at_m:at_m + MASK[2]] = res["mask"]
    out[at_o:at_o + OUTLINE[2]] = res["outline"]
    return bytes(out)
