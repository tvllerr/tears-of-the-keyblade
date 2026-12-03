"""Tears of the Keyblade (s320 kh2bake): find and check the player's own KINGDOM HEARTS HD 1.5+2.5 ReMIX folder (Steam or Epic).

Sora's model, moves, hit windows, sounds, effects and HUD are baked from it on the player's PC (kbuild step "sora", the bake
tools in tools/kh2bake). It is only ever READ.

COPY of Legend of Kairi's installer (D:/SoraBotW/src/sw-a41 tools/installer/installer.py: KH2_DIRNAME, KH2_EXE, KH2_BUILDS,
check_kh2, steam_kh2, epic_kh2 at commit 639685bb; same project owner), with Tears of the Keyblade's words. The exe table must
stay the same as the copied sorabuild's (sb.CFG_KEYS "kh2exe" + fxrec_ldr.h KH2_RVAS: an address column for each build).
"""
import hashlib
import json
import os
import re
import sys

KH2_DIRNAME = "KINGDOM HEARTS -HD 1.5+2.5 ReMIX-"
KH2_EXE = "KINGDOM HEARTS II FINAL MIX.exe"
# the KH2 FM exes Sora's files can be baked from (fxrec_ldr.h KH2_RVAS has an address column for each) -> store, image dir
KH2_BUILDS = {"2548F1191FE6587A34947952763CE6BB4F3B5C1A": ("Steam", "dt"),
              "F9758C7782C4DD03C5BF8A4BCCE9D897CB21CD62": ("Epic", "en")}


def sha1(path):
    h = hashlib.sha1()
    try:
        with open(path, "rb") as f:
            for b in iter(lambda: f.read(1 << 20), b""):
                h.update(b)
    except OSError:
        return ""
    return h.hexdigest().upper()


def check_kh2(path):
    """-> (ok, message, info). The Steam or Epic KINGDOM HEARTS HD 1.5+2.5 ReMIX folder (the KH2 FM exe + Image/dt on Steam,
    Image/en on Epic; the packages are the same files). info: exe, img, dir, build ("Steam" / "Epic")."""
    if not path:
        return False, "Choose your KINGDOM HEARTS HD 1.5+2.5 ReMIX folder (Steam or Epic).", {}
    p = path
    if os.path.basename(p.rstrip("/\\")).lower() in ("dt", "en"):    # picked Image/dt or Image/en itself
        p = os.path.dirname(os.path.dirname(p.rstrip("/\\")))
    elif os.path.basename(p.rstrip("/\\")).lower() == "image":
        p = os.path.dirname(p.rstrip("/\\"))
    exe = os.path.join(p, KH2_EXE)
    imgs = [s for s in ("dt", "en") if os.path.isfile(os.path.join(p, "Image", s, "kh2_first.hed"))]
    if not os.path.isfile(exe) or not imgs:
        return False, "This is not the KINGDOM HEARTS HD 1.5+2.5 ReMIX folder (no %s / Image/dt or Image/en)." % KH2_EXE, {}
    build = KH2_BUILDS.get(sha1(exe))
    if not build:
        return False, ("Your %s is not the Steam or Epic release this mod is made for (other versions are not supported)."
                       % KH2_EXE), {}
    store, sub = build
    if sub not in imgs:
        return False, "This %s KINGDOM HEARTS folder has no Image/%s." % (store, sub), {}
    img = os.path.join(p, "Image", sub)
    return True, "KINGDOM HEARTS HD 1.5+2.5 ReMIX (%s)." % store, {"exe": exe.replace("\\", "/"), "img": img.replace("\\", "/"),
                                                                   "dir": p.replace("\\", "/"), "build": store}


def steam_kh2():
    """the Steam KH2 folder, from the registry + libraryfolders.vdf, or ''"""
    if sys.platform != "win32":
        return ""
    try:
        import winreg
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam") as k:
            steam = winreg.QueryValueEx(k, "SteamPath")[0]
    except OSError:
        return ""
    libs = [steam]
    try:
        vdf = open(os.path.join(steam, "steamapps", "libraryfolders.vdf"), encoding="utf-8", errors="replace").read()
        libs += [m.replace("\\\\", "\\") for m in re.findall(r'"path"\s+"([^"]+)"', vdf)]
    except OSError:
        pass
    for lib in libs:
        d = os.path.join(lib, "steamapps", "common", KH2_DIRNAME)
        if os.path.isfile(os.path.join(d, KH2_EXE)):
            return os.path.normpath(d).replace("\\", "/")
    return ""


def epic_kh2():
    """the Epic Games Store KH2 folder, from the Epic launcher's install manifests (<ProgramData>/Epic/EpicGamesLauncher/Data/
    Manifests/*.item, json with InstallLocation): the first one holding the KH2 FM exe + Image/en, or ''"""
    if sys.platform != "win32":
        return ""
    d = os.path.join(os.environ.get("PROGRAMDATA") or "C:/ProgramData", "Epic", "EpicGamesLauncher", "Data", "Manifests")
    try:
        names = sorted(n for n in os.listdir(d) if n.lower().endswith(".item"))
    except OSError:
        return ""
    for n in names:
        try:
            with open(os.path.join(d, n), encoding="utf-8", errors="replace") as f:
                loc = json.load(f).get("InstallLocation") or ""
        except (OSError, ValueError, AttributeError):
            continue
        if loc and os.path.isfile(os.path.join(loc, KH2_EXE)) and os.path.isfile(os.path.join(loc, "Image", "en", "kh2_first.hed")):
            return os.path.normpath(loc).replace("\\", "/")
    return ""


def find_kh2():
    """the player's KH2 folder found by itself (TOK_KH2_DIR overrides, for tests), Steam first, or '' """
    if "TOK_KH2_DIR" in os.environ:
        return os.environ["TOK_KH2_DIR"]
    return steam_kh2() or epic_kh2()
