"""Tests for worldobj.py (s323 worldobj: TotK's world objects the Keyblade breaks, fells, chops, sets off or flips, from the
player's TotK romfs, for tools/sora/driver/sora_totk_world.h) and the install's worldobj step, on a small made-up romfs
(test_gear.py's builders: zstd actor packs, BYML param files with $parent chains). No game data: every actor name below
except the few words the kinds key on (SwitchHit, BarrelBomb, LoK's burn words), and every number, is invented.
WORLDOBJ_ROMFS=<a real TotK romfs folder> also reads that one (TotK 1.4.3: 264 rows, s323).
    python tools/sora/installer/test_worldobj.py"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import brand  # noqa: E402
import fakes  # noqa: E402
import kbuild  # noqa: E402
import test_shrines as ts  # noqa: E402   (zc, sarc, _Ctx)
import test_gear as tg  # noqa: E402   (comp, work, pack)
import worldobj  # noqa: E402

PE = "Component/PerceptionEmitterParam/%s.game__component__PerceptionEmitterParam.bgyml"


def obj(actor, life=None, rates=None, lum=None, lumact=None, mat=None, pe=None, nullify=False, parent=None):
    """an object pack: LifeRef (LifeParameters MaxLife + DamageParameters rates / rule), LumberedRef, ChemicalRef, PerceptionEmitterRef"""
    comps, params = {}, {}
    if life is not None:
        lc = tg.comp("LifeParam", actor)
        lp = "Life/LifeParameters/%s.game__life__LifeParameters.bgyml" % actor
        dp = "Life/DamageParameters/%s.game__life__DamageParameters.bgyml" % actor
        comps["LifeRef"] = lc
        params[lc] = {"LifeParameters": tg.work(lp), "DamageParameters": tg.work(dp)}
        params[lp] = {"MaxLife": life}
        ext = {"DamageRates": {k: float(v) for k, v in (rates or {}).items()}}
        if nullify:
            ext["ExternalDamageExceptionDefines"] = [{"Rule": "NullifyDamageOutsideSettings"}]
        params[dp] = {"ExternalDamageParameters": ext}
    if lum is not None or lumact is not None:
        c = tg.comp("LumberedParam", actor)
        comps["LumberedRef"] = c
        params[c] = {k: v for k, v in (("LumberedType", lum), ("LumberedActor", lumact)) if v is not None}
    if mat is not None:
        c = tg.comp("ChemicalParam", actor)
        comps["ChemicalRef"] = c
        params[c] = {"Object": [{"ChemicalMaterial": "Work/Chemical/Material/%s.game__chemical__Material.gyml" % mat}]}
    if pe is not None:
        comps["PerceptionEmitterRef"] = PE % pe
    return tg.pack(actor, comps, params, parent=parent)


SW = {"SmallWeapon": 0.5, "LargeWeapon": 100, "Arrow": 0, "Fire": 1, "Lightning": 100, "Bomb": 100}


def make_romfs(base, extra=None):
    files = {
        "Pack/ZsDic.pack.zs": ts.zc(ts.sarc({})),
        # a destructible wooden crate (LoK: Kibako = a burn word)
        "Pack/Actor/Test_Kibako_A.pack.zs": obj("Test_Kibako_A", 40, SW, mat="wood", pe="DestructibleObjectCommon"),
        # its child in another pack: the parent's components ($parent)
        "Pack/Actor/Test_Kibako_B.pack.zs": tg.pack("Test_Kibako_B", {}, {}, parent="Test_Kibako_A"),
        # a liftable pot (ceramic): breakable; a liftable rock: not
        "Pack/Actor/Test_Pot.pack.zs": obj("Test_Pot", 1, {"SmallWeapon": 1, "Arrow": 1}, mat="ceramic", pe="LiftableCommon"),
        "Pack/Actor/Test_LiftRock.pack.zs": obj("Test_LiftRock", 5, {"SmallWeapon": 1}, mat="stone", pe="LiftableCommon"),
        # a bomb-only ore: left out (counted)
        "Pack/Actor/Test_Ore.pack.zs": obj("Test_Ore", 40, {"SmallWeapon": 0, "LargeWeapon": 0, "Arrow": 0, "Bomb": 100},
                                           pe="DestructibleObjectCommon"),
        # trees: a typed one, an untyped one with its trunk + stump list (TotK's default: a standing tree), a trunk
        "Pack/Actor/Test_Tree_A.pack.zs": obj("Test_Tree_A", 40, {"SmallWeapon": 1}, lum="StandingTree", nullify=True),
        "Pack/Actor/Test_Tree_B.pack.zs": obj("Test_Tree_B", 30, {"SmallWeapon": 1}, lumact=["Test_Trunk", "Test_Stump"], nullify=True),
        "Pack/Actor/Test_Trunk.pack.zs": obj("Test_Trunk", 12, {"SmallWeapon": 1}, lum="Trunk", nullify=True),
        # explosive barrels: LoK's; TotK's timed one left out
        "Pack/Actor/Test_BarrelBomb.pack.zs": obj("Test_BarrelBomb", 20, {"SmallWeapon": 0.25}, mat="BarrelBomb"),
        "Pack/Actor/TimerBarrelBomb_Test.pack.zs": obj("TimerBarrelBomb_Test", 20, {"SmallWeapon": 0.25}, mat="BarrelBomb"),
        # a hit switch (life 0, no rates: still a row)
        "Pack/Actor/Test_SwitchHit.pack.zs": obj("Test_SwitchHit", 0, {}),
        # left out: an Ultrahand part, an enemy, an NPC, no life, a boss part
        "Pack/Actor/AsbObj_Test_Board.pack.zs": obj("AsbObj_Test_Board", 10, SW, mat="wood", pe="DestructibleObjectCommon"),
        "Pack/Actor/Enemy_Test_Crate.pack.zs": obj("Enemy_Test_Crate", 10, SW, mat="wood", pe="DestructibleObjectCommon"),
        "Pack/Actor/Npc_Test.pack.zs": obj("Npc_Test", 10, SW),
        "Pack/Actor/Test_Statue.pack.zs": obj("Test_Statue", None, None, pe="DestructibleObjectCommon"),
        "Pack/Actor/Test_DungeonBoss_Part.pack.zs": obj("Test_DungeonBoss_Part", 10, SW, pe="DestructibleObjectCommon"),
    }
    files.update(extra or {})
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


def test_kinds():
    assert worldobj.kind_of("Obj_Test_SwitchHit", 0, {}, None, "", "") == "s"
    assert worldobj.kind_of("Test_BarrelBomb", 20, {"x": 1}, None, "BarrelBomb", "") == "x"
    assert worldobj.kind_of("TimerBarrelBomb", 20, {"x": 1}, None, "BarrelBomb", "") is None
    assert worldobj.kind_of("T", 10, {"x": 1}, "StandingTree", "", "") == "t" and worldobj.kind_of("T", 10, {"x": 1}, "Trunk", "", "") == "k"
    assert worldobj.kind_of("T", 0, {"x": 1}, "StandingTree", "", "") is None, "no life: not a tree"
    assert worldobj.kind_of("Obj_Tumbleweed_T", 1, {"x": 1}, None, "", "") == "b"
    assert worldobj.kind_of("T_Ivy", 1, {"x": 1}, None, "ivy_burn", "") == "b"
    assert worldobj.kind_of("T", 1, {"x": 1}, None, "metal", "LiftableCommon") is None


def test_find(base):
    rom = make_romfs(base)
    logs = []
    rows = worldobj.find(rom, logs.append)
    by = {r[0]: r for r in rows}
    assert sorted(by) == ["Test_BarrelBomb", "Test_Kibako_A", "Test_Kibako_B", "Test_Pot", "Test_SwitchHit", "Test_Tree_A",
                          "Test_Tree_B", "Test_Trunk"], sorted(by)
    # (actor, kind, life, small, large, arrow, fire, electric, lightning, bomb, material, nullify)
    assert by["Test_Kibako_A"][1:] == ("b", 40, 500, 100000, 0, 1000, -1, 100000, 100000, "wood", 0), by["Test_Kibako_A"]
    assert by["Test_Kibako_B"][1:] == by["Test_Kibako_A"][1:], "the $parent actor's components"
    assert by["Test_Pot"][1:6] == ("b", 1, 1000, -1, 1000) and by["Test_Pot"][10] == "ceramic"
    assert by["Test_Tree_A"][1:3] == ("t", 40) and by["Test_Tree_A"][11] == 1
    assert by["Test_Tree_B"][1] == "t", "an untyped tree with a LumberedActor list"
    assert by["Test_Trunk"][1:3] == ("k", 12) and by["Test_BarrelBomb"][1:4] == ("x", 20, 250)
    assert by["Test_SwitchHit"][1:4] == ("s", 0, -1) and by["Test_SwitchHit"][10] == "-"
    assert [r[0] for r in rows] == sorted((r[0] for r in rows), key=lambda s: s.encode("utf-8"))
    assert any("5 breakables" not in s and "3 breakables, 2 trees, 1 trunks, 1 explosive barrels, 1 hit switches (1 bomb-only" in s
               for s in logs), logs
    out = os.path.join(base, "o", "world", "totk_worldobj.txt")
    assert worldobj.main(["--romfs", rom, "--out", out]) == 1 and not os.path.exists(out), "8 rows < 200: refused"
    assert worldobj.main(["--romfs", rom, "--out", out, "--min", "8"]) == 0
    lines = open(out, encoding="utf-8").read().split("\n")
    assert lines[0].startswith("# TKWO 1: ") and lines[1].startswith("# O actor kind") and lines[-1] == "" and len(lines) == 11, lines
    assert all(l.startswith("O\t") and len(l.split("\t")) == 13 for l in lines[2:10]), lines
    assert "O\tTest_Kibako_A\tb\t40\t500\t100000\t0\t1000\t-1\t100000\t100000\twood\t0" in lines
    assert not os.path.exists(out + ".tmp")
    assert worldobj.main(["--romfs", os.path.join(base, "nope"), "--out", out + "2"]) == 1, "no romfs: exit 1"


def test_step(base):
    rom = make_romfs(os.path.join(base, "t"))
    root = os.path.join(base, "root")
    os.makedirs(root)
    c = ts._Ctx(root, rom)
    r = kbuild.step_worldobj(c)
    assert r.get("failed") and not kbuild.current_worldobj(c, r), "8 rows < MIN_ROWS: the step fails, not the install"
    assert any("could not be read" in l for l in c.logs), c.logs
    old = worldobj.MIN_ROWS
    worldobj.MIN_ROWS = 8
    try:
        r = kbuild.step_worldobj(c)
    finally:
        worldobj.MIN_ROWS = old
    out = os.path.join(root, brand.SORA_DATA, "world", "totk_worldobj.txt")
    assert r == {"rows": 8, "sha256": kbuild.sha256(out)} and kbuild.current_worldobj(c, r), r
    k1 = kbuild.key_worldobj(c)
    assert k1 == kbuild.key_worldobj(c) and len(k1) > 8
    with open(os.path.join(rom, "romfs.bin"), "ab") as f:   # another romfs: another key
        f.write(b"x")
    assert kbuild.key_worldobj(c) != k1
    ph = [p for p, _l in kbuild.PHASES]
    assert ph.index("enemies") < ph.index("worldobj") < ph.index("finish") == len(ph) - 1 and "worldobj" in kbuild.STEPS
    assert kbuild.WEIGHT["worldobj"] >= 1
    import totkfind
    assert ("world/totk_worldobj.txt", "TOTK_SORA_WORLDOBJ_FILE") in totkfind.MENU_ENV


def placed(gyaml, h, t):
    return {"Gyaml": gyaml, "Hash": h, "Translate": [float(x) for x in t]}


def test_collisions(base):
    """(s336 tobjs A1) the co-op wire's u32 ids of the shared kinds (b / t / k): collisions counted, near ones refused"""
    assert worldobj.fold(0) == 0 and worldobj.fold(0x072DF14DCBD94549) == 0xCCF4B404, "lo ^ hi (te_fold)"
    assert worldobj.fold(0x1234567812345678) == 1 and worldobj.fold(5) == 5
    assert worldobj.fold((1 << 64) - 1) == 0, "all-ones: a spawned object's none"
    kinds = {"Test_Kibako_A": "b", "Test_Tree_A": "t", "Test_Trunk": "k", "Test_BarrelBomb": "x", "Test_SwitchHit": "s"}
    A, B = 0x0000000100000003, 0x0000000200000000   # (both fold to 2: 3 ^ 1, 0 ^ 2)
    C, D = 0x0000000500000001, 0x0000000400000000   # (both 4)
    pl = [(A, "Test_Kibako_A", (0.0, 0.0, 0.0), "u1"), (B, "Test_Kibako_A", (1.0, 0.0, 1.0), "u1"),   # same id, 1.4 m apart
          (C, "Test_Tree_A", (0.0, 0.0, 0.0), "u2"), (D, "Test_Trunk", (900.0, 0.0, 0.0), "u3"),     # same id, far apart
          (77, "Test_Kibako_A", (5.0, 5.0, 5.0), "u4"), (77, "Test_Kibako_A", (5.0, 5.0, 5.0), "u5"),  # one Hash twice
          (88, "Test_Kibako_A", (9.0, 0.0, 0.0), "u1"), (88 << 32, "Enemy_Test", (0.0, 0.0, 0.0), "u1"),   # an id an enemy holds too
          (99, "Test_BarrelBomb", (0.0, 0.0, 0.0), "u1"), (99 << 32, "Test_SwitchHit", (0.0, 0.0, 0.0), "u1")]   # not shared kinds
    r = worldobj.collisions(pl, kinds)
    assert r["shared"] == {"b": 5, "t": 1, "k": 1}, r
    assert (r["ids"], r["near"], r["twice"], r["others"]) == (2, 1, 1, 1), r
    assert len(r["examples"]) == 2 and "5 placed breakables, 1 trees, 1 trunks; 2 u32 ids" in worldobj.collision_text(r)
    # the map-unit reader + the CLI on a made-up romfs (32-bit Hashes: the BYML builder's ints)
    units = {"Banc/MainField/A-1_Static.bcett.byml.zs": ts.unit(placed("Test_Kibako_A", 3, (0, 0, 0)), placed("Test_Tree_A", 4, (9, 0, 9)),
                                                                {"Gyaml": "Test_Pot"}),
             "Banc/LargeDungeon/X_Dynamic.bcett.byml.zs": ts.unit(placed("Test_Trunk", 5, (2, 0, 2)))}
    rom = make_romfs(base, units)
    logs = []
    got = worldobj.placements(rom, logs.append)
    assert sorted(g[0] for g in got) == [3, 4, 5] and any("2 map units read: 3 placed actors" in l for l in logs), (got, logs)
    assert worldobj.main(["--romfs", rom, "--collisions"]) == 0, "no shared id twice: exit 0"
    units["Banc/MainField/B-1_Static.bcett.byml.zs"] = ts.unit(placed("Test_Kibako_B", 3, (1, 0, 0)))   # (the same Hash 3 again: another scene's copy)
    rom2 = make_romfs(os.path.join(base, "2"), units)
    assert worldobj.main(["--romfs", rom2, "--collisions"]) == 0, "the same Hash twice is not a collision"
    assert worldobj.main(["--romfs", os.path.join(base, "nope"), "--collisions"]) == 1
    rows = worldobj.find(rom2, lambda s: None)
    r2 = worldobj.collisions(worldobj.placements(rom2, lambda s: None), {x[0]: x[1] for x in rows})
    assert r2["twice"] == 1 and r2["ids"] == 0 and r2["shared"] == {"b": 2, "t": 1, "k": 1}, r2


def test_real():
    rom = os.environ.get("WORLDOBJ_ROMFS")
    if not rom:
        print("test_worldobj: WORLDOBJ_ROMFS not set: the real romfs is not read")
        return
    rows = worldobj.find(rom, lambda s: None)
    by = {r[0]: r for r in rows}
    cnt = {k: sum(1 for r in rows if r[1] == k) for k in "btkxs"}
    assert len(rows) == 264 and cnt == {"b": 100, "t": 65, "k": 89, "x": 5, "s": 5}, (len(rows), cnt)
    assert by["Kibako_Contain_01"][1:5] == ("b", 40, 500, 100000) and by["BarrelBomb"][1] == "x"
    assert by["Obj_TreeBroadleaf_A_L"][1:3] == ("t", 40) and not any(a.startswith("AsbObj_") for a in by)
    print("test_worldobj: real romfs %s: %d rows %s" % (rom, len(rows), cnt))


def main():
    with fakes.scratch("tokwo") as base:
        test_kinds()
        test_find(os.path.join(base, "a"))
        test_step(os.path.join(base, "b"))
        test_collisions(os.path.join(base, "c"))
        test_real()
    print("test_worldobj: ok")


if __name__ == "__main__":
    main()
