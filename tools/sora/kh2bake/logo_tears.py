"""(s324 logo) Tears of the Keyblade's title logo, made the way Legend of Kairi makes its KAIRI logo (sorabuild/logo/logo_build.py):
from the player's OWN files at install time, nothing of it shipped.

  python -E -P logo_tears.py <Title archive in> <texture out> <kbexport dir> [--sorabake <exe> --kh2 <dir> --dotnet <dir>]
                             [--load-mask <out> --load-outline <out>] [--arc <archive out>] [--preview <dir>]

(s324 loadlogo) --load-mask / --load-outline: also the loading screen's two logo textures from the same art (logo_load.py).

<Title archive in> = TotK 1.4.3's UI/LayoutArchive/Title.Product.140.Nin_NX_NVN.blarc, already zstd-decoded (the installer's
logo step does that, tools/sora/installer/logo.py). The title screen (blyt/Title_00) draws its western logo from the texture
Logo_EN_S_Full_00^w of timg/__Combined.bntx: 330x297, ASTC 4x4 sRGB (0x2d06), block-linear, 172032 bytes: "THE LEGEND OF ZELDA"
with the Master Sword through the Z, "TEARS OF THE KINGDOM" below. This writes the new texture's swizzled bytes (same size and
layout: LoK's Logo3DGameTitle_00.bin); totk.exe copies them over that texture in the layout archives at start (Common, the copy
the title screen draws, and Title: runtime/sora_logo.h). --arc also writes the archive with it, for dev checks.

What changes (LoK's recipe, logo_build.py build_title: keep the logo's own words, swap the sword for the Kingdom Key):
  - the Master Sword goes; the Z's bars it covered are filled from the bar beside them (each row: the letter's own texels left
    and right of the sword);
  - the Kingdom Key takes its place: KH2's W_EX010 from the player's own KINGDOM HEARTS (`sorabake kbexport W_EX010`), drawn by
    LoK's kbpaint.py (the same render, cel-shade and wear as the KAIRI logo), charm on top, on the sword's own axis and length,
    in front of the bars and behind the Z's diagonal, as the sword was;
  - KINGDOM becomes KEYBLADE: the big K stays; E, A and D are the subtitle's own letters (moved, like LoK's A); L is the E
    without its upper arms, B the R with a second bowl (its own, flipped) in place of its leg, and Y is drawn here (polygons in
    the subtitle's stroke widths: our art, like LoK's K / I / R letters). The word is narrowed a little to end where KINGDOM did.
Deterministic: integer texture data, float64 numpy, LoK's seeded kbpaint, our ASTC encoder (astc4.py, every block checked by its
decoder port). The decoded original is checked against its SHA-256 (TotK 1.4.3), so every player gets the same logo.
"""
import hashlib
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "sorabuild", "logo"))      # Legend of Kairi's logo tools (the copy; read only)
import numpy as np  # noqa: E402

import astc4  # noqa: E402
import bntx  # noqa: E402
import kbpaint  # noqa: E402
import ndi_lite as ndi  # noqa: E402
import sarc  # noqa: E402
import swz  # noqa: E402

TEX = "Logo_EN_S_Full_00^w"
W, H, FMT, IMGSZ = 330, 297, 0x2D06, 172032
# sha256 of the decoded original (330x297x4 RGBA8, row-major): TotK 1.4.3's texture, measured s324
ORIG_SHA = "e6ddb7bb2b2bc3bcde7b69236ce917abeb7fd3429cf84bf2ab8ba278a8562a9e"

# ---- our numbers, fitted on the original (texel coordinates; s324)
SWORD_BOX = (8, 102, 8, 268)        # x0, x1, y0, y1: everything of the Master Sword is inside
Z_ROWS = (86, 214)                  # the Z's rows: the sword's texels there become the Z's bar again (row fill)
Z_DIAG = (116, 180)                 # rows where the Z's diagonal is in front of the sword: the Keyblade goes behind it
SMALL_WHITE = 80                    # a white island smaller than this (texels) in SWORD_BOX is the blade's highlight
KB_TOP, KB_TIP = 14, 262            # the Keyblade's span: the sword's pommel .. tip
KB_S, KB_XS = float(os.environ.get("TEARS_LOGO_S", 1.6)), float(os.environ.get("TEARS_LOGO_XS", 1.15))   # kbpaint scale / width (dev knobs)
SUB_ROWS = (189, 212)               # the subtitle's rows (ZELDA's last AA row is 188)
WORD_X = (237, 320)                 # where INGDOM was (after the big K at 217..235) .. where ZELDA / KINGDOM end
LETTERS = {"E": (136, 148), "A": (149, 162), "R": (163, 178), "D": (273, 287)}   # the subtitle's own letters (x0, x1 incl.)
GAP = 1                             # columns between small capitals


def sha256(b):
    return hashlib.sha256(b).hexdigest()


def find_texture(arc):
    """-> (sarc entry offset of the bntx, its size, texture dict)"""
    ents = sarc.parse(arc)[0]
    hit = [e for e in ents if e[0] == "timg/__Combined.bntx"]
    if not hit:
        raise SystemExit("logo_tears: the Title archive has no timg/__Combined.bntx")
    _, bo, bs = hit[0]
    tex = {t["name"]: t for t in bntx.textures(arc[bo:bo + bs])}
    t = tex.get(TEX)
    if not t or (t["w"], t["h"], t["fmt"], t["imgsz"], t["mips"]) != (W, H, FMT, IMGSZ, 1):
        raise SystemExit("logo_tears: %s is not TotK 1.4.3's texture (%s)" % (TEX, t and (t["w"], t["h"], hex(t["fmt"]), t["imgsz"])))
    return bo, bs, t


def decode(arc):
    bo, bs, t = find_texture(arc)
    a = bo + t["offs"][0]
    raw = arc[a:a + IMGSZ]
    wb, hb = (W + 3) // 4, (H + 3) // 4
    lin = swz.deswizzle(raw, wb, hb, 16, t["blk"])
    assert swz.swizzle(lin, wb, hb, 16, t["blk"]) == raw, "block-linear round trip"
    img = astc4.decode_image(lin.tobytes(), W, H, True)
    return img, a, t["blk"]


# ---- the sword out, the Z's bars back
def sword_mask(img):
    """the Master Sword's texels (incl. its dark rim) inside SWORD_BOX: anything not the logo's white letters"""
    x0, x1, y0, y1 = SWORD_BOX
    a = img[..., 3].astype(np.int64)
    rgb = img[..., :3].astype(np.int64)
    white = (rgb.min(2) > 170) & (rgb.max(2) - rgb.min(2) < 40) & (a > 60)
    # the blade's own pale highlights: small white islands (the letters are one big piece each)
    lab, n = ndi.label(white, eight=True)
    sizes = np.bincount(lab.ravel(), minlength=n + 1)
    white &= sizes[lab] >= SMALL_WHITE
    m = np.zeros(a.shape, bool)
    m[y0:y1 + 1, x0:x1 + 1] = (a[y0:y1 + 1, x0:x1 + 1] > 0) & ~white[y0:y1 + 1, x0:x1 + 1]
    # a white texel is the sword's when it is not joined to a letter: outside the Z's rows every white texel in the box
    outside = np.ones(a.shape, bool)
    outside[Z_ROWS[0]:Z_ROWS[1] + 1] = False
    m[y0:y1 + 1, x0:x1 + 1] |= outside[y0:y1 + 1, x0:x1 + 1] & (a[y0:y1 + 1, x0:x1 + 1] > 0)
    return m


def unsword(img, m):
    """the sword's texels cleared; in the Z's rows each run of them takes the alpha of the letter texels on both sides
    (a bar the sword lay over closes again; where only one side is letter the run stays clear), the white of the letters"""
    out = img.astype(np.float64).copy()
    out[m] = 0
    a = np.where(m, 0, img[..., 3]).astype(np.float64)       # the letters' alpha alone (a hole in the blade is no letter)
    for y in range(Z_ROWS[0], Z_ROWS[1] + 1):
        row = m[y]
        x = 0
        while x < W:
            if not row[x]:
                x += 1
                continue
            s = x
            while x < W and row[x]:
                x += 1
            e = x                            # run s .. e-1
            la = a[y, max(s - 3, 0):s].max() if s > 0 else 0       # the letter's own texels beside the run (3 deep: past
            ra = a[y, e:e + 3].max() if e < W else 0               # a thin rim of the sword's that was not dark enough)
            if la > 128 and ra > 128:
                t = (np.arange(s, e) - (s - 1)) / float(e - (s - 1))
                out[y, s:e, 3] = la * (1 - t) + ra * t
                out[y, s:e, :3] = 255
    return out


# ---- the Keyblade
def sword_axis(img, m):
    """the sword's centre column (its grip, rows 20..50: LoK takes the Master Sword's column centre the same way)"""
    band = m[20:51] & (img[20:51, :, 3] > 128)
    xs = np.nonzero(band)[1]
    return float(xs.mean())


def keyblade(kbdir, cx):
    fc, fa = kbpaint.build(kbdir, S=KB_S, XS=KB_XS, top=KB_TOP, tip=KB_TIP, cx=cx, W=W, H=H)
    return fc, fa


def over(dst, rgb, a):
    """dst (float RGBA 0..255, straight alpha) <- layer over it"""
    da = dst[..., 3] / 255.0
    na = a + da * (1 - a)
    c = (rgb * a[..., None] + dst[..., :3] * (da * (1 - a))[..., None]) / np.maximum(na[..., None], 1e-6)
    dst[..., :3] = np.where(na[..., None] > 0, c, dst[..., :3])
    dst[..., 3] = na * 255.0


# ---- KEYBLADE
def letter(img, name):
    """the subtitle letter's texels (its box, the subtitle rows), RGBA float; a neighbour's faint rim is dropped (alpha kept only
    where the texel is nearer this letter's own core than any other core in the row band)"""
    x0, x1 = LETTERS[name]
    y0, y1 = SUB_ROWS
    band = img[y0:y1 + 1].astype(np.float64)
    a = band[..., 3]
    core = a > 100
    cols = np.zeros(W, np.int64) - 1
    # owner of each column by the nearest core column (letters are side by side; no letter shares a column core with another)
    core_cols = np.nonzero(core.any(0))[0]
    lo, hi = x0, x1
    keep = np.zeros(a.shape, bool)
    for x in range(lo, hi + 1):
        keep[:, x] = True
    for x in range(lo, hi + 1):
        if core[:, x].any():
            continue
        # a rim column: keep it only if the nearest core column lies inside the letter's box
        d = np.abs(core_cols - x)
        nearest = core_cols[d.argmin()]
        keep[:, x] = lo <= nearest <= hi
    out = band[:, lo:hi + 1].copy()
    out[~keep[:, lo:hi + 1]] = 0
    return out


def make_L(e):
    """L = the E without its top arm (past the stem's serif) and middle arm: rows above the bottom arm keep columns 0..6"""
    out = e.copy()
    top = 201 - SUB_ROWS[0]                 # E's bottom arm (with its up-turned serif) starts at row 201
    out[:top, 6:] = 0
    return out


def make_B(r):
    """B = the R with its leg gone (rows 200.., past the stem) and its own bowl, flipped, in its place"""
    out = r.copy()
    y_leg = 200 - SUB_ROWS[0]
    stem_end = 168 - LETTERS["R"][0] + 1     # the stem + its foot serif: columns .. 168
    out[y_leg:, stem_end:] = 0
    bowl = r[191 - SUB_ROWS[0]:199 - SUB_ROWS[0], :].copy()   # rows 191..198: the upper bowl
    low = bowl[::-1]                          # flipped: its top bar becomes the bottom bar
    dst0 = 199 - SUB_ROWS[0]
    seg = out[dst0:dst0 + low.shape[0]]
    pick = low[..., 3] > seg[..., 3]
    seg[pick] = low[pick]
    return out


def poly_cover(polys, w, h, ss=8):
    """coverage (h x w, 0..1) of the union of convex polygons [(x, y) ...] in texel units (texel centres at +0.5)"""
    ys, xs = np.mgrid[0:h * ss, 0:w * ss]
    px = (xs + 0.5) / ss
    py = (ys + 0.5) / ss
    inside = np.zeros(px.shape, bool)
    for p in polys:
        ok = np.ones(px.shape, bool)
        n = len(p)
        # orientation-free: inside when on the same side of every edge as the centroid
        cx = sum(q[0] for q in p) / n
        cy = sum(q[1] for q in p) / n
        for i in range(n):
            (ax, ay), (bx, by) = p[i], p[(i + 1) % n]
            s = (bx - ax) * (py - ay) - (by - ay) * (px - ax)
            sc = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax)
            ok &= s * np.sign(sc) >= 0
        inside |= ok
    return inside.reshape(h, ss, w, ss).mean((1, 3))


def make_Y():
    """Y (ours): a thick left arm and a thin right arm meeting at mid height, a stem below, slab serifs; the subtitle's own
    weights (stem 3.5 texels, thin strokes ~2, serifs ~1.6 tall: measured on its E / I / M). 12 x 18 texels, rows as SUB_ROWS."""
    w, h = 13, SUB_ROWS[1] - SUB_ROWS[0] + 1
    o = 191 - SUB_ROWS[0]                    # the capitals' top row in the band
    top, mid, bot = o + 0.4, o + 8.6, o + 15.6
    cx = 6.4
    polys = [
        [(0.6, top), (5.0, top), (cx + 1.8, mid), (cx - 1.8, mid)],            # thick arm
        [(9.6, top), (11.6, top), (cx + 1.6, mid + 0.4), (cx - 0.2, mid + 0.4)],  # thin arm
        [(cx - 1.75, mid - 0.6), (cx + 1.75, mid - 0.6), (cx + 1.75, bot), (cx - 1.75, bot)],   # stem
        [(0.0, top), (6.2, top), (6.2, top + 1.6), (0.0, top + 1.6)],           # serifs
        [(8.6, top), (12.6, top), (12.6, top + 1.5), (8.6, top + 1.5)],
        [(cx - 4.2, bot - 1.6), (cx + 4.2, bot - 1.6), (cx + 4.2, bot), (cx - 4.2, bot)],
    ]
    a = poly_cover(polys, w, h)
    out = np.zeros((h, w, 4))
    out[..., :3] = 255
    out[..., 3] = a * 255
    out[bot.__floor__() if False else int(bot), :, 3] *= 0.8   # the subtitle letters' softer bottom row
    return out


def trim(g):
    """drop empty columns left and right"""
    cols = np.nonzero(g[..., 3].max(0) > 0)[0]
    return g[:, cols.min():cols.max() + 1]


def word(img):
    """EYBLADE as one band (SUB_ROWS tall), letters GAP apart, narrowed to fit WORD_X"""
    e = trim(letter(img, "E"))
    a = trim(letter(img, "A"))
    d = trim(letter(img, "D"))
    r = letter(img, "R")
    glyphs = [e, trim(make_Y()), trim(make_B(r)), trim(make_L(e)), a, d, e]
    hh = glyphs[0].shape[0]
    wid = sum(g.shape[1] for g in glyphs) + GAP * (len(glyphs) - 1)
    band = np.zeros((hh, wid, 4))
    x = 0
    for g in glyphs:
        seg = band[:, x:x + g.shape[1]]
        pick = g[..., 3] > seg[..., 3]
        seg[pick] = g[pick]
        x += g.shape[1] + GAP
    target = WORD_X[1] - WORD_X[0] + 1
    if wid > target:   # narrow by area resampling of premultiplied texels
        band = resample_x(band, target)
    return band


def resample_x(band, nw):
    h, w = band.shape[:2]
    pm = band.copy()
    pm[..., :3] *= pm[..., 3:4] / 255.0
    edges = np.linspace(0, w, nw + 1)
    out = np.zeros((h, nw, 4))
    for i in range(nw):
        a, b = edges[i], edges[i + 1]
        for x in range(int(np.floor(a)), int(np.ceil(b))):
            f = min(b, x + 1) - max(a, x)
            if f > 0 and x < w:
                out[:, i] += pm[:, x] * f
        out[:, i] /= (b - a)
    rgb = np.where(out[..., 3:4] > 0, out[..., :3] / np.maximum(out[..., 3:4], 1e-6) * 255.0, 255.0)
    out[..., :3] = np.clip(rgb, 0, 255)
    return out


def compose(img, kbdir):
    m = sword_mask(img)
    out = unsword(img, m)
    cx = sword_axis(img, m)
    # the subtitle: INGDOM out, EYBLADE in
    y0, y1 = SUB_ROWS
    out[y0:y1 + 1, WORD_X[0] - 1:] = 0
    wb = word(img)
    seg = out[y0:y1 + 1, WORD_X[0]:WORD_X[0] + wb.shape[1]]
    seg[:] = wb
    # the Keyblade: in front, but behind the Z's diagonal (the white Z texels the sword passed behind)
    fc, fa = keyblade(kbdir, cx)
    white = (img[..., :3].min(2) > 170) & (img[..., 3] > 60)
    behind = np.zeros((H, W), bool)
    behind[Z_DIAG[0]:Z_DIAG[1] + 1] = True
    front = behind & (out[..., 3] > 0) & white
    fr = np.where(front, out[..., 3] / 255.0, 0)
    over(out, fc, fa * (1 - fr))
    return np.clip(np.round(out), 0, 255).astype(np.uint8), cx


def encode(new, blk):
    wb, hb = (W + 3) // 4, (H + 3) // 4
    lin = np.frombuffer(astc4.encode_image(new, True), np.uint8).reshape(hb, wb * 16)
    sw = swz.swizzle(lin, wb, hb, 16, blk)
    assert len(sw) == IMGSZ
    return sw


def kbexport(kbdir, sorabake, kh2, dotnet):
    if os.path.isfile(os.path.join(kbdir, "mesh.obj")) and os.path.isfile(os.path.join(kbdir, "t0_256x128.rgba")):
        return
    if not sorabake:
        raise SystemExit("logo_tears: %s has no Keyblade export and no --sorabake was given" % kbdir)
    env = dict(os.environ, SORABAKE_KH2=kh2)
    if dotnet:
        env["DOTNET_ROOT"] = dotnet
    os.makedirs(kbdir, exist_ok=True)
    subprocess.run([sorabake, "kbexport", "W_EX010", kbdir], env=env, check=True)
    for n in ("mesh.obj", "t0_256x128.rgba"):
        if not os.path.isfile(os.path.join(kbdir, n)):
            raise SystemExit("logo_tears: sorabake kbexport wrote no %s" % n)


def build(arc, kbdir):
    """-> (the new texture's swizzled bytes, the archive with them, TotK's texels, ours, the sword axis x)"""
    img, at, blk = decode(arc)
    got = sha256(img.tobytes())
    if got != ORIG_SHA:
        raise SystemExit("logo_tears: %s decodes to other texels than TotK 1.4.3's (%s)" % (TEX, got))
    new, cx = compose(img, kbdir)
    sw = encode(new, blk)
    out = arc[:at] + sw + arc[at + IMGSZ:]
    assert len(out) == len(arc)
    return sw, out, img, new, cx


def write(path, data):
    tmp = path + ".tmp"
    with open(tmp, "wb") as f:
        f.write(data)
    os.replace(tmp, path)


def main(argv=None):
    import argparse
    ap = argparse.ArgumentParser(description="TotK's Title layout archive (unpacked) -> the Tears of the Keyblade logo "
                                             "texture's swizzled bytes (runtime/sora_logo.h SORA_LOGO_FILE)")
    ap.add_argument("arc_in")
    ap.add_argument("tex_out")
    ap.add_argument("kbdir")
    ap.add_argument("--sorabake")
    ap.add_argument("--kh2")
    ap.add_argument("--dotnet")
    ap.add_argument("--arc", help="dev: also the archive with the new texture(s)")
    ap.add_argument("--preview", help="dev: tears_logo.png (+ tears_load_mask.png, tears_load_outline.png) into this folder")
    ap.add_argument("--load-mask", help="(s324 loadlogo) also the loading screen's mask texture bytes (logo_load.py)")
    ap.add_argument("--load-outline", help="(s324 loadlogo) and its outline texture bytes; both or neither")
    a = ap.parse_args(argv)
    if bool(a.load_mask) != bool(a.load_outline):
        ap.error("--load-mask and --load-outline go together")
    kbexport(a.kbdir, a.sorabake, a.kh2, a.dotnet)
    arc = open(a.arc_in, "rb").read()
    sw, out, img, new, cx = build(arc, a.kbdir)
    write(a.tex_out, sw)
    print("[logo] %s: Tears of the Keyblade logo (sword axis x %.1f) -> %s (%d bytes, sha256 %s)" % (
        TEX, cx, a.tex_out, len(sw), sha256(sw)))
    load = None
    if a.load_mask:
        # (s324 loadlogo) the loading screen's logo from the same art. Not fatal: the title logo is made; on a failure the
        # loading screen keeps TotK's logo (the installer sees no files and logs it)
        try:
            import logo_load
            load = logo_load.build(arc, img, new, sword_mask(img))
        except Exception as e:      # (a texture this tool does not know, a codec failure)
            print("[logo] the loading-screen logo was not made (%s: %s); the title logo is" % (type(e).__name__, e))
        else:
            write(a.load_mask, load["mask"])
            write(a.load_outline, load["outline"])
            out = logo_load.patch(out, load)
            print("[logo] loading screen: %s -> %s, %s -> %s (%d + %d blocks drawn again, sha256 %s / %s)" % (
                logo_load.MASK[0], a.load_mask, logo_load.OUTLINE[0], a.load_outline, load["stats"][0], load["stats"][1],
                sha256(load["mask"]), sha256(load["outline"])))
    if a.arc:
        write(a.arc, out)
    if a.preview:
        from PIL import Image
        os.makedirs(a.preview, exist_ok=True)
        Image.fromarray(new, "RGBA").save(os.path.join(a.preview, "tears_logo.png"))
        if load:
            Image.fromarray(load["mask_img"], "L").save(os.path.join(a.preview, "tears_load_mask.png"))
            Image.fromarray(load["outline_img"], "RGBA").save(os.path.join(a.preview, "tears_load_outline.png"))


if __name__ == "__main__":
    main()
