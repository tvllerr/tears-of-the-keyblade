"""s320 bake2 dev checker: params/*.json (a params_bake.py output) vs the numbers Legend of Kairi COMPILES (sw-a41 runtime/*.h).
  python tools/sora/kh2bake/dev/cmp_lok.py <sora-data>/params [--lok D:/SoraBotW/src/sw-a41/runtime]
Prints one line per check (PASS n / FAIL + the differences) and exits 1 on any FAIL. Read only."""
import argparse, json, os, re, sys

ap = argparse.ArgumentParser()
ap.add_argument("params")
ap.add_argument("--lok", default="D:/SoraBotW/src/sw-a41/runtime")
a = ap.parse_args()
KB = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, KB)
import params_bake as pb  # noqa: E402  (dev/cmp_lok.py: dev only, mkzip KH2BAKE_DEV keeps dev/ out of the release)

J = lambda n: json.load(open(os.path.join(a.params, n + ".json"), encoding="utf-8"))
L = lambda n: open(os.path.join(a.lok, n), encoding="utf-8", errors="replace").read()
fails = 0


def check(name, diffs, n):
    global fails
    if diffs:
        fails += 1
        print("FAIL %-28s %d of %d differ: %s" % (name, len(diffs), n, "; ".join(map(str, diffs[:8]))))
    else:
        print("PASS %-28s %d values" % (name, n))


def close(x, y):
    return abs(float(x) - float(y)) <= 1e-5 * max(1.0, abs(float(y)))


def block(text, start):
    """the {...}; initializer that follows the first match of start"""
    i = text.index(start)
    j = text.index("{", i + len(start) - 1)
    depth = 0
    for k in range(j, len(text)):
        depth += text[k] == "{"
        depth -= text[k] == "}"
        if depth == 0:
            return re.sub(r"//[^\n]*", "", text[j + 1:k])
    raise ValueError(start)


def tuples(s):
    return [[t.strip() for t in b.split(",") if t.strip()] for b in re.findall(r"\{([^{}]*)\}", s)]


def nums(row):
    return [pb.num(t) for t in row]


atk = J("atkp")
AC = {c: i for i, c in enumerate(atk["cols"])}
ATK = {}
for r in atk["rows"]:
    ATK.setdefault((r[AC["Id"]], r[AC["SubId"]]), r)
ATK_BY_ID = {}
for r in atk["rows"]:
    ATK_BY_ID.setdefault(r[AC["Id"]], []).append(r)
cmd = J("cmd")
CC = {c: i for i, c in enumerate(cmd["cols"])}
CMD = {r[CC["Id"]]: r for r in cmd["rows"]}
sstm = J("sstm")["sstm"]
fmab = J("fmab")
FB = {c: i for i, c in enumerate(fmab["cols"])}
fmlv = J("fmlv")["rows"]

# ---- 1. bodies: LoK's compiled generated headers vs body_*.json
for body, hdr in (("sora", "sora_params.h"), ("valor", "sora_params_valor.h"), ("wisdom", "sora_params_wisdom.h"),
                  ("limit", "sora_params_limit.h"), ("master", "sora_params_master.h"), ("final", "sora_params_final.h"),
                  ("anti", "sora_params_anti.h"), ("mickey", "sora_params_mickey.h")):
    d, _t, arr = pb.parse_header(L(hdr), hdr)
    b = J("body_" + body)
    pre = [k for k in arr if k.endswith("_ptya")][0][:-5].upper() + "_"
    diffs, n = [], 0
    for k, v in d.items():
        kk = k[len(pre):] if k.startswith(pre) else k
        n += 1
        if kk not in b["defines"] or not close(b["defines"][kk], v):
            diffs.append((k, v, b["defines"].get(kk)))
    for key in ("ptya", "turn_lock"):
        rows = [r for k, (t, r) in arr.items() if k.endswith("_" + key)][0]
        n += sum(len(r) for r in rows)
        if len(rows) != len(b[key]["rows"]):
            diffs.append((key, "rows", len(rows), len(b[key]["rows"])))
            continue
        for i, (x, y) in enumerate(zip(rows, b[key]["rows"])):
            if len(x) != len(y) or not all(close(p, q) for p, q in zip(x, y)):
                diffs.append((key, i, x, y))
    extra = sorted(set(b["defines"]) - {k[len(pre):] if k.startswith(pre) else k for k in d})
    check("body_%s vs %s" % (body, hdr), diffs, n)
    if extra:
        print("     (body_%s has defines LoK's header lacks: %s)" % (body, extra))

# ---- 2. sstm constants LoK types in
CONSTS = [("sora_drive.h", "DG_DRIVE_ENEMY", "DriveEnemy"), ("sora_drive.h", "DG_MP_DRIVE_RATE", "MpDriveRate"),
          ("sora_form.h", "FM_DRIVE_TIME", "DriveTime"), ("sora_form.h", "FM_RELAX", "DriveTimeRelax"),
          ("sora_airhold.h", "AH_BLOW_BRAKE", "BlowBrakeXZ"), ("sora_airhold.h", "AH_BLOW_UP", "BlowUp"),
          ("sora_airhold.h", "AH_BLOW_SPEED", "BlowSpeed"), ("sora_party.h", "KD_UP", "BlowUp"),
          ("sora_party.h", "KD_SPEED", "BlowSpeed"), ("sora_party.h", "KD_BRAKE_XZ", "BlowBrakeXZ"),
          ("sora_party.h", "KD_MIN_XZ", "BlowMinXZ"), ("sora_party.h", "KD_BRAKE_UP", "BlowBrakeUp"),
          ("sora_party.h", "KD_FALL_MAX", "FallMax")]
diffs = []
for f, name, field in CONSTS:
    m = re.search(r"#define\s+%s\s+(\S+)" % name, L(f))
    if not m or not close(pb.num(m.group(1)), sstm[field]):
        diffs.append((name, m and m.group(1), field, sstm[field]))
check("sstm constants", diffs, len(CONSTS))

# ---- 3. DG_DRAIN (sora_drive.h) vs atkp DriveDrain (SubId 0; Fire Lv2 / Lv3 pseudo keys = their SubId rows)
FIRE = {50200: (502, 512, 0), 50201: (502, 513, 0), 50202: (502, 515, 0), 50210: (502, 1024, 0), 50211: (502, 1024, 1),
        50212: (502, 1028, 0)}
rows = tuples(block(L("sora_drive.h"), "DG_DRAIN[] = {"))
diffs = []
for r in rows:
    k, dr = int(r[0]), int(r[1])
    if k in FIRE:
        i, sub, nth = FIRE[k]
        got = [x for x in ATK_BY_ID.get(i, []) if x[AC["SubId"]] == sub]
        got = got[nth][AC["DriveDrain"]] if len(got) > nth else None
    else:
        got = ATK.get((k, 0), [None] * 48)[AC["DriveDrain"]]
    if got != dr:
        diffs.append((k, dr, got))
check("DG_DRAIN vs atkp DriveDrain", diffs, len(rows))

# ---- 4. AH_ATKP (sora_airhold.h) vs atkp EnemyReaction / KnockbackStrength1 / 2 (SubId 0)
rows = tuples(block(L("sora_airhold.h"), "AH_ATKP[] = {"))
diffs = []
for r in rows:
    k, re_, k1, k2 = nums(r)
    x = ATK.get((k, 0))
    if not x or [x[AC["EnemyReaction"]], x[AC["KnockbackStrength1"]], x[AC["KnockbackStrength2"]]] != [re_, k1, k2]:
        diffs.append((k, (re_, k1, k2), x and (x[AC["EnemyReaction"]], x[AC["KnockbackStrength1"]], x[AC["KnockbackStrength2"]])))
check("AH_ATKP vs atkp", diffs, len(rows))

# ---- 5. Master body windows (atkp, power, interval)
rows = tuples(block(L("sora_master.h"), "MaBodyWin MA_BODY") if "MaBodyWin MA_BODY" in L("sora_master.h") else
              block(L("sora_master.h"), "static const MaBodyWin"))
diffs = []
for r in rows:
    _s, _a, _b, k, pw, iv, _kind = nums(r)
    x = ATK.get((k, 0))
    if not x or (x[AC["Power"]], x[AC["Interval"]]) != (pw, iv):
        diffs.append((k, (pw, iv), x and (x[AC["Power"]], x[AC["Interval"]])))
check("Master body windows vs atkp", diffs, len(rows))

# ---- 6. Mickey's drains + Pearl MP
txt = L("sora_mickey.h")
rows = tuples(block(txt, "T[] = {"))
diffs = [(int(r[0]), int(r[1]), ATK.get((int(r[0]), 0), [None] * 48)[AC["DriveDrain"]]) for r in rows
         if ATK.get((int(r[0]), 0), [None] * 48)[AC["DriveDrain"]] != int(r[1])]
pearl = int(re.search(r"#define MK_PEARL_MP (\d+)", txt).group(1))
if CMD[452][CC["Cost"]] != pearl:
    diffs.append(("MK_PEARL_MP", pearl, CMD[452][CC["Cost"]]))
check("Mickey drains + Pearl cost", diffs, len(rows) + 1)

# ---- 7. command costs: Drive Forms (sora_form.h FM_FORMS cost) + Limit commands (sora_limit.h LM_CMDS)
FORM_CMD = {"Valor": 6, "Wisdom": 7, "Limit": 0x2A1, "Master": 0xB, "Final": 0xC, "Anti": 0xD}
diffs, n = [], 0
for m in re.finditer(r'\{"(\w+)", FM_DIR "[\w.]+", FM_DIR "[\w.]+", FM_DIR "[\w.]+", (\d+),', L("sora_form.h")):
    if m.group(1) in FORM_CMD:
        n += 1
        if CMD[FORM_CMD[m.group(1)]][CC["Cost"]] != int(m.group(2)):
            diffs.append((m.group(1), int(m.group(2)), CMD[FORM_CMD[m.group(1)]][CC["Cost"]]))
for m in re.finditer(r'\{"([^"]+)", (\d+), (\d+), (\d+), (\d+), \{', L("sora_limit.h")):
    n += 1
    if CMD[int(m.group(2))][CC["Cost"]] != int(m.group(3)):
        diffs.append((m.group(1), int(m.group(3)), CMD[int(m.group(2))][CC["Cost"]]))
check("form + Limit command costs", diffs, n)

# ---- 8. fmab: Valor High Jump, Master Aerial Dodge
diffs = []
vj = nums(re.search(r"VL_HIGH_JUMP\[4\] = \{([^}]*)\}", L("sora_valor_lv.h")).group(1).split(","))
for i, v in enumerate(vj):
    if not close(fmab["rows"][i][FB["HighJumpHeight"]], v):
        diffs.append(("high jump", i, v, fmab["rows"][i][FB["HighJumpHeight"]]))
md = tuples(block(L("sora_master_lv.h"), "ML_DODGE[5] = {"))
for i, (h, s) in enumerate(nums(r) for r in md):
    if not close(fmab["rows"][i][FB["AirDodgeHeight"]], h) or not close(fmab["rows"][i][FB["AirDodgeSpeed"]], s):
        diffs.append(("dodge", i, (h, s)))
check("fmab High Jump + Aerial Dodge", diffs, len(vj) + 2 * len(md))

# ---- 9. fmlv: EXP totals + growth bytes per form, Anti chance
diffs, n = [], 0
for f, form, exp_name, grow_name in (("sora_valor_lv.h", 1, "VL_EXP_AT", "VL_GROWTH"), ("sora_wisdom_lv.h", 2, "WL_EXP_AT", None),
                                     ("sora_limit_lv.h", 3, "LL_EXP_AT", None), ("sora_master_lv.h", 4, "ML_EXP_AT", "ML_GROWTH"),
                                     ("sora_final_lv.h", 5, "FL_EXP_AT", "FL_GROWTH"), ("sora_sumlv.h", 0, "SU_EXP_AT", None)):
    t = L(f)
    rows = [r for r in fmlv if r[0] == form]
    tot, acc = [0], 0
    for r in rows[:-1]:
        acc += r[4]
        tot.append(acc)
    lok = nums(re.search(r"%s\[\w+\] = \{([^}]*)\}" % exp_name, t).group(1).split(","))
    n += len(lok)
    if lok != tot:
        diffs.append((exp_name, lok, tot))
    if grow_name:
        g = nums(re.search(r"%s\[\w+\] = \{([^}]*)\}" % grow_name, t).group(1).split(","))
        n += len(g)
        if g != [r[2] for r in rows]:
            diffs.append((grow_name, g, [r[2] for r in rows]))
anti = tuples(block(L("sora_anti.h"), "ANTI_CHANCE[] = {"))
n += 2 * len(anti)
if [nums(r) for r in anti] != [[r[2], r[4]] for r in fmlv if r[0] == 6]:
    diffs.append(("ANTI_CHANCE", anti))
check("fmlv EXP / growth / Anti", diffs, n)

# ---- 10. summons: cast / Limit command costs + times (sora_summon_tbl.h + sora_summon.h text: cast cost 3, limit 250 / 300)
diffs, n = [], 0
for m in re.finditer(r"\.cast_cmd = (\d+), \.limit_cmd = (\d+)", L("sora_summon_tbl.h")):
    c, l = int(m.group(1)), int(m.group(2))
    n += 2
    if c not in CMD or CMD[c][CC["Cost"]] != 3:
        diffs.append(("cast", c, CMD.get(c, [None] * 30)[CC["Cost"]]))
    if l not in CMD:
        diffs.append(("limit cmd missing", l))
print("     (summon Limit commands: %s)" % ", ".join("%d cost %d time %d" % (l, CMD[l][CC["Cost"]], CMD[l][CC["Time"]])
                                                    for l in (529, 519, 542, 468) if l in CMD))
check("summon cast costs", diffs, n)

# ---- 11. summon hit windows' atkp reaction rows (SmHitW / SmAtk .atkp .react .kb1 .kb2)
diffs, n = [], 0
for m in re.finditer(r"\.atkp = (\d+), \.react = (-?\d+), \.kb1 = (-?\d+), \.kb2 = (-?\d+)", L("sora_summon_tbl.h")):
    k, r_, k1, k2 = map(int, m.groups())
    x = ATK.get((k, 0))
    n += 1
    if not x or (x[AC["EnemyReaction"]], x[AC["KnockbackStrength1"]], x[AC["KnockbackStrength2"]]) != (r_, k1, k2):
        diffs.append((k, (r_, k1, k2), x and (x[AC["EnemyReaction"]], x[AC["KnockbackStrength1"]], x[AC["KnockbackStrength2"]])))
check("summon atkp reactions", diffs, n)

# ---- 12. summon cues vs LoK's compiled cue headers
cues = J("summon_cues")
diffs, n = [], 0
known = {}
for nm, hdr in (("chicken", "sora_summon_fx.h"), ("stitch", "sora_summon_fx_st.h")):
    known, _t, arr = pb.parse_header(L(hdr), hdr, known)
    rows = [v for v in arr.values() if v[0] == "SmCue"][0][1]
    mine = [[r[0], r[1], r[2], r[3], r[4], r[6], r[7]] for r in rows]
    n += len(mine)
    if mine != cues["sets"][nm]:
        diffs.append((nm, len(mine), len(cues["sets"][nm])))
check("summon cues", diffs, n)

# ---- 13. party: prty walk / run / turn / MpChargeTime + weapon Str / Mag (03system stat rows) + plrp MP
prty = J("prty")
PR = {m: r for m, r in prty["moveset"]}
PC = {c: i for i, c in enumerate(prty["cols"])}
item = J("item")
IC = {c: i for i, c in enumerate(item["stat_cols"])}
stats = {r[IC["Id"]]: r for r in item["stats"]}
diffs, n = [], 0
MOVESET = {"donald": 17, "goofy": 20, "riku": 35, "auron": 24, "mulan": 25, "aladdin": 23, "sparrow": 36}
t = L("sora_party.h")
for who, mv in MOVESET.items():
    m = re.search(r'\{"%s", -?\d+, \{[^}]*\}, \{[^}]*\}, ([-\d.f]+), ([-\d.f]+), ([-\d.f]+)f?,' % who, t)
    if not m:
        diffs.append((who, "row not found"))
        continue
    walk, run, turn = (pb.num(x) for x in m.groups())
    r = prty["rows"][PR[mv]]
    n += 3
    for nm, v in (("WalkSpeed", walk), ("RunSpeed", run), ("TurnSpeed", turn)):
        if not close(r[PC[nm]], v):
            diffs.append((who, nm, v, r[PC[nm]]))
check("party prty walk / run / turn", diffs, n)

print("%s: %d check(s) failed" % ("FAIL" if fails else "PASS", fails))
sys.exit(1 if fails else 0)
