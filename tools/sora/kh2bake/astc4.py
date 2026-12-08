"""(s324 logo) ASTC 4x4 LDR for the Tears of the Keyblade title logo: a decoder (a Python port of runtime/tex_astc.c, which is
LAS Recomp's runtime/nvn/astc.c @ da35b83a, MIT, Copyright (c) 2026 Peiikai: the same tables and steps, so the bytes match
astcenc's 8-bit decode) and a small encoder for our own logo (single partition, a 4x4 weight grid; colour endpoint modes LA
direct / RGB direct / RGBA direct, one weight plane or RGB + a separate alpha plane; endpoints in trit integer sequences up
to QUANT_192; void-extent blocks for one-colour blocks).

numpy + the standard library only (the bake kit's python runs it). Every candidate block is decoded by decode_block (the port
of the game's decoder) and scored on what it decodes to, so a wrong bit layout can never look right in the preview and wrong
in the game. Measured s324 on TotK's own logo: premultiplied PSNR 41.7 dB against the original, ~19 s on the dev PC.

  decode_image(blocks, w, h, srgb) -> uint8 HxWx4      blocks: the linear (deswizzled) 16-byte blocks, row-major
  encode_image(rgba uint8 HxWx4)   -> bytes             the linear blocks (ceil(w/4) x ceil(h/4)), for swz.swizzle
"""
import numpy as np

# ---- tables (runtime/tex_astc.c)
Q_BITS = (1, 0, 2, 0, 1, 3, 1, 2, 4, 2, 3, 5, 3, 4, 6, 4, 5, 7, 5, 6, 8)
Q_TRITS = (0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0)
Q_QUINTS = (0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0)
QUANT_6, QUANT_256 = 4, 20
QUANT_4, QUANT_8, QUANT_16 = 2, 5, 8          # weight ranges the encoder uses: 2, 3, 4 plain bits

WUNQ = [
    [0, 64],
    [0, 32, 64],
    [0, 21, 43, 64],
    [0, 16, 32, 48, 64],
    [0, 64, 12, 52, 25, 39],
    [0, 9, 18, 27, 37, 46, 55, 64],
    [0, 64, 7, 57, 14, 50, 21, 43, 28, 36],
    [0, 64, 17, 47, 5, 59, 23, 41, 11, 53, 28, 36],
    [0, 4, 8, 12, 17, 21, 25, 29, 35, 39, 43, 47, 52, 56, 60, 64],
    [0, 64, 16, 48, 3, 61, 19, 45, 6, 58, 23, 41, 9, 55, 26, 38, 13, 51, 29, 35],
    [0, 64, 8, 56, 16, 48, 24, 40, 2, 62, 11, 53, 19, 45, 27, 37, 5, 59, 13, 51, 22, 42, 30, 34],
    [0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52, 54, 56, 58, 60, 62, 64],
]
CUNQ = {   # QUANT_6 .. QUANT_192 by quant index; QUANT_256 = identity
    4: [0, 255, 51, 204, 102, 153],
    5: [0, 36, 73, 109, 146, 182, 219, 255],
    6: [0, 255, 28, 227, 56, 199, 84, 171, 113, 142],
    7: [0, 255, 69, 186, 23, 232, 92, 163, 46, 209, 116, 139],
    8: [0, 17, 34, 51, 68, 85, 102, 119, 136, 153, 170, 187, 204, 221, 238, 255],
    9: [0, 255, 67, 188, 13, 242, 80, 175, 27, 228, 94, 161, 40, 215, 107, 148, 54, 201, 121, 134],
    10: [0, 255, 33, 222, 66, 189, 99, 156, 11, 244, 44, 211, 77, 178, 110, 145, 22, 233, 55, 200, 88, 167, 121, 134],
    11: [0, 8, 16, 24, 33, 41, 49, 57, 66, 74, 82, 90, 99, 107, 115, 123, 132, 140, 148, 156, 165, 173, 181, 189, 198, 206, 214,
         222, 231, 239, 247, 255],
    12: [0, 255, 32, 223, 65, 190, 97, 158, 6, 249, 39, 216, 71, 184, 104, 151, 13, 242, 45, 210, 78, 177, 110, 145, 19, 236, 52,
         203, 84, 171, 117, 138, 26, 229, 58, 197, 91, 164, 123, 132],
    13: [0, 255, 16, 239, 32, 223, 48, 207, 65, 190, 81, 174, 97, 158, 113, 142, 5, 250, 21, 234, 38, 217, 54, 201, 70, 185, 86,
         169, 103, 152, 119, 136, 11, 244, 27, 228, 43, 212, 59, 196, 76, 179, 92, 163, 108, 147, 124, 131],
    14: list(range(0, 64 * 4, 4))[:16] + [65, 69, 73, 77, 81, 85, 89, 93, 97, 101, 105, 109, 113, 117, 121, 125, 130, 134, 138,
                                          142, 146, 150, 154, 158, 162, 166, 170, 174, 178, 182, 186, 190, 195, 199, 203, 207,
                                          211, 215, 219, 223, 227, 231, 235, 239, 243, 247, 251, 255],
    15: [0, 255, 16, 239, 32, 223, 48, 207, 64, 191, 80, 175, 96, 159, 112, 143, 3, 252, 19, 236, 35, 220, 51, 204, 67, 188, 83,
         172, 100, 155, 116, 139, 6, 249, 22, 233, 38, 217, 54, 201, 71, 184, 87, 168, 103, 152, 119, 136, 9, 246, 25, 230, 42,
         213, 58, 197, 74, 181, 90, 165, 106, 149, 122, 133, 13, 242, 29, 226, 45, 210, 61, 194, 77, 178, 93, 162, 109, 146,
         125, 130],
    16: [0, 255, 8, 247, 16, 239, 24, 231, 32, 223, 40, 215, 48, 207, 56, 199, 64, 191, 72, 183, 80, 175, 88, 167, 96, 159, 104,
         151, 112, 143, 120, 135, 2, 253, 10, 245, 18, 237, 26, 229, 35, 220, 43, 212, 51, 204, 59, 196, 67, 188, 75, 180, 83,
         172, 91, 164, 99, 156, 107, 148, 115, 140, 123, 132, 5, 250, 13, 242, 21, 234, 29, 226, 37, 218, 45, 210, 53, 202, 61,
         194, 70, 185, 78, 177, 86, 169, 94, 161, 102, 153, 110, 145, 118, 137, 126, 129],
    17: list(range(0, 128, 2)) + list(range(129, 256, 2)),
    18: [0, 255, 8, 247, 16, 239, 24, 231, 32, 223, 40, 215, 48, 207, 56, 199, 64, 191, 72, 183, 80, 175, 88, 167, 96, 159, 104,
         151, 112, 143, 120, 135, 1, 254, 9, 246, 17, 238, 25, 230, 33, 222, 41, 214, 49, 206, 57, 198, 65, 190, 73, 182, 81,
         174, 89, 166, 97, 158, 105, 150, 113, 142, 121, 134, 3, 252, 11, 244, 19, 236, 27, 228, 35, 220, 43, 212, 51, 204, 59,
         196, 67, 188, 75, 180, 83, 172, 91, 164, 99, 156, 107, 148, 115, 140, 123, 132, 4, 251, 12, 243, 20, 235, 28, 227, 36,
         219, 44, 211, 52, 203, 60, 195, 68, 187, 76, 179, 84, 171, 92, 163, 100, 155, 108, 147, 116, 139, 124, 131, 6, 249, 14,
         241, 22, 233, 30, 225, 38, 217, 46, 209, 54, 201, 62, 193, 70, 185, 78, 177, 86, 169, 94, 161, 102, 153, 110, 145, 118,
         137, 126, 129],
    19: [0, 255, 4, 251, 8, 247, 12, 243, 16, 239, 20, 235, 24, 231, 28, 227, 32, 223, 36, 219, 40, 215, 44, 211, 48, 207, 52,
         203, 56, 199, 60, 195, 64, 191, 68, 187, 72, 183, 76, 179, 80, 175, 84, 171, 88, 167, 92, 163, 96, 159, 100, 155, 104,
         151, 108, 147, 112, 143, 116, 139, 120, 135, 124, 131, 1, 254, 5, 250, 9, 246, 13, 242, 17, 238, 21, 234, 25, 230, 29,
         226, 33, 222, 37, 218, 41, 214, 45, 210, 49, 206, 53, 202, 57, 198, 61, 194, 65, 190, 69, 186, 73, 182, 77, 178, 81,
         174, 85, 170, 89, 166, 93, 162, 97, 158, 101, 154, 105, 150, 109, 146, 113, 142, 117, 138, 121, 134, 125, 130, 2, 253,
         6, 249, 10, 245, 14, 241, 18, 237, 22, 233, 26, 229, 30, 225, 34, 221, 38, 217, 42, 213, 46, 209, 50, 205, 54, 201, 58,
         197, 62, 193, 66, 189, 70, 185, 74, 181, 78, 177, 82, 173, 86, 169, 90, 165, 94, 161, 98, 157, 102, 153, 106, 149,
         110, 145, 114, 141, 118, 137, 122, 133, 126, 129],
}
_LEN = {4: 6, 5: 8, 6: 10, 7: 12, 8: 16, 9: 20, 10: 24, 11: 32, 12: 40, 13: 48, 14: 64, 15: 80, 16: 96, 17: 128, 18: 160, 19: 192}
assert all(len(CUNQ[q]) == n for q, n in _LEN.items()), "colour unquantization table size"
assert sum(len(t) for t in WUNQ) == 142, "weight unquantization table size"

MAGENTA = (0xFF, 0x00, 0xFF, 0xFF)


def ise_bitcount(count, q):
    n = count * Q_BITS[q]
    if Q_TRITS[q]:
        n += (8 * count + 4) // 5
    if Q_QUINTS[q]:
        n += (7 * count + 2) // 3
    return n


def _rbits(v, pos, n):
    return (v >> pos) & ((1 << n) - 1) if n and pos < 128 else 0


def _trits_of(T):
    t = [0] * 5
    if (T >> 2 & 7) == 7:
        C = (T >> 5 & 7) << 2 | (T & 3)
        t[4] = t[3] = 2
    else:
        C = T & 0x1F
        if (T >> 5 & 3) == 3:
            t[4] = 2
            t[3] = T >> 7 & 1
        else:
            t[4] = T >> 7 & 1
            t[3] = T >> 5 & 3
    if (C & 3) == 3:
        t[2] = 2
        t[1] = C >> 4 & 1
        t[0] = (C >> 3 & 1) << 1 | ((C >> 2 & 1) & ~(C >> 3) & 1)
    elif (C >> 2 & 3) == 3:
        t[2] = 2
        t[1] = 2
        t[0] = C & 3
    else:
        t[2] = C >> 4 & 1
        t[1] = C >> 2 & 3
        t[0] = (C >> 1 & 1) << 1 | ((C & 1) & ~(C >> 1) & 1)
    return t


def _quints_of(Q):
    if (Q >> 1 & 3) == 3 and (Q >> 5 & 3) == 0:
        q0 = Q & 1
        return [4, 4, q0 << 2 | ((Q >> 4 & 1) & ~q0 & 1) << 1 | ((Q >> 3 & 1) & ~q0 & 1)]
    if (Q >> 1 & 3) == 3:
        q2 = 4
        C = (Q >> 3 & 3) << 3 | (~(Q >> 5) & 3) << 1 | (Q & 1)
    else:
        q2 = Q >> 5 & 3
        C = Q & 0x1F
    if (C & 7) == 5:
        return [C >> 3 & 3, 4, q2]
    return [C & 7, C >> 3 & 3, q2]


def _ise_decode(v, pos, count, q):
    nb = Q_BITS[q]
    out = []
    if Q_TRITS[q]:
        tb, ts = (2, 2, 1, 2, 1), (0, 2, 4, 5, 7)
        for i in range(0, count, 5):
            m, T, k = [], 0, 0
            while k < 5 and i + k < count:
                m.append(_rbits(v, pos, nb))
                pos += nb
                T |= _rbits(v, pos, tb[k]) << ts[k]
                pos += tb[k]
                k += 1
            t = _trits_of(T)
            out += [t[j] << nb | m[j] for j in range(k)]
    elif Q_QUINTS[q]:
        qb, qs = (3, 2, 2), (0, 3, 5)
        for i in range(0, count, 3):
            m, Q, k = [], 0, 0
            while k < 3 and i + k < count:
                m.append(_rbits(v, pos, nb))
                pos += nb
                Q |= _rbits(v, pos, qb[k]) << qs[k]
                pos += qb[k]
                k += 1
            t = _quints_of(Q)
            out += [t[j] << nb | m[j] for j in range(k)]
    else:
        for i in range(count):
            out.append(_rbits(v, pos, nb))
            pos += nb
    return out


def _block_mode(m, bw=4, bh=4):
    """-> (wx, wy, dual, quant, wbits) or None"""
    r, h, d, a = m >> 4 & 1, m >> 9 & 1, m >> 10 & 1, m >> 5 & 3
    if m & 3:
        r |= (m & 3) << 1
        b = m >> 7 & 3
        sel = m >> 2 & 3
        if sel == 0:
            wx, wy = b + 4, a + 2
        elif sel == 1:
            wx, wy = b + 8, a + 2
        elif sel == 2:
            wx, wy = a + 2, b + 8
        else:
            b &= 1
            if m & 0x100:
                wx, wy = b + 2, a + 2
            else:
                wx, wy = a + 2, b + 6
    else:
        r |= (m >> 2 & 3) << 1
        if (m >> 2 & 3) == 0:
            return None
        b = m >> 9 & 3
        sel = m >> 7 & 3
        if sel == 0:
            wx, wy = 12, a + 2
        elif sel == 1:
            wx, wy = a + 2, 12
        elif sel == 2:
            wx, wy, d, h = a + 6, b + 6, 0, 0
        else:
            if a == 0:
                wx, wy = 6, 10
            elif a == 1:
                wx, wy = 10, 6
            else:
                return None
    count = wx * wy * (d + 1)
    quant = r - 2 + 6 * h
    wbits = ise_bitcount(count, quant)
    if not (count <= 64 and 24 <= wbits <= 96 and wx <= bw and wy <= bh):
        return None
    return wx, wy, d, quant, wbits


def _hash52(p):
    M = 0xFFFFFFFF
    p ^= p >> 15
    p = (p - (p << 17)) & M
    p = (p + (p << 7)) & M
    p = (p + (p << 4)) & M
    p ^= p >> 5
    p = (p + (p << 16)) & M
    p ^= p >> 7
    p ^= p >> 3
    p = (p ^ (p << 6)) & M
    p ^= p >> 17
    return p


def _part_sel(seed, count):
    seed += (count - 1) * 1024
    rnum = _hash52(seed & 0xFFFFFFFF)
    s = [(rnum >> (4 * i) & 0xF) ** 2 for i in range(8)]
    if seed & 1:
        sh1, sh2 = (4 if seed & 2 else 5), (6 if count == 3 else 5)
    else:
        sh1, sh2 = (6 if count == 3 else 5), (4 if seed & 2 else 5)
    s = [s[i] >> (sh2 if i & 1 else sh1) for i in range(8)]
    r = [rnum >> 14, rnum >> 10, rnum >> 6, rnum >> 2]
    return s, r, count


def _part_of(ps, x, y):
    s, r, count = ps
    M = 0xFFFFFFFF
    a = ((s[0] * x + s[1] * y) + r[0]) & M & 0x3F
    b = ((s[2] * x + s[3] * y) + r[1]) & M & 0x3F
    c = ((s[4] * x + s[5] * y) + r[2]) & M & 0x3F if count >= 3 else 0
    d = ((s[6] * x + s[7] * y) + r[3]) & M & 0x3F if count >= 4 else 0
    if a >= b and a >= c and a >= d:
        return 0
    if b >= c and b >= d:
        return 1
    if c >= d:
        return 2
    return 3


def _clamp(v):
    return 0 if v < 0 else 255 if v > 255 else v


def _unpack(cem, v):
    """-> (e0[4], e1[4]) 8-bit, or None (HDR)"""
    if cem == 0:
        return [v[0]] * 3 + [255], [v[1]] * 3 + [255]
    if cem == 1:
        l0 = v[0] >> 2 | (v[1] & 0xC0)
        l1 = min(l0 + (v[1] & 0x3F), 255)
        return [l0] * 3 + [255], [l1] * 3 + [255]
    if cem == 4:
        return [v[0]] * 3 + [v[2]], [v[1]] * 3 + [v[3]]
    if cem == 5:
        l0, l1, a0, a1 = v[0], v[1], v[2], v[3]
        l0 |= (l1 & 0x80) << 1
        a0 |= (a1 & 0x80) << 1
        l1 &= 0x7F
        a1 &= 0x7F
        if l1 & 0x40:
            l1 -= 0x80
        if a1 & 0x40:
            a1 -= 0x80
        l0 >>= 1
        a0 >>= 1
        l1 >>= 1
        a1 >>= 1
        l1, a1 = _clamp(l1 + l0), _clamp(a1 + a0)
        return [l0] * 3 + [a0], [l1] * 3 + [a1]
    if cem in (6, 10):
        s = v[3]
        e1 = [v[0], v[1], v[2]]
        e0 = [c * s >> 8 for c in e1]
        if cem == 6:
            return e0 + [255], e1 + [255]
        return e0 + [v[4]], e1 + [v[5]]
    if cem in (8, 12):
        a = [v[0], v[2], v[4], v[6] if cem == 12 else 0]
        b = [v[1], v[3], v[5], v[7] if cem == 12 else 0]
        if a[0] + a[1] + a[2] > b[0] + b[1] + b[2]:
            e0, e1 = list(b), list(a)
            e0[0], e0[1] = (e0[0] + e0[2]) >> 1, (e0[1] + e0[2]) >> 1
            e1[0], e1[1] = (e1[0] + e1[2]) >> 1, (e1[1] + e1[2]) >> 1
        else:
            e0, e1 = list(a), list(b)
        if cem == 8:
            e0[3] = e1[3] = 255
        return e0, e1
    if cem in (9, 13):
        n = 4 if cem == 13 else 3
        a, b = [0] * 4, [0] * 4
        for c in range(n):
            base, delta = v[2 * c], v[2 * c + 1]
            a[c] = base >> 1 | (delta & 0x80)
            b[c] = delta >> 1 & 0x3F
            if b[c] & 0x20:
                b[c] -= 0x40
        s = b[0] + b[1] + b[2]
        b = [b[c] + a[c] for c in range(4)]
        if s < 0:
            e0, e1 = list(b), list(a)
            e0[0], e0[1] = (e0[0] + e0[2]) >> 1, (e0[1] + e0[2]) >> 1
            e1[0], e1[1] = (e1[0] + e1[2]) >> 1, (e1[1] + e1[2]) >> 1
        else:
            e0, e1 = list(a), list(b)
        e0, e1 = [_clamp(x) for x in e0], [_clamp(x) for x in e1]
        if cem == 9:
            e0[3] = e1[3] = 255
        return e0, e1
    return None


def _bitrev128(v):
    return int(format(v, "0128b")[::-1], 2)


def decode_block(block, srgb, bw=4, bh=4):
    """16 bytes -> list of bw*bh (r, g, b, a); (error blocks: magenta, as runtime/tex_astc.c)"""
    texels = bw * bh
    v = int.from_bytes(block, "little")
    mode = v & 0x7FF
    err = [MAGENTA] * texels
    if (mode & 0x1FF) == 0x1FC:
        if mode & 0x200 or (v >> 10 & 3) != 3:
            return err
        s0, s1, t0, t1 = _rbits(v, 12, 13), _rbits(v, 25, 13), _rbits(v, 38, 13), _rbits(v, 51, 13)
        ones = s0 == s1 == t0 == t1 == 0x1FFF
        if (s0 >= s1 or t0 >= t1) and not ones:
            return err
        return [(block[9], block[11], block[13], block[15])] * texels
    bm = _block_mode(mode, bw, bh)
    if bm is None:
        return err
    wx, wy, dual, quant, wbits = bm
    pcount = (v >> 11 & 3) + 1
    wcount = wx * wy
    raw = _ise_decode(_bitrev128(v), 0, wcount << dual, quant)
    if dual and pcount == 4:
        return err
    wt = WUNQ[quant]
    if dual:
        grid = [[wt[raw[2 * i]] for i in range(wcount)], [wt[raw[2 * i + 1]] for i in range(wcount)]]
    else:
        grid = [[wt[raw[i]] for i in range(wcount)], [0] * wcount]
    for g in grid:
        g += [0] * (80 - len(g))
    below, high = 128 - wbits, 0
    if pcount == 1:
        cem = [v >> 13 & 0xF]
    else:
        high = 3 * pcount - 4
        below -= high
        enc = (v >> 23 & 0x3F) | _rbits(v, below, high) << 6
        base = enc & 3
        if base == 0:
            cem = [enc >> 2 & 0xF] * pcount
            below += high
            high = 0
        else:
            base -= 1
            cem = [((enc >> (2 + i) & 1) + base) << 2 for i in range(pcount)]
            cem = [cem[i] | (enc >> (2 + pcount + 2 * i) & 3) for i in range(pcount)]
    ccount = sum(((c >> 2) + 1) * 2 for c in cem)
    if ccount > 18:
        return err
    cbits = max((111 if pcount == 1 else 99) - wbits - high - (2 if dual else 0), 0)
    cq = -1
    for q in range(20, -1, -1):
        if ise_bitcount(ccount, q) <= cbits:
            cq = q
            break
    if cq < QUANT_6:
        return err
    cv = _ise_decode(v, 17 if pcount == 1 else 29, ccount, cq)
    if cq != QUANT_256:
        cv = [CUNQ[cq][x] for x in cv]
    ccs = _rbits(v, below - 2, 2) if dual else -1
    ep, k = [], 0
    for p in range(pcount):
        r = _unpack(cem[p], cv[k:k + 8])
        e0, e1 = r if r else (list(MAGENTA), list(MAGENTA))
        k += ((cem[p] >> 2) + 1) * 2
        f = (lambda c: c << 8 | 0x80) if srgb else (lambda c: c * 257)
        ep.append(([f(c) for c in e0], [f(c) for c in e1]))
    xi, xf, yi, yf = [], [], [], []
    for x in range(bw):
        t = (((1024 + bw // 2) // (bw - 1)) * x * (wx - 1) + 32) >> 6
        xi.append(t >> 4)
        xf.append(t & 0xF)
    for y in range(bh):
        t = (((1024 + bh // 2) // (bh - 1)) * y * (wy - 1) + 32) >> 6
        yi.append((t >> 4) * wx)
        yf.append(t & 0xF)
    ps = _part_sel(v >> 13 & 0x3FF, pcount) if pcount > 1 else None
    small = texels < 32
    out = []
    for y in range(bh):
        for x in range(bw):
            fs, ft = xf[x], yf[y]
            w11 = (fs * ft + 8) >> 4
            w10, w01, w00 = fs - w11, ft - w11, 16 - fs - ft + w11
            i0 = yi[y] + xi[x]
            w = []
            for pl in range(dual + 1):
                g = grid[pl]
                w.append((g[i0] * w00 + g[i0 + 1] * w10 + g[i0 + wx] * w01 + g[i0 + wx + 1] * w11 + 8) >> 4)
            p = _part_of(ps, x << 1 if small else x, y << 1 if small else y) if ps else 0
            e0, e1 = ep[p]
            px = []
            for c in range(4):
                wc = w[1] if c == ccs else w[0]
                px.append((e0[c] * (64 - wc) + e1[c] * wc + 32) >> 14)
            out.append(tuple(px))
    return out


def decode_image(blocks, w, h, srgb):
    """linear 16-byte 4x4 blocks (row-major) -> uint8 h x w x 4"""
    bx, by = (w + 3) // 4, (h + 3) // 4
    img = np.zeros((by * 4, bx * 4, 4), np.uint8)
    for j in range(by):
        for i in range(bx):
            o = 16 * (j * bx + i)
            px = decode_block(bytes(blocks[o:o + 16]), srgb)
            img[j * 4:j * 4 + 4, i * 4:i * 4 + 4] = np.array(px, np.uint8).reshape(4, 4, 4)
    return img[:h, :w].copy()




# ---- encoder (ours): one partition, a 4x4 weight grid (one or two planes), colour endpoint modes 4 (LA), 8 (RGB) and 12 (RGBA)
# Block mode for a 4x4 grid: layout bits 3..2 = 00 (W = B + 4, H = A + 2 -> B = 0, A = 2), the weight range r (r0 = bit 4,
# r1 = bit 0, r2 = bit 1) + the precision bit h (bit 9), the dual-plane bit d (bit 10).
_WQ = {QUANT_4: (0, 4), QUANT_8: (0, 7), QUANT_16: (1, 4)}
_WLEV = {q: np.array(WUNQ[q], np.int64) for q in _WQ}
_TB, _TS = (2, 2, 1, 2, 1), (0, 2, 4, 5, 7)


def _void(c):
    """an LDR void-extent block of one colour (8-bit RGBA): extent coordinates all ones, UNORM16 = c << 8 | c"""
    v = 0x1FC | 3 << 10                   # bit 9 = 0 (LDR), reserved bits 10..11 = 1
    v |= ((1 << 52) - 1) << 12
    for i, x in enumerate(c):
        x = int(x)
        v |= (x << 8 | x) << (64 + 16 * i)
    return v


def _mode_bits(quant, dual):
    h, r = _WQ[quant]
    return (r >> 1 & 3) | (r & 1) << 4 | 2 << 5 | h << 9 | dual << 10


def _trit_table():
    """(trits of the k first values, k) -> the smallest T whose unread bits (the values past k) are zero"""
    t = {}
    for k in range(1, 6):
        for T in range(1 << sum(_TB[:k])):
            key = (tuple(_trits_of(T)[:k]), k)
            t.setdefault(key, T)
    return t


_TRITS = _trit_table()


def _ise_encode(raws, q):
    """raw ISE values -> (int, bit count), the bits as _ise_decode reads them from bit 0 (plain bits or trits; no quints here)"""
    nb, v, pos = Q_BITS[q], 0, 0
    if Q_QUINTS[q]:
        raise ValueError("astc4: quint ranges are not encoded")
    if not Q_TRITS[q]:
        for r in raws:
            v |= (r & ((1 << nb) - 1)) << pos
            pos += nb
        return v, pos
    for i in range(0, len(raws), 5):
        grp = raws[i:i + 5]
        T = _TRITS[(tuple(r >> nb for r in grp), len(grp))]
        for k, r in enumerate(grp):
            v |= (r & ((1 << nb) - 1)) << pos
            pos += nb
            v |= (T >> _TS[k] & ((1 << _TB[k]) - 1)) << pos
            pos += _TB[k]
    return v, pos


def _cquant(nvals, wbits, dual):
    """the colour range the decoder picks for nvals endpoint values beside wbits of weights (one partition)"""
    cbits = 111 - wbits - (2 if dual else 0)
    for q in range(20, -1, -1):
        if ise_bitcount(nvals, q) <= cbits:
            return q
    return -1


def _equant(vals, q):
    """8-bit endpoint values -> (raw ISE values, the values the decoder unquantizes them to)"""
    if q == QUANT_256:
        v = [int(x) for x in vals]
        return v, v
    lev = CUNQ[q]
    raws = [min(range(len(lev)), key=lambda i: (abs(lev[i] - int(x)), i)) for x in vals]
    return raws, [lev[r] for r in raws]


def _expand(c, srgb):
    c = np.asarray(c, np.int64)
    return (c << 8 | 0x80) if srgb else c * 257


def _texels(e0, e1, w, srgb):
    """the decoder's texels: e0 / e1 (8-bit, per channel), w the unquantized weights (16, or 16 x channels)"""
    a, b = _expand(e0, srgb), _expand(e1, srgb)
    w = np.asarray(w, np.int64)
    if w.ndim == 1:
        w = w[:, None]
    return (a[None, :] * (64 - w) + b[None, :] * w + 32) >> 14


def _cost(rec, px, alpha):
    """colour error weighted by the texel's own alpha (an invisible texel's colour is free) + the alpha error"""
    aw = px[:, 3] / 255.0 if alpha else np.ones(len(px))
    d = (rec - px).astype(np.float64) ** 2
    return float((d[:, :3].sum(1) * aw).sum() + d[:, 3].sum())


def _line(p, wt):
    """weighted principal line of the rows of p -> (mean, axis, t per row)"""
    s = wt.sum()
    mean = (p * wt[:, None]).sum(0) / s if s > 0 else p.mean(0)
    d = p - mean
    m = (d * wt[:, None]).T @ d
    if not np.isfinite(m).all() or np.abs(m).max() < 1e-9:
        axis = np.ones(p.shape[1]) / np.sqrt(p.shape[1])
    else:
        val, vec = np.linalg.eigh(m)
        axis = vec[:, -1]
    return mean, axis, d @ axis


def _ends(p, wt):
    """candidate endpoint pairs (float, the rows' channels) along the weighted line"""
    mean, axis, t = _line(p, wt)
    use = wt > 0.02
    tt = t[use] if use.any() else t
    lo, hi = tt.min(), tt.max()
    out = []
    for s in (0.0, 0.1):
        out.append((mean + axis * (lo + (hi - lo) * s / 2), mean + axis * (hi - (hi - lo) * s / 2)))
    return out


def _refine(p, wt, w01):
    """least-squares endpoints for fixed weights w01 (0..1) per row -> (e0, e1) float, or None"""
    a, b = 1 - w01, w01
    W = wt
    m = np.array([[(W * a * a).sum(), (W * a * b).sum()], [(W * a * b).sum(), (W * b * b).sum()]])
    if abs(np.linalg.det(m)) < 1e-9:
        return None
    r = np.array([(W[:, None] * a[:, None] * p).sum(0), (W[:, None] * b[:, None] * p).sum(0)])
    sol = np.linalg.solve(m, r)
    return sol[0], sol[1]


def _pick(px, chans, e0, e1, quant, srgb, wt):
    """per texel the weight level nearest (weighted) for endpoints e0 / e1 over chans -> (raw idx, unquantized w)"""
    lev = _WLEV[quant]
    cand = np.stack([_texels(e0, e1, np.full(16, lv), srgb)[:, chans] for lv in lev])     # (levels, 16, nchan)
    err = ((cand - px[None, :, chans]) ** 2 * wt[None, :, None]).sum(2)
    idx = err.argmin(0)
    return idx, lev[idx]


def _try_plane(px, chans, quant, q_end, srgb, wt):
    """fits of one plane (endpoints already on the colour range q_end) -> [(e0, e1, raw weight idx, unquantized w)]"""
    p = px[:, chans].astype(np.float64)
    res = []
    for fa, fb in _ends(p, wt):
        for it in range(3):
            e0 = np.zeros(4, np.int64)
            e1 = np.zeros(4, np.int64)
            e0[chans] = np.clip(np.round(fa), 0, 255)
            e1[chans] = np.clip(np.round(fb), 0, 255)
            q0, u0 = _equant(e0[chans], q_end)
            q1, u1 = _equant(e1[chans], q_end)
            e0[chans], e1[chans] = u0, u1
            idx, w = _pick(px, chans, e0, e1, quant, srgb, wt)
            res.append((e0.copy(), e1.copy(), idx, w))
            r = _refine(p, wt, w / 64.0)
            if r is None:
                break
            fa, fb = r
    return res


def _block(quant, dual, cem, raws_end, q_end, widx, ccs=0):
    """pack one block -> 16 bytes; widx: per texel (one plane) or interleaved (two planes) raw weights"""
    v = _mode_bits(quant, dual) | cem << 13
    ev, en = _ise_encode(raws_end, q_end)
    v |= ev << 17
    wv, wn = _ise_encode([int(x) for x in widx], quant)
    if 17 + en > 128 - wn - (2 if dual else 0):
        raise AssertionError("astc4: block over 128 bits")
    if dual:
        v |= ccs << (128 - wn - 2)
    v |= _bitrev128(wv)
    return v.to_bytes(16, "little")


def _swap_raw(e0, e1, n):
    """endpoint values in the decoder's order: (v0, v1) per channel"""
    out = []
    for c in range(n):
        out += [int(e0[c]), int(e1[c])]
    return out


def encode_block(px, srgb):
    """px: 16 x 4 int (RGBA 8-bit, row-major 4x4) -> (16 bytes, the texels they decode to). The lowest alpha-weighted error of:
    a void extent (one colour), LA + 4-bit weights, RGB + 3-bit weights (opaque), RGBA + 2-bit or 3-bit weights, RGB + a
    separate alpha plane (2-bit weights each)."""
    px = np.asarray(px, np.int64).reshape(16, 4)
    if (px == px[0]).all():
        return _void(px[0]).to_bytes(16, "little"), np.broadcast_to(px[0], (16, 4)).copy()
    alpha = not (px[:, 3] == 255).all()
    aw = np.maximum(px[:, 3] / 255.0, 0.0) if alpha else np.ones(16)
    cands = []

    def add(blk):
        got = np.array(decode_block(blk, srgb), np.int64)
        cands.append((_cost(got, px, alpha), blk, got))

    grey = np.abs(px[:, :3] - px[:, :3].mean(1, keepdims=True)).max(1)
    if (grey * aw).max() <= 3:                                          # LA: grey texels
        la = px.copy()
        la[:, :3] = px[:, :3].mean(1, keepdims=True).round().astype(np.int64)
        q_end = _cquant(4, 64, 0)
        for e0, e1, idx, w in _try_plane(la, [0, 3], QUANT_16, q_end, srgb, np.ones(16)):
            raws = [_equant([e0[0]], q_end)[0][0], _equant([e1[0]], q_end)[0][0],
                    _equant([e0[3]], q_end)[0][0], _equant([e1[3]], q_end)[0][0]]
            add(_block(QUANT_16, 0, 4, raws, q_end, idx))
    if not alpha:                                                       # RGB, opaque
        q_end = _cquant(6, 48, 0)
        for e0, e1, idx, w in _try_plane(px, [0, 1, 2], QUANT_8, q_end, srgb, np.ones(16)):
            if e0[:3].sum() > e1[:3].sum():
                e0, e1, idx = e1, e0, 7 - idx
            raws = []
            for c in range(3):
                raws += [_equant([e0[c]], q_end)[0][0], _equant([e1[c]], q_end)[0][0]]
            add(_block(QUANT_8, 0, 8, raws, q_end, idx))
    for quant in (QUANT_4, QUANT_8):                                    # RGBA, one plane
        q_end = _cquant(8, 16 * Q_BITS[quant], 0)
        top = len(WUNQ[quant]) - 1
        for e0, e1, idx, w in _try_plane(px, [0, 1, 2, 3], quant, q_end, srgb, np.ones(16)):
            if e0[:3].sum() > e1[:3].sum():
                e0, e1, idx = e1, e0, top - idx
            raws = []
            for c in range(4):
                raws += [_equant([e0[c]], q_end)[0][0], _equant([e1[c]], q_end)[0][0]]
            add(_block(quant, 0, 12, raws, q_end, idx))
    if alpha:                                                           # RGB + alpha plane
        q_end = _cquant(8, 64, 1)
        rgb = _try_plane(px, [0, 1, 2], QUANT_4, q_end, srgb, aw + 1e-3)
        al = _try_plane(px, [3], QUANT_4, q_end, srgb, np.ones(16))
        bal = min(al, key=lambda r: float(((_texels(r[0], r[1], r[3], srgb)[:, 3] - px[:, 3]) ** 2).sum()))
        for e0, e1, idx, w in rgb:
            a0, a1, aidx = bal[0][3], bal[1][3], bal[2]
            if e0[:3].sum() > e1[:3].sum():
                e0, e1, idx = e1, e0, 3 - idx
            raws = []
            for c in range(3):
                raws += [_equant([e0[c]], q_end)[0][0], _equant([e1[c]], q_end)[0][0]]
            raws += [_equant([a0], q_end)[0][0], _equant([a1], q_end)[0][0]]
            inter = []
            for i in range(16):
                inter += [int(idx[i]), int(aidx[i])]
            add(_block(QUANT_4, 1, 12, raws, q_end, inter, ccs=3))
    best = min(cands, key=lambda c: c[0])
    return best[1], best[2]


def encode_image(img, srgb=True):
    """uint8 h x w x 4 -> linear 16-byte blocks (row-major). Every candidate block is decoded by decode_block (the port of the
    game's decoder) and scored on what it decodes to, so the bytes and the picture always agree."""
    h, w = img.shape[:2]
    bx, by = (w + 3) // 4, (h + 3) // 4
    pad = np.zeros((by * 4, bx * 4, 4), np.int64)
    pad[:h, :w] = img
    pad[h:, :w] = img[h - 1:h]          # edge texels repeat into the padding
    pad[:, w:] = pad[:, w - 1:w]
    out = bytearray()
    for j in range(by):
        for i in range(bx):
            blk, _ = encode_block(pad[j * 4:j * 4 + 4, i * 4:i * 4 + 4].reshape(16, 4), srgb)
            out += blk
    return bytes(out)
