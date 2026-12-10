"""(s324 loadlogo) BC4 (one channel, 0x1d01 BC4_UNORM in TotK's BNTX) decode + encode in numpy, ours. Used by logo_tears.py for
the loading screen's logo mask (Logo_EN_S_00^s). A block = 8 bytes for 4x4 texels: two end points r0, r1 and a 3-bit index per
texel (row-major, lowest bits first). r0 > r1: 8 levels r0, r1 and six steps between; else 6 levels r0, r1, four steps
between, then 0 and 255 (the BC4 spec). Levels are rounded to the nearest of 0..255 (the GPU interpolates in float; the
difference is at most one step and never matters for a mask).
Deterministic: integer search over end points, ties to the first candidate."""
import numpy as np


def palette(r0, r1):
    """r0, r1: int arrays (n,) -> (n, 8) levels 0..255 (int64)"""
    r0 = r0.astype(np.int64)
    r1 = r1.astype(np.int64)
    p = np.zeros(r0.shape + (8,), np.int64)
    p[:, 0], p[:, 1] = r0, r1
    eight = r0 > r1
    for i in range(1, 7):        # 8-level mode: levels 2..7 = ((7 - i) r0 + i r1) / 7
        p[:, i + 1] = np.where(eight, ((7 - i) * r0 + i * r1 + 3) // 7, p[:, i + 1])
    for i in range(1, 5):        # 6-level mode: levels 2..5 = ((5 - i) r0 + i r1) / 5, then 0, 255
        p[:, i + 1] = np.where(eight, p[:, i + 1], ((5 - i) * r0 + i * r1 + 2) // 5)
    p[:, 6] = np.where(eight, p[:, 6], 0)
    p[:, 7] = np.where(eight, p[:, 7], 255)
    return p


def decode_blocks(data, wb, hb):
    """linear block bytes (hb rows of wb blocks, 8 bytes each) -> (hb*4, wb*4) uint8"""
    b = np.frombuffer(bytes(data), np.uint8)[:wb * hb * 8].reshape(-1, 8).astype(np.uint64)
    pal = palette(b[:, 0].astype(np.int64), b[:, 1].astype(np.int64))
    bits = np.zeros(len(b), np.uint64)
    for k in range(6):
        bits |= b[:, 2 + k] << np.uint64(8 * k)
    idx = ((bits[:, None] >> (np.arange(16, dtype=np.uint64) * np.uint64(3))[None, :]) & np.uint64(7)).astype(np.int64)
    tex = np.take_along_axis(pal, idx, 1).reshape(hb, wb, 4, 4)
    return tex.transpose(0, 2, 1, 3).reshape(hb * 4, wb * 4).astype(np.uint8)


def decode_image(data, w, h):
    wb, hb = (w + 3) // 4, (h + 3) // 4
    return decode_blocks(data, wb, hb)[:h, :w]


def _fit(px, pal):
    """px (n, 16) int64, pal (n, 8) -> (indices (n, 16), squared error (n,))"""
    d = (px[:, :, None] - pal[:, None, :]) ** 2
    idx = d.argmin(2)
    return idx, np.take_along_axis(d, idx[..., None], 2)[..., 0].sum(1)


def encode_image(img):
    """img (h, w) uint8 -> linear BC4 block bytes ((h+3)//4 rows of (w+3)//4 blocks). Edge blocks repeat the last row /
    column. Each block: the best of the 8-level mode around (max, min) (+-2 on each end) and the 6-level mode on the
    texels that are not 0 or 255 (+-1), by squared error."""
    h, w = img.shape
    wb, hb = (w + 3) // 4, (h + 3) // 4
    pad = np.pad(img.astype(np.int64), ((0, hb * 4 - h), (0, wb * 4 - w)), mode="edge")
    px = pad.reshape(hb, 4, wb, 4).transpose(0, 2, 1, 3).reshape(-1, 16)
    n = len(px)
    hi, lo = px.max(1), px.min(1)
    mid = (px > 0) & (px < 255)
    mhi = np.where(mid, px, -1).max(1)
    mlo = np.where(mid, px, 256).min(1)
    mlo = np.where(mid.any(1), mlo, 0)
    mhi = np.where(mid.any(1), mhi, 0)
    best_e = np.full(n, np.iinfo(np.int64).max)
    best_r0 = np.zeros(n, np.int64)
    best_r1 = np.zeros(n, np.int64)
    best_i = np.zeros((n, 16), np.int64)
    cands = []
    for d0 in (0, 1, -1, 2, -2):
        for d1 in (0, 1, -1, 2, -2):
            cands.append((np.clip(hi + d0, 0, 255), np.clip(lo + d1, 0, 255)))      # r0 >= r1: 8 levels when r0 > r1
    for d0 in (0, 1, -1):
        for d1 in (0, 1, -1):
            cands.append((np.clip(mlo + d0, 0, 255), np.clip(mhi + d1, 0, 255)))    # r0 <= r1: 6 levels + 0 + 255
    for r0, r1 in cands:
        idx, e = _fit(px, palette(r0, r1))
        better = e < best_e
        best_e = np.where(better, e, best_e)
        best_r0 = np.where(better, r0, best_r0)
        best_r1 = np.where(better, r1, best_r1)
        best_i = np.where(better[:, None], idx, best_i)
    bits = np.zeros(n, np.uint64)
    for k in range(16):
        bits |= best_i[:, k].astype(np.uint64) << np.uint64(3 * k)
    out = np.zeros((n, 8), np.uint8)
    out[:, 0] = best_r0
    out[:, 1] = best_r1
    for k in range(6):
        out[:, 2 + k] = ((bits >> np.uint64(8 * k)) & np.uint64(0xFF)).astype(np.uint8)
    return out.tobytes()
