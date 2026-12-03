"""Tears of the Keyblade (s320 menuc): Sora's abilities, baked from the player's OWN KINGDOM HEARTS II FINAL MIX files.

  python abil_bake.py --kh2 <KH2 extract root> --levels <sora-data/levels/kh2_sora_levels.json> --out <sora-data/abilities/kh2_abilities.json>

Tears ships no KH2 numbers or names: the driver (tools/sora/driver/sora_totk_abil.h) reads every ability row from this file
at start, so Legend of Kairi's compiled table (its runtime/sora_abil.h AB_TAB / AB_STORY and sora_camp_abil.h REC, hand-typed in
its s82 / s91 / s110 / s293 from dumps of these same KH2 tables) is not compiled into Tears (Legend of Kairi's sora_abil.h with
SORA_AB_RUNTIME).

Rows = the abilities of the KH2 menu's text list (camp_text.txt, the sorabuild copy: ours, it names KH2 message ids only):
row r < 25 = key 100 + 2 r, row r >= 25 = key 500 + 2 (r - 25), in key order, as long as the keys go on (row = the saved
mask bit = the text key, Legend of Kairi's AB_TAB order). Each row's ability is the ONE KH2 item record of type 0x13 (ability)
whose name message is that key's message; everything else is read from KH2:
  03system.bin  BAR entry 'item' (u32 ver, u32 n, 24-byte rows: id u16 +0, type u8 +2 (0x13 = ability), the ability's
                stat id u16 +4 (the ptya Ability field), u16 +6 = kind (low byte: 0 Support, 1 / 2 Action, 3 Growth) |
                AP (high byte), name msg id u16 +8); rec = the record's index (the KH2 menu's order)
  msg/us/sys.bar  the ability's name (Legend of Kairi's hud/text/kh2_levels.py msgs / kh2_text, the sorabuild copy)
  kh2_sora_levels.json (this bake's own levels step, from 00battle.bin):
                lvup   = the level each Dream Weapon column (sword / shield / staff) teaches the row (0 = never)
                story  = for a row no level teaches (Action abilities come from KH2's story events): its bons (Get Bonus) reward
                         r -> story_lv(r) (Legend of Kairi s91's levels, GUESS: Tears has no KH2 story), else a
                         new-game start item (sora_base row 4, as Legend of Kairi s91) -> LV 1, else 0 (never: the Drive Form autos)
OURS (not KH2): the Dodge Roll row (key 550, Legend of Kairi s110 / s293: KH2's Limit Form growth) is learned at LV 1, as
Legend of Kairi's AB_STORY has it (GUESS).
kb_abilities = the Keyblade abilities the Equipment page names (keys 610..617, Legend of Kairi s120 eqlook), the same way.
The output has no paths and no time: the same KH2 gives the same bytes (pinned in expect.json).
Checks (exit 1, nothing written): a key with no ability record or with two, a name missing, two rows with one id, two
rows a level column teaches at one level, fewer than 26 rows, the levels json missing a table.
"""
import argparse
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "sorabuild", "hud", "text"))
import kh2_levels  # noqa: E402  (bar / msgs / kh2_text: Legend of Kairi's KH2 text reader, the sorabuild copy)
from kb_bake import read  # noqa: E402  (the same KH2 package order: later packages patch earlier ones)

ABILITY = 0x13
ROWS_A, KEY_A, KEY_B = 25, 100, 500     # row r < 25: key 100 + 2 r; r >= 25: key 500 + 2 (r - 25) (sora_camp_abil.h cp_ab_key_)
KB_KEYS = range(610, 618)               # Keyblade abilities the Equipment page names (sora_camp_equip.h cp_eq_ab_key)
OURS_LV1_KEYS = {550: "Dodge Roll (Legend of Kairi s110: learned at LV 1, GUESS)"}
COLS = ("sword", "shield", "staff")
START_ROW = 4                           # sora_base row 4 = base Sora's new-game start items (Legend of Kairi s91: Guard, Scan, Aerial Recovery)


def story_lv(reward):
    """(OURS, GUESS: Tears has no KH2 story) bons reward r -> the level Sora learns it: Legend of Kairi s91's compression of the
    reward order onto LV 2..49 (its AB_STORY levels, hand-placed around 2 + (r - 2) * 7 / 10); this integer rule gives all 19
    of them exactly"""
    return 2 + ((reward - 2) * 702 + 200) // 1000


def die(m):
    raise SystemExit("[abil_bake] " + m)


def camp_keys(path):
    keys = {}
    with open(path, encoding="utf-8") as f:
        for line in f:
            m = re.match(r"\s*(\d+)\s+id\s+0x([0-9a-fA-F]+)", line)
            if m:
                keys[int(m.group(1))] = int(m.group(2), 16)
    return keys


def kh2_items(kh2):
    system = read(kh2, "03system.bin")
    ioff, _ = kh2_levels.bar(system)["item"]
    _, n = struct.unpack_from("<II", system, ioff)
    recs = []
    for i in range(n):
        iid, typ, _f0, stat, kind_ap, name = struct.unpack_from("<HBBHHH", system, ioff + 8 + 24 * i)
        if typ == ABILITY:
            recs.append({"rec": i, "id": iid, "ptya": stat, "kind": kind_ap & 0xff, "ap": kind_ap >> 8, "msg": name & 0x7fff})
    m, mt = kh2_levels.msgs(read(kh2, "msg/us/sys.bar"))

    def text(mid):
        for key in (mid, mid & 0x7fff, mid | 0x8000):
            if key in mt:
                return kh2_levels.kh2_text(m, mt[key][0])
        return None
    return recs, text


def by_key(recs, text, keys, key):
    mid = keys.get(key)
    if mid is None:
        return None
    hit = [r for r in recs if r["msg"] == mid & 0x7fff]
    if len(hit) != 1:
        die("camp_text key %d (msg 0x%x): %d ability records name it (need exactly 1)" % (key, mid, len(hit)))
    r = dict(hit[0])
    name = text(r["msg"])
    if not name or "{" in name:
        die("key %d: ability %d's name (msg 0x%x) not readable: %r" % (key, r["id"], r["msg"], name))
    r["name"] = name
    return r


def bake(kh2, camp_text, levels_path):
    keys = camp_keys(camp_text)
    recs, text = kh2_items(kh2)
    with open(levels_path, encoding="utf-8") as f:
        lv = json.load(f)
    for t in ("sora_levels", "sora_bonus", "sora_base"):
        if not isinstance(lv.get(t), list) or not lv[t]:
            die("%s: no %s table" % (levels_path, t))
    rows = []
    while True:
        r_i = len(rows)
        key = KEY_A + 2 * r_i if r_i < ROWS_A else KEY_B + 2 * (r_i - ROWS_A)
        r = by_key(recs, text, keys, key)
        if r is None:
            break
        rows.append(dict(r, row=r_i, key=key))
    if len(rows) < ROWS_A + 1:
        die("%d rows (the text list needs keys 100.. and 500..)" % len(rows))
    if len(rows) > 64:
        die("%d rows: the masks are 64 bits" % len(rows))
    if len({r["id"] for r in rows}) != len(rows):
        die("two rows name one ability")
    rowof = {r["id"]: r for r in rows}
    for r in rows:
        r["lvup"] = [0, 0, 0]
    for L in lv["sora_levels"]:
        for c, col in enumerate(COLS):
            a = L.get(col) or 0
            if a in rowof:
                r = rowof[a]
                if not r["lvup"][c]:
                    r["lvup"][c] = int(L["level"])
    for c in range(3):
        seen = {}
        for r in rows:
            if r["lvup"][c]:
                if r["lvup"][c] in seen:
                    die("level %d (%s) teaches two rows" % (r["lvup"][c], COLS[c]))
                seen[r["lvup"][c]] = r["row"]
    # the story levels (rows no lvup column teaches), in learn order: LV 1 start items, ours, then the bons rewards
    story, start, bons = [], [], []
    for b in sorted(lv["sora_bonus"], key=lambda b: b["reward"]):
        for it in (b.get("item1") or 0, b.get("item2") or 0):
            r = rowof.get(it & 0x7fff)
            if r and not any(r["lvup"]) and r["row"] not in [x[0] for x in bons]:
                bons.append((r["row"], story_lv(int(b["reward"]))))
    if len(lv["sora_base"]) <= START_ROW:
        die("%s: no sora_base row %d (the new-game start items)" % (levels_path, START_ROW))
    for base in [lv["sora_base"][START_ROW]]:
        for it in base.get("start_items") or []:
            r = rowof.get(it & 0x7fff)
            if r and not any(r["lvup"]) and r["row"] not in [x[0] for x in bons] and r["row"] not in [x[0] for x in start]:
                start.append((r["row"], 1))
    ours = [(r["row"], 1) for r in rows if r["key"] in OURS_LV1_KEYS and not any(r["lvup"])]
    taken = set()
    for row, L in start + ours + sorted(bons, key=lambda x: x[1]):
        if row not in taken:
            taken.add(row)
            story.append([row, L])
    for r in rows:
        r["story"] = next((L for row, L in story if row == r["row"]), 0)
    kb = []
    for k in KB_KEYS:
        r = by_key(recs, text, keys, k)
        if r is None:
            die("camp_text key %d (a Keyblade ability) missing" % k)
        kb.append({"key": k, "id": r["id"], "name": r["name"]})
    out_rows = [{"row": r["row"], "key": r["key"], "id": r["id"], "name": r["name"], "ap": r["ap"], "kind": r["kind"],
                 "rec": r["rec"], "ptya": r["ptya"], "lvup": r["lvup"], "story": r["story"]} for r in rows]
    return {"_meta": {"what": "Sora's abilities for Tears of the Keyblade, from the player's own KH2 FM files",
                      "tool": "tools/sora/kh2bake/abil_bake.py", "rows": len(out_rows), "v": 1,
                      "ours": "story: bons reward r -> LV 2 + ((r - 2) * 702 + 200) // 1000 (GUESS); " + "; ".join(OURS_LV1_KEYS.values())},
            "abilities": out_rows, "learn_story": story, "kb_abilities": kb}


def write(doc, out):
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    lines = ['{"_meta": %s,' % json.dumps(doc["_meta"], sort_keys=True), ' "abilities": [']
    for i, r in enumerate(doc["abilities"]):
        lines.append("  %s%s" % (json.dumps(r, ensure_ascii=True), "," if i + 1 < len(doc["abilities"]) else ""))
    lines.append(" ],")
    lines.append(' "learn_story": %s,' % json.dumps(doc["learn_story"]))
    lines.append(' "kb_abilities": [')
    for i, r in enumerate(doc["kb_abilities"]):
        lines.append("  %s%s" % (json.dumps(r, ensure_ascii=True), "," if i + 1 < len(doc["kb_abilities"]) else ""))
    lines.append(" ]}")
    with open(out + ".tmp", "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    os.replace(out + ".tmp", out)


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--kh2", required=True, help="KH2 extract root (kh2_first..kh2_sixth/original)")
    ap.add_argument("--camp-text", default=os.path.join(HERE, "sorabuild", "ours", "hud", "camp_text.txt"))
    ap.add_argument("--levels", required=True, help="this bake's levels/kh2_sora_levels.json")
    ap.add_argument("--out", required=True)
    a = ap.parse_args(argv)
    doc = bake(a.kh2, a.camp_text, a.levels)
    write(doc, a.out)
    for r in doc["abilities"]:
        print("[abil_bake] row %2d id %3d %-20s AP %d kind %d rec %3d lvup %-12s story %d" % (
            r["row"], r["id"], r["name"], r["ap"], r["kind"], r["rec"], r["lvup"], r["story"]))
    print("[abil_bake] %d abilities, %d story rows, %d Keyblade abilities -> %s" % (
        len(doc["abilities"]), len(doc["learn_story"]), len(doc["kb_abilities"]), a.out))
    return 0


if __name__ == "__main__":
    sys.exit(main())
