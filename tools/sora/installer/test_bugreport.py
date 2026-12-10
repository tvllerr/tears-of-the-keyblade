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


def test_mp_scrub(base):
    """(s328 tinvite, LoK test_gameside run_bugreport net rules) the Multiplayer launcher in the zip loses PEERS / ROOMKEY / PLAYERNAME
    values (not %variables%, not empty), any file loses ROOMKEY= / SORA_NET_KEY= / SORA_NET_PEERS= / SORA_NET_NAME= values (a log, totk.ini),
    friends' addresses were IP-scrubbed already, "peers=3" in a log and the version stay"""
    root, dest = os.path.join(base, "mproot"), os.path.join(base, "mpdest")
    os.makedirs(dest)
    key, name, host = "tears-k3y5-x7pq-m2n4", "SecretSora", "buddyrig.tail9.ts.net"
    bat = "\r\n".join(["@echo off",
                       'rem example:  set "PEERS=%s:7792,100.64.1.2:7792"' % host,
                       'set "PEERS=%s:7792,100.64.1.2:7792"' % host, 'set "ROOMKEY=%s"' % key, 'set "PLAYERNAME=%s"' % name, 'set "NETPORT="',
                       'set "TOTK_SORA_NET_PEERS=%PEERS%"', 'set "TOTK_SORA_NET_KEY=%ROOMKEY%"', 'set "TOTK_SORA_NET_NAME=%PLAYERNAME%"',
                       "set TOTK_SORA_NET_KEY=%s" % key, 'set "KEEP=1"', ""])
    fakes.write(os.path.join(root, brand.LAUNCHER), "@echo off\r\nrem solo\r\n")
    fakes.write(os.path.join(root, "Play Tears of the Keyblade Multiplayer.bat"), bat)
    fakes.write(os.path.join(root, "logs", "totk.log"),
                "[tnet] peers=3 live peers 2 version 0.1.1-alpha\nTOTK_SORA_NET_KEY=%s\nPLAYERNAME = %s\nSORA_NET_PEERS=%s:7792 100.64.9.9\n"
                "TOTK_SORA_NET_NAME=%%PLAYERNAME%%\nROOMKEY=\n" % (key, name, host))
    fakes.write(os.path.join(root, "totk.ini"), "[net]\nTOTK_SORA_NET_KEY=%s\nTOTK_SORA_NET_NAME=%s\nfoo=1\n" % (key, name))
    fakes.write(os.path.join(root, "manifest.json"), '{"version": "0.1.1-alpha"}')
    ps1 = os.path.join(root, brand.BUGREPORT_PS1)
    kgame.write_bat(ps1, bugreport.ps_text())
    env = dict(os.environ, TOK_BUGREPORT_DIR=dest, SORA_ROOT=root + "\\")
    p = subprocess.run([PSE, "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", ps1], capture_output=True, timeout=180,
                       stdin=subprocess.DEVNULL, env=env)
    out = p.stdout.decode("mbcs", "replace") + p.stderr.decode("mbcs", "replace")
    assert p.returncode == 0 and "Done." in out, out
    names, raw = zip_of(dest)
    blob = {n: b.decode("utf-8", "replace") for n, b in raw.items()}
    allt = "\n".join(blob.values())
    for secret in (key, name, host, "100.64.1.2", "100.64.9.9", "buddyrig"):
        assert secret not in allt, (secret, [n for n, t in blob.items() if secret in t])
    mb = blob["launchers/Play Tears of the Keyblade Multiplayer.bat"]
    for keep in ("PEERS=<removed>", "ROOMKEY=<removed>", "PLAYERNAME=<removed>", 'set "NETPORT="', 'TOTK_SORA_NET_PEERS=%PEERS%',
                 'TOTK_SORA_NET_KEY=%ROOMKEY%', 'TOTK_SORA_NET_NAME=%PLAYERNAME%', 'set "KEEP=1"'):
        assert keep in mb, (keep, mb)
    lg = blob["logs/totk.log"]
    assert "peers=3 live peers 2 version 0.1.1-alpha" in lg and "TOTK_SORA_NET_KEY=<removed>" in lg and "PLAYERNAME =<removed>" in lg \
        and "SORA_NET_PEERS=<removed>" in lg and "TOTK_SORA_NET_NAME=%PLAYERNAME%" in lg and lg.rstrip().endswith("ROOMKEY="), lg
    ini = blob["install_folder/totk.ini"]
    assert "TOTK_SORA_NET_KEY=<removed>" in ini and "TOTK_SORA_NET_NAME=<removed>" in ini and "foo=1" in ini, ini
    assert "0.1.1-alpha" in blob["install_folder/manifest.json"] and blob["launchers/" + brand.LAUNCHER] == "@echo off\r\nrem solo\r\n"
    print("OK   bug report multiplayer scrub: launcher copy, log, totk.ini (key / friends / name gone, %variables% + peers=3 stay)")


def test_mp_scrub_values(base):
    """(review328g M1 / L4 / L5) the player's name, a friend's name and a long Windows user name leave the game log in the shapes the
    game really prints (LoK [net] on: ... name "X", hello from "X", peer N joined: X ip, peer N "X" left, clash with X), by value too;
    a key line without "=" in totk.ini; %partial values are NOT kept; whole %NAME% is"""
    root, dest = os.path.join(base, "mvroot"), os.path.join(base, "mvdest")
    os.makedirs(dest)
    key, mine, buddy, longuser = "tears-m9n8-b7v6-c5x4", "Anna Quill", "Buddy Bob", "Christopher Smith"
    bat = "\r\n".join(["@echo off", 'set "PEERS=buddyrig.tail9.ts.net:7792"', 'set "ROOMKEY=%s"' % key, 'set "PLAYERNAME=%s"' % mine,
                       'set "TOTK_SORA_NET_KEY=%ROOMKEY%"', 'set "TOTK_SORA_NET_NAME=%ROOMKEY"', ""])
    fakes.write(os.path.join(root, "Play Tears of the Keyblade Multiplayer.bat"), bat)
    fakes.write(os.path.join(root, "logs", "totk.log"),
                '[net] on: UDP port 7792, player 1, name "%s", 1 pin(s), up to 4 peers\n[net] hello from "%s" (player 2, peer 1)\n'
                '[net] peer 1 joined: %s 100.64.1.2:7792\n[net] peer 1 "%s" left (BYE)\n[net] player id clash with %s: now 3\n'
                'name "%s" plays (default name)\nports 7792 peers=2\n' % (mine, buddy, buddy, buddy, buddy, longuser[:15]))
    fakes.write(os.path.join(root, "totk.ini"), "[net]\nsora_net_key %s\nsora_net_name=%s\n" % (key, mine))
    fakes.write(os.path.join(root, "manifest.json"), '{"version": "0.1.1-alpha"}')
    ps1 = os.path.join(root, brand.BUGREPORT_PS1)
    kgame.write_bat(ps1, bugreport.ps_text())
    env = dict(os.environ, TOK_BUGREPORT_DIR=dest, SORA_ROOT=root + "\\", USERNAME=longuser)
    p = subprocess.run([PSE, "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", ps1], capture_output=True, timeout=180,
                       stdin=subprocess.DEVNULL, env=env)
    out = p.stdout.decode("mbcs", "replace") + p.stderr.decode("mbcs", "replace")
    assert p.returncode == 0 and "Done." in out, out
    names, raw = zip_of(dest)
    blob = {n: b.decode("utf-8", "replace") for n, b in raw.items()}
    for secret in (key, mine, buddy, longuser[:15], "buddyrig"):
        assert not [n for n, t in blob.items() if secret.lower() in t.lower()], (secret, [n for n, t in blob.items() if secret.lower() in t.lower()])
    lg = blob["logs/totk.log"]
    assert "peers=2" in lg and "[net] on: UDP port 7792, player 1" in lg, lg
    mb = blob["launchers/Play Tears of the Keyblade Multiplayer.bat"]
    assert "TOTK_SORA_NET_KEY=%ROOMKEY%" in mb and "TOTK_SORA_NET_NAME=<removed>" in mb, mb       # whole %NAME% kept, %partial removed
    print("OK   bug report scrub by value: game-printed names, long user name, key line without =")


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
        test_mp_scrub(base)
        test_mp_scrub_values(base)
        test_hang(base)
    print("test_bugreport: all passed")


if __name__ == "__main__":
    main()
