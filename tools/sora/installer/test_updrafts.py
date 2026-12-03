"""Tests for updrafts.py (s322 updraft: TotK's updraft columns from the player's TotK romfs, for Sora's KH2 glide) and the
install's updrafts step, on a small made-up romfs (test_shrines.py's builders). No game data.
UPDRAFTS_ROMFS=<a real TotK romfs folder> also reads that one (125 columns, 124 x WindSpeed 30 + the Flight Range's 15; s322 updraft2: the Wind Temple's Weak effect locator is no column).
    python tools/sora/installer/test_updrafts.py"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import brand  # noqa: E402
import fakes  # noqa: E402
import kbuild  # noqa: E402
import test_shrines as ts  # noqa: E402
import updrafts  # noqa: E402


def col(name, t, r=None, s=None):
    a = {"Gyaml": name, "Translate": [float(x) for x in t], "Hash": 1}
    if r is not None:
        a["Rotate"] = [float(x) for x in r]
    if s is not None:
        a["Scale"] = [float(x) for x in s] if isinstance(s, (list, tuple)) else float(s)
    return a


def pack(wind, ai=True):
    files = {"Actor/X.engine__actor__ActorParam.bgyml": ts.byml({"Category": "System"})}
    if ai:   # (s322 updraft2: the column AI; an EffectLocater pack has none)
        files["AI/AscendingCurrent.root.ainb"] = b"AIB "
    if wind is not None:
        files["GameParameter/AscendingCurrentParam/X.game__object__AscendingCurrentParam.bgyml"] = ts.byml({"WindSpeed": float(wind)})
    else:
        files["GameParameter/AscendingCurrentParam/X.game__object__AscendingCurrentParam.bgyml"] = ts.byml({"Other": 1})
    return ts.zc(ts.sarc(files))


def make_romfs(base):
    import json
    files = {
        "Pack/ZsDic.pack.zs": ts.zc(ts.sarc({})),
        "Pack/Actor/AscendingCurrent.pack.zs": pack(None),                    # (no WindSpeed: TotK's default 30)
        "Pack/Actor/AscendingCurrent_FlightTraining.pack.zs": pack(15),
        "Pack/Actor/AscendingCurrent_LargeDungeonWind_Weak.pack.zs": pack(None, ai=False),   # (s322 updraft2: an EffectLocater)
        "Banc/MainField/A-1_Static.bcett.byml.zs": ts.unit(col("AscendingCurrent", (100, 50, -200), None, (6, 20, 6)),
                                                           col("AscendingCurrentControlActor", (1, 2, 3)),
                                                           col("AscendingCurrent_FlightTraining", (-10, 5, 7), (0, 0.5, 0), (3, 15, 3)),
                                                           col("AscendingCurrent_LargeDungeonWind_Weak", (40, 60, 40)),   # (no column AI: skipped)
                                                           {"Gyaml": "Enemy_Bokoblin", "Translate": [0.0, 0.0, 0.0]}),
        "Banc/MainField/A-1_Dynamic.bcett.byml.zs": ts.unit(col("AscendingCurrent", (100, 50, -200), None, (6, 20, 6))),   # (twice: once)
        "Banc/MainField/Sky/Isle_Static.bcett.byml.zs": ts.unit(col("AscendingCurrent_Side", (5, 1500, 5), (-math.pi / 2, 0, 0), 2.0)),
        "Banc/MainField/B-1_Static.bcett.byml.zs": ts.unit(col("AscendingCurrent", (7, 8, 9), None, (1, -2, 1)),   # (a negative scale: skipped)
                                                           {"Gyaml": "AscendingCurrent"}),                         # (no place: skipped)
        "Banc/LargeDungeon/LargeDungeonThunder_Static.bcett.byml.zs": ts.unit(col("AscendingCurrent", (20, 104, -20))),   # (not MainField)
        "Banc/SmallDungeon/Dungeon040_Static.bcett.byml.zs": ts.unit(col("AscendingCurrent_Side", (0, 307, 79))),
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


def test_rot():
    R = updrafts.rot_matrix([0, 0, 0])
    assert R == [[1, 0, 0], [0, 1, 0], [0, 0, 1]] or all(abs(R[i][j] - (i == j)) < 1e-12 for i in range(3) for j in range(3))
    R = updrafts.rot_matrix([-math.pi / 2, 0, 0])   # (a Side column: its up = R's y column = world -z... (0, 0, -1))
    up = [R[0][1], R[1][1], R[2][1]]
    assert abs(up[0]) < 1e-9 and abs(up[1]) < 1e-9 and abs(abs(up[2]) - 1) < 1e-9, up
    R = updrafts.rot_matrix([0, 0.5, 0])   # (yaw only: world x of local +z = sin 0.5, as shrines.yaw_of)
    assert abs(R[0][2] - math.sin(0.5)) < 1e-9 and abs(R[2][2] - math.cos(0.5)) < 1e-9


def test_find(base):
    rom = make_romfs(base)
    logs = []
    rows = updrafts.find(rom, logs.append)
    assert len(rows) == 3, rows
    by = {tuple(r[0]): r for r in rows}
    a = by[(100.0, 50.0, -200.0)]
    assert a[2] == [6.0, 20.0, 6.0] and a[3] == 30.0, a
    f = by[(-10.0, 5.0, 7.0)]
    assert f[3] == 15.0 and abs(f[1][0][2] - math.sin(0.5)) < 1e-6, f
    s = by[(5.0, 1500.0, 5.0)]
    assert s[2] == [2.0, 2.0, 2.0] and s[3] == 30.0, "a scalar Scale; no pack = TotK's default"
    assert [r[0][0] for r in rows] == sorted(r[0][0] for r in rows), "sorted by x"
    assert any("2 skipped" in l for l in logs), logs
    assert any("not columns (no column AI): AscendingCurrent_LargeDungeonWind_Weak" in l for l in logs), logs
    out = os.path.join(base, "o", "world", "totk_updrafts.txt")
    assert updrafts.main(["--romfs", rom, "--out", out]) == 1 and not os.path.exists(out), "3 columns < 40: refused"
    assert updrafts.main(["--romfs", rom, "--out", out, "--min", "3"]) == 0
    lines = open(out, encoding="utf-8").read().split("\n")
    assert lines[0] == "updrafts v1 3" and lines[-1] == "" and len(lines) == 5, lines
    assert all(len(l.split(" ")) == 16 for l in lines[1:4]), lines
    assert lines[1].split(" ")[0] == "-10.0000" and lines[1].split(" ")[15] == "15.0000", lines[1]
    assert not os.path.exists(out + ".tmp")
    assert updrafts.main(["--romfs", os.path.join(base, "nope"), "--out", out + "2"]) == 1, "no romfs: exit 1"


def test_step(base):
    rom = make_romfs(os.path.join(base, "t"))
    root = os.path.join(base, "root")
    os.makedirs(root)
    c = ts._Ctx(root, rom)
    r = kbuild.step_updrafts(c)
    assert r.get("failed") and not kbuild.current_updrafts(c, r), "3 columns < MIN_ROWS: the step fails, not the install"
    assert any("could not be read" in l for l in c.logs), c.logs
    old = updrafts.MIN_ROWS
    updrafts.MIN_ROWS = 3
    try:
        r = kbuild.step_updrafts(c)
    finally:
        updrafts.MIN_ROWS = old
    out = os.path.join(root, brand.SORA_DATA, "world", "totk_updrafts.txt")
    assert r == {"columns": 3, "sha256": kbuild.sha256(out)} and kbuild.current_updrafts(c, r), r
    k1 = kbuild.key_updrafts(c)
    assert k1 == kbuild.key_updrafts(c) and len(k1) > 8
    with open(os.path.join(rom, "romfs.bin"), "ab") as f:   # another romfs: another key
        f.write(b"x")
    assert kbuild.key_updrafts(c) != k1
    ph = [p for p, _l in kbuild.PHASES]
    assert ph.index("gear") < ph.index("updrafts") < ph.index("finish") == len(ph) - 1 and "updrafts" in kbuild.STEPS and kbuild.WEIGHT["updrafts"] >= 1
    import totkfind
    assert ("world/totk_updrafts.txt", "TOTK_SORA_UPDRAFTS_FILE") in totkfind.MENU_ENV


def test_real():
    rom = os.environ.get("UPDRAFTS_ROMFS")
    if not rom:
        print("test_updrafts: UPDRAFTS_ROMFS not set: the real romfs is not read")
        return
    rows = updrafts.find(rom, lambda s: None)
    w = {}
    for r in rows:
        w[r[3]] = w.get(r[3], 0) + 1
    assert len(rows) == 125 and w == {30.0: 124, 15.0: 1}, (len(rows), w)
    near = [r for r in rows if math.hypot(r[0][0], r[0][2]) < 600]
    assert not near, "a MainField column within 600 m of the shrines' frame: %s" % near[:2]
    print("test_updrafts: real romfs %s: 125 columns %s" % (rom, w))


def main():
    with fakes.scratch("tokupd") as base:
        test_rot()
        test_find(os.path.join(base, "a"))
        test_step(os.path.join(base, "b"))
        test_real()
    print("test_updrafts: ok")


if __name__ == "__main__":
    main()
