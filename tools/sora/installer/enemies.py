"""Tears of the Keyblade (s323 worldlv): TotK's enemies, read from the player's OWN TotK romfs at install time, for KH2's
per-enemy level / HP% / EXP (tools/sora/driver/sora_totk_worldlv.h). Legend of Kairi's enemy table exactly (sw-a41
runtime/sora_levels.h SL_ENEMY + SL_BOSS_HP, made in BotW s54 / s109 / s110 by tools/botw_enemy_params.py from BotW's romfs
and compiled in there): here the same rules run on the player's PC over his own TotK files, so Tears ships no game data.

  python enemies.py --romfs <TotK install>/romfs --out <root>/sora-data/world/totk_enemies.txt

What it reads (VERIFIED s323 on TotK 1.4.3's romfs, sb/s323/worldlv/scan3.py): every Pack/Actor/Enemy_* and Animal_* pack's
ActorParam (with its $parent chain, as gear.py) ->
  LifeRef             game__component__LifeParam -> LifeParameters MaxLife (the enemy's life; actors without one are skipped)
  GameBalanceClientRef  game__component__GameBalanceClientParam DangerLevel = BotW's Enemy.Rank: on the families both games
                      share it is the same number (Bokoblin 6 / 12 / 20 / 30, Lizalfos 10 / 22 / 26 / 32, Moblin 12 / 24 /
                      28 / 34, Keese 10 (BotW 2), Lynel 35 / 38 / 42 / 45 (BotW 30 / 34 / 38 / 42)), and DangerLevel 1 marks
                      exactly the hostile animals (wolves, bears) as BotW's Rank 1 does (VERIFIED: all Animal_* packs)
  GameParameterTableRef -> EnemyCommonParam EnemyClass (NormalEnemy / StrongEnemy / MiniBoss / Boss) + EnemyRank
English names: Mals/USen.Product.*.sarc.zs ActorMsg/PictureBook.msbt + Boss.msbt, label <actor>_Name (log text only).

LoK's rules (botw_enemy_params.py kh_level_of / kind_pct / BOSS, sora_levels.h SL_BOSS_HP + the s110 red Bokoblin row), with
DangerLevel in place of BotW's Enemy.Rank:
  KH level = round(1 + 1.25 x DangerLevel) when DangerLevel >= 2, else min(60, round(1 + 7.2 ln(life)))  (Python round, as LoK)
  pct      = LoK's kind_pct by name (50 small / 100 / 150 mid / 200 big, 0 boss); TotK-only families added below, GUESS
  EXP      = pct x lvpm[KH level].exp / 100 (at least 1; the driver computes it from the player's KH2 bake), 0 = no EXP
  flags    = 1 boss (no EXP), 2 animal (no EXP), 4 hostile animal (+2: EXP like an enemy)
  enmp     = the KH2 enmp row (its id; the numbers come from the player's KH2 bake) of a KH2 boss of the same weight for the
             big enemies: LoK's SL_BOSS_HP rows by name prefix; TotK-only big enemies (EnemyClass MiniBoss / Boss, Lynels)
             by a family row below, else the LoK row whose BotW life is nearest to the TotK life (log scale) - GUESS
Every TotK-only choice is marked GUESS in the file (column "src").

Output: a text file (UTF-8, LF): two '#' lines, then one row per actor, tab-separated, sorted by actor (strcmp order):
  E  actor  life  danger(-1 none)  class  kh_level  pct  exp_pct  flags  enmp(-1 none)  kh2(the KH2 boss, - none)  src  name
(the driver matches the actor name cut at 47 characters, as the game's enemy list gives it)
src = lok (a rule of LoK's), lok-row (a LoK SL_BOSS_HP prefix row), tk-guess (a TotK-only family, GUESS), life-guess (a
TotK-only big enemy by its life, GUESS). Exit code 0 = written (prints "[enemies] ... -> <out>"); 1 = failed (nothing written).
Runs on the TotK build kit's python 3.14 and on the dev venv's 3.12 (shrines.py's romfs + BYML + MSBT readers).
"""
import argparse
import math
import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))   # (run as a script with -P: its siblings)
import gear  # noqa: E402   (Params, _work: the $parent merge)
import shrines  # noqa: E402

MAGIC = "TKEN 1"
MIN_ENEMIES = 100      # fewer = a wrong romfs (TotK 1.4.3, s323: 209 Enemy_* rows + 61 Animal_* rows)
PACKS = "Pack/Actor/"
# LoK botw_enemy_params.py SKIP (the part actors) + TotK's own non-fighters (bullets, dummies, the army managers, event actors)
SKIP = re.compile(r"(_Arm_|WeakPoint|_Weapon|_Head|_Chin|_Eye|_Rib|_Upper_|_Lower_|_Attention|HeapMeasure|AfterImage|"
                  r"ChildDevice|_Practice$|_Far$|_Bullet|_Dummy$|Army_Manager|EventStarter|SecretStone|_Tornado|_Thorns|"
                  r"Animal_Insect_)")
WANT = re.compile(r"^(Actor/|Component/(LifeParam|GameBalanceClientParam)/|Life/LifeParameters/|"
                  r"GameParameter/(GameParameterTable|EnemyCommonParam)/)")

# ---- LoK's rules (botw_enemy_params.py, BotW s54), verbatim
BOSS = re.compile(r"SiteBoss|Ganon|Dragon")   # (LoK: Blights + Ganon = Get Bonus, dragons cannot die)


def kh_level_of(rank, life):
    if isinstance(rank, int) and rank >= 2:
        return max(1, min(99, int(round(1 + 1.25 * rank))))
    return max(1, min(60, int(round(1 + 7.2 * math.log(max(1, life or 1))))))  # (rank 0/1: by life)


def lok_kind_pct(n):
    """LoK's kind_pct, verbatim; None = no LoK rule named this one (the 100 default)"""
    if BOSS.search(n): return 0
    if re.search(r"_Bone_|Bone_Junior", n): return 50
    if re.search(r"Keese|Chuchu_(Electric_|Fire_|Ice_)?Junior|Bee_Swarm|Guardian_Mini_Baby|AirOctarock", n): return 50
    if re.search(r"Lynel|Giant|Golem_(Junior|Middle|Senior|Fire|Ice)|Sandworm|Guardian_[ABC]|Beamos", n): return 200
    if re.search(r"Moriblin|Lizalfos|Wizzrobe|Assassin|Guardian_Mini", n): return 150
    return None


# ---- TotK-only families (GUESS, by LoK's own tiers: the size / life of the BotW enemy LoK put in that tier)
TK_PCT = [   # (checked BEFORE LoK's rules: LoK's unanchored "Golem_Junior" would also take TotK's Captain Construct, Zonau_Golem_Junior)
    (re.compile(r"^Enemy_(Toby|Mogurudo_Baby|CaveMaster)"), 50),               # Aerocuda (2 life), Little Frox (16), Bubbulfrog (18): as Keese / small Chuchu
    (re.compile(r"^Enemy_(Golem_Fort|Mogurudo_(Junior|Middle|Senior)$|Drake|Zonau_BlockMaster|LikeLike)"), 200),   # Battle Talus, Frox, Gleeok, Flux Construct, Like Like: as Talus / Hinox / Molduga
    (re.compile(r"^Enemy_(Horablin|Zonau_Golem|Bokoblin_Boss|Zombie)"), 150),  # Horriblin, Captain Construct, Boss Bokoblin, Gibdo: as Moblin / Lizalfos
]
# LoK's s110 row (sora_levels.h SL_ENEMY: "HP% 100 -> 50 = KH2's weakest Heartless tier (Shadow, enmp 0); EXP field unchanged"):
# exactly that name in LoK, so exactly that name here
LOK_PCT_ROW = {"Enemy_Bokoblin_Junior": 50}

# LoK sora_levels.h SL_BOSS_HP: prefix -> (KH2 enmp id, KH2 boss, the BotW life LoK's row stood for); longest prefix wins;
# id None = "stays a normal enemy" (LoK's hp 0 rows). The numbers (HP %, Damage Cap, Minimum Damage) are the enmp row's.
LOK_BOSS = [("Enemy_Lynel_Junior", 19, "Cerberus", 2000), ("Enemy_Lynel_Middle", 71, "Shan-Yu", 3000),
            ("Enemy_Lynel_Senior", 87, "Xaldin", 4000), ("Enemy_Lynel_Dark", 25, "Storm Rider", 5000),
            ("Enemy_Lynel_Gold", 140, "Sephiroth", 7500), ("Enemy_Giant_Junior", 26, "Pete, Olympus", 600),
            ("Enemy_Giant_Middle", 122, "Volcanic Lord", 800), ("Enemy_Giant_Senior", 22, "Dark Thorn", 1000),
            ("Enemy_Giant_Bone", 75, "Oogie Boogie", 1000), ("Enemy_Golem_Junior", 100, "Sark", 300),
            ("Enemy_Golem_Middle", 79, "Cornerstone cage", 600), ("Enemy_Golem_Senior", 154, "Grim Reaper 1", 900),
            ("Enemy_Golem_Fire", 122, "Volcanic Lord", 800), ("Enemy_Golem_Fire_R", 197, "Volcanic Lord, Hades cup", 1600),
            ("Enemy_Golem_Ice", 123, "Blizzard Lord", 800), ("Enemy_Golem_Little", None, None, 20),
            ("Enemy_Sandworm", 95, "Groundshaker", 1500), ("Enemy_Guardian_A", 124, "Grim Reaper 2", 1500),
            ("Enemy_Guardian_A_Fixed", 23, "Shadow Stalker", 500), ("Enemy_Guardian_B", 79, "Cornerstone cage", 1500),
            ("Enemy_Guardian_C", 124, "Grim Reaper 2", 1500), ("Enemy_SiteBoss", 87, "Xaldin", 800),
            ("Enemy_Ganon", 140, "Sephiroth", 8000), ("Enemy_GanonBeast", None, None, 8),
            ("Enemy_GanonGrudge", None, None, 1)]
# TotK-only big enemies with a LoK family (GUESS): prefix -> the LoK prefix whose row they take
TK_FAMILY = [("Enemy_Lynel_Boss_Middle", "Enemy_Lynel_Middle"), ("Enemy_Lynel_Boss_Senior", "Enemy_Lynel_Senior"),
             ("Enemy_Lynel_Boss_Dark", "Enemy_Lynel_Dark"), ("Enemy_Lynel_Boss", "Enemy_Lynel_Junior"),
             ("Enemy_DungeonBoss_", "Enemy_SiteBoss")]   # (TotK's temple bosses = BotW's Blights: the Divine Beasts' bosses)
BIG = ("MiniBoss", "Boss")   # TotK's EnemyClass of the enemies LoK gives a KH2 boss row (+ Lynels: StrongEnemy)


def _prefix(name, rows):
    best = None
    for r in rows:
        if name.startswith(r[0]) and (best is None or len(r[0]) > len(best[0])):
            best = r
    return best


def lok_row(prefix):
    return next(r for r in LOK_BOSS if r[0] == prefix)


def boss_row(name, cls, life, lok_named):
    """-> (enmp id or -1, KH2 name, src). lok_named = a LoK kind rule named it with pct > 0 (LoK's own treatment: a normal
    enemy unless a LoK prefix row names it)"""
    r = _prefix(name, LOK_BOSS)
    if r:
        return (r[1], r[2], "lok-row") if r[1] is not None else (-1, "", "lok")
    f = _prefix(name, TK_FAMILY)
    if f:
        r = lok_row(f[1])
        return r[1], r[2], "tk-guess"
    if (cls in BIG or name.startswith("Enemy_Lynel")) and not lok_named:
        lf = math.log(max(1, life))
        r = min((x for x in LOK_BOSS if x[1] is not None), key=lambda x: abs(math.log(x[3]) - lf))   # (ties: LoK's row order)
        return r[1], r[2], "life-guess"
    return -1, "", "lok"


def row_of(actor, life, danger, cls):
    """one table row (see the module text) for an actor with its life, DangerLevel and EnemyClass"""
    rank = danger if isinstance(danger, int) and not isinstance(danger, bool) else None
    animal = actor.startswith("Animal_")
    kh = kh_level_of(rank, life)
    src = "lok"
    if animal:   # (S54: Rank 1 = hostile (wolves, bears): EXP; pct 50 wolves / 100 bears; every other animal no EXP)
        hostile = rank == 1
        pct = 50 if "Wolf" in actor else 100
        return (kh, pct, pct if hostile else 0, 6 if hostile else 2, -1, "", "lok")
    pct, lok_named = None, False
    for rx, p in TK_PCT:
        if rx.search(actor):
            pct, src = p, "tk-guess"
            break
    if pct is None:
        pct = lok_kind_pct(actor)
        lok_named = bool(pct)   # (0 = LoK's boss / dragon rule: TotK's own class still picks its KH2 row)
    if pct is None and cls == "Boss":   # (TotK's own boss class, no LoK rule names it: LoK's BOSS treatment, GUESS)
        pct, src = 0, "tk-guess"
    if pct is None:
        pct = 100
    boss = (BOSS.search(actor) and not actor.startswith("Enemy_Dragon")) or (cls == "Boss" and pct == 0)
    if actor.startswith("Enemy_Dragon") and cls == "Boss":   # (TotK's Demon Dragon is a boss of its own, not a spirit dragon)
        boss = True
    exp_pct = 0 if pct == 0 else 100 if actor in LOK_PCT_ROW else pct
    if actor in LOK_PCT_ROW:
        pct = LOK_PCT_ROW[actor]
    enmp, kh2, bsrc = boss_row(actor, cls, life, lok_named)
    src = bsrc if bsrc in ("tk-guess", "life-guess") else src if src != "lok" else bsrc   # (the GUESS part wins the label)
    return (kh, pct, exp_pct, 1 if boss else 0, enmp, kh2, src)


def names(rom):
    """actor -> English name (PictureBook / Boss .msbt <actor>_Name); {} when the text is not there"""
    out = {}
    try:
        mals = sorted(p for p in rom.files if re.match(r"Mals/USen\.Product\.\d+\.sarc\.zs$", p))
        if not mals:
            return out
        data = rom.get(mals[-1])
        mem = shrines.sarc(data)
        for f in ("ActorMsg/Boss.msbt", "ActorMsg/PictureBook.msbt"):
            if f in mem:
                lo, hi = mem[f]
                out.update({k[:-5]: gear.ascii_name(v) for k, v in shrines.msbt(data[lo:hi]).items() if k.endswith("_Name")})
    except Exception as e:        # (names are for the log; the numbers still work)
        print("[enemies] no English names (%s)" % e, flush=True)
    return out


def find(romfs, log=print):
    """-> sorted rows (actor, life, danger, class, kh, pct, exp_pct, flags, enmp, kh2, src, name)"""
    rom = shrines.Romfs(romfs)
    try:
        packs = sorted(p for p in rom.files if p.startswith(PACKS) and p.endswith(".pack.zs"))
        par, actors, read = gear.Params(), [], 0
        for p in packs:
            raw = rom.get(p)
            a = p[len(PACKS):-len(".pack.zs")]
            mine = (a.startswith("Enemy_") or a.startswith("Animal_")) and not SKIP.search(a)
            # (parents of the enemies' param files sit in other packs too: every pack that has one of the wanted kinds; an
            # enemy's own pack always: its ActorParam may take every component from a $parent)
            if not mine and not any(t in raw for t in (b"LifeParam", b"GameBalanceClientParam", b"EnemyCommonParam",
                                                       b"GameParameterTable")):
                continue
            read += 1
            par.add(raw, shrines.sarc(raw), lambda k: WANT.match(k) is not None)
            if mine:
                actors.append(a)
        nm = names(rom)
    finally:
        rom.close()
    rows = []
    for a in actors:
        comp = par.merged("Actor/%s.engine__actor__ActorParam.bgyml" % a).get("Components") or {}
        if not isinstance(comp, dict):
            continue
        lp = par.merged(gear._work(comp.get("LifeRef")))
        life = gear._num(par.merged(gear._work(lp.get("LifeParameters"))).get("MaxLife")) if lp.get("LifeParameters") else 0
        if not isinstance(life, int) or life <= 0:
            continue
        gt = par.merged(gear._work(comp.get("GameParameterTableRef"))).get("Components")
        ec = par.merged(gear._work(gt.get("EnemyCommonParam"))) if isinstance(gt, dict) else {}
        danger = par.merged(gear._work(comp.get("GameBalanceClientRef"))).get("DangerLevel")
        danger = danger if isinstance(danger, int) and not isinstance(danger, bool) else -1
        cls = ec.get("EnemyClass") if isinstance(ec.get("EnemyClass"), str) else "-"
        kh, pct, exp_pct, flags, enmp, kh2, src = row_of(a, life, danger if danger >= 0 else None, cls)
        rows.append((a, life, danger, cls, kh, pct, exp_pct, flags, enmp, kh2 or "-", src, (nm.get(a) or "-").replace("\t", " ")))
    rows.sort(key=lambda r: r[0].encode("utf-8"))   # (strcmp order: the driver's binary search)
    ne = sum(1 for r in rows if r[0].startswith("Enemy_"))
    log("[enemies] %d actor packs read: %d enemies, %d animals (%d with a KH2 boss row, %d GUESS rows)"
        % (read, ne, len(rows) - ne, sum(1 for r in rows if r[8] >= 0), sum(1 for r in rows if "guess" in r[10])))
    return rows


def write(out, rows):
    tmp = out + ".tmp"
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with open(tmp, "w", encoding="utf-8", newline="\n") as f:
        f.write("# %s: Tears of the Keyblade's enemy table, read on this PC from your own TotK files by enemies.py (%d rows).\n"
                % (MAGIC, len(rows)))
        f.write("# E actor life danger class kh_level pct exp_pct flags enmp kh2 src name\n")
        for r in rows:
            f.write("E\t" + "\t".join(str(x) for x in r) + "\n")
    os.replace(tmp, out)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--romfs", required=True, help="the TotK install's romfs folder (romfs.bin + index.json), only read")
    ap.add_argument("--out", required=True)
    ap.add_argument("--min", type=int, default=None, help=argparse.SUPPRESS)   # (tests)
    a = ap.parse_args(argv)
    t0 = time.time()
    try:
        rows = find(a.romfs, lambda s: print(s, flush=True))
    except Exception as e:
        print("[enemies] FAILED reading %s: %s" % (a.romfs, e), flush=True)
        return 1
    need = MIN_ENEMIES if a.min is None else a.min
    if sum(1 for r in rows if r[0].startswith("Enemy_")) < need:
        print("[enemies] FAILED: only %d enemies found" % sum(1 for r in rows if r[0].startswith("Enemy_")), flush=True)
        return 1
    write(a.out, rows)
    print("[enemies] %d rows -> %s in %.1f s" % (len(rows), a.out, time.time() - t0), flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
