"""Tests for gear.py (s321 gear: Link's TotK weapons, shields, armour and Fuse materials from the player's romfs, for the KH2
Equipment page) and the install's gear step, on a small made-up romfs (romfs.bin + index.json, zstd actor packs with BYML param
files and $parent chains, a PouchContent.msbt). No game data: every actor, name and number below is invented.
GEAR_ROMFS=<a real TotK romfs folder> also reads that one (TotK 1.4.3: 215 weapons, 42 shields, 586 armour pieces).
    python tools/sora/installer/test_gear.py"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import brand  # noqa: E402
import fakes  # noqa: E402
import gear  # noqa: E402
import kbuild  # noqa: E402
import test_chests as tc  # noqa: E402   (byml: the LE BYML writer with floats)
import test_shrines as ts  # noqa: E402   (zc, sarc, msbt)

C = "Component/%s/%s.game__component__%s.bgyml"


def comp(kind, name):
    return C % (kind, name, kind)


def work(path):
    return "Work/" + path[:-len(".bgyml")] + ".gyml"


def actor_param(actor, comps, parent=None):
    d = {"Components": {k: work(v) for k, v in comps.items()}}
    if parent:
        d["$parent"] = work("Actor/%s.engine__actor__ActorParam.bgyml" % parent)
    return "Actor/%s.engine__actor__ActorParam.bgyml" % actor, d


def pack(actor, comps, params, parent=None, body=None):
    """an actor pack: its ActorParam + the param files given (path -> dict) + an optional _Body shape (zmin, zmax)"""
    k, d = actor_param(actor, comps, parent)
    files = {k: tc.byml(d)}
    for p, v in params.items():
        files[p] = tc.byml(v)
    if body:
        files["Phive/ShapeParam/%s_Body.phive__ShapeParam.bgyml" % actor] = tc.byml(
            {"AutoCalc": {"Min": {"X": -0.05, "Y": -0.05, "Z": float(body[0])}, "Max": {"X": 0.05, "Y": 0.05, "Z": float(body[1])}}})
    return ts.zc(ts.sarc(files))


def life(name, n):
    lp = "Life/LifeParameters/%s.game__life__LifeParameters.bgyml" % name
    return {comp("LifeParam", name): {"LifeParameters": work(lp)}, lp: {"MaxLife": n}}


def make_romfs(base):
    W, S, A, AT = "WeaponParam", "ShieldParam", "ArmorParam", "AttachmentParam"
    sword = {comp(W, "TestSwordBase"): {"BaseAttack": 8, "WeaponType": "SmallSword", "SubType": ["Blade"]},
             comp(W, "Test_Sword_A"): {"$parent": work(comp(W, "TestSwordBase")), "BaseAttack": 10},
             comp(AT, "Test_Sword_A"): {"AdditionalDamage": 10}}
    sword.update(life("Test_Sword_A", 20))
    files = {
        "Pack/ZsDic.pack.zs": ts.zc(ts.sarc({})),
        # a one-hander: its WeaponParam inherits WeaponType from a parent file; a body shape; also a Fuse material (10)
        "Pack/Actor/Test_Sword_A.pack.zs": pack("Test_Sword_A", {"WeaponRef": comp(W, "Test_Sword_A"), "LifeRef": comp("LifeParam", "Test_Sword_A"),
                                                                 "AttachmentRef": comp(AT, "Test_Sword_A")}, sword, body=(-0.3, 0.9)),
        # a two-hander that takes its components from a parent actor in another pack, x2 fuse
        "Pack/Actor/Test_Claymore.pack.zs": pack("Test_Claymore", {"WeaponRef": comp(W, "Test_Claymore")},
                                                 {comp(W, "Test_Claymore"): {"BaseAttack": 20, "WeaponType": "LargeSword", "AttachMulAttackValue": 2.0}},
                                                 parent="Test_Sword_A"),
        # a torch (Keyblade only)
        "Pack/Actor/Test_Torch.pack.zs": pack("Test_Torch", {"WeaponRef": comp(W, "Test_Torch")},
                                              {comp(W, "Test_Torch"): {"BaseAttack": 2, "WeaponType": "SmallSword", "SubType": ["Torch"]}}),
        "Pack/Actor/Test_Shield_A.pack.zs": pack("Test_Shield_A", {"ShieldRef": comp(S, "Test_Shield_A")},
                                                 {comp(S, "Test_Shield_A"): {"GuardPower": 25}}),
        "Pack/Actor/Armor_900_Head.pack.zs": pack("Armor_900_Head", {"ArmorRef": comp(A, "Armor_900_Head")},
                                                  {comp(A, "Armor_900_Head"): {"BaseDefense": 3}}),
        "Pack/Actor/Armor_900_Lower.pack.zs": pack("Armor_900_Lower", {"ArmorRef": comp(A, "Armor_900_Lower")},
                                                   {comp(A, "Armor_900_Lower"): {"BaseDefense": 2}}),
        "Pack/Actor/Test_Rock.pack.zs": pack("Test_Rock", {"AttachmentRef": comp(AT, "Test_Rock")},
                                             {comp(AT, "Test_Rock"): {"AdditionalDamage": 6, "AdditionalGuardPower": 2}}),
        "Pack/Actor/Test_Tree.pack.zs": ts.zc(ts.sarc({"Actor/Test_Tree.engine__actor__ActorParam.bgyml": tc.byml({"Components": {}})})),
        "Mals/USen.Product.100.sarc.zs": ts.zc(ts.sarc({"ActorMsg/PouchContent.msbt": ts.msbt({"Test_Sword_A_Name": "Test Sword A",
                                                                                                "Test_Claymore_Name": "Test Claymore",
                                                                                                "Test_Shield_A_Name": "Tester’s Shield",
                                                                                                "Armor_900_Head_Name": "Test Helm",
                                                                                                "Test_Rock_Name": "Test Rock"})})),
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
    r = gear.find(rom, logs.append)
    assert r["W"] == [("Test_Claymore", 1, 20, 20, 200, 0, 0, 0, "Test Claymore"),   # (life + fuse from the parent actor)
                      ("Test_Sword_A", 0, 10, 20, 100, -300, 900, 0, "Test Sword A"),
                      ("Test_Torch", 0, 2, 0, 100, 0, 0, 1, "")], r["W"]
    assert r["S"] == [("Test_Shield_A", 25, 0, 100, "Tester's Shield")], r["S"]
    assert r["A"] == [("Armor_900_Head", 0, 3, "Test Helm"), ("Armor_900_Lower", 2, 2, "")], r["A"]
    assert r["M"] == [("Test_Claymore", 10, 0, "Test Claymore"), ("Test_Rock", 6, 2, "Test Rock"), ("Test_Sword_A", 10, 0, "Test Sword A")], r["M"]
    assert any("3 weapons, 1 shields, 2 armour pieces, 3 fuse materials" in l for l in logs), logs
    assert gear.check(r) and "only 3 weapons" in gear.check(r)
    out = os.path.join(base, "o", "world", "totk_gear.txt")
    assert gear.main(["--romfs", rom, "--out", out]) == 1 and not os.path.exists(out), "3 weapons < MIN_WEAPONS: refused"
    old = gear.MIN_WEAPONS, gear.MIN_SHIELDS, gear.MIN_ARMOR
    gear.MIN_WEAPONS, gear.MIN_SHIELDS, gear.MIN_ARMOR = 3, 1, 2
    try:
        assert gear.main(["--romfs", rom, "--out", out]) == 0
    finally:
        gear.MIN_WEAPONS, gear.MIN_SHIELDS, gear.MIN_ARMOR = old
    raw = open(out, "rb").read()
    assert raw.isascii() and b"\r" not in raw and not os.path.exists(out + ".tmp")
    lines = raw.decode().split("\n")
    assert lines[0].startswith("# TKGR 1") and lines[1].startswith("#") and lines[-1] == "", lines[:2]
    assert "W\tTest_Sword_A\t0\t10\t20\t100\t-300\t900\t0\tTest Sword A" in lines and "S\tTest_Shield_A\t25\t0\t100\tTester's Shield" in lines
    assert "A\tArmor_900_Head\t0\t3\tTest Helm" in lines and "M\tTest_Rock\t6\t2\tTest Rock" in lines
    assert len([l for l in lines if l and not l.startswith("#")]) == 3 + 1 + 2 + 3
    assert gear.main(["--romfs", os.path.join(base, "nope"), "--out", out + "2"]) == 1, "no romfs: exit 1"
    assert gear._work("Work/Component/X.game__component__Y.gyml") == "Component/X.game__component__Y.bgyml" and gear._work(None) is None
    assert gear.ascii_name("A’s “B”é") == "A's \"B\""


class _Ctx(tc._Ctx):
    pass


def test_step(base):
    rom = make_romfs(os.path.join(base, "t"))
    root = os.path.join(base, "root")
    os.makedirs(root)
    c = _Ctx(root, rom)
    r = kbuild.step_gear(c)
    assert r.get("failed") and not kbuild.current_gear(c, r), "3 weapons < MIN_WEAPONS: the step fails, not the install"
    assert any("could not be read" in l for l in c.logs), c.logs
    old = gear.MIN_WEAPONS, gear.MIN_SHIELDS, gear.MIN_ARMOR
    gear.MIN_WEAPONS, gear.MIN_SHIELDS, gear.MIN_ARMOR = 3, 1, 2
    try:
        r = kbuild.step_gear(c)
    finally:
        gear.MIN_WEAPONS, gear.MIN_SHIELDS, gear.MIN_ARMOR = old
    out = os.path.join(root, brand.SORA_DATA, "world", "totk_gear.txt")
    assert r == {"weapons": 3, "shields": 1, "armor": 2, "materials": 3, "sha256": kbuild.sha256(out)} and kbuild.current_gear(c, r), r
    k1 = kbuild.key_gear(c)
    assert k1 == kbuild.key_gear(c) and len(k1) > 8
    with open(os.path.join(rom, "romfs.bin"), "ab") as f:   # another romfs: another key
        f.write(b"x")
    assert kbuild.key_gear(c) != k1
    ph = [p for p, _l in kbuild.PHASES]
    assert ph.index("chests") < ph.index("gear") < ph.index("finish") == len(ph) - 1 and "gear" in kbuild.STEPS and kbuild.WEIGHT["gear"] >= 1
    import kgame
    import totkfind
    assert ("world/totk_gear.txt", "TOTK_SORA_GEAR_FILE") in totkfind.MENU_ENV and kgame.LAUNCHER_REV >= 16


def test_real():
    rom = os.environ.get("GEAR_ROMFS")
    if not rom:
        print("test_gear: GEAR_ROMFS not set: the real romfs is not read")
        return
    r = gear.find(rom, lambda s: None)
    assert not gear.check(r), gear.check(r)
    w = {x[0]: x for x in r["W"]}
    assert all(0 <= x[1] <= 2 and x[2] >= 0 for x in r["W"]) and all(x[1] in (0, 1, 2) for x in r["A"])
    print("test_gear: real romfs %s: %d weapons (%d Keyblade only), %d shields, %d armour pieces, %d fuse materials"
          % (rom, len(w), sum(x[7] for x in r["W"]), len(r["S"]), len(r["A"]), len(r["M"])))


def main():
    with fakes.scratch("tokgear") as base:
        test_find(os.path.join(base, "a"))
        test_step(os.path.join(base, "b"))
        test_real()
    print("test_gear: ok")


if __name__ == "__main__":
    main()
