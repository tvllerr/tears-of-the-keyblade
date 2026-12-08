"""Tears of the Keyblade: find and check what the player brings (s319) + the checks of Sora's baked files.

  1. their TotK Recomp install (made by TotK Recomp's own setup, release brand.UPSTREAM_RELEASE, game 1.4.3): its exefs/ and
     romfs/ are the game, its build-kit/ compiles our totk.exe. Only ever READ.
  2. (s320 kh2bake) their KINGDOM HEARTS HD 1.5+2.5 ReMIX folder: kh2find.py. Sora's files are BAKED from it on their PC
     (kbuild step "sora") into <install>/sora-data: the draw bake sora_model.bin + sora_pose.bin, the driver's files
     sora_motion.bin (moves), sora_hits.bin (hit windows), sfx/sfx.bin (sounds), the HUD's hud/hud.bin + hud/cmd.bin, the
     effects fx/fx.bin, and the coming menu's files (MENU). Never shipped in the release (KH2 content).
     check_sora() = the dev shortcut only (--sora <folder that has the files>, e.g. a Legend of Kairi data/ folder).

check_bakes() is a Python copy of runtime/sora_draw_win.c bake_load()'s checks (magic, header counts, every table and
texture inside the file, the pose bake's bone count = the model's), so a file the game would refuse is refused here.
"""
import json
import os
import shutil
import struct

import brand

MODEL = "sora_model.bin"
POSE = "sora_pose.bin"
# The driver's files (tools/sora/driver: sora_totk.c mot_file_load "SKRM", sora_totk_combo.h hits_load "SKRH", BotW's
# runtime/sora_sfx.c "SKSF" version 1); (name relative to the bake folder, magic, what the player reads, launcher env key)
EXTRAS = (("sora_motion.bin", b"SKRM", "Sora's moves", "TOTK_SORA_MOTION"),
          ("sora_hits.bin", b"SKRH", "Sora's hit windows", "TOTK_SORA_HITS"),
          ("sfx/sfx.bin", b"SKSF", "Sora's sounds", "TOTK_SORA_SFX"),
          # (s319 hudpkg) the KH2 HUD (runtime/sora_hud_win.c bake_load / cmd_load; without them: no HUD, Sora still works)
          ("hud/hud.bin", b"SKHD", "Sora's HUD gauge", "TOTK_SORA_HUD"),
          ("hud/cmd.bin", b"SKCM", "Sora's command menu", "TOTK_SORA_HUD_CMD"),
          # (s320 kh2bake, review rev3 F1) the KH2 effects (runtime/sora_fx_win.c pack_load "SKFX" version 1, 16 u32 header)
          ("fx/fx.bin", b"SKFX", "Sora's effects", "TOTK_SORA_FX"))
# each file's own size + version test, as its loader makes it: (shortest size it takes, header u32 at +4 that must be 1)
EXTRA_TESTS = {"sora_motion.bin": (17, False), "sora_hits.bin": (17, False), "sfx/sfx.bin": (17, True),
               "hud/hud.bin": (49, False), "hud/cmd.bin": (16 + 2 * 16 + 8 * 8 + 1, True), "fx/fx.bin": (64, True)}
# (s320 kh2bake) baked now for the coming menu / lock-on / level-up code (s320 menua: TOTK_SORA_CAMP, TOTK_SORA_CAMPSEQ,
# TOTK_SORA_ITEMPIC in its worktrees; no launcher line until that code is merged): (name, magic or None, what)
MENU = (("hud/camp.bin", b"SKCP", "the menu's pictures"), ("hud/camp_seq.bin", b"SKCQ", "the menu's layouts"),
        ("hud/camp_text.txt", None, "the menu's words"), ("hud/itempic.bin", b"SKIP", "the Keyblade pictures"),
        ("hud/lock.bin", b"SKLK", "the lock-on sight"), ("hud/lvup.bin", b"SKLV", "the level-up panels"),
        ("levels/kh2_sora_levels.json", None, "KH2's level table"),
        # (s320 kh2free) the mimic's KH2 skeleton map (tools/sora/driver/sora_totk_mimic.h -> sora_ragmap.h: 'SRAG' v1)
        ("ragmap/sora.bin", b"SRAG", "Sora's skeleton map"),
        # (s320 menub) Sora's Keyblades (tools/sora/kh2bake/kb_bake.py, Tears' own step; tools/sora/driver/sora_totk_kb.h)
        ("keyblades/kh2_keyblades.json", None, "Sora's Keyblades"),
        # (s320 items) the KH2 item names for cooked dishes (tools/sora/kh2bake/items_bake.py; sora_totk_items.h)
        ("items/kh2_items.json", None, "KH2's item names"),
        # (s320 menuc) Sora's abilities (tools/sora/kh2bake/abil_bake.py, Tears' own step; tools/sora/driver/sora_totk_abil.h)
        ("abilities/kh2_abilities.json", None, "Sora's abilities"))
# (s320 kh2bake, after the menua1 + menua3 merges) the menu's PATH keys the launcher sets: runtime/sora_camp_win.c itempic_load
# (TOTK_SORA_ITEMPIC = 0 | <path>) and tools/sora/driver/sora_totk_camp.h (TOTK_SORA_CAMPSEQ = <path>). NOT TOTK_SORA_CAMP: the
# driver reads it as the menu's on switch ('1' = on, default off) while runtime/sora_camp_win.c camp_load reads it as
# 0 | 1 | <path>, so a path there would switch the menu off; camp.bin needs its own path key first (see the s320 kh2bake report).
# (s320 kh2free) + the driver's KH2 level table (tools/sora/driver/sora_totk_kh2data.h TOTK_SORA_LEVELS_FILE: no table = no levels,
# fallback damage) and the mimic's skeleton map (sora_totk_mimic.h TOTK_SORA_RAGMAP: none = no Link poses). Without these
# lines both fell back to D:/SoraBotW/data/..., which a player does not have.
MENU_ENV = (("hud/itempic.bin", "TOTK_SORA_ITEMPIC"), ("hud/camp_seq.bin", "TOTK_SORA_CAMPSEQ"), ("hud/camp.bin", "TOTK_SORA_CAMP_BIN"),
            ("levels/kh2_sora_levels.json", "TOTK_SORA_LEVELS_FILE"), ("ragmap/sora.bin", "TOTK_SORA_RAGMAP"),
            ("keyblades/kh2_keyblades.json", "TOTK_SORA_KB_FILE"),   # (s320 menub: the driver's Keyblade rows, sora_totk_kb.h)
            ("hud/lock.bin", "TOTK_SORA_LOCK_ICON"),   # (s320 lockon: the exe's lock-on icons, runtime/sora_hud_win.c lock_load)
            ("items/kh2_items.json", "TOTK_SORA_ITEMS_FILE"),   # (s320 items: the Items page's KH2 names, sora_totk_items.h)
            ("abilities/kh2_abilities.json", "TOTK_SORA_ABIL_FILE"))   # (s320 menuc: the driver's ability rows, sora_totk_abil.h)
MAX_TEX, MAX_GROUPS = 80, 160            # runtime/sora_draw_win.c
# (s320 bake2, LOKPLAN P1) Legend of Kairi's bodies + HUD sheets for the coming Drive Forms / Mickey / party / summons / outfits,
# baked with everything else (tools/sora/kh2bake/kh2bake.py TEARS_LOK) + KH2's numbers (params_bake.py, TEARS_PARAMS). Their own
# statements (not rows in the tuples above) so the jobs that add a row there do not touch these lines. The folders are set as
# folders (no trailing backslash): the driver joins its file names (Legend of Kairi's FM_DIR names: valor_model.bin ...).
# expect.json pins every file in them; MENU checks one per folder (there + magic) like the menu's files.
MENU += (("forms/valor_model.bin", b"SKRG", "the Drive Forms"), ("party/donald_model.bin", b"SKRG", "the party"),
         ("outfits/nm_sora_model.bin", b"SKRG", "the outfits"), ("hud/drive.bin", b"SKDR", "the Drive gauge"),
         ("hud/party.bin", b"SKPT", "the party's HUD"), ("hud/dream.bin", b"SKDM", "the dream HUD"),
         ("hud/sumface.bin", b"SKSF", "the summons' faces"), ("hud/mkface.bin", b"SKRF", "Mickey's face"),
         ("params/sstm.json", None, "KH2's numbers"))
MENU_ENV += (("forms", "TOTK_SORA_FORMS_DIR"), ("party", "TOTK_SORA_PARTY_DIR"), ("outfits", "TOTK_SORA_OUTFITS_DIR"),
             ("hud/drive.bin", "TOTK_SORA_DRIVE_BIN"), ("hud/party.bin", "TOTK_SORA_PARTY_BIN"), ("hud/dream.bin", "TOTK_SORA_DREAM_BIN"),
             ("hud/sumface.bin", "TOTK_SORA_SUMFACE_BIN"), ("hud/mkface.bin", "TOTK_SORA_MKFACE_BIN"),
             ("params", "TOTK_SORA_PARAMS_DIR"),
             ("hud/lvup.bin", "TOTK_SORA_LVUP_BIN"))   # (s320 hud2: the exe's level-up panels, sora_hud_levelup)
# (s320 shrines) the save points' shrine doors: NOT baked from KH2 but read from the player's own TotK romfs by the install's
# shrines step (kbuild.step_shrines, shrines.py); no MENU row (a missing file = the driver's 4 compiled Great Sky Island doors)
MENU_ENV += (("world/totk_shrines.txt", "TOTK_SORA_SAVEPT_FILE"),)
# (s320 chestabil) the chest list (field chests' GameData keys): read from the player's own TotK romfs by the install's chests
# step (kbuild.step_chests, chests.py); no MENU row (a missing file = no chest counted, logged by the driver)
MENU_ENV += (("world/totk_chests.txt", "TOTK_SORA_CHESTS_FILE"),)
# (s321 gear) Link's TotK weapons / shields / armour / Fuse materials: read from the player's own TotK romfs by the install's
# gear step (kbuild.step_gear, gear.py); no MENU row (a missing file = the gear stays off, logged by the driver)
MENU_ENV += (("world/totk_gear.txt", "TOTK_SORA_GEAR_FILE"),)
# (s322 updraft) TotK's updraft columns for Sora's KH2 glide: read from the player's own TotK romfs by the install's updrafts
# step (kbuild.step_updrafts, updrafts.py); no MENU row (a missing file = no column lifts, logged by the driver)
MENU_ENV += (("world/totk_updrafts.txt", "TOTK_SORA_UPDRAFTS_FILE"),)
# (s323 worldlv) TotK's enemy table (KH2 level / HP% / EXP / boss rows): read from the player's own TotK romfs by the install's
# enemies step (kbuild.step_enemies, enemies.py); no MENU row (a missing file = every enemy by its life, logged by the driver)
MENU_ENV += (("world/totk_enemies.txt", "TOTK_SORA_ENEMIES_FILE"),)
# (s323 worldobj) TotK's world objects (crates, trees, barrels, switches): read from the player's own TotK romfs by the
# install's worldobj step (kbuild.step_worldobj, worldobj.py); no MENU row (a missing file = no world objects, logged)
MENU_ENV += (("world/totk_worldobj.txt", "TOTK_SORA_WORLDOBJ_FILE"),)
KIT_NEEDS = (("python", "python.exe"), ("llvm", "bin", "clang.exe"), ("runtime", "deps"), ("bin", "ninja.exe"),
             ("data", "pgo-%s.profdata" % brand.VTAG))
# copied from the TotK install next to our totk.exe (the files the dev game folder D:/SoraTotK/game has; the game makes the
# ones that are missing). Folders are copied whole.
GAME_FILES = ("SDL3.dll", "libopus-0.dll", "nvngx_dlss.dll", "amd_fidelityfx_loader_vk.dll", "amd_fidelityfx_upscaler_vk.dll",
              "totk_xlate.exe", "totk_xlate.id", "pipeline-cache.bin", "pipeline-keys.bin", "seed-answers.bin",
              "seed-programs.bin", "shader-answers.bin", "shader-prepared.bin", "shader-programs.bin")
GAME_DIRS_PREFIX = ("romfs-patches",)    # romfs-patches, romfs-patches-pc, -xbox, ... (the UI patches of each prompt style)
GAME_DIRS = ("shader-cache",)
NEEDED_GAME_FILES = ("SDL3.dll", "libopus-0.dll", "totk_xlate.exe")
KEEP_ONCE = ("totk.ini",)                # copied the first time only: after that the player's Tears of the Keyblade settings
KEEP_ONCE_DIRS = ("profile",)            # saves: copied once, never copied back into the TotK install


def _read_json(p):
    try:
        with open(p, encoding="utf-8") as f:
            return json.load(f)
    except (OSError, ValueError):
        return None


def _local_appdata():
    return os.environ.get("LOCALAPPDATA") or os.path.join(os.path.expanduser("~"), "AppData", "Local")


def recent_totk():
    """the install folder TotK Recomp's setup used last (its setup.json "dest"), or "" """
    p = os.environ.get("TOK_TOTK_RECENT") or os.path.join(_local_appdata(), brand.TOTK_RECENT_DIRNAME, "setup.json")
    d = _read_json(p)
    dest = d.get("dest") if isinstance(d, dict) else None
    return dest if isinstance(dest, str) and os.path.isdir(dest) else ""


def norm(p):
    return os.path.normcase(os.path.realpath(os.path.abspath(p)))


def inside(child, parent):
    """child is parent or a path below it (real paths, case-insensitive on Windows)"""
    c, p = norm(child), norm(parent)
    return c == p or c.startswith(p.rstrip(os.sep) + os.sep)


def check_totk(path, root=None):
    """-> (ok, message, info). info: exefs, romfs, kit, python, cpu, release, version, profile, ini"""
    info = {}
    if not path:
        return False, "Choose the folder TotK Recomp installed the game into (the one with totk.exe).", info
    if not path.isascii():
        return False, "The folder's name has letters the build tools cannot open. Use a path with plain letters only.", info
    if not os.path.isdir(path):
        return False, "That folder does not exist.", info
    if root and (inside(path, root) or inside(root, path)):
        return False, ("Tears of the Keyblade must sit in its own folder, not inside your TotK Recomp folder (or the other "
                       "way round). Unpack it next to TotK Recomp instead."), info
    rec = _read_json(os.path.join(path, "totk-install.json"))
    if not isinstance(rec, dict):
        return False, ("This is not a TotK Recomp install folder (no totk-install.json). Choose the folder TotK Recomp's "
                       "setup installed the game into."), info
    rel = str(rec.get("release") or "")
    if rel.split("+", 1)[0] != brand.UPSTREAM_RELEASE:
        return False, ("This TotK Recomp is release %s. Tears of the Keyblade is built for TotK Recomp %s: install that "
                       "release (it can sit next to the other one) and choose its folder." % (rel or "unknown",
                                                                                            brand.UPSTREAM_RELEASE)), info
    ver = str(rec.get("version") or "1.2.1")
    if ver != brand.GAME_VERSION:
        return False, ("This TotK Recomp runs game update %s. Tears of the Keyblade needs update %s: run TotK Recomp's "
                       "setup again with the %s update." % (ver, brand.GAME_VERSION, brand.GAME_VERSION)), info
    steps = rec.get("steps") if isinstance(rec.get("steps"), dict) else {}
    if "compile" not in steps:
        return False, "TotK Recomp's setup did not finish in this folder. Finish it there first, then come back.", info
    exefs, romfs, kit = (os.path.join(path, n) for n in ("exefs", "romfs", "build-kit"))
    if not os.path.isfile(os.path.join(exefs, "main.npdm")) or not os.path.isfile(os.path.join(romfs, "romfs.bin")):
        return False, "The game files (exefs, romfs) are missing in this folder. Run TotK Recomp's setup on it again.", info
    try:
        kver = open(os.path.join(kit, "VERSION"), encoding="utf-8").read().strip()
    except OSError:
        kver = ""
    if kver.split("+", 1)[0] != brand.UPSTREAM_RELEASE:
        return False, "This folder's build kit is missing or of another release (%s). Run TotK Recomp's setup on it again." % (
            kver or "none"), info
    miss = [os.path.join(*p) for p in KIT_NEEDS if not os.path.exists(os.path.join(kit, *p))]
    if miss:
        return False, "This folder's build kit is incomplete (missing %s). Run TotK Recomp's setup on it again." % ", ".join(miss), info
    gone = [n for n in NEEDED_GAME_FILES if not os.path.isfile(os.path.join(path, n))]
    if gone:
        return False, "This folder is missing %s. Run TotK Recomp's setup on it again." % ", ".join(gone), info
    cpu = str((steps.get("compile") or {}).get("cpu") or "v3")
    info.update(path=os.path.abspath(path), exefs=exefs, romfs=romfs, kit=kit, python=os.path.join(kit, "python", "python.exe"),
                pythonw=os.path.join(kit, "python", "pythonw.exe"), cpu=cpu if cpu in ("v2", "v3") else "v3", release=rel,
                version=ver, lang=str(rec.get("lang") or ""))
    return True, "TotK Recomp %s, game %s" % (rel.split("+", 1)[0], ver), info


def check_bakes(model, pose):
    """-> (ok, message, summary). Same checks as runtime/sora_draw_win.c bake_load (a file it refuses is refused here)."""
    try:
        with open(model, "rb") as f:
            m = f.read()
        with open(pose, "rb") as f:
            ph = f.read(16)
            psize = os.fstat(f.fileno()).st_size
            if len(ph) == 16:
                nslots = struct.unpack_from("<I", ph, 8)[0]
                f.seek(16)
                pdir = f.read(8 * min(nslots, 1 << 20))
            else:
                pdir = b""
    except OSError as e:
        return False, "Sora's files could not be read (%s)." % e.strerror, {}
    if len(m) < 32 or m[:4] != b"SKRG" or len(ph) < 16 or ph[:4] != b"SKRP":
        return False, "Sora's files are missing or are not Sora bakes.", {}
    nbones, ngroups, ntex, nverts, ninfl, nidx = struct.unpack_from("<6I", m, 8)
    t = 32
    gr = t + 16 * ntex
    v = gr + 16 * ngroups
    inf = v + 16 * nverts
    ix = inf + 20 * ninfl
    if ntex > MAX_TEX or ngroups > MAX_GROUPS or not nverts or ix + 4 * nidx > len(m):
        return False, "Sora's model file is damaged (bad model).", {}
    for i in range(ntex):
        w, h, off = struct.unpack_from("<3I", m, t + 16 * i)        # MTex {w, h, off, addr}
        if off + w * h * 4 > len(m):
            return False, "Sora's model file is damaged (texture past the end).", {}
    nslots, pbones = struct.unpack_from("<2I", ph, 8)
    if pbones != nbones:
        return False, "Sora's pose file does not belong to his model file (bone count differs).", {}
    if 16 + 8 * nslots > psize or len(pdir) < 8 * nslots:
        return False, "Sora's pose file is damaged (bad pose directory).", {}
    for i in range(nslots):
        _slot, poses, off = struct.unpack_from("<2HI", pdir, 8 * i)  # PDir {u16 slot, u16 poses, u32 off}
        if off + poses * nbones * 48 > psize:
            return False, "Sora's pose file is damaged (pose slot past the end).", {}
    s = {"bones": nbones, "groups": ngroups, "verts": nverts, "textures": ntex, "slots": nslots}
    return True, "Sora: %d bones, %d motions" % (nbones, nslots), s


def check_extras(d):
    """-> (ok, message). The driver's and the HUD's files in bake folder d: there, long enough, the right magic (and version
    1 where the loader wants it): the same tests the game makes before it uses them (EXTRA_TESTS)."""
    for rel, magic, what, _env in EXTRAS:
        p = os.path.join(d, *rel.split("/"))
        least, ver1 = EXTRA_TESTS[rel]
        try:
            with open(p, "rb") as f:
                head = f.read(least)
        except OSError:
            return False, "%s (%s) are missing." % (what, rel.replace("/", os.sep))
        if len(head) < least or head[:4] != magic or (ver1 and struct.unpack_from("<I", head, 4)[0] != 1):
            return False, "%s (%s) are damaged or not Sora's." % (what, rel.replace("/", os.sep))
    return True, ""


def check_menu(d):
    """-> (ok, message). The menu's files in bake folder d (MENU): there, not empty, the right magic"""
    for rel, magic, what in MENU:
        p = os.path.join(d, *rel.split("/"))
        try:
            with open(p, "rb") as f:
                head = f.read(8)
        except OSError:
            return False, "%s (%s) are missing." % (what[0].upper() + what[1:], rel.replace("/", os.sep))
        if len(head) < (8 if magic else 1) or (magic and head[:4] != magic):
            return False, "%s (%s) are damaged." % (what[0].upper() + what[1:], rel.replace("/", os.sep))
    return True, ""


def bake_dir(path):
    """the folder holding sora_model.bin + sora_pose.bin: the folder itself or its data/ (a Legend of Kairi install)"""
    for d in (os.path.join(path, "data"), path):
        if os.path.isfile(os.path.join(d, MODEL)) and os.path.isfile(os.path.join(d, POSE)):
            return d
    return ""


def check_sora(path):
    """dev shortcut (--sora) -> (ok, message, info). path = a folder with Sora's files (or a Legend of Kairi folder: its data/)"""
    if not path:
        return False, "No folder with Sora's files given.", {}
    if not os.path.isdir(path):
        return False, "That folder does not exist.", {}
    d = bake_dir(path)
    if not d:
        return False, "No Sora files in this folder (no %s)." % MODEL, {}
    ok, msg, s = check_bakes(os.path.join(d, MODEL), os.path.join(d, POSE))
    if not ok:
        return False, msg, {}
    ok, xmsg = check_extras(d)
    if not ok:
        return False, xmsg, {}
    s.update(dir=d, model=os.path.join(d, MODEL), pose=os.path.join(d, POSE),
             extras={rel: os.path.join(d, *rel.split("/")) for rel, _m, _w, _e in EXTRAS})
    return True, msg, s


def game_copy_list(totk):
    """(files, dirs) of the TotK install that our totk.exe needs beside itself and that exist there"""
    files = [n for n in GAME_FILES if os.path.isfile(os.path.join(totk, n))]
    dirs = [n for n in GAME_DIRS if os.path.isdir(os.path.join(totk, n))]
    try:
        dirs += sorted(n for n in os.listdir(totk) if n.startswith(GAME_DIRS_PREFIX) and ".part" not in n
                       and os.path.isdir(os.path.join(totk, n)))
    except OSError:
        pass
    return files, dirs


def tree_size(p):
    if os.path.isfile(p):
        return os.path.getsize(p)
    n = 0
    for d, _, fs in os.walk(p):
        for f in fs:
            try:
                n += os.path.getsize(os.path.join(d, f))
            except OSError:
                pass
    return n


def free_gb(path):
    p = os.path.abspath(path)
    while p and not os.path.exists(p):
        p = os.path.dirname(p)
    try:
        return shutil.disk_usage(p).free / (1 << 30)
    except OSError:
        return 0.0
