"""(s328 tmpzip) host test of the two GitHub downloads of one Tears of the Keyblade release (single player / multiplayer;
port of Legend of Kairi's test_twopkg.py, s293 twopkg): the names, the manifest key, the DLL kind check (udpnet_markers +
mkzip.kind_mismatch), the two launchers through the real cmd.exe (the net settings each one hands the game), the game side of each
download (kgame.write_launchers: no Multiplayer launcher in the single-player one; switching there and back keeps the friends +
room key), what the finish step does with each kind, the updater picking only its own kind, and mkzip building both folders.
No socket, no game, no PowerShell shortcut. Nothing real is read or written (scratch = TOK_TEST_TMP).
    python tools/sora/installer/test_twopkg.py"""
import hashlib
import json
import os
import pathlib
import re
import subprocess
import sys
import types
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import brand  # noqa: E402
import fakes  # noqa: E402
import kbuild  # noqa: E402
import kgame  # noqa: E402
import mkzip  # noqa: E402
import pkgkind  # noqa: E402
import selfupdate  # noqa: E402
import sigcheck  # noqa: E402
import test_mkzip  # noqa: E402  (its fake bake kit)
import udpnet_markers  # noqa: E402

CMD = os.path.join(os.environ.get("SystemRoot", r"C:\Windows"), "System32", "cmd.exe")
SP_DLL = b"MZ...KERNEL32.dll\0USER32.dll\0totk.exe\0TOTK_SORA_NET\0[tnet] single player driver\0"
MP_DLL = (b"MZ...WS2_32.dll\0\0sendto\0\0recvfrom\0Noise_IXpsk2_25519_ChaChaPoly_BLAKE2b\0KairiRoomPSK/v16\0Co-op Tests\0"
          b"TOTK_SORA_NET\0")


class G:
    """kbuild.Guard's shape for write_launchers: paths inside root"""
    def __init__(self, root):
        self.root = root

    def path(self, *a):
        return os.path.join(self.root, *a)


def test_names():
    v = "0.1.0-alpha"
    assert pkgkind.win_asset(v, False) == "Tears-of-the-Keyblade-0.1.0-alpha.zip" == brand.asset_name(v)   # the single-player name stays
    assert pkgkind.win_asset(v, True) == "Tears-of-the-Keyblade-0.1.0-alpha-multiplayer.zip" == brand.asset_name(v, True)
    assert pkgkind.zip_top(v, False) == "Tears-of-the-Keyblade-0.1.0-alpha" and pkgkind.zip_top(v, True) == "Tears-of-the-Keyblade-0.1.0-alpha-multiplayer"
    # an updater of one kind never takes the other's name
    assert pkgkind.win_asset(v, True) != pkgkind.win_asset(v, False)
    for m, want in (({}, False), ({"multiplayer": True}, True), ({"multiplayer": "yes"}, False), ({"multiplayer": 1}, False),
                    ({"multiplayer": False}, False), (None, False), ("x", False)):
        assert pkgkind.is_multi(m) is want, m
    assert pkgkind.label(True) == "multiplayer" and pkgkind.label(False) == "single player"
    print("OK   names + manifest key")


def test_markers(d):
    sp, mp, mix = (os.path.join(d, n) for n in ("sp.dll", "mp.dll", "mix.dll"))
    fakes.write(sp, SP_DLL)
    fakes.write(mp, MP_DLL)
    fakes.write(mix, b"MZ...WS2_32.dll\0\0sendto\0\0recvfrom\0")        # sockets, no room (a broken build)
    assert udpnet_markers.kind(sp) == "none" and udpnet_markers.kind(mp) == "udp" and udpnet_markers.kind(mix).startswith("mixed")
    assert udpnet_markers.main(["--want", "none", sp]) == 0 and udpnet_markers.main(["--want", "none", mp]) == 1
    assert udpnet_markers.main(["--want", "udp", mp]) == 0 and udpnet_markers.main(["--want", "udp", sp, mp]) == 1
    v = "0.1.0-alpha"
    assert mkzip.kind_mismatch(False, sp, v, "x/" + pkgkind.win_asset(v, False)) == []
    assert mkzip.kind_mismatch(True, mp, v, "x/" + pkgkind.win_asset(v, True)) == []
    assert "a multiplayer DLL" in mkzip.kind_mismatch(False, mp, v)[0]
    assert "a DLL without UDP net" in mkzip.kind_mismatch(True, sp, v)[0]
    assert "mixed" in mkzip.kind_mismatch(False, mix, v)[0]
    assert "looks for" in mkzip.kind_mismatch(True, mp, v, pkgkind.win_asset(v, False))[0]
    assert "cannot read" in mkzip.kind_mismatch(True, os.path.join(d, "none.dll"), v)[0]
    # the real drivers (read only), when this PC has them: s328 measured the single-player driver "none", the SORA_TOTK_NET=1 one "udp"
    for envn, want in (("TOK_REAL_SP_DLL", "none"), ("TOK_REAL_MP_DLL", "udp")):
        p = os.environ.get(envn)
        if p and os.path.isfile(p):
            assert udpnet_markers.kind(p) == want, (envn, udpnet_markers.kind(p))
            print("     real DLL %s: %s" % (envn, want))
    print("OK   DLL kind markers + mkzip.kind_mismatch")


def fake_install(base, name):
    """an install folder the launchers can run in: a fake TotK Recomp, totk.exe, the key files; -> (root, totk info)"""
    root = os.path.join(base, name)
    totk = os.path.join(base, "TotK Recomp " + name)
    fakes.write(os.path.join(totk, "romfs", "romfs.bin"))
    fakes.write(os.path.join(root, "totk.exe"))
    for k in kgame.KEY_FILES:
        fakes.write(os.path.join(root, brand.SORA_DATA, *k.split("/")))
    return root, {"path": totk, "python": os.path.join(totk, "build-kit", "python", "python.exe")}


def run_probe(root, text, env_extra=None, clean=True):
    """write the launcher with its start line swapped for a dump of the net environment and run it under the real cmd.exe
    -> (exit code, output, {NAME: value} of every TOTK_SORA_NET* / TOTK_SORA_HPSCALE the game would get)"""
    probe = text.replace('start "" "%~dp0totk.exe"', "echo ---ENV\r\nset TOTK_SORA_NET\r\nset TOTK_SORA_HPSCALE\r\necho ---END")
    assert probe != text
    name = "probe.bat"
    with open(os.path.join(root, name), "wb") as f:
        f.write(probe.encode("ascii"))
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith("TOTK_")}
    env.update(env_extra or {})
    r = subprocess.run([CMD, "/c", ".\\" + name], cwd=root, stdin=subprocess.DEVNULL, capture_output=True, timeout=60, env=env)
    out = (r.stdout + r.stderr).decode("mbcs", "replace")
    got = {}
    if "---ENV" in out:
        for ln in out.split("---ENV", 1)[1].split("---END")[0].splitlines():
            if "=" in ln and ln.upper().startswith("TOTK_SORA_"):
                k, v = ln.split("=", 1)
                got[k.upper()] = v
    return r.returncode, out, got


POLLUTED = {n: "leak" for n in kgame.NET_ENV}


def test_launchers(d):
    if sys.platform != "win32":
        print("SKIP launchers through cmd.exe (Windows only)")
        return
    root, info = fake_install(d, "run (x86) & co")
    # Solo (the same text in both downloads): every inherited net setting is cleared, TOTK_SORA_NET=0 is pinned
    solo = kgame.launcher_text(info)
    code, out, got = run_probe(root, solo, POLLUTED)
    # (s328 review328g M2) TOTK_SORA_NET_SET is pinned to a lone comma: a variable beats a totk.ini line (cfg.c raw_get: getenv first),
    # and strtok(",", ",") gives no token, so a totk.ini "sora_net_set = net=1" starts nothing from the Solo launcher
    assert code == 0 and got == {"TOTK_SORA_NET": "0", "TOTK_SORA_NET_SET": ","}, (code, got, out)
    code, out, got = run_probe(root, solo, {})
    assert code == 0 and got == {"TOTK_SORA_NET": "0", "TOTK_SORA_NET_SET": ","}, (code, got, out)
    # a polluted totk.ini (what the game would read when the variable is NOT set): co-op stays off with the launcher's environment
    ini = {"sora_net": "1", "sora_net_set": "net=1", "sora_net_key": "a good room key 1", "sora_net_peers": "100.64.1.2:7792",
           "sora_netboss": "1", "sora_nethl": "1"}
    eff = {k.upper(): v for k, v in ini.items()}
    eff.update(got)                                    # environment first, the ini only for what is not set
    assert eff["TOTK_SORA_NET"] == "0" and [x for x in eff["TOTK_SORA_NET_SET"].split(",") if x] == [], eff
    # (the other co-op keys, NETBOSS / NETHL / NETBATCH ..., are read only behind NET.on: sora_totk_netboss.h:628 "!NET.on" return)
    assert all(('set "%s="' % n) in solo for n in kgame.NET_ENV) and solo.index('set "TOTK_SORA_NET=0"') < solo.index('start "" ')
    assert "ROOMKEY" not in solo and 'set "PEERS' not in solo and "TOTK_SORA_NET=1" not in solo and "nopeers" not in solo
    # Multiplayer, filled in: exactly the settings the game reads (names = tools/sora/driver/sora_totk_net.h)
    mtext = kgame.launcher_text(info, True, "friend-pc:7792,100.64.1.2:7793", "a good room key 1", "0.1.0-alpha", "Bo", 7800, "50")
    code, out, got = run_probe(root, mtext, POLLUTED)
    want = {"TOTK_SORA_NET": "1", "TOTK_SORA_NET_NAME": "Bo", "TOTK_SORA_NET_PORT": "7800",
            "TOTK_SORA_NET_PEERS": "friend-pc:7792,100.64.1.2:7793", "TOTK_SORA_NET_KEY": "a good room key 1",
            "TOTK_SORA_NET_RELEASE": "0.1.0-alpha", "TOTK_SORA_HPSCALE": "50"}
    assert code == 0 and got == want, (code, got, out)
    # default port: NO NET_PORT at all (the game's own 7792); no name: the Windows user name; no HPSCALE: cleared; BIND / SET cleared
    mtext = kgame.launcher_text(info, True, "friend-pc:7792", "a good room key 1", "0.1.0-alpha")
    code, out, got = run_probe(root, mtext, dict(POLLUTED, USERNAME="Some User"))
    assert code == 0 and "TOTK_SORA_NET_PORT" not in got and "TOTK_SORA_HPSCALE" not in got and "TOTK_SORA_NET_BIND" not in got \
        and "TOTK_SORA_NET_SET" not in got and got["TOTK_SORA_NET_NAME"] == "Some User" and got["TOTK_SORA_NET"] == "1", (got, out)
    code, out, got = run_probe(root, kgame.launcher_text(info, True, "friend-pc:7792", "a good room key 1", "0.1.0-alpha", "", kgame.NET_PORT), {"TOTK_SORA_NET_PORT": "9999"})
    assert "TOTK_SORA_NET_PORT" not in got, got           # an inherited port never leaks into a default-port start
    # no release id (a dev folder): the game's default stays (nothing set), a bad one never goes on a line
    for rel in ("", "bad id & x", "0.1 0"):
        t = kgame.launcher_text(info, True, "a:7792", "a good room key 1", rel)
        assert "TOTK_SORA_NET_RELEASE=" not in t.split('set "TOTK_SORA_NET=1"')[1], rel
    # stops: no friend yet / no key: a message, exit 1, never the start line
    for peers, key, msg in ((kgame.PLACEHOLDER, "a good room key 1", "needs your friends' addresses"),
                            ("", "a good room key 1", "needs your friends' addresses"),
                            ("friend-pc:7792", "", "needs a room key")):
        code, out, got = run_probe(root, kgame.launcher_text(info, True, peers, key, "0.1.0-alpha"))
        assert code == 1 and msg in out and "---ENV" not in out and not got, (peers, key, code, out)
    # values that cannot sit on a .bat line are dropped, never written: a quote / % / line break in the key, name, port, peers
    evil = kgame.launcher_text(info, True, 'a:7792" & calc', 'k"ey 1234567890', "0.1.0-alpha", 'Ty"ler', 70, "500")
    assert "calc" not in evil and 'k"ey' not in evil and 'Ty"ler' not in evil and 'set "NETPORT="' in evil and 'set "HPSCALE="' in evil
    assert 'set "PEERS=%s"' % kgame.PLACEHOLDER in evil and 'set "ROOMKEY="' in evil and 'set "PLAYERNAME="' in evil
    # the existing launcher rules hold for the Multiplayer one too: every echo of a path is quoted, the key files are checked
    for line in mtext.split("\r\n"):
        if line.strip().startswith("echo") and ("%" in line or "\\" in line):
            assert '"' in line, line
    os.remove(os.path.join(root, brand.SORA_DATA, *kgame.KEY_FILES[0].split("/")))
    code, out, got = run_probe(root, mtext)
    assert code == 1 and "files are incomplete" in out and not got, out
    print("OK   launchers through cmd.exe: Solo clears + pins TOTK_SORA_NET=0, Multiplayer sets NET / NAME / PORT (only != 7792) / PEERS / KEY / RELEASE / HPSCALE, stops without friend or key")


def test_marked_lines(d):
    """the marked-line format (= Legend of Kairi's): what kgame.bat_value reads back, hand edits included"""
    p = os.path.join(d, "marked.bat")
    fakes.write(p, '\r\n'.join(['rem set "PEERS=ignored:1"', 'set PEERS=a:7792,b:7792', "set  ROOMKEY = tom & jerry 1999 ", 'SET "PLAYERNAME=Kai"',
                                'set "NETPORT=7801"', 'set "HPSCALE=100"']) + '\r\n')
    assert kgame.bat_value(p, "PEERS") == "a:7792,b:7792" and kgame.bat_value(p, "ROOMKEY") == "tom"          # unquoted form stops at &
    fakes.write(p, 'set "ROOMKEY=tom & jerry 1999"\r\nset "PEERS="\r\n')
    assert kgame.bat_value(p, "ROOMKEY") == "tom & jerry 1999" and kgame.bat_value(p, "PEERS") == "" and kgame.has_line(p, "PEERS")
    assert not kgame.has_line(p, "NETPORT") and kgame.bat_value(os.path.join(d, "missing.bat"), "PEERS") == ""
    assert kgame.MARKED == ("PEERS", "ROOMKEY", "PLAYERNAME", "NETPORT", "HPSCALE")
    t = kgame.launcher_text({"path": os.path.join(d, "t"), "python": os.path.join(d, "p")}, True, "a:7792", "key key key 12", "0.1.0-alpha", "Kai", 7801, "100")
    q = os.path.join(d, "text.bat")
    fakes.write(q, t.encode())
    k = kgame.kept_values(q)
    assert k == {"peers": "a:7792", "key": "key key key 12", "name": "Kai", "port": 7801, "hpscale": "100"}, k
    assert kgame.kept_values(os.path.join(d, "missing.bat")) == {"peers": kgame.PLACEHOLDER, "key": "", "name": "", "port": 7792, "hpscale": ""}
    for n in kgame.MARKED:       # every marked name is exactly one line of the launcher
        assert len(kgame.marked_re(n).findall(t)) == 1, n
    assert kgame.hpscale_str("50") == "50" and kgame.hpscale_str("101") == "" and kgame.hpscale_str("x") == "" and kgame.hpscale_str(None) == ""
    assert kgame.port_str(7792) == "" and kgame.port_str("7793") == "7793" and kgame.port_str(80) == "" and kgame.port_str("x") == ""
    print("OK   marked lines: read back (quoted / unquoted / hand edits), one line each, values checked")


def test_game_side(d):
    root, info = fake_install(d, "game side")
    root_logs = []
    g = G(root)
    sp, mpm = {"release": brand.APP_ID, "version": "0.1.0-alpha"}, {"release": brand.APP_ID, "version": "0.1.0-alpha", "multiplayer": True}
    mb = os.path.join(root, brand.MULTI_LAUNCHER)
    # the single-player download in a fresh folder: the old five launchers, no Multiplayer one
    made = kgame.write_launchers(root, info, g, root_logs.append, sp)
    assert made == [brand.LAUNCHER, brand.UPDATER, brand.UNINSTALLER, brand.BUGREPORT, brand.BUGREPORT_PS1] and not os.path.exists(mb), made
    assert kgame.write_launchers(root, info, g, lambda s: None) == made           # no manifest = single player (the old call)
    # the multiplayer download over it (switching): its launcher with the friends + key of the box
    logs = []
    made = kgame.write_launchers(root, info, g, logs.append, mpm, {"peers": "friend-pc:7792", "key": "switch key 12", "name": "Bo", "port": 7794})
    assert made[1] == brand.MULTI_LAUNCHER and os.path.isfile(mb), made
    assert kgame.kept_values(mb) == {"peers": "friend-pc:7792", "key": "switch key 12", "name": "Bo", "port": 7794, "hpscale": ""}
    assert "TOTK_SORA_NET_RELEASE=0.1.0-alpha" in open(mb).read()
    assert any("1 friend address(es), room key set" in l for l in logs) and not any("switch key" in l or "friend-pc" in l for l in logs), logs
    # a re-install / update with no box values: the launcher's own lines are kept; a hand edit wins over the box's saved values
    kgame_edit = open(mb, encoding="utf-8").read().replace('set "HPSCALE="', 'set "HPSCALE=100"')
    fakes.write(mb, kgame_edit.encode())
    kgame.write_launchers(root, info, g, lambda s: None, dict(mpm, version="0.1.1-alpha"), {"peers": "other:7792", "key": "box key 123456", "name": "Box", "port": 7795})
    assert kgame.kept_values(mb) == {"peers": "friend-pc:7792", "key": "switch key 12", "name": "Bo", "port": 7794, "hpscale": "100"}
    assert "TOTK_SORA_NET_RELEASE=0.1.1-alpha" in open(mb).read()               # the release id follows the version
    # the box's Save (now) wins over everything
    kgame.write_launchers(root, info, g, lambda s: None, mpm, {"peers": ["a:7792", "b:7792"], "key": "fresh key 1234", "name": "", "port": 7792, "now": True})
    assert kgame.kept_values(mb)["peers"] == "a:7792,b:7792" and kgame.kept_values(mb)["key"] == "fresh key 1234" and kgame.kept_values(mb)["name"] == ""
    kgame.write_launchers(root, info, g, lambda s: None, mpm, {"peers": "friend-pc:7792", "key": "switch key 12", "name": "Bo", "port": 7794, "now": True})
    # back to the single-player download: the Multiplayer launcher + its shortcut go, kept as text, never as a .bat
    fakes.write(os.path.join(root, brand.MULTI_SHORTCUT), b"lnk")
    logs = []
    made = kgame.write_launchers(root, info, g, logs.append, sp)
    kept = os.path.join(root, *brand.REMOVED_DIR, brand.MULTI_LAUNCHER + ".txt")
    assert brand.MULTI_LAUNCHER not in made and not os.path.exists(mb) and not os.path.exists(os.path.join(root, brand.MULTI_SHORTCUT)), made
    assert kgame.bat_value(kept, "ROOMKEY") == "switch key 12" and "friend-pc" in open(kept, encoding="utf-8").read() and not kept.endswith(".bat")
    assert any("single-player download" in l for l in logs) and not any("switch key" in l or "friend-pc" in l for l in logs), logs
    # and the multiplayer download once more, no box values (Update): friends, key, name AND port come back from the moved-aside copy
    kgame.write_launchers(root, info, g, lambda s: None, mpm)
    assert kgame.kept_values(mb) == {"peers": "friend-pc:7792", "key": "switch key 12", "name": "Bo", "port": 7794, "hpscale": "100"}   # HPSCALE too
    # a hand-cleared key in an existing launcher is NOT refilled from the old copy (the copy only fills a launcher that is not there)
    fakes.write(mb, open(mb, encoding="utf-8").read().replace("switch key 12", "").encode())
    kgame.write_launchers(root, info, g, lambda s: None, mpm)
    assert kgame.kept_values(mb)["key"] == ""
    # a fresh install of the multiplayer download: no friend, no key (the launcher is written and stops with a message)
    root2, info2 = fake_install(d, "game side fresh")
    kgame.write_launchers(root2, info2, G(root2), lambda s: None, mpm)
    assert kgame.kept_values(os.path.join(root2, brand.MULTI_LAUNCHER)) == {"peers": kgame.PLACEHOLDER, "key": "", "name": "", "port": 7792, "hpscale": ""}
    # unsafe saved values never reach a launcher
    kgame.write_launchers(root2, info2, G(root2), lambda s: None, mpm, {"peers": 'a:7792"', "key": "k%PATH%k 12345", "name": "x" * 40, "port": "7792"})
    assert kgame.kept_values(os.path.join(root2, brand.MULTI_LAUNCHER))["key"] == ""
    # uninstall removes the Multiplayer launcher + shortcut too
    assert brand.MULTI_LAUNCHER in kbuild.MADE and brand.MULTI_SHORTCUT in kbuild.MADE
    print("OK   game side: single player = the old launchers; switching both ways keeps friends + room key; unsafe values dropped; log never shows them")


def test_finish_step(d):
    """kbuild.step_finish / key_finish / current_finish for each kind (no shortcut: POWERSHELL is a missing file)"""
    old = kgame.POWERSHELL
    kgame.POWERSHELL = os.path.join(d, "no", "powershell.exe")
    try:
        for multi in (False, True):
            root, info = fake_install(d, "finish %d" % multi)
            man = {"release": brand.APP_ID, "version": "0.1.0-alpha"}
            if multi:
                man["multiplayer"] = True
            logs = []
            ctx = types.SimpleNamespace(root=root, totk=info, guard=G(root), log=logs.append, manifest=man,
                                        friends={"peers": "friend-pc:7792", "key": "finish key 12"})
            r = kbuild.step_finish(ctx)
            tried = [l for l in logs if "could not make" in l]
            assert (brand.MULTI_LAUNCHER in r["launchers"]) is multi and len(tried) == (2 if multi else 1), (multi, r, logs)
            assert ("multi_shortcut" in r) is multi
            assert kbuild.current_finish(ctx, r)
            k1 = kbuild.key_finish(ctx)
            ctx.manifest = dict(man, version="0.1.1-alpha")
            assert kbuild.key_finish(ctx) != k1, "a new version rewrites the launcher (it carries the release id)"
            ctx.manifest = man
            assert kbuild.key_finish(ctx) == k1
            ctx.manifest = dict(man, multiplayer=not multi) if multi else dict(man, multiplayer=True)
            assert kbuild.key_finish(ctx) != k1, "the other download over this folder rewrites the launchers"
            assert not kbuild.current_finish(ctx, r), "the other kind's launcher set is not current"
    finally:
        kgame.POWERSHELL = old
    # play(): the Multiplayer launcher by its fixed name
    seen = []
    fakes.write(os.path.join(d, "play", brand.MULTI_LAUNCHER))
    assert kgame.play(os.path.join(d, "play"), lambda *a, **k: seen.append(a), multi=True) == {} and seen[0][0][-1] == ".\\" + brand.MULTI_LAUNCHER
    assert "error" in kgame.play(os.path.join(d, "play"), lambda *a, **k: None) and "error" in kgame.play(d, lambda *a, **k: None, multi=True)
    print("OK   finish step: launchers + shortcuts per kind, the key changes with version and kind, uninstall list, Play button")


def test_selfupdate(d):
    """Update takes only the asset of the install's own kind, and refuses a zip of the other kind under its name"""
    priv = bytes(range(32))
    pub = sigcheck.public_of(priv).hex()
    srv = os.path.join(d, "srv")
    os.makedirs(srv)

    def release(ver, multi, zip_multi=None):
        name = pkgkind.win_asset(ver, multi)
        zp = os.path.join(srv, name)
        top = pkgkind.zip_top(ver, multi)
        zm = {"release": brand.APP_ID, "version": ver}
        if multi if zip_multi is None else zip_multi:
            zm["multiplayer"] = True
        with zipfile.ZipFile(zp, "w") as z:
            z.writestr(top + "/manifest.json", json.dumps(zm))
            for n in ("tools/installer/keyblade_setup.py", "kit/recomp/gen.py", "bin/sora_mod.dll"):
                z.writestr(top + "/" + n, "x")
        data = open(zp, "rb").read()
        sha = hashlib.sha256(data).hexdigest()
        sp = zp + ".sig"
        fakes.write(sp, sigcheck.sign(priv, sigcheck.message(name, len(data), sha)).hex() + "\n")
        return {"tag_name": "v" + ver, "draft": False, "prerelease": False, "assets": [
            {"name": name, "size": len(data), "digest": "sha256:" + sha, "browser_download_url": pathlib.Path(zp).as_uri()},
            {"name": name + ".sig", "size": os.path.getsize(sp), "browser_download_url": pathlib.Path(sp).as_uri()}]}

    def run(installed_multi, rels, *args):
        root = os.path.join(d, "inst %d" % installed_multi)
        m = {"release": brand.APP_ID, "version": "0.1.0-alpha"}
        if installed_multi:
            m["multiplayer"] = True
        fakes.write(os.path.join(root, "manifest.json"), json.dumps(m))
        fakes.write(os.path.join(root, brand.RECORD), json.dumps({"done": True}))
        api = os.path.join(srv, "rel.json")
        with open(api, "w") as f:
            json.dump(rels, f)
        p = subprocess.run([sys.executable, "-I", "-B", os.path.join(HERE, "selfupdate.py"), "--root", root, "--api", pathlib.Path(api).as_uri(),
                            "--pubkey", pub, "--yes", "--no-launch", *args], capture_output=True, text=True, input="")
        return p.returncode, p.stdout + p.stderr, root

    both = [release("0.2.0-alpha", False), release("0.2.0-alpha", True)]
    rc, out, root = run(False, both)
    assert rc == 0 and "(single player) is available" in out and os.path.isfile(os.path.join(root, brand.DOWNLOAD, "n", "manifest.json")), out
    assert "multiplayer" not in json.load(open(os.path.join(root, brand.DOWNLOAD, "n", "manifest.json")))
    rc, out, root = run(True, both)
    assert rc == 0 and "(multiplayer) is available" in out and json.load(open(os.path.join(root, brand.DOWNLOAD, "n", "manifest.json")))["multiplayer"] is True, out
    # a release with only the other kind's zip: nothing downloadable for this install
    rc, out, _ = run(True, [release("0.3.0-alpha", False)], "--check")
    assert rc == 1 and "multiplayer" in out and "Could not find" in out, out
    rc, out, _ = run(False, [release("0.3.0-alpha", True)], "--check")
    assert rc == 1 and "Could not find" in out, out
    # a multiplayer zip under the single-player name (a broken release) is never installed
    rc, out, root = run(False, [release("0.4.0-alpha", False, zip_multi=True)])
    assert rc == 1 and "is the multiplayer one, but this install is single player" in out and not os.path.isdir(os.path.join(root, brand.DOWNLOAD, "n")), out
    rc, out, root = run(True, [release("0.4.0-alpha", True, zip_multi=False)])
    assert rc == 1 and "is the single player one, but this install is multiplayer" in out, out
    # find_newest by itself: kind picks the name
    assert selfupdate.find_newest.__defaults__ == (False,)
    print("OK   selfupdate: each install takes only its own kind, refuses a zip of the other kind")


def build(base, multi, dll, kh2src, kh2kit, libs, zipname=None):
    out = os.path.join(base, "rel_mp" if multi else "rel_sp")
    man = mkzip.build_folder(out, "0.1.0-alpha", dll, libs, commit="abc123", kh2kit=kh2kit, kh2src=kh2src, multi=multi)
    zp = os.path.join(base, zipname or pkgkind.win_asset("0.1.0-alpha", multi))
    mkzip.write_zip(out, zp, "0.1.0-alpha", multi)
    return out, man, zp


def test_mkzip_both(base):
    """mkzip builds both folders from one tree with fake DLLs / libs / bake kit (dry: nothing real is built or packed)"""
    kh2src, kh2kit = test_mkzip.fake_kh2(base)
    libs = os.path.join(base, "libs")
    fakes.write(os.path.join(libs, "libtotkrt.a"), b"!<arch>\nfake v3")
    fakes.write(os.path.join(libs, "libtotkrt-v2.a"), b"!<arch>\nfake v2")
    sp_dll, mp_dll = fakes.write(os.path.join(base, "sp", "sora_mod.dll"), SP_DLL), fakes.write(os.path.join(base, "mp", "sora_mod.dll"), MP_DLL)
    out_sp, m_sp, z_sp = build(base, False, sp_dll, kh2src, kh2kit, libs)
    out_mp, m_mp, z_mp = build(base, True, mp_dll, kh2src, kh2kit, libs)
    assert "multiplayer" not in m_sp and m_sp["single_player"] is True, "the single-player manifest is as it was"
    assert m_mp["multiplayer"] is True and m_mp["single_player"] is False and pkgkind.is_multi(m_mp) and not pkgkind.is_multi(m_sp)
    f_sp, f_mp = set(m_sp["files"]), set(m_mp["files"])
    assert f_sp == f_mp, "one tree, one file list: only bin/sora_mod.dll differs (%s)" % sorted(f_sp ^ f_mp)[:5]
    diff = sorted(k for k in f_sp if m_sp["files"][k] != m_mp["files"][k])
    assert diff == ["bin/sora_mod.dll"], diff
    for need in ("tools/installer/pkgkind.py", "tools/installer/kgame.py", "tools/installer/selfupdate.py", "tools/installer/brand.py"):
        assert need in f_sp, need                    # imported by kgame / selfupdate / kbuild at the player's PC
    assert "tools/installer/udpnet_markers.py" not in f_sp and "tools/installer/test_twopkg.py" not in f_sp, "dev files stay out"
    assert os.path.basename(z_sp) == "Tears-of-the-Keyblade-0.1.0-alpha.zip" and os.path.basename(z_mp) == "Tears-of-the-Keyblade-0.1.0-alpha-multiplayer.zip"
    for zp, top in ((z_sp, "Tears-of-the-Keyblade-0.1.0-alpha"), (z_mp, "Tears-of-the-Keyblade-0.1.0-alpha-multiplayer")):
        with zipfile.ZipFile(zp) as z:
            assert {n.split("/", 1)[0] for n in z.namelist()} == {top}, zp
            assert json.loads(z.read(top + "/manifest.json"))["files"], zp
    # the MP zip's own files inside: the DLL it ships is the multiplayer one
    assert udpnet_markers.kind(os.path.join(out_mp, "bin", "sora_mod.dll")) == "udp" and udpnet_markers.kind(os.path.join(out_sp, "bin", "sora_mod.dll")) == "none"
    # the wrong DLL for the kind, the wrong zip name: refused before anything is written
    for multi, dll, want in ((True, sp_dll, "a DLL without UDP net"), (False, mp_dll, "a multiplayer DLL")):
        o = os.path.join(base, "refused_%d" % multi)
        try:
            mkzip.build_folder(o, "0.1.0-alpha", dll, libs, kh2kit=kh2kit, kh2src=kh2src, multi=multi)
            raise AssertionError("must be refused: " + want)
        except SystemExit as e:
            assert want in str(e) and "nothing was packed" in str(e), str(e)
        assert not os.path.exists(o), "refused before anything is written"
    for args, want in (([], "must be named Tears-of-the-Keyblade-0.1.0-alpha-multiplayer.zip"),):
        try:
            mkzip.main(["--out", os.path.join(base, "rel_x"), "--dll", mp_dll, "--runtime-libs", libs, "--kh2kit", kh2kit, "--multiplayer",
                        "--zip", os.path.join(base, "Tears-of-the-Keyblade-0.1.0-alpha.zip")])
            raise AssertionError("a multiplayer zip under the single-player name must be refused")
        except SystemExit as e:
            assert want in str(e), str(e)
    # the dry listing the report shows: set TOK_TWOPKG_LIST=<file> to write both lists (sizes + sha256) next to each other
    lst = os.environ.get("TOK_TWOPKG_LIST")
    if lst:
        with open(lst, "w", encoding="utf-8", newline="\n") as f:
            for name, man, zp in (("SINGLE PLAYER", m_sp, z_sp), ("MULTIPLAYER", m_mp, z_mp)):
                f.write("== %s: %s (%d files in manifest)\n" % (name, os.path.basename(zp), len(man["files"])))
                with zipfile.ZipFile(zp) as z:
                    top = os.path.basename(zp)[:-4]
                    names = sorted(n[len(top) + 1:] for n in z.namelist())
                f.write("   manifest keys: %s\n" % ", ".join(sorted(k for k in man if k != "files")))
                f.write("   files in the zip: %d (manifest.json is not in its own list)\n" % len(names))
                for n in names:
                    f.write("   %s\n" % n)
    print("OK   mkzip: both downloads from one tree (only bin/sora_mod.dll differs), names, tops, manifest key, wrong DLL / zip name refused, dev files out")


def main():
    with fakes.scratch("twopkg") as base:
        test_names()
        test_markers(base)
        test_marked_lines(base)
        test_launchers(base)
        test_game_side(base)
        test_finish_step(base)
        test_selfupdate(base)
        test_mkzip_both(base)
    print("test_twopkg: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
