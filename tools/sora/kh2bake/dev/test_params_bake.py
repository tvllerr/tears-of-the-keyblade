"""Dev test (s320 bake2) for params_bake.py on SYNTHETIC files (no KH2 bytes): made-up 00battle.bin / 03system.bin BARs and
made-up work headers. Checks the schema, the decoding, the combo recount, determinism, the refusals, and that kh2bake's
TEARS_PARAMS literal = params_bake.FILES.
  python -B tools/sora/kh2bake/dev/test_params_bake.py [scratch]      (default scratch: TOK_TEST_TMP, else the system temp)"""
import ast
import json
import os
import shutil
import struct
import sys
import tempfile

KB = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, KB)
import params_bake as pb  # noqa: E402


def bar(entries):
    """BAR\x01 with [(name, bytes)]"""
    head = b"BAR\x01" + struct.pack("<I", len(entries)) + b"\0" * 8
    off = 16 + 16 * len(entries)
    dirs, body = b"", b""
    for name, data in entries:
        dirs += struct.pack("<HH4sII", 0, 0, name.encode(), off + len(body), len(data))
        body += data
        while len(body) % 16:
            body += b"\0"
    return head + dirs + body


def tab(rows, row_size, ver=2):
    out = struct.pack("<II", ver, len(rows))
    for r in rows:
        out += r + b"\0" * (row_size - len(r))
    return out


def pack(spec, vals):
    return struct.pack(pb.fmt(spec), *vals)


def zeros(spec, **kw):
    return [kw.get(n, b"" if f.endswith("s") else 0.0 if f == "f" else 0) for n, f in spec]


def make_kh2(root):
    # 03system: cmd, item (+ stats), pref{sstm, prty, fmab}
    sstm = b"".join(struct.pack("<i", 7) if ":" in s else struct.pack("<f", 0.1 * i) for i, s in enumerate(pb.SSTM))
    prty_rows = [struct.pack("<13f", *[float(r * 100 + c) for c in range(13)]) for r in range(2)]
    prty = struct.pack("<i", 3) + struct.pack("<3i", 16, 0, 16 + 52) + b"".join(prty_rows)
    fmab = struct.pack("<i", 2) + struct.pack("<2i", 12, 12 + 68) + struct.pack("<17f", *[235.0] + [0.49] * 16) + \
        struct.pack("<17f", *[310.0] + [1.0] * 16)
    pref = bar([("sstm", sstm), ("prty", prty), ("fmab", fmab)])
    cmd = tab([pack(pb.CMD, zeros(pb.CMD, Id=6, Cost=3)), pack(pb.CMD, zeros(pb.CMD, Id=7, Cost=3))], 48)
    item = tab([pack(pb.ITEM, zeros(pb.ITEM, Id=1, Picture=-1))], 24) + tab([pack(pb.STAT, zeros(pb.STAT, Id=1, Attack=5))], 16)
    sy = bar([("cmd", cmd), ("item", item), ("pref", pref)])
    # 00battle: atkp, fmlv, lvup, plrp, limt, sumn, magc
    atkp = tab([pack(pb.ATKP, zeros(pb.ATKP, Id=126, Power=10, DriveDrain=3, KnockbackStrength2=-1))], 48, 6)
    fmlv = tab([struct.pack("<BBHI", 1 << 4 | 1, 1, 0, 6), struct.pack("<BBHI", 6 << 4 | 1, 25, 0, 0)], 8)
    lv = struct.pack("<I", 2) + pack(pb.LVUP, [10, 2, 3, 4, 5, 6, 7, 8]) + b"\0\0" + pack(pb.LVUP, [20, 3, 3, 4, 5, 0, 0, 0]) + b"\0\0"
    lvup = struct.pack("<II", 2, 2) + struct.pack("<2I", 0, 4) + lv      # character 0 none, character 1 at word 4 (byte 16)
    items = [162 | 0x8000, 163, 162] + [0] * 55
    plrp = tab([pack(pb.PLRP, [0, 0x82, 0, 0, 0, 0, 0, 0, 0, 0, 0]) + struct.pack("<58H", *items)] +
               [pack(pb.PLRP, [0, ch, 0, 0, 0, 0, 0, 0, 0, 0, 0]) + struct.pack("<58H", *[0] * 58) for ch in (0x81, 0x83, 0x84, 0x85, 0x86)],
               128)
    limt = tab([pack(pb.LIMT, zeros(pb.LIMT, Id=1, FileName=b"donald.bar", Command=673))], 64)
    sumn = tab([pack(pb.SUMN, [447, 1, 2, 3, 529])], 20)
    magc = tab([pack(pb.MAGC, zeros(pb.MAGC, Id=1, FileName=b"fire.bar", Padding=9, Padding2=9))], 56)
    # (s321 partysfx) vtbl: 14-byte rows (char, id, priority, -, 5 x (vsb, weight)); one row per party character, Donald / Goofy more
    def vrow(ch, vid, pri, *ch_w):
        c = list(ch_w) + [(-1, 0)] * (5 - len(ch_w))
        return struct.pack("<BBBB10b", ch, vid, pri, 0, *[x for vw in c for x in (vw[0], vw[1] - 256 if vw[1] > 127 else vw[1])])
    vt = [vrow(2, 4, 1, (10, 0), (11, 0)), vrow(1, 4, 1, (3, 0)), vrow(2, 3, 1, (-3, 100), (13, 0)), vrow(3, 4, 1, (9, 0), (40, 0))]
    vt += [vrow(ch, 4, 1, (5, 0)) for _k, ch, *_r in pb.PARTY_SFX if ch not in (2, 3)]
    vtbl = struct.pack("<II", 1, len(vt)) + b"".join(vt)
    by = bar([("atkp", atkp), ("fmlv", fmlv), ("lvup", lvup), ("plrp", plrp), ("limt", limt), ("sumn", sumn), ("magc", magc),
              ("vtbl", vtbl)])
    d = os.path.join(root, "kh2_first", "original")
    os.makedirs(d)
    open(os.path.join(d, "03system.bin"), "wb").write(sy)
    open(os.path.join(d, "00battle.bin"), "wb").write(by)
    make_party_sfx(d)


def bar_t(entries):
    """BAR with [(type, name, bytes)] (an empty bytes = an empty entry)"""
    head = b"BAR\x01" + struct.pack("<I", len(entries)) + b"\0" * 8
    off = 16 + 16 * len(entries)
    dirs, body = b"", b""
    for t, name, data in entries:
        dirs += struct.pack("<HH4sII", t, 0, name.encode(), off + len(body), len(data))
        body += data
        while len(body) % 16:
            body += b"\0"
    return head + dirs + body


def mset(rows):
    """a made-up mset: {entry: [(frame, type, params)]} -> a BAR of anb BARs (type 16 = the frame trigger list)"""
    n = max(rows) + 1 if rows else 1
    ents = []
    for i in range(n):
        if i not in rows:
            ents.append((17, "A%03d" % (i % 1000), b""))
            continue
        fr = b"".join(struct.pack("<hBB%dh" % len(p), f, ty, len(p), *p) for f, ty, p in rows[i])
        ents.append((17, "A%03d" % (i % 1000), bar_t([(16, "trig", struct.pack("<BBH", 0, len(rows[i]), 4) + fr)])))
    return bar_t(ents)


def scd(audio):
    """a made-up voice SCD: cues 0..max(audio); cue c has audio when c in audio (kh2bin.scd_cues' layout)"""
    n = max(audio) + 1
    hs = 0x10
    olist = hs + 0x20
    tl = olist + 4 * n
    out = bytearray(tl + 20 * n)
    struct.pack_into("<H", out, 0x0E, hs)
    struct.pack_into("<H", out, hs, n)
    for c in range(n):
        o = tl + 20 * c
        struct.pack_into("<I", out, olist + 4 * c, o)
        out[o] = 1 if c in audio else 0
        struct.pack_into("<H", out, o + 18, c)
    return bytes(out)


PSFX_BODY = {"donald": {30: [(8, 8, [0, 310, 0, 0])]}, "riku": {30: [(6, 8, [0, 312, 0, 0])]}}
PSFX_WEAPON = {"donald": {604: [(34, 8, [500, 34, 0, 0]), (2, 14, [4]), (40, 8, [500, 99, 0, 0])]}, "riku": {604: [(8, 8, [593, 34, 0, 0])]}}


def make_party_sfx(d):
    """(s321 partysfx) the msets / a.us / voice files params_bake's party_sfx reads (Donald's weapon bank 535, Riku's 593)"""
    for key, ch, voice, body, weapon, aus in pb.PARTY_SFX:
        bank = {"donald": 535, "riku": 593}.get(key, 500 + ch)
        for rel, data in (("voice/us/battle/%s.win32.scd" % voice, scd({5, 9, 10, 11, 13})),
                          ("obj/%s.a.us" % aus, bar_t([(31, "seb", struct.pack("<8xH6x", bank))])),
                          ("obj/%s.mset" % body, mset(PSFX_BODY.get(key, {}))),
                          ("obj/%s.mset" % weapon, mset(PSFX_WEAPON.get(key, {})))):
            p = os.path.join(d, *rel.split("/"))
            os.makedirs(os.path.dirname(p), exist_ok=True)
            open(p, "wb").write(data)


HDR = """// made-up header
#define %(P)s_WALK 2.0f  // walk
#define %(P)s_JUMP_H 185
#define %(P)s_COMBO_GROUND 9
#define %(P)s_MSLOT_IDLE 0x10
typedef struct { short id, type; } Unused;
static const KhPtya %(p)s_ptya[] = {
    {1, 0, 0, 0, 0, 604, -1, 0.5f, 1.f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};
static const KhTurnLock %(p)s_turn_lock[] = { {604, 0, 10, 45}, };
"""
CUE = """#define SM_BONE_ROOT 0
static const SmCue %s[] = {
    {231, 0, SMC_SUMMON, SMC_FX, 0, 0, SM_BONE_ROOT, "st_fx_6"},
};
"""


def make_work(root):
    for b, (rel, _step) in pb.BODIES.items():
        p = os.path.join(root, *rel.split("/"))
        os.makedirs(os.path.dirname(p), exist_ok=True)
        pre = "kh" if b == "sora" else b
        with open(p, "w", newline="\n") as f:
            f.write(HDR % {"P": pre.upper(), "p": pre})
    with open(os.path.join(root, "sounds_recipe.json"), "w", newline="") as fh:   # (s321 s1: sorabuild sounds_mine's, effects part)
        json.dump({"version": 1, "effects": EFFECTS}, fh)
    os.makedirs(os.path.join(root, "fxhdr"))
    for nm, rel in pb.CUES.items():
        with open(os.path.join(root, *rel.split("/")), "w", newline="\n") as f:
            f.write((CUE % ("cue_" + nm)).replace("#define SM_BONE_ROOT 0\n", "" if nm != "chicken" else "#define SM_BONE_ROOT 0\n"))


def skrm(slots):
    """(s321 s1) a made-up motion bake: {slot: [(frame, id, n, p1, p2)]}"""
    n = len(slots)
    head, trig = struct.pack("<4sIII", b"SKRM", 1, n, 0), b""
    rows = b""
    for slot, ft in sorted(slots.items()):
        off = 16 + 24 * n + len(trig)
        rows += struct.pack("<HHHHIIIHH", slot, 10, 0, 0, 0, 0, off, len(ft), 0)
        trig += b"".join(struct.pack("<HBBhh", *t) for t in ft)
    return head + rows + trig


def make_data(root):
    """(s321 s1) the sora-data tree the generated cue sets read: forms/<k>(call)_motion.bin + fx/fx.bin"""
    os.makedirs(os.path.join(root, "forms"), exist_ok=True)
    os.makedirs(os.path.join(root, "fx"), exist_ok=True)
    mot = {"genie": {0: [(5, 1, 0, 4, 0), (6, 2, 0, 4, 0), (7, 1, 0, 99, 0)], 252: [(1, 1, 0, 5, 0)]},   # id 2 / not in the pack /
           "geniecall": {252: [(3, 1, 0, 5, 0)], 0: [(2, 1, 0, 5, 0)]},                                  # a call slot in the body:
           "peterpan": {201: [(2, 1, 0, 11, 0)]}, "peterpancall": {}, "tink": {}, "tinkcall": {}}         # all skipped
    for k, m in mot.items():
        open(os.path.join(root, "forms", k + "_motion.bin"), "wb").write(skrm(m))
    fx = [(b"gn_fx_4", 0x4000), (b"gn_fx_5", 7), (b"pp_fx_11", 3)]
    head = struct.pack("<4s15I", b"SKFX", 1, 0, len(fx), 0, 0, 0, 0, 0, 64, 0, 0, 0, 0, 0, 0)
    open(os.path.join(root, "fx", "fx.bin"), "wb").write(head + b"".join(struct.pack("<32sIIIIiIII", nm, 0, 1, 0, 0, b, 0, 0, 0) for nm, b in fx))


EFFECTS = {"al010.4": {"sounds": ["se/se597.win32.scd#40"], "wait": 0.1}, "al010.5": {"sounds": ["se/se100.win32.scd#1"], "wait": 0.0},
           "ex330.11": {"sounds": ["se/se595.win32.scd#7"], "wait": 0.0}}


def refused(fn, word):
    try:
        fn()
    except SystemExit as e:
        assert word in str(e), (word, str(e))
        return
    raise AssertionError("not refused: " + word)


def main():
    base = tempfile.mkdtemp(prefix="params_bake_", dir=(sys.argv[1] if len(sys.argv) > 1 else os.environ.get("TOK_TEST_TMP") or None))
    try:
        kh2, work, out = (os.path.join(base, n) for n in ("kh2", "work", "out"))
        make_kh2(kh2)
        make_work(work)
        data = os.path.join(base, "data")
        make_data(data)
        assert pb.main(["--kh2", kh2, "--work", work, "--out", out, "--data", data]) == 0
        got = sorted("params/" + n for n in os.listdir(os.path.join(out, "params")))
        assert got == sorted(pb.FILES), set(got) ^ set(pb.FILES)
        J = lambda n: json.load(open(os.path.join(out, "params", n + ".json"), encoding="utf-8"))
        for n in got:
            d = J(os.path.basename(n)[:-5])
            assert d["_meta"]["v"] == pb.V and d["_meta"]["tool"] == pb.TOOL, n
        # decoding
        s = J("sstm")["sstm"]
        assert len(s) == len(pb.SSTM) and s["MagicCode"] == 7 and s["CeilingStop"] == 0.2, s["CeilingStop"]
        p = J("prty")
        assert p["moveset"] == [[0, 0], [1, -1], [2, 1]] and p["rows"][1][0] == 100.0
        f = J("fmab")
        assert f["rows"][0][0] == 235.0 and f["rows"][0][1] == 0.49 and f["rows"][1][0] == 310.0   # f32 0.49 stays 0.49
        assert J("cmd")["rows"][1][J("cmd")["cols"].index("Cost")] == 3
        it = J("item")
        assert it["items"][0][it["item_cols"].index("Picture")] == -1 and it["stats"][0][it["stat_cols"].index("Attack")] == 5
        a = J("atkp")
        assert a["rows"][0][a["cols"].index("DriveDrain")] == 3 and a["rows"][0][a["cols"].index("KnockbackStrength2")] == -1
        assert J("fmlv")["rows"] == [[1, 1, 1, 0, 6], [6, 1, 25, 0, 0]]
        lv = J("lvup")["chars"]
        assert list(lv) == ["1"] and lv["1"][0] == [10, 2, 3, 4, 5, 6, 7, 8]
        pl = J("plrp")
        assert pl["rows"][0][pl["cols"].index("Items")][:3] == [162 | 0x8000, 163, 162]
        assert J("limt")["rows"][0][4] == "donald.bar" and J("sumn")["rows"] == [[447, 1, 2, 3, 529]]
        mg = J("magc")
        assert "Padding" not in mg["cols"] and "Padding2" not in mg["cols"] and len(mg["rows"][0]) == len(mg["cols"])
        # headers + the combo recount (Wisdom = its own plrp row 0x82: 2 Combo Plus + 1 Air Combo Plus, bit 15 masked)
        v = J("body_valor")
        assert v["defines"]["WALK"] == 2.0 and v["defines"]["MSLOT_IDLE"] == 16 and v["ptya"]["rows"][0][5] == 604
        assert v["turn_lock"]["rows"] == [[604, 0, 10, 45]] and v["defines"]["COMBO_GROUND"] == 3   # 0x81 has no Combo Plus
        w = J("body_wisdom")
        assert (w["defines"]["COMBO_GROUND"], w["defines"]["COMBO_AIR"], w["combo_src"]) == (5, 4, "plrp Character 0x82 Id 0")
        assert J("body_sora")["defines"]["WALK"] == 2.0 and J("body_mickey")["defines"]["COMBO_GROUND"] == 9   # header's own
        sc_ = J("summon_cues")
        assert sc_["sets"]["stitch"] == [[231, 0, "SMC_SUMMON", "SMC_FX", 0, 0, "st_fx_6"]]
        # (s321 s1) the generated sets: trigger id 1 whose element is in the pack, its bind bone, call slots only from the call
        # motion, LoK's hand rows; fxse = bank 595 / 597 sounds only
        assert sc_["sets"]["genie"] == [[0, 5, "SMC_SUMMON", "SMC_FX", 0, 0x4000, "gn_fx_4"], [252, 3, "SMC_SORA", "SMC_FX", 0, 7, "gn_fx_5"]] + pb.GEN_HAND["genie"]
        assert sc_["sets"]["peterpan"] == [[201, 2, "SMC_SUMMON", "SMC_FX", 0, 3, "pp_fx_11"]] + pb.GEN_HAND["peterpan"]
        assert sc_["sets"]["tink"] == [] and sc_["fxse_cols"] == ["fx", "se", "wait"]
        assert sc_["fxse"] == {"genie": [["gn_fx_4", "gn_se40", 0.1]], "peterpan": [["pp_fx_11", "pp_se7", 0.0]], "tink": []}
        assert pb.bake(kh2, work, {"summon_cues"})["params/summon_cues.json"]["sets"].keys() == {"chicken", "stitch"}   # no data tree
        # (s321 partysfx) party_sfx: every vtbl row of the party characters (not Sora's), Audio from the voice file (cue 40 has
        # none), every play_sound row of body + weapon msets (bank 500 = the weapon's Seb bank), the pack names (Donald: his
        # sfxpack name or ""; a stand-in: <key>_se<id>); the vsb_voice2 trigger (type 14) is not a play row
        ps = J("party_sfx")
        assert ps["chars"] == {k: ch for k, ch, *_r in pb.PARTY_SFX} and ps["vtbl"]["cols"] == pb.VTBL_COLS
        vr = ps["vtbl"]["rows"]
        assert vr[0] == [2, 4, 1, 10, 0, 1, 11, 0, 1, -1, 0, 0, -1, 0, 0, -1, 0, 0], vr[0]
        assert vr[1] == [2, 3, 1, -3, 100, 0, 13, 0, 1, -1, 0, 0, -1, 0, 0, -1, 0, 0], vr[1]
        assert vr[2][:9] == [3, 4, 1, 9, 0, 1, 40, 0, 0] and len(vr) == 2 + 1 + 5 and all(r[0] != 1 for r in vr), vr
        assert ps["play"]["cols"] == list(pb.PLAY_COLS)
        assert ps["play"]["rows"] == [[2, 30, 8, 310, 0, ""], [2, 604, 34, 535034, 1, "donald_swing"], [2, 604, 40, 535099, 1, ""],
                                      [13, 30, 6, 312, 0, "riku_se312"], [13, 604, 8, 593034, 1, "riku_se593034"]], ps["play"]["rows"]
        assert pb.schema()["party_sfx.json"]["chars"] == [k for k, *_r in pb.PARTY_SFX]
        vp = os.path.join(kh2, "kh2_first", "original", "voice", "us", "battle", pb.PARTY_SFX[4][2] + ".win32.scd")
        vb = open(vp, "rb").read()
        os.remove(vp)
        refused(lambda: pb.bake(kh2, work, {"party_sfx"}), "mu0_mulan")
        open(vp, "wb").write(vb)
        # determinism + only
        out2 = os.path.join(base, "out2")
        pb.main(["--kh2", kh2, "--work", work, "--out", out2, "--data", data])
        for n in got:
            assert open(os.path.join(out, *n.split("/")), "rb").read() == open(os.path.join(out2, *n.split("/")), "rb").read(), n
        assert sorted(pb.bake(kh2, work, {"sstm", "body_valor"})) == ["params/body_valor.json", "params/sstm.json"]
        # schema
        sc = pb.schema()
        assert sc["cmd.json"]["cols"] == J("cmd")["cols"] and sc["summon_cues.json"]["sets"] == ["chicken", "genie", "peterpan", "stitch", "tink"]
        # kh2bake.TEARS_PARAMS (a literal, read as pin_expect does) = FILES
        src = open(os.path.join(KB, "kh2bake.py"), encoding="utf-8").read()
        lit = [ast.literal_eval(n.value) for n in ast.parse(src).body
               if isinstance(n, ast.Assign) and any(getattr(t, "id", "") == "TEARS_PARAMS" for t in n.targets)]
        assert lit and sorted(lit[0]) == sorted(pb.FILES), "kh2bake.TEARS_PARAMS != params_bake.FILES"
        # refusals: a missing body header, a non-BAR file, a changed KhPtya layout, a row that is not numbers
        os.remove(os.path.join(work, *pb.BODIES["anti"][0].split("/")))
        refused(lambda: pb.bake(kh2, work), "body anti")
        make_work_one = os.path.join(work, *pb.BODIES["anti"][0].split("/"))
        with open(make_work_one, "w", newline="\n") as fh:
            fh.write((HDR % {"P": "ANTI", "p": "anti"}).replace("static const KhPtya", "typedef struct { int a, b; } KhPtya;\nstatic const KhPtya"))
        refused(lambda: pb.bake(kh2, work, {"body_anti"}), "fields changed")
        with open(make_work_one, "w", newline="\n") as fh:
            fh.write((HDR % {"P": "ANTI", "p": "anti"}).replace("{604, 0, 10, 45}", "{604, 0, 10, x + 1}"))
        refused(lambda: pb.bake(kh2, work, {"body_anti"}), "not understood")
        os.remove(os.path.join(data, "fx", "fx.bin"))
        refused(lambda: pb.bake(kh2, work, {"summon_cues"}, data), "fx_final")
        os.remove(os.path.join(work, "sounds_recipe.json"))
        refused(lambda: pb.bake(kh2, work, {"summon_cues"}, data), "sounds_mine")
        open(os.path.join(kh2, "kh2_first", "original", "00battle.bin"), "wb").write(b"NOPE" * 8)
        refused(lambda: pb.bake(kh2, work, {"atkp"}), "not a BAR")
        print("test_params_bake: PASS")
        return 0
    finally:
        shutil.rmtree(base, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
