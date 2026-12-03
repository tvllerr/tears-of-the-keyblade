"""Tears of the Keyblade (s321 gear): Link's TotK weapons, shields, armour and Fuse materials, read from the player's OWN TotK
romfs at install time, for the KH2 Equipment page (Legend of Kairi's BotW Weapons tab, Armor rows and Shield row: LoK
runtime/sora_wpn_tab.h, sora_armor_tab.h, sora_shield_tab.h, compiled there from BotW's romfs). Tears ships no game data
(upstream AGENTS.md: game content never in git or a release): the table is made on the player's PC from their files, like the
shrine doors (shrines.py) and the chest list (chests.py). Read by tools/sora/driver/sora_totk_gear.h.

  python gear.py --romfs <TotK install>/romfs --out <root>/sora-data/world/totk_gear.txt

What it reads (VERIFIED s321 on TotK 1.4.3's romfs, D:/SoraBotW/sb/s321/gear/scan.py): every Pack/Actor/<actor>.pack.zs whose
ActorParam (with its $parent chain) names a component below; each component file is merged with its own $parent chain
("Work/<path>.gyml" = the pack member "<path>.bgyml"; a parent another pack holds is looked up there):
  WeaponRef      game__component__WeaponParam: BaseAttack, WeaponType (SmallSword / LargeSword / Spear), SubType,
                 AttachMulAttackValue (x the fused material's attack; missing = 1)
  ShieldRef      game__component__ShieldParam: GuardPower, AttachMulGuardValue (missing = 1)
  ArmorRef       game__component__ArmorParam: BaseDefense (the slot from the actor name: _Head / _Upper / _Lower)
  AttachmentRef  game__component__AttachmentParam: AdditionalDamage (= the attack this actor adds when fused, TotK's Fuse),
                 AdditionalGuardPower
  LifeRef        game__component__LifeParam -> LifeParameters MaxLife (durability)
The blade's extent along +Z (LoK zmin / zmax: grip side .. tip, metres) = the AutoCalc Min / Max Z of the pack's
Phive/ShapeParam/<actor>_Body (else any *_Body) shape. English names: Mals/USen.Product.*.sarc.zs ActorMsg/PouchContent.msbt,
label <actor>_Name ("" if missing).

Output: a text file (UTF-8, LF): two '#' lines, then one row per actor, tab-separated, by kind:
  W  actor  type(0 one-handed, 1 two-handed, 2 spear)  attack  life  fusemul(x100)  zmin(mm)  zmax(mm)  keyblade(1 = keep the Keyblade)  name
  S  actor  guard  life  fusemul(x100)  name
  A  actor  slot(0 Head, 1 Body, 2 Legs)  defense  name
  M  actor  fuse attack  fuse guard  name          (every actor that adds attack or guard when fused, weapons included)
Exit code 0 = written (prints "[gear] ... -> <out>"); 1 = failed (nothing written).
Runs on the TotK build kit's python 3.14 and on the dev venv's 3.12 (shrines.py's romfs + BYML + MSBT readers).
"""
import argparse
import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))   # (run as a script with -P: its sibling shrines.py)
import shrines  # noqa: E402

MAGIC = "TKGR 1"
MIN_WEAPONS, MIN_SHIELDS, MIN_ARMOR = 50, 10, 100   # fewer = a wrong romfs (TotK 1.4.3, s321: 215 weapons incl. the Keyblade-only ones, 42 shields, 586 armour pieces, 452 fuse materials)
PACKS = "Pack/Actor/"
TYPES = {"SmallSword": 0, "LargeSword": 1, "Spear": 2}
SLOTS = {"Head": 0, "Upper": 1, "Lower": 2}
# LoK's "keep the Keyblade" kinds (sora_wpn_tab.h: Rod, Torch, Fan, PikoHam; boomerangs are swung since s260): TotK SubTypes
# with no blade Sora should swing. GUESS: TotK's names for those kinds; an actor with no English name (NPC / dummy) too.
KEEP_KB = ("Torch", "Fan", "PikoHam", "Rod")


def _work(ref):
    """'Work/Component/X.gyml' or '?Component/X.bgyml' -> the pack member path 'Component/X.bgyml'"""
    if not isinstance(ref, str) or not ref:
        return None
    ref = ref.lstrip("?")
    if ref.startswith("Work/"):
        ref = ref[5:]
    if ref.endswith(".gyml"):
        ref = ref[:-5] + ".bgyml"
    return ref


class Params:
    """every BYML param file seen in the packs read so far (path -> root), merged with its $parent chain on request"""

    def __init__(self):
        self.files = {}

    def add(self, raw, members, want):
        for k, (lo, hi) in members.items():
            if k.endswith(".bgyml") and k not in self.files and want(k):
                try:
                    self.files[k] = shrines.Byml(raw[lo:hi]).root
                except Exception:
                    self.files[k] = None

    def merged(self, path, depth=0):
        d = self.files.get(path)
        if not isinstance(d, dict) or depth > 12:
            return {}
        out = dict(self.merged(_work(d.get("$parent")), depth + 1)) if d.get("$parent") else {}
        for k, v in d.items():
            if k == "Components" and isinstance(v, dict) and isinstance(out.get(k), dict):
                c = dict(out[k])
                c.update(v)
                out[k] = c
            elif k != "$parent":
                out[k] = v
        return out


WANT = re.compile(r"^(Actor/|Component/(WeaponParam|ShieldParam|ArmorParam|AttachmentParam|LifeParam)/|Life/LifeParameters/|"
                  r"Phive/ShapeParam/.*_Body\.)")


def ascii_name(s):
    """the KH2 menu font is ASCII: TotK's curly quotes as straight ones, anything else non-ASCII dropped"""
    s = s.replace(chr(0x2019), "'").replace(chr(0x2018), "'").replace(chr(0x201c), '"').replace(chr(0x201d), '"').replace(chr(9), " ")
    return "".join(c for c in s if 32 <= ord(c) < 127)


def names(rom):
    """actor -> English name (PouchContent.msbt <actor>_Name); {} when the text is not there"""
    try:
        mals = sorted(p for p in rom.files if re.match(r"Mals/USen\.Product\.\d+\.sarc\.zs$", p))
        if not mals:
            return {}
        data = rom.get(mals[-1])
        lo, hi = shrines.sarc(data)["ActorMsg/PouchContent.msbt"]
        return {k[:-5]: ascii_name(v) for k, v in shrines.msbt(data[lo:hi]).items() if k.endswith("_Name")}
    except Exception as e:        # (names are for the menu rows; the numbers still work)
        print("[gear] no English names (%s)" % e, flush=True)
        return {}


def _num(v, dflt=0):
    return v if isinstance(v, (int, float)) and not isinstance(v, bool) else dflt


def find(romfs, log=print):
    """-> dict kind -> sorted rows (see the module text)"""
    rom = shrines.Romfs(romfs)
    try:
        packs = sorted(p for p in rom.files if p.startswith(PACKS) and p.endswith(".pack.zs"))
        par, actors, read = Params(), {}, 0
        for p in packs:
            raw = rom.get(p)
            if not any(t in raw for t in (b"WeaponParam", b"ShieldParam", b"ArmorParam", b"AttachmentParam")):
                continue
            read += 1
            mem = shrines.sarc(raw)
            par.add(raw, mem, lambda k: WANT.match(k) is not None)
            actor = p[len(PACKS):-len(".pack.zs")]
            body = ["Phive/ShapeParam/%s_Body.phive__ShapeParam.bgyml" % actor] + sorted(k for k in mem if k.startswith("Phive/ShapeParam/") and "_Body." in k)
            actors[actor] = ("Actor/%s.engine__actor__ActorParam.bgyml" % actor, body)
        nm = names(rom)
    finally:
        rom.close()
    rows = {"W": [], "S": [], "A": [], "M": []}
    for actor, (ap, body) in sorted(actors.items()):
        comp = par.merged(ap).get("Components") or {}
        if not isinstance(comp, dict):
            continue
        name = nm.get(actor, "").replace("\t", " ")
        life = _num(par.merged(_work(par.merged(_work(comp.get("LifeRef"))).get("LifeParameters"))).get("MaxLife"))
        at = par.merged(_work(comp.get("AttachmentRef")))
        fuse, fguard = _num(at.get("AdditionalDamage")), _num(at.get("AdditionalGuardPower"))
        if fuse > 0 or fguard > 0:
            rows["M"].append((actor, int(fuse), int(fguard), name))
        w = par.merged(_work(comp.get("WeaponRef")))
        if w.get("WeaponType") in TYPES:
            z0, z1 = 0.0, 0.0
            for b in body:
                ac = (par.files.get(b) or {}).get("AutoCalc") if isinstance(par.files.get(b), dict) else None
                if isinstance(ac, dict) and isinstance(ac.get("Min"), dict) and isinstance(ac.get("Max"), dict):
                    z0, z1 = _num(ac["Min"].get("Z"), 0.0), _num(ac["Max"].get("Z"), 0.0)
                    break
            sub = w.get("SubType") if isinstance(w.get("SubType"), list) else []
            kb = 1 if not name or any(s in KEEP_KB for s in sub) else 0
            rows["W"].append((actor, TYPES[w["WeaponType"]], int(_num(w.get("BaseAttack"))), int(life),
                              int(round(_num(w.get("AttachMulAttackValue"), 1.0) * 100)), int(round(z0 * 1000)), int(round(z1 * 1000)), kb, name))
            continue
        s = par.merged(_work(comp.get("ShieldRef")))
        if "GuardPower" in s:
            rows["S"].append((actor, int(_num(s.get("GuardPower"))), int(life), int(round(_num(s.get("AttachMulGuardValue"), 1.0) * 100)), name))
            continue
        a = par.merged(_work(comp.get("ArmorRef")))
        m = re.search(r"_(Head|Upper|Lower)(_|$)", actor)
        if "BaseDefense" in a and m and actor.startswith("Armor_"):
            rows["A"].append((actor, SLOTS[m.group(1)], int(_num(a.get("BaseDefense"))), name))
    log("[gear] %d actor packs read: %d weapons, %d shields, %d armour pieces, %d fuse materials"
        % (read, len(rows["W"]), len(rows["S"]), len(rows["A"]), len(rows["M"])))
    return rows


def check(rows):
    """-> None, or why the table looks like a wrong romfs"""
    if len(rows["W"]) < MIN_WEAPONS or len(rows["S"]) < MIN_SHIELDS or len(rows["A"]) < MIN_ARMOR:
        return "only %d weapons / %d shields / %d armour pieces found" % (len(rows["W"]), len(rows["S"]), len(rows["A"]))
    return None


def write(out, rows):
    tmp = out + ".tmp"
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with open(tmp, "w", encoding="utf-8", newline="\n") as f:
        f.write("# %s: Tears of the Keyblade's gear table, read on this PC from your own TotK files by gear.py.\n" % MAGIC)
        f.write("# W actor type attack life fusemul zmin zmax keyblade name | S actor guard life fusemul name | A actor slot def name | "
                "M actor fuse guard name (%d %d %d %d)\n" % (len(rows["W"]), len(rows["S"]), len(rows["A"]), len(rows["M"])))
        for k in "WSAM":
            for r in rows[k]:
                f.write(k + "\t" + "\t".join(str(x) for x in r) + "\n")
    os.replace(tmp, out)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--romfs", required=True, help="the TotK install's romfs folder (romfs.bin + index.json), only read")
    ap.add_argument("--out", required=True)
    a = ap.parse_args(argv)
    t0 = time.time()
    try:
        rows = find(a.romfs, lambda s: print(s, flush=True))
    except Exception as e:
        print("[gear] FAILED reading %s: %s" % (a.romfs, e), flush=True)
        return 1
    bad = check(rows)
    if bad:
        print("[gear] FAILED: %s" % bad, flush=True)
        return 1
    write(a.out, rows)
    print("[gear] %d weapons, %d shields, %d armour pieces, %d fuse materials -> %s in %.1f s"
          % (len(rows["W"]), len(rows["S"]), len(rows["A"]), len(rows["M"]), a.out, time.time() - t0), flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
