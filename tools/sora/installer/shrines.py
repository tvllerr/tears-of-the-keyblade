"""Tears of the Keyblade (s320 shrines): where TotK's shrine doors are, read from the player's OWN TotK romfs at install time,
for KH2's save points (tools/sora/driver/sora_totk_savept.h). Like Legend of Kairi's save point beside each shrine door
(LoK runtime/sora_savept.h SV_DOOR / sv_place); LoK hand-copied its 5 Great Plateau doors, Tears reads every one from the
player's files so no game data ships (upstream AGENTS.md: game content never in git or a release).

  python shrines.py --romfs <TotK install>/romfs --out <root>/sora-data/world/totk_shrines.txt

What it reads (VERIFIED s320 on TotK 1.4.3's romfs, sb/s320/shrines/scan2.py): every Banc/MainField/** map unit
(*.bcett.byml.zs: the surface sections A-1..J-8, Sky/, Cave/, Castle/), every actor DgnObj_ZonauShrineEntrance_A_01 (the
shrine's entrance; Dynamic.DungeonIndexStr = "Dungeon060") -> 152 doors, one per shrine (90 surface, 32 sky, 29 in caves, 1 on
Hyrule Castle). Banc/LargeDungeon/LargeDungeonHyruleCastle has one more copy labelled Dungeon073 in that scene's own coordinates:
not MainField, skipped. The names come from Mals/USen.Product.*.sarc.zs LocationMsg/Dungeon.msbt (label "0060"), "" if missing.

Output: a text file (UTF-8, LF), one door per line, tab-separated:  id  x  y  z  yaw  kind  name
yaw = the heading of the door's local +Z (forward = (sin yaw, cos yaw), as LoK); kind = surface | sky | cave | castle.
Exit code 0 = written (prints "[shrines] <n> shrine doors -> <out>"); 1 = failed (nothing written).
Runs on the TotK build kit's python 3.14 (compression.zstd); the dev venv (3.12) uses the zstandard package.
"""
import argparse
import json
import math
import os
import re
import struct
import sys
import time

MAGIC = "TKSH 1"
MIN_DOORS = 100        # fewer = a wrong romfs (TotK 1.4.3 has 152)
ENTRANCE = "DgnObj_ZonauShrineEntrance_A_01"
PREFIX = "Banc/MainField/"
SUFFIX = ".bcett.byml.zs"

try:                                    # python 3.14 (the build kit's)
    from compression import zstd as _z

    def _dict(b):
        return _z.ZstdDict(b)

    def _dict_id(d):
        return d.dict_id

    def _frame_dict(b):
        return _z.get_frame_info(b).dictionary_id

    def _unz(b, d):
        return _z.decompress(b, zstd_dict=d) if d is not None else _z.decompress(b)
except ImportError:                     # the dev venv
    import zstandard as _zs

    def _dict(b):
        return _zs.ZstdCompressionDict(b)

    def _dict_id(d):
        return d.dict_id()

    def _frame_dict(b):
        return _zs.get_frame_parameters(b).dict_id

    def _unz(b, d):
        z = _zs.ZstdDecompressor(dict_data=d) if d is not None else _zs.ZstdDecompressor()
        return z.decompress(b, max_output_size=1 << 28)


class Romfs:
    """romfs.bin + index.json of a TotK Recomp install (tools/extract.py's layout), read only"""

    def __init__(self, folder):
        with open(os.path.join(folder, "index.json"), encoding="utf-8") as f:
            self.files = {e["path"]: (e["offset"], e["size"]) for e in json.load(f)["files"]}
        self.f = open(os.path.join(folder, "romfs.bin"), "rb")
        self.dicts = {}
        pack = _unz(self.raw("Pack/ZsDic.pack.zs"), None)
        for name, (lo, hi) in sarc(pack).items():
            d = _dict(pack[lo:hi])
            self.dicts[_dict_id(d)] = d

    def raw(self, path):
        off, size = self.files[path]
        self.f.seek(off)
        b = self.f.read(size)
        if len(b) != size:
            raise IOError("short read: " + path)
        return b

    def get(self, path):
        b = self.raw(path)
        return _unz(b, self.dicts.get(_frame_dict(b))) if path.endswith(".zs") else b

    def close(self):
        self.f.close()


def sarc(data):
    """name -> (start, end) of every SARC member (little endian, as TotK's)"""
    if data[:4] != b"SARC":
        raise ValueError("not a SARC")
    header, start = struct.unpack_from("<H", data, 4)[0], struct.unpack_from("<I", data, 0x0C)[0]
    count = struct.unpack_from("<H", data, header + 6)[0]
    names = header + 12 + count * 16 + 8
    out = {}
    for i in range(count):
        _h, attr, lo, hi = struct.unpack_from("<4I", data, header + 12 + i * 16)
        o = names + (attr & 0xFFFFFF) * 4
        out[data[o:data.index(0, o)].decode("utf-8")] = (start + lo, start + hi)
    return out


class Byml:
    """BYML v7 reader, only what map units use (little endian, TotK)"""

    def __init__(self, b):
        if b[:2] != b"YB":
            raise ValueError("not a little-endian BYML")
        self.b = b
        kt, st, root = struct.unpack_from("<III", b, 4)
        self.keys = self.table(kt) if kt else []
        self.strs = self.table(st) if st else []
        self.root = self.node(root) if root else None

    def u24(self, o):
        return int.from_bytes(self.b[o:o + 3], "little")

    def table(self, o):
        n = self.u24(o + 1)
        out = []
        for i in range(n):
            s = o + struct.unpack_from("<I", self.b, o + 4 + 4 * i)[0]
            out.append(self.b[s:self.b.index(0, s)].decode("utf-8", "replace"))
        return out

    def val(self, t, v):
        if t in (0xC0, 0xC1, 0x20, 0x21):
            return self.node(v)
        if t == 0xA0:
            return self.strs[v]
        if t == 0xD0:
            return bool(v)
        if t == 0xD1:
            return v - (1 << 32) if v >= 1 << 31 else v
        if t == 0xD2:
            return struct.unpack("<f", struct.pack("<I", v))[0]
        if t == 0xD3:
            return v
        if t in (0xD4, 0xD5, 0xD6):
            return struct.unpack_from({0xD4: "<q", 0xD5: "<Q", 0xD6: "<d"}[t], self.b, v)[0]
        return None             # (binary, null, unknown: not needed here)

    def node(self, o):
        t, n = self.b[o], self.u24(o + 1)
        if t == 0xC0:
            vo = o + 4 + ((n + 3) & ~3)
            return [self.val(self.b[o + 4 + i], struct.unpack_from("<I", self.b, vo + 4 * i)[0]) for i in range(n)]
        if t == 0xC1:
            d = {}
            for i in range(n):
                eo = o + 4 + 8 * i
                d[self.keys[self.u24(eo)]] = self.val(self.b[eo + 3], struct.unpack_from("<I", self.b, eo + 4)[0])
            return d
        if t in (0x20, 0x21):
            w = 8 if t == 0x20 else 12
            d = {}
            for i in range(n):
                eo = o + 4 + w * i
                h = struct.unpack_from("<I" if t == 0x20 else "<Q", self.b, eo)[0]
                d[h] = self.val(self.b[o + 4 + w * n + i], struct.unpack_from("<I", self.b, eo + w - 4)[0])
            return d
        raise ValueError("BYML node type %02x at %x" % (t, o))


def yaw_of(rot):
    """the heading of the actor's local +Z after Rotate [rx, ry, rz] (radians, R = Rz Ry Rx): atan2(f.x, f.z).
    [0, t, 0] -> t; [+-pi, t, +-pi] -> pi - t (S320_HELPER_RECON2 R10's rule, which this reproduces)"""
    rx, ry, rz = (float(a) for a in (list(rot or []) + [0, 0, 0])[:3])
    # R x (0,0,1): Rx -> (0, -sin rx, cos rx); Ry; Rz
    x, y, z = 0.0, -math.sin(rx), math.cos(rx)
    x, z = x * math.cos(ry) + z * math.sin(ry), -x * math.sin(ry) + z * math.cos(ry)
    x, y = x * math.cos(rz) - y * math.sin(rz), x * math.sin(rz) + y * math.cos(rz)
    return math.atan2(x, z) if abs(x) + abs(z) > 1e-6 else 0.0


def kind_of(path):
    rest = path[len(PREFIX):]
    return rest.split("/")[0].lower() if "/" in rest else "surface"


def msbt(b):
    """label -> text of an MSBT (UTF-16; tags dropped)"""
    if b[:8] != b"MsgStdBn":
        raise ValueError("not an MSBT")
    e = "<" if b[8:10] == b"\xff\xfe" else ">"
    nsec = struct.unpack_from(e + "H", b, 0x0E)[0]
    p, labels, texts = 0x20, {}, []
    for _ in range(nsec):
        mg, sz = b[p:p + 4], struct.unpack_from(e + "I", b, p + 4)[0]
        d = b[p + 0x10:p + 0x10 + sz]
        if mg == b"LBL1":
            for i in range(struct.unpack_from(e + "I", d, 0)[0]):
                cnt, q = struct.unpack_from(e + "II", d, 4 + 8 * i)
                for _ in range(cnt):
                    ln = d[q]
                    labels[d[q + 1:q + 1 + ln].decode("utf-8", "replace")] = struct.unpack_from(e + "I", d, q + 1 + ln)[0]
                    q += 5 + ln
        elif mg == b"TXT2":
            n = struct.unpack_from(e + "I", d, 0)[0]
            offs = list(struct.unpack_from(e + "%dI" % n, d, 4)) + [sz]
            for i in range(n):
                raw, out, k = d[offs[i]:offs[i + 1]], [], 0
                while k + 1 < len(raw):
                    c = struct.unpack_from(e + "H", raw, k)[0]
                    if c == 0x0E:                     # a tag: group, type, size, size bytes
                        k += 6 + struct.unpack_from(e + "H", raw, k + 6)[0] + 2
                        continue
                    if c == 0x0F:                     # a tag end: group, type
                        k += 6
                        continue
                    if c == 0:
                        break
                    out.append(chr(c))
                    k += 2
                texts.append("".join(out))
        p = (p + 0x10 + sz + 15) & ~15
    return {k: texts[v] for k, v in labels.items() if v < len(texts)}


def names(rom):
    """'0060' -> 'Ukouh Shrine' (English); {} when the text is not there"""
    try:
        mals = sorted(p for p in rom.files if re.match(r"Mals/USen\.Product\.\d+\.sarc\.zs$", p))
        if not mals:
            return {}
        data = rom.get(mals[-1])
        lo, hi = sarc(data)["LocationMsg/Dungeon.msbt"]
        return msbt(data[lo:hi])
    except Exception as e:        # (the names are only for the log)
        print("[shrines] no shrine names (%s)" % e, flush=True)
        return {}


def find(romfs, log=print):
    """-> sorted list of (id, x, y, z, yaw, kind, name) for every shrine entrance in MainField"""
    rom = Romfs(romfs)
    try:
        units = sorted(p for p in rom.files if p.startswith(PREFIX) and p.endswith(SUFFIX))
        doors, seen = {}, 0
        tag = ENTRANCE.encode()
        for p in units:
            raw = rom.get(p)
            if tag not in raw:
                continue
            seen += 1
            for a in Byml(raw).root.get("Actors") or []:
                if not isinstance(a, dict) or a.get("Gyaml") != ENTRANCE:
                    continue
                dg = (a.get("Dynamic") or {}).get("DungeonIndexStr")
                t = a.get("Translate")
                if not isinstance(dg, str) or not re.match(r"Dungeon\d{3}$", dg) or not t or len(t) < 3:
                    log("[shrines] skipped an entrance without a shrine id in %s" % p)
                    continue
                if dg in doors:
                    log("[shrines] %s twice (%s and %s): kept the first" % (dg, doors[dg][6], p))
                    continue
                doors[dg] = (dg, float(t[0]), float(t[1]), float(t[2]), yaw_of(a.get("Rotate")), kind_of(p), p)
        nm = names(rom)
    finally:
        rom.close()
    log("[shrines] %d map units read, %d with an entrance" % (len(units), seen))
    return [d[:6] + (nm.get("%04d" % int(d[0][7:]), ""),) for _k, d in sorted(doors.items())]


def write(out, doors):
    tmp = out + ".tmp"
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with open(tmp, "w", encoding="utf-8", newline="\n") as f:
        f.write("# %s: Tears of the Keyblade's save point doors, read on this PC from your own TotK files by shrines.py.\n" % MAGIC)
        f.write("# id\tx\ty\tz\tyaw\tkind\tname (%d doors)\n" % len(doors))
        for d in doors:
            f.write("%s\t%.3f\t%.3f\t%.3f\t%.5f\t%s\t%s\n" % (d[0], d[1], d[2], d[3], d[4], d[5], d[6].replace("\t", " ")))
    os.replace(tmp, out)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--romfs", required=True, help="the TotK install's romfs folder (romfs.bin + index.json), only read")
    ap.add_argument("--out", required=True)
    ap.add_argument("--min", type=int, default=MIN_DOORS, help="fail below this many doors (a wrong romfs)")
    a = ap.parse_args(argv)
    t0 = time.time()
    try:
        doors = find(a.romfs, lambda s: print(s, flush=True))
    except Exception as e:
        print("[shrines] FAILED reading %s: %s" % (a.romfs, e), flush=True)
        return 1
    if len(doors) < a.min:
        print("[shrines] FAILED: only %d shrine doors found (want >= %d)" % (len(doors), a.min), flush=True)
        return 1
    write(a.out, doors)
    kinds = {}
    for d in doors:
        kinds[d[5]] = kinds.get(d[5], 0) + 1
    print("[shrines] %d shrine doors (%s) -> %s in %.1f s" % (len(doors), ", ".join("%s %d" % kv for kv in sorted(kinds.items())),
                                                            a.out, time.time() - t0), flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
