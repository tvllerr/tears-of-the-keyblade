"""Tears of the Keyblade (s325 sephtears): KH2 Final Mix's Sephiroth (obj N_HB630, kh2_sixth) for hl_bake.py's "seph" kind, the
numbers Legend of Kairi's s324 seph1 / seph2 compile into runtime/sora_boss_seph.h / _seph2.h / sora_bosssave.h (Tears compiles
them with SORA_HL_HOST_TABLES = 0 and its driver fills them from the bake: the KH2FREE rule). Read from the player's own KH2:

  "lv"    the fight's BattleLevel (his enmp 140 row's level is 0 = the area's): kh2_fourth/original/ard/us/hb01.ard, entry "btl",
          the program whose Mission is HB01_MS601 (OpenKH AreaDataScript: u16 program id, u16 size, then commands u16 opcode,
          u16 param count, u32 params; opcode 0x15 Mission (id + 32-byte name), 0x1E BattleLevel)
  "elem"  enmp 140's seven element bytes (physical, fire, blizzard, thunder, dark, light, general: LoK HL_SP_ELEM)
  "bons"  00battle bons reward 35 (HB01_MS601's msn byte 0x0D), Sora's row: Max HP / MP / Drive ups + 2 items (LoK BSS_REW)
  "mset"  the frames of his mset triggers his acts read (LoK HL_SP_M, in sora_boss_seph.h's HLSPM order, below)
  "rvs"   [slot, frame] of every motion with the engine's revenge trigger (frame trigger 28; LoK hl_sp_rv_slot)
The structural ids (the obj, the room, the mission name, the program's opcodes, the motion slots / trigger types each act reads)
are the code's, as hl_bake.py's other kinds; every number in the JSON comes from the player's files.
"""
import os
import struct

SEPH_ARD = ("kh2_fourth", "original", "ard", "us", "hb01.ard")
SEPH_MISSION = b"HB01_MS601"
SEPH_BONS = (35, 1)           # bons reward 35 (HB01_MS601 byte 0x0D), character 1 = Sora (LoK BSS_REW row "seph")
OP_MISSION, OP_LEVEL = 0x15, 0x1E
# (name, slot, 'R' range / 'F' frame, trigger type, first param or None, which: 's' start / 'e' end / 'f' frame, nth match)
# = sora_boss_seph.h HLSPM_* order (LoK seph1 / seph2's frame literals, V N_HB630.trig.txt)
MSET = (
    ("SPIN_A0", 201, "R", 16, None, "s", 0), ("SPIN_A1", 201, "R", 16, None, "e", 0),   # atk_spin_slash's range 1, 59..70
    ("SPIN_B0", 201, "R", 16, None, "s", 1), ("SPIN_B1", 201, "R", 16, None, "e", 1),   #   and 97..108
    ("UP_R1", 202, "R", 16, None, "e", 0), ("UP_T", 202, "F", 9, None, "f", 0),         # atk_upper: range 1 0..20, trigger @50
    ("AIR_R1", 203, "R", 16, None, "e", 0), ("AIR_R2", 203, "R", 17, None, "e", 0),     # atk_air_slash: range 1 / 2 ends (30 / 100)
    ("AIR_T", 203, "F", 9, None, "f", 0),                                                #   trigger @108
    ("SPLIT_TURN", 204, "R", 22, None, "e", 0),                                          # atk_split_flash: turn 0..57,
    ("SPLIT_R0", 204, "R", 16, None, "s", 0), ("SPLIT_R1", 204, "R", 16, None, "e", 0),  #   range 1 49..57
    ("POW_T", 231, "F", 9, None, "f", 0),                                                # power_up's aura @160
    ("ANG_R0", 205, "R", 23, 1, "s", 0), ("ANG_R1", 205, "R", 23, 1, "e", 0),            # the Heartless Angel's rise 8..53,
    ("ANG_T", 205, "F", 9, None, "f", 0),                                                #   its trigger @190
    ("FLARE_T", 206, "F", 9, None, "f", 0),                                              # Shadow Flare's spawner @25
    ("MET_T", 208, "F", 9, None, "f", 0),                                                # Meteor's rocks @104
    ("FW_OFF_T", 217, "F", 9, None, "f", 0),                                             # the fire wall's end: the pull off @60
)
RV_TRIG = 28


def battle_level(h, kh2):
    ard = h.read(os.path.join(kh2, *SEPH_ARD))
    for _t, name, off, ln in h.bar(ard, "hb01.ard"):
        if name != "btl":
            continue
        d, p = ard[off:off + ln], 0
        while p + 4 <= len(d):
            pid, size = struct.unpack_from("<HH", d, p)
            if pid == 0xFFFF or size < 4:
                break
            q, end, mission, level = p + 4, p + size, None, None
            while q + 4 <= end:
                op, n = struct.unpack_from("<HH", d, q)
                if op == OP_MISSION and n >= 2:
                    mission = d[q + 8:q + 4 + 4 * n].split(b"\0")[0]
                elif op == OP_LEVEL and n == 1:
                    level = struct.unpack_from("<I", d, q + 4)[0]
                q += 4 + 4 * n
            if mission == SEPH_MISSION:
                if not level:
                    h.die("hb01.ard: the %s program has no BattleLevel" % SEPH_MISSION.decode())
                return level
            p += size
        h.die("hb01.ard has no program with Mission %s" % SEPH_MISSION.decode())
    h.die("hb01.ard has no btl entry")


def mset_frames(h, trig):
    out = []
    for name, slot, rf, typ, p0, which, nth in MSET:
        m = [(s, e) for sl, r, s, e, t, pr in trig if sl == slot and r == rf and t == typ and (p0 is None or (pr and pr[0] == p0))]
        if len(m) <= nth:
            h.die("N_HB630.mset motion %d: no %s trigger %d #%d (%s)" % (slot, rf, typ, nth, name))
        s, e = m[nth]
        v = e if which == "e" else s
        if v is None or v < 0:
            h.die("N_HB630.mset motion %d trigger %d: no end frame (%s)" % (slot, typ, name))
        out.append(v)
    return out


def seph_tables(h, kh2, bt, trig, enmp_row):
    _atkp, _enmp, _przt, _btlv, bons = bt
    k = {"lv": battle_level(h, kh2), "elem": list(enmp_row[36:43]), "mset": mset_frames(h, trig)}
    if SEPH_BONS not in bons:
        h.die("00battle.bin bons has no reward %d for character %d" % SEPH_BONS)
    b = bons[SEPH_BONS]
    k["bons"] = [b[2], b[3], b[4], b[8], b[9]]
    k["rvs"] = sorted({(s, f) for s, rf, f, _e, t, _p in trig if rf == "F" and t == RV_TRIG})
    k["rvs"] = [list(x) for x in k["rvs"]]
    if not k["rvs"]:
        h.die("N_HB630.mset has no revenge trigger %d" % RV_TRIG)
    return k
