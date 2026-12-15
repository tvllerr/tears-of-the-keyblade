"""Tears of the Keyblade: remove what the installer made in its folder (s319).

  python kuninstall.py --root <install folder> [--yes] [--delete-saves]

Removes the built game (totk.exe, romfs-index.bin, build-cache\\), Sora's copied files (sora-data\\, sora_mod.dll), the files
copied from TotK Recomp (DLLs, shader caches, romfs-patches*), the launchers, the folder shortcut, the desktop shortcut when
it points at this folder, and the record (a small one stays: the folder is ours, uninstalled). Kept unless --delete-saves:
profile\\ (the mod's saves) and totk.ini (its settings). Refused without this folder's install record (keyblade-install.json)
and in a TotK Recomp folder (totk-install.json): a manifest.json alone is not enough (s319 rev2 N3).
The release files (tools\\, kit\\, bin\\, manifest.json) stay: delete the folder itself afterwards if you like.
Nothing outside this folder is touched except that one desktop shortcut; the TotK Recomp and KINGDOM HEARTS folders never.
"""
import argparse
import os
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import brand  # noqa: E402
import kbuild  # noqa: E402
import kgame  # noqa: E402
import totkfind  # noqa: E402

SAVES = ("profile", "totk.ini")


def targets(root, delete_saves=False):
    # (review336m F4) the FULL list, also for a Melty-kind install: an Update .bat left from an earlier GitHub install (one
    # kgame.remove_stale_updater could not delete) goes too; a name that is not there is skipped below
    names = [n for n in kbuild.MADE if n != brand.UNINSTALLER]   # the running .bat stays (cmd reads it while it runs)
    try:
        names += [n for n in os.listdir(root) if n.startswith(totkfind.GAME_DIRS_PREFIX) and os.path.isdir(os.path.join(root, n))]
    except OSError:
        pass
    if delete_saves:
        names += list(SAVES)
    out = []
    for n in dict.fromkeys(names):
        p = os.path.join(root, n)
        if os.path.lexists(p):
            out.append(p)
    return out


def desktop_lnk_of(root, name=None):
    """the desktop shortcut path when it points at this folder's launcher (read through WScript.Shell), else "" """
    if sys.platform != "win32":
        return ""
    ps = ("$d=[Environment]::GetFolderPath('Desktop'); $p=Join-Path $d $env:TOK_LNK_NAME; "
          "if (Test-Path -LiteralPath $p) { $s=(New-Object -ComObject WScript.Shell).CreateShortcut($p); "
          "[Console]::Out.Write($p + [char]10 + $s.TargetPath) }")
    try:
        r = subprocess.run([kgame.POWERSHELL, "-NoProfile", "-NonInteractive", "-Command", ps],
                           env=dict(os.environ, TOK_LNK_NAME=name or brand.SHORTCUT), capture_output=True, timeout=60,
                           stdin=subprocess.DEVNULL, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
    except (OSError, subprocess.SubprocessError):
        return ""
    parts = r.stdout.decode("utf-8", "replace").split("\n")
    if len(parts) == 2 and totkfind.inside(parts[1].strip(), root):
        return parts[0].strip()
    return ""


def uninstall(root, delete_saves=False, log=print, desktop=None):
    """-> list of removed paths. Refuses (RuntimeError) when this is not a Tears of the Keyblade folder or the game runs.
    desktop: the desktop shortcut to remove (None = look it up; "" = none; tests pass a path)"""
    root = os.path.abspath(root)
    m = totkfind._read_json(os.path.join(root, "manifest.json")) or {}
    if m.get("release") != brand.APP_ID:
        raise RuntimeError("%s is not a %s folder (no manifest.json of it)." % (root, brand.NAME))
    # (s319 rev2 N3) a manifest alone is not enough: the folder must hold our install record, and never TotK Recomp's own
    # (a copied manifest.json in the TotK install must not let this delete its totk.exe, DLLs and caches)
    if os.path.exists(os.path.join(root, "totk-install.json")):
        raise RuntimeError("%s is a TotK Recomp folder (it has totk-install.json): nothing was removed." % root)
    rec = kbuild.read_record(root)
    if rec.get("release") != brand.APP_ID:
        raise RuntimeError("%s has no %s install record (%s): nothing was installed here, nothing was removed." % (
            root, brand.NAME, brand.RECORD))
    if kbuild.exe_running(os.path.join(root, "totk.exe")):
        raise RuntimeError("%s is running. Close the game first." % brand.NAME)
    guard = kbuild.Guard(root, [rec.get("totk"), rec.get("kh2"), rec.get("sora")])
    removed = []
    for p in targets(root, delete_saves):
        guard.check(p)
        if os.path.isdir(p) and not os.path.islink(p):
            shutil.rmtree(p)
        else:
            kgame.clear_readonly(p)         # (review328g L1) a launcher the player made read-only
            os.remove(p)
        removed.append(p)
    # a small record stays (s319 rev2 N3): it marks the folder as ours for a later run (--delete-saves afterwards), keeps
    # the TotK / KH2 paths read-only for the Guard, and has no "done" (the installer shows "not installed")
    left = {k: v for k, v in rec.items() if k in ("format", "release", "totk", "kh2", "sora")}
    left["uninstalled"] = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
    kbuild.write_record(guard, left)
    for d in ([desktop_lnk_of(root), desktop_lnk_of(root, brand.MULTI_SHORTCUT)] if desktop is None else [desktop]):
        if d and os.path.isfile(d) and d.lower().endswith(".lnk"):
            os.remove(d)
            removed.append(d)
    log("Removed %d items from %s%s." % (len(removed), root, "" if delete_saves else " (your mod saves in profile\\ and totk.ini stay)"))
    return removed


def main():
    ap = argparse.ArgumentParser(description="Remove what the %s installer made" % brand.NAME)
    ap.add_argument("--root", default=os.path.normpath(os.path.join(HERE, "..", "..")))
    ap.add_argument("--yes", action="store_true")
    ap.add_argument("--delete-saves", action="store_true", help="also delete profile\\ (the mod's saves) and totk.ini")
    a = ap.parse_args()
    root = os.path.realpath(a.root)
    if not a.yes:
        print("This removes the %s game that was built in\n  %s\n%s" % (
            brand.NAME, root, "INCLUDING your mod saves (profile\\)." if a.delete_saves else "Your mod saves (profile\\) and totk.ini stay."))
        print("Your TotK Recomp and KINGDOM HEARTS folders are not touched.")
        try:
            ans = input("Remove it? [y/N] ").strip().lower()
        except EOFError:
            ans = ""
        if ans not in ("y", "yes"):
            print("Nothing was removed.")
            return 2
    try:
        uninstall(root, a.delete_saves)
    except (RuntimeError, OSError) as e:
        print(str(e))
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
