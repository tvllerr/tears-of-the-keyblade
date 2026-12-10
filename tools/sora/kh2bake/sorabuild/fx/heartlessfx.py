#!/usr/bin/env python3
"""(s324 heartless2) the KH2 Heartless' own effects: APPENDED rows of fx.bin ('SKFX' v1). Nothing old is touched (checked at the end,
byte for byte, like partyfx.py, whose pack reader / converter this tool reuses).

  python -E -P heartlessfx.py --fx-in <fx.bin> --rec <dir: kh2_fx.bin + kh2_fx.json> --out <dir> [--list]

Input (made at install from the player's own KH2 files; no KH2 byte is in this file):
  --rec   our fxrec recording of the Heartless effect sets (fxrec/files_heartless.txt: obj/M_EX020.a.us, recorded by recordall.py like
          the party's, written by phf2write.py): recordings "hl_shadow.<element id>"

KH2 FACTS (recon/s324/S324_HELPER_HEARTLESS0.md 2.1, S324_HELPER_HEARTLESS2.md):
  * The Shadow's dead act (M_EX020 bdx, decoded with OpenKH Bdxio) calls obj_effect_start_bind(obj, 2, 1, 0) = the trap ->
    re:0x3B6670 (the obj's own effect set at obj+0x80) -> re:0x2C6B30, which starts the PAX record whose u16 element id (+0x02) == 2
    (VERIFIED, Ghidra headless on the KH2 FM exe: the loop compares record[1] with the asked id). M_EX020.a.us records = ids 2, 3, 4:
    id 2 is record 0 (bound flag 1, its own SE 201019 = sfxheartless.py's death sound). The leave act asks id 1: no such record, so KH2
    draws nothing there (re:0x2C6B30 returns 0).
PACK ROWS:
  hl_shadow_dead   recording hl_shadow.2, every frame (the death puff; sora_heartless.h spawns it at the Shadow's feet on a kill)
  New textures go BEFORE the pack's last texture (the ribbon gradient sora_fx.c uses); one identical to an existing texture is reused.
  Old ids / frames / batches / verts / textures / trail windows keep their indices and bytes. A pack that already has the rows stops the run.

(s324 heartless3) GROUPS, one per kind, appended in this order; a group whose rows are ALL in the pack already is skipped (the live
heartless2 pack has the Shadow's), one with only some of them stops the run. Rows hl_<kind>_e<PAX element id> (recording
hl_<kind>.<id>, fxrec/files_heartless.txt). Which ids (KH2 FACTS, KH2Extract, this stage: sb/s324/heartless3/motinfo.py + pax.py):
  Soldier M_EX010: mset frame trigger 1 "start effect" = 0 (appear 44 @0), 8 (lunge claw 202 @0), 6 (spin kick 203 @0), 5 (jump
  attack 204 @28); the dead act's 2 and the leave act's 1 (as the Shadow's bdx).
  Large Body M_EX050: trigger 1 = 0 (appear 44), 3 + 4 (sweep 201 @28 / @76), 6 + 7 (curl 202 @48), 9 (dash 205 @80), 12 + 13 (fight
  235 @0), 14 (the slam, 204 @84); its bdx: 2 (dead), 1 (leave), 10 (angry: L807 = effect 10 once).
(s324 boss1) + Dark Thorn (obj B_BB110, sb/s324/boss1/dthorn_trig.txt + heartless3/pax.py): trigger 1 = 8..16 (roar 231 @36..40),
  21..24 (rush 209 @10 / @20), 29 (round 210 @2), 33..39 (jump attack 211 @8 / @26), 45..47 (call_dark_zako 205 @16 / 28 / 60), 48 /
  49 / 55..57 (the grab 201 @0 / @22); its bdx call_dark_zako thread: 1 (an orb's puddle) and 2 (the orb). Its dead act starts none.
(s324 seph2) + Sephiroth (obj N_HB630): SEPH_FX below.
(s328 fxpack, user's pick "per-boss effect packs", recon/s328/S328_HELPER_SLIM.md option 3) PACK MODE: one kind's rows in a file of its own
instead of appended to fx.bin, so fx.bin stops growing per boss (and stays under the 4 GB uint32 wall) and adding a boss writes only
that boss's file:

  python -E -P heartlessfx.py --pack <kind> --rec <dir> --out <dir> [--list] [--compare-fx <fx.bin with that kind's rows>]
  python -E -P heartlessfx.py --stamp <kind> --rec <dir> --stamp-out <file>

  --pack     writes <out>/fx_hl_<kind>.bin: an 'SKFX' v1 file (= fx.bin's format: one loader, fxshare's dedupe applies unchanged)
             holding ONLY that kind's rows (every group of the kind, GROUPS order; Tears has no Lingering Will rows yet), with its own
             textures (first use order, identical ones shared), no trail windows, no ribbon gradient. Row bytes = the append mode's
             rows (same convert); only the indexes are the pack's own. Vertices spill to a temp file (RAM stays small for LW).
  --compare-fx  then checks every row against the same-named rows of an fx.bin built the old way (frames, batches, vertex bytes,
             texture pixels equal): the pack is the append mode's data moved, nothing else.
  --stamp    the kind's input digest (its recordings' bytes + kh2_fx.json rows + the used textures + the source of the code that turns
             them into rows: partyfx.convert, fxbake.Phf2 / dds_bgra, write_pack, PACK_WRITER). Adding another kind to GROUPS or the
             recording does not change it, so the sorabuild step (steps/heartless.py fxpack_hl_<kind>) rewrites only changed kinds.
  Kinds: the <kind> of every row name hl_<kind>_* (kinds()). The runtime loads these packs next to fx.bin (runtime/sora_fx_packs.h).
"""
import argparse
import hashlib
import importlib.util
import inspect
import json
import os
import struct
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
os.environ.setdefault("SB_FXCACHE", ".")  # (fxbake.py reads these at import; this tool passes every path itself)
os.environ.setdefault("SB_TRIGDIR", ".")

ELEMENTS = [("hl_shadow_dead", "hl_shadow.2")]  # (pack name, recording)
# (s324 seph2) KH2 FM Sephiroth (obj N_HB630, kh2_sixth). VERIFIED from KH2Extract (sb/s324/seph2: his mset frame triggers read from
# the bake, N_HB630.a.us PAX records via sb/s324/heartless3/pax.py, his bdx decoded in sb/s324/bossrecon/N_HB630.lite.txt):
#   mset trigger 1 "start effect": 9..19 (Heartless Angel 205 @0 / @10), 38 39 (upper 202), 41..44 (split flash 204), 46..48 (air
#   slash 203), 50 51 (slides 161 / 162), 53..62 (spin slash 201), 63 (power_up 231 @60);
#   his script (obj_effect_start*): 1 (move_warp out / in), 2 (a Shadow Flare orb), 4 (a fire wall pillar), 20 21 22 (Heartless
#   Angel on Sora), 23..32 (power_up's aura), 33 (a meteor rock), 34 (its impact), 35 36 (atk_meteor's cast)
SEPH_FX = (1, 2, 4, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36,
           38, 39, 41, 42, 43, 44, 46, 47, 48, 50, 51, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63)
# (s324 heartless3) one group per kind: the shadow's = ELEMENTS above, unchanged
GROUPS = [ELEMENTS,
          [("hl_soldier_e%d" % i, "hl_soldier.%d" % i) for i in (0, 1, 2, 5, 6, 8)],
          [("hl_lbody_e%d" % i, "hl_lbody.%d" % i) for i in (0, 1, 2, 3, 4, 6, 7, 9, 10, 12, 13, 14)],
          # (s324 boss1) Dark Thorn B_BB110: see DTHORN_FX
          [("hl_dthorn_e%d" % i, "hl_dthorn.%d" % i) for i in (1, 2, 8, 9, 10, 11, 12, 13, 14, 15, 16, 21, 22, 23, 24, 29, 33, 34, 35, 36,
                                                              37, 38, 39, 45, 46, 47, 48, 49, 55, 56, 57)],
          # (s324 seph2) KH2 FM Sephiroth N_HB630: see SEPH_FX
          [("hl_seph_e%d" % i, "hl_seph.%d" % i) for i in SEPH_FX]]


def die(msg):
    raise SystemExit("[heartlessfx] " + msg)


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


def build(a, log):
    pf = load(os.path.join(HERE, "partyfx.py"), "partyfx_mod")
    fxb = load(os.path.join(HERE, "fxbake.py"), "fxb")
    binp, jsp = os.path.join(a.rec, "kh2_fx.bin"), os.path.join(a.rec, "kh2_fx.json")
    if not (os.path.isfile(binp) and os.path.isfile(jsp)):
        die("no recording kh2_fx.bin / kh2_fx.json in %s (sorabuild step fxrec_heartless)" % a.rec)
    src = fxb.Phf2(binp)
    meta = json.load(open(jsp, encoding="utf-8"))["effects"]
    pk = pf.Pack(a.fx_in)
    todo = []
    for grp in GROUPS:
        have = [n for n, _ in grp if n in pk.eff]
        if len(have) == len(grp):
            log("  the pack has %s already: group skipped" % ", ".join(have))
            continue
        if have:
            die("the pack already has %s but not the whole group (run on the pack BEFORE this step)" % have)
        todo += grp
    if not todo:
        die("the pack already has every Heartless row (run on the pack BEFORE this step)")
    a.added = {n for n, _ in todo}
    old_last = pk.ntex - 1
    last = pk.tex[old_last]
    if last[2] != max(t[2] for t in pk.tex) or last[2] + last[0] * last[1] * 4 != pk.pixb:
        die("the pack's last texture is not the ribbon gradient at the end of pix")

    elements = []  # (name, frames, loops, pax flags, bone, fade)
    for name, en in todo:
        if en not in src.effects:
            die("recording %s is not in %s" % (en, binp))
        off, ps, us, nf, fl, bone, paxf = src.effects[en]
        elements.append((name, pf.convert(fxb, src, meta, en, False), 0, paxf, bone, int(meta.get(en, {}).get("fade", 0))))

    used = []
    for _, frs, *_r in elements:
        for fr in frs:
            for b in fr:
                if b[0] is not None and b[0] not in used:
                    used.append(b[0])
    sizes = {}
    for i in range(old_last):
        w, h, o, _ = pk.tex[i]
        sizes.setdefault((w, h), []).append(i)
    remap, new_tex = {}, []
    for ti in used:
        w, h, bgra = fxb.dds_bgra(src.texture(ti))
        same = None
        for i in sizes.get((w, h), []):
            o = pk.o_pix + pk.tex[i][2]
            if pk.mm[o:o + w * h * 4] == bgra:
                same = i
                break
        for k, (w2, h2, b2) in enumerate(new_tex):
            if same is None and (w2, h2) == (w, h) and b2 == bgra:
                same = old_last + k
        if same is None:
            same = old_last + len(new_tex)
            new_tex.append((w, h, bgra))
        remap[ti] = same

    newb, newv, newf, newe = bytearray(), bytearray(), bytearray(), bytearray()
    nv_tot = 0
    for name, frs, loops, pax, bone, fade in elements:
        first_frame, maxv = pk.nfr + len(newf) // 8, 0
        for fr in frs:
            first_batch, fv = pk.nba + len(newb) // 52, 0
            for tex, fl, bl, cl, up, vb, n in fr:
                t = 0xFFFF if tex is None else remap[tex]
                newb += pf.OUT_BATCH.pack(t, fl, bl, cl, 0, 0, 0, pk.nve + nv_tot, n, *up)
                newv += vb
                nv_tot += n
                fv += n
            newf += pf.OUT_FRAME.pack(first_batch, len(fr))
            maxv = max(maxv, fv)
        newe += pf.OUT_EFF.pack(name.encode(), first_frame, len(frs), loops, pax, bone, fade, maxv, 0)
        log("  + %-20s %3d frames, max %5d verts/frame, pax %#x bone %#x" % (name, len(frs), maxv, pax, bone))
    log("%d new elements, %d frames, %d batches, %d verts, %d new textures (%d reused)" %
        (len(elements), len(newf) // 8, len(newb) // 52, nv_tot, len(new_tex), len(used) - len(new_tex)))
    if a.list:
        pk.close()
        return None

    mm = pk.mm
    last_off = last[2]
    npix = bytearray()
    new_texrecs = []
    for (w, h, b) in new_tex:
        new_texrecs.append(pf.OUT_TEX.pack(w, h, last_off + len(npix), 0))
        npix += b
    tex_tbl = mm[pk.o_tex:pk.o_tex + 16 * old_last] + b"".join(new_texrecs) + pf.OUT_TEX.pack(last[0], last[1], last_off + len(npix), 0)
    ntex2, pix2 = pk.ntex + len(new_tex), pk.pixb + len(npix)
    nfr2, nba2, nve2, neff2, ntr2 = pk.nfr + len(newf) // 8, pk.nba + len(newb) // 52, pk.nve + nv_tot, pk.neff + len(newe) // 64, pk.ntr
    sizes_ = [ntex2 * 16, neff2 * 64, nfr2 * 8, nba2 * 52, nve2 * 40, ntr2 * 12, pix2]
    offs, q = [], pf.OUT_HDR.size
    for s in sizes_:
        offs.append(q)
        q += s
        q += -q % 16
    if q > (1 << 32) - 1:
        die("the new pack passes the uint32 cap")
    hdr = pf.OUT_HDR.pack(b"SKFX", 1, ntex2, neff2, nfr2, nba2, nve2, ntr2, *offs, pix2)

    def copy_range(fo, x, y):
        while x < y:
            n = min(y - x, 32 << 20)
            fo.write(mm[x:x + n])
            x += n
    os.makedirs(a.out, exist_ok=True)
    dst = os.path.join(a.out, "fx.bin")
    tmp = dst + ".tmp"
    with open(tmp, "wb") as fo:
        fo.write(hdr)
        parts = [lambda: fo.write(tex_tbl),
                 lambda: (copy_range(fo, pk.o_eff, pk.o_eff + 64 * pk.neff), fo.write(newe)),
                 lambda: (copy_range(fo, pk.o_fr, pk.o_fr + 8 * pk.nfr), fo.write(newf)),
                 lambda: (copy_range(fo, pk.o_ba, pk.o_ba + 52 * pk.nba), fo.write(newb)),
                 lambda: (copy_range(fo, pk.o_ve, pk.o_ve + 40 * pk.nve), fo.write(newv)),
                 lambda: copy_range(fo, pk.o_tr, pk.o_tr + 12 * pk.ntr),
                 lambda: (copy_range(fo, pk.o_pix, pk.o_pix + last_off), fo.write(npix), copy_range(fo, pk.o_pix + last_off, pk.o_pix + pk.pixb))]
        for off_, fn in zip(offs, parts):
            fo.write(bytes(off_ - fo.tell()))
            fn()
    os.replace(tmp, dst)
    log("%s: %.1f MB (was %.1f MB): +%d elements, textures %d -> %d" % (dst, os.path.getsize(dst) / 1e6, len(mm) / 1e6, len(newe) // 64,
                                                                     pk.ntex, ntex2))
    pk.close()
    verify(pf, a.fx_in, dst, log, a.added)
    return dst


def verify(pf, old, new, log, want):
    po, pn = pf.Pack(old), pf.Pack(new)
    mo, mn = po.mm, pn.mm
    SZ = (16, 64, 8, 52, 40, 12)
    cnt_o = (po.ntex - 1, po.neff, po.nfr, po.nba, po.nve, po.ntr)
    oo = (po.o_tex, po.o_eff, po.o_fr, po.o_ba, po.o_ve, po.o_tr)
    on = (pn.o_tex, pn.o_eff, pn.o_fr, pn.o_ba, pn.o_ve, pn.o_tr)
    names = ("tex", "eff", "frame", "batch", "vert", "trail")
    for i in range(6):
        n, x = cnt_o[i] * SZ[i], 0
        while x < n:
            step = min(n - x, 64 << 20)
            if mo[oo[i] + x:oo[i] + x + step] != mn[on[i] + x:on[i] + x + step]:
                die("VERIFY FAILED: old %s rows differ" % names[i])
            x += step
    ol, nl = po.tex[-1], pn.tex[-1]
    if ol[:2] != nl[:2]:
        die("VERIFY FAILED: the gradient is not the last texture")
    x, n = 0, ol[2]
    while x < n:
        step = min(n - x, 64 << 20)
        if mo[po.o_pix + x:po.o_pix + x + step] != mn[pn.o_pix + x:pn.o_pix + x + step]:
            die("VERIFY FAILED: old pixels differ")
        x += step
    if mo[po.o_pix + ol[2]:po.o_pix + po.pixb] != mn[pn.o_pix + nl[2]:pn.o_pix + pn.pixb]:
        die("VERIFY FAILED: gradient pixels differ")
    if pn.ntr != po.ntr:
        die("VERIFY FAILED: trail windows changed")
    for b in range(po.nba, pn.nba):
        t, fl, bl, cl, _, _, _, fv, nv = struct.unpack_from("<HBBB3BII", mn, pn.o_ba + b * 52)
        if not (t == 0xFFFF or t < pn.ntex - 1) or fv + nv > pn.nve or bl > 2:
            die("VERIFY FAILED: new batch %d out of range" % b)
    for fi in range(po.nfr, pn.nfr):
        fb, n_ = struct.unpack_from("<II", mn, pn.o_fr + fi * 8)
        if fb + n_ > pn.nba:
            die("VERIFY FAILED: new frame %d out of range" % fi)
    added = set(pn.eff) - set(po.eff)
    if added != want:
        die("VERIFY FAILED: new names %s" % sorted(added))
    for nm in added:
        ff, nf = pn.eff[nm][0], pn.eff[nm][1]
        if nf < 1 or ff + nf > pn.nfr:
            die("VERIFY FAILED: %s frames out of range" % nm)
    log("VERIFIED fx: old tex (%d) / eff (%d) / frame (%d) / batch (%d) / vert (%d) / trail (%d) rows and all old pixels (%d B) "
        "byte-identical; the gradient is still the last texture; %d new elements, every new row in range" %
        (po.ntex - 1, po.neff, po.nfr, po.nba, po.nve, po.ntr, ol[2], len(added)))
    po.close()
    pn.close()


# ------------------------------------------------------------------------------------------------- (s328 fxpack) pack mode
PACK_WRITER = 1   # bump when write_pack's output changes for the same input (the stamp includes write_pack's source too)
PACK_NAME = "fx_hl_%s.bin"


def kinds():
    """kind -> [(pack row name, recording)] of every group, in GROUPS order (hl_<kind>_...)"""
    out = {}
    for grp in GROUPS:
        for n, r in grp:
            out.setdefault(n.split("_")[1], []).append((n, r))
    return out


def _rows(kind):
    k = kinds()
    if kind not in k:
        die("unknown kind %r (kinds: %s)" % (kind, ", ".join(k)))
    return k[kind]


def _open_rec(rec):
    fxb = load(os.path.join(HERE, "fxbake.py"), "fxb")
    pf = load(os.path.join(HERE, "partyfx.py"), "partyfx_mod")
    binp, jsp = os.path.join(rec, "kh2_fx.bin"), os.path.join(rec, "kh2_fx.json")
    if not (os.path.isfile(binp) and os.path.isfile(jsp)):
        die("no recording kh2_fx.bin / kh2_fx.json in %s (sorabuild step fxrec_heartless)" % rec)
    return fxb, pf, fxb.Phf2(binp), json.load(open(jsp, encoding="utf-8"))["effects"]


def _src(obj):
    return inspect.getsource(obj).replace("\r\n", "\n").encode()


def kind_stamp(kind, rec):
    """the digest of everything kind's pack is made of (see the docstring); recordings of other kinds do not enter it"""
    fxb, pf, src, meta = _open_rec(rec)
    h = hashlib.sha256()
    h.update(b"fxpack %d\n" % PACK_WRITER)
    for o in (pf.convert, fxb.Phf2.__init__, fxb.Phf2.frames, fxb.Phf2.texture, fxb.dds_bgra, write_pack):  # (functions: inspect needs no sys.modules)
        h.update(_src(o))
    used = set()
    for name, en in _rows(kind):
        if en not in src.effects:
            die("recording %s is not in %s" % (en, rec))
        off, ps, us, nf, fl, bone, paxf = src.effects[en]
        h.update(("%s %s %r\n" % (name, en, (ps, us, nf, fl, bone, paxf))).encode())  # (not off: other files move it)
        h.update(json.dumps(meta.get(en, {}), sort_keys=True).encode())
        src.f.seek(off)
        tb = src.f.read(4 * (nf + 1))
        table = struct.unpack("<%dI" % (nf + 1), tb)
        body = src.f.read(table[nf])
        h.update(tb)
        h.update(body)
        for i in range(nf):  # the textures its batches name (their pixels are inputs too)
            d = zlib.decompress(body[table[i]:table[i + 1]])
            (nb,) = struct.unpack_from("<I", d, 0)
            q = 4
            for _ in range(nb):
                v = fxb.BATCH.unpack_from(d, q)
                q += fxb.BATCH.size + fxb.VERTEX.size * v[43]
                if v[0] not in (0xFFFE, 0xFFFF):
                    used.add(v[0])
    for t in sorted(used):
        h.update(b"tex %d " % t)
        h.update(src.texture(t))
    src.f.close()
    return h.hexdigest()


def write_pack(kind, rec, out_dir, log, list_only=False):
    """kind's rows -> out_dir/fx_hl_<kind>.bin ('SKFX' v1, its own textures). -> the path (None with list_only)"""
    fxb, pf, src, meta = _open_rec(rec)
    rows = _rows(kind)
    if len({n for n, _ in rows}) != len(rows):
        die("kind %s names a row twice" % kind)
    for name, en in rows:
        if len(name.encode()) > 31:
            die("row name %s is longer than 31 bytes" % name)
        if en not in src.effects:
            die("recording %s is not in %s" % (en, os.path.join(rec, "kh2_fx.bin")))
    os.makedirs(out_dir, exist_ok=True)
    dst = os.path.join(out_dir, PACK_NAME % kind)
    tmp, vtmp = dst + ".tmp", dst + ".verts.tmp"
    texmap, texs = {}, []        # PHF2 texture index -> ours; ours = [(w, h, bgra)]
    effb, frb, bab = bytearray(), bytearray(), bytearray()
    nv = 0
    fv = None if list_only else open(vtmp, "wb")
    try:
        for name, en in rows:
            off, ps, us, nf, fl, bone, paxf = src.effects[en]
            frs = pf.convert(fxb, src, meta, en, False)
            first_frame, maxv = len(frb) // 8, 0
            for fr in frs:
                first_batch, fvn = len(bab) // 52, 0
                for tex, flg, bl, cl, up, vb, n in fr:
                    if tex is None:
                        t = 0xFFFF
                    else:
                        if tex not in texmap:
                            w, hh, bgra = fxb.dds_bgra(src.texture(tex))
                            same = next((k for k, (w2, h2, b2) in enumerate(texs) if (w2, h2) == (w, hh) and b2 == bgra), None)
                            if same is None:
                                same = len(texs)
                                texs.append((w, hh, bgra))
                            texmap[tex] = same
                        t = texmap[tex]
                    bab += pf.OUT_BATCH.pack(t, flg, bl, cl, 0, 0, 0, nv, n, *up)
                    if fv:
                        fv.write(vb)
                    nv += n
                    fvn += n
                frb += pf.OUT_FRAME.pack(first_batch, len(fr))
                maxv = max(maxv, fvn)
            effb += pf.OUT_EFF.pack(name.encode(), first_frame, len(frs), 0, paxf, bone, int(meta.get(en, {}).get("fade", 0)), maxv, 0)
            log("  + %-20s %3d frames, max %5d verts/frame, pax %#x bone %#x" % (name, len(frs), maxv, paxf, bone))
            del frs
    finally:
        if fv:
            fv.close()
    nfr, nba, neff = len(frb) // 8, len(bab) // 52, len(effb) // 64
    pix, texb = bytearray(), bytearray()
    for w, hh, b in texs:
        texb += pf.OUT_TEX.pack(w, hh, len(pix), 0)
        pix += b
    log("pack %s: %d elements, %d frames, %d batches, %d verts (%.1f MB), %d textures (%.1f MB)" %
        (kind, neff, nfr, nba, nv, nv * 40 / 1e6, len(texs), len(pix) / 1e6))
    if list_only:
        src.f.close()
        return None
    sizes = [len(texb), len(effb), len(frb), len(bab), nv * 40, 0, len(pix)]
    offs, q = [], pf.OUT_HDR.size
    for sz in sizes:
        offs.append(q)
        q += sz
        q += -q % 16
    if q > (1 << 32) - 1:
        os.remove(vtmp)
        die("pack %s passes the uint32 cap (%d B)" % (kind, q))
    hdr = pf.OUT_HDR.pack(b"SKFX", 1, len(texs), neff, nfr, nba, nv, 0, *offs, len(pix))
    with open(tmp, "wb") as fo:
        fo.write(hdr)
        for off_, part in zip(offs, (texb, effb, frb, bab, None, b"", pix)):
            fo.write(bytes(off_ - fo.tell()))
            if part is None:
                with open(vtmp, "rb") as fi:
                    for blk in iter(lambda: fi.read(32 << 20), b""):
                        fo.write(blk)
            else:
                fo.write(part)
        fo.write(bytes(q - fo.tell()))
    os.remove(vtmp)
    src.f.close()
    verify_pack(pf, tmp, [n for n, _ in rows], log)
    os.replace(tmp, dst)
    log("%s: %.1f MB" % (dst, os.path.getsize(dst) / 1e6))
    return dst


def verify_pack(pf, path, names, log):
    """a written pack: 'SKFX' v1, exactly these row names in this order, every index inside its tables (as sora_fx_packs.h fxp_parse)"""
    pk = pf.Pack(path)
    mm = pk.mm
    got = [struct.unpack_from("<32s", mm, pk.o_eff + 64 * i)[0].split(b"\0")[0].decode("latin1") for i in range(pk.neff)]
    if got != names:
        die("VERIFY FAILED: %s rows %s, want %s" % (path, got[:4], names[:4]))
    for w, hh, o, _ in pk.tex:
        if not w or not hh or o + w * hh * 4 > pk.pixb:
            die("VERIFY FAILED: a texture outside the pixels")
    for b in range(pk.nba):
        t, fl, bl, cl, _, _, _, fv, nv = struct.unpack_from("<HBBB3BII", mm, pk.o_ba + b * 52)
        if not (t == 0xFFFF or t < pk.ntex) or fv + nv > pk.nve or bl > 2:
            die("VERIFY FAILED: batch %d out of range" % b)
    for fi in range(pk.nfr):
        fb, n_ = struct.unpack_from("<II", mm, pk.o_fr + fi * 8)
        if fb + n_ > pk.nba:
            die("VERIFY FAILED: frame %d out of range" % fi)
    for nm in names:
        ff, nf = pk.eff[nm][0], pk.eff[nm][1]
        if nf < 1 or ff + nf > pk.nfr:
            die("VERIFY FAILED: %s frames out of range" % nm)
    if pk.ntr:
        die("VERIFY FAILED: a kind pack has no trail windows")
    log("VERIFIED pack %s: %d rows in order, every texture / batch / frame / element range inside the file" % (os.path.basename(path), pk.neff))
    pk.close()


def compare_rows(pf, pack, fxbin, log):
    """every row of `pack` equals the same-named row of `fxbin` (an fx.bin with the appended rows): element fields (but the first
    frame), frames, batch fields (but the first vertex / texture index), vertex bytes, texture size + pixels"""
    a, b = pf.Pack(pack), pf.Pack(fxbin)

    def rows(p):
        return {struct.unpack_from("<32s", p.mm, p.o_eff + 64 * i)[0].split(b"\0")[0].decode("latin1"): i for i in range(p.neff)}
    ra, rb = rows(a), rows(b)
    missing = [n for n in ra if n not in rb]
    if missing:
        die("COMPARE FAILED: %s not in %s" % (missing[:4], fxbin))
    nverts = 0
    for nm, ia in ra.items():
        ea = struct.unpack_from("<32sIIIIiIII", a.mm, a.o_eff + 64 * ia)
        eb = struct.unpack_from("<32sIIIIiIII", b.mm, b.o_eff + 64 * rb[nm])
        if ea[2:] != eb[2:]:
            die("COMPARE FAILED: %s element fields %s vs %s" % (nm, ea[2:], eb[2:]))
        for f in range(ea[2]):
            fa = struct.unpack_from("<II", a.mm, a.o_fr + 8 * (ea[1] + f))
            fb = struct.unpack_from("<II", b.mm, b.o_fr + 8 * (eb[1] + f))
            if fa[1] != fb[1]:
                die("COMPARE FAILED: %s frame %d batches %d vs %d" % (nm, f, fa[1], fb[1]))
            for k in range(fa[1]):
                ba = a.mm[a.o_ba + 52 * (fa[0] + k):a.o_ba + 52 * (fa[0] + k + 1)]
                bb = b.mm[b.o_ba + 52 * (fb[0] + k):b.o_ba + 52 * (fb[0] + k + 1)]
                if ba[2:8] != bb[2:8] or ba[12:] != bb[12:]:
                    die("COMPARE FAILED: %s frame %d batch %d fields" % (nm, f, k))
                ta, tb_ = struct.unpack_from("<H", ba)[0], struct.unpack_from("<H", bb)[0]
                if (ta == 0xFFFF) != (tb_ == 0xFFFF):
                    die("COMPARE FAILED: %s frame %d batch %d texture / none" % (nm, f, k))
                if ta != 0xFFFF:
                    wa, ha, oa, _ = a.tex[ta]
                    wb, hb, ob, _ = b.tex[tb_]
                    if (wa, ha) != (wb, hb) or a.mm[a.o_pix + oa:a.o_pix + oa + wa * ha * 4] != b.mm[b.o_pix + ob:b.o_pix + ob + wb * hb * 4]:
                        die("COMPARE FAILED: %s frame %d batch %d texture pixels" % (nm, f, k))
                va, na = struct.unpack_from("<II", ba, 8)
                vb_, nb_ = struct.unpack_from("<II", bb, 8)
                if a.mm[a.o_ve + 40 * va:a.o_ve + 40 * (va + na)] != b.mm[b.o_ve + 40 * vb_:b.o_ve + 40 * (vb_ + nb_)]:
                    die("COMPARE FAILED: %s frame %d batch %d vertex bytes" % (nm, f, k))
                nverts += na
    log("COMPARED: %d rows of %s equal %s's rows of the same names (frames, batches, %d vertices, texture pixels)" %
        (len(ra), os.path.basename(pack), os.path.basename(fxbin), nverts))
    a.close()
    b.close()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--fx-in")
    ap.add_argument("--rec", required=True)
    ap.add_argument("--out")
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--pack", help="(s328 fxpack) write only this kind's rows into <out>/fx_hl_<kind>.bin")
    ap.add_argument("--compare-fx", help="(with --pack) check every row against this fx.bin's rows of the same names")
    ap.add_argument("--stamp", help="(s328 fxpack) write this kind's input digest to --stamp-out")
    ap.add_argument("--stamp-out")
    a = ap.parse_args()
    log = lambda m: print(m, flush=True)  # noqa: E731
    if a.stamp:
        if not a.stamp_out:
            die("--stamp needs --stamp-out")
        st = kind_stamp(a.stamp, a.rec)
        with open(a.stamp_out, "w", encoding="utf-8", newline="\n") as f:
            f.write(st + "\n")
        log("stamp %s: %s" % (a.stamp, st))
        return 0
    if not a.out:
        die("--out is needed")
    if a.pack:
        dst = write_pack(a.pack, a.rec, a.out, log, a.list)
        if dst and a.compare_fx:
            compare_rows(load(os.path.join(HERE, "partyfx.py"), "partyfx_mod"), dst, a.compare_fx, log)
        return 0
    if not a.fx_in:
        die("--fx-in is needed (or --pack <kind>)")
    build(a, log)
    return 0


if __name__ == "__main__":
    sys.exit(main())
