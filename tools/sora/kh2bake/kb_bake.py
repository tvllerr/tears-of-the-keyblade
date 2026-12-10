"""Tears of the Keyblade (s320 menub): Sora's Keyblades, baked from the player's OWN KINGDOM HEARTS II FINAL MIX files.

  python kb_bake.py --kh2 <KH2 extract root> --alts <sorabuild/ours/kb/alt_main.txt> --out <sora-data/keyblades/kh2_keyblades.json>

Tears ships no KH2 numbers or names: the driver (tools/sora/driver/sora_totk_kb.h) reads every Keyblade row from this file
at start, so Legend of Kairi's compiled table (its runtime/sora_kb.h KB_TAB, hand-typed in its s89 from tools_s89/kb/kb_items.py
dumps of these same KH2 tables) is not compiled into Tears (Legend of Kairi's sora_kb.h with SORA_KB_RUNTIME).

Rows = the Keyblades Sora's model bake has (sorabuild's alt_main.txt: alt 1 = W_EX010, then "<alt>=W_EX010_<set>" and
"<alt>=ours:<file>.skkb"), in alt order: row = alt - 1 = the owned-mask bit = the itempic cell = the camp_text key (the same
order as Legend of Kairi's KB_TAB). For a KH2 model the row's item is the FIRST Sora weapon in KH2's item table whose model is
that file; everything else is read from KH2:
  03system.bin  BAR entry 'item' (u32 ver, u32 n, 24-byte rows: id u16 +0, type u8 +2 (2 = Sora's weapon), went index u8 +4,
                stat id u16 +6, name msg id u16 +8), the stat table right after it (u32 ver, u32 n, 16-byte rows: id u16,
                ability u16, Attack u8, Magic u8), BAR entry 'went' (u32 words; word 1 = the word where Sora's set starts,
                set[went index] = the 00objentry id of the weapon's model)
  00objentry.bin  u32 ver, u32 n, 96-byte rows: id u32 +0, model name char[32] +8
  msg/us/sys.bar  the item's name (Legend of Kairi's hud/text/kh2_levels.py msgs / kh2_text, the sorabuild copy, imported)
  obj/<model>.mdlx  BAR entry type 23 (the collision table): the type-6 attack spheres on bone 2 = the Keyblade's own reach
                (Legend of Kairi's tools/kbreach_gen.py rules, ours: group, cm along the blade (= -X), radius cm)
                + (s323 wall) "tip": the type-15 row on bone 2 = the blade's tip marker, cm (Legend of Kairi tools/kbspan_gen.py;
                our own Keyblades have none: no "tip", the ribbon keeps the baked length)
Our own Keyblades ("ours:" rows: modelled by us, not KH2 items) take their rows from OURS below (our ids, our names, our
GUESS stats, no ability) and the Kingdom Key's spheres (no KH2 model exists for them), as in Legend of Kairi.
(s324 bustertears) A "kh2cut:<obj>:<root bone>:<axes>:<scale>" row (Legend of Kairi s324 buster: a weapon CUT out of a KH2 body
model by the kit's sorabake at bake time, Cloud's Buster Sword = N_HB550_BTL bone 239) takes its row from CUTS below (Legend of
Kairi runtime/sora_kb.h KB_TAB row 0x7e05: our id, name, GUESS stats, no ability), its "tip" from `sorabake kbcutinfo <entry>`
on the player's KH2 (the mesh is only read by sorabake; bake(..., cutinfo=) runs it), and the Kingdom Key's spheres with
groups 1 / 2 stretched along its blade (cm x its tip / the Kingdom Key's tip; radii and the other groups as they are) =
Legend of Kairi tools/kbreach_gen.py table() for a kh2cut row; tip = round(kbcutinfo tip) = tools/kbspan_gen.py.
The output has no paths and no time: the same KH2 gives the same bytes (pinned in expect.json).
Checks (exit 1, nothing written): a model with no item, a stat row missing, a name missing, a model / its spheres missing,
fewer than 2 rows, Kingdom Key not row 0.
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

PKG_ORDER = ["kh2_first", "kh2_second", "kh2_third", "kh2_fourth", "kh2_fifth", "kh2_sixth"]
SORA_WEAPON = 2
GRIP_BONE, ATTACK_TYPE, SPHERE = 2, 6, 3
TIP_TYPE = 15   # (s323 wall) the collision row that marks the blade's tip (Legend of Kairi tools/kbspan_gen.py)
# our own Keyblades (Legend of Kairi s214 / s247: BotW motifs modelled by us, NOT KH2 items): file -> id, name, Str, Mag GUESS
OURS = {
    "sealing_blade.skkb": (0x7e01, "Sealing Blade", 5, 2),
    "guardian_core.skkb": (0x7e02, "Guardian Core", 3, 3),
    "silent_princess.skkb": (0x7e03, "Silent Princess", 3, 5),
    "calamitys_gaze.skkb": (0x7e04, "Calamity's Gaze", 6, 2),
}
# (s324 bustertears) kh2cut Keyblades (Legend of Kairi s324 buster, KB_TAB's 0x7e05 row: NOT a KH2 item, stats GUESS): "<obj>:<root
# bone>" of the alt entry -> id, name, Str, Mag (no ability)
CUTS = {
    "N_HB550_BTL:239": (0x7e05, "Buster Sword", 6, 0),
}
KH2CUT = "kh2cut:"


def die(m):
    raise SystemExit("[kb_bake] " + m)


def kh2_file(kh2, rel):
    """the last package that has <pkg>/original/<rel> (later packages patch earlier ones)"""
    hit = None
    for p in PKG_ORDER:
        c = os.path.join(kh2, p, "original", *rel.split("/"))
        if os.path.isfile(c):
            hit = c
    return hit


def read(kh2, rel):
    p = kh2_file(kh2, rel)
    if not p:
        die("no %s in the KH2 files %s" % (rel, kh2))
    with open(p, "rb") as f:
        return f.read()


def spheres(d, name):
    """[[group, cm along the blade, radius cm]] in file order (Legend of Kairi tools/kbreach_gen.py spheres)"""
    if d[:4] != b"BAR\x01":
        die("%s is not a BAR file" % name)
    out = None
    for i in range(struct.unpack_from("<I", d, 4)[0]):
        t, _, _, off, sz = struct.unpack_from("<HH4sII", d, 16 + 16 * i)
        if t != 23:
            continue
        if out is not None:
            die("%s: two collision entries" % name)
        n = struct.unpack_from("<i", d, off)[0]
        if not 0 < n < 256 or 0x40 + 20 * n > sz:
            die("%s: odd collision table (%d rows)" % (name, n))
        out = []
        for k in range(n):
            g, _, _, ty, sh, bone, x, y, z, ph, r, h = struct.unpack_from("<BBhBBhhhhhhh", d, off + 0x40 + 20 * k)
            if ty != ATTACK_TYPE:
                continue
            if sh != SPHERE or bone != GRIP_BONE or y or z or ph or r != h or not 0 < r < 256:
                die("%s: attack row %d is not a sphere on bone 2's x axis" % (name, k))
            out.append([g, -x, r])
    if not out or len(out) > 32:
        die("%s: %s attack spheres" % (name, len(out) if out else "no"))
    return out


def tip_cm(d, name):
    """(s323 wall, Legend of Kairi tools/kbspan_gen.py tip_cm) the model's tip marker: the ONE collision row of type 15 on
    bone 2 (the grip bone), x = -<tip cm> along the blade (Kingdom Key 78, Oblivion 103, Ultima Weapon / Fenrir 130).
    The driver's kbspan (sora_totk_kbspan.h) stretches the swing ribbon to it."""
    tips = []
    for i in range(struct.unpack_from("<I", d, 4)[0]):
        t, _, _, off, sz = struct.unpack_from("<HH4sII", d, 16 + 16 * i)
        if t != 23:
            continue
        n = struct.unpack_from("<i", d, off)[0]
        for k in range(n):
            _, _, _, ty, _, bone, x, y, z = struct.unpack_from("<BBhBBhhhh", d, off + 0x40 + 20 * k)
            if ty == TIP_TYPE:
                if bone != GRIP_BONE or y or z or x >= 0:
                    die("%s: the tip marker is not on bone 2's -x (bone %d, %d %d %d)" % (name, bone, x, y, z))
                tips.append(-x)
    if len(tips) != 1 or not 0 < tips[0] < 256:
        die("%s: %d tip markers (want 1)" % (name, len(tips)))
    return tips[0]


def cut_key(spec):
    """'kh2cut:N_HB550_BTL:239:-x-z-y:1' -> 'N_HB550_BTL:239' (the CUTS key)"""
    return ":".join(spec[len(KH2CUT):].split(":")[:2])


def cut_tip(line, spec):
    """sorabake kbcutinfo's line -> the tip in cm (Legend of Kairi tools/kbspan_gen.py / kbreach_gen.py cut_rows: ' tip <n> cm')"""
    m = re.search(r" tip ([0-9.]+) cm", line or "")
    if not m:
        die("sorabake kbcutinfo %s: no tip in %r" % (spec, (line or "").strip()[:200]))
    return float(m.group(1))


def alts(path):
    """alt_main.txt -> [(alt, model or None, ours file / kh2cut entry or None)], alt 1 = W_EX010 (the bake's own Keyblade);
    (s324) a kh2cut entry comes as (alt, None, "kh2cut:...")"""
    rows = [(1, "W_EX010", None)]
    with open(path, encoding="utf-8") as f:
        for part in f.read().replace("\n", ",").split(","):
            part = part.strip()
            if not part:
                continue
            a, _, v = part.partition("=")
            a = int(a)
            rows.append((a, None, v[5:]) if v.startswith("ours:") else (a, None, v) if v.startswith(KH2CUT) else (a, v, None))
    rows.sort()
    if [r[0] for r in rows] != list(range(1, len(rows) + 1)):
        die("%s: the alts are not 1..%d" % (path, len(rows)))
    return rows


def kh2_tables(kh2):
    system = read(kh2, "03system.bin")
    S = kh2_levels.bar(system)
    ioff, _ = S["item"]
    _, n = struct.unpack_from("<II", system, ioff)
    items = []
    for i in range(n):
        iid, typ, _f0, went, _rank, stat, name = struct.unpack_from("<HBBBBHH", system, ioff + 8 + 24 * i)
        items.append((iid, typ, went, stat, name))
    so = ioff + 8 + 24 * n
    _, sn = struct.unpack_from("<II", system, so)
    stats = {}
    for i in range(sn):
        sid, ab, atk, mag = struct.unpack_from("<HHBB", system, so + 8 + 16 * i)
        stats[sid] = (ab, atk, mag)
    woff, wsize = S["went"]
    words = struct.unpack_from("<%dI" % (wsize // 4), system, woff)
    oe = read(kh2, "00objentry.bin")
    _, on = struct.unpack_from("<II", oe, 0)
    if 8 + 96 * on > len(oe):
        die("00objentry.bin: %d rows do not fit" % on)
    objs = {struct.unpack_from("<I", oe, 8 + 96 * i)[0]: oe[8 + 96 * i + 8:8 + 96 * i + 40].split(b"\0")[0].decode("latin1")
            for i in range(on)}
    m, mt = kh2_levels.msgs(read(kh2, "msg/us/sys.bar"))
    sset = words[1]   # (word 1 = where Sora's set starts: 0x118 bytes in KH2 FM)

    def model(went):
        k = sset + went
        return objs.get(words[k]) if 0 < went and k < len(words) else None

    def text(mid):
        for key in (mid, mid & 0x7fff, mid | 0x8000):
            if key in mt:
                return kh2_levels.kh2_text(m, mt[key][0])
        return None
    return items, stats, model, text


def sorabake_cutinfo(exe, kh2, dotnet_root=None):
    """(s324) cutinfo for bake(): runs `<sorabake> kbcutinfo <entry>` (SORABAKE_KH2 = the KH2 files; the kit's tools need
    DOTNET_ROOT = its .NET runtime) and returns its stdout; a failed run stops the bake"""
    import subprocess

    def run(spec):
        env = dict(os.environ, SORABAKE_KH2=kh2)
        if dotnet_root:
            env["DOTNET_ROOT"] = dotnet_root
        if not os.path.isfile(exe):
            die("no sorabake at %s (for %s)" % (exe, spec))
        r = subprocess.run([exe, "kbcutinfo", spec], env=env, capture_output=True, text=True)
        if r.returncode:
            die("sorabake kbcutinfo %s failed (%d): %s %s" % (spec, r.returncode, r.stdout.strip()[-300:], r.stderr.strip()[-300:]))
        print("[kb_bake] %s" % r.stdout.strip(), flush=True)
        return r.stdout
    return run


def bake(kh2, alt_path, cutinfo=None):
    """cutinfo(spec) -> sorabake kbcutinfo's output line for a kh2cut entry (needed only when alt_main.txt has one)"""
    items, stats, model, text = kh2_tables(kh2)
    rows, kk_sph, kk_tip, cuts = [], None, None, []
    for alt, mdl, ours in alts(alt_path):
        if ours and ours.startswith(KH2CUT):
            if cut_key(ours) not in CUTS:
                die("alt %d: the kh2cut Keyblade %s has no CUTS row" % (alt, ours))
            if cutinfo is None:
                die("alt %d (%s): a kh2cut Keyblade needs sorabake kbcutinfo (its tip)" % (alt, ours))
            iid, name, s, mg = CUTS[cut_key(ours)]
            tip = cut_tip(cutinfo(ours), ours)
            if not 0 < round(tip) < 256:
                die("alt %d (%s): tip %.1f cm out of range" % (alt, ours, tip))
            rows.append({"alt": alt, "id": iid, "name": name, "str": s, "mag": mg, "ability": 0, "kh2": False,
                         "model": ours, "reach": None, "tip": int(round(tip))})
            cuts.append((rows[-1], tip))
            continue
        if ours:
            if ours not in OURS:
                die("alt %d: our Keyblade %s has no OURS row" % (alt, ours))
            iid, name, s, mg = OURS[ours]
            rows.append({"alt": alt, "id": iid, "name": name, "str": s, "mag": mg, "ability": 0, "kh2": False,
                         "model": "ours:" + ours, "reach": None})
            continue
        it = next((x for x in items if x[1] == SORA_WEAPON and model(x[2]) == mdl), None)
        if not it:
            die("alt %d: no Sora weapon in 03system.bin's item table has the model %s" % (alt, mdl))
        iid, _, _, stat, nm = it
        if stat not in stats:
            die("alt %d (%s): item 0x%x has no stat row 0x%x" % (alt, mdl, iid, stat))
        ab, atk, mag = stats[stat]
        name = text(nm)
        if not name or "{" in name:
            die("alt %d (%s): item 0x%x's name (msg %d) not readable: %r" % (alt, mdl, iid, nm, name))
        md = read(kh2, "obj/%s.mdlx" % mdl)
        sph = spheres(md, mdl)
        if alt == 1:
            kk_sph, kk_tip = sph, tip_cm(md, mdl)
        rows.append({"alt": alt, "id": iid, "name": name, "str": atk, "mag": mag, "ability": ab, "kh2": True, "model": mdl,
                     "reach": sph, "tip": tip_cm(md, mdl)})
    if len(rows) < 2 or rows[0]["model"] != "W_EX010" or kk_sph is None:
        die("the Kingdom Key (W_EX010) must be row 0 and at least 2 rows")
    if len(rows) > 32:
        die("%d rows: the owned mask is 32 bits" % len(rows))
    for r, tip in cuts:   # (s324: Legend of Kairi kbreach_gen.py, a kh2cut row: groups 1 / 2 x its tip / the Kingdom Key's)
        f = tip / kk_tip
        r["reach"] = [[g, int(round(cm * f)) if g in (1, 2) else cm, rad] for g, cm, rad in kk_sph]
    for r in rows:
        if r["reach"] is None:
            r["reach"] = kk_sph   # (ours: no KH2 model, the Kingdom Key's spheres)
    return {"_meta": {"what": "Sora's Keyblades for Tears of the Keyblade, from the player's own KH2 FM files",
                      "tool": "tools/sora/kh2bake/kb_bake.py", "rows": len(rows), "v": 1},
            "keyblades": rows}


def write(doc, out):
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    lines = ['{"_meta": %s,' % json.dumps(doc["_meta"], sort_keys=True), ' "keyblades": [']
    for i, r in enumerate(doc["keyblades"]):
        lines.append("  %s%s" % (json.dumps(r, ensure_ascii=True), "," if i + 1 < len(doc["keyblades"]) else ""))
    lines.append(" ]}")
    with open(out + ".tmp", "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    os.replace(out + ".tmp", out)


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--kh2", required=True, help="KH2 extract root (kh2_first..kh2_sixth/original)")
    ap.add_argument("--alts", default=os.path.join(HERE, "sorabuild", "ours", "kb", "alt_main.txt"))
    ap.add_argument("--out", required=True)
    ap.add_argument("--sorabake", help="(s324) sorabake.exe for a kh2cut row's tip (kbcutinfo); a kit's needs --dotnet-root")
    ap.add_argument("--dotnet-root", help="the .NET runtime folder for a kit's sorabake (DOTNET_ROOT)")
    a = ap.parse_args(argv)
    doc = bake(a.kh2, a.alts, sorabake_cutinfo(a.sorabake, a.kh2, a.dotnet_root) if a.sorabake else None)
    write(doc, a.out)
    for r in doc["keyblades"]:
        g1 = [s for s in r["reach"] if s[0] == 1]
        print("[kb_bake] alt %2d 0x%04x %-18s Str %d Mag %d ability %3d %s g1 reach %d cm" % (
            r["alt"], r["id"], r["name"], r["str"], r["mag"], r["ability"], r["model"], max(s[1] + s[2] for s in g1) if g1 else 0))
    print("[kb_bake] %d Keyblades -> %s" % (len(doc["keyblades"]), a.out))
    return 0


if __name__ == "__main__":
    sys.exit(main())
