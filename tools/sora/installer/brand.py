"""Tears of the Keyblade (Sora in TotK, s319): every name, folder and address the installer uses, in one place.

Tears of the Keyblade is its own mod with its own installer: nothing here is shared with Legend of Kairi (the BotW mod), so
the two can sit side by side on one PC (own window title, own state folder, own update repo, own signing message).
"""
NAME = "Tears of the Keyblade"
APP_ID = "TearsOfTheKeyblade"                 # the release name in manifest.json, the update's User-Agent
DEFAULT_VERSION = "0.1.0-alpha"               # the release's manifest.json wins
WINDOW_TITLE = NAME

# The TotK Recomp release the mod's runtime is built on (D:/SoraTotK branch sora-totk starts at tag v0.5.2-rc1). The player's
# TotK Recomp install must be of this release: its build kit (clang, deps, ninja, PGO profile) compiles our totk.exe.
UPSTREAM_RELEASE = "0.5.2-rc1"
GAME_VERSION = "1.4.3"                        # the only game update the mod's addresses are for (main+0x... of 1.4.3)
VTAG = "v143"                                 # build_game.py's --version name of 1.4.3

# Files and folders in the install folder (= the unpacked release folder)
RECORD = "keyblade-install.json"              # what this folder's install did: steps, inputs, the files it made
LAUNCHER = "Play Tears of the Keyblade.bat"
UPDATER = "Update Tears of the Keyblade.bat"
UNINSTALLER = "Uninstall Tears of the Keyblade.bat"
BUGREPORT = "Make bug report.bat"            # (s324 polish, LoK gameside.BUGREPORT) bugreport.py: one zip of the logs + systeminfo
BUGREPORT_PS1 = "make_bug_report.ps1"         # its PowerShell half, run with -File (LoK gameside.BUGREPORT_PS1)
SHORTCUT = "Tears of the Keyblade.lnk"
# (s328 tmpzip, LoK twopkg) the multiplayer download's own launcher + shortcut (only the multiplayer download writes them)
MULTI_LAUNCHER = "Play Tears of the Keyblade Multiplayer.bat"
MULTI_SHORTCUT = "Tears of the Keyblade Multiplayer.lnk"
REMOVED_DIR = (".installer-ui", "removed")    # (LoK gameside.REMOVED_DIR) the Multiplayer launcher kept as text when the
                                              # single-player download is installed over it (friends + room key inside)
ICON_REL = ("tools", "installer", "ui", "keyblade.ico")
SORA_DATA = "sora-data"                       # sora_model.bin, sora_pose.bin, sora_motion.bin, sora_hits.bin, sfx\sfx.bin,
                                              # fx\fx.bin, hud\hud.bin, hud\cmd.bin + the menu's hud\camp*, itempic, lock,
                                              # lvup, levels\ (s320 kh2bake: BAKED on the player's PC from their own KINGDOM
                                              # HEARTS files; the bake's work files are in build-cache\kh2bake)
BUILD_CACHE = "build-cache"                   # gen/ (the lifted C), build/ (objects), logs/
UI_STATE = ".installer-ui"                    # lock, the Edge window profile
DOWNLOAD = ".keyblade-download"               # the self-updater's download folder

# The player's last choices live in the install folder itself (<root>/.installer-ui/choices.json): nothing in %LOCALAPPDATA%.
# Where TotK Recomp's own setup remembers the player's install folder (installer/recent.py upstream); TOK_TOTK_RECENT overrides.
TOTK_RECENT_DIRNAME = "TotK Recomp"

# Updates: GitHub releases of this repo (NOT made yet: the user creates it before the first release).
REPO = "tvllerr/tears-of-the-keyblade"
CHANNEL = "stable"                            # only full (non-draft, non-prerelease) releases are taken
API = "https://api.github.com/repos/%s/releases" % REPO
DL_PREFIX = "https://github.com/%s/releases/download/" % REPO
UA = APP_ID + "-Updater"
SIG_PREFIX = "tears-of-the-keyblade-update-v1"   # signed text's first line: a Legend of Kairi signature never fits here


# (s328 tmpzip, LoK pkgkind.py) the two downloads of one release: the single-player zip keeps the old name; the multiplayer one
# adds -multiplayer (pkgkind.py has the rest of the rules)
MP_SUFFIX = "-multiplayer"
# (s336 melty, Melty review) the Melty download (pkgkind.is_melty: no self-updater) adds -melty, so it is never mistaken for the
# GitHub zip of the same version (and the GitHub updater, which asks for the exact name, never takes it)
MELTY_SUFFIX = "-melty"


def asset_name(version, multi=False, melty=False):
    return "Tears-of-the-Keyblade-%s%s%s.zip" % (version, MP_SUFFIX if multi else "", MELTY_SUFFIX if melty else "")
