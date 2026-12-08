"""Tests for "Make bug report.bat" + make_bug_report.ps1 (s324 polish, gap audit L1): Legend of Kairi's bug report tests
(D:/SoraBotW/src/sw-a41 tools/installer/test_gameside.py run_bugreport / test_bugreport_text / test_scrub / test_bugreport_hang)
with Tears' files and without the multiplayer scrub rules. Through the real cmd.exe / powershell.exe, only fake folders in the
scratch folder (TOK_TEST_TMP); the zip goes to a scratch folder (TOK_BUGREPORT_DIR), never the real Desktop. vulkaninfo: the
real one in System32 runs in test 2 (read only, as on a player's PC); test 4 uses a stand-in that hangs.
    python tools/sora/installer/test_bugreport.py"""
import os
import shutil
import subprocess
import sys
import time
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import brand  # noqa: E402
import bugreport  # noqa: E402
import fakes  # noqa: E402
import kgame  # noqa: E402

SYS = os.environ.get("SystemRoot", r"C:\Windows")
CMD = os.path.join(SYS, "System32", "cmd.exe")
PSE = os.path.join(SYS, "System32", "WindowsPowerShell", "v1.0", "powershell.exe")


def zip_of(dest):
    zs = [f for f in os.listdir(dest) if f.startswith(brand.NAME + " bug report ") and f.endswith(".zip")]
    assert len(zs) == 1, zs
    z = zipfile.ZipFile(os.path.join(dest, zs[0]))
    names = [n for n in z.namelist() if not n.endswith("/")]
    assert all("\\" not in n for n in names), names
    return names, {n: z.read(n) for n in names}


def test_text():
    """1. the .bat is CRLF + ascii, runs the .ps1 with -File, no -Command / Invoke-Expression; the .ps1 is ascii CRLF"""
    t = bugreport.bat_text()
    assert t.isascii() and "\r\n" in t and "\n" not in t.replace("\r\n", ""), "CRLF"
    assert "Invoke-Expression" not in t and "-Command" not in t and "chcp" not in t
    assert '-File "%~dp0make_bug_report.ps1"' in t and 'set "SORA_ROOT=%~dp0"' in t and "exit /b 0" in t and "pause" in t
    ps = bugreport.ps_text()
    assert ps.isascii() and "\r\n" in ps and "\n" not in ps.replace("\r\n", "") and "Invoke-Expression" not in ps
    assert "$env:SORA_ROOT" in ps and "Tears of the Keyblade bug report " in ps and "KAIRI_" not in ps and "Legend" not in ps.split("\r\n", 2)[2]
    assert "tvllerr/tears-of-the-keyblade/issues" in ps and (os.environ.get("USERNAME") or "\0") not in ps   # (no personal name: the Windows user name, as sora_totk_diag.h)
    assert brand.BUGREPORT == "Make bug report.bat" and brand.BUGREPORT_PS1 == "make_bug_report.ps1" and kgame.LAUNCHER_REV >= 19
    print("OK   bug report text")


def make_root(base, name):
    root = os.path.join(base, name)
    files = {"logs/totk.log": "LAST LOG\n", "logs/totk.1.log": "PREV LOG\n", "build-cache/logs/compile.log": "COMPILE LOG\n",
             "manifest.json": '{"version": "0.1.1-alpha"}', "keyblade-install.json": '{"done": true}', "totk.ini": "[x]\nfoo=1\n",
             "profile/save/slot0/progress.sav": "SAVE", "sora-data/sora_model.bin": "DATA", "sora-data/hud/hud.bin": "HUD",
             "totk.exe": "EXE", "build-cache/gen/a.c": "GENERATED"}
    for rel, t in files.items():
        fakes.write(os.path.join(root, *rel.split("/")), t)
    return root


def test_run(base, name, short=False):
    """2. the real .bat under cmd.exe from an install folder whose name holds cmd specials (and through its 8.3 short path):
    one zip with the logs, install logs, manifest, install record, totk.ini, launchers, data_listing, systeminfo + vulkaninfo;
    no saves, no game files, no generated code"""
    root = make_root(base, name)
    dest = os.path.join(base, "dest " + str(short))
    os.makedirs(dest)
    info = {"path": os.path.join(base, "TotK Recomp"), "python": os.path.join(base, "TotK Recomp", "build-kit", "python", "python.exe")}

    class G:
        @staticmethod
        def path(*a):
            return os.path.join(root, *a)
    made = kgame.write_launchers(root, info, G, log=lambda *a: None)
    assert brand.BUGREPORT in made and brand.BUGREPORT_PS1 in made, made
    bat = os.path.join(root, brand.BUGREPORT)
    if short:   # %~dp0 is then short: the listing must still cut the right names
        q = subprocess.run('cmd /c for %I in ("' + bat + '") do @echo %~sI', capture_output=True, timeout=30, stdin=subprocess.DEVNULL)
        sb = q.stdout.decode("mbcs", "replace").strip()
        if not sb or "~" not in sb or not os.path.isfile(sb):
            print("SKIP bug report (8.3 path): no 8.3 short names on this volume")
            return
        bat = sb
    env = dict(os.environ, TOK_BUGREPORT_DIR=dest)
    p = subprocess.run('"%s" /c ""%s""' % (CMD, bat), capture_output=True, timeout=180, stdin=subprocess.DEVNULL, env=env)
    out = p.stdout.decode("mbcs", "replace") + p.stderr.decode("mbcs", "replace")
    assert "Done." in out and "was unexpected" not in out, out
    names, blob = zip_of(dest)
    need = ["logs/totk.log", "logs/totk.1.log", "install_logs/compile.log", "install_folder/manifest.json",
            "install_folder/keyblade-install.json", "install_folder/totk.ini", "launchers/" + brand.LAUNCHER,
            "launchers/" + brand.BUGREPORT, "launchers/" + brand.BUGREPORT_PS1, "systeminfo.txt", "data_listing.txt",
            "vulkaninfo.txt", "scrub_notes.txt"]
    missing = [n for n in need if n not in names]
    bad = [n for n in names if "progress.sav" in n or "totk.exe" in n or "a.c" == n.split("/")[-1] or "sora_model.bin" in n]
    assert not missing and not bad, (missing, bad, names, out)
    si = blob["systeminfo.txt"].decode("utf-8", "replace")
    assert "GPU:" in si or "GPU (wmic):" in si, si
    assert "RAM:" in si and "Windows:" in si, si
    assert blob["logs/totk.log"].strip() == b"LAST LOG"
    listing = blob["data_listing.txt"].decode("utf-8-sig", "replace").splitlines()
    assert any(l.startswith("sora-data\\sora_model.bin") for l in listing) and any(l.startswith("sora-data\\hud\\hud.bin") for l in listing), listing
    print("OK   bug report %s%s: %d files in the zip" % (name, " (8.3 path)" if short else "", len(names)))


def test_scrub(base):
    """3. the zip holds no IPs, Windows user name or PC name; versions / timestamps / loopback stay; a UTF-16 file is left out,
    a log with stray NULs kept and scrubbed (LoK test_scrub without the net rules)"""
    root, dest = os.path.join(base, "sroot"), os.path.join(base, "sdest")
    os.makedirs(dest)
    log = ("12:34:56 Tears of the Keyblade 0.1.1-alpha build 1.4.3 data 10.0.26200.1.5\n"
           "addr 100.64.12.200:7790 local 127.0.0.1:7790 any 0.0.0.0 bad 999.1.2.3\n"
           "v6 fd7a:115c:a1e0::1234:5678 and 2001:db8:0:0:0:0:0:1 and fe80::1%12 ts 2026-11-09 01:02:03:456 Foo::bar\n"
           "path C:\\Users\\Zorbax\\AppData\\Local\\x and C:/Users/Other Person/y and D:\\Users\\Jane Doe\\z; host ZORBOX-PC ok; ab zorbax. zorbaxx\n")
    fakes.write(os.path.join(root, "logs", "totk.log"), log)
    fakes.write(os.path.join(root, "build-cache", "logs", "lift.log"), "C:\\Users\\Zorbax\\kit\n")
    fakes.write(os.path.join(root, "manifest.json"), '{"version": "0.1.1-alpha"}')
    fakes.write(os.path.join(root, "logs", "bin.log"), "peer 100.1.2.3 Zorbax\r\n".encode("utf-16"))
    fakes.write(os.path.join(root, "logs", "prev.log"),
                b"12:34:56 crash at 0x00007FF6A1B2C3D4 peer 100.9.8.7:7790 C:\\Users\\Zorbax\\x\n" + b"\x00" * 512 + b"tail line\n")
    ps1 = os.path.join(root, brand.BUGREPORT_PS1)
    kgame.write_bat(ps1, bugreport.ps_text())
    env = dict(os.environ, TOK_BUGREPORT_DIR=dest, SORA_ROOT=root + "\\", USERNAME="Zorbax", COMPUTERNAME="ZORBOX-PC")
    p = subprocess.run([PSE, "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", ps1], capture_output=True, timeout=180,
                       stdin=subprocess.DEVNULL, env=env)
    out = p.stdout.decode("mbcs", "replace") + p.stderr.decode("mbcs", "replace")
    assert p.returncode == 0 and "Done." in out, out
    names, raw = zip_of(dest)
    blob = {n: b.decode("utf-8", "replace") for n, b in raw.items()}
    allt = "\n".join(blob.values()).lower()
    for bad in ("100.64.12.200", "zorbax ", "zorbax\\", "zorbax.", "zorbox", "other person", "jane", "fd7a:115c", "2001:db8", "fe80::1"):
        assert bad not in allt, (bad, blob)
    lg = blob["logs/totk.log"]
    for keep in ("0.1.1-alpha", "build 1.4.3", "10.0.26200.1.5", "12:34:56", "127.0.0.1", "0.0.0.0", "999.1.2.3",
                 "2026-11-09 01:02:03:456", "Foo::bar", "zorbaxx"):
        assert keep in lg, (keep, lg)
    assert "addr <ip>:7790" in lg and "\\Users\\<user>\\AppData" in lg and "/Users/<user>/y" in lg and "host <pc> ok" in lg and "ab <user>." in lg, lg
    assert "logs/bin.log" not in blob and "bin.log" in blob["scrub_notes.txt"], list(blob)
    assert blob["logs/prev.log"] == "12:34:56 crash at 0x00007FF6A1B2C3D4 peer <ip>:7790 C:\\Users\\<user>\\x\ntail line\n", repr(blob["logs/prev.log"])
    assert "NUL bytes removed: logs\\prev.log" in blob["scrub_notes.txt"], blob["scrub_notes.txt"]
    assert "Users\\<user>\\kit" in blob["install_logs/lift.log"] and "0.1.1-alpha" in blob["install_folder/manifest.json"]
    print("OK   bug report scrub")


def test_hang(base):
    """4. (LoK s293 bugzip) vulkaninfo hangs and a child it started keeps its pipes open, a log is locked by another program, a file
    in the report folder stays locked: the zip is still made in bounded time, with the --summary second try and notes saying so"""
    import msvcrt
    root, dest, fk = (os.path.join(base, n) for n in ("hroot", "hdest", "fake vk"))
    for d in (os.path.join(root, "logs"), dest, fk):
        os.makedirs(d, exist_ok=True)
    fakes.write(os.path.join(root, "logs", "totk.log"), "LAST LOG\n")
    fakes.write(os.path.join(root, "logs", "locked.log"), "LOCKED LOG " * 100)
    fake = os.path.join(fk, "vulkaninfo.cmd")
    with open(fake, "w", newline="\r\n") as f:
        f.write("@echo off\n"
                "echo layers_disable=[%VK_LOADER_LAYERS_DISABLE%]\n"
                'if "%~1"=="--summary" (\n'
                "  echo SUMMARY OK\n"
                "  exit /b 0\n"
                ")\n"
                "echo VK FULL START\n"
                "echo VK STDERR LINE 1>&2\n"
                "ping -n 47 127.0.0.1\n"
                "echo NEVER HERE\n")
    ps1 = os.path.join(root, brand.BUGREPORT_PS1)
    kgame.write_bat(ps1, bugreport.ps_text())
    lockf = open(os.path.join(root, "logs", "locked.log"), "rb")
    try:
        msvcrt.locking(lockf.fileno(), msvcrt.LK_NBRLCK, 1100)        # another program holds a byte-range lock on this log
        env = dict(os.environ, TOK_BUGREPORT_DIR=dest, SORA_ROOT=root + "\\", TOK_BUGREPORT_VULKANINFO=fake,
                   TOK_BUGREPORT_VK_MS="3000", TOK_BUGREPORT_TEST_LOCK="held_open.txt")
        # output into a FILE, not a pipe: the fake's ping inherits PowerShell's handles, and a pipe would keep THIS test waiting (LoK)
        ofn = os.path.join(base, "ps_out.txt")
        t0 = time.time()
        with open(ofn, "wb") as of:
            p = subprocess.run([PSE, "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", ps1],
                               stdout=of, stderr=subprocess.STDOUT, timeout=40, stdin=subprocess.DEVNULL, env=env)
        dt = time.time() - t0
        with open(ofn, "rb") as of:
            out = of.read().decode("mbcs", "replace")
        assert p.returncode == 0 and "Done." in out, out
        names, raw = zip_of(dest)
        blob = {n: b.decode("utf-8", "replace") for n, b in raw.items()}
        vt, vn = blob.get("vulkaninfo.txt", ""), blob.get("vulkaninfo_notes.txt", "")
        assert "VK FULL START" in vt and "layers_disable=[]" in vt and "NEVER HERE" not in vt, (vt, names)
        assert "VK STDERR LINE" in blob.get("vulkaninfo_err.txt", ""), names
        vs = blob.get("vulkaninfo_summary.txt", "")
        assert "SUMMARY OK" in vs and "layers_disable=[~implicit~]" in vs, (vs, out)
        assert "try 1" in vn and "did not finish in 3 s: stopped" in vn and "cut off at the end" in vn, vn
        assert "try 2, vulkaninfo --summary (VK_LOADER_LAYERS_DISABLE=~implicit~): finished in" in vn and "exit code 0" in vn, vn
        sn = blob.get("scrub_notes.txt", "")
        assert "held_open.txt" not in names and "could not be read or scrubbed" in sn and "held_open.txt" in sn, (sn, names)
        assert blob.get("logs/totk.log", "").strip() == "LAST LOG", names
        si = blob.get("systeminfo.txt", "")
        assert "could not copy" in si and "locked.log" in si, si
        assert dt < 30, dt
        print("OK   bug report: hung vulkaninfo + its child holding the pipes, a locked log, a locked report file: zip made in %.1f s" % dt)
    finally:
        try:
            lockf.seek(0)
            msvcrt.locking(lockf.fileno(), msvcrt.LK_UNLCK, 1100)
        except OSError:
            pass
        lockf.close()
        # the fake's ping (it would end on its own in ~46 s): found by its own command line, stopped by PID (LoK)
        q = subprocess.run([PSE, "-NoProfile", "-Command",
                            "Get-CimInstance Win32_Process -Filter \"Name='PING.EXE'\" | Where-Object { $_.CommandLine -like '*-n 47 127.0.0.1*' } | "
                            "ForEach-Object { $_.ProcessId }"], capture_output=True, timeout=60, stdin=subprocess.DEVNULL)
        for pid in q.stdout.decode("ascii", "replace").split():
            if pid.isdigit():
                subprocess.run([os.path.join(SYS, "System32", "taskkill.exe"), "/PID", pid, "/F"], capture_output=True, timeout=30)
        time.sleep(1)


def main():
    test_text()
    if sys.platform != "win32":
        print("test_bugreport: the runs are skipped (Windows only)")
        return
    with fakes.scratch("bugrep") as base:
        test_run(base, "Tears (x86) & Co^ 100%")
        test_run(base, "Tears plain", short=True)
        test_scrub(base)
        test_hang(base)
    print("test_bugreport: all passed")


if __name__ == "__main__":
    main()
