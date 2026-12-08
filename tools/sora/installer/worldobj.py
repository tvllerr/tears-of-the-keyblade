"""Tears of the Keyblade (s323 worldobj): TotK's world objects the Keyblade breaks, fells, chops, sets off or flips (gap audit
F1-F4), read from the player's OWN TotK romfs at install time, for tools/sora/driver/sora_totk_world.h. Legend of Kairi
(sw-a41) took the same facts from BotW at run time (linkpos.c: DamageParam Breakable + its rates, LumberjackTree, the
BarrelBomb AI, the SwitchHit names); TotK keeps them in each actor pack's params, so the table is made on the player's PC from
his own files, like the enemy table (enemies.py): Tears ships no game data.

  python worldobj.py --romfs <TotK install>/romfs --out <root>/sora-data/world/totk_worldobj.txt

What it reads (VERIFIED s323 on TotK 1.4.3's romfs, D:/SoraBotW/sb/s323/worldrecon/survey.py): every Pack/Actor/<actor>.pack.zs
whose ActorParam (with its $parent chain, as gear.py) has a LifeRef:
  LifeRef               game__component__LifeParam -> LifeParameters MaxLife; DamageParameters -> ExternalDamageParameters:
                        DamageRates (per TotK AttackType name, + "Lightning"), ExternalDamageExceptionDefines (Rule names)
  LumberedRef           game__component__LumberedParam LumberedType (StandingTree = a tree that falls, Trunk = a felled log)
  ChemicalRef           game__component__ChemicalParam Object[0].ChemicalMaterial (wood, ceramic, BarrelBomb ...)
  PerceptionEmitterRef  only its file name (DestructibleObjectCommon = TotK's own "destructible object" mark)
The kinds (LoK's lists, by TotK's data):
  s  hit switch     the name holds "SwitchHit" (LoK linkpos.c: SwitchHit / SwitchHitOnce, the same AI SwitchHit in TotK)
  x  explosive barrel  ChemicalMaterial BarrelBomb and the name holds "BarrelBomb" (LoK sora_bbomb.h: the BarrelBomb AI);
                    TimerBarrelBomb (a TotK-only timed barrel) is left out: no LoK answer
  t  standing tree  LumberedType StandingTree, or no type but a LumberedActor list (the trunk + stump it turns into; GUESS:
                    TotK's default type) (LoK: BotW's LumberjackTree trees)
  k  trunk          LumberedType Trunk (LoK logchop: a felled tree's log, one hit = wood)
  b  breakable      MaxLife > 0 with DamageRates, marked destructible (perception DestructibleObjectCommon), or a liftable
                    wood / ceramic barrel or pot (perception LiftableCommon), or burning ivy, or a tumbleweed (LoK: BotW's
                    DamageParam Breakable). Left out (no LoK answer, a question in the s323 report): Ultrahand building
                    parts (AsbObj_*), the parts of bosses / enemies (names below), rows whose Keyblade, Blizzard and
                    Thunder rates are all 0 (bomb-only rocks: LoK's own rule gives them nothing; logged as a count)

Output: a text file (UTF-8, LF): two '#' lines, then one row per actor, tab-separated, sorted by actor (strcmp order):
  O  actor  kind  life  small  large  arrow  fire  electric  lightning  bomb  material  nullify
rates x1000 as integers (TotK's DamageRates: 1.0 = 1000, 100.0 = 100000), -1 = the rate is not in the actor's params;
nullify = 1 when the actor's rule NullifyDamageOutsideSettings stands (trees, trunks, wooden signs: only Sharp + Sweep low
hits, TreeCut, bombs, EnviromentDestruction hurt it), else 0. The driver matches the actor name cut at 47 characters.
Exit code 0 = written (prints "[worldobj] ... -> <out>"); 1 = failed (nothing written).
Runs on the TotK build kit's python 3.14 and on the dev venv's 3.12 (shrines.py's romfs + BYML readers).
"""
import argparse
import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))   # (run as a script with -P: its siblings)
import gear  # noqa: E402   (Params, _work, _num: the $parent merge)
import shrines  # noqa: E402

MAGIC = "TKWO 1"
MIN_ROWS = 200         # fewer = a wrong romfs (TotK 1.4.3, s323: see the log line's counts)
PACKS = "Pack/Actor/"
WANT = re.compile(r"^(Actor/|Component/(LifeParam|LumberedParam|ChemicalParam)/|Life/(LifeParameters|DamageParameters)/)")
# the actors that are never world objects for Sora (the enemy table's and the gear's own, NPCs, the player, items)
NOT_MINE = ("Enemy_", "Npc_", "Armor_", "Weapon_", "Animal_", "Player", "Item_", "Parasail", "Horse_")
RATES = ("SmallWeapon", "LargeWeapon", "Arrow", "Fire", "Electric", "Lightning", "Bomb")
# breakables left out: Ultrahand building parts (TotK only) and the parts / shots of bosses and enemies (no LoK answer)
SKIP_B = re.compile(r"^AsbObj_|_Weapon|Rock_Weapon|CannonBall|ForAttachment|WeakPoint|IceBall|SnowBall|DungeonBoss|_ForDrake|"
                    r"YabusameTarget|BlockMaster")


def _base(ref):
    """'Work/Component/X/Name.game__...gyml' -> 'Name'"""
    return os.path.basename(ref).split(".")[0] if isinstance(ref, str) and ref else ""


def kind_of(actor, life, rates, lum, mat, pe):
    """the row's kind letter (see the module text), None = not a world object for Sora"""
    if "SwitchHit" in actor:
        return "s"
    if mat == "BarrelBomb" and "BarrelBomb" in actor and not actor.startswith("Timer"):
        return "x"
    if not isinstance(life, int) or life <= 0 or not rates:
        return None
    if lum == "StandingTree":
        return "t"
    if lum == "Trunk":
        return "k"
    mark = (pe == "DestructibleObjectCommon" or (pe == "LiftableCommon" and mat in ("wood", "ceramic")) or mat == "ivy_burn"
            or actor.startswith("Obj_Tumbleweed"))
    if not mark or SKIP_B.search(actor):
        return None
    return "b"


def find(romfs, log=print):
    """-> sorted rows (actor, kind, life, small, large, arrow, fire, electric, lightning, bomb, material, nullify)"""
    rom = shrines.Romfs(romfs)
    try:
        packs = sorted(p for p in rom.files if p.startswith(PACKS) and p.endswith(".pack.zs"))
        par, actors, read = gear.Params(), [], 0
        for p in packs:
            raw = rom.get(p)
            a = p[len(PACKS):-len(".pack.zs")]
            # (an actor whose ActorParam has a $parent may take its LifeRef from it: kept, checked after the merge)
            mine = not a.startswith(NOT_MINE) and (b"LifeRef" in raw or b"$parent" in raw)
            # (the params' $parents sit in other packs too: every pack that holds one of the wanted kinds is read)
            if not mine and not any(t in raw for t in (b"LifeParam", b"DamageParameters", b"LifeParameters", b"LumberedParam",
                                                       b"ChemicalParam")):
                continue
            read += 1
            par.add(raw, shrines.sarc(raw), lambda k: WANT.match(k) is not None)
            if mine:
                actors.append(a)
    finally:
        rom.close()
    rows, zero = [], 0
    for a in actors:
        ap = par.merged("Actor/%s.engine__actor__ActorParam.bgyml" % a)
        comp = ap.get("Components") or {}
        if not isinstance(comp, dict) or not comp.get("LifeRef"):
            continue
        lr = par.merged(gear._work(comp.get("LifeRef")))
        lp = par.merged(gear._work(lr.get("LifeParameters"))) if lr.get("LifeParameters") else {}
        dp = par.merged(gear._work(lr.get("DamageParameters"))) if lr.get("DamageParameters") else {}
        life = gear._num(lp.get("MaxLife"), 0)
        ext = dp.get("ExternalDamageParameters") if isinstance(dp.get("ExternalDamageParameters"), dict) else {}
        rates = ext.get("DamageRates") if isinstance(ext.get("DamageRates"), dict) else {}
        exc = ext.get("ExternalDamageExceptionDefines") if isinstance(ext.get("ExternalDamageExceptionDefines"), list) else []
        nullify = int(any(isinstance(e, dict) and e.get("Rule") == "NullifyDamageOutsideSettings" for e in exc))
        lu = par.merged(gear._work(comp.get("LumberedRef"))) if comp.get("LumberedRef") else {}
        lum = lu.get("LumberedType")
        if lum is None and isinstance(lu.get("LumberedActor"), list) and lu["LumberedActor"]:
            lum = "StandingTree"   # (most trees name no type, only the trunk + stump they turn into: TotK's default type)
        mat = ""
        ch = par.merged(gear._work(comp.get("ChemicalRef"))) if comp.get("ChemicalRef") else {}
        obj = ch.get("Object") if isinstance(ch.get("Object"), list) else []
        if obj and isinstance(obj[0], dict):
            mat = _base(obj[0].get("ChemicalMaterial"))
        k = kind_of(a, life, rates, lum, mat, _base(comp.get("PerceptionEmitterRef")))
        if not k:
            continue
        r = [int(round(gear._num(rates[n]) * 1000)) if n in rates else -1 for n in RATES]
        if k == "b" and max(r[0], r[1], r[2], r[5]) <= 0:   # (bomb-only: no Keyblade / Blizzard / Thunder rate; LoK's
            zero += 1                                         # Fire rule (wood names) never names a rock either)
            continue
        rows.append((a, k, life if isinstance(life, int) else 0, *r, mat or "-", nullify))
    rows.sort(key=lambda r: r[0].encode("utf-8"))   # (strcmp order: the driver's binary search)
    cnt = {k: sum(1 for r in rows if r[1] == k) for k in "bkstx"}
    log("[worldobj] %d actor packs read: %d breakables, %d trees, %d trunks, %d explosive barrels, %d hit switches (%d bomb-only "
        "rows left out)" % (read, cnt["b"], cnt["t"], cnt["k"], cnt["x"], cnt["s"], zero))
    return rows


def write(out, rows):
    tmp = out + ".tmp"
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with open(tmp, "w", encoding="utf-8", newline="\n") as f:
        f.write("# %s: Tears of the Keyblade's world objects, read on this PC from your own TotK files by worldobj.py (%d rows).\n"
                % (MAGIC, len(rows)))
        f.write("# O actor kind life small large arrow fire electric lightning bomb material nullify (rates x1000, -1 none)\n")
        for r in rows:
            f.write("O\t" + "\t".join(str(x) for x in r) + "\n")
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
        print("[worldobj] FAILED reading %s: %s" % (a.romfs, e), flush=True)
        return 1
    need = MIN_ROWS if a.min is None else a.min
    if len(rows) < need:
        print("[worldobj] FAILED: only %d rows found" % len(rows), flush=True)
        return 1
    write(a.out, rows)
    print("[worldobj] %d rows -> %s in %.1f s" % (len(rows), a.out, time.time() - t0), flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
