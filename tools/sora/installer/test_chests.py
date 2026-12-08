"""Tests for chests.py (s320 chestabil: TotK's field chests from the player's romfs, for chest abilities) and the install's
chests step, on a small made-up romfs (romfs.bin + index.json, zstd map units with u64 Hash values, a ZsDic pack). No game data.
CHESTS_ROMFS=<a real TotK romfs folder> also reads that one (1406 field chests + 166 shrine chests, s324).
    python tools/sora/installer/test_chests.py"""
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import brand  # noqa: E402
import chests  # noqa: E402
import fakes  # noqa: E402
import kbuild  # noqa: E402
import test_shrines as ts  # noqa: E402   (zc, sarc: the made-up romfs pieces)


class U64(int):
    pass


def byml(root):
    """a little-endian BYML v7 of dicts / lists / str / float / int / U64 (0xD5, its 8 bytes by offset), as map units"""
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
    kt, st = table(keys), table(strs) if strs else 0

    def enc(x):
        if isinstance(x, dict):
            return 0xC1, node(x)
        if isinstance(x, list):
            return 0xC0, node(x)
        if isinstance(x, str):
            return 0xA0, strs.index(x)
        if isinstance(x, float):
            return 0xD2, struct.unpack("<I", struct.pack("<f", x))[0]
        if isinstance(x, U64):
            pad()
            o = len(out)
            out.extend(struct.pack("<Q", int(x)))
            return 0xD5, o
        return 0xD1, x & 0xFFFFFFFF

    def node(v):
        if isinstance(v, dict):
            items = sorted(v.items())
            vals = [enc(x) for _k, x in items]
            pad()
            o = len(out)
            out.extend(bytes([0xC1]) + len(items).to_bytes(3, "little"))
            for (k, _x), (t, w) in zip(items, vals):
                out.extend(keys.index(k).to_bytes(3, "little") + bytes([t]) + struct.pack("<I", w))
            return o
        vals = [enc(x) for x in v]
        pad()
        o = len(out)
        out.extend(bytes([0xC0]) + len(v).to_bytes(3, "little") + bytes(t for t, _w in vals))
        pad()
        for _t, w in vals:
            out.extend(struct.pack("<I", w))
        return o
    r = node(root)
    out[0:16] = b"YB" + struct.pack("<HIII", 7, kt, st, r)
    return bytes(out)


def unit(*actors):
    return ts.zc(byml({"Actors": list(actors)}))


def box(h, gyaml="TBox_Field_Iron"):
    return {"Gyaml": gyaml, "Hash": U64(h), "Translate": [1.0, 2.0, 3.0]}


def make_romfs(base):
    files = {
        "Pack/ZsDic.pack.zs": ts.zc(ts.sarc({})),
        "Banc/MainField/A-1_Static.bcett.byml.zs": unit(box(0x1111111111111111), box(0xF000000000000001),
                                                        {"Gyaml": "Enemy_Bokoblin", "Hash": U64(5)}),
        "Banc/MainField/A-1_Dynamic.bcett.byml.zs": unit(box(0x1111111111111111)),   # (the same chest twice: once)
        "Banc/MainField/Sky/StartIsland_Static.bcett.byml.zs": unit(box(0x2222, "TBox_Field_Stone")),
        "Banc/MainField/Cave/Cave_Test_Static.bcett.byml.zs": unit(box(0x3333)),
        "Banc/MinusField/X_Static.bcett.byml.zs": unit(box(0x4444)),
        "Banc/LargeDungeon/LD_Static.bcett.byml.zs": unit(box(0x5555)),
        "Banc/SmallDungeon/Dungeon000_Dynamic.bcett.byml.zs": unit(box(0x6666, "TBox_Dungeon_Stone")),   # (a shrine chest: area SmallDungeon, s324)
        "Banc/MainField/B-1_Static.bcett.byml.zs": unit({"Gyaml": "Obj_Tree", "Hash": U64(7)}),
        "Banc/MainField/C-1_Static.bcett.byml.zs": unit({"Gyaml": "TBox_Field_Wood", "Translate": [0.0, 0.0, 0.0]}),   # (no Hash)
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


def test_find(base):
    rom = make_romfs(base)
    logs = []
    c = chests.find(rom, logs.append)
    assert c == [(0x2222, "Sky"), (0x3333, "Cave"), (0x4444, "MinusField"), (0x5555, "LargeDungeon"), (0x6666, "SmallDungeon"),
                 (0x1111111111111111, "MainField"), (0xF000000000000001, "MainField")], c
    assert any("1 of the chests are shrine chests" in l for l in logs) and any("without an instance Hash" in l for l in logs), logs
    assert chests.areas(c) == "Cave 1, LargeDungeon 1, MainField 2, MinusField 1, Sky 1, SmallDungeon 1"
    out = os.path.join(base, "o", "world", "totk_chests.txt")
    assert chests.main(["--romfs", rom, "--out", out]) == 1 and not os.path.exists(out), "7 chests < 1000: refused"
    assert chests.main(["--romfs", rom, "--out", out, "--min", "7"]) == 0
    lines = open(out, encoding="ascii").read().split("\n")
    assert lines[0].startswith("# TKCH 1") and lines[1].startswith("#") and lines[2] == "0000000000002222\tSky", lines[:3]
    assert "f000000000000001\tMainField" in lines and len([l for l in lines if l and not l.startswith("#")]) == 7
    assert "0000000000006666	SmallDungeon" in lines
    assert lines[-1] == "" and not os.path.exists(out + ".tmp")
    assert chests.main(["--romfs", os.path.join(base, "nope"), "--out", out + "2"]) == 1, "no romfs: exit 1"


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
    r = kbuild.step_chests(c)
    assert r.get("failed") and not kbuild.current_chests(c, r), "7 chests < MIN_CHESTS: the step fails, not the install"
    assert any("could not be read" in l for l in c.logs), c.logs
    old = chests.MIN_CHESTS
    chests.MIN_CHESTS = 3
    try:
        r = kbuild.step_chests(c)
    finally:
        chests.MIN_CHESTS = old
    out = os.path.join(root, brand.SORA_DATA, "world", "totk_chests.txt")
    assert r == {"chests": 7, "sha256": kbuild.sha256(out)} and kbuild.current_chests(c, r), r
    k1 = kbuild.key_chests(c)
    assert k1 == kbuild.key_chests(c) and len(k1) > 8
    with open(os.path.join(rom, "romfs.bin"), "ab") as f:   # another romfs: another key
        f.write(b"x")
    assert kbuild.key_chests(c) != k1
    ph = [p for p, _l in kbuild.PHASES]   # (s321 gear: a step after chests; finish last)
    assert ph.index("shrines") < ph.index("chests") < ph.index("finish") == len(ph) - 1 and "chests" in kbuild.STEPS and kbuild.WEIGHT["chests"] >= 1
    import kgame
    import totkfind
    assert ("world/totk_chests.txt", "TOTK_SORA_CHESTS_FILE") in totkfind.MENU_ENV and kgame.LAUNCHER_REV >= 14


def test_real():
    rom = os.environ.get("CHESTS_ROMFS")
    if not rom:
        print("test_chests: CHESTS_ROMFS not set: the real romfs is not read")
        return
    c = chests.find(rom, lambda s: None)
    sd = sum(1 for _h, a in c if a == "SmallDungeon")
    assert len(c) == 1572 and len({h for h, _a in c}) == 1572 and sd == 166, (len(c), sd)
    print("test_chests: real romfs %s: 1572 chests, 166 of them shrine chests (%s)" % (rom, chests.areas(c)))


def main():
    with fakes.scratch("tokchs") as base:
        test_find(os.path.join(base, "a"))
        test_step(os.path.join(base, "b"))
        test_real()
    print("test_chests: ok")


if __name__ == "__main__":
    main()
