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

(s336 tobjs A1) The co-op id report, NOT part of the install (it reads every Banc map unit, minutes):
  python worldobj.py --romfs <TotK install>/romfs --collisions
The co-op driver (tools/sora/driver/sora_totk_netobjs.h) sends a broken object's u64 placement Hash folded to Legend of Kairi's
u32 wire id (lo ^ hi). This counts, among the placed objects it shares (kinds b / t / k), the ids two DIFFERENT Hashes fold to
(the wrong-object risk) and how many of those stand within 5 m of each other (the driver's place check cannot tell those apart).
TotK 1.4.3 (s336, the user's romfs): 0 and 0. Exit 0 = no shared id held by two objects within 5 m; 3 = some (the driver then
needs the full Hash on the wire); 1 = failed.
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


SHARED = "btk"          # the kinds the co-op driver shares (sora_totk_netobjs_core.h tob_wire_kind): breakables, trees, trunks
BANC = "Banc/"
UNIT_SUFFIX = ".bcett.byml.zs"
NEAR_M = 5.0           # the co-op driver's TOB_POS_M (LoK NO_POS_M): one id that far apart is never taken for the other


def fold(h):
    """TotK's u64 placement Hash -> the co-op wire's u32 id: lo ^ hi, 0 -> 1, 0 = none (sora_totk_netobjs_core.h tob_fold =
    sora_totk_netedmg_core.h te_fold)"""
    h &= (1 << 64) - 1
    if not h or h == (1 << 64) - 1:   # (all-ones = a spawned object's "none", s336 lab)
        return 0
    return ((h ^ (h >> 32)) & 0xFFFFFFFF) or 1


def placements(romfs, log=print):
    """(s336 tobjs A1) every placed actor of every Banc/** map unit -> list of (hash, actor, (x, y, z), unit). Reads every unit
    (TotK 1.4.3: 137,444 units, 2,006,045 actors, 2-6 min at low priority): the --collisions report only, never the install step."""
    rom = shrines.Romfs(romfs)
    out, units = [], 0
    try:
        for p in sorted(p for p in rom.files if p.startswith(BANC) and p.endswith(UNIT_SUFFIX)):
            units += 1
            for a in shrines.Byml(rom.get(p)).root.get("Actors") or []:
                if not isinstance(a, dict) or not isinstance(a.get("Hash"), int):
                    continue
                t = a.get("Translate") or [0, 0, 0]
                try:
                    pos = tuple(float(x) for x in list(t)[:3])
                except (TypeError, ValueError):
                    pos = (0.0, 0.0, 0.0)
                out.append((a["Hash"] & ((1 << 64) - 1), str(a.get("Gyaml", "")), pos, p))
    finally:
        rom.close()
    log("[worldobj] %d map units read: %d placed actors" % (units, len(out)))
    return out


def collisions(placed, kinds):
    """(s336 tobjs A1) the co-op wire's u32 ids (fold) of the placed objects the co-op driver shares. placed = placements(),
    kinds = {actor: kind letter} (find()'s rows; the driver matches names cut at 47). -> dict:
      shared       placed objects of the SHARED kinds, by kind
      ids          folded ids held by 2+ DIFFERENT Hashes among them (the wrong-object risk; TotK 1.4.3: 0)
      near         of those, pairs within NEAR_M (the driver's place check would not tell them apart)
      twice        one Hash placed 2+ times among them (other scenes' copies; the place check keeps them apart)
      others       folded ids they share with a placed actor of another / no kind (the driver never matches those: info)
      examples     up to 5 (id, actor, unit, actor, unit) of ids"""
    by_id, all_ids = {}, {}
    kinds = {n[:47]: k for n, k in kinds.items()}   # (both sides cut at 47, as the driver's names)
    cnt = {k: 0 for k in SHARED}
    for h, actor, pos, unit in placed:
        f = fold(h)
        k = kinds.get(actor[:47])
        if k in cnt:
            cnt[k] += 1
            by_id.setdefault(f, []).append((h, actor, pos, unit))
        all_ids.setdefault(f, set()).add((h, k in cnt))
    ids = near = twice = others = 0
    ex = []
    for f, objs in by_id.items():
        hashes = {o[0] for o in objs}
        if len(objs) > len(hashes):
            twice += 1
        if len(hashes) > 1:
            ids += 1
            for i in range(len(objs)):
                for j in range(i + 1, len(objs)):
                    a, b = objs[i], objs[j]
                    if a[0] != b[0] and sum((x - y) ** 2 for x, y in zip(a[2], b[2])) < NEAR_M * NEAR_M:
                        near += 1
            if len(ex) < 5:
                ex.append(("%08x" % f, objs[0][1], objs[0][3], objs[1][1], objs[1][3]))
        if any(not shared for _h, shared in all_ids[f]):
            others += 1
    return {"shared": cnt, "ids": ids, "near": near, "twice": twice, "others": others, "examples": ex}


def collision_text(r):
    return ("[worldobj] co-op ids: %d placed breakables, %d trees, %d trunks; %d u32 ids held by 2+ different Hashes (%d pairs "
            "within %.0f m), %d Hashes placed twice, %d ids also held by an actor the co-op never matches"
            % (r["shared"]["b"], r["shared"]["t"], r["shared"]["k"], r["ids"], r["near"], NEAR_M, r["twice"], r["others"]))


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
    ap.add_argument("--out", help="the table to write (needed unless --collisions)")
    ap.add_argument("--collisions", action="store_true", help="(s336) the co-op id report instead: reads every Banc unit, writes nothing")
    ap.add_argument("--min", type=int, default=None, help=argparse.SUPPRESS)   # (tests)
    a = ap.parse_args(argv)
    t0 = time.time()
    if a.collisions:
        try:
            rows = find(a.romfs, lambda s: print(s, flush=True))
            r = collisions(placements(a.romfs, lambda s: print(s, flush=True)), {x[0]: x[1] for x in rows})
        except Exception as e:
            print("[worldobj] FAILED reading %s: %s" % (a.romfs, e), flush=True)
            return 1
        print(collision_text(r), flush=True)
        for e in r["examples"]:
            print("[worldobj]   id %s: %s (%s) / %s (%s)" % e, flush=True)
        print("[worldobj] co-op id report in %.1f s" % (time.time() - t0), flush=True)
        return 3 if r["near"] else 0
    if not a.out:
        ap.error("--out is required")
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
