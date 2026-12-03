"""Tears of the Keyblade (s320 items): KH2's item names for the Items page, baked from the player's OWN KINGDOM HEARTS II
FINAL MIX files.

  python items_bake.py --kh2 <KH2 extract root> --out <sora-data/items/kh2_items.json>

Tears ships no KH2 names: the driver (tools/sora/driver/sora_totk_items.h) shows a cooked dish as the KH2 item this file
names (Legend of Kairi's runtime/sora_items.h KI table had the names compiled in; Tears reads them from here, and without
the file the rows keep LoK's "Dish A-01" names). The item ids are KH2's own (03system.bin 'item' table: 0x1 Potion ..
0x7 Megalixir are consumables, type 0; 0x112 / 0x113 the Drive Recoveries, type 1); each row's name is read from the
player's msg/us/sys.bar through the item row's name message (the same reader as kb_bake.py). The percents / thresholds
that pick an item are Legend of Kairi's own GUESS rules and stay in the driver.
The output has no paths and no time: the same KH2 gives the same bytes.
Checks (exit 1, nothing written): an id missing from the item table, a type that is not the one above, a name missing.
"""
import argparse
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import kb_bake  # noqa: E402  (kh2_tables: 03system.bin item rows + sys.bar text, Legend of Kairi's reader)

# the driver's keys (sora_totk_items.h KI_*) -> KH2 item id, item type (03system.bin item row +2)
ROWS = [("potion", 0x1, 0), ("hipotion", 0x2, 0), ("megapotion", 0x5, 0), ("ether", 0x3, 0), ("megaether", 0x6, 0),
        ("elixir", 0x4, 0), ("megalixir", 0x7, 0), ("drive", 0x112, 1), ("hidrive", 0x113, 1)]


def bake(kh2):
    items, _stats, _model, text = kb_bake.kh2_tables(kh2)
    by_id = {it[0]: it for it in items}
    rows = []
    for key, iid, typ in ROWS:
        it = by_id.get(iid)
        if not it:
            kb_bake.die("item 0x%x (%s) is not in 03system.bin's item table" % (iid, key))
        if it[1] != typ:
            kb_bake.die("item 0x%x (%s) has type %d, expected %d" % (iid, key, it[1], typ))
        name = text(it[4])
        if not name or "{" in name:
            kb_bake.die("item 0x%x (%s): name (msg %d) not readable: %r" % (iid, key, it[4], name))
        rows.append({"key": key, "id": iid, "name": name})
    return {"_meta": {"what": "KH2 item names for Tears of the Keyblade's Items page, from the player's own KH2 FM files",
                      "tool": "tools/sora/kh2bake/items_bake.py", "rows": len(rows), "v": 1},
            "items": rows}


def write(doc, out):
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    lines = ['{"_meta": %s,' % json.dumps(doc["_meta"], sort_keys=True), ' "items": [']
    for i, r in enumerate(doc["items"]):
        lines.append("  %s%s" % (json.dumps(r, ensure_ascii=True), "," if i + 1 < len(doc["items"]) else ""))
    lines.append(" ]}")
    with open(out + ".tmp", "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    os.replace(out + ".tmp", out)


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--kh2", required=True, help="KH2 extract root (kh2_first..kh2_sixth/original)")
    ap.add_argument("--out", required=True)
    a = ap.parse_args(argv)
    doc = bake(a.kh2)
    write(doc, a.out)
    for r in doc["items"]:
        print("[items_bake] %-10s 0x%03x %s" % (r["key"], r["id"], r["name"]))
    print("[items_bake] %d items -> %s" % (len(doc["items"]), a.out))
    return 0


if __name__ == "__main__":
    sys.exit(main())
