"""Tests for the shortcuts + the launcher's paths (port of Legend of Kairi's test_shortcut.py): the .lnk in the install folder and the
'Add a desktop shortcut' one (into a scratch folder, never the real Desktop), for folder names with spaces and cmd's special
characters; the Play launcher's % escaping. Windows only; the game is never started.   python tools/sora/installer/test_shortcut.py"""
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import brand  # noqa: E402
import fakes  # noqa: E402
import kgame  # noqa: E402

PS = kgame.POWERSHELL
NAMES = ["with space & amp", "all & ( ) ! ^ ' , ; = x", "br[ack]et"]
DUMMY_BAT = '@echo off\r\necho ran> "%~dp0lnk_marker.txt"\r\n'     # stands in for the launcher: only writes a marker next to itself


def read_lnk(p):
    r = subprocess.run([PS, "-NoProfile", "-NonInteractive", "-Command",
                        "$s = (New-Object -ComObject WScript.Shell).CreateShortcut($env:LNK); "
                        "[Console]::OutputEncoding = New-Object Text.UTF8Encoding($false); "
                        "@($s.TargetPath, $s.WorkingDirectory, $s.IconLocation, [string]$s.WindowStyle) -join \"`n\""],
                       env=dict(os.environ, LNK=p), capture_output=True, timeout=60, stdin=subprocess.DEVNULL)
    parts = r.stdout.decode("utf-8", "replace").strip().split("\n")
    assert r.returncode == 0 and len(parts) == 4, (p, r.stdout, r.stderr)
    return [x.strip() for x in parts]


def same(a, b):
    return os.path.normcase(os.path.normpath(a)) == os.path.normcase(os.path.normpath(b))


def fake_install(root):
    os.makedirs(os.path.join(root, *brand.ICON_REL[:-1]), exist_ok=True)
    shutil.copy2(os.path.join(HERE, "ui", "keyblade.ico"), os.path.join(root, *brand.ICON_REL))
    with open(os.path.join(root, brand.LAUNCHER), "w", newline="") as f:
        f.write(DUMMY_BAT)


def main():
    if sys.platform != "win32":
        print("test_shortcut: skipped (Windows only)")
        return
    with fakes.scratch("lnk") as base:
        for name in NAMES:
            root = os.path.join(base, "root " + name)
            fake_install(root)
            logs = []
            p = kgame.folder_shortcut(root, logs.append)
            assert p and same(p, os.path.join(root, brand.SHORTCUT)) and os.path.isfile(p), (name, logs)
            tgt, wd, icon, style = read_lnk(p)
            assert same(tgt, os.path.join(root, brand.LAUNCHER)) and same(wd, root), (tgt, wd)
            assert same(icon.rsplit(",", 1)[0], os.path.join(root, *brand.ICON_REL)) and style == "1", (icon, style)
            desk = os.path.join(base, "Desktop " + name)
            os.makedirs(desk)
            d = kgame.desktop_shortcut(root, desk)
            assert same(d, os.path.join(desk, brand.SHORTCUT)) and same(read_lnk(d)[0], os.path.join(root, brand.LAUNCHER))
            # the Play button runs the launcher by its fixed name from the folder (here: the dummy that writes a marker)
            procs = []

            def popen(cmd, **k):
                procs.append((cmd, k))
                return subprocess.run(cmd, cwd=k["cwd"], capture_output=True, timeout=30)
            assert kgame.play(root, popen) == {}
            assert procs[0][0][-1] == ".\\" + brand.LAUNCHER and os.path.isfile(os.path.join(root, "lnk_marker.txt")), name
        # no launcher: plain words, no shortcut
        empty = os.path.join(base, "empty")
        os.makedirs(empty)
        try:
            kgame.desktop_shortcut(empty, base)
            raise AssertionError("must refuse")
        except RuntimeError as e:
            assert brand.LAUNCHER in str(e)
        assert "error" in kgame.play(empty, lambda *a, **k: None)
    # the launcher text: % doubled, backslashes, CRLF, the TotK paths quoted
    t = {"path": "D:/Games/100% TotK", "python": "D:/Games/100% TotK/build-kit/python/python.exe"}
    txt = kgame.launcher_text(t)
    assert 'set "TOK_TOTK=D:\\Games\\100%% TotK"' in txt and txt.count("\r\n") > 10 and "\n" not in txt.replace("\r\n", "")
    up = kgame.tool_bat_text(t["python"], "selfupdate.py", "update")
    assert '"D:\\Games\\100%% TotK\\build-kit\\python\\python.exe" -c' in up and "%%~dp0" not in up.split("-c", 1)[0]
    assert not kgame.bat_ok('D:/a"b') and kgame.bat_ok("D:/a & b")
    print("test_shortcut: ok")


if __name__ == "__main__":
    main()
