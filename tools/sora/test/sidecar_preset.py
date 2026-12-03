"""Tears of the Keyblade TEST tool (s321 tools): Sora's state presets through the levels sidecar, never a save edit.

Sora's KH2 state lives in the levels sidecar <profile>/sora_kh2/<slot>.json (tools/sora/driver/sora_totk_levels.h
tl_file_write / tl_file_read; the other parts add their members through tl_extra_add: abilities ab_on / ab_seen,
chest abilities chest_mask, drive drive / valor / wisdom / limit / master / final, keyblades keyblade / kb_owned, orbs
munny, gear wpnuse). This tool writes such a file for a test run so a run can start at LV 50 with every form, Keyblade
and ability without playing there. The KH2 numbers (EXP per level, form EXP per level, the Keyblade / ability rows) are
READ from the bake of the player's own KH2 (--data, default the dev bake D:/SoraBotW/data; an install has sora-data/):
nothing of KH2 is in this file.

Presets (--set key=value changes any of them):
  lv1   a fresh Sora: LV 1, forms LV 1, empty gauge, the start Keyblades, no chest abilities
  lv20  mid: LV 20, Valor + Wisdom LV 3 (Drive max 3 + 2 + 2 = 7), gauge 5 bars, the start Keyblades
  lv50  LV 50, all five forms at their top level (Drive max 9 = KH2's cap), a full gauge, every Keyblade owned, every
        ability row given as a chest ability (learned; they equip as the AP fits, as a new save's do), and (run only) the
        Debug Menu's "Drive Forms" row on through its hot-reload env SORA_TOTK_FMDBG, so Limit / Master / Final are open
        whatever temples the save has done (the save itself is never touched)

--set keys: the sidecar's own members (exp kills drive valor wisdom limit master final keyblade kb_owned ab_on ab_seen
chest_mask munny wpnuse; integers, "all" for the masks) and the friendly ones: lv=<1..99> (the EXP that reaches it),
<form>_lv=<1..7> (valor_lv, wisdom_lv, limit_lv, master_lv, final_lv), drive_bars=<n> (n x 100), kb_main=<row|name>,
kb_valor=<row|name> (the "keyblade" pack: main | Valor's hidden slot << 16), fmdbg=0|1 (run: the Drive Forms env).

  python tools/sora/test/sidecar_preset.py show  --preset lv50 [--set lv=60 ...]
  python tools/sora/test/sidecar_preset.py write --preset lv50 --profile <a profile COPY> [--slots slot_05,...] [--undo]
  python tools/sora/test/sidecar_preset.py run   --preset lv50 [--root <tree>] -- <tools/run_game.py arguments>
  python tools/sora/test/sidecar_preset.py check --preset lv50 <run log>     (the driver's read lines vs the preset)

run = tools/run_game.py of --root (default this tree) with one change: right after it copies build/profile to the run's
own prof-<tag> (and swaps the save in), the sidecar is written into THAT copy for every slot_NN of the save (the game
loads one of them; the copy is deleted after the run). write = into a profile folder you name; it refuses the TotK
install, %LOCALAPPDATA% and any folder that is not a profile (no save/<user>/), backs up a sidecar it replaces as
<file>.pre-preset and --undo puts those back.
"""
import argparse
import importlib.util
import json
import os
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
TREE = HERE.parent.parent.parent
DATA_DEFAULT = "D:/SoraBotW/data"
FORMS = ["valor", "wisdom", "limit", "master", "final"]      # fmlv Form 1..5 (sora_totk_drive.h FORM_VALOR .. FORM_FINAL)
FL_MAX_LV = 7
DG_MAX_BASE, DG_MAX_CAP = 3, 9                                 # sora_totk_drive.h DG_MAX_BASE / DG_MAX_CAP (KH2 exe constants)
KB_OWN_ALWAYS = 0x3                                            # LoK sora_kb.h: rows 0 + 1 always owned
FMDBG_ON = "v1 fk=4 id=0 ip=0 fo=0"                            # sora_totk_form.h fm_dbg_env: Drive Forms ON, nothing else
RAW_KEYS = ["exp", "kills", "drive"] + FORMS + ["keyblade", "kb_owned", "ab_on", "ab_seen", "chest_mask", "munny", "wpnuse",
            "anti"]   # (s321 anti: LoK's "anti" points, sora_totk_anti.h)
MASK_KEYS = {"kb_owned", "ab_on", "ab_seen", "chest_mask"}
PRESETS = {
    "lv1": {"lv": 1, "forms": [1, 1, 1, 1, 1], "drive_bars": 0, "kb_owned": 0, "chest_mask": 0, "fmdbg": 0},
    "lv20": {"lv": 20, "forms": [3, 3, 1, 1, 1], "drive_bars": 5, "kb_owned": 0, "chest_mask": 0, "fmdbg": 0},
    "lv50": {"lv": 50, "forms": [FL_MAX_LV] * 5, "drive_bars": DG_MAX_CAP, "kb_owned": "all", "chest_mask": "all", "fmdbg": 1},
}


def forbidden_roots():
    """the user's TotK install(s) + %LOCALAPPDATA%: never written"""
    roots = [Path("D:/recompiled games")]
    la = os.environ.get("LOCALAPPDATA")
    if la:
        roots.append(Path(la))
        try:
            roots.append(Path(json.load(open(Path(la) / "TotK Recomp" / "setup.json", encoding="utf-8"))["dest"]))
        except (OSError, ValueError, KeyError, TypeError):
            pass
    return [r.resolve() for r in roots]


def refuse_path(p):
    p = Path(p).resolve()
    for r in forbidden_roots():
        if p == r or p.is_relative_to(r):
            return "%s is inside %s (the user's install / app data): never written" % (p, r)
    return None


class Tables:
    """the KH2 rows the driver itself reads (sora_totk_kh2data.h, sora_totk_drive.h, sora_totk_kb.h, sora_totk_abil.h)"""

    def __init__(self, data):
        d = Path(data)
        lv = json.load(open(d / "levels" / "kh2_sora_levels.json", encoding="utf-8"))["sora_levels"]
        self.lv_exp = {r["level"]: r["exp_total"] for r in lv}        # EXP that reaches LV n (TL_LV[n-1].exp)
        self.lv_str = {r["level"]: r["str"] for r in lv}
        fm = json.load(open(d / "params" / "fmlv.json", encoding="utf-8"))
        c = {n: i for i, n in enumerate(fm["cols"])}
        self.form_exp = {}                                            # form row -> [EXP that reaches LV 1..7] (DV.exp_at)
        for f in range(len(FORMS)):
            rows = {r[c["Level"]]: r for r in fm["rows"] if r[c["Form"]] == f + 1}
            at, s = [], 0
            for lv_ in range(1, FL_MAX_LV + 1):
                if lv_ not in rows:
                    break
                at.append(s)
                s += int(rows[lv_][c["Exp"]]) if lv_ < FL_MAX_LV else 0
            self.form_exp[f] = at
        kb = json.load(open(d / "keyblades" / "kh2_keyblades.json", encoding="utf-8"))["keyblades"]
        self.kb = [(r["id"], r["name"]) for r in kb]                   # row = owned bit (bake order)
        self.ab_n = len(json.load(open(d / "abilities" / "kh2_abilities.json", encoding="utf-8"))["abilities"])

    def exp_for_lv(self, n):
        if n not in self.lv_exp:
            raise SystemExit("sidecar_preset: no LV %d in the level table" % n)
        return self.lv_exp[n]

    def lv_of(self, exp):   # sora_totk_levels.h tl_level_of
        l = 1
        while l < 99 and (l + 1) in self.lv_exp and exp >= self.lv_exp[l + 1]:
            l += 1
        return l

    def form_exp_for(self, f, n):
        at = self.form_exp[f]
        if not at:
            return 0
        n = max(1, min(n, len(at)))
        return at[n - 1]

    def form_lv(self, f, exp):   # sora_totk_drive.h fl_lv
        at = self.form_exp[f]
        if len(at) < 2 or not at[1]:
            return 1
        l = 1
        while l < len(at) and exp >= at[l]:
            l += 1
        return l

    def kb_row(self, v):
        if re.fullmatch(r"\d+", v):
            i = int(v)
            if 0 <= i < len(self.kb):
                return i
        for i, (_, name) in enumerate(self.kb):
            if name.lower() == v.lower():
                return i
        raise SystemExit("sidecar_preset: no Keyblade %r (rows 0..%d or a name: %s)" % (v, len(self.kb) - 1,
                                                                                          ", ".join(n for _, n in self.kb)))

    def all_mask(self, key):
        n = len(self.kb) if key == "kb_owned" else self.ab_n
        return (1 << min(n, 64)) - 1


def build(t, preset, sets):
    """-> (the sidecar members in the driver's order, run options)"""
    p = PRESETS[preset]
    m = {"exp": t.exp_for_lv(p["lv"]), "kills": 0}
    for f, n in enumerate(p["forms"]):
        m[FORMS[f]] = t.form_exp_for(f, n)
    m["drive"] = p["drive_bars"] * 100
    m["kb_owned"] = p["kb_owned"]
    m["ab_on"], m["ab_seen"] = 0, 0          # (no ab_on = a new save's start: the learned ones equip as the AP fits)
    m["chest_mask"] = p["chest_mask"]
    opt = {"fmdbg": p["fmdbg"]}
    kb_main = kb_valor = None
    for s in sets:
        k, eq, v = s.partition("=")
        k, v = k.strip(), v.strip()
        if not eq or not k:
            raise SystemExit("sidecar_preset: --set wants key=value, got %r" % s)
        if k == "lv":
            m["exp"] = t.exp_for_lv(int(v))
        elif k.endswith("_lv") and k[:-3] in FORMS:
            m[k[:-3]] = t.form_exp_for(FORMS.index(k[:-3]), int(v))
        elif k == "drive_bars":
            m["drive"] = int(v) * 100
        elif k == "kb_main":
            kb_main = t.kb_row(v)
        elif k == "kb_valor":
            kb_valor = t.kb_row(v)
        elif k == "fmdbg":
            opt["fmdbg"] = int(v)
        elif k in MASK_KEYS and v == "all":
            m[k] = "all"
        elif k in RAW_KEYS:
            m[k] = int(v, 0)
        else:
            raise SystemExit("sidecar_preset: unknown --set key %r (raw: %s; friendly: lv, <form>_lv, drive_bars, kb_main, "
                             "kb_valor, fmdbg)" % (k, " ".join(RAW_KEYS)))
    for k in MASK_KEYS:
        if m.get(k) == "all":
            m[k] = t.all_mask(k)
    if kb_main is not None or kb_valor is not None:   # LoK kb_pack: main | Valor's hidden slot << 16 (KH2 item ids)
        main = kb_main if kb_main is not None else 0
        val = kb_valor if kb_valor is not None else (1 if main != 1 else 0)
        if val == main:
            raise SystemExit("sidecar_preset: kb_main and kb_valor are the same Keyblade (one copy each, LoK kb_unpack)")
        m["keyblade"] = t.kb[main][0] | t.kb[val][0] << 16
    return m, opt


def sidecar_text(t, m, slot):
    """the file as tl_file_write writes it: v, exp, kills, lv, str, slot, then the hooks' members"""
    lv = t.lv_of(m["exp"])
    head = {"v": 1, "exp": m["exp"], "kills": m["kills"], "lv": lv, "str": t.lv_str[lv], "slot": slot}
    rest = {k: m[k] for k in RAW_KEYS if k not in ("exp", "kills") and k in m}
    return json.dumps({**head, **rest}, separators=(",", ":")) + "\n"


def expect(t, m):
    """what the driver's read lines should say (sora_totk_levels.h tl_set_exp, drive.h fl_load / dg_load_points, ...)"""
    e = {"lv": t.lv_of(m["exp"]), "exp": m["exp"]}
    flv = []
    for f, name in enumerate(FORMS):
        top = t.form_exp[f][-1] if t.form_exp[f] else 0
        x = min(m[name], top)
        e[name] = (x, t.form_lv(f, x))
        flv.append(e[name][1])
    mx = min(DG_MAX_BASE + sum(l - 1 for l in flv), DG_MAX_CAP)
    bars, fill = m["drive"] // 100, m["drive"] % 100
    if bars >= mx:
        bars, fill = mx, 100
    e["drive"] = (bars, fill, mx)
    own = m["kb_owned"] | KB_OWN_ALWAYS                       # (kb_own_fix: + the always pair + the equipped ones)
    if "keyblade" in m:
        ids = [i for i, _ in t.kb]
        for kid in (m["keyblade"] & 0xFFFF, m["keyblade"] >> 16):
            if kid in ids:
                own |= 1 << ids.index(kid)
    e["kb_owned"] = own & t.all_mask("kb_owned")
    e["chest_mask"] = m["chest_mask"] & t.all_mask("chest_mask")
    return e


def profile_slots(prof):
    users = [d for d in (Path(prof) / "save").iterdir() if d.is_dir()] if (Path(prof) / "save").is_dir() else []
    if len(users) != 1:
        raise SystemExit("sidecar_preset: %s is not a profile (want one save/<user>/ folder, found %d)" % (prof, len(users)))
    return sorted(d.name for d in users[0].iterdir() if d.is_dir() and re.fullmatch(r"slot_\d+", d.name))


def write_sidecars(t, m, prof, slots, say=print):
    bad = refuse_path(prof)
    if bad:
        raise SystemExit("sidecar_preset: REFUSED: " + bad)
    if not slots:
        raise SystemExit("sidecar_preset: no slot_NN in %s" % prof)
    d = Path(prof) / "sora_kh2"
    d.mkdir(exist_ok=True)
    for s in slots:
        p = d / ("%s.json" % s)
        if p.exists() and not Path(str(p) + ".pre-preset").exists():
            os.replace(p, str(p) + ".pre-preset")
        with open(p, "w", encoding="utf-8", newline="\n") as f:
            f.write(sidecar_text(t, m, s))
    say("sidecar_preset: wrote %s/{%s}.json: %s" % (d.as_posix(), ",".join(slots), sidecar_text(t, m, slots[0]).strip()))


def undo(prof, slots):
    bad = refuse_path(prof)
    if bad:
        raise SystemExit("sidecar_preset: REFUSED: " + bad)
    d = Path(prof) / "sora_kh2"
    for s in slots:
        p, b = d / ("%s.json" % s), d / ("%s.json.pre-preset" % s)
        if b.exists():
            os.replace(b, p)
            print("sidecar_preset: %s put back" % p.as_posix())
        elif p.exists():
            p.unlink()
            print("sidecar_preset: %s removed (there was none before)" % p.as_posix())


def check(t, m, opt, log):
    """the driver's read lines in a run log vs the preset -> 0 PASS / 1 FAIL"""
    text = open(log, encoding="utf-8", errors="replace").read()
    e = expect(t, m)
    fails, n = [], 0

    def want(what, rx, show=True):
        nonlocal n
        n += 1
        hit = re.search(rx, text)
        print("  %-9s %s%s" % (what, "ok  " if hit else "MISS", ("  " + hit.group(0)[:150]) if hit and show else "  (want /%s/)" % rx))
        if not hit:
            fails.append(what)

    print("check %s:" % log)
    rd = r"save loaded (slot_\d+): sidecar read"
    want("levels", r"levels: %s: LV %d EXP %d " % (rd, e["lv"], e["exp"]))
    for name in FORMS:
        x, lv = e[name]
        want(name, r"\[%s\] %s: EXP %d \(LV%d\)" % (name, rd, x, lv))
    b, f, mx = e["drive"]
    want("drive", r"\[drive\] %s: %d bars \+ %d \(max %d\)" % (rd, b, f, mx))
    # (no "keyblade" member = the start pair equipped: "no keyblade key: the start set", sora_totk_kb.h kbt_sc_in)
    want("keyblades", r"keyblades: %s: %s: .*owned 0x%x" % (rd, "sidecar keys read" if "keyblade" in m else
                                                            "no keyblade key: the start set", e["kb_owned"]))
    want("abilities", r"abilities: %s: sidecar keys read" % rd)
    want("chests", r"\[chestabil\] %s: chest abilities 0x%x " % (rd, e["chest_mask"]) if e["chest_mask"] else
         r"\[chestabil\] %s: chest abilities 0 " % rd)
    if opt["fmdbg"]:
        want("fmdbg", r"\[dbgmenu\] hot reload: Drive Forms ON")
    print("%s: %d of %d read lines as the preset%s" % ("PASS" if not fails else "FAIL", n - len(fails), n,
                                                      "" if not fails else " (missing: %s)" % " ".join(fails)))
    return 0 if not fails else 1


def load_run_game(root):
    p = Path(root) / "tools" / "run_game.py"
    spec = importlib.util.spec_from_file_location("run_game", p)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("cmd", choices=["show", "write", "run", "check"])
    ap.add_argument("--preset", choices=sorted(PRESETS), default="lv1")
    ap.add_argument("--set", action="append", default=[], metavar="KEY=VALUE")
    ap.add_argument("--data", default=os.environ.get("SORA_PRESET_DATA", DATA_DEFAULT),
                    help="the KH2 bake folder (levels/ params/ keyblades/ abilities/); an install: <install>/sora-data")
    ap.add_argument("--profile", help="write: the profile COPY to write into")
    ap.add_argument("--slots", help="write: slot_NN,...; default every slot_NN of the profile's save")
    ap.add_argument("--undo", action="store_true", help="write: put the replaced sidecars back / remove ours")
    ap.add_argument("--root", default=str(TREE), help="run: the tree whose tools/run_game.py + build/ are used")
    ap.add_argument("log", nargs="?", help="check: the run log")
    argv = list(sys.argv[1:] if argv is None else argv)
    rest = argv[argv.index("--") + 1:] if "--" in argv else []     # run: everything after -- goes to run_game.py
    a = ap.parse_args(argv[:argv.index("--")] if "--" in argv else argv)
    t = Tables(a.data)
    m, opt = build(t, a.preset, a.set)
    if a.cmd == "show":
        print(sidecar_text(t, m, "slot_NN").strip())
        print("expect: %s; run env: %s" % (json.dumps(expect(t, m)), "SORA_TOTK_FMDBG=" + FMDBG_ON if opt["fmdbg"] else "none"))
        return 0
    if a.cmd == "check":
        if not a.log:
            ap.error("check wants the run log")
        return check(t, m, opt, a.log)
    if a.cmd == "write":
        if not a.profile:
            ap.error("write wants --profile <a profile COPY>")
        if refuse_path(a.profile):
            raise SystemExit("sidecar_preset: REFUSED: " + refuse_path(a.profile))
        slots = a.slots.split(",") if a.slots else profile_slots(a.profile)
        if a.undo:
            undo(a.profile, slots)
        else:
            write_sidecars(t, m, a.profile, slots)
        return 0
    # run: run_game.py with the sidecar written into its own profile copy
    rg = load_run_game(a.root)
    orig = rg.profile_copy

    def profile_copy(dest, save):
        orig(dest, save)
        write_sidecars(t, m, dest, profile_slots(dest), say=lambda s: print(s, flush=True))

    rg.profile_copy = profile_copy
    if opt["fmdbg"] and not any(x.startswith("SORA_TOTK_FMDBG=") for x in rest):
        rest = rest + ["--env", "SORA_TOTK_FMDBG=" + FMDBG_ON]
    print("sidecar_preset: run %s (preset %s%s) %s" % (Path(a.root, "tools", "run_game.py").as_posix(), a.preset,
                                                     "".join(" " + s for s in a.set), " ".join(rest)), flush=True)
    sys.argv = [str(Path(a.root) / "tools" / "run_game.py")] + rest
    return rg.main()


if __name__ == "__main__":
    sys.exit(main())
