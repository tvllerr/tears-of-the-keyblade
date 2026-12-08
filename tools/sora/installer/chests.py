"""Tears of the Keyblade (s320 chestabil): TotK's treasure chests, read from the player's OWN TotK romfs at install time, so
chests can teach Sora KH2 abilities as Legend of Kairi's do (LoK runtime/sora_chestabil.h counts BotW's *_TBox_* flags;
Tears: tools/sora/driver/sora_totk_chestabil.h). No game data ships (upstream AGENTS.md: game content never in git or a
release): the chest list is made on the player's PC from their files, like the shrine doors (shrines.py).

  python chests.py --romfs <TotK install>/romfs --out <root>/sora-data/world/totk_chests.txt

What it reads (s320 recon R7, D:/SoraBotW/recon/s320/S320_HELPER_RECON2.md): every Banc/** map unit (*.bcett.byml.zs), every
actor whose Gyaml starts with "TBox_" (a treasure chest). A field chest's instance Hash (u64) is its key in GameDataList's
Bool64bitKey table (1406 of 1406 on TotK 1.4.3: MainField 651, MinusField 300, Cave 211, Sky 147, LargeDungeon 97); the
game sets it once that chest is opened (GUESS: 1 = opened), read in game through the exe's sora_totk_gdt_b64. The 166 shrine
chests (Banc/SmallDungeon) are NOT in Bool64bitKey (R7). (s324 chests2, gapaudit K1) They are GameData Bools
"IsTreasureBoxOpen.<decimal Hash>" (members of the Struct IsTreasureBoxOpen, VERIFIED 166 of 166 in GameDataList): since s324
they are written too, with area "SmallDungeon"; the driver counts them only with TOTK_SORA_CHESTSHRINE=1 (an older driver
finds no Bool64bitKey for them: they never count there).

Output: a text file (ASCII, LF): two '#' lines, then one chest per line, tab-separated:  hash (16 hex digits)  area
area = MainField | Sky | Cave | MinusField | LargeDungeon | ... (the Banc folder; MainField's Sky / Cave sub-folders apart).
Exit code 0 = written (prints "[chests] <n> chests -> <out>"); 1 = failed (nothing written).
Runs on the TotK build kit's python 3.14 and on the dev venv's 3.12 (shrines.py's romfs + BYML readers).
"""
import argparse
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))   # (run as a script with -P: its sibling shrines.py)
import shrines  # noqa: E402

MAGIC = "TKCH 1"
MIN_CHESTS = 1000      # fewer = a wrong romfs (TotK 1.4.3 has 1406 field chests + 166 shrine chests)
PREFIX = "Banc/"
SUFFIX = ".bcett.byml.zs"
SHRINES = "Banc/SmallDungeon/"   # (s324) the shrine chests: their own area, read through IsTreasureBoxOpen (see above)


def area_of(path):
    parts = path[len(PREFIX):].split("/")
    if parts[0] == "MainField" and len(parts) > 2 and parts[1] in ("Sky", "Cave"):
        return parts[1]
    return parts[0]


def find(romfs, log=print):
    """-> sorted list of (hash, area) of every chest (the shrine ones as area "SmallDungeon" since s324), each hash once"""
    rom = shrines.Romfs(romfs)
    try:
        units = sorted(p for p in rom.files if p.startswith(PREFIX) and p.endswith(SUFFIX))
        chests, seen, shrine = {}, 0, 0
        for p in units:
            raw = rom.get(p)
            if b"TBox_" not in raw:
                continue
            seen += 1
            for a in shrines.Byml(raw).root.get("Actors") or []:
                if not isinstance(a, dict) or not str(a.get("Gyaml", "")).startswith("TBox_"):
                    continue
                h = a.get("Hash")
                if not isinstance(h, int) or h <= 0 or h >= 1 << 64:
                    log("[chests] a chest without an instance Hash in %s: skipped" % p)
                    continue
                if h not in chests and p.startswith(SHRINES):
                    shrine += 1
                chests.setdefault(h, area_of(p))
    finally:
        rom.close()
    log("[chests] %d map units read, %d with a chest; %d of the chests are shrine chests (SmallDungeon)" % (len(units), seen, shrine))
    return sorted(chests.items())


def write(out, chests):
    tmp = out + ".tmp"
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with open(tmp, "w", encoding="ascii", newline="\n") as f:
        f.write("# %s: Tears of the Keyblade's chest list, read on this PC from your own TotK files by chests.py.\n" % MAGIC)
        f.write("# hash\tarea (%d chests)\n" % len(chests))
        for h, a in chests:
            f.write("%016x\t%s\n" % (h, a))
    os.replace(tmp, out)


def areas(chests):
    k = {}
    for _h, a in chests:
        k[a] = k.get(a, 0) + 1
    return ", ".join("%s %d" % kv for kv in sorted(k.items()))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--romfs", required=True, help="the TotK install's romfs folder (romfs.bin + index.json), only read")
    ap.add_argument("--out", required=True)
    ap.add_argument("--min", type=int, default=MIN_CHESTS, help="fail below this many chests (a wrong romfs)")
    a = ap.parse_args(argv)
    t0 = time.time()
    try:
        chests = find(a.romfs, lambda s: print(s, flush=True))
    except Exception as e:
        print("[chests] FAILED reading %s: %s" % (a.romfs, e), flush=True)
        return 1
    if len(chests) < a.min:
        print("[chests] FAILED: only %d chests found (want >= %d)" % (len(chests), a.min), flush=True)
        return 1
    write(a.out, chests)
    print("[chests] %d chests (%s) -> %s in %.1f s" % (len(chests), areas(chests), a.out, time.time() - t0), flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
