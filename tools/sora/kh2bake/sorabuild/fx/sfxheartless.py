#!/usr/bin/env python3
"""(s324 heartless2) the KH2 Shadow's sounds (obj M_EX020, KH2 se bank 201): APPENDED rows of an EXISTING sfx.bin ('SKSF' v1).
Every older sound / trigger / vtbl / choice / name / hit row and the old PCM stay byte-identical (checked at the end, like
sfxparty2.py), so every other sound keeps its index (multiplayer sends pack indexes; the Shadow is single player only anyway).

  python -E -P sfxheartless.py --kh2 <KH2 extract> <in sfx.bin> <out sfx.bin>

Source = the player's own KH2: <kh2>/kh2_*/original/se/se201.win32.scd (found like the sound recipe: kh2snd.find_scd), decoded
here (MS ADPCM, fx/mkextra.py) - the bank is in no sound recipe (no Sora / party file uses it), so no recipe change.
KH2 FACTS (recon/s324/S324_HELPER_HEARTLESS0.md 1.8 + S324_HELPER_HEARTLESS2.md, KH2Extract + KH2 FM exe):
  * A KH2 sound id is bank * 1000 + the SCD sound entry (kh2snd.py).
  * M_EX020.mset frame trigger 8 (play SE, id = p1 x 1000 + p2): 201020 on motion 201 @30 and 202 @50 (the claws),
    201021 on motion 3 @30.
  * The death: the bdx dead act starts the obj's own effect element 2 (obj_effect_start_bind(s0, 2, ...)); re:0x2C6B30 picks the
    PAX record whose u16 id (+0x02) == 2 (VERIFIED: the loop compares puVar7[1] with the asked id) = M_EX020.a.us PAX record 0, whose
    SE field (+0x18) is 201019 = the sound that effect plays.
Pack rows (names, sora_heartless.h plays them by name; a pack without the marker = no Shadow sound, the DLL stays silent):
  hl_shadow_se<id>   201019 (death), 201020 (claw), 201021 (motion 3)
  hl_shadow_sfx_v1   marker (= the death sound)
A pack that has the marker already is written back unchanged (rows not doubled); one with some names but no marker stops the run.

(s324 heartless3) GROUPS: one per kind, each its own marker, appended in this order (shadow, soldier, lbody); a group whose marker is
in the pack already is skipped (so the live heartless2 pack gets only the two new groups, and its old rows stay byte-identical).
  Soldier (obj M_EX010, bank 200 + the common bank 000; KH2 FACTS read this stage from KH2Extract, sb/s324/heartless3/motinfo.py +
  pax.py): mset frame trigger 8 = 200021 (blow landings 17 / 19), 200022 (appear 44 @30); its PAX records' SE (+0x18) for the
  effects its acts start: id 0 = 105 (appear), 1 = 106 (leave), 2 = 109 (dead), 5 = 200017 (204 jump attack), 6 = 200020 (203 spin
  kick); marker hl_soldier_sfx_v1 (= 109).
  Large Body (obj M_EX050, bank 202 + 000): trigger 8 = 202021 .. 202032 (12 sounds: steps, sweeps, curl, slam, dash, landings, ...);
  PAX SE: 0 = 105, 1 = 106, 2 = 110 (dead), 14 = 202019 (the slam); records 5 / 8 / 11 / 15 (202016 / 202017 / 202020 / 202018) are
  started by no act we run: left out. Marker hl_lbody_sfx_v1 (= 110).
  Rows: hl_<kind>_se<id>. sora_heartless.h plays trigger-8 sounds from the bake's own frame triggers and PAX sounds with their effect.
  (s324 boss1) Dark Thorn (obj B_BB110, KH2 bank 241 = se241.win32.scd): trigger 8 on the motions its acts play = 241031 (grab 201
  @40, 202 @1), 241032 (203), 241033 (204), 241039 (205 @36), 241040 (208 @14), 241041 (roar 231 @58), 241042 (idle 0 @70), 241043 /
  241046 (run 2), 241044 (3 / steps), 241045 (5 / 17 / steps); PAX SE of the effects it starts: 1 = 241017 (orb puddle), 8 = 241024
  (roar), 21 = 241026 (rush), 29 = 241027 (round), 33 = 241028 (jump attack), 47 = 241018 (call_dark_zako). Marker hl_dthorn_sfx_v1
  (= 241041, the roar).
  (s324 seph2) KH2 FM Sephiroth (obj N_HB630, kh2_sixth; bank 363 = se363.win32.scd, MS ADPCM): trigger 8 on his motions = 363040 ..
  363045 (1 / 2 / 3 / 5 / 17 / 19: steps, runs, landings) and 363050 .. 363057 (slides 161 / 162, spin slash 201, upper 202, air slash
  203, split 204, power_up 231); PAX SE of the effects he starts: 1 = 363016 (warp), 2 = 363017 (a Shadow Flare orb), 4 = 363019 (a
  fire wall pillar), 19 = 363022 (Heartless Angel 205 @10), 20 = 363023 / 21 = 363024 (Heartless Angel on Sora), 33 = 363025 (a
  meteor rock; a sequence sound: its first track, as every row here), 34 = 363026 (its impact), 36 = 363027 (the meteor cast), 63 =
  363030 (power_up 231 @60). Marker hl_seph_sfx_v1 (= 363016).
  + his VOICE lines (the first kind with voices): voice/us/battle/sephiroth.win32.scd, Ogg Vorbis 48 kHz mono, decoded with the
  kit's pinned vgmstream-cli (--vgmstream, else sounds/bin; build_sounds.find_vgmstream); a voice id = the SCD sound entry (as
  chickfx.py's vsb_voice rows): mset frame trigger 13 (vsb_voice, p1 = voice id) on his motions = 0 1 4 5 (damage / blow 10..21),
  6 8 9 (201), 10 (202), 8 9 10 (203), 15 (204), 20 (205), 13 (206), 11 (207), 16 19 (208), 27 (218), 18 (231); his script's
  obj_voice(obj, id, ...) = 24 (battle_start L11024), 28 (move_walk_target L9279, every 5th walk), 29 (the damage act's first
  phase change), 32 (dead L12569). Rows hl_seph_v<id>.
"""
import argparse
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "sounds", "mine"))
import mkextra  # noqa: E402
import kh2snd  # noqa: E402

SES = [201019, 201020, 201021]   # see the KH2 FACTS above
MARKER = ("hl_shadow_sfx_v1", 201019)
# (s324 heartless3) (kind, its sounds, (marker, marker sound)); the shadow row = SES / MARKER above, unchanged
GROUPS = [("shadow", SES, MARKER),
          ("soldier", [105, 106, 109, 200017, 200020, 200021, 200022], ("hl_soldier_sfx_v1", 109)),
          ("lbody", [105, 106, 110, 202019] + list(range(202021, 202033)), ("hl_lbody_sfx_v1", 110)),
          # (s324 boss1) Dark Thorn: see the docstring
          ("dthorn", [241017, 241018, 241024, 241026, 241027, 241028, 241031, 241032, 241033, 241039, 241040, 241041, 241042, 241043,
                      241044, 241045, 241046], ("hl_dthorn_sfx_v1", 241041)),
          # (s324 seph2) Sephiroth: see the docstring; the 4th field = his voice ids (VOICE_BANK % id)
          ("seph", [363016, 363017, 363019, 363022, 363023, 363024, 363025, 363026, 363027, 363030] + list(range(363040, 363046)) +
           list(range(363050, 363058)), ("hl_seph_sfx_v1", 363016),
           [0, 1, 4, 5, 6, 8, 9, 10, 11, 13, 15, 16, 18, 19, 20, 24, 27, 28, 29, 32])]
VOICE_BANK = {"seph": "voice/us/battle/sephiroth.win32.scd#%d"}


def load(path):
    d = open(path, "rb").read()
    magic, ver, ns, nt, nts, nv, nc, nn, nh, data_off, data_bytes, _ = struct.unpack_from("<4s11I", d, 0)
    if magic != b"SKSF" or ver != 1:
        sys.exit("%s: not an SKSF v1 sfx.bin" % path)
    return d, (ns, nt, nts, nv, nc, nn, nh, data_off, data_bytes)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--kh2", required=True)
    ap.add_argument("--vgmstream", default="", help="(s324 seph2) vgmstream-cli for Ogg Vorbis voices (default: the kit's sounds/bin)")
    ap.add_argument("--tmp", default="", help="(s324 seph2) scratch dir for decoded voices (default: <dst>.vo, deleted after)")
    ap.add_argument("src")
    ap.add_argument("dst")
    a = ap.parse_args()
    if os.path.abspath(a.src) == os.path.abspath(a.dst):
        sys.exit("refusing to overwrite the input")
    d, (ns, nt, nts, nv, nc, nn, nh, data_off, data_bytes) = load(a.src)
    o = 48
    sec_sounds = d[o:o + 72 * ns]; o += 72 * ns
    rest_n = 28 * nt + 4 * nts + 16 * nv + 8 * nc
    sec_rest = d[o:o + rest_n]; o += rest_n
    sec_names = d[o:o + 36 * nn]; o += 36 * nn
    sec_hits = d[o:o + 8 * nh]
    old_names = {sec_names[i * 36:i * 36 + 32].split(b"\0")[0].decode() for i in range(nn)}
    todo = []
    for grp in GROUPS:
        kind, ses, mark = grp[:3]
        vos = grp[3] if len(grp) > 3 else []
        want_names = ["hl_%s_se%d" % (kind, se) for se in ses] + ["hl_%s_v%d" % (kind, v) for v in vos] + [mark[0]]
        if mark[0] in old_names:
            miss = [n for n in want_names if n not in old_names]
            if miss:
                sys.exit("%s has %s but not %s: an older pack, rebuild from one without it" % (a.src, mark[0], miss))
            print("%s: the %s sounds are in it already (marker %s)" % (a.src, kind, mark[0]))
            continue
        half = [n for n in want_names if n in old_names]
        if half:
            sys.exit("%s already has %s but no %s: half packed, nothing written" % (a.src, half, mark[0]))
        todo.append((kind, ses, mark, vos))
    if not todo:
        with open(a.dst, "wb") as f:
            f.write(d)
        print("%s: every Heartless group is in it already: written back unchanged" % a.src)
        return

    keys = [sec_sounds[i * 72:i * 72 + 48].split(b"\0")[0].decode() for i in range(ns)]
    kidx = {k: i for i, k in enumerate(keys)}
    pcm = bytearray(d[data_off:data_off + data_bytes])
    cache = kh2snd.ScdCache(a.kh2)
    new_s, new_keys = bytearray(), []

    def want(se):
        key = kh2snd.se_key(se)
        if key in kidx:
            return kidx[key]
        rec = kh2snd.sound_record(cache, key)
        if not rec:
            sys.exit("KH2 sound %d (%s) is not a playable sound of the player's KH2: nothing written" % (se, key))
        if rec["codec"] != "adpcm":
            sys.exit("KH2 sound %d is %s (only MS ADPCM is decoded here): nothing written" % (se, rec["codec"]))
        ch, rate, ba, coefs, data = mkextra.scd_stream(os.path.join(a.kh2, rec["scd"]), rec["stream"])
        fr = mkextra.decode_msadpcm(ch, ba, coefs, data)
        n = len(fr) // (2 * ch)
        while len(pcm) % 4:
            pcm.append(0)
        new_s.extend(struct.pack("<48sIIfIII", key.encode()[:47], rate, ch, float(rec["volume"]), 1 if rec["_loop_flag"] else 0, len(pcm), n))
        pcm.extend(fr[:n * 2 * ch])
        kidx[key] = ns + len(new_keys)
        new_keys.append(key)
        print("  %s: %s stream %d, %d ch %d Hz, %d frames (%.2f s), volume %.2f" % (key, rec["scd"], rec["stream"], ch, rate, n, n / rate, rec["volume"]))
        return kidx[key]

    vgm, vtmp = [None], a.tmp or a.dst + ".vo"

    def want_voice(key):  # (s324 seph2) an Ogg Vorbis voice line, decoded by the pinned vgmstream-cli to a scratch wav
        import shutil
        import wave
        if key in kidx:
            return kidx[key]
        rec = kh2snd.sound_record(cache, key)
        if not rec:
            sys.exit("KH2 voice %s is not a playable sound of the player's KH2: nothing written" % key)
        if rec["codec"] == "adpcm":
            ch, rate, ba, coefs, data = mkextra.scd_stream(os.path.join(a.kh2, rec["scd"]), rec["stream"])
            fr = mkextra.decode_msadpcm(ch, ba, coefs, data)
        else:
            if vgm[0] is None:
                vgm[0] = kh2snd.bs.find_vgmstream(a.vgmstream or None)
                if not vgm[0]:
                    sys.exit("KH2 voice %s is Ogg Vorbis and no vgmstream-cli was found (--vgmstream / sounds/bin): nothing written" % key)
            wav = os.path.join(vtmp, "v%d.wav" % len(new_keys))
            kh2snd.bs.decode_vorbis(vgm[0], os.path.join(a.kh2, rec["scd"]), rec["subsong"], wav)
            with wave.open(wav, "rb") as w:
                if w.getsampwidth() != 2:
                    sys.exit("%s: vgmstream wrote %d-byte samples" % (key, w.getsampwidth()))
                ch, rate, fr = w.getnchannels(), w.getframerate(), w.readframes(w.getnframes())
            shutil.rmtree(vtmp, ignore_errors=True)
        n = len(fr) // (2 * ch)
        while len(pcm) % 4:
            pcm.append(0)
        new_s.extend(struct.pack("<48sIIfIII", key.encode()[:47], rate, ch, float(rec["volume"]), 1 if rec["_loop_flag"] else 0, len(pcm), n))
        pcm.extend(fr[:n * 2 * ch])
        kidx[key] = ns + len(new_keys)
        new_keys.append(key)
        print("  %s: %s subsong %d, %d ch %d Hz, %d frames (%.2f s), volume %.2f" % (key, rec["scd"], rec["subsong"], ch, rate, n, n / rate,
                                                                                    rec["volume"]))
        return kidx[key]

    rows = []
    for kind, ses, mark, vos in todo:
        rows += [("hl_%s_se%d" % (kind, se), want(se)) for se in ses]
        rows += [("hl_%s_v%d" % (kind, v), want_voice(VOICE_BANK[kind] % v)) for v in vos]
        rows.append((mark[0], want(mark[1])))
    ns2 = ns + len(new_keys)
    body = bytearray(sec_sounds + bytes(new_s) + sec_rest + sec_names + b"".join(struct.pack("<32sI", n.encode()[:31], i) for n, i in rows) + sec_hits)
    while (48 + len(body)) % 16:
        body.append(0)
    hdr = struct.pack("<4s11I", b"SKSF", 1, ns2, nt, nts, nv, nc, nn + len(rows), nh, 48 + len(body), len(pcm), 0)
    tmp = a.dst + ".tmp"
    with open(tmp, "wb") as f:
        f.write(hdr + body + pcm)
    os.replace(tmp, a.dst)
    print("%s: +%d sounds, +%d names; %.1f MB PCM16" % (a.dst, len(new_keys), len(rows), len(pcm) / 1e6))
    d2, (ns_, nt_, nts_, nv_, nc_, nn_, nh_, do2, db2) = load(a.dst)
    o2 = 48
    assert d2[o2:o2 + 72 * ns] == sec_sounds
    o2 += 72 * ns_
    assert (nt_, nts_, nv_, nc_, nh_) == (nt, nts, nv, nc, nh) and d2[o2:o2 + rest_n] == sec_rest
    o2 += rest_n
    assert d2[o2:o2 + 36 * nn] == sec_names
    o2 += 36 * nn_
    assert d2[o2:o2 + 8 * nh] == sec_hits
    assert d2[do2:do2 + data_bytes] == d[data_off:data_off + data_bytes]
    print("VERIFIED: old sounds / triggers / trig sounds / vtbl / choices / names / hit rows and the old PCM are byte-identical")


if __name__ == "__main__":
    main()
