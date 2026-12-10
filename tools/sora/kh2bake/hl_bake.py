"""Tears of the Keyblade (s324 hltears): the KH2 Heartless (Shadow, Soldier, Large Body), baked from the player's OWN KINGDOM
HEARTS II FINAL MIX files, as Legend of Kairi's opt-in sorabuild step `heartless` (tools/sorabuild/steps/heartless.py) bakes them.
(s324 dttears) + the first KH2 boss, Dark Thorn (B_BB110, Legend of Kairi's s324 boss1-3: runtime/sora_boss_core.h, _room.h,
sora_bosssave.h) and its ballroom chandelier (F_BB050: model / motion / pose only, LoK heartless.py "chand"). Its numbers go into the
JSON's "dthorn" kind: the Heartless fields + "cyl" (its coll cylinder), "turn" (mset range trigger 22), "rv" (atkp byte +0x2A of
Sora's atkp rows, LoK's HL_DT_RV), "room_atkp" (535 / 536), "lv" (00battle btlv row 0: Beast's Castle, Hollow Bastion), "bons"
(00battle bons reward 3, Sora's row: Max HP / MP / Drive ups + 2 items), "room" (bb05.ard: Dark Thorn's spawn distance from the room
origin (b_41) and the chandelier's height (m_54); its mset frame triggers 207 / 206 trigger 1, the chandelier's 203 trigger 4).
(s325 sephtears) + KH2 Final Mix's Sephiroth (N_HB630, kh2_sixth; LoK's s324 seph1 / seph2): kind "seph", its numbers past the
Heartless fields in hl_bake_seph.py (loaded by path: the installer runs this with -E -P).
(s325 lwtears) + KH2 FM Lingering Will (B_EX420, Legend of Kairi's s324 lw1 stage 1: runtime/sora_boss_lw.h, sora_boss_lw_kind.h,
sora_bosssave.h row 2). Its kind "lwill": the Heartless fields as LoK lw1 read them (the windows in (slot, start) order with each
range trigger 33's third param as their SubId, its atkp rows by id, only the coll groups its windows use with every offset and a
shape-0 row as a sphere of its radius; no PAX rows: LoK has no effect / sound rows for him yet) + "lv" (enmp 244's own level),
"elem" (enmp 244's 7 element bytes), "bons" (00battle bons reward 70, Sora's row) and "frames" (the mset range triggers 16 / 17 /
18 + frame trigger 9 his acts test: 161 t16 + t9, 201 t16 x3, 202 t16, 203 t16 / t17 / t18, = runtime/sora_boss_lw.h HL_LW_F_*).
(s327 seplw) caught up to Legend of Kairi's lw2 / lw3 / lw4 tables (sw-a41 c8b6307d, sora_boss_lw_kind.h + sora_heartless.h HL_PAX):
+ atk_super_sword's windows (motions 214..224, after stage 1's, each stage in (slot, start) order) with their atkp rows (by id, after
stage 1's) and coll groups (after stage 1's; the shape-0 row on his origin, g29, = his "cyl" HlCyl as Dark Thorn's, a shape-0 row on a
bone stays a sphere as lw1 read it); + the ROD acts' script attack (motion 213's range trigger 17 = its window frames, bdx attack_new
2050 / 2051, attack_set_radius 800 on his origin, as a coll group one past the mdlx's: LoK's group 30); + his PAX records (B_EX420.a.us,
LoK lw3's HL_PAX rows; his dead act still starts no SE).
(s328 lwtears2) + Legend of Kairi's lw4 ROD frames + the s327 lwlock command lock's numbers (sw-a41 runtime/sora_boss_lw4.h HL_LW4_F_*,
sora_boss_lw5.h): "rod" (motion 213's range trigger 16 start / end, frame trigger 9, range trigger 22 start / end) and "lock" (enmp
244's health[1] = gauge 1's %, then przt 195..198's 9 prize bytes each, HlKind.prize order = LoK HL_LW_LOCK_PRZT).
(s328 lwsh) + Legend of Kairi's lw2 SUPER_HARD frames (sw-a41 runtime/sora_boss_lw2.h HL_LW2_F_* + HL_LW2_TURN): "sh" (frame trigger
9 on 203 / 214 / 216 / 217 / 218 / 219 / 220 / 223 / 224 and the range triggers 16 / 17 / 18 his desperation tests, HL_LW2_F_* order)
and "sh_turn" (every range trigger 22 on motions 214..224 as [slot, start, end], sorted by slot then start, -1 end = 9999).

  python -B hl_bake.py --kh2 <KH2 extract root> --out <sora-data/heartless> [--sorabake <exe> [--dotnet <dir>]] [--tables-only]

Writes into --out:
  <file>_model.bin / _motion.bin / _pose.bin   sorabake model / bake / pose, LoK heartless.py's exact commands + env + slot lists
  kh2_heartless.json                          the numbers Legend of Kairi compiles into runtime/sora_heartless_core.h HL_KINDS
                                              and sora_heartless.h (HL_SE_TRIG, HL_PAX); Tears compiles that core with
                                              SORA_HL_HOST_TABLES (those numbers 0) and its driver fills them from this file
                                              (tools/sora/driver/sora_totk_heartless.h), the KH2FREE rule (party's precedent)
Read from KH2 (V = the same reads Legend of Kairi's helpers made, recon/s324/S324_HELPER_HEARTLESS0.md / _3.md):
  kh2_first/original/00battle.bin  BAR 'atkp' (u32 ver, u32 n, 48-byte rows: SubId u16, Id u16, Type u8, CritAdj u8, Power u16,
                Team u8, Element u8, EnemyReaction u8 ... ReflectedMotion u8 at +21 ... Interval u16 at +38), 'enmp' (92-byte rows of
                46 u16: id, level, HP %, ..., Max damage [34], Min damage [35], ..., EXP [43]), 'przt' (24-byte rows: id u16, then
                9 orb counts u8: small / big HP, big / medium / small munny, small / big MP, small / big Drive)
  obj/<obj>.mset  BAR type 17 per motion slot -> type 16 triggers: range (start, end, id, params) / frame (frame, id, params).
                Attack windows = range triggers 10 / 33 in mset order (params atkp, group[, SubId]); the shockwave = the start-
                effect frame trigger 1 on the slam motion (204); the Shadow's sounds = frame triggers 8 (SE = p1 x 1000 + p2)
  obj/<obj>.mdlx  BAR type 23 (ModelCollision: u32 n, 20-byte rows group u8, parts u8, arg i16, type u8, shape u8, bone i16,
                x / y / z i16, ph i16, r i16, h i16): type 6 = ATTACK spheres, type 13 = the always-on GUARD (arg = its atkp),
                type 1 on the origin = the OBJ sphere (the body push radius)
  obj/<obj>.a.us  BAR type 0x12 (PAX): 0x50-byte records, id u16 +2, bone i16 +6, flags u32 +0x10, SE i32 +0x18
Legend of Kairi's READING of the coll rows (LOK_SPH below) is kept as it is, so Tears hits exactly as Legend of Kairi does: LoK took the
offsets of only some spheres (the rest 0, marked GUESS in its core) and left the Large Body's shape-0 ellipsoids on bones 96 / 41
out. The KH2 values those rules drop are in the file too ("sph_kh2"), for the day Legend of Kairi reads them.
The structural ids below (KH2 obj names, the enmp / przt ids the obj's own bdx script names, the motion slots its acts play, the
slam's slot) are the code's, as LoK's heartless.py; every number of the JSON comes from the player's files.
The JSON has no paths and no time: the same KH2 gives the same bytes. Exit 1 (nothing written) when a file or a row is missing.
"""
import argparse
import hashlib
import json
import os
import struct
import subprocess
import sys

FORMAT = 1
JSON_NAME = "kh2_heartless.json"
OBJ = ("kh2_fifth", "original", "obj")
BATTLE = ("kh2_first", "original", "00battle.bin")
# name: (KH2 obj, enmp id, przt id, the motion slots its acts play: LoK steps/heartless.py KINDS, byte for byte)
KINDS = {
    "shadow": ("M_EX020", 34, 2, "0 2 4 5 10 11 12 13 16 17 18 19 44 45 47 140 141 161 162 201 202 203"),
    "soldier": ("M_EX010", 33, 1, "0 2 3 10 11 12 13 16 17 18 19 44 45 47 140 151 152 154 201 202 203 204"),
    "lbody": ("M_EX050", 35, 3, "0 1 2 10 11 12 13 16 17 18 19 44 45 47 140 141 142 201 202 203 204 205 206 233 234 235"),
    # (s324 dttears) Dark Thorn (LoK heartless.py "dthorn" slots, byte for byte; przt 0 = none: its script scatters no prize)
    "dthorn": ("B_BB110", 22, 0, "0 2 3 4 5 16 17 131 132 157 158 159 160 161 162 191 201 202 203 204 205 206 207 208 209 210 211 212 231"),
    # (s325 lwtears) KH2 FM Lingering Will (LoK heartless.py "lwill" slots, byte for byte: every slot of his mset; przt 0 = none)
    "lwill": ("B_EX420", 244, 0, "0 2 3 4 5 10 11 12 13 14 15 16 17 18 19 20 21 22 131 132 161 201 202 203 204 205 208 209 210 211 212 213 "
                                 "214 215 216 217 218 219 220 221 222 223 224 231 232 235 237 238 240 241"),
    # (s325 sephtears) Sephiroth (LoK heartless.py "seph" slots, byte for byte: every slot of his mset; przt 0 = none)
    "seph": ("N_HB630", 140, 0, "0 1 2 3 4 5 10 11 12 13 14 15 16 17 18 19 20 21 131 132 161 162 201 202 203 204 205 206 207 208 217 218 231"),
}
OBJ_DIR = {"seph": ("kh2_sixth", "original", "obj")}   # (s325 sephtears: Final Mix's added objs; the rest = OBJ)
# (s324 dttears) models only, no numbers: KH2's ballroom chandelier (LoK heartless.py "chand")
MODEL_ONLY = {"chand": ("F_BB050", "0 152 161 201 203")}
SHOCK_SLOT = {"lbody": 204}   # the slam motion (its bdx OBJ_ANMATR_EFFECT makes the attack; runtime/sora_heartless_core.h)
SLAM_ATKP = 13                # that attack's atkp (M_EX050.bdx attack_new(13): the core's compiled HL_LBODY_SHOCK atkp)
# Legend of Kairi's reading of the ATTACK spheres (its core's HL_*_SPH, s324 heartless1 / heartless3): groups whose offsets it did
# not take (0, GUESS there) and shape-0 rows it left out (group: bone)
LOK_SPH = {
    "shadow": {"zero_off": (3,), "drop_shape0": {}},
    "soldier": {"zero_off": (1, 2, 3, 4), "drop_shape0": {}},
    "lbody": {"zero_off": (1, 2, 3, 4), "drop_shape0": {1: 96, 2: 41}},
    # (s324 dttears) LoK boss1's reading: every offset taken; a sphere on the obj origin = (x, ph, z); a shape-0 row = its HlCyl
    "dthorn": {"zero_off": (), "drop_shape0": {}, "cyl": True},
    # (s325 lwtears) LoK lw1's reading: only the groups his windows use, every offset taken, a shape-0 CYLINDER row (g9 / g28) as a
    # sphere of its radius at its offset (GUESS there, sora_boss_lw_kind.h)
    # (s327 seplw, LoK s325 lw2) + the shape-0 row on his ORIGIN (g29, 214's wind-up) = his HlCyl HL_LW_CYL, as Dark Thorn's
    "lwill": {"zero_off": (), "drop_shape0": {}, "win_groups": True, "cyl_origin": True},
    # (s325 sephtears) LoK seph1's reading: every offset taken, a sphere on the obj origin = (x, ph, z) (his split flash g2)
    "seph": {"zero_off": (), "drop_shape0": {}, "origin_ph": True},
}
EXTRA_ATKP = {"dthorn": [412]}   # its call_dark_zako orb (bdx attack_new(412) in its thread: LoK's HL_DTHORN_ATKP last row)
# (s325 sephtears) his stage 2's shots (bdx attack_new: flare orb, sent-back orb, meteor rock, its impact, fire wall pillar, the
# Heartless Angel's strike: LoK's HL_SEPH_ATKP rows 6..11); his range 33 third param is always the SubId (LoK seph1, GUESS) and his
# windows are in LoK's order (by slot, 162 last; by start frame); a boss's dead act starts no PAX SE (LoK: death_se 0)
EXTRA_ATKP["seph"] = [1170, 1636, 1635, 1637, 1182, 1697]
WIN_SUB_ALWAYS = ("seph",)
WIN_SORT = ("seph",)
NO_DEATH_SE = ("seph",)
SORT_ATKP = ("dthorn", "lwill")  # (LoK's HL_DTHORN_ATKP / HL_LW_ATKP are in id order)
# (s325 lwtears) LoK lw1's window reading: range trigger 33's third param is the window's SubId even without that atkp row (the
# core's hl_win_atkp then takes the id's row), the windows sorted by (slot, start) (stable: mset order for equal starts)
RAW_SUB = ("lwill",)
WIN_SLOTS = {"lwill": (201, 202, 203)}   # (LoK lw1 stage 1: only SWORD & KNUCKLE's motions' windows; the other modes' = later stages)
# (s327 seplw, LoK s325 lw2) + atk_super_sword's motions 214..224 (stage 2; LoK lists each stage's windows / atkp rows / groups after
# the one before it): the stage of a window = the index of the first WIN_STAGES tuple holding its slot
WIN_STAGES = {"lwill": ((201, 202, 203), tuple(range(214, 225)))}
WIN_SLOTS["lwill"] = tuple(x for st in WIN_STAGES["lwill"] for x in st)
# (s327 seplw, LoK s325 lw4) the ROD acts' script attack (B_EX420 bdx L16966: in motion 213's range 2 = mset range trigger 17,
# attack_new(2050 rod_attack / 2051 rod_magic) + attack_set_pos(obj_pos) + attack_set_radius(800, 0)): two window rows on the frames of
# that trigger (SubId 0 / 1 = LoK's row trick: atk_rod_attack's row, then atk_rod_magic's; both take the id's atkp row), their atkp
# rows last, one sphere on his origin of that radius, in a coll group one past the mdlx's own (no mdlx group: LoK's g30)
SCRIPT_ATK = {"lwill": {"slot": 213, "trig": 17, "atkp": (2050, 2051), "r": 800}}
NO_PAX = ()                      # (s327 seplw: LoK lw3 reads Lingering Will's PAX too; was ("lwill",) = no a.us read)
NO_DEATH_SE = NO_DEATH_SE + ("lwill",)   # (LoK lw1 / lw3: his dead act starts no SE, death_se 0)
LW_BONS = (70, 1)                # bons reward 70 (DC07_FM_NAZO's byte 0x0D), character 1 = Sora (LoK BSS_REW row 2)
# his acts' mset triggers (runtime/sora_boss_lw.h HL_LW_F_*, in that order): (slot, R / F, trigger type, how many in mset order)
LW_FRAMES = ((161, "R", 16, 1), (161, "F", 9, 1), (201, "R", 16, 3), (202, "R", 16, 1), (203, "R", 16, 1), (203, "R", 17, 1),
             (203, "R", 18, 1))
# (s328 lwtears2) the ROD acts' motion 213 triggers (runtime/sora_boss_lw4.h HL_LW4_F_*, in that order): range 16, frame 9, range 22
LW_ROD_FRAMES = ((213, "R", 16, 1), (213, "F", 9, 1), (213, "R", 22, 1))
LW_LOCK_PRZT = (195, 196, 197, 198)   # (s328 lwtears2) bdx obj_scatter_prize ids of the lock (sora_boss_lw5.h HL_LW5_PRZT0 + row)
# (s328 lwsh) SUPER_HARD's mset triggers (runtime/sora_boss_lw2.h HL_LW2_F_*, in that order): atk_knuckle_combo's 203 trigger 1, then
# atk_super_sword's motions: 214 / 216 trigger 1, 217 ranges 1 / 2 / 3 + trigger 1, 218 / 219 / 220 range 1 + trigger 1, 223 trigger 1,
# 224 range 2 + trigger 1
LW_SH_FRAMES = ((203, "F", 9, 1), (214, "F", 9, 1), (216, "F", 9, 1), (217, "R", 16, 1), (217, "R", 17, 1), (217, "R", 18, 1),
                (217, "F", 9, 1), (218, "R", 16, 1), (218, "F", 9, 1), (219, "R", 16, 1), (219, "F", 9, 1), (220, "R", 16, 1),
                (220, "F", 9, 1), (223, "F", 9, 1), (224, "R", 17, 1), (224, "F", 9, 1))
LW_SH_TURN = tuple(range(214, 225))   # (s328 lwsh) the desperation's motions: their range triggers 22 = HL_LW2_TURN
# (s324 dttears) Dark Thorn's other numbers: the structural ids / names stay here (LoK's choices), the values come from KH2
DT_ROOM_ATKP = (535, 536)        # the throw's wall hit, the chandelier spin (B_BB110 bdx attack_new)
DT_BTLV = (0, 5, 4)              # btlv row 0 (flag 2071): world 5 Beast's Castle, world 4 Hollow Bastion (LoK HL_DT_KH2_LV / _FIRST)
DT_BONS = (3, 1)                 # bons reward 3 (BB05_MS104B's msn byte 0x0D), character 1 = Sora (LoK BSS_REW)
DT_ARD = ("kh2_fourth", "original", "ard", "us", "bb05.ard")
DT_SPAWN = ("b_41", 0x162)       # Dark Thorn's fight's btl program spawn (objentry 0x162 = B_BB110)
DT_CHAND = ("m_54", 0x284)       # the chandelier's map program spawn (objentry 0x284 = F_BB050)
DT_TRIG = ((207, 9), (206, 9))   # B_BB110 obj_motion_check_trigger(1) = frame trigger 9: the spin's attack starts / the ride starts
CH_TRIG = (203, 12)              # F_BB050 trigger 4 (frame trigger 12) on its atk_boss_spin: the spin's attack ends
# Sora's atkp rows LoK's revenge table reads (sw-a41 runtime/sora_boss_core.h HL_DT_RV: the ids of sora_airhold.h AH_ATKP +
# sora_drive.h DG_DRAIN, 214; LoK keeps the non-zero +0x2A bytes in id order)
DT_RV_IDS = (30, 31, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 147, 170, 171, 172, 175, 176, 177, 178, 179, 180, 187, 189,
             190, 191, 192, 197, 198, 199, 200, 201, 202, 203, 204, 227, 228, 237, 238, 248, 250, 456, 457, 458, 459, 460, 474, 475,
             476, 477, 478, 479, 480, 502, 526, 527, 528, 529, 530, 531, 532, 533, 534, 538, 542, 543, 544, 545, 546, 547, 548, 549,
             550, 551, 552, 553, 554, 555, 556, 574, 576, 578, 658, 667, 668, 669, 854, 876, 890, 909, 911, 912, 915, 916, 917, 927,
             963, 967, 968, 975, 1007, 1059, 1060, 1061, 1062, 1063, 1065, 1066, 1076, 1077, 1078, 1096, 1097, 1098, 1099, 1100,
             1101, 1131, 1252, 1254, 1255, 1256, 1257, 1281, 1282, 1356, 1366, 1368, 1369, 1370, 1390, 1391, 1392, 1393, 1394, 1395,
             1396, 1397, 1398, 1399, 1400, 1401, 1402, 1403, 1404, 1405, 1406, 1407, 1408, 1409, 1410, 1411, 1412, 1413, 1414, 1415,
             1416, 1417, 1418, 1419, 1420, 1421, 1422, 1423, 1424, 1425, 1426, 1427, 1428, 1429, 1456, 1457, 1458, 1581, 1582, 1583,
             1607, 1608, 1737, 1857, 1858, 1859, 1860, 1861, 1862, 1866, 1867, 1869, 1870, 1871, 1872, 1877, 1878, 1879, 1882, 1883,
             1884, 1885, 1886, 1887, 1888, 1889, 1890, 1891, 1892, 1893, 1894, 1895, 1896, 1897, 1898, 1899, 1901, 1903)
ATKP_F = "<HHBBHBBBBHHHBBBBHIIHBbBBHBBBBBBBB"   # 48 bytes (OpenKH Battle Atkp)
ATKP_RV = 27                     # (s324 dttears) the field at +0x2A (the revenge add; +0x29 = DriveDrain, index 26)
COLL_OBJ, COLL_ATTACK, COLL_GUARD = 1, 6, 13
ORIGIN = 0x4000   # (coll bone: the obj's origin = its feet)
PAX_TYPE = 0x12


def die(msg):
    raise SystemExit("hl_bake: " + msg)


def bar(b, what):
    if b[:3] != b"BAR":
        die("%s is not a BAR file" % what)
    n = struct.unpack_from("<I", b, 4)[0]
    out = []
    for i in range(n):
        t = struct.unpack_from("<H", b, 16 + 16 * i)[0]
        name = b[16 + 16 * i + 4:16 + 16 * i + 8].rstrip(b"\0").decode("latin1")
        off, ln = struct.unpack_from("<II", b, 16 + 16 * i + 8)
        out.append((t, name, off, ln))
    return out


def read(path):
    if not os.path.isfile(path):
        die("missing %s" % path)
    with open(path, "rb") as f:
        return f.read()


def battle(kh2):
    d = read(os.path.join(kh2, *BATTLE))
    e = {name: (off, ln) for _t, name, off, ln in bar(d, "00battle.bin")}
    for k in ("atkp", "enmp", "przt", "btlv", "bons"):
        if k not in e:
            die("00battle.bin has no '%s'" % k)
    atkp = {}
    off = e["atkp"][0]
    n = struct.unpack_from("<II", d, off)[1]
    for i in range(n):
        r = struct.unpack_from(ATKP_F, d, off + 8 + 48 * i)
        atkp.setdefault((r[1], r[0]), r)   # (Id, SubId) -> row (the first one)
    enmp = {}
    off = e["enmp"][0]
    n = struct.unpack_from("<II", d, off)[1]
    for i in range(n):
        r = struct.unpack_from("<46H", d, off + 8 + 92 * i)
        enmp.setdefault(r[0], r)
    przt = {}
    off = e["przt"][0]
    n = struct.unpack_from("<II", d, off)[1]
    for i in range(n):
        o = off + 8 + 24 * i
        przt.setdefault(struct.unpack_from("<H", d, o)[0], d[o:o + 24])
    # (s324 dttears) btlv: u32 ver, u32 n, 32-byte rows (id i32, progress flag i32, 24 world levels u8); bons: u32 ver, u32 n,
    # 16-byte rows (reward u8, character u8, HP u8, MP u8, Drive u8, item / accessory / armor slots u8 x3, item1 u16, item2 u16, u32)
    btlv = {}
    off = e["btlv"][0]
    n = struct.unpack_from("<II", d, off)[1]
    for i in range(n):
        o = off + 8 + 32 * i
        btlv.setdefault(struct.unpack_from("<i", d, o)[0], d[o + 8:o + 32])
    bons = {}
    off = e["bons"][0]
    n = struct.unpack_from("<II", d, off)[1]
    for i in range(n):
        r = struct.unpack_from("<BBBBBBBBHHI", d, off + 8 + 16 * i)
        bons.setdefault((r[0], r[1]), r)
    return atkp, enmp, przt, btlv, bons


def triggers(mset):
    """-> [(slot, kind 'R' / 'F', start or frame, end or None, id, params)] in mset order"""
    out = []
    for slot, (t, _name, off, ln) in enumerate(bar(mset, "mset")):
        if t != 17 or ln < 16:
            continue
        sub = mset[off:off + ln]
        for (t2, _n2, o2, l2) in bar(sub, "mset motion"):
            d = sub[o2:o2 + l2]
            if t2 != 16 or len(d) < 4:
                continue
            nr, nf, foff = struct.unpack_from("<BBH", d, 0)
            p = 4
            for _k in range(nr):
                s, e, trg, ps = struct.unpack_from("<hhBB", d, p)
                p += 6
                pr = struct.unpack_from("<%dh" % ps, d, p)
                p += 2 * ps
                out.append((slot, "R", s, e, trg, list(pr)))
            p = foff if foff else p
            for _k in range(nf):
                f, trg, ps = struct.unpack_from("<hBB", d, p)
                p += 4
                pr = struct.unpack_from("<%dh" % ps, d, p)
                p += 2 * ps
                out.append((slot, "F", f, None, trg, list(pr)))
    return out


def coll(mdlx):
    for t, _name, off, ln in bar(mdlx, "mdlx"):
        if t == 23:
            d = mdlx[off:off + ln]
            return [struct.unpack_from("<BBhBBhhhhhhh", d, 4 + 20 * k) for k in range((len(d) - 4) // 20)]
    die("the model has no collision table")


def pax(aus):
    for t, _name, off, _ln in bar(aus, "a.us"):
        if t == PAX_TYPE:
            n = struct.unpack_from("<I", aus, off + 8)[0]
            out = []
            for i in range(n):
                at = off + 0x10 + 0x50 * i
                se = struct.unpack_from("<i", aus, at + 0x18)[0]
                out.append([struct.unpack_from("<H", aus, at + 2)[0], struct.unpack_from("<h", aus, at + 6)[0],
                            struct.unpack_from("<I", aus, at + 0x10)[0], se if se > 0 else 0])
            return out
    die("the a.us has no PAX entry")


def atkp_row(r):
    # [id, power, react, refl, type, element, interval, sub] = the core's HlAtkp
    return [r[1], r[4], r[7], r[15], r[2], r[6], r[24], r[0]]


def kind_tables(kh2, name, bt):
    obj, enmp_id, przt_id, _slots = KINDS[name]
    atkp, enmp, przt = bt[:3]
    base = os.path.join(kh2, *OBJ_DIR.get(name, OBJ), obj)
    trig = triggers(read(base + ".mset"))
    rows = coll(read(base + ".mdlx"))
    if enmp_id not in enmp:
        die("00battle.bin has no enmp %d (%s)" % (enmp_id, obj))
    if przt_id and przt_id not in przt:
        die("00battle.bin has no przt %d (%s)" % (przt_id, obj))
    e = enmp[enmp_id]
    pz = przt[przt_id] if przt_id else bytes(24)   # (s324 dttears: przt 0 = none, Dark Thorn's: no prize)
    k = {"obj": obj, "enmp": enmp_id, "przt": przt_id, "hp_pct": e[2], "max_dmg": e[34], "min_dmg": e[35], "exp_pct": e[43],
         "prize": list(pz[2:11])}
    # attack windows: range triggers 10 / 33 in mset order; 33's third param = the atkp SubId when that row exists (LoK's rows)
    win, used = [], []
    for slot, rf, s, en, trg, pr in trig:
        if rf != "R" or trg not in (10, 33) or len(pr) < 2:
            continue
        if name in WIN_SLOTS and slot not in WIN_SLOTS[name]:
            continue
        sub = pr[2] if trg == 33 and len(pr) > 2 and (name in WIN_SUB_ALWAYS or (pr[0], pr[2]) in atkp) else 0
        if name in RAW_SUB:   # (s325 lwtears) LoK lw1: the third param as the SubId; its atkp row = (id, sub) or else (id, 0)
            sub = pr[2] if trg == 33 and len(pr) > 2 else 0
        win.append([slot, s, 9999 if en == -1 else en, pr[0], pr[1], sub])
        used.append((pr[0], sub if (pr[0], sub) in atkp else 0))
    if not win:
        die("%s.mset has no attack window" % obj)
    stages = WIN_STAGES.get(name)
    # (s327 seplw) a window's stage = its slot's WIN_STAGES tuple; the script attack's slot (in none) = after them all
    stage_of = (lambda slot: next((i for i, st in enumerate(stages) if slot in st), len(stages))) if stages else (lambda slot: 0)
    if name in RAW_SUB:   # (s327 seplw: each stage's windows after the one before, LoK lw2)
        win.sort(key=lambda w: (stage_of(w[0]), w[0], w[1]))
    sa = SCRIPT_ATK.get(name)
    if sa:   # (s327 seplw, LoK lw4) the script attack's rows after every mset window
        fr = [(s, en) for sl, rf, s, en, trg, _p in trig if sl == sa["slot"] and rf == "R" and trg == sa["trig"]]
        if len(fr) != 1:
            die("%s.mset motion %d: %d range triggers of type %d, not 1" % (obj, sa["slot"], len(fr), sa["trig"]))
        sg = max(r[0] for r in rows) + 1
        for j, a_id in enumerate(sa["atkp"]):
            win.append([sa["slot"], fr[0][0], 9999 if fr[0][1] == -1 else fr[0][1], a_id, sg, j])
            used.append((a_id, 0))
    if name in WIN_SORT:   # (s325 sephtears)
        win.sort(key=lambda w: (w[0] < 200, w[0], w[1]))
        used = [(w[3], w[5] if (w[3], w[5]) in atkp else 0) for w in win]
    k["win"] = win
    # the shockwave: the slam motion's start-effect frame trigger (the bdx makes its attack: atkp / sizes stay the core's)
    k["shock"] = None
    if name in SHOCK_SLOT:
        st = [(slot, f, pr[0]) for slot, rf, f, _e, trg, pr in trig if rf == "F" and trg == 1 and slot == SHOCK_SLOT[name] and pr]
        if len(st) != 1:
            die("%s.mset motion %d: %d start-effect triggers, not 1" % (obj, SHOCK_SLOT[name], len(st)))
        k["shock"] = list(st[0])
    # the GUARD row (always on: Large Body), the ATTACK spheres as LoK reads them
    guards = [r for r in rows if r[3] == COLL_GUARD]
    if len(guards) > 1:
        die("%s.mdlx: %d GUARD rows" % (obj, len(guards)))
    g = guards[0] if guards else None
    k["guard_atkp"] = g[2] if g else 0
    k["guard"] = [g[0], g[5], g[6], g[7], g[8], g[10]] if g else [0, 0, 0, 0, 0, 0]
    rule = LOK_SPH[name]
    att = [r for r in rows if r[3] == COLL_ATTACK]
    gstage = {}
    if rule.get("win_groups"):   # (s325 lwtears) only the groups his windows use (s327 seplw: in the stage order of their windows)
        for w in win:
            gstage.setdefault(w[4], stage_of(w[0]))
        att = [r for r in att if r[0] in gstage]
    sph, kh2s, cyl = [], [], []
    for r in sorted(att, key=lambda r: (gstage.get(r[0], 0), r[0])):   # (stable: KH2's order within a group)
        gr, bone, x, y, z, rad = r[0], r[5], r[6], r[7], r[8], r[10]
        kh2s.append([gr, bone, x, y, z, rad])
        if (rule.get("cyl") or (rule.get("cyl_origin") and bone == ORIGIN)) and r[4] == 0:   # (s324 dttears) LoK HlCyl: group, ph, r, h
            cyl.append([gr, r[9], r[10], r[11]])
            continue
        if r[4] == 0 and rule["drop_shape0"].get(gr) == bone:
            continue
        if gr in rule["zero_off"]:
            x = y = z = 0
        if (rule.get("cyl") or rule.get("origin_ph")) and bone == ORIGIN:   # (s324 dttears) LoK: a sphere on the obj origin = (x, ph, z)
            y = r[9]
        sph.append([gr, bone, x, y, z, rad])
    if sa:   # (s327 seplw, LoK lw4) the script attack's sphere: on his origin, its radius
        sph.append([sg, ORIGIN, 0, 0, 0, sa["r"]])
    k["sph"], k["sph_kh2"] = sph, kh2s
    if rule.get("cyl") or rule.get("cyl_origin"):
        k["cyl"] = cyl
    # its OBJ sphere on the obj origin (the body push: LoK sora_heartless.h HL_OBJ_R)
    objr = [r[10] for r in rows if r[3] == COLL_OBJ and r[5] == ORIGIN]
    if not objr:
        die("%s.mdlx has no OBJ row on its origin" % obj)
    k["obj_r"] = objr[0]
    # atkp rows: the windows' (non-guard first, in window order), the slam's (SLAM_ATKP: its bdx attack_new(13), the core's
    # compiled HlShock atkp), the guard rows last (LoK's row order)
    ids = []
    for key in used:
        if key not in ids:
            ids.append(key)
    for x in EXTRA_ATKP.get(name, ()):
        if (x, 0) not in ids:
            ids.append((x, 0))
    if name in SORT_ATKP:   # (s327 seplw: by stage, then id; the script attack's rows last, LoK lw2 / lw4)
        st_id = {}
        for w in win:
            st_id.setdefault((w[3], w[5] if (w[3], w[5]) in atkp else 0), stage_of(w[0]))
        ids.sort(key=lambda i: (st_id.get(i, 0), i))
    if k["shock"] and (SLAM_ATKP, 0) not in ids:
        ids.append((SLAM_ATKP, 0))
    if k["guard_atkp"]:
        ids.append((k["guard_atkp"], 0))
    norm = [i for i in ids if (i in atkp and atkp[i][2] != 2)]
    grd = [i for i in ids if (i in atkp and atkp[i][2] == 2)]
    miss = [i for i in ids if i not in atkp]
    if miss:
        die("00battle.bin has no atkp %s (%s)" % (miss, obj))
    k["atkp"] = [atkp_row(atkp[i]) for i in norm + grd]
    # the PAX records (effects + their SE) and, for the Shadow, its mset play-SE frame triggers (LoK HL_SE_TRIG)
    px = pax(read(base + ".a.us")) if name not in NO_PAX else []
    k["pax"] = px
    dead = [p for p in px if p[0] == 2]
    k["death_se"] = dead[0][3] if dead and name not in NO_DEATH_SE else 0
    k["se_trig"] = [[slot, f, pr[0] * 1000 + pr[1]] for slot, rf, f, _e, trg, pr in trig if rf == "F" and trg == 8 and len(pr) > 1] \
        if name == "shadow" else []
    if name == "dthorn":
        k.update(dthorn_tables(kh2, bt, trig))
    if name == "lwill":
        k.update(lwill_tables(bt, trig, e))
    if name == "seph":   # (s325 sephtears)
        k.update(_seph().seph_tables(sys.modules[__name__], kh2, bt, trig, e))
    return k


def _seph():
    """(s325 sephtears) hl_bake_seph.py next to this file, by path (the installer's -E -P puts no script folder on sys.path)"""
    import importlib.util
    sp = importlib.util.spec_from_file_location("hl_bake_seph", os.path.join(os.path.dirname(os.path.abspath(__file__)), "hl_bake_seph.py"))
    m = importlib.util.module_from_spec(sp)
    sp.loader.exec_module(m)
    return m


def frame_trig(trig, slot, typ, what):
    f = [fr for s, rf, fr, _e, t, _p in trig if rf == "F" and s == slot and t == typ]
    if len(f) != 1:
        die("%s motion %d: %d frame triggers of type %d, not 1" % (what, slot, len(f), typ))
    return f[0]


def ard_spawn(ard, prog, objid):
    """bb05.ard program prog (OpenKH SpawnPoint: i32 type, i32 n; 0x2c-byte headers with the entity count at +4, 0x40-byte
    entities: objentry u32, pos f32 x3) -> the position of its entity objid"""
    for _t, name, off, ln in bar(ard, "bb05.ard"):
        if name != prog:
            continue
        d = ard[off:off + ln]
        n = struct.unpack_from("<i", d, 4)[0]
        p = 8
        for _s in range(n):
            ne = struct.unpack_from("<h", d, p + 4)[0]
            q = p + 0x2c
            for _e in range(ne):
                if struct.unpack_from("<I", d, q)[0] == objid:
                    return struct.unpack_from("<3f", d, q + 4)
                q += 0x40
            break   # (the first spawn point holds it: LoK's read)
        die("bb05.ard %s has no entity 0x%x" % (prog, objid))
    die("bb05.ard has no program %s" % prog)


def dthorn_tables(kh2, bt, trig):
    """(s324 dttears) Dark Thorn's numbers past the Heartless fields (LoK boss1-3)"""
    atkp, _e, _p, btlv, bons = bt
    k = {}
    k["turn"] = [[s, a, e] for s, rf, a, e, t, _p in trig if rf == "R" and t == 22]
    k["rv"] = [[i, atkp[(i, 0)][ATKP_RV]] for i in DT_RV_IDS if (i, 0) in atkp and atkp[(i, 0)][ATKP_RV]]
    miss = [i for i in DT_RV_IDS if (i, 0) not in atkp]
    if miss:
        die("00battle.bin has no atkp %s (Sora's rows)" % miss)
    for i in DT_ROOM_ATKP:
        if (i, 0) not in atkp:
            die("00battle.bin has no atkp %d" % i)
    k["room_atkp"] = [atkp_row(atkp[(i, 0)]) for i in DT_ROOM_ATKP]
    row, w_lv, w_first = DT_BTLV
    if row not in btlv:
        die("00battle.bin btlv has no row %d" % row)
    k["lv"] = [btlv[row][w_lv], btlv[row][w_first]]
    if DT_BONS not in bons:
        die("00battle.bin bons has no reward %d for character %d" % DT_BONS)
    b = bons[DT_BONS]
    k["bons"] = [b[2], b[3], b[4], b[8], b[9]]   # Max HP / MP / Drive ups, item1, item2
    ard = read(os.path.join(kh2, *DT_ARD))
    sp = ard_spawn(ard, *DT_SPAWN)
    ch = ard_spawn(ard, *DT_CHAND)
    chm = triggers(read(os.path.join(kh2, *OBJ, MODEL_ONLY["chand"][0]) + ".mset"))
    # room: spawn distance (-z), the chandelier's height (-y, KH2 y down), the spin on / off, the ride's start
    k["room"] = [int(round(-sp[2])), int(round(-ch[1])), frame_trig(trig, *DT_TRIG[0], "B_BB110.mset"),
                 frame_trig(chm, *CH_TRIG, "F_BB050.mset"), frame_trig(trig, *DT_TRIG[1], "B_BB110.mset")]
    return k


def lwill_tables(bt, trig, e):
    """(s325 lwtears) Lingering Will's numbers past the Heartless fields (LoK lw1: runtime/sora_boss_lw.h + sora_bosssave.h)"""
    bons = bt[4]
    k = {"lv": e[1], "elem": list(e[36:43])}   # enmp 244: level, the 7 element bytes (OpenKH Enmp: 36..42 after Max / Min damage)
    if LW_BONS not in bons:
        die("00battle.bin bons has no reward %d for character %d" % LW_BONS)
    b = bons[LW_BONS]
    k["bons"] = [b[2], b[3], b[4], b[8], b[9]]   # Max HP / MP / Drive ups, item1, item2
    fr = []
    for slot, rf, typ, n in LW_FRAMES:
        got = [(s, en) for sl, r, s, en, t, _p in trig if sl == slot and r == rf and t == typ]
        if len(got) != n:
            die("B_EX420.mset motion %d: %d %s triggers of type %d, not %d" % (slot, len(got), rf, typ, n))
        for s, en in got:
            fr += [s] if rf == "F" else [s, en]
    k["frames"] = fr   # (161 t16 start / end, 161 t9, 201 x3, 202, 203 t16 / t17 / t18: HL_LW_F_* order)
    k["rod"] = mset_frames(trig, LW_ROD_FRAMES)   # (s328 lwtears2: 213 t16 start / end, t9, t22 start / end: HL_LW4_F_* order)
    przt = bt[2]
    lk = [e[3]]   # enmp 244 health[1] (OpenKH Enmp Health[32] at 2..33: [0] = HP %, [1] = gauge 1's)
    for i in LW_LOCK_PRZT:
        if i not in przt:
            die("00battle.bin has no przt %d (B_EX420's command lock)" % i)
        lk += list(przt[i][2:11])   # (the same 9 bytes as a kind's "prize")
    k["lock"] = lk
    k["sh"] = mset_frames(trig, LW_SH_FRAMES)   # (s328 lwsh: HL_LW2_F_* order)
    k["sh_turn"] = sorted([s, a, 9999 if en == -1 else en] for s, rf, a, en, t, _p in trig
                          if rf == "R" and t == 22 and s in LW_SH_TURN)   # (s328 lwsh: HL_LW2_TURN, (slot, start) order)
    return k


def mset_frames(trig, want):
    """(slot, R / F, trigger type, how many in mset order) rows -> their frames ([start, end] per range, [frame] per frame trigger)"""
    fr = []
    for slot, rf, typ, n in want:
        got = [(s, en) for sl, r, s, en, t, _p in trig if sl == slot and r == rf and t == typ]
        if len(got) != n:
            die("B_EX420.mset motion %d: %d %s triggers of type %d, not %d" % (slot, len(got), rf, typ, n))
        for s, en in got:
            fr += [s] if rf == "F" else [s, en]
    return fr


def tables(kh2):
    bt = battle(kh2)
    return {"what": "KH2 Heartless numbers for Tears of the Keyblade (tools/sora/kh2bake/hl_bake.py), read from the player's "
                    "own KINGDOM HEARTS II FINAL MIX; the driver tools/sora/driver/sora_totk_heartless.h fills Legend of Kairi's "
                    "Heartless core with them", "format": FORMAT,
            "kinds": {n: kind_tables(kh2, n, bt) for n in KINDS}}


def write_json(doc, out):
    os.makedirs(out, exist_ok=True)
    p = os.path.join(out, JSON_NAME)
    s = json.dumps(doc, indent=1, sort_keys=True) + "\n"
    with open(p + ".tmp", "w", encoding="utf-8", newline="\n") as f:
        f.write(s)
    os.replace(p + ".tmp", p)
    return p, hashlib.sha256(s.encode()).hexdigest()


def models(kh2, out, sorabake, dotnet):
    """LoK steps/heartless.py _run, per kind: sorabake bake / model / pose (temp names, renamed after a clean exit)"""
    todo = [(n, v[0], v[3]) for n, v in KINDS.items()] + [(n, v[0], v[1]) for n, v in MODEL_ONLY.items()]
    for name, obj, slots in todo:
        base = os.path.join(kh2, *OBJ_DIR.get(name, OBJ), obj)
        env = dict(os.environ, SORABAKE_KH2=kh2, SORABAKE_MODEL=base + ".mdlx", SORABAKE_MSET=base + ".mset",
                   SORABAKE_KB_NOMESH="1", SORABAKE_KB_JOINT="0", SORABAKE_IDLE_SLOT="0", SORABAKE_FORM=name)
        if dotnet:
            env["DOTNET_ROOT"] = dotnet
        o = lambda k: os.path.join(out, "%s_%s.bin" % (name, k))
        work = os.path.join(out, "_work_" + name)
        os.makedirs(work, exist_ok=True)
        for cmd, outs, extra in (("bake", [o("motion"), os.path.join(work, "params.h")], []), ("model", [o("model")], []),
                                 ("pose", [o("pose")], slots.split())):
            tmps = [p + ".tmp" for p in outs]
            r = subprocess.run([sorabake, cmd] + tmps + extra, env=env, cwd=work, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
            if r.returncode or not all(os.path.isfile(t) for t in tmps):
                sys.stdout.write(r.stdout.decode("utf-8", "replace")[-2000:])
                die("sorabake %s for %s: exit %d" % (cmd, obj, r.returncode))
            for t, p in zip(tmps, outs):
                os.replace(t, p)
        print("hl_bake: %s (%s): model %d, motion %d, pose %d bytes" % (name, obj, os.path.getsize(o("model")),
                                                                         os.path.getsize(o("motion")), os.path.getsize(o("pose"))), flush=True)
        for f in os.listdir(work):
            os.remove(os.path.join(work, f))
        os.rmdir(work)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--kh2", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--sorabake")
    ap.add_argument("--dotnet")
    ap.add_argument("--tables-only", action="store_true")
    a = ap.parse_args(argv)
    doc = tables(a.kh2)   # (first: a missing file / row stops before any model is made)
    if not a.tables_only:
        if not a.sorabake or not os.path.isfile(a.sorabake):
            die("--sorabake %s is missing" % a.sorabake)
        os.makedirs(a.out, exist_ok=True)
        models(a.kh2, a.out, a.sorabake, a.dotnet)
    p, sha = write_json(doc, a.out)
    print("hl_bake: %s (%d kinds, sha256 %s)" % (p, len(doc["kinds"]), sha), flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
