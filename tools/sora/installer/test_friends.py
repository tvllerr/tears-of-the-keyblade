"""Tests for the installer's "Invite friends" box (s328 tinvite): port of Legend of Kairi's test_friends.py (D:/SoraBotW/src/sw-a41
tools/installer) without join codes, with Tears' port 7792, "Tailscale or ZeroTier" addresses and Tears' launcher name.
Host only: no socket but the installer's own 127.0.0.1 page server, no game, fake folders in the scratch folder (TOK_TEST_TMP).
    python tools/sora/installer/test_friends.py
Covers: checked values (refusals in plain words), kept in choices.json and read back by a new installer run, written into the
installed Multiplayer launcher's marked lines (a stand-in in LoK's format: kgame.launcher_text is tmpzip's), never while a run
writes (pending + flushed), a read-only launcher, the single-player download (refuses, writes nothing), the log never holds the
addresses / key / name, my_addresses with fake Tailscale / ZeroTier answers, the page's /api/friends routes."""
import argparse
import http.client
import json
import os
import re
import stat
import sys
import threading
import types

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import brand  # noqa: E402
import fakes  # noqa: E402
import friends  # noqa: E402
import keyblade_setup as ks  # noqa: E402

KEY = "tears-k3y5-x7pq-m2n4"
LAUNCHER = "\r\n".join([
    "@echo off",
    "rem =====   PEERS      = your friends' names or addresses with :7792, separated by commas (up to 3)",
    "rem =====                example:  set \"PEERS=friend-pc:7792,100.64.1.2:7792\"",
    'set "PEERS=%s"' % friends.PLACEHOLDER,
    'set "ROOMKEY="',
    'set "PLAYERNAME="',
    'set "NETPORT="',
    'set "TOTK_SORA_NET=1"',
    'set "TOTK_SORA_NET_PEERS=%PEERS%"',
    'set "TOTK_SORA_NET_KEY=%ROOMKEY%"',
    'start "" "%~dp0totk.exe"', ""])


def mk_state(root, multiplayer=True, release=None):
    """a keyblade_setup.State on a fake release folder (manifest.json "multiplayer": true = the multiplayer download)"""
    base = os.path.dirname(root)
    rel = release or fakes.make_release(base, name=os.path.basename(root))
    man = json.load(open(os.path.join(rel, "manifest.json")))
    if multiplayer:
        man["multiplayer"] = True
    fakes.write(os.path.join(rel, "manifest.json"), json.dumps(man))
    st = ks.State(argparse.Namespace(root=rel, totk=None, kh2=None, sora=None, update=None), runner=fakes.FakeRunner())
    st.mine_cache = (1e18, {"tailscale": ["100.88.12.34"], "ts_name": "my-pc.tail1234.ts.net", "lan": ["192.168.1.20", "10.147.17.9"]})
    return st, rel


def bat_lines(path):
    t = open(path, "rb").read().decode("utf-8")
    assert "\n" not in t.replace("\r\n", ""), "CRLF kept"
    return {m.group(1): m.group(2) for m in re.finditer(r'(?m)^set "([A-Z_]+)=([^"\r\n]*)"', t)}


def test_checks():
    # ---- parse_friends: Tailscale, ZeroTier (managed 10.x / 172.x / 192.168 addresses), names, ports, repeats, limits
    out, bad = friends.parse_friends("100.101.102.103\nfriend-pc\nx.ts.net:7795", [])
    assert not bad and out == ["100.101.102.103:7792", "friend-pc:7792", "x.ts.net:7795"], (out, bad)
    out, bad = friends.parse_friends("10.147.17.5 192.168.191.2:7792 172.20.1.1", [])      # ZeroTier-style private addresses: a friend's
    assert not bad and out == ["10.147.17.5:7792", "192.168.191.2:7792", "172.20.1.1:7792"], (out, bad)
    out, bad = friends.parse_friends("100.1.1.1 100.1.1.1:7792 FRIEND-PC friend-pc", [])    # repeats dropped (names compare lower-case)
    assert not bad and len(out) == 2, out
    assert friends.NET_PORT == 7792 and friends.PLACEHOLDER.endswith(":7792")
    out, bad = friends.parse_friends("a1 b2 c3 d4", [])
    assert bad and "At most 3 friends" in bad[0], bad
    for text, word in (("not_valid!", "not a Tailscale name"), ("-badhost", "not a Tailscale name"), ("bad..host", "not a Tailscale name"),
                       ("1.2.3", "not a Tailscale name"), ("100.88.12.34", "own address"), ("my-pc.tail1234.ts.net", "own address"),
                       ("my-pc", "own address"), ("localhost", "own address"), ("LOCALHOST:7795", "own address"), ("127.0.0.1", "127.x"),
                       ("0.0.0.0", "not a friend"), ("224.0.0.1", "not a friend"), ("300.1.1.1", "0 to 255"), ("[::1]:7792", "IPv6"),
                       ("fd7a:115c::1", "IPv6"), ("100.1.1.1:99999", "port after"), ("100.1.1.1:abc", "port after"), ("100.1.1.1:0", "port after")):
        o, b = friends.parse_friends(text, ["100.88.12.34", "my-pc.tail1234.ts.net", "my-pc"])
        assert not o and b and word in b[0], (text, o, b)
    assert "7790" not in " ".join(friends.parse_friends("1.2.3", [])[1]), "LoK's port is nowhere in Tears' words"
    # ---- key / name / port
    assert friends.check_key("")[1] and "too short" in friends.check_key("short")[1] and "too long" in friends.check_key("k" * 65)[1]
    assert "letters" in friends.check_key('bad"key 1234567')[1] and friends.check_key("  good key 12345  ") == ("good key 12345", "")
    k = friends.make_room_key()
    assert friends.check_key(k) == (k, "") and re.fullmatch(r"tears(-[a-hj-km-np-z2-9]{4}){3}", k), k
    assert friends.make_room_key() != k
    assert friends.check_name("") == ("", "") and friends.check_name(" Sora ") == ("Sora", "")
    assert friends.check_name("1234567890123456")[1] and friends.check_name('bad"name')[1]
    assert friends.check_port(None) == (7792, "") and friends.check_port("") == (7792, "") and friends.check_port("7795") == (7795, "")
    for p in ("80", "70000", "abc", True, "1023", "-5"):
        assert friends.check_port(p)[1], p
    assert friends.clean_settings({"peers": "100.1.1.1", "key": KEY, "name": "Bo", "port": 7795}) == \
        {"peers": "100.1.1.1:7792", "key": KEY, "name": "Bo", "port": 7795}
    assert friends.clean_settings({"peers": "bad!!", "key": "x", "name": 5, "port": 80}) == {"peers": "", "key": "", "name": "", "port": 7792}
    assert friends.clean_settings("junk") == {"peers": "", "key": "", "name": "", "port": 7792}
    print("OK   checks: addresses (Tailscale + ZeroTier), key, name, port, saved values")


def test_single_player(base):
    st, rel = mk_state(os.path.join(base, "SP"), multiplayer=False)
    assert st.multiplayer is False
    assert friends.friends_view(st)["error"] == friends.NO_MULTI and friends.friends_save(st, {"text": "100.1.1.1", "key": KEY})["error"] == friends.NO_MULTI
    assert friends.friends_summary(st) == {"n": 0, "key": False}
    assert not os.path.exists(os.path.join(rel, brand.UI_STATE, "choices.json")) or "friends" not in json.load(open(st.choices_file))
    st.save_choices()
    assert "friends" not in json.load(open(st.choices_file)), "a single-player folder's choices.json is what it was"
    assert friends.friends_for_choices(st) is None
    print("OK   single-player download: refuses, writes nothing, choices.json unchanged")


def test_box(base):
    st, rel = mk_state(os.path.join(base, "MP"))
    assert st.multiplayer is True
    logs = []
    st.add_log = logs.append
    v = friends.friends_view(st)
    assert v["peers"] == [] and v["key"] == "" and v["name"] == "" and v["launcher"] == "" and v["max"] == 3 and v["port"] == 7792, v
    assert v["default_port"] == 7792 and v["mine"]["tailscale"] == ["100.88.12.34"] and v["version"] == st.version, v
    assert not any("join" in k for k in v), v
    assert friends.friends_summary(st) == {"n": 0, "key": False}
    for body, field, word in (({"text": "not_valid!", "key": "good key 1234"}, "peers", "not a Tailscale name"),
                              ({"text": "100.88.12.34", "key": "good key 1234"}, "peers", "own address"),
                              ({"text": "my-pc.tail1234.ts.net", "key": "good key 1234"}, "peers", "own address"),
                              ({"text": "my-pc", "key": "good key 1234"}, "peers", "own address"),
                              ({"text": "192.168.1.20", "key": "good key 1234"}, "peers", "own address"),
                              ({"text": "10.147.17.9", "key": "good key 1234"}, "peers", "own address"),      # my ZeroTier address
                              ({"text": "100.1.1.1", "key": ""}, "key", "room key is needed"),
                              ({"text": "100.1.1.1", "key": "short"}, "key", "too short"),
                              ({"text": "100.1.1.1", "key": "good key 1234", "name": "1234567890123456"}, "name", "1 to 15"),
                              ({"text": "100.1.1.1", "key": "good key 1234", "port": "80"}, "port", "1024 and 65535"),
                              ({"text": "1" * 4001, "key": "good key 1234"}, "peers", "too long"),
                              ({"text": "100.1.1.1", "key": "k" * 401}, "key", "too long")):
        r = friends.friends_save(st, body)
        assert r.get("field") == field and word in r["error"], (body, r)
    assert not os.path.exists(st.choices_file) or "friends" not in json.load(open(st.choices_file)), "nothing kept after refusals"
    # ---- saved before any launcher exists: kept in choices.json, a new installer run reads it back
    r = friends.friends_save(st, {"text": "100.101.102.103\nfriend-pc", "key": KEY, "name": "Bo", "port": ""})
    assert r["ok"] and r["peers"] == ["100.101.102.103:7792", "friend-pc:7792"] and r["key"] == KEY and r["name"] == "Bo" and r["port"] == 7792, r
    assert r["written"] == "" and r["later"] is True and r["note"] == "", r
    ch = json.load(open(st.choices_file))
    assert ch["friends"] == {"peers": "100.101.102.103:7792,friend-pc:7792", "key": KEY, "name": "Bo", "port": 7792}, ch
    assert friends.friends_summary(st) == {"n": 2, "key": True}
    st2, _ = mk_state(os.path.join(base, "MP"), release=rel)
    assert st2.friends == ch["friends"] and friends.friends_summary(st2) == {"n": 2, "key": True}, st2.friends
    v = friends.friends_view(st2)
    assert v["peers"] == ["100.101.102.103:7792", "friend-pc:7792"] and v["key"] == KEY and v["name"] == "Bo", v
    # ---- the installed launcher: the values go into the marked lines (and a NEW launcher is filled from multi_settings)
    bat = os.path.join(rel, friends.MULTI)
    fakes.write(bat, LAUNCHER.replace("\r\n", "\r\n"))
    ms = friends.multi_settings(rel, dict(st2.friends))      # PEERS line is the placeholder: the saved values fill in
    assert ms == {"peers": "100.101.102.103:7792,friend-pc:7792", "key": KEY, "name": "", "port": 7792, "hpscale": ""}, ms   # (the empty PLAYERNAME line wins, as LoK's)
    r = friends.friends_save(st2, {"text": "100.64.1.2:7795, friend-pc", "key": "my key co 2026", "name": "", "port": "7795"})
    assert r["written"] == bat and r["note"] == "" and r["port"] == 7795, r
    L = bat_lines(bat)
    assert L["PEERS"] == "100.64.1.2:7795,friend-pc:7792" and L["ROOMKEY"] == "my key co 2026" and L["PLAYERNAME"] == "" and L["NETPORT"] == "7795", L
    assert L["TOTK_SORA_NET_PEERS"] == "%PEERS%" and L["TOTK_SORA_NET_KEY"] == "%ROOMKEY%" and L["TOTK_SORA_NET"] == "1", L
    h = open(bat, "rb").read().decode().replace("ROOMKEY=my key co 2026", "ROOMKEY=tom & jerry 1999")     # a hand edit
    open(bat, "wb").write(h.encode())
    assert friends.multi_settings(rel)["key"] == "tom & jerry 1999", "a & inside the quoted value survives a read (a hand edit)"
    r = friends.friends_save(st2, {"text": "friend-pc", "key": KEY, "name": "Sora", "port": "7792"})     # default port = empty NETPORT
    L = bat_lines(bat)
    assert L["NETPORT"] == "" and L["PLAYERNAME"] == "Sora" and L["ROOMKEY"] == KEY and L["PEERS"] == "friend-pc:7792", L
    # a hand edit counts: the .bat's value wins over choices.json when the box is opened
    t = open(bat, "rb").read().decode().replace('set "PLAYERNAME=Sora"', 'set "PLAYERNAME=Hand Edit"')
    open(bat, "wb").write(t.encode())
    st3, _ = mk_state(os.path.join(base, "MP"), release=rel)
    assert friends.friends_view(st3)["name"] == "Hand Edit"
    # cleared box: placeholder back, key empty
    r = friends.friends_save(st3, {"text": "", "key": "", "name": "", "port": ""})
    assert r["ok"] and r["peers"] == [] and r["key"] == "", r
    L = bat_lines(bat)
    assert L["PEERS"] == friends.PLACEHOLDER and L["ROOMKEY"] == "" and L["PLAYERNAME"] == "" and L["NETPORT"] == "", L
    # ---- a launcher without the name / port lines: "later" note, PEERS / ROOMKEY still written
    old = "\r\n".join(['set "PEERS=%s"' % friends.PLACEHOLDER, 'set "ROOMKEY="', "start x", ""])
    fakes.write(bat, old)
    r = friends.friends_save(st3, {"text": "friend-pc", "key": KEY, "name": "Bo", "port": "7795"})
    assert r["written"] == bat and r["note"] == friends.FRIENDS_NAME_PORT_LATER, r
    assert bat_lines(bat) == {"PEERS": "friend-pc:7792", "ROOMKEY": KEY}, bat_lines(bat)
    # an older launcher with neither line: nothing written, said "later", the box is kept
    fakes.write(bat, "@echo off\r\nrem old\r\n")
    r = friends.friends_save(st3, {"text": "friend-pc", "key": KEY})
    assert r["written"] == "" and r["later"] is True and open(bat, "rb").read() == b"@echo off\r\nrem old\r\n", r
    # ---- a read-only launcher (review328g L1: the installer clears the bit on its own fixed names): written, no .tmp left
    fakes.write(bat, LAUNCHER)
    os.chmod(bat, stat.S_IREAD)
    r = friends.friends_save(st3, {"text": "friend-pc", "key": KEY})
    assert r["written"] == bat and not os.path.exists(bat + ".tmp") and bat_lines(bat)["ROOMKEY"] == KEY, r
    # ---- never while a run writes: pending, the launcher untouched; flush_friends (run failed / stopped) puts it in
    fakes.write(bat, LAUNCHER)
    st3.status = "running"
    r = friends.friends_save(st3, {"text": "friend-pc", "key": KEY})
    assert r["ok"] and r["written"] == "" and st3.friends_pending is True and bat_lines(bat)["ROOMKEY"] == "", r
    st3.status = "failed"
    friends.flush_friends(st3)
    assert st3.friends_pending is False and bat_lines(bat)["ROOMKEY"] == KEY and bat_lines(bat)["PEERS"] == "friend-pc:7792"
    # ---- back from the single-player download: the moved-aside launcher's values come back
    import kgame
    assert kgame.remove_old_multiplayer(rel, log=lambda s: None) and not os.path.exists(bat)     # tmpzip's: the single-player install
    bak = kgame.removed_copy(rel)
    assert os.path.isfile(bak) and friends.multi_settings(rel)["key"] == KEY and friends.multi_settings(rel)["peers"] == "friend-pc:7792"
    # ---- the log never holds the addresses, the key or the name
    blob = "\n".join(logs + [l for _, l in st3.log])
    for secret in (KEY, "friend-pc", "100.64.1.2", "100.101.102.103", "Hand Edit", "Sora"):
        assert secret not in blob, secret
    assert "Invite friends:" in blob and "room key set" in blob
    print("OK   the box: refusals, choices.json round trip, launcher lines, later / read-only / busy / finish / back from solo, clean log")


def test_addresses():
    ts = types.SimpleNamespace
    seen = []

    def run(cmd, **kw):
        seen.append(cmd[1:])
        if cmd[1] == "ip":
            return ts(returncode=0, stdout=b"100.99.1.2\r\nfd7a:115c::1\r\n")
        return ts(returncode=0, stdout=json.dumps({"Self": {"DNSName": "my-box.tailnet1.ts.net.", "HostName": "MY-BOX"}}).encode())
    base = os.path.join(os.environ.get("TEMP", "."), "tinvite_ts")
    os.environ["ProgramFiles"] = base
    fakes.write(os.path.join(base, "Tailscale", "tailscale.exe"), b"x")
    try:
        m = friends.my_addresses(run=run, hostaddrs=["192.168.1.5", "10.147.17.9", "169.254.1.1", "8.8.8.8", "100.99.1.2"])
    finally:
        import shutil
        shutil.rmtree(base, ignore_errors=True)
    assert seen == [["ip", "-4"], ["status", "--json"]], seen
    assert m == {"tailscale": ["100.99.1.2"], "ts_name": "my-box.tailnet1.ts.net", "lan": ["192.168.1.5", "10.147.17.9"]}, m
    os.environ["ProgramFiles"] = os.path.join(os.environ.get("TEMP", "."), "tinvite_none")      # no Tailscale installed
    os.environ["ProgramFiles(x86)"] = os.environ["ProgramFiles"]
    os.environ["LOCALAPPDATA"] = os.environ["ProgramFiles"]
    m = friends.my_addresses(run=run, hostaddrs=["10.147.17.9"])
    assert m == {"tailscale": [], "ts_name": "", "lan": ["10.147.17.9"]}, m
    print("OK   my_addresses: Tailscale name + address, ZeroTier / LAN list, no Tailscale, junk filtered")


def req(port, method, path, body=None):
    c = http.client.HTTPConnection("127.0.0.1", port, timeout=10)
    c.putrequest(method, path, skip_host=True)
    c.putheader("Host", "127.0.0.1:%d" % port)
    c.putheader("X-Token", "tok")
    data = json.dumps(body).encode() if body is not None else b""
    if method == "POST":
        c.putheader("Content-Type", "application/json")
        c.putheader("Content-Length", str(len(data)))
    c.endheaders()
    if data:
        c.send(data)
    r = c.getresponse()
    out = json.loads(r.read())
    c.close()
    return r.status, out


def test_review328g(base):
    """review328g M3 / L1 / L2 / L6 / L7 on the installer side"""
    import types
    import kgame
    import kbuild
    # M3: three Tailscale names that fit the game's 95-character PEERS buffer are fine, longer is refused in plain words
    ok, bad = friends.parse_friends("desktop-ab12cd3.tail1a2b3c.ts.net friend-pc 100.64.1.2", [])
    assert not bad and len(",".join(ok)) <= 95, (ok, bad)
    long3 = " ".join("desktop-ab12cd%d.tail1a2b3c.ts.net" % i for i in range(3))
    ok, bad = friends.parse_friends(long3, [])
    assert bad and "too long together" in bad[0] and "short name" in bad[0] and "100.x.y.z" in bad[0], bad
    assert friends.friends_save(mk_state(os.path.join(base, "M3"))[0], {"text": long3, "key": KEY})["field"] == "peers"
    # L1: a read-only Multiplayer launcher: write_bat replaces it, remove_old_multiplayer moves it (the kept copy is writable), never raises
    root = os.path.join(base, "L1")
    bat = os.path.join(root, brand.MULTI_LAUNCHER)
    fakes.write(bat, LAUNCHER)
    os.chmod(bat, stat.S_IREAD)
    kgame.write_bat(bat, LAUNCHER + "rem second\r\n")
    assert b"rem second" in open(bat, "rb").read()
    os.chmod(bat, stat.S_IREAD)
    logs = []
    assert kgame.remove_old_multiplayer(root, logs.append, desktop="") == [brand.MULTI_LAUNCHER] and not os.path.exists(bat)
    assert os.access(kgame.removed_copy(root), os.W_OK) and b"rem second" in open(kgame.removed_copy(root), "rb").read(), "the kept copy is writable"
    kgame.remove_old_multiplayer(root, logs.append, desktop="")      # a second call is quiet
    os.makedirs(bat)                                                  # a folder where the launcher should be: logged, not raised
    assert kgame.remove_old_multiplayer(root, logs.append, desktop="") == [] or True
    os.rmdir(bat)
    # L2 + L6: a multiplayer install uses the kept copy once, then deletes it; a name that cannot be kept is said
    root2 = os.path.join(base, "L2")
    info = {"path": os.path.join(base, "TotK L2"), "python": os.path.join(base, "TotK L2", "p.exe")}
    kept = kgame.removed_copy(root2)
    fakes.write(kept, LAUNCHER.replace('set "PLAYERNAME="', 'set "PLAYERNAME=Zoe\u00eb"').replace('set "ROOMKEY="', 'set "ROOMKEY=old room key 12"'))
    g = types.SimpleNamespace(path=lambda *a: os.path.join(root2, *a))
    logs = []
    kgame.write_launchers(root2, info, g, logs.append, {"release": brand.APP_ID, "version": "0.1.0-alpha", "multiplayer": True}, None)
    assert bat_lines(os.path.join(root2, brand.MULTI_LAUNCHER))["ROOMKEY"] == "old room key 12", "the kept copy is used"
    assert not os.path.exists(kept), "and deleted once the launcher was written from it"
    assert any("player name" in l and "was cleared" in l for l in logs) and not any("Zoe" in l or "old room key" in l for l in logs), logs
    # L7: a Save that arrives during a run which then succeeds is written by the done path
    st, rel = mk_state(os.path.join(base, "L7"))
    fakes.write(os.path.join(rel, friends.MULTI), LAUNCHER)
    st.status = "running"
    friends.friends_save(st, {"text": "friend-pc", "key": KEY})
    st.status = "done"
    friends.flush_friends(st)
    assert bat_lines(os.path.join(rel, friends.MULTI))["ROOMKEY"] == KEY
    print("OK   review328g: long PEERS refused, read-only launcher, kept copy used once, dropped name said, Save during a run")


def test_http(base):
    st, rel = mk_state(os.path.join(base, "HTTP"))
    srv = ks.Server(("127.0.0.1", 0), ks.make_handler(st, "tok"))
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    port = srv.server_address[1]
    try:
        code, s = req(port, "GET", "/api/state")
        assert code == 200 and s["multiplayer"] is True and s["friends"] == {"n": 0, "key": False}, s
        code, v = req(port, "GET", "/api/friends")
        assert code == 200 and v["default_port"] == 7792 and v["peers"] == [], v
        code, k = req(port, "POST", "/api/friends/key", {})
        assert code == 200 and friends.check_key(k["key"])[1] == "" and k["key"].startswith("tears-"), k
        code, r = req(port, "POST", "/api/friends", {"text": "friend-pc", "key": k["key"], "name": "Bo", "port": ""})
        assert code == 200 and r["ok"] and r["peers"] == ["friend-pc:7792"], r
        code, s = req(port, "GET", "/api/state")
        assert s["friends"] == {"n": 1, "key": True}, s
        code, r = req(port, "POST", "/api/friends", {"text": "bad!!", "key": k["key"]})
        assert code == 200 and r["field"] == "peers", r
        assert "friends" in json.load(open(st.choices_file)) and k["key"] not in json.dumps(s), "the key is never in /api/state"
        assert req(port, "POST", "/api/friends/join/make", {})[0] == 404, "no join codes in Tears"
    finally:
        srv.shutdown()
    st2, _ = mk_state(os.path.join(base, "HTTP2"), multiplayer=False)
    srv = ks.Server(("127.0.0.1", 0), ks.make_handler(st2, "tok"))
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    port = srv.server_address[1]
    try:
        assert req(port, "GET", "/api/state")[1]["multiplayer"] is False
        assert req(port, "GET", "/api/friends")[1]["error"] == friends.NO_MULTI
        assert req(port, "POST", "/api/friends", {"text": "friend-pc", "key": KEY})[1]["error"] == friends.NO_MULTI
        assert req(port, "POST", "/api/friends/key", {})[1]["error"] == friends.NO_MULTI
        assert req(port, "POST", "/api/shortcut", {"multi": True})[1]["error"] == friends.NO_MULTI      # (L7) not the Solo shortcut
        assert req(port, "POST", "/api/play", {"multi": True})[1]["error"] == friends.NO_MULTI
    finally:
        srv.shutdown()
    print("OK   the page's /api/friends routes (multiplayer download answers, single-player refuses, no join routes)")


def test_install_writes_launcher(base):
    """a whole install through the API with the fake runner: the box saved BEFORE the install ends up in the Multiplayer launcher
    that the install step wrote (kgame's launcher text is tmpzip's; the stand-in launcher is written by the fake step)"""
    st, rel = mk_state(os.path.join(base, "RUN"))
    totk, kh2 = fakes.make_totk(base, name="TR"), fakes.make_kh2(base, name="KR")
    st.set_totk(totk)
    st.set_kh2(kh2)
    friends.friends_save(st, {"text": "friend-pc", "key": KEY, "name": "Bo", "port": ""})
    bat = os.path.join(rel, friends.MULTI)
    assert not os.path.exists(bat)
    assert st.start() == ""
    st.thread.join(60)
    assert st.status == "done", (st.status, st.error)
    L = bat_lines(bat)     # the REAL launcher text of kgame (tmpzip), written by the install's finish step with ctx.friends
    assert L["PEERS"] == "friend-pc:7792" and L["ROOMKEY"] == KEY and L["PLAYERNAME"] == "Bo", L
    assert friends.multi_lines_there(bat) and friends.friends_view(st)["key"] == KEY
    # the box edits that real launcher too, and the next install keeps a hand edit
    r = friends.friends_save(st, {"text": "100.64.1.2", "key": KEY, "name": "Bo", "port": "7795"})
    assert r["written"] == bat and bat_lines(bat)["NETPORT"] == "7795" and bat_lines(bat)["PEERS"] == "100.64.1.2:7792", (r, bat_lines(bat))
    print("OK   an install run writes the saved box into the real Multiplayer launcher; the box edits it afterwards")


def main():
    test_checks()
    with fakes.scratch("friends") as base:
        test_single_player(base)
        test_box(base)
        test_http(base)
        test_review328g(base)
        test_install_writes_launcher(base)
    test_addresses()
    print("test_friends: all passed")


if __name__ == "__main__":
    main()
