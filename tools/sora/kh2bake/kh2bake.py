"""Tears of the Keyblade (s320 kh2bake): bake every Sora file the mod reads from the player's OWN KINGDOM HEARTS files, on
their PC, the same way Legend of Kairi's installer does (no Legend of Kairi needed, nothing of KH2 in the release).

  <kit>/python/python.exe -E -P kh2bake.py --config <config.json> [--list] [step ...]

It runs Legend of Kairi's data builder, sorabuild (a COPY in ./sorabuild, see COPIED_FROM.txt), with the kit made for it
(Legend of Kairi's kit/mkkit.py output: its python 3.12 + numpy / Pillow / oead, the .NET 8 runtime, the prebuilt C# bakers,
kh2pick, fxrec_boot.exe, kh2mot.exe, busybox, ffmpeg, vgmstream; the release ships it as kit/kh2). Only the steps Tears of the
Keyblade needs run (TEARS_STEPS + the steps they depend on), not the Drive Forms, the party, the outfits or the BotW files.

Two differences from a Legend of Kairi build, both made here so the copied tree stays byte-for-byte Legend of Kairi's (the kit's
tool check, sb.kit_stale, hashes those sources):
  - no BotW romfs: Tears of the Keyblade has no Breath of the Wild. sb.check_inputs does not ask for one, and the step
    sfx_botwsteps (BotW's own per-surface footstep sounds, appended LAST to sfx.bin from the BotW romfs) does nothing, so
    sfx.bin is Legend of Kairi's sfx.bin without that tail. A config "romfs" (a BotW 1.9.0 romfs, dev compare only) keeps it.
  - the config's "out" is the install's sora-data folder; the work folder (the KH2 extract, the effect recordings, the
    intermediate packs, the done markers) is build-cache/kh2bake/work, so a stopped bake carries on where it stopped.
After the run, work/levels/kh2_sora_levels.json (KH2's level table, read by the hud_text step) is copied to
<out>/levels/kh2_sora_levels.json for the level / menu code, and (s320 menub, TEARS_OWN) Tears' own step kb_bake.py writes
<out>/keyblades/kh2_keyblades.json (Sora's Keyblades from the same KH2 files + 00objentry.bin, picked by tears_kh2_files.json)
and (s320 items) items_bake.py writes <out>/items/kh2_items.json (the KH2 item names a cooked dish shows as).
and (s320 menuc) abil_bake.py <out>/abilities/kh2_abilities.json (Sora's abilities: 03system + sys.bar + that levels table).
Config keys = sorabuild's (sb.CFG_KEYS): kit, kh2img (the KH2 Image/dt or Image/en folder), kh2exe, out, work, + "fx": "fxrec",
"sounds": "recipe", "fx_keep": "used", "pose": "kh2" (= Legend of Kairi's installer's own config, installer.py config()).
(s324 hlfx) + "heartless": true (kbuild.BAKE_CFG): Legend of Kairi's opt-in sorabuild key. In Tears' closure it only adds the
Heartless fx / sfx rows (steps/heartless.py fxrec_heartless + fx_heartless + sfx_heartless: hl_* rows APPENDED to fx.bin /
sfx.bin before fx_final / sfx_final; every older row byte-identical, each tool checks it); the bodies come from Tears' own
installer step (tools/sora/installer/heartless.py, hl_bake.py), not from sorabuild's `heartless` step (not in TEARS_STEPS).
(s320 bake2) TEARS_LOK adds the Drive Form / Mickey / party / summon / outfit bodies + their HUD sheets (Legend of Kairi's own
sorabuild steps), and params_bake.py writes <out>/params/*.json last (TEARS_PARAMS: the KH2 numbers Legend of Kairi compiles).
"""
import json
import os
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SBDIR = os.path.join(HERE, "sorabuild")
sys.path.insert(0, SBDIR)
# (s320 bake2) + this folder: the installer runs us with the kit's python -E -P (its ._pth path: no script folder on sys.path),
# so without it bake_own's `import kb_bake` / bake_params' `import params_bake` fail in a real install
sys.path.insert(1, HERE)
import sb  # noqa: E402
import sorabuild  # noqa: E402

# what Tears of the Keyblade reads (sora-data/<path>) and the sorabuild step that makes it
TEARS_FILES = {
    "sora_model.bin": "sora_model", "sora_pose.bin": "sora_mp", "sora_motion.bin": "sora_mp", "sora_hits.bin": "sora_hits",
    "fx/fx.bin": "fx_final", "sfx/sfx.bin": "sfx_final",
    "hud/hud.bin": "hud_hud", "hud/cmd.bin": "hud_cmd",
    # the coming menu (camp) + lock-on + level-up panels (s320 menua): baked now so the menu needs no new install step
    "hud/camp.bin": "hud_camp", "hud/camp_seq.bin": "hud_campseq", "hud/camp_text.txt": "camp_text",
    "hud/itempic.bin": "hud_itempic", "hud/lock.bin": "hud_lock", "hud/lvup.bin": "hud_lvup",
    # (s320 kh2free) the mimic's KH2 skeleton map (tools/sora/driver/sora_totk_mimic.h, TOTK_SORA_RAGMAP; ~2 s, kit sorabake)
    "ragmap/sora.bin": "ragmap_build",
    # (s321 s1, for job m1) Mickey's skeleton map (the same step writes it; sora_totk_mickey.h's mimic / retarget)
    "ragmap/mickey.bin": "ragmap_build",
}
# (s320 bake2, LOKPLAN P1) the Legend of Kairi bodies + HUD sheets the coming Tears features read (Drive Forms, Mickey, the party +
# the Debug Menu stand-ins (Q11), the summons, the outfits, the Drive / party / dream / summon / Mickey HUD): every output of
# these sorabuild steps (all KH2-only, no BotW romfs), so the closure bakes them and expect.json pins each one. Not here (not
# picked or BotW romfs): form_roxas, gdt_names, updrafts, logo, hud_roxface (s323 screens: gameover added, user s322 Q3). A separate dict from TEARS_FILES so
# the jobs that add rows there do not touch these lines.
TEARS_LOK = {
    "forms/valor_model.bin": "form_valor", "forms/valor_pose.bin": "form_valor", "forms/valor_motion.bin": "form_valor",
    "forms/valor_hits_l.bin": "form_valor", "forms/valor_hits_r.bin": "form_valor",
    "forms/wisdom_model.bin": "form_wisdom", "forms/wisdom_pose.bin": "form_wisdom", "forms/wisdom_motion.bin": "form_wisdom",
    "forms/limit_model.bin": "form_limit", "forms/limit_pose.bin": "form_limit", "forms/limit_motion.bin": "form_limit",
    "forms/limit_hits.bin": "form_limit",
    "forms/master_model.bin": "form_master", "forms/master_pose.bin": "form_master", "forms/master_motion.bin": "form_master",
    "forms/master_hits_l.bin": "form_master", "forms/master_hits_r.bin": "form_master",
    "forms/final_model.bin": "form_final", "forms/final_motion.bin": "form_final", "forms/final_pose.bin": "form_final",
    "forms/final_hits_r.bin": "form_final", "forms/final_hits_l.bin": "form_final",
    "forms/final_motion_s91.bin": "form_final_s91", "forms/final_pose_s91.bin": "form_final_s91",
    "forms/final_hits_r_s91.bin": "form_final_s91", "forms/final_hits_l_s91.bin": "form_final_s91",
    "forms/final_hits_r_s92.bin": "form_final_s92", "forms/final_hits_l_s92.bin": "form_final_s92",
    "forms/anti_model.bin": "form_anti", "forms/anti_pose.bin": "form_anti", "forms/anti_motion.bin": "form_anti",
    "forms/anti_hits_l.bin": "form_anti", "forms/anti_hits_r.bin": "form_anti",
    "forms/mickey_model.bin": "form_mickey", "forms/mickey_pose.bin": "form_mickey", "forms/mickey_motion.bin": "form_mickey",
    "forms/mickey_hits.bin": "form_mickey",
    "party/donald_model.bin": "party_donald", "party/donald_hits.bin": "party_donald",
    "party/donald_motion.bin": "party_donald", "party/donald_pose.bin": "party_donald",
    "party/goofy_model.bin": "party_goofy", "party/goofy_hits.bin": "party_goofy", "party/goofy_motion.bin": "party_goofy",
    "party/goofy_pose.bin": "party_goofy", "party/goofy_weapon_flight.bin": "party_goofy",
    "party/riku_model.bin": "party_riku", "party/riku_hits.bin": "party_riku", "party/riku_motion.bin": "party_riku",
    "party/riku_pose.bin": "party_riku",
    "party/auron_model.bin": "party_auron", "party/auron_hits.bin": "party_auron", "party/auron_motion.bin": "party_auron",
    "party/auron_pose.bin": "party_auron",
    "party/mulan_model.bin": "party_mulan", "party/mulan_hits.bin": "party_mulan", "party/mulan_motion.bin": "party_mulan",
    "party/mulan_pose.bin": "party_mulan",
    "party/aladdin_model.bin": "party_aladdin", "party/aladdin_hits.bin": "party_aladdin",
    "party/aladdin_motion.bin": "party_aladdin", "party/aladdin_pose.bin": "party_aladdin",
    "party/sparrow_model.bin": "party_sparrow", "party/sparrow_hits.bin": "party_sparrow",
    "party/sparrow_motion.bin": "party_sparrow", "party/sparrow_pose.bin": "party_sparrow",
    "party/cloud_model.bin": "party_cloud", "party/cloud_hits.bin": "party_cloud", "party/cloud_motion.bin": "party_cloud",
    "party/cloud_pose.bin": "party_cloud",
    "forms/chicken_model.bin": "summon_chicken", "forms/chicken_pose.bin": "summon_chicken",
    "forms/chicken_motion.bin": "summon_chicken", "forms/chicken_hits.bin": "summon_chicken",
    "forms/chickencall_pose.bin": "summon_chicken", "forms/chickencall_motion.bin": "summon_chicken",
    "forms/stitch_model.bin": "summon_stitch", "forms/stitch_pose.bin": "summon_stitch",
    "forms/stitch_motion.bin": "summon_stitch", "forms/stitch_hits.bin": "summon_stitch",
    "forms/stitchcall_pose.bin": "summon_stitch", "forms/stitchcall_motion.bin": "summon_stitch",
    "forms/genie_model.bin": "summon_genie", "forms/genie_pose.bin": "summon_genie", "forms/genie_motion.bin": "summon_genie",
    "forms/genie_hits.bin": "summon_genie", "forms/geniecall_pose.bin": "summon_genie",
    "forms/geniecall_motion.bin": "summon_genie",
    "forms/peterpan_model.bin": "summon_peterpan", "forms/peterpan_pose.bin": "summon_peterpan",
    "forms/peterpan_motion.bin": "summon_peterpan", "forms/peterpan_hits.bin": "summon_peterpan",
    "forms/peterpancall_pose.bin": "summon_peterpan", "forms/peterpancall_motion.bin": "summon_peterpan",
    "forms/tink_model.bin": "summon_tink", "forms/tink_pose.bin": "summon_tink", "forms/tink_motion.bin": "summon_tink",
    "forms/tink_hits.bin": "summon_tink", "forms/tinkcall_pose.bin": "summon_tink", "forms/tinkcall_motion.bin": "summon_tink",
    "outfits/nm_sora_model.bin": "outfits", "outfits/nm_valor_model.bin": "outfits", "outfits/nm_wisdom_model.bin": "outfits",
    "outfits/nm_limit_model.bin": "outfits", "outfits/nm_master_model.bin": "outfits", "outfits/nm_final_model.bin": "outfits",
    "outfits/nm_anti_model.bin": "outfits", "outfits/xm_sora_model.bin": "outfits", "outfits/xm_valor_model.bin": "outfits",
    "outfits/xm_wisdom_model.bin": "outfits", "outfits/xm_limit_model.bin": "outfits",
    "outfits/xm_master_model.bin": "outfits", "outfits/xm_final_model.bin": "outfits", "outfits/xm_anti_model.bin": "outfits",
    "outfits/tr_sora_model.bin": "outfits", "outfits/tr_valor_model.bin": "outfits", "outfits/tr_wisdom_model.bin": "outfits",
    "outfits/tr_limit_model.bin": "outfits", "outfits/tr_master_model.bin": "outfits", "outfits/tr_final_model.bin": "outfits",
    "outfits/tr_anti_model.bin": "outfits", "outfits/wi_sora_model.bin": "outfits", "outfits/wi_valor_model.bin": "outfits",
    "outfits/wi_wisdom_model.bin": "outfits", "outfits/wi_limit_model.bin": "outfits",
    "outfits/wi_master_model.bin": "outfits", "outfits/wi_final_model.bin": "outfits", "outfits/wi_anti_model.bin": "outfits",
    "outfits/rx_sora_model.bin": "looks", "outfits/ka_sora_model.bin": "looks",
    "outfits/gt_sora_model.bin": "tunic",
    "hud/drive.bin": "hud_drive",
    "hud/party.bin": "hud_party",
    "hud/dream.bin": "hud_dream",
    "hud/sumface.bin": "hud_sumface",
    "hud/mkface.bin": "hud_mkface",
    # (s323 screens, user s322 Q3 "KH2 Game Over screen = PORT") KH2's Game Over float (GAMEOVER.mset 252 AK10, LoK gobake;
    # KH2-only): tools/sora/driver/sora_totk_gameover.h, TOTK_SORA_GO_POSE
    "gameover_pose.bin": "gameover",
    # (s337 tskate) KH2's skateboard F_TT010 + Sora's rider (P_EX100 + F_TT010_SORA.mset) for the boards at the Sky Island shrines
    # (tools/sora/driver/sora_totk_skate.h, LoK sora_skate.h; skatebake). The step's Roxas rider (skate_rox_*) is not read by Tears.
    "forms/skate_board_model.bin": "skate", "forms/skate_board_pose.bin": "skate",
    "forms/skate_sora_model.bin": "skate", "forms/skate_sora_pose.bin": "skate",
}
# (s320 bake2) params_bake.py's files (= params_bake.FILES; test_params_bake checks they match): written by bake_params()
TEARS_PARAMS = ("params/atkp.json", "params/body_anti.json", "params/body_final.json", "params/body_final_s91.json",
    "params/body_limit.json", "params/body_master.json", "params/body_mickey.json", "params/body_party_aladdin.json",
    "params/body_party_auron.json", "params/body_party_cloud.json", "params/body_party_donald.json",
    "params/body_party_goofy.json", "params/body_party_mulan.json", "params/body_party_riku.json",
    "params/body_party_sparrow.json", "params/body_sora.json", "params/body_summon_chicken.json",
    "params/body_summon_chickencall.json", "params/body_summon_genie.json", "params/body_summon_geniecall.json",
    "params/body_summon_peterpan.json", "params/body_summon_peterpancall.json", "params/body_summon_stitch.json",
    "params/body_summon_stitchcall.json", "params/body_summon_tink.json", "params/body_summon_tinkcall.json",
    "params/body_valor.json", "params/body_wisdom.json", "params/cmd.json", "params/fmab.json", "params/fmlv.json",
    "params/item.json", "params/limt.json", "params/lvup.json", "params/magc.json", "params/party_sfx.json",
    "params/plrp.json", "params/prty.json",
    "params/sstm.json", "params/summon_cues.json", "params/sumn.json",)
TEARS_STEPS = sorted(set(TEARS_FILES.values()) | set(TEARS_LOK.values()))
# (s328 fxpack) config "hlpacks": true (with "heartless"; default off, NOT in kbuild.BAKE_CFG yet = the main session's call): the
# Heartless' effects go to one file per kind, fx/fx_hl_<kind>.bin next to fx.bin (sorabuild steps/heartless.py fxpack_hl_<kind>;
# runtime/sora_fx_win.c loads them with TOTK_SORA_FX_PACKS=1), and fx.bin has no hl_* rows. Those steps exist only with the key on
# (sorabuild opt "hlpacks"), so the closure below just names them; off = no such step = nothing changes. Not pinned in
# expect.json yet (pin_expect.py reads TEARS_FILES / TEARS_OWN / TEARS_LOK / TEARS_PARAMS only): a real bake with the key on
# makes the pins, and fx/fx.bin's pin changes with it (no hl_* rows).
TEARS_HLPACKS = {"fx/fx_hl_%s.bin" % k: "fxpack_hl_%s" % k for k in ("shadow", "soldier", "lbody", "dthorn", "seph")}
LEVELS = ("levels/kh2_sora_levels.json", "levels/kh2_sora_levels.json")   # (work, out)
NO_BOTW = ("sfx_botwsteps",)          # steps that read the BotW romfs: nothing to do without one (see above)
# (s320 menub) Tears' OWN bake steps, after sorabuild (not sorabuild steps: the copy stays Legend of Kairi's byte for byte):
# file -> what makes it. kb_bake.py = Sora's Keyblade rows (names, Str / Mag, ability, reach) from the player's KH2, for
# tools/sora/driver/sora_totk_kb.h (TOTK_SORA_KB_FILE); its extra KH2 file (00objentry.bin) comes from tears_kh2_files.json.
# (s320 menuc) abil_bake.py = Sora's ability rows (names, AP, learn levels) for tools/sora/driver/sora_totk_abil.h
# (TOTK_SORA_ABIL_FILE), from 03system.bin + msg/us/sys.bar + the levels table above (no extra KH2 file).
TEARS_OWN = {"keyblades/kh2_keyblades.json": "kb_bake", "abilities/kh2_abilities.json": "abil_bake",
             "items/kh2_items.json": "items_bake"}   # (s320 items: KH2 item names for the Items page, sora_totk_items.h)
TEARS_KH2_LIST = os.path.join(HERE, "tears_kh2_files.json")
# (s320 baketest) installer test only (tools/sora/installer/test_bakelaunch.py; no install sets it): "1" = sorabuild only LISTS
# Tears' steps (its real step loading + the Tears closure: no KH2 tool runs), then everything after sorabuild runs as in a real
# install (the levels copy, bake_own, bake_params) on the work folder the test made up (synthetic, no KH2 bytes). Started the
# installer's own way (kbuild.run_bake: the kit's python -E -P, its env, cwd and argv), so a module the kit's python cannot import
# fails the test in seconds instead of a real install after a ~35 min bake (s320 test1: `import kb_bake` under -E -P).
SELFTEST_ENV = "TOK_KH2BAKE_SELFTEST"


def _skip(step):
    def run(ctx):
        ctx.log("skipped: Tears of the Keyblade has no BotW romfs (%s appends BotW's own sounds; sfx.bin goes on without them)"
                % step)
    return run


def closure(steps, wanted):
    """wanted + every step they need (deps, recursively)"""
    keep, todo = set(), list(wanted)
    while todo:
        n = todo.pop()
        if n in keep or n not in steps:
            continue
        keep.add(n)
        todo += steps[n].deps
    return keep


def patch(cfg, tears_only):
    """sorabuild's load_steps + check_inputs, made to fit a build without the BotW romfs (when the config has none), and
    (tears_only) cut to the steps Tears' files need, so `all` bakes just those and skips every finished one. (Naming the
    steps instead would make sorabuild re-run them and their chains each time: named = explicit = always run.)"""
    no_romfs = not cfg.get("romfs")
    if no_romfs:
        sb.PROBES.pop("romfs", None)
    orig = sorabuild.load_steps

    def load_steps(c=None):
        steps = orig(c)
        if no_romfs:
            for n in NO_BOTW:
                if n in steps:
                    steps[n].run = _skip(n)
        if tears_only:
            keep = closure(steps, TEARS_STEPS + sorted(set(TEARS_HLPACKS.values())))  # (s328 fxpack: absent unless "hlpacks")
            steps = {n: s for n, s in steps.items() if n in keep}
        return steps
    sorabuild.load_steps = load_steps


def kh2_root(cfg):
    """the KH2 extract sorabuild read: config "kh2", else work/kh2 (sb.pick_kh2's folder for a config "kh2img")"""
    return cfg.get("kh2") or (os.path.join(cfg["work"], "kh2") if cfg.get("kh2img") else "")


def pick_tears(cfg, kh2):
    """(config kh2img) Tears' own KH2 files (tears_kh2_files.json) into the same work/kh2, with the kit's kh2pick, as
    sb.pick_kh2 does for sorabuild's list (every sha256 checked; a done marker per list hash)"""
    if not cfg.get("kh2img") or cfg.get("kh2"):
        return
    import subprocess
    tag = sb.sha256(TEARS_KH2_LIST)
    mark = os.path.join(cfg["work"], "done", "_kh2pick_tears")
    try:
        if open(mark).read().strip() == tag:
            return
    except OSError:
        pass
    kit = cfg["kit"]
    exe = os.path.join(kit, "tools", "kh2pick", "kh2pick" + sb.EXE)
    dotnet = cfg.get("dotnet") or os.path.join(kit, "dotnet", "dotnet" + sb.EXE)
    os.makedirs(os.path.join(cfg["work"], "logs"), exist_ok=True)
    os.makedirs(os.path.dirname(mark), exist_ok=True)
    logf = os.path.join(cfg["work"], "logs", "_kh2pick_tears.log")
    with open(logf, "w", encoding="utf-8") as f:
        r = subprocess.run([exe, cfg["kh2img"], TEARS_KH2_LIST, kh2], env=dict(os.environ, DOTNET_ROOT=os.path.dirname(dotnet)),
                           stdout=f, stderr=subprocess.STDOUT)
    if r.returncode:
        raise SystemExit("[kh2bake] kh2pick (Tears' files): %s - see %s" % (
            "your KH2 files differ from the original KH2 FM release (modded or another version?)" if r.returncode == 1
            else "crashed (%d)" % r.returncode, logf))
    with open(mark, "w") as f:
        f.write(tag + "\n")


# (s324 bustertears) a kh2cut Keyblade's tip (Legend of Kairi s324 buster: alt_main.txt "29=kh2cut:N_HB550_BTL:239:...", the
# Buster Sword): `sorabake kbcutinfo <entry>` with the sorabake sorabuild's cs_build put into work/cs/sorabake (the kit's, or a dev
# build), as Legend of Kairi's tools/kbspan_gen.py / kbreach_gen.py --sorabake. Installer test only (SELFTEST_ENV, no KH2 tool
# runs, as it stands in for kh2pick with its done marker): the lines the test wrote to work/kbcut/selftest_kbcutinfo.txt
# (one line per entry: "<entry> <kbcutinfo line>", the entry has no space).
KBCUT_SELFTEST = ("kbcut", "selftest_kbcutinfo.txt")


def kbcutinfo(cfg, kh2):
    import kb_bake
    if os.environ.get(SELFTEST_ENV) == "1":
        p = os.path.join(cfg["work"], *KBCUT_SELFTEST)
        lines = dict(ln.strip().split(" ", 1) for ln in open(p, encoding="utf-8") if " " in ln.strip()) if os.path.isfile(p) else {}
        return lambda spec: lines.get(spec, "")
    exe = os.path.join(cfg["work"], "cs", "sorabake", "sorabake" + sb.EXE)
    dotnet = cfg.get("dotnet") or (os.path.join(cfg["kit"], "dotnet", "dotnet" + sb.EXE) if cfg.get("kit") else "")
    return kb_bake.sorabake_cutinfo(exe, kh2, os.path.dirname(dotnet) if dotnet else None)


def bake_own(cfg):
    """Tears' own steps (TEARS_OWN), after sorabuild; each one well under a second"""
    import kb_bake
    kh2 = kh2_root(cfg)
    if not kh2:
        raise SystemExit("[kh2bake] no KH2 files for the Keyblades (config kh2 / kh2img)")
    pick_tears(cfg, kh2)
    out = os.path.join(cfg["out"], *"keyblades/kh2_keyblades.json".split("/"))
    doc = kb_bake.bake(kh2, os.path.join(SBDIR, "ours", "kb", "alt_main.txt"), kbcutinfo(cfg, kh2))
    kb_bake.write(doc, out)
    print("[kh2bake] kb_bake: %d Keyblades -> %s" % (len(doc["keyblades"]), out), flush=True)
    import abil_bake   # (s320 menuc) after the levels copy above: it reads <out>/levels/kh2_sora_levels.json
    out = os.path.join(cfg["out"], *"abilities/kh2_abilities.json".split("/"))
    doc = abil_bake.bake(kh2, os.path.join(SBDIR, "ours", "hud", "camp_text.txt"), os.path.join(cfg["out"], *LEVELS[1].split("/")))
    abil_bake.write(doc, out)
    print("[kh2bake] abil_bake: %d abilities -> %s" % (len(doc["abilities"]), out), flush=True)
    import items_bake   # (s320 items: the KH2 item names a cooked dish shows as; 03system.bin + sys.bar, already picked)
    out = os.path.join(cfg["out"], *"items/kh2_items.json".split("/"))
    idoc = items_bake.bake(kh2)
    items_bake.write(idoc, out)
    print("[kh2bake] items_bake: %d KH2 item names -> %s" % (len(idoc["items"]), out), flush=True)


def bake_params(cfg):
    """(s320 bake2) params_bake.py: KH2's own tables (00battle / 03system) + the numbers the kit's sorabake / partybake wrote into
    work/bakes/*/params*.h and the fx chain into work/fxhdr -> <out>/params/*.json (TEARS_PARAMS); well under a second"""
    import params_bake
    kh2 = kh2_root(cfg)
    if not kh2:
        raise SystemExit("[kh2bake] no KH2 files for the params (config kh2 / kh2img)")
    docs = params_bake.bake(kh2, cfg["work"], data=cfg["out"])   # (s321 s1: + the Genie / Peter Pan / Tink cue sets from the steps' out tree)
    for rel, d in sorted(docs.items()):
        params_bake.write(cfg["out"], rel, d)
    print("[kh2bake] params_bake: %d files -> %s" % (len(docs), os.path.join(cfg["out"], "params")), flush=True)


# (s335 hotfix 0.1.3-alpha.1, Duet J1/J11) An update keeps build-cache/kh2bake/work, and sorabuild skips any step whose done
# marker + outputs exist, even when the new release changed that step's inputs (0.1.2-alpha.2 -> 0.1.3-alpha: old cs_build
# tools, then kbcut_pics fails; camp_text / hud_text keep old results). kbuild.run_bake puts the release in config
# "made_for"; a full bake whose work folder was made for another release (or none) drops the step markers first, so every
# step runs again. The two KH2 pick markers stay: each stores its file list's hash and re-picks by itself on a change.
MADE_FOR = "made-for.txt"
KEEP_MARKS = ("_kh2pick", "_kh2pick_tears")


def made_for_guard(cfg, full):
    """-> "skip" (not a full bake, or no tag), "same" (made for this release: nothing touched) or "wiped". Order: tag file
    out, markers out, new tag in (temp + rename), so a run stopped half way finishes the wipe next time.
    (s336, Duet D3 item 9) A marker or tag file that cannot be removed / written (antivirus, a program holding it open) ends
    the run with ONE plain line (SystemExit, no traceback). The tag file is already out (or still the old one) by then, so
    the next run wipes again."""
    tag = cfg.get("made_for")
    if not full or not tag:
        return "skip"
    work = cfg["work"]
    p = os.path.join(work, MADE_FOR)
    try:
        with open(p, encoding="utf-8") as f:
            old = f.read().strip()
    except (OSError, ValueError):
        old = None
    if old == tag:
        return "same"
    n = 0
    try:
        if os.path.lexists(p):
            os.remove(p)
        d = os.path.join(work, "done")
        if os.path.isdir(d):
            for name in sorted(os.listdir(d)):
                fp = os.path.join(d, name)
                if name not in KEEP_MARKS and os.path.isfile(fp):
                    os.remove(fp)
                    n += 1
        os.makedirs(work, exist_ok=True)
        with open(p + ".tmp", "w", encoding="utf-8", newline="\n") as f:
            f.write(tag + "\n")
        os.replace(p + ".tmp", p)
    except OSError as e:
        raise SystemExit("[kh2bake] refused: could not reset the bake's work folder %s for this release (%s). Close anything "
                         "that has files open there, then try again." % (work, e))
    print("[kh2bake] work folder made for %s, this release is %s: %d step markers dropped, every step bakes again"
          % (old or "an older release", tag, n), flush=True)
    return "wiped"


def lock_before_guard(cfg, full):
    """(s336, Duet D3 item 3) A full bake with a release tag takes sorabuild's one-run-per-work-folder lock BEFORE
    made_for_guard touches the folder (a second setup on the same folder is refused before it drops anything), and
    sorabuild.main then must not take it a second time (a 2nd lock on the same file from this process would be refused on
    Windows). -> the previous sorabuild.hold_run_lock to put back after sorabuild.main, or None (nothing changed: no tag,
    not a full bake = exactly the old order: sorabuild.main takes the lock itself)."""
    if not full or not cfg.get("made_for"):
        return None
    orig = sorabuild.hold_run_lock
    orig(cfg["work"])                          # refused = SystemExit("[sorabuild] refused: ...") before any wipe
    sorabuild.hold_run_lock = lambda work: None
    return orig


VGM_EXE = ("vgmstream", "vgmstream-cli.exe" if sys.platform == "win32" else "vgmstream-cli")   # = sb.py's kit default


def vgm_problem(cfg):
    """(s336 melty) before a player's bake: the kit's vgmstream-cli (KH2's Ogg Vorbis voices: steps sounds + sfx_heartless) is there and
    is the pinned build (sorabuild sounds/build_sounds.py VGM_KNOWN; pesig: also with a signature added, as Melty signs it). Without
    this, sorabuild's own messages would send the player to sounds/fetch_vgmstream.py, a dev tool the release leaves out (mkzip
    KH2BAKE_PLAYER_SKIP). -> None, or the problem in plain words. A config without "kit" (a dev bake) is not checked."""
    if not cfg.get("kit"):
        return None
    exe = cfg.get("vgmstream") or os.path.join(cfg["kit"], *VGM_EXE)
    if os.path.isfile(exe):
        saved = list(sys.path)      # (review336m F2) build_sounds' own import adds 2 more entries: put the whole list back
        sys.path.insert(0, os.path.join(SBDIR, "sounds"))
        try:
            import build_sounds
            import pesig
        except ImportError:         # (review339n L1n-2) a kit file missing / quarantined: the same plain line, no traceback
            build_sounds = None
        finally:
            sys.path[:] = saved
        if build_sounds is None:
            what = "could not be checked (part of the bake kit is missing)"
        else:
            try:
                if any(pesig.matches(exe, k) for k in build_sounds.VGM_KNOWN):
                    return None
                what = "is not the build this release was made with"
            except OSError:         # (review339m L1) locked / unreadable (an antivirus): the same plain line, no traceback
                what = "could not be read (an antivirus may be holding it: run the install again first)"
    else:
        what = "is missing"
    # (review336m F3) "refused: " first: the installer page shows a [kh2bake] line only when it matches kbuild.BAKE_ERR
    return ("refused: the bake kit's vgmstream-cli (it decodes KINGDOM HEARTS' voice files) %s: %s. An antivirus may have removed or "
            "changed it. Get a fresh copy of the mod (unpack its zip again, or reinstall the mod the way you first got it) and run the install again."
            % (what, exe))


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if "--config" not in argv:
        raise SystemExit("kh2bake: --config <config.json> is needed")
    cfgp = argv[argv.index("--config") + 1]
    with open(cfgp, encoding="utf-8") as f:
        cfg = json.load(f)
    named = [a for i, a in enumerate(argv) if not a.startswith("-") and (i == 0 or argv[i - 1] != "--config")]
    patch(cfg, tears_only=not named)
    selftest = os.environ.get(SELFTEST_ENV) == "1" and not named and "--list" not in argv
    full = not named and "--list" not in argv and not selftest
    if full:
        bad = vgm_problem(cfg)      # (s336 melty) a plain message instead of sorabuild's pointer at a dev tool; before any lock / wipe
        if bad:
            raise SystemExit("[kh2bake] " + bad)
    held = lock_before_guard(cfg, full)          # (s336, D3 item 3) the run lock first, then the wipe
    try:
        made_for_guard(cfg, full)                # (s335 hotfix) before any pick / step
        if "--list" not in argv and not named:
            argv += ["--list"] if selftest else ["all"]   # all = every step Tears needs (patch) that is not done yet
        print("[kh2bake] sorabuild %s (copy of Legend of Kairi's), steps: %s" % (SBDIR, " ".join(named or TEARS_STEPS)), flush=True)
        if cfg.get("heartless") and "--list" not in argv:
            # (s324 hlfx) sorabuild's opt-in Heartless fx / sfx steps (fxrec_heartless, sfx_heartless: config "heartless", kbuild.BAKE_CFG)
            # read KH2 files that only tears_kh2_files.json picks (B_BB110.a.us, se200 / se201 / se241): pick them BEFORE sorabuild
            # runs, not only in bake_own (which then finds them done). Without "heartless" nothing changes here.
            pick_tears(cfg, kh2_root(cfg))
        sys.argv = [os.path.join(SBDIR, "sorabuild.py")] + argv
        sorabuild.main()
    finally:
        if held is not None:
            sorabuild.hold_run_lock = held       # the lock itself stays held until this process ends (sorabuild._RUN_LOCK)
    if selftest:
        lost = sorted(set(TEARS_STEPS) - set(sorabuild.load_steps(cfg)))
        if lost:
            raise SystemExit("[kh2bake] selftest: sorabuild has no step %s" % ", ".join(lost))
        print("[kh2bake] selftest: %d sorabuild steps listed, not run; Tears' own steps run on the test's work folder"
              % len(TEARS_STEPS), flush=True)
    elif "--list" in argv:
        return 0
    src = os.path.join(cfg["work"], *LEVELS[0].split("/"))
    if os.path.isfile(src):
        dst = os.path.join(cfg["out"], *LEVELS[1].split("/"))
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copyfile(src, dst + ".tmp")
        os.replace(dst + ".tmp", dst)
    if not named:   # (s320 menub) Tears' own steps run with every full bake (named sorabuild steps = a dev run of those only)
        bake_own(cfg)
        bake_params(cfg)   # (s320 bake2) after the levels copy + Tears' own steps: needs every body step's work header
    print("[kh2bake] done", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
