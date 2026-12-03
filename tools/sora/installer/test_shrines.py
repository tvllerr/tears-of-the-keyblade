"""Tests for shrines.py (s320 shrines: the save points' shrine doors from the player's TotK romfs) and the install's shrines
step, on a small made-up romfs (romfs.bin + index.json, zstd map units, a ZsDic pack, a Mals text archive). No game data.
SHRINES_ROMFS=<a real TotK romfs folder> also reads that one (152 doors, the 4 Great Sky Island doors as compiled).
    python tools/sora/installer/test_shrines.py"""
import json
import math
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import brand  # noqa: E402
import fakes  # noqa: E402
import kbuild  # noqa: E402
import shrines  # noqa: E402

try:
    from compression import zstd as _z

    def zc(b):
        return _z.compress(b)
except ImportError:
    import zstandard as _zs

    def zc(b):
        return _zs.ZstdCompressor().compress(b)


def byml(root):
    """a little-endian BYML v7 of dicts / lists / str / float / int (what map units use)"""
    keys, strs = set(), set()

    def collect(v):
        if isinstance(v, dict):
            for k, x in v.items():
                keys.add(k)
                collect(x)
        elif isinstance(v, list):
            for x in v:
                collect(x)
        elif isinstance(v, str):
            strs.add(v)
    collect(root)
    keys, strs = sorted(keys), sorted(strs)
    out = bytearray(16)

    def pad():
        while len(out) % 4:
            out.append(0)

    def table(lst):
        o, n = len(out), len(lst)
        body, offs = bytearray(), []
        for s in lst:
            offs.append(4 + 4 * (n + 1) + len(body))
            body += s.encode() + b"\0"
        offs.append(4 + 4 * (n + 1) + len(body))
        out.extend(bytes([0xC2]) + n.to_bytes(3, "little") + b"".join(struct.pack("<I", x) for x in offs) + body)
        pad()
        return o

    kt, st = table(keys), table(strs)

    def enc(x):
        if isinstance(x, dict):
            return 0xC1, node(x)
        if isinstance(x, list):
            return 0xC0, node(x)
        if isinstance(x, str):
            return 0xA0, strs.index(x)
        if isinstance(x, float):
            return 0xD2, struct.unpack("<I", struct.pack("<f", x))[0]
        return 0xD1, x & 0xFFFFFFFF

    def node(v):
        if isinstance(v, dict):
            items = sorted(v.items())
            vals = [enc(x) for _k, x in items]
            o = len(out)
            out.extend(bytes([0xC1]) + len(items).to_bytes(3, "little"))
            for (k, _x), (t, w) in zip(items, vals):
                out.extend(keys.index(k).to_bytes(3, "little") + bytes([t]) + struct.pack("<I", w))
            return o
        vals = [enc(x) for x in v]
        o = len(out)
        out.extend(bytes([0xC0]) + len(v).to_bytes(3, "little") + bytes(t for t, _w in vals))
        pad()
        for _t, w in vals:
            out.extend(struct.pack("<I", w))
        return o
    r = node(root)
    out[0:16] = b"YB" + struct.pack("<HIII", 7, kt, st, r)
    return bytes(out)


def sarc(files):
    """a little-endian SARC of name -> bytes"""
    names = bytearray()
    offs = []
    for n in files:
        offs.append(len(names))
        names += n.encode() + b"\0"
        while len(names) % 4:
            names.append(0)
    data, nodes = bytearray(), bytearray()
    for i, (n, b) in enumerate(files.items()):
        while len(data) % 8:
            data.append(0)
        nodes += struct.pack("<4I", i, 0x01000000 | (offs[i] // 4), len(data), len(data) + len(b))
        data += b
    head = 0x14 + 12 + len(nodes) + 8 + len(names)
    start = (head + 7) & ~7
    out = (b"SARC" + struct.pack("<H", 0x14) + b"\xff\xfe" + struct.pack("<IIHH", start + len(data), start, 0x100, 0) +
           b"SFAT" + struct.pack("<HHI", 12, len(files), 0x65) + bytes(nodes) + b"SFNT" + struct.pack("<HH", 8, 0) + bytes(names))
    return out + b"\0" * (start - len(out)) + bytes(data)


def msbt(texts):
    """a little-endian MSBT of label -> text (one label per hash slot)"""
    labels = list(texts)
    lbl = bytearray(struct.pack("<I", len(labels)))
    body = bytearray()
    base = 4 + 8 * len(labels)
    for i, k in enumerate(labels):
        lbl += struct.pack("<II", 1, base + len(body))
        body += bytes([len(k)]) + k.encode() + struct.pack("<I", i)
    lbl += body
    strs = [texts[k].encode("utf-16-le") + b"\0\0" for k in labels]
    txt = bytearray(struct.pack("<I", len(strs)))
    o = 4 + 4 * len(strs)
    for s in strs:
        txt += struct.pack("<I", o)
        o += len(s)
    for s in strs:
        txt += s
    out = bytearray(b"MsgStdBn" + b"\xff\xfe" + b"\0\0" + b"\x03\x01" + struct.pack("<H", 2) + b"\0" * 16)
    for mg, d in ((b"LBL1", lbl), (b"TXT2", txt)):
        out += mg + struct.pack("<I", len(d)) + b"\0" * 8 + d
        while len(out) % 16:
            out.append(0xAB)
    return bytes(out)


def unit(*actors):
    return zc(byml({"Actors": list(actors)}))


def door(dg, t, r, gyaml=shrines.ENTRANCE):
    return {"Gyaml": gyaml, "Translate": [float(x) for x in t], "Rotate": [float(x) for x in r], "Dynamic": {"DungeonIndexStr": dg},
            "Hash": 1}


PI = math.pi


def make_romfs(base):
    files = {
        "Pack/ZsDic.pack.zs": zc(sarc({})),
        "Banc/MainField/A-1_Static.bcett.byml.zs": unit(door("Dungeon005", (100, 50, -200), (0, 0.5, 0)),
                                                        door("Dungeon005", (1, 2, 3), (0, 0, 0), "DgnObj_ZonauShrineEntranceGate_A_01"),
                                                        {"Gyaml": "Enemy_Bokoblin", "Translate": [0.0, 0.0, 0.0]}),
        "Banc/MainField/B-1_Static.bcett.byml.zs": unit(door("Dungeon005", (9, 9, 9), (0, 0, 0))),   # (twice: the first kept)
        "Banc/MainField/A-1_Dynamic.bcett.byml.zs": unit({"Gyaml": "Obj_Tree", "Translate": [1.0, 2.0, 3.0]}),
        "Banc/MainField/Sky/StartIsland_Static.bcett.byml.zs": unit(door("Dungeon060", (275.165, 1565.382, 911.742), (0, -0.2618, 0)),
                                                                    door("Dungeon061", (709.017, 1689.75, 1383.68), (-PI, 0.1134464, -PI))),
        "Banc/MainField/Cave/Cave_Test_0001_Static.bcett.byml.zs": unit(door("Dungeon073", (1842.0, 468.7, -2843.0), (0, -0.1554, 0))),
        "Banc/MainField/Castle/Set_Test_Static.bcett.byml.zs": unit(door("Dungeon010", (-177.9, 385.2, -1169.7), (PI, -1.1781, -PI))),
        "Banc/LargeDungeon/LargeDungeonHyruleCastle_Static.bcett.byml.zs": unit(door("Dungeon099", (36, 170, -148), (0, 0, 0))),
        "Banc/MainField/C-1_Static.bcett.byml.zs": unit(door("NotADungeon", (5, 5, 5), (0, 0, 0))),
        "Mals/USen.Product.142.sarc.zs": zc(sarc({"LocationMsg/Dungeon.msbt": msbt({"0005": "Test Shrine", "0060": "Ukouh Shrine",
                                                                                    "0005_sub": "A Test"})})),
    }
    rom = os.path.join(base, "romfs")
    os.makedirs(rom)
    index, blob = [], bytearray()
    for p, b in files.items():
        index.append({"path": p, "offset": len(blob), "size": len(b)})
        blob += b
    with open(os.path.join(rom, "romfs.bin"), "wb") as f:
        f.write(blob)
    with open(os.path.join(rom, "index.json"), "w", encoding="utf-8") as f:
        json.dump({"status": "ok", "files": index}, f)
    return rom


def test_yaw():
    assert abs(shrines.yaw_of([0, 0.7, 0]) - 0.7) < 1e-9
    assert abs(shrines.yaw_of([-PI, 0.1134, -PI]) - (PI - 0.1134)) < 1e-6, "R10: [-pi, t, -pi] = pi - t"
    assert abs(shrines.yaw_of([PI, -1.0472, PI]) - (-PI + 1.0472)) < 1e-6
    assert abs(shrines.yaw_of([0.0033, -0.0, -0.1337])) < 1e-3, "a tilted door still faces +z"
    assert shrines.yaw_of(None) == 0.0 and abs(shrines.yaw_of([0, PI / 2]) - PI / 2) < 1e-9


def test_find(base):
    rom = make_romfs(base)
    logs = []
    d = shrines.find(rom, logs.append)
    ids = [x[0] for x in d]
    assert ids == ["Dungeon005", "Dungeon010", "Dungeon060", "Dungeon061", "Dungeon073"], d
    by = {x[0]: x for x in d}
    assert by["Dungeon005"][1:4] == (100.0, 50.0, -200.0) and abs(by["Dungeon005"][4] - 0.5) < 1e-6 and by["Dungeon005"][5] == "surface"
    assert by["Dungeon005"][6] == "Test Shrine" and by["Dungeon060"][6] == "Ukouh Shrine" and by["Dungeon073"][6] == ""
    assert by["Dungeon060"][5] == "sky" and by["Dungeon073"][5] == "cave" and by["Dungeon010"][5] == "castle"
    assert abs(by["Dungeon061"][4] - 3.02815) < 1e-4, by["Dungeon061"]
    assert "Dungeon099" not in by, "LargeDungeon's copy is another scene: skipped"
    assert any("Dungeon005 twice" in l for l in logs) and any("without a shrine id" in l for l in logs), logs
    out = os.path.join(base, "o", "world", "totk_shrines.txt")
    assert shrines.main(["--romfs", rom, "--out", out]) == 1 and not os.path.exists(out), "5 doors < 100: refused"
    assert shrines.main(["--romfs", rom, "--out", out, "--min", "5"]) == 0
    lines = open(out, encoding="utf-8").read().split("\n")
    assert lines[0].startswith("# TKSH 1") and lines[2].split("\t") == ["Dungeon005", "100.000", "50.000", "-200.000", "0.50000",
                                                                       "surface", "Test Shrine"], lines[:3]
    assert len([l for l in lines if l and not l.startswith("#")]) == 5 and not os.path.exists(out + ".tmp")
    assert shrines.main(["--romfs", os.path.join(base, "nope"), "--out", out + "2"]) == 1, "no romfs: exit 1"


class _Ctx:
    def __init__(self, root, romfs):
        self.root, self.totk = root, {"romfs": romfs, "release": "0.5.2-rc1"}
        self.guard = kbuild.Guard(root, [romfs])
        self.logs = []
        self.log = self.logs.append
        self.progress = lambda *a: None


def test_step(base):
    rom = make_romfs(os.path.join(base, "t"))
    root = os.path.join(base, "root")
    os.makedirs(root)
    c = _Ctx(root, rom)
    r = kbuild.step_shrines(c)
    assert r.get("failed") and not kbuild.current_shrines(c, r), "5 doors < MIN_DOORS: the step fails, not the install"
    assert any("could not be read" in l for l in c.logs), c.logs
    old = shrines.MIN_DOORS
    shrines.MIN_DOORS = 3
    try:
        r = kbuild.step_shrines(c)
    finally:
        shrines.MIN_DOORS = old
    out = os.path.join(root, brand.SORA_DATA, "world", "totk_shrines.txt")
    assert r == {"doors": 5, "sha256": kbuild.sha256(out)} and kbuild.current_shrines(c, r), r
    k1 = kbuild.key_shrines(c)
    assert k1 == kbuild.key_shrines(c) and len(k1) > 8
    with open(os.path.join(rom, "romfs.bin"), "ab") as f:   # another romfs: another key
        f.write(b"x")
    assert kbuild.key_shrines(c) != k1
    ph = [p for p, _l in kbuild.PHASES]   # (s321 gear: steps after shrines; finish last)
    assert ph.index("prompts") < ph.index("shrines") < ph.index("finish") == len(ph) - 1 and "shrines" in kbuild.STEPS and kbuild.WEIGHT["shrines"] >= 1
    import totkfind
    assert ("world/totk_shrines.txt", "TOTK_SORA_SAVEPT_FILE") in totkfind.MENU_ENV


def test_real():
    rom = os.environ.get("SHRINES_ROMFS")
    if not rom:
        print("test_shrines: SHRINES_ROMFS not set: the real romfs is not read")
        return
    d = shrines.find(rom, lambda s: None)
    kinds = {}
    for x in d:
        kinds[x[5]] = kinds.get(x[5], 0) + 1
    assert len(d) == 152 and len({x[0] for x in d}) == 152, len(d)
    assert kinds == {"surface": 90, "sky": 32, "cave": 29, "castle": 1}, kinds
    sky = {"Dungeon060": (275.165, 1565.382, 911.742, -0.2618), "Dungeon061": (709.017, 1689.75, 1383.68, 3.0282),
           "Dungeon062": (25.067, 1513.85, 1503.598, 1.5708), "Dungeon063": (390.495, 2404.007, 1661.954, -2.0944)}
    by = {x[0]: x for x in d}
    for k, v in sky.items():   # (tools/sora/driver/sora_totk_savept.h SV_DOOR, s320 world)
        assert all(abs(a - b) < 1e-3 for a, b in zip(by[k][1:5], v)), (k, by[k], v)
    print("test_shrines: real romfs %s: 152 doors %s" % (rom, kinds))


def main():
    with fakes.scratch("tokshr") as base:
        test_yaw()
        test_find(os.path.join(base, "a"))
        test_step(os.path.join(base, "b"))
        test_real()
    print("test_shrines: ok")


if __name__ == "__main__":
    main()
