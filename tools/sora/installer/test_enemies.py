"""Tests for enemies.py (s323 worldlv: TotK's enemies from the player's TotK romfs, for KH2's per-enemy level / HP% / EXP and
the boss rows, Legend of Kairi's rules) and the install's enemies step, on a small made-up romfs (test_gear.py's builders:
zstd actor packs, BYML param files with $parent chains, a PictureBook.msbt). No game data: every actor name below except the
few LoK names the rules key on, and every number, is invented.
ENEMIES_ROMFS=<a real TotK romfs folder> also reads that one (TotK 1.4.3: 209 enemies, 61 animals).
    python tools/sora/installer/test_enemies.py"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import brand  # noqa: E402
import enemies  # noqa: E402
import fakes  # noqa: E402
import kbuild  # noqa: E402
import test_chests as tc  # noqa: E402   (byml)
import test_gear as tg  # noqa: E402   (comp, work, pack, life)
import test_shrines as ts  # noqa: E402   (zc, sarc, msbt, _Ctx)


def enemy(actor, life=None, danger=None, cls=None, parent=None):
    """an Enemy_ / Animal_ pack: LifeRef (MaxLife), GameBalanceClientRef (DangerLevel), GameParameterTableRef -> EnemyCommonParam"""
    comps, params = {}, {}
    if life is not None:
        comps["LifeRef"] = tg.comp("LifeParam", actor)
        params.update(tg.life(actor, life))
    if danger is not None:
        comps["GameBalanceClientRef"] = tg.comp("GameBalanceClientParam", actor)
        params[tg.comp("GameBalanceClientParam", actor)] = {"DangerLevel": danger}
    if cls is not None:
        gt = "GameParameter/GameParameterTable/%s.engine__actor__GameParameterTable.bgyml" % actor
        ec = "GameParameter/EnemyCommonParam/%s.game__enemy__EnemyCommonParam.bgyml" % actor
        comps["GameParameterTableRef"] = gt
        params[gt] = {"Components": {"EnemyCommonParam": tg.work(ec)}}
        params[ec] = {"EnemyClass": cls, "EnemyRank": 1}
    return tg.pack(actor, comps, params, parent=parent)


def make_romfs(base, extra=0):
    files = {
        "Pack/ZsDic.pack.zs": ts.zc(ts.sarc({})),
        # LoK's s110 row: pct 50, EXP of pct 100; DangerLevel 6 -> KH LV round(1 + 7.5) = 8
        "Pack/Actor/Enemy_Bokoblin_Junior.pack.zs": enemy("Enemy_Bokoblin_Junior", 13, 6, "NormalEnemy"),
        # a TotK-only normal enemy: LoK's default pct 100
        "Pack/Actor/Enemy_Test_Robot.pack.zs": enemy("Enemy_Test_Robot", 15, 6, "NormalEnemy"),
        # its components from a parent actor in another pack ($parent): the same numbers
        "Pack/Actor/Enemy_Test_Robot_Child.pack.zs": tg.pack("Enemy_Test_Robot_Child", {}, {}, parent="Enemy_Test_Robot"),
        # LoK's Lynel rule (200) + a TotK family row (Lynel_Boss -> LoK's Lynel_Junior = KH2 enmp 19, GUESS)
        "Pack/Actor/Enemy_Lynel_Boss_Test.pack.zs": enemy("Enemy_Lynel_Boss_Test", 3000, 35, "StrongEnemy"),
        # LoK's BOSS rule + its SL_BOSS_HP prefix row (Enemy_Ganon -> enmp 140): pct 0, a boss, no EXP
        "Pack/Actor/Enemy_Ganondorf_Test.pack.zs": enemy("Enemy_Ganondorf_Test", 2500, 50, "Boss"),
        # a TotK-only big enemy, no DangerLevel: the level by its life; the LoK row nearest its life (800: Giant_Middle, GUESS)
        "Pack/Actor/Enemy_Test_Big.pack.zs": enemy("Enemy_Test_Big", 800, None, "MiniBoss"),
        # TotK's own boss class, no LoK rule: pct 0 + a boss (GUESS); its row by life (5000: Lynel_Dark = enmp 25)
        "Pack/Actor/Enemy_Test_Boss.pack.zs": enemy("Enemy_Test_Boss", 5000, 60, "Boss"),
        # TK_PCT before LoK's unanchored Golem_Junior rule: TotK's Captain Construct family = 150 (GUESS)
        "Pack/Actor/Enemy_Zonau_Golem_Junior.pack.zs": enemy("Enemy_Zonau_Golem_Junior", 80, 10, "StrongEnemy"),
        # animals: DangerLevel 1 = hostile (EXP; wolves pct 50), else no EXP
        "Pack/Actor/Animal_Wolf_T.pack.zs": enemy("Animal_Wolf_T", 16, 1),
        "Pack/Actor/Animal_Deer_T.pack.zs": enemy("Animal_Deer_T", 8, 0),
        # skipped: a part (LoK SKIP), a bullet (TotK), no life
        "Pack/Actor/Enemy_Test_Robot_Head.pack.zs": enemy("Enemy_Test_Robot_Head", 5, 6),
        "Pack/Actor/Enemy_Test_Bullet.pack.zs": enemy("Enemy_Test_Bullet", 1, 6),
        "Pack/Actor/Enemy_Test_Ghost.pack.zs": enemy("Enemy_Test_Ghost", None, 6, "NormalEnemy"),
        "Pack/Actor/Test_Tree.pack.zs": ts.zc(ts.sarc({"Actor/Test_Tree.engine__actor__ActorParam.bgyml": tc.byml({"Components": {}})})),
        "Mals/USen.Product.100.sarc.zs": ts.zc(ts.sarc({
            "ActorMsg/PictureBook.msbt": ts.msbt({"Enemy_Test_Robot_Name": "Test Robot", "Animal_Wolf_T_Name": "Test\tWolf"}),
            "ActorMsg/Boss.msbt": ts.msbt({"Enemy_Ganondorf_Test_Name": "Test King"})})),
    }
    for i in range(extra):
        files["Pack/Actor/Enemy_Test_Many_%03d.pack.zs" % i] = enemy("Enemy_Test_Many_%03d" % i, 10 + i, 6, "NormalEnemy")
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


def test_rules():
    # LoK's kh_level_of: DangerLevel >= 2 -> round(1 + 1.25 x), Python round (banker's: 1 + 1.25 x 2 = 3.5 -> 4, x 10 = 13.5 -> 14)
    assert enemies.kh_level_of(6, 15) == 8 and enemies.kh_level_of(2, 1) == 4 and enemies.kh_level_of(10, 1) == 14
    assert enemies.kh_level_of(30, 1) == 38 and enemies.kh_level_of(None, 15) == 20 and enemies.kh_level_of(1, 13) == 19
    assert enemies.kh_level_of(0, 10 ** 9) == 60, "by life: at most 60"
    # LoK's kind_pct
    assert enemies.lok_kind_pct("Enemy_Keese") == 50 and enemies.lok_kind_pct("Enemy_Lynel_Junior") == 200
    assert enemies.lok_kind_pct("Enemy_Moriblin_Junior") == 150 and enemies.lok_kind_pct("Enemy_SiteBoss_Bow") == 0
    assert enemies.lok_kind_pct("Enemy_Bokoblin_Junior") is None
    # TotK families before LoK's rules (anchored)
    assert enemies.row_of("Enemy_Zonau_Golem_Junior", 80, 10, "StrongEnemy")[1] == 150
    assert enemies.row_of("Enemy_Bokoblin_Guard_Junior_Golem_Fort", 25, 6, "NormalEnemy")[1] == 100, "Golem_Fort only at the start"
    assert enemies.row_of("Enemy_Golem_Fort_A", 380, 30, "MiniBoss")[1] == 200
    # LoK's own Assassin rule (150) wins over TotK's Boss class: no class-based boss row
    r = enemies.row_of("Enemy_Assassin_Senior", 600, 42, "Boss")
    assert r[1] == 150 and r[3] == 0 and r[4] == -1 and r[6] == "lok", r
    # LoK's hp-0 prefix rows: a normal enemy
    assert enemies.row_of("Enemy_Golem_Little", 20, 6, "NormalEnemy")[4] == -1
    # the spirit dragons (LoK: cannot die, no boss flag) vs TotK's Boss-class dragon
    assert enemies.row_of("Enemy_Dragon_Test", 5000, -1, "-")[3] == 0
    assert enemies.row_of("Enemy_Dragon_Test", 5000, -1, "Boss")[3] == 1


def test_find(base):
    rom = make_romfs(base)
    logs = []
    rows = enemies.find(rom, logs.append)
    by = {r[0]: r for r in rows}
    assert sorted(by) == ["Animal_Deer_T", "Animal_Wolf_T", "Enemy_Bokoblin_Junior", "Enemy_Ganondorf_Test", "Enemy_Lynel_Boss_Test",
                          "Enemy_Test_Big", "Enemy_Test_Boss", "Enemy_Test_Robot", "Enemy_Test_Robot_Child",
                          "Enemy_Zonau_Golem_Junior"], sorted(by)
    # (actor, life, danger, class, kh, pct, exp_pct, flags, enmp, kh2, src, name)
    assert by["Enemy_Bokoblin_Junior"][1:11] == (13, 6, "NormalEnemy", 8, 50, 100, 0, -1, "-", "lok"), by["Enemy_Bokoblin_Junior"]
    assert by["Enemy_Test_Robot"][1:12] == (15, 6, "NormalEnemy", 8, 100, 100, 0, -1, "-", "lok", "Test Robot")
    assert by["Enemy_Test_Robot_Child"][1:8] == (15, 6, "NormalEnemy", 8, 100, 100, 0), "the $parent actor's components"
    assert by["Enemy_Lynel_Boss_Test"][4:11] == (45, 200, 200, 0, 19, "Cerberus", "tk-guess"), by["Enemy_Lynel_Boss_Test"]
    assert by["Enemy_Ganondorf_Test"][4:12] == (64, 0, 0, 1, 140, "Sephiroth", "lok-row", "Test King"), by["Enemy_Ganondorf_Test"]
    assert by["Enemy_Test_Big"][2:11] == (-1, "MiniBoss", 49, 100, 100, 0, 122, "Volcanic Lord", "life-guess"), by["Enemy_Test_Big"]
    assert by["Enemy_Test_Boss"][5:9] == (0, 0, 1, 25) and by["Enemy_Test_Boss"][10] == "life-guess", by["Enemy_Test_Boss"]
    assert by["Enemy_Zonau_Golem_Junior"][5:11] == (150, 150, 0, -1, "-", "tk-guess")
    assert by["Animal_Wolf_T"][4:12] == (21, 50, 50, 6, -1, "-", "lok", "Test Wolf"), "hostile: EXP; a tab in a name = a space"
    assert by["Animal_Deer_T"][5:9] == (100, 0, 2, -1), "no EXP"
    assert [r[0] for r in rows] == sorted((r[0] for r in rows), key=lambda s: s.encode("utf-8"))
    assert any("8 enemies, 2 animals" in s and "4 with a KH2 boss row" in s for s in logs), logs
    out = os.path.join(base, "o", "world", "totk_enemies.txt")
    assert enemies.main(["--romfs", rom, "--out", out]) == 1 and not os.path.exists(out), "8 enemies < 100: refused"
    assert enemies.main(["--romfs", rom, "--out", out, "--min", "8"]) == 0
    lines = open(out, encoding="utf-8").read().split("\n")
    assert lines[0].startswith("# TKEN 1: ") and lines[1].startswith("# E actor life") and lines[-1] == "" and len(lines) == 13, lines
    assert all(l.startswith("E\t") and len(l.split("\t")) == 13 for l in lines[2:12]), lines
    assert lines[2].split("\t")[1] == "Animal_Deer_T" and "E\tEnemy_Ganondorf_Test\t2500\t50\tBoss\t64\t0\t0\t1\t140\tSephiroth\tlok-row\tTest King" in lines
    assert not os.path.exists(out + ".tmp")
    assert enemies.main(["--romfs", os.path.join(base, "nope"), "--out", out + "2"]) == 1, "no romfs: exit 1"


def test_step(base):
    rom = make_romfs(os.path.join(base, "t"))
    root = os.path.join(base, "root")
    os.makedirs(root)
    c = ts._Ctx(root, rom)
    r = kbuild.step_enemies(c)
    assert r.get("failed") and not kbuild.current_enemies(c, r), "8 enemies < MIN_ENEMIES: the step fails, not the install"
    assert any("could not be read" in l for l in c.logs), c.logs
    old = enemies.MIN_ENEMIES
    enemies.MIN_ENEMIES = 8
    try:
        r = kbuild.step_enemies(c)
    finally:
        enemies.MIN_ENEMIES = old
    out = os.path.join(root, brand.SORA_DATA, "world", "totk_enemies.txt")
    assert r == {"rows": 10, "sha256": kbuild.sha256(out)} and kbuild.current_enemies(c, r), r
    k1 = kbuild.key_enemies(c)
    assert k1 == kbuild.key_enemies(c) and len(k1) > 8
    with open(os.path.join(rom, "romfs.bin"), "ab") as f:   # another romfs: another key
        f.write(b"x")
    assert kbuild.key_enemies(c) != k1
    ph = [p for p, _l in kbuild.PHASES]
    assert ph.index("updrafts") < ph.index("enemies") < ph.index("finish") == len(ph) - 1 and "enemies" in kbuild.STEPS
    assert kbuild.WEIGHT["enemies"] >= 1
    import totkfind
    assert ("world/totk_enemies.txt", "TOTK_SORA_ENEMIES_FILE") in totkfind.MENU_ENV


def test_real():
    rom = os.environ.get("ENEMIES_ROMFS")
    if not rom:
        print("test_enemies: ENEMIES_ROMFS not set: the real romfs is not read")
        return
    rows = enemies.find(rom, lambda s: None)
    by = {r[0]: r for r in rows}
    ne = sum(1 for r in rows if r[0].startswith("Enemy_"))
    assert ne == 209 and len(rows) - ne == 61, (ne, len(rows) - ne)
    # the s323 live enemy (tk_enemy_1201): Soldier Construct I, life 15, DangerLevel 6 -> KH LV8, pct 100
    assert by["Enemy_Zonau_Robot_Junior_Beginning"][1:11] == (15, 6, "NormalEnemy", 8, 100, 100, 0, -1, "-", "lok")
    # BotW's shared families keep LoK's numbers (the same DangerLevel as BotW's Rank)
    assert by["Enemy_Bokoblin_Junior"][4:8] == (8, 50, 100, 0) and by["Enemy_Keese"][4:8] == (14, 50, 50, 0)
    assert by["Enemy_Lynel_Junior"][8] == 19 and by["Enemy_Ganondorf"][7:9] == (1, 140)
    hostile = sorted(r[0] for r in rows if r[0].startswith("Animal_") and r[7] == 6)
    assert hostile == ["Animal_Bear_A", "Animal_Bear_B", "Animal_Wolf_A", "Animal_Wolf_B", "Animal_Wolf_C"], hostile
    print("test_enemies: real romfs %s: %d enemies, %d animals, %d GUESS rows" % (rom, ne, len(rows) - ne,
                                                                                sum(1 for r in rows if "guess" in r[10])))


def main():
    with fakes.scratch("tokenm") as base:
        test_rules()
        test_find(os.path.join(base, "a"))
        test_step(os.path.join(base, "b"))
        test_real()
    print("test_enemies: ok")


if __name__ == "__main__":
    main()
