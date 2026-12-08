"""Tears of the Keyblade: the launchers and shortcuts the install writes into its own folder (s319; the shortcut code is Legend of
Kairi's gameside.py make_shortcut / desktop_shortcut with its own names).

  Play Tears of the Keyblade.bat       starts totk.exe of this folder: the game files are read from the player's TotK Recomp folder
                                       (TOTK_EXEFS / TOTK_ROMFS), saves + settings are this folder's own (profile\\, totk.ini),
                                       Sora's bake from sora-data\\ (TOTK_SORA_MODEL / TOTK_SORA_POSE), the driver's + HUD's
                                       + effect files from there too (TOTK_SORA_MOTION / _HITS / _SFX / _HUD / _HUD_CMD / _FX),
                                       the driver DLL loaded once
  Update Tears of the Keyblade.bat     selfupdate.py with the TotK build kit's python
  Uninstall Tears of the Keyblade.bat  kuninstall.py with that python
  Make bug report.bat (+ make_bug_report.ps1)  one zip of the logs + systeminfo on the Desktop (bugreport.py, LoK's)
  Tears of the Keyblade.lnk            in the folder (and on the Desktop when the player presses the button), the icon of ui/
Single player only: nothing here opens a network port or knows about other players.
"""
import os
import re
import subprocess
import sys

import brand
import bugreport
import totkfind

HERE = os.path.dirname(os.path.abspath(__file__))
SHORTCUT_PS1 = os.path.join(HERE, "shortcut.ps1")
POWERSHELL = os.path.join(os.environ.get("SystemRoot", r"C:\Windows"), "System32", "WindowsPowerShell", "v1.0", "powershell.exe")
LAUNCHER_REV = 19         # bump when the launcher text changes (the finish step then writes it again)
                          # 19 (s324 polish, gap audit L1): + Make bug report.bat / make_bug_report.ps1 (bugreport.py,
                          #   Legend of Kairi's bug report zip)
                          # 18 (s321 s2 sumlimit): TOTK_SORA_CAMSET=1 (exe default 0: Chicken Little's FPS Mode sets KH2's
                          #   first-person camera through sora_totk_camera_set, Legend of Kairi's fpscam default 1)
                          # 17 (s321 zipfix, LoK e658be4e): the launcher refuses to start when a key file of sora-data\ is
                          #   missing (KEY_FILES) or sora-data\BUILD_ID is not manifest.json's "commit" (another version)
                          # 16 (s321 gear): TOTK_SORA_GEAR_FILE (world\totk_gear.txt, Link's TotK weapons / shields / armour)
                          # 15 (s321 lokbugs #1): TOTK_FREECAM_PATCH=1 (upstream default 0: without TotK's camera hook
                          #   Sora is never drawn, no HUD, no KH2 menu; every dev run passed it by hand)
                          # 14 (s320 chestabil): TOTK_SORA_CHESTS_FILE (world\totk_chests.txt, the chests that teach abilities)
                          # 13 (s320 shrines): TOTK_SORA_SAVEPT_FILE (world\totk_shrines.txt, the save points' shrine doors)
                          # 12 (s320 hud2): TOTK_SORA_LVUP_BIN (hud\lvup.bin, the level-up panels), totkfind.MENU_ENV
                          # 11 (s320 bake2): TOTK_SORA_FORMS_DIR / _PARTY_DIR / _OUTFITS_DIR / _PARAMS_DIR (folders) +
                          #   TOTK_SORA_DRIVE_BIN / _PARTY_BIN / _DREAM_BIN / _SUMFACE_BIN / _MKFACE_BIN, totkfind.MENU_ENV
                          # 9 (s320 items): TOTK_SORA_ITEMS_FILE (items\kh2_items.json), totkfind.MENU_ENV
                          # 10 (s320 menuc): TOTK_SORA_ABIL_FILE (abilities\kh2_abilities.json), totkfind.MENU_ENV
                          # 8 (s320 lockon): TOTK_SORA_LOCK_ICON (hud\lock.bin, Legend of Kairi's lock-on icons), totkfind.MENU_ENV
                          # 7 (s320 menub): TOTK_SORA_KB_FILE (keyblades\kh2_keyblades.json), totkfind.MENU_ENV
                          # 6 (s320 kh2free): TOTK_SORA_LEVELS_FILE (levels\kh2_sora_levels.json) + TOTK_SORA_RAGMAP
                          #   (ragmap\sora.bin), totkfind.MENU_ENV
                          # 5 (s320): TOTK_SORA_CAMP_BIN (hud\camp.bin)
                          # 4 (s320 kh2bake): TOTK_SORA_FX (fx\fx.bin, review rev3 F1), TOTK_SORA_ITEMPIC +
                          #   TOTK_SORA_CAMPSEQ (the menu's files, totkfind.MENU_ENV)
                          # 3 (s319 hudpkg): TOTK_SORA_HUD / TOTK_SORA_HUD_CMD
                          # 2 (s319 rev2): driver file env lines (F6), every path echoed in quotes (F7)
DESC = "Play Tears of the Keyblade (Sora in Tears of the Kingdom)"
# (s321 zipfix, Legend of Kairi e658be4e gameside.KEY_FILES) the body files the launcher insists on (under sora-data\): without
# any of them the HUD can work while the KH2 body is missing. LoK's six, Tears' names (Tears bakes no forms\roxas_model.bin: its
# Roxas is not baked yet, so its 6th file is sora_hits.bin, the driver's hit windows). Every one is pinned in kh2bake/expect.json.
KEY_FILES = ("sora_model.bin", "sora_pose.bin", "sora_motion.bin", "sora_hits.bin", "ragmap/sora.bin", "hud/camp_seq.bin")
BUILD_ID_FILE = "BUILD_ID"   # sora-data\BUILD_ID = manifest.json's "commit", written when an install / update finished
RUN_SCRIPT = ("import os, runpy, sys; p = sys.argv[1]; sys.path.insert(0, os.path.dirname(p)); sys.argv = sys.argv[1:]; "
              "runpy.run_path(p, run_name='__main__')")


def bat_path(p):
    """a path for a .bat line: backslashes, % doubled"""
    return os.path.normpath(p).replace("/", "\\").replace("%", "%%")


def bat_ok(p):
    """a path we can put between quotes on a .bat line (cmd has no escape for ")"""
    return bool(p) and '"' not in p and "\n" not in p and "\r" not in p


# Every path a launcher echoes is in quotes (s319 rev2 F7): inside an "if ... ( )" block cmd reads a bare ")" of the path
# (C:\Program Files (x86)\...) as the end of the block, and a bare & or ^ as an operator. A path never holds a quote
# (bat_ok refuses one), so the quotes always pair up.
def launcher_text(totk):
    t = bat_path(totk["path"])
    return "\r\n".join([
        "@echo off",
        "rem %s: Sora in Tears of the Kingdom. Starts totk.exe of this folder (built by the installer). The game itself is read" % brand.NAME,
        "rem from your TotK Recomp folder below (never written); saves (profile\\) and settings (totk.ini) are this folder's own.",
        "setlocal",
        'cd /d "%~dp0"',
        'set "TOK_TOTK=%s"' % t,
        'if not exist "%TOK_TOTK%\\romfs\\romfs.bin" (',
        "  echo Your TotK Recomp folder is not where it was when %s was installed:" % brand.NAME,
        '  echo   "%TOK_TOTK%"',
        "  echo Start Install %s again and choose its new place." % brand.NAME,
        "  pause",
        "  exit /b 1",
        ")",
        'if not exist "%~dp0totk.exe" (',
        "  echo totk.exe is missing here: start Install %s first." % brand.NAME,
        "  pause",
        "  exit /b 1",
        ")",
        "rem (s321 zipfix, as Legend of Kairi's launcher) the body files must be there, and sora-data\\BUILD_ID (written by the",
        "rem installer once an install / update finished) must match manifest.json. No build id in it: that check is skipped.",
    ] + ['if not exist "%%~dp0%s\\%s" set "MISSING=%s" & goto :incomplete' % (brand.SORA_DATA, k.replace("/", "\\"), k.replace("/", "\\"))
         for k in KEY_FILES] + [
        'set "WANT="',
        'set "HAVE="',
        'set "SEEN="',
        'if exist "%~dp0manifest.json" for /f "usebackq tokens=1,2 delims=:, " %%a in ("%~dp0manifest.json") do if "%%~a"=="commit" if not defined SEEN (set "SEEN=1" & set "WANT=%%~b")',
        "if not defined WANT goto :idok",
        'if not exist "%~dp0' + brand.SORA_DATA + '\\' + BUILD_ID_FILE + '" goto :otherversion',
        'set /p HAVE=<"%~dp0' + brand.SORA_DATA + '\\' + BUILD_ID_FILE + '"',
        'if /i not "%HAVE%"=="%WANT%" goto :otherversion',
        ":idok",
        'set "TOTK_EXEFS=%TOK_TOTK%\\exefs"',
        'set "TOTK_ROMFS=%TOK_TOTK%\\romfs"',
        'set "TOTK_PROFILE_DIR=%~dp0profile"',
        'set "TOTK_SORA_MODEL=%~dp0' + brand.SORA_DATA + '\\sora_model.bin"',
        'set "TOTK_SORA_POSE=%~dp0' + brand.SORA_DATA + '\\sora_pose.bin"',
    ] + ['set "%s=%%~dp0%s\\%s"' % (env, brand.SORA_DATA, rel.replace("/", "\\")) for rel, _m, _w, env in totkfind.EXTRAS] + [
        'set "%s=%%~dp0%s\\%s"' % (env, brand.SORA_DATA, rel.replace("/", "\\")) for rel, env in totkfind.MENU_ENV] + [
        'set "TOTK_SORA_RELOAD=0"',
        'set "TOTK_FREECAM_PATCH=1"',
        'set "TOTK_SORA_CAMSET=1"',
        'start "" "%~dp0totk.exe"',
        "exit /b 0",
        ":incomplete",
        "echo %s's files are incomplete: \"%%MISSING%%\" is missing." % brand.NAME,
        "echo Start Install %s.cmd again: it finishes the install." % brand.NAME,
        "pause",
        "exit /b 1",
        ":otherversion",
        "echo %s's files are from another version (or its install did not finish)." % brand.NAME,
        "echo Start Install %s.cmd again: it brings them up to this version." % brand.NAME,
        "pause",
        "exit /b 1", ""])


def build_id_of(manifest):
    """(s321 zipfix) the release's build id = manifest.json's "commit" (mkzip), "" when there is no usable one (a dev folder)"""
    bid = str((manifest or {}).get("commit") or "")
    return bid if re.fullmatch(r"[0-9A-Za-z_.-]{1,80}", bid) else ""


def clear_build_id(root):
    """(s321 zipfix, LoK gameside.clear_build_id) an install / update is starting: the files are not known good any more, so the
    launcher refuses until it finished"""
    try:
        os.remove(os.path.join(root, brand.SORA_DATA, BUILD_ID_FILE))
    except OSError:
        pass


def write_build_id(root, manifest, log=print):
    """(s321 zipfix, LoK gameside.write_build_id) every step finished: sora-data\\BUILD_ID = the build id the launcher compares
    with <root>\\manifest.json. -> the id ("" = none: the launcher skips the check)"""
    bid = build_id_of(manifest)
    if not bid:
        log("[finish] no build id in manifest.json: the launcher skips its version check")
        return ""
    os.makedirs(os.path.join(root, brand.SORA_DATA), exist_ok=True)
    with open(os.path.join(root, brand.SORA_DATA, BUILD_ID_FILE), "w", newline="") as f:
        f.write(bid + "\r\n")
    log("[finish] build id %s" % bid)
    return bid


def tool_bat_text(python, script, what):
    """a .bat that runs one of our scripts with the TotK build kit's python (it has no python of its own)"""
    py = bat_path(python)
    return "\r\n".join([
        "@echo off",
        "rem %s: %s. Runs with the python of your TotK Recomp's build kit." % (brand.NAME, what),
        "setlocal",
        'if not exist "%s" (' % py,
        "  echo The python of your TotK Recomp build kit is not where it was:",
        '  echo   "%s"' % py,
        "  echo Start Install %s again and choose your TotK Recomp folder." % brand.NAME,
        "  pause",
        "  exit /b 1",
        ")",
        '"%s" -c "%s" "%%~dp0tools\\installer\\%s" --root "%%~dp0." %%*' % (py, RUN_SCRIPT.replace('"', '\\"'), script),
        "if errorlevel 1 (",
        "  pause",
        "  exit /b 1",
        ")",
        "exit /b 0", ""])


def write_bat(path, text):
    tmp = path + ".tmp"           # never leave a half-written launcher behind
    with open(tmp, "wb") as f:
        f.write(text.encode("utf-8" if not text.isascii() else "ascii"))
    os.replace(tmp, path)


def write_launchers(root, totk, guard, log=print):
    for p in (totk["path"], totk["python"], root):
        if not bat_ok(p):
            raise RuntimeError("this path cannot go on a launcher line: %s" % p)
    made = []
    for name, text in ((brand.LAUNCHER, launcher_text(totk)),
                       (brand.UPDATER, tool_bat_text(totk["python"], "selfupdate.py", "look for a newer release and update")),
                       (brand.UNINSTALLER, tool_bat_text(totk["python"], "kuninstall.py", "remove what the installer made")),
                       (brand.BUGREPORT, bugreport.bat_text()), (brand.BUGREPORT_PS1, bugreport.ps_text())):
        write_bat(guard.path(name), text)
        made.append(name)
    log("[finish] launchers: %s" % ", ".join(made))
    return made


def shortcut_icon(root):
    p = os.path.join(root, *brand.ICON_REL)
    return p if os.path.isfile(p) else ""


def make_shortcut(folder, name, target, workdir, icon="", desc=""):
    """one .lnk via shortcut.ps1 (WScript.Shell). folder "" = the player's real Desktop. Every path travels in the environment,
    nothing is pasted into a command. -> the written path; raises RuntimeError (one line) when it could not."""
    if sys.platform != "win32":
        raise RuntimeError("shortcuts are made on Windows only")
    sysroot = os.environ.get("SystemRoot", r"C:\Windows")
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith(("PYTHON", "TOK_LNK_"))}
    env["PATH"] = os.pathsep.join([os.path.join(sysroot, "System32"), sysroot,
                                   os.path.join(sysroot, "System32", "WindowsPowerShell", "v1.0")])
    env.update({"TOK_LNK_DIR": os.path.normpath(folder) if folder else "", "TOK_LNK_NAME": name,
                "TOK_LNK_TARGET": os.path.normpath(target), "TOK_LNK_WD": os.path.normpath(workdir),
                "TOK_LNK_ICON": os.path.normpath(icon) if icon else "", "TOK_LNK_DESC": desc})
    try:
        r = subprocess.run([POWERSHELL, "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-File", SHORTCUT_PS1],
                           env=env, cwd=sysroot, stdin=subprocess.DEVNULL, capture_output=True, timeout=60,
                           creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
    except (OSError, subprocess.SubprocessError) as e:
        raise RuntimeError("PowerShell did not run (%s)" % e)
    out = r.stdout.decode("utf-8", "replace").strip()
    if r.returncode or not out:
        err = r.stderr.decode("mbcs" if sys.platform == "win32" else "utf-8", "replace").strip().splitlines()
        raise RuntimeError((err[-1] if err else "exit %d" % r.returncode)[:300])
    return out


def folder_shortcut(root, log=print):
    """the shortcut in the install folder; a failure is logged and never stops the install. -> its path or "" """
    try:
        p = make_shortcut(root, brand.SHORTCUT, os.path.join(root, brand.LAUNCHER), root, shortcut_icon(root), DESC)
    except RuntimeError as e:
        log("[finish] could not make %s (%s): start %s instead" % (brand.SHORTCUT, e, brand.LAUNCHER))
        return ""
    log("[finish] shortcut: %s" % p)
    return p


def desktop_shortcut(root, desktop=""):
    """the done screen's "Add a desktop shortcut". desktop "" = the real one (tests pass a folder). -> the path; RuntimeError in
    plain words"""
    bat = os.path.join(root, brand.LAUNCHER)
    if not os.path.isfile(bat):
        raise RuntimeError("%s was not found in:\n%s" % (brand.LAUNCHER, root))
    try:
        return make_shortcut(desktop, brand.SHORTCUT, bat, root, shortcut_icon(root), DESC)
    except RuntimeError as e:
        raise RuntimeError("Could not add the shortcut to your desktop (%s). You can start the game from the folder instead." % e)


def play(root, popen=None):
    """the Play button: the launcher by its fixed name from cwd=root (never a path on cmd's line: & or ^ in a folder name).
    -> {} or {"error": plain words}. The game is not tied to the installer window: it keeps running when that closes."""
    bat = os.path.join(root, brand.LAUNCHER)
    if not os.path.isfile(bat):
        return {"error": "%s was not found in:\n%s" % (brand.LAUNCHER, root)}
    if sys.platform != "win32" and popen is None:
        return {"error": "Starting the game from here only works on Windows."}
    cmd = os.path.join(os.environ.get("SystemRoot", "C:/Windows"), "System32", "cmd.exe")
    try:
        (popen or subprocess.Popen)([cmd, "/c", ".\\" + brand.LAUNCHER], cwd=root, close_fds=True,
                                    creationflags=getattr(subprocess, "CREATE_NEW_CONSOLE", 0) |
                                    getattr(subprocess, "CREATE_NEW_PROCESS_GROUP", 0))
    except OSError as e:
        return {"error": "Could not start the game: %s" % e}
    return {}


def version_ok(v):
    return bool(v) and bool(re.fullmatch(r"[0-9A-Za-z._+-]{1,40}", v))
