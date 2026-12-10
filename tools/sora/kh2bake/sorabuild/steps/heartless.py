"""heartless (s324 heartless1): the KH2 Heartless bake for runtime/sora_heartless.h (Legend of Kairi's own-actor Heartless).

Stage 1 = ONE kind, the Shadow (obj M_EX020, kh2_fifth): the summon way (steps/bakes.py _summon), from the player's own KH2:
  heartless/shadow_model.bin    sorabake model (86 bones: KH2's 74 + 12 dummy Keyblade bones, KB_NOMESH)
  heartless/shadow_motion.bin   sorabake bake (29 slots, root motion, 0 unmapped range triggers)
  heartless/shadow_pose.bin     sorabake pose, ONLY the slots the Shadow's acts play (22: 7.4 MB instead of 8.8)
No new C# tool (sorabake is the kit's): no kit rebuild. ~9 s, single core.

OPT-IN (as steps/nethorse.py): without config "heartless": true the step does not exist, so the default PC / Deck targets +
manifests stay byte-identical. heartless/targets.txt + heartless/manifest_entries.json (made with optin.py entries while
OPTIN had a "heartless" row; SAME as a scratch build) are what a package that turns it on stages. NOT in optin.py OPTIN yet:
that row also needs melty-setup/build.py OPTIN_KEYS (check_all.sh config drift), the main session's call. The DLL is safe without these files ("heartless spawn" logs that the bake did not load).
(s324 heartless2) Stage 2, same opt-in key, appended to the two running packs (chain "fxpacks", before fx_final / sfx_final):
  fxrec_heartless  our fxrec recording of obj/M_EX020.a.us (fxrec/files_heartless.txt, 1 light file, ~3 s) -> work/fxrec_heartless/out
  fx_heartless     fx/heartlessfx.py: fx.bin row hl_shadow_dead (the dead act's PAX element id 2; "fx": "phh" = nothing appended)
  sfx_heartless    fx/sfxheartless.py: sfx.bin rows hl_shadow_se201019/20/21 + marker hl_shadow_sfx_v1 (se201.win32.scd decoded)
  Old rows of both packs stay byte-identical (each tool checks it), so old ids / multiplayer indexes do not move. With the key ON,
  fx/fx.bin and sfx/sfx.bin differ from the default manifest: a package that turns it on needs its own entries for them (the main
  session's call, like the bake's). The DLL is safe with packs without these rows (no sound, the stage 1 hit_finish spark).
(s324 heartless3) Stage 3, same key: + the Soldier (obj M_EX010) and the Large Body (obj M_EX050), both kh2_fifth:
  heartless/soldier_{model,motion,pose}.bin   (pose: the 22 slots its acts play, 11.3 MB)
  heartless/lbody_{model,motion,pose}.bin     (pose: 26 slots, 22.9 MB)
  fxrec/files_heartless.txt records M_EX010.a.us + M_EX050.a.us too; fx_heartless appends hl_soldier_e* / hl_lbody_e* (their mset
  "start effect" triggers + dead / leave / angry), sfx_heartless hl_soldier_se* / hl_lbody_se* + markers hl_soldier_sfx_v1 /
  hl_lbody_sfx_v1 (each tool skips a kind whose rows a pack has already). heartless/targets.txt + manifest_entries.json: 9 files.
(s324 boss1) + the first KH2 boss, Dark Thorn (obj B_BB110, kh2_fifth; runtime/sora_boss_core.h, live key `boss`), same opt-in key:
  heartless/dthorn_{model,motion,pose}.bin    (model 194 bones; motion 49 slots; pose: the 23 slots its stage-1 acts play. Slot 19
  (blow-back landing 33A) is left out: sorabake's Kh2AnimEmu stops on it ("Recfn not found: rc1 001291B4"), and no act plays it)
  fxrec records obj/B_BB110.a.us; fx_heartless appends hl_dthorn_e* (its mset "start effect" ids + the orbs' 1 / 2), sfx_heartless
  hl_dthorn_se* (KH2 bank 241: mset trigger 8 + its PAX records' SE) + marker hl_dthorn_sfx_v1. targets + entries: 12 files.
(s324 boss3) Dark Thorn's ballroom acts (runtime/sora_boss_room.h, live key `bossroom`), same opt-in key: dthorn_pose.bin + slots
  159 160 161 162 206 207 (29 slots, 21.9 MB), + heartless/chand_{model,motion,pose}.bin (KH2's chandelier F_BB050: 51 bones, 16
  motion slots, pose slots 0 152 161 201 203). targets + entries: 15 files.
(s324 seph1) + KH2 FM Sephiroth (obj N_HB630, kh2_SIXTH; runtime/sora_boss_seph.h, live key `seph`), same opt-in key:
  heartless/seph_{model,motion,pose}.bin      (model 395 bones = KH2's 383 + 12 Keyblade dummies, the DLL's HL_MAXB is 400 since
  seph1; motion 33 slots; pose: ALL 33 slots (46.1 MB): stage 1 plays 0 1 4 131 132 201..204, the rest (reactions, slides 161 /
  162, 205..208 / 217 / 218 / 231 = Heartless Angel, Shadow Flare, Meteor, the fire wall's motions) are his stage 2's, baked now so
  stage 2 needs no new install). No fx / sfx rows for him yet (stage 2). targets + entries: 18 files.
(s324 seph2) Sephiroth stage 2, same opt-in key, the two packs only (no new bake file): fxrec records obj/N_HB630.a.us (isolated
  tails, recordall.py), fx_heartless appends hl_seph_e* (53 PAX elements: his mset "start effect" ids + his script's effects),
  sfx_heartless hl_seph_se* (bank 363) + his voice lines hl_seph_v* (voice/us/battle/sephiroth.win32.scd, Ogg Vorbis through
  vgmstream-cli) + marker hl_seph_sfx_v1. heartless/targets.txt unchanged; the two packs' shas change (their manifest entries =
  the main session's call, as since heartless2).
(s324 lw1) + KH2 FM Lingering Will (obj B_EX420, kh2_fifth; runtime/sora_boss_lw.h, live key `lw`), same opt-in key:
  heartless/lwill_{model,motion,pose}.bin     (model 225 bones = KH2's 213 + 12 Keyblade dummies; motion 50 slots; pose: ALL 50
  slots (49.4 MB): stage 1 (SWORD & KNUCKLE) plays 0 2 3 4 5 131 132 161 201 202 203 + the reactions 10..22, the rest are the
  other weapon modes' / the command lock's (later stages), baked now so those stages need no new install). No fx / sfx rows for
  him yet. targets + entries: 21 files.
(s328 fxpack, user's pick "per-boss effect packs", recon/s328/S328_HELPER_SLIM.md option 3) config "hlpacks": true (with "heartless";
  default off = everything above, byte for byte): the Heartless' effects are NOT appended to fx.bin any more; each kind gets its own
  file fx/fx_hl_<kind>.bin (heartlessfx.py --pack, the same 'SKFX' v1 format: the runtime loads them next to fx.bin, start-time env
  SAVAGEWIND_SORA_FX_PACKS=1 / Tears TOTK_SORA_FX_PACKS=1, runtime/sora_fx_packs.h). Steps fxpack_hl_<kind> (FX_KINDS), each after
  fxrec_heartless and OUTSIDE the fxpacks chain: a kind whose input digest (heartlessfx.py --stamp: its recordings + used textures +
  the writer's code) and file are unchanged keeps its file (work/fxpack/<kind>.json), so adding a boss (a new files_heartless.txt line:
  recordall.py records only that file) writes only that boss's pack, and fx.bin is never rewritten for it. fx_heartless does not
  exist then (opt_not), and fx_final rebuilds fx.bin once without the hl_* rows when the mode changes (steps/fx.py HLMODE).
  Config "fx_share": "on" (fxshare's fx/fx_share.py, when the tools have it): each pack goes through the same sharing step as fx.bin.
  Targets: heartless/fxpacks_targets.txt (their manifest entries come from a real build, the main session's call, as heartless's).
"""
import os
import sys

import sb
from sb import Step

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bakes as _bk  # noqa: E402  (run_tool / wd / kenv: the summon bake's helpers)

KINDS = {
    # name: (KH2 obj, its folder, the motion slots its acts play: runtime/sora_heartless_core.h HLM_*)
    "shadow": ("M_EX020", "kh2_fifth", "0 2 4 5 10 11 12 13 16 17 18 19 44 45 47 140 141 161 162 201 202 203"),
    # (s324 heartless3) HLM_* + the Soldier's / Large Body's act motions (sora_heartless_core.h hl_sol_* / hl_lb_*)
    "soldier": ("M_EX010", "kh2_fifth", "0 2 3 10 11 12 13 16 17 18 19 44 45 47 140 151 152 154 201 202 203 204"),
    "lbody": ("M_EX050", "kh2_fifth", "0 1 2 10 11 12 13 16 17 18 19 44 45 47 140 141 142 201 202 203 204 205 206 233 234 235"),
    # (s324 boss1) Dark Thorn: the motions sora_boss_core.h plays (idle, run, hop 3 / 4 / 5, self blow 16 / 17, dead 131 / 132,
    # steps 157 / 158, stealth_damage 191, the grab 201..204, call_dark_zako 205, the rips 208..212, the roar 231)
    # (s324 boss3) + down_shock_start's 159 160 161 162 206 207 (sora_boss_room.h: the jump, wall jump, ride, go_down, hold, spin)
    "dthorn": ("B_BB110", "kh2_fifth", "0 2 3 4 5 16 17 131 132 157 158 159 160 161 162 191 201 202 203 204 205 206 207 208 209 210 211 212 231"),
    # (s324 boss3) KH2's ballroom chandelier F_BB050 (kh2_fifth; Dark Thorn's prop, sora_boss_room_glue.h, live key `bossroom`): rest 0,
    # ride 152, up 161, down_shock_ride 201, atk_boss_spin 203
    "chand": ("F_BB050", "kh2_fifth", "0 152 161 201 203"),
    # (s324 seph1) KH2 FM Sephiroth N_HB630 (kh2_sixth = Final Mix's added files): every slot of his mset (stage 1 + stage 2's)
    "seph": ("N_HB630", "kh2_sixth", "0 1 2 3 4 5 10 11 12 13 14 15 16 17 18 19 20 21 131 132 161 162 201 202 203 204 205 206 207 208 217 218 231"),
    # (s324 lw1) KH2 FM Lingering Will B_EX420 (kh2_fifth): every slot of his mset (stage 1 = SWORD & KNUCKLE + the later stages')
    "lwill": ("B_EX420", "kh2_fifth", "0 2 3 4 5 10 11 12 13 14 15 16 17 18 19 20 21 22 131 132 161 201 202 203 204 205 208 209 210 211 212 213 214 215 216 217 218 219 220 221 222 223 224 231 232 235 237 238 240 241"),
}


def outputs():
    return ["heartless/%s_%s.bin" % (n, k) for n in KINDS for k in ("model", "motion", "pose")]


def _run(ctx):
    for name, (obj, folder, slots) in KINDS.items():
        d = _bk.wd(ctx, "heartless_" + name)
        base = os.path.join(ctx.kh2, folder, "original", "obj", obj)
        env = {"SORABAKE_MODEL": base + ".mdlx", "SORABAKE_MSET": base + ".mset", "SORABAKE_KB_NOMESH": "1",
               "SORABAKE_KB_JOINT": "0", "SORABAKE_IDLE_SLOT": "0", "SORABAKE_FORM": name}
        o = lambda k: ctx.outp("heartless/%s_%s.bin" % (name, k))
        _bk.run_tool(ctx, "sorabake", "bake", [o("motion"), os.path.join(d, "params.h")], env)
        _bk.run_tool(ctx, "sorabake", "model", [o("model")], env)
        _bk.run_tool(ctx, "sorabake", "pose", [o("pose")], env, extra=slots.split())


def _load(name):
    import importlib.util
    spec = importlib.util.spec_from_file_location("sbsteps_hl_" + name, os.path.join(os.path.dirname(os.path.abspath(__file__)), name + ".py"))
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


_fxs = _load("fx")      # (cur_fx / cur_sfx / swap / tmpdir / T / envs: the pack chain's helpers)
_rec = _load("fxrec")   # (_fx / _sha / mode_tag: the recorder step's helpers)


def _rec_tag(ctx):
    return _rec.mode_tag(ctx, "heartless") + ("" if ctx.fx_mode == "phh" else " list=" + _rec._sha([_rec._fx(ctx, "files_heartless.txt")]))


def record(ctx):
    """our fxrec recording of the Heartless' effect sets (fxrec/files_heartless.txt), as fxrec_party; "phh" = nothing recorded"""
    marker = ctx.workp("fxrec_heartless_mode.txt")
    if ctx.fx_mode != "phh":
        args = ["--list", _rec._fx(ctx, "files_heartless.txt"), "--kh2", ctx.kh2, "--exe", ctx.cfg.get("kh2exe", ""),
                "--out", ctx.workp("fxrec_heartless/x")[:-2], "--jobs", "1", "--build", ctx.workp("fxrec/build/fxrec_boot.exe")]
        if ctx.cfg.get("bash"):
            args += ["--sh", ctx.cfg["bash"]]
        if ctx.cfg.get("wine"):
            args += ["--wine", ctx.cfg["wine"]]
        ctx.py(_rec._fx(ctx, "recordall.py"), *args)
    else:
        ctx.log("fx: phh; the Shadow's death puff needs our recorder (config fx = fxrec): nothing recorded")
    open(marker, "w").write(_rec_tag(ctx) + "\n")


def fx_heartless(ctx):
    rec = ctx.workp("fxrec_heartless/out/x")[:-2]
    if not os.path.isfile(os.path.join(rec, "kh2_fx.bin")):
        if ctx.fx_mode != "phh":
            raise SystemExit("[sorabuild] %s: no Heartless recording at %s (step fxrec_heartless left no kh2_fx.bin)" % (ctx.step, rec))
        ctx.log("no Heartless recording (config fx = phh): fx.bin gets no hl_shadow_dead (the DLL keeps the hit_finish spark)")
        return
    d = _fxs.tmpdir(ctx, "heartless")
    ctx.py(_fxs.T(ctx, "heartlessfx.py"), "--fx-in", _fxs.cur_fx(ctx), "--rec", rec, "--out", d, env=_fxs.envs(ctx))
    _fxs.swap(ctx, os.path.join(d, "fx.bin"), _fxs.cur_fx(ctx))
    import shutil
    shutil.rmtree(d, ignore_errors=True)


def sfx_heartless(ctx):
    new = _fxs.cur_sfx(ctx) + ".new"
    if os.path.exists(new):
        os.remove(new)
    # (s324 seph2) Sephiroth's voice lines are Ogg Vorbis: the same vgmstream-cli as the sounds step (config "vgmstream", else the
    # kit's pinned sounds/bin one, found by the tool); decoded wavs go to a work scratch dir the tool deletes
    vgm = ["--vgmstream", ctx.cfg["vgmstream"]] if ctx.cfg.get("vgmstream") else []
    ctx.py(_fxs.T(ctx, "sfxheartless.py"), "--kh2", ctx.kh2, *vgm, "--tmp", ctx.workp("fxtmp/sfxheartless/x")[:-2], _fxs.cur_sfx(ctx), new,
           env=_fxs.envs(ctx))
    _fxs.swap(ctx, new, _fxs.cur_sfx(ctx))


# ------------------------------------------------------------------------------------------------- (s328 fxpack) one pack per kind
# The kinds with effect rows (heartlessfx.py kinds(): the <kind> of every hl_<kind>_* row; test_fxpack.py checks the two lists agree)
FX_KINDS = ("shadow", "soldier", "lbody", "dthorn", "seph")  # (Tears: no Lingering Will rows in heartlessfx.py GROUPS yet)
PACK_OUT = "fx/fx_hl_%s.bin"


def _pack_state(ctx, kind):
    return ctx.workp("fxpack/%s.json" % kind)


def _share_tag(ctx):
    """(s328 fxshare) "share" when config fx_share is on and the tools have fx/fx_share.py, else "off" (fxshare's steps/fx.py share_on)"""
    on = getattr(_fxs, "share_on", None)
    return "share" if on and on(ctx) and os.path.isfile(_fxs.T(ctx, "fx_share.py")) else "off"


def fxpack_kind(ctx, kind):
    """kind's pack: kept when its input digest, the share mode and the file itself are what the last write left; else written again"""
    if not ctx.cfg.get("heartless"):
        raise SystemExit("[sorabuild] %s: config hlpacks needs config heartless (the Heartless recording)" % ctx.step)
    rec = ctx.workp("fxrec_heartless/out/x")[:-2]
    if not os.path.isfile(os.path.join(rec, "kh2_fx.bin")):
        if ctx.fx_mode != "phh":
            raise SystemExit("[sorabuild] %s: no Heartless recording at %s (step fxrec_heartless left no kh2_fx.bin)" % (ctx.step, rec))
        raise SystemExit("[sorabuild] %s: config fx = phh has no Heartless recording: turn hlpacks off" % ctx.step)
    import json
    d = _fxs.tmpdir(ctx, "fxpack_" + kind)
    stp = os.path.join(d, "stamp.txt")
    ctx.py(_fxs.T(ctx, "heartlessfx.py"), "--stamp", kind, "--rec", rec, "--stamp-out", stp, env=_fxs.envs(ctx))
    stamp = open(stp, encoding="utf-8").read().strip()
    out, sp = ctx.outp(PACK_OUT % kind), _pack_state(ctx, kind)
    try:
        old = json.load(open(sp, encoding="utf-8"))
    except (OSError, ValueError):
        old = {}
    share = _share_tag(ctx)
    if (old.get("stamp") == stamp and old.get("share") == share and os.path.isfile(out) and os.path.getsize(out) == old.get("size")
            and sb.sha256(out) == old.get("sha256")):
        ctx.log("%s: inputs unchanged (stamp %s, %s): kept, %d B" % (os.path.basename(out), stamp[:12], share, old["size"]))
    else:
        if os.path.exists(sp):
            os.remove(sp)  # (a crash below leaves no stale "kept" record)
        ctx.py(_fxs.T(ctx, "heartlessfx.py"), "--pack", kind, "--rec", rec, "--out", d, env=_fxs.envs(ctx))
        made = os.path.join(d, os.path.basename(PACK_OUT % kind))
        if share == "share":
            shared = made + ".shared"
            ctx.py(_fxs.T(ctx, "fx_share.py"), "share", made, shared, env=_fxs.envs(ctx))
            os.replace(shared, made)
        ctx.need(made)
        ctx.commit(made, out)
        rec_ = {"stamp": stamp, "share": share, "size": os.path.getsize(out), "sha256": sb.sha256(out)}
        with open(sp + ".tmp", "w", encoding="utf-8", newline="\n") as f:
            json.dump(rec_, f, indent=1)
        os.replace(sp + ".tmp", sp)
        ctx.log("%s: written, %d B (stamp %s, %s)" % (os.path.basename(out), rec_["size"], stamp[:12], share))
    import shutil
    shutil.rmtree(d, ignore_errors=True)


def _fxpack_step(kind):
    return Step("fxpack_hl_" + kind, lambda ctx: fxpack_kind(ctx, kind), deps=["fxrec_heartless"], outputs=[PACK_OUT % kind], opt="hlpacks")


STEPS = [Step("heartless", _run, outputs=outputs(), deps=["cs_build"], opt="heartless"),
         Step("fxrec_heartless", record, deps=["fxrec_build"], work_outputs=["fxrec_heartless_mode.txt"], opt="heartless"),
         # (s328 fxpack) config hlpacks: no hl_* rows appended to fx.bin (the fxpack_hl_* steps write them per kind)
         Step("fx_heartless", fx_heartless, deps=["fxsfx_kbown2", "fxrec_heartless"], chain="fxpacks", opt="heartless", opt_not="hlpacks"),
         Step("sfx_heartless", sfx_heartless, deps=["sfx_botwsteps"], chain="fxpacks", opt="heartless")] + [_fxpack_step(k) for k in FX_KINDS]
