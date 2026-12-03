"""Tears of the Keyblade (s322 updraft): TotK's updraft columns, read from the player's OWN TotK romfs at install time, for
Sora's KH2 glide (tools/sora/driver/sora_totk_updraft.h). Legend of Kairi's updrafts exactly (sw-a41 runtime/sora_updraft.h +
tools/sorabuild/levels/gen_updrafts.py, the s288 port: the columns are built on the player's PC from his own game, no game
data in the source). TotK lifts only its paraglider in them; Sora's glide is the mod's own, so it needs the columns itself.

  python updrafts.py --romfs <TotK install>/romfs --out <root>/sora-data/world/totk_updrafts.txt

What it reads (VERIFIED s322 on TotK 1.4.3's romfs, sb/s322/updraft/scan_ac.py): every Banc/MainField/** map unit
(*.bcett.byml.zs: the surface sections, Sky/, Cave/, ...: one coordinate frame, as shrines.py), every actor whose name starts
with AscendingCurrent (not AscendingCurrentControlActor: no column), and its WindSpeed (Pack/Actor/<name>.pack.zs,
GameParameter/AscendingCurrentParam/*.bgyml "WindSpeed"; AscendingCurrent_FlightTraining sets 15.0, the rest leave it out ->
TotK's default 30.0: VERIFIED in the 1.4.3 exe, the param's field parse main+0x1e549e4 names "WindSpeed" (main+0x2cda566) with
its default at main+0x2d0c438 = 30.0). Banc/LargeDungeon and Banc/SmallDungeon (temples, shrines: other frames or other
scenes) are skipped as LoK skips BotW's Divine Beasts / shrines (LoK: the main field only).
The column (TotK's AI/AscendingCurrent.root.ainb: QueryActorGetScale -> Actor2xScale = Width, HomePosition + OffsetBoxPos =
BoxPos, WindSpeed * a base axis of HomeRotation = the wind, ExecuteChemicalActivateWindBox; the same box as BotW's): a box of
size 2 * Scale along the actor's axes, standing on Translate (center = Translate + up * Scale.y), pushing along the actor's up
axis at WindSpeed. GUESS (node names only, the ainb's links not decoded): the base axis is Y, the box stands on Translate (as
BotW's), WindSpeed is in m/s (TotK's 30 / 15; BotW's WindSpeed 0.5 / 0.67 needed x 30 = u/s, TotK's are already that size).
Rotate [rx, ry, rz] radians, R = Rz * Ry * Rx (LoK gen_updrafts.rot_matrix, shrines.yaw_of's order).

Output = Legend of Kairi's file, read by the same parser (LoK updraft_parse): line 1 "updrafts v1 <count>", then one column per
line, 16 numbers (%.4f) separated by one space: pos x y z, R rows (9: world = R * local), half size x y z (= map Scale), push
m/s (WindSpeed). Rows sorted by (x, z). Exit code 0 = written; 1 = failed (nothing written).
Runs on the TotK build kit's python 3.14 and on the dev venv's 3.12 (shrines.py's romfs + BYML readers).
"""
import argparse
import math
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))   # (run as a script with -P: its sibling shrines.py)
import shrines  # noqa: E402

PREFIX = "Banc/MainField/"
SUFFIX = ".bcett.byml.zs"
NAME = "AscendingCurrent"
SKIP = ("AscendingCurrentControlActor",)
WIND_DEFAULT = 30.0   # TotK 1.4.3 AscendingCurrentParam.WindSpeed default (main+0x2d0c438, read by main+0x1e549e4)
MIN_ROWS = 40         # fewer = a wrong romfs (TotK 1.4.3: 125 MainField columns, s322 updraft2; 126 before the Weak locator left)
MAX_ROWS = 1024       # LoK UPDRAFT_MAX


def rot_matrix(r):
    """rows of R (world = R * local); r = [rx, ry, rz] radians, R = Rz * Ry * Rx (LoK gen_updrafts.rot_matrix)"""
    cx, sx, cy, sy, cz, sz = math.cos(r[0]), math.sin(r[0]), math.cos(r[1]), math.sin(r[1]), math.cos(r[2]), math.sin(r[2])
    return [[cz * cy, cz * sy * sx - sz * cx, cz * sy * cx + sz * sx],
            [sz * cy, sz * sy * sx + cz * cx, sz * sy * cx - cz * sx],
            [-sy, cy * sx, cy * cx]]


def vec3(v, default):
    if v is None:
        return [default] * 3
    if isinstance(v, (int, float)):
        return [float(v)] * 3
    v = [float(x) for x in list(v)[:3]]
    return v + [default] * (3 - len(v))


def wind_speed(rom, name, cache):
    """the actor's AscendingCurrentParam WindSpeed (its pack), else TotK's default"""
    if name in cache:
        return cache[name]
    sp = None
    path = "Pack/Actor/%s.pack.zs" % name
    if path in rom.files:
        data = rom.get(path)
        for m, (lo, hi) in shrines.sarc(data).items():
            if m.startswith("GameParameter/AscendingCurrentParam/") and m.endswith(".bgyml"):
                root = shrines.Byml(data[lo:hi]).root if data[lo:lo + 2] == b"YB" else None
                if isinstance(root, dict) and isinstance(root.get("WindSpeed"), (int, float)):
                    sp = float(root["WindSpeed"])
    cache[name] = sp if sp is not None and math.isfinite(sp) else WIND_DEFAULT
    return cache[name]


def is_column(rom, name, cache):
    """(s322 updraft2) the actor runs TotK's column AI (its pack holds AI/AscendingCurrent.root.ainb, the
    ExecuteChemicalActivateWindBox tree). AscendingCurrent_LargeDungeonWind_Weak is an EffectLocater (only the look, no
    AI, no wind box: Pack/Actor/AscendingCurrent_LargeDungeonWind_Weak.pack.zs, VERIFIED s322 updraft2) = no column."""
    if name in cache:
        return cache[name]
    path = "Pack/Actor/%s.pack.zs" % name
    ok = True   # (no pack at all: kept, as round 1; every placed one has a pack in TotK 1.4.3)
    if path in rom.files:
        ok = any(m.startswith("AI/") and m.endswith("AscendingCurrent.root.ainb") for m in shrines.sarc(rom.get(path)))
    cache[name] = ok
    return ok


def find(romfs, log=print):
    """-> sorted list of (pos[3], R rows[3][3], half[3], push) for every MainField updraft column"""
    rom = shrines.Romfs(romfs)
    try:
        units = sorted(p for p in rom.files if p.startswith(PREFIX) and p.endswith(SUFFIX))
        rows, seen, cache, nunit, skipped, colc, notcol = [], set(), {}, 0, 0, {}, set()
        tag = NAME.encode()
        for p in units:
            raw = rom.get(p)
            if tag not in raw:
                continue
            nunit += 1
            root = shrines.Byml(raw).root
            for a in (root.get("Actors") or []) if isinstance(root, dict) else []:
                n = a.get("Gyaml") if isinstance(a, dict) else None
                if not isinstance(n, str) or not n.startswith(NAME) or n in SKIP:
                    continue
                if not is_column(rom, n, colc):
                    notcol.add(n)
                    continue
                t = a.get("Translate")
                if not t or len(t) < 3:
                    skipped += 1
                    continue
                t = vec3(t, 0.0)
                r = a.get("Rotate")
                r = [0.0, float(r), 0.0] if isinstance(r, (int, float)) else vec3(r, 0.0)
                s = vec3(a.get("Scale"), 1.0)
                vals = t + r + s
                if not all(math.isfinite(x) for x in vals) or min(s) < 0:
                    skipped += 1
                    continue
                key = (n, round(t[0], 2), round(t[1], 2), round(t[2], 2))
                if key in seen:
                    continue
                seen.add(key)
                rows.append((t, rot_matrix(r), s, wind_speed(rom, n, cache)))
    finally:
        rom.close()
    rows.sort(key=lambda x: (x[0][0], x[0][2]))
    log("[updrafts] %d map units with a column read, %d columns, %d skipped (no / bad place); not columns (no column AI): %s; "
        "WindSpeed by actor: %s" % (nunit, len(rows), skipped, ", ".join(sorted(notcol)) or "none",
                                     ", ".join("%s %g" % kv for kv in sorted(cache.items()))))
    return rows


def write(out, rows):
    tmp = out + ".tmp"
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    lines = ["updrafts v1 %d" % len(rows)]
    for t, R, s, sp in rows:
        lines.append(" ".join("%.4f" % v for v in t + [x for row in R for x in row] + s + [sp]))
    with open(tmp, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    os.replace(tmp, out)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--romfs", required=True, help="the TotK install's romfs folder (romfs.bin + index.json), only read")
    ap.add_argument("--out", required=True)
    ap.add_argument("--min", type=int, default=MIN_ROWS, help="fail below this many columns (a wrong romfs)")
    a = ap.parse_args(argv)
    t0 = time.time()
    try:
        rows = find(a.romfs, lambda s: print(s, flush=True))
    except Exception as e:
        print("[updrafts] FAILED reading %s: %s" % (a.romfs, e), flush=True)
        return 1
    if not a.min <= len(rows) <= MAX_ROWS:
        print("[updrafts] FAILED: %d columns found (want %d..%d)" % (len(rows), a.min, MAX_ROWS), flush=True)
        return 1
    write(a.out, rows)
    print("[updrafts] %d updraft columns -> %s in %.1f s" % (len(rows), a.out, time.time() - t0), flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
