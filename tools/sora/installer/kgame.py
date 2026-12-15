"""Tears of the Keyblade: the launchers and shortcuts the install writes into its own folder (s319; the shortcut code is Legend of
Kairi's gameside.py make_shortcut / desktop_shortcut with its own names).

  Play Tears of the Keyblade.bat       starts totk.exe of this folder: the game files are read from the player's TotK Recomp folder
                                       (TOTK_EXEFS / TOTK_ROMFS), saves + settings are this folder's own (profile\\, totk.ini),
                                       Sora's bake from sora-data\\ (TOTK_SORA_MODEL / TOTK_SORA_POSE), the driver's + HUD's
                                       + effect files from there too (TOTK_SORA_MOTION / _HITS / _SFX / _HUD / _HUD_CMD / _FX),
                                       the driver DLL loaded once
  Update Tears of the Keyblade.bat     selfupdate.py with the TotK build kit's python (the GitHub downloads only: the Melty build,
                                       pkgkind.is_melty, has no self-updater and removes the one an earlier install left)
  Uninstall Tears of the Keyblade.bat  kuninstall.py with that python
  Make bug report.bat (+ make_bug_report.ps1)  one zip of the logs + systeminfo on the Desktop (bugreport.py, LoK's)
  Tears of the Keyblade.lnk            in the folder (and on the Desktop when the player presses the button), the icon of ui/
(s328 tmpzip, LoK twopkg) The SINGLE-PLAYER download writes the launchers above and nothing else: nothing here opens a network
port or knows about other players. Only the MULTIPLAYER download (manifest.json "multiplayer": true, pkgkind.py) also writes
  Play Tears of the Keyblade Multiplayer.bat   net on (TOTK_SORA_NET=1): the friends' Tailscale / ZeroTier addresses (PEERS) + the
                                       room key (ROOMKEY) + the player name, port and enemy HP scaling on five MARKED lines (the
                                       same names and line shape as Legend of Kairi's Multiplayer launcher, see MARKED). The
                                       Invite friends box (tinvite) edits exactly these lines; every re-install / update keeps them.
The Solo launcher of BOTH downloads clears every TOTK_SORA_NET* setting it inherits and pins TOTK_SORA_NET=0 (see net_clear_lines).
"""
import os
import re
import shutil
import stat
import subprocess
import sys

import brand
import bugreport
import pkgkind
import totkfind

HERE = os.path.dirname(os.path.abspath(__file__))
SHORTCUT_PS1 = os.path.join(HERE, "shortcut.ps1")
POWERSHELL = os.path.join(os.environ.get("SystemRoot", r"C:\Windows"), "System32", "WindowsPowerShell", "v1.0", "powershell.exe")
LAUNCHER_REV = 20         # bump when the launcher text changes (the finish step then writes it again)
                          # 20 (s328 tmpzip, LoK twopkg): the Solo launcher clears every TOTK_SORA_NET* + TOTK_SORA_HPSCALE and pins
                          #   TOTK_SORA_NET=0; the multiplayer download's Play ... Multiplayer.bat (launcher_text multi=True)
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
MULTI_DESC = "Play Tears of the Keyblade with friends (multiplayer)"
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


# ---- (s328 tmpzip, LoK twopkg) the multiplayer download's Multiplayer launcher: the five MARKED lines
NET_PORT = 7792            # tools/sora/driver/sora_totk_net.h: Tears' default UDP port (LoK's is 7790: both games on one PC)
PLACEHOLDER = "FILL-IN-FRIENDS-TAILSCALE-IP:%d" % NET_PORT    # PEERS before the player has put a friend in
PORT_MIN, PORT_MAX = 1024, 65535
NAME_MAX = 15              # NET_NAME_MAX of the net core
MAX_FRIENDS = 3            # NET_MAX_PEERS (Windows)
# The marked lines = `set "NAME=value"` lines of the Multiplayer .bat, found again by bat_value / set_marked_value (LoK
# gameside._bat_value / set_multi_values: tolerant of `set NAME=v`, `set "NAME=v"`, spaces; rem lines never match). The names
# are LoK's: PEERS = "host_or_ip:port,..." (up to 3), ROOMKEY = the room key, PLAYERNAME = the name over Sora (empty = %USERNAME%),
# NETPORT = local UDP port (empty = 7792), HPSCALE = enemy HP scaling ("" = off, 0..100). The game reads them as
# TOTK_SORA_NET_PEERS / _KEY / _NAME / _PORT and TOTK_SORA_HPSCALE (the launcher maps them).
MARKED = ("PEERS", "ROOMKEY", "PLAYERNAME", "NETPORT", "HPSCALE")
# Every setting of the net the game reads (tools/sora/driver/sora_totk_net.h, sora_totk_nethps.h). The game reads the ENVIRONMENT
# first, then totk.ini (cfg.c raw_get: getenv, else the ini key): cmd's `set "X="` DELETES X (cmd has no empty variable), so
# clearing only drops what the parent process passed down; a totk.ini key of the same name would still count. That is why the
# Solo launcher ALSO pins TOTK_SORA_NET=0: a set variable beats the ini, and 0 = off in every reader (patches.c, the driver).
NET_ENV = ("TOTK_SORA_NET", "TOTK_SORA_NET_NAME", "TOTK_SORA_NET_PORT", "TOTK_SORA_NET_PEERS", "TOTK_SORA_NET_KEY",
           "TOTK_SORA_NET_RELEASE", "TOTK_SORA_NET_BIND", "TOTK_SORA_NET_SET", "TOTK_SORA_HPSCALE")


def marked_re(name, value=False):
    """the regex of one marked line (group 1 = the quoted value, group 2 = the unquoted one when value=True)"""
    if value:
        return re.compile(r'^[ \t]*set[ \t]+(?:"[ \t]*%s[ \t]*=([^"\r\n]*)|[ \t]*%s[ \t]*=([^"\r\n&]*))' % (name, name), re.M | re.I)
    return re.compile(r'^[ \t]*set[ \t]+"?[ \t]*%s[ \t]*=[^\r\n]*' % name, re.M | re.I)


def bat_value(path, name):
    """the value of a `set NAME=...` / `set "NAME=..."` line of a launcher ("" = no file, no line, empty). The quoted form is read
    up to its closing quote (cmd keeps a & ( ) ^ inside it), the unquoted form stops at & (cmd's own rule)."""
    try:
        with open(path, encoding="utf-8", errors="replace") as f:
            t = f.read()
    except OSError:
        return ""
    m = marked_re(name, True).search(t)
    if not m:
        return ""
    return (m.group(1) if m.group(1) is not None else m.group(2)).strip()


def has_line(path, name):
    """True when the launcher file has a `set NAME=...` line (even an empty one)"""
    try:
        with open(path, encoding="utf-8", errors="replace") as f:
            return bool(marked_re(name).search(f.read()))
    except OSError:
        return False


def safe_value(v):
    """a value that may sit between the quotes of a `set "X=..."` line: no quote, no %, no line break (cmd has no escape for them)"""
    s = str(v if v is not None else "").strip()
    return s if not any(c in s for c in '"%\r\n\0') else ""


def release_ok(v):
    """a release id safe on a .bat line (mkzip versions: 0.1.0-alpha, 0.1.0-alpha.test1)"""
    return bool(v) and bool(re.fullmatch(r"[0-9A-Za-z._+-]{1,40}", v))


def hpscale_str(v):
    """the HPSCALE line's value: "" = off (the env line then clears TOTK_SORA_HPSCALE: today's game exactly), else a whole number
    0..100 (50 / 100 = the in-game Co-op Tests row's steps). Anything else = "" (never an unchecked value into the .bat)."""
    s = str(v if v is not None else "").strip()
    if not re.fullmatch(r"[0-9]{1,3}", s) or int(s) > 100:
        return ""
    return str(int(s))


def port_str(port):
    """NETPORT's value: the port as text when it is a legal port other than the default, else "" (= default)"""
    try:
        p = int(str(port).strip())
    except ValueError:
        return ""
    return str(p) if PORT_MIN <= p <= PORT_MAX and p != NET_PORT else ""


def name_ok(v):
    """PLAYERNAME: 1..15 of letters, digits, space . _ - ; else "" (= the Windows user name)"""
    s = str(v or "").strip()
    return s if s and len(s) <= NAME_MAX and re.fullmatch(r"[A-Za-z0-9 ._-]+", s) else ""


def kept_values(path):
    """-> the five marked values of a Multiplayer launcher (or its text copy): peers (PLACEHOLDER when none), key, name, port
    (int, NET_PORT when none), hpscale ("" = off). No file = the empty values."""
    peers = bat_value(path, "PEERS") or PLACEHOLDER
    raw = port_str(bat_value(path, "NETPORT"))
    return {"peers": peers, "key": bat_value(path, "ROOMKEY"), "name": bat_value(path, "PLAYERNAME"),
            "port": int(raw) if raw else NET_PORT, "hpscale": hpscale_str(bat_value(path, "HPSCALE"))}


def clear_readonly(path):
    """(review328g L1) a launcher the player made read-only (os.replace / os.remove would fail on Windows): clear the bit. Only for the
    installer's own fixed names, never a path from the page"""
    try:
        if os.path.exists(path):
            os.chmod(path, stat.S_IREAD | stat.S_IWRITE)
    except OSError:
        pass


def removed_copy(root):
    """where remove_old_multiplayer keeps the Multiplayer launcher as text"""
    return os.path.join(root, *brand.REMOVED_DIR, brand.MULTI_LAUNCHER + ".txt")


def multi_settings(root, friends=None):
    """(LoK gameside.multi_settings, s328) the values the Multiplayer launcher is written with: the launcher already there wins
    (a hand edit counts; a line it HAS keeps a hand-cleared value cleared), else the copy remove_old_multiplayer kept (back from
    the single-player download), else the box's saved values (friends: {"peers": "a:7792,b:7792", "key", "name", "port",
    "now": True}; now = the box's Save just now: it wins over everything). Every value is checked for a .bat line.
    -> {"peers", "key", "name", "port", "hpscale"}"""
    bat, bak = os.path.join(root, brand.MULTI_LAUNCHER), removed_copy(root)
    has_bat = os.path.isfile(bat)
    src = bat if has_bat else bak
    k = kept_values(src)
    f = friends or {}
    fp = safe_value(f.get("peers") if isinstance(f.get("peers"), str) else ",".join(f.get("peers") or []))
    fk, fn = safe_value(f.get("key")), name_ok(f.get("name"))
    fport = port_str(f.get("port")) or ""
    if f.get("now"):
        return {"peers": fp or PLACEHOLDER, "key": fk, "name": fn, "port": int(fport) if fport else NET_PORT, "hpscale": k["hpscale"]}
    if k["peers"] == PLACEHOLDER and fp:
        k["peers"] = fp
    if not k["key"] and fk:
        k["key"] = fk
    if not (has_bat and has_line(bat, "PLAYERNAME")) and not k["name"]:
        k["name"] = fn
    if not (has_bat and has_line(bat, "NETPORT")) and k["port"] == NET_PORT and fport:
        k["port"] = int(fport)
    k["peers"], k["key"], k["name"] = safe_value(k["peers"]) or PLACEHOLDER, safe_value(k["key"]), name_ok(k["name"])
    return k


def net_clear_lines(multi):
    """the launcher lines that drop every net setting inherited from the parent process (both launchers). Solo then pins
    TOTK_SORA_NET=0 (see NET_ENV); multiplayer sets its own values after these."""
    L = ['set "%s="' % n for n in NET_ENV]
    if not multi:
        L += ["rem solo: a set variable beats a totk.ini key; 0 = net off (the driver, patches.c: no socket, no co-op brain).",
              "rem TOTK_SORA_NET_SET: a totk.ini line sora_net_set = net=1 would start the net anyway (live keys); a lone comma is no key.",
              'set "TOTK_SORA_NET=0"',
              'set "TOTK_SORA_NET_SET=,"']
    return L


def remove_old_multiplayer(root, log=print, desktop=None):
    """(LoK gameside.remove_old_multiplayer) the single-player download is installed over a multiplayer one: the Multiplayer
    launcher + its shortcut go. The .bat is kept as TEXT under .installer-ui/removed (it holds the friends + the room key, which
    installing the multiplayer download again brings back), never as a .bat. -> the removed names"""
    gone = []
    bat = os.path.join(root, brand.MULTI_LAUNCHER)
    try:        # (review328g L1) never raises: a launcher that cannot be moved is said in the log and the install goes on
        if os.path.isfile(bat):
            keep = os.path.dirname(removed_copy(root))
            os.makedirs(keep, exist_ok=True)
            clear_readonly(removed_copy(root))
            shutil.copyfile(bat, removed_copy(root))      # content only: a read-only bit is not carried to the kept copy
            clear_readonly(bat)
            os.remove(bat)
            gone.append(brand.MULTI_LAUNCHER)
    except OSError as e:
        log("[game] could not move %s away (%s): delete it by hand, it still has your friends + room key" % (brand.MULTI_LAUNCHER, e))
    lnk = os.path.join(root, brand.MULTI_SHORTCUT)
    try:
        if os.path.isfile(lnk):
            clear_readonly(lnk)
            os.remove(lnk)
            gone.append(brand.MULTI_SHORTCUT)
    except OSError as e:
        log("[game] could not remove %s (%s)" % (brand.MULTI_SHORTCUT, e))
    if desktop is None:         # (review328g L3) the Desktop Multiplayer shortcut too, when it points at this folder
        try:
            import kuninstall
            desktop = kuninstall.desktop_lnk_of(root, brand.MULTI_SHORTCUT)
        except Exception:  # noqa: BLE001 - the desktop is a nicety
            desktop = ""
    if desktop and os.path.isfile(desktop) and desktop.lower().endswith(".lnk"):
        try:
            os.remove(desktop)
            gone.append(desktop)
        except OSError:
            pass
    if gone:
        log("[game] removed %s (this is the single-player download, with no multiplayer: for co-op install the multiplayer "
            "download; a copy of the old launcher, with your friends + room key, is in %s)" % (", ".join(gone), os.path.join(*brand.REMOVED_DIR)))
    return gone


# Every path a launcher echoes is in quotes (s319 rev2 F7): inside an "if ... ( )" block cmd reads a bare ")" of the path
# (C:\Program Files (x86)\...) as the end of the block, and a bare & or ^ as an operator. A path never holds a quote
# (bat_ok refuses one), so the quotes always pair up.
def multi_head(peers, key, name, port, hpscale):
    """the Multiplayer launcher's marked block + the stops for a missing friend / room key (after setlocal and cd)"""
    return [
        "",
        "rem ===== YOUR FRIENDS + YOUR ROOM KEY. Easiest: start Install %s.cmd and press Invite friends, it writes" % brand.NAME,
        "rem ===== these lines. By hand: right-click this file > Edit.",
        "rem =====   PEERS      = your friends' Tailscale / ZeroTier names (friend-pc) or IPs (100.x.y.z), with :%d, separated by commas (up to %d)" % (NET_PORT, MAX_FRIENDS),
        'rem =====                example:  set "PEERS=friend-pc:%d,100.64.1.2:%d"' % (NET_PORT, NET_PORT),
        "rem =====   ROOMKEY    = the same secret words for everybody who plays together (12 to 64 letters, numbers, spaces, . - _)",
        "rem =====   PLAYERNAME = optional name shown over Sora (1 to %d chars; empty = your Windows username)" % NAME_MAX,
        "rem =====   NETPORT    = optional local UDP port (%d to %d; empty = default %d)" % (PORT_MIN, PORT_MAX, NET_PORT),
        'set "PEERS=%s"' % (safe_value(peers) or PLACEHOLDER),
        'set "ROOMKEY=%s"' % safe_value(key),
        'set "PLAYERNAME=%s"' % name_ok(name),
        'set "NETPORT=%s"' % port_str(port),
        "rem =====   HPSCALE    = Enemy HP scaling in co-op (+50% HP per extra player at 100%): empty or 0 = off, 50 or 100.",
        "rem =====                The room uses the lowest value of all players. In game: Debug page > Co-op Tests.",
        'set "HPSCALE=%s"' % hpscale_str(hpscale),
        "rem ===== nothing else in this file needs changing =====",
        "",
        "rem Everybody has to run the very same %s release. Windows may ask once to allow totk.exe through the" % brand.NAME,
        "rem firewall: say yes (UDP port %d must be open between the players)." % NET_PORT,
        "if not defined PEERS goto :nopeers",
        'if /i "%PEERS:~0,7%"=="FILL-IN" goto :nopeers',
        "if not defined ROOMKEY goto :nokey",
    ]


def multi_env(release):
    """the Multiplayer launcher's net environment (the game reads TOTK_SORA_NET*: tools/sora/driver/sora_totk_net.h)"""
    L = ["rem multiplayer: UDP port %d; shared enemy HP, enemies act the same, enemy attacks synced. TOTK_SORA_NET=1 also turns" % NET_PORT,
         "rem the enemy-sync brain switch on by itself (runtime/patches.c); no key = joins nobody",
         'set "TOTK_SORA_NET=1"',
         'set "TOTK_SORA_NET_NAME=%USERNAME%"',
         'if defined PLAYERNAME set "TOTK_SORA_NET_NAME=%PLAYERNAME%"',
         'if defined NETPORT if not "%NETPORT%"=="' + str(NET_PORT) + '" set "TOTK_SORA_NET_PORT=%NETPORT%"',
         'set "TOTK_SORA_NET_PEERS=%PEERS%"',
         'set "TOTK_SORA_NET_KEY=%ROOMKEY%"']
    if release_ok(release):
        L += ['set "TOTK_SORA_NET_RELEASE=%s"' % release]
    # unconditional, as PEERS: an empty HPSCALE clears a value from the parent environment (= off)
    L += ['set "TOTK_SORA_HPSCALE=%HPSCALE%"']
    return L


def multi_stops():
    return [
        ":nopeers",
        "echo This is the Multiplayer launcher, and it still needs your friends' addresses.",
        "echo Start Install %s.cmd in this folder and press Invite friends: put in each friend's Tailscale" % brand.NAME,
        "echo name (like friend-pc) or address (like 100.101.102.103), and a room key. Or right-click this file, choose Edit,",
        "echo and fill in the lines that start with set PEERS and set ROOMKEY. To play alone use %s." % brand.LAUNCHER,
        "pause",
        "exit /b 1",
        ":nokey",
        "echo This is the Multiplayer launcher, and it still needs a room key: the same secret words for everybody",
        "echo who plays together. Start Install %s.cmd in this folder and press Invite friends (it can make" % brand.NAME,
        "echo one for you), or right-click this file, choose Edit, and fill in the line that starts with set ROOMKEY.",
        "pause",
        "exit /b 1",
    ]


def launcher_text(totk, multi=False, peers=PLACEHOLDER, key="", release="", name="", port=NET_PORT, hpscale=""):
    """the .bat text (CRLF). multi=False = Play Tears of the Keyblade.bat (today's launcher + the net clear lines, net_clear_lines);
    multi=True = the Multiplayer one (s328 tmpzip): peers / key / name / port / hpscale = the marked lines' values (PLACEHOLDER /
    "" = none yet: the launcher stops with a message), release = TOTK_SORA_NET_RELEASE (the version: another release is told
    to the player). The player's values are checked for a .bat line (safe_value, name_ok, port_str, hpscale_str)."""
    t = bat_path(totk["path"])
    return "\r\n".join([
        "@echo off",
        "rem %s%s: Sora in Tears of the Kingdom. Starts totk.exe of this folder (built by the installer). The game itself is read" % (
            brand.NAME, " Multiplayer" if multi else ""),
        "rem from your TotK Recomp folder below (never written); saves (profile\\) and settings (totk.ini) are this folder's own.",
        "setlocal",
        'cd /d "%~dp0"',
    ] + (multi_head(peers, key, name, port, hpscale) if multi else []) + [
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
    ] + net_clear_lines(multi) + (multi_env(release) if multi else []) + [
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
        "exit /b 1"] + (multi_stops() if multi else []) + [""])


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
    clear_readonly(path)
    os.replace(tmp, path)


def remove_stale_updater(root, log=print):
    """(s336 melty) the Melty build is installed over a folder an earlier GitHub download installed: its Update .bat would start a
    selfupdate.py the Melty build does not have (and updates of the Melty build come through Melty). Never raises. -> removed?"""
    bat = os.path.join(root, brand.UPDATER)
    try:
        if not os.path.lexists(bat):
            return False
        clear_readonly(bat)
        os.remove(bat)
    except OSError as e:
        log("[finish] could not remove %s of an earlier install (%s): delete it by hand, it no longer works" % (brand.UPDATER, e))
        return False
    log("[finish] removed %s of an earlier install: updates of this version come through Melty" % brand.UPDATER)
    return True


def write_launchers(root, totk, guard, log=print, manifest=None, friends=None):
    """every launcher of this download. manifest = the release's manifest.json (dict): "multiplayer": true (pkgkind) = the
    multiplayer download: also the Multiplayer launcher (the marked values kept / filled by multi_settings: friends = the Invite
    box's saved values), release id = the manifest's version. Any other manifest (or none) = the single-player download: the
    Multiplayer launcher of an earlier multiplayer install is moved aside as text (remove_old_multiplayer)."""
    for p in (totk["path"], totk["python"], root):
        if not bat_ok(p):
            raise RuntimeError("this path cannot go on a launcher line: %s" % p)
    multi = pkgkind.is_multi(manifest)
    melty = pkgkind.is_melty(manifest)      # (s336 melty) the Melty build: no Update .bat (see below)
    items = [(brand.LAUNCHER, launcher_text(totk)),
             (brand.UPDATER, tool_bat_text(totk["python"], "selfupdate.py", "look for a newer release and update")),
             (brand.UNINSTALLER, tool_bat_text(totk["python"], "kuninstall.py", "remove what the installer made")),
             (brand.BUGREPORT, bugreport.bat_text()), (brand.BUGREPORT_PS1, bugreport.ps_text())]
    if melty:
        items = [it for it in items if it[0] != brand.UPDATER]
    nfr, key_set = 0, False
    if multi:
        ms = multi_settings(root, friends)
        for src in (os.path.join(root, brand.MULTI_LAUNCHER), removed_copy(root)):       # (review328g L6) a name that is dropped is said
            raw = bat_value(src, "PLAYERNAME")
            if raw and not ms["name"] and not (friends or {}).get("now"):
                log("[game] your player name in %s was cleared: a name is 1 to %d letters, numbers, spaces, dots, dashes or _ "
                    "(no accents); the game uses your Windows user name until you set one in Invite friends" % (brand.MULTI_LAUNCHER, NAME_MAX))
                break
        nfr = 0 if ms["peers"] == PLACEHOLDER else len([x for x in ms["peers"].split(",") if x.strip()])
        key_set = bool(ms["key"])
        items.insert(1, (brand.MULTI_LAUNCHER, launcher_text(totk, True, ms["peers"], ms["key"], str((manifest or {}).get("version") or ""),
                                                             ms["name"], ms["port"], ms["hpscale"])))
    else:
        remove_old_multiplayer(root, log)
    made = []
    for name, text in items:
        write_bat(guard.path(name), text)
        made.append(name)
    if multi:       # (review328g L2) the kept copy of an earlier Multiplayer launcher has been used: a later install must not bring it back
        try:
            if os.path.isfile(removed_copy(root)):
                clear_readonly(removed_copy(root))
                os.remove(removed_copy(root))
        except OSError:
            pass
    if melty:
        remove_stale_updater(root, log)
    # the log says how many friends and whether a key is set, never the addresses or the key
    log("[finish] launchers: %s%s" % (", ".join(made), " (%d friend address(es), room key %s)" % (nfr, "set" if key_set else "not set yet") if multi else ""))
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


def folder_shortcut(root, log=print, multi=False):
    """the shortcut in the install folder; a failure is logged and never stops the install. -> its path or "".
    multi = (s328 tmpzip) the multiplayer download's Multiplayer shortcut instead of the Solo one"""
    lnk, bat = (brand.MULTI_SHORTCUT, brand.MULTI_LAUNCHER) if multi else (brand.SHORTCUT, brand.LAUNCHER)
    try:
        p = make_shortcut(root, lnk, os.path.join(root, bat), root, shortcut_icon(root), MULTI_DESC if multi else DESC)
    except RuntimeError as e:
        log("[finish] could not make %s (%s): start %s instead" % (lnk, e, bat))
        return ""
    log("[finish] shortcut: %s" % p)
    return p


def desktop_shortcut(root, desktop="", multi=False):
    """the done screen's "Add a desktop shortcut". desktop "" = the real one (tests pass a folder). -> the path; RuntimeError in
    plain words. multi (s328 tinvite) = the multiplayer download's Multiplayer shortcut instead of the Solo one"""
    name, lnk = (brand.MULTI_LAUNCHER, brand.MULTI_SHORTCUT) if multi else (brand.LAUNCHER, brand.SHORTCUT)
    bat = os.path.join(root, name)
    if not os.path.isfile(bat):
        raise RuntimeError("%s was not found in:\n%s" % (name, root))
    try:
        return make_shortcut(desktop, lnk, bat, root, shortcut_icon(root), MULTI_DESC if multi else DESC)
    except RuntimeError as e:
        raise RuntimeError("Could not add the shortcut to your desktop (%s). You can start the game from the folder instead." % e)


def play(root, popen=None, multi=False):
    """the Play button: the launcher by its fixed name from cwd=root (never a path on cmd's line: & or ^ in a folder name).
    -> {} or {"error": plain words}. The game is not tied to the installer window: it keeps running when that closes.
    multi (s328 tmpzip) = the Play together button of the multiplayer download: the Multiplayer launcher"""
    name = brand.MULTI_LAUNCHER if multi else brand.LAUNCHER
    bat = os.path.join(root, name)
    if not os.path.isfile(bat):
        return {"error": "%s was not found in:\n%s" % (name, root)}
    if sys.platform != "win32" and popen is None:
        return {"error": "Starting the game from here only works on Windows."}
    cmd = os.path.join(os.environ.get("SystemRoot", "C:/Windows"), "System32", "cmd.exe")
    try:
        (popen or subprocess.Popen)([cmd, "/c", ".\\" + name], cwd=root, close_fds=True,
                                    creationflags=getattr(subprocess, "CREATE_NEW_CONSOLE", 0) |
                                    getattr(subprocess, "CREATE_NEW_PROCESS_GROUP", 0))
    except OSError as e:
        return {"error": "Could not start the game: %s" % e}
    return {}


def version_ok(v):
    return bool(v) and bool(re.fullmatch(r"[0-9A-Za-z._+-]{1,40}", v))
