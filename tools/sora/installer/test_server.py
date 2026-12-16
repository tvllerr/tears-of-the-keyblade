"""Tests for the installer's local server (port of Legend of Kairi's test_server.py + a whole install through the API with fake
folders and the fake build runner).   python tools/sora/installer/test_server.py"""
import argparse
import http.client
import json
import os
os.environ["TOK_OVERLAP"] = "0"   # (s342) this file pins the OLD step order; overlap ON (the default) is test_overlap.py's
import sys
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import brand  # noqa: E402
import kbuild  # noqa: E402
import fakes  # noqa: E402
import keyblade_setup as ks  # noqa: E402
import kgame  # noqa: E402

kgame.make_shortcut = lambda *a, **k: (_ for _ in ()).throw(RuntimeError("no shortcuts in this test"))


def req(port, method, path, host, token=None, body=None):
    c = http.client.HTTPConnection("127.0.0.1", port, timeout=10)
    c.putrequest(method, path, skip_host=True)
    if host is not None:
        c.putheader("Host", host)
    if token is not None:
        c.putheader("X-Token", token)
    data = json.dumps(body).encode() if body is not None else b""
    if method == "POST":
        c.putheader("Content-Type", "application/json")
        c.putheader("Content-Length", str(len(data)))
    c.endheaders()
    if data:
        c.send(data)
    r = c.getresponse()
    raw = r.read()
    c.close()
    try:
        return r.status, json.loads(raw)
    except ValueError:
        return r.status, raw


def serve(st, token):
    srv = ks.Server(("127.0.0.1", 0), ks.make_handler(st, token))
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    return srv, srv.server_address[1]


def test_guards():
    srv, port = serve(None, "sekret")
    try:
        assert req(port, "GET", "/", "127.0.0.1:%d" % port)[0] == 200
        assert req(port, "GET", "/", "localhost:%d" % port)[0] == 200
        assert req(port, "GET", "/sky.js", "localhost:%d" % port)[0] == 200
        for bad in ("evil.example:%d" % port, "127.0.0.1", "127.0.0.1:1", "localhost", "127.0.0.1.evil.com:%d" % port, "", None):
            assert req(port, "GET", "/", bad)[0] == 403, bad
            assert req(port, "GET", "/index.html", bad)[0] == 403, bad
            assert req(port, "GET", "/api/state", bad, "sekret")[0] == 403, bad
            assert req(port, "POST", "/api/install", bad, "sekret", {})[0] == 403, bad
        h = "127.0.0.1:%d" % port
        for tok in (None, "wrong", "sekreT"):
            assert req(port, "GET", "/api/state", h, tok)[0] == 403
            assert req(port, "POST", "/api/play", h, tok, {})[0] == 403
        assert req(port, "GET", "/../keyblade_setup.py", h)[0] == 404
        assert req(port, "GET", "/%2e%2e/keyblade_setup.py", h)[0] == 404
    finally:
        srv.shutdown()


def test_install_via_api(base):
    totk = fakes.make_totk(base)
    kairi = fakes.make_kh2(base)
    root = fakes.make_release(base)
    before = fakes.digest(totk), fakes.digest(kairi)
    a = argparse.Namespace(root=root, totk=None, kh2=None, sora=None, update=None)
    os.environ["TOK_TOTK_RECENT"] = fakes.write(os.path.join(base, "recent.json"), json.dumps({"dest": totk}))
    os.environ["TOK_KH2_DIR"] = kairi
    try:
        st = ks.State(a, runner=fakes.FakeRunner())
    finally:
        del os.environ["TOK_TOTK_RECENT"]
        os.environ["TOK_KH2_DIR"] = ""
    # both folders found by themselves: TotK through its setup.json, KINGDOM HEARTS through Steam / Epic (kh2find.find_kh2)
    assert st.totk["ok"] and st.totk["auto"] and st.kh2["ok"] and st.kh2["auto"], (st.totk, st.kh2)
    assert st.kh2["build"].startswith("Steam"), st.kh2
    st.desktop_dir = os.path.join(base, "Desktop")      # never the real Desktop
    os.makedirs(st.desktop_dir)
    srv, port = serve(st, "tok")
    h = "127.0.0.1:%d" % port
    try:
        code, s = req(port, "GET", "/api/state", h, "tok")
        assert code == 200 and s["name"] == brand.NAME and s["status"] == "setup" and s["upstream"] == "0.5.2-rc1"
        # (s320 tester) the page's space number = the check step's own limit: + the bake while nothing is baked
        assert s["need_gb"] == kbuild.NEED_GB + kbuild.NEED_GB_BAKE, s["need_gb"]
        assert [p["key"] for p in s["phases"]] == ["check", "sora", "lift", "compile", "game", "prompts", "shrines", "chests", "gear", "updrafts", "enemies", "worldobj", "logo", "heartless", "finish"]
        assert req(port, "POST", "/api/play", h, "tok", {})[1]["error"].startswith("The install is not finished")
        assert req(port, "POST", "/api/shortcut", h, "tok", {})[1]["error"].startswith("The install is not finished")
        assert req(port, "POST", "/api/pick", h, "tok", {"what": "../../x"})[1]["error"] == "nothing to pick"
        assert req(port, "POST", "/api/nope", h, "tok", {})[0] == 404
        assert req(port, "POST", "/api/install", h, "tok", {})[1]["error"] == ""
        for _ in range(200):
            s = req(port, "GET", "/api/state", h, "tok")[1]
            if s["status"] != "running":
                break
            time.sleep(0.05)
        assert s["status"] == "done", s
        assert s["frac"] == 1.0 and all(p["state"] == "done" for p in s["phases"]), s["phases"]
        assert s["installed"] and os.path.isfile(os.path.join(root, "totk.exe"))
        assert s["need_gb"] == kbuild.NEED_GB - 1.0, s["need_gb"]     # baked + lifted: the bake's space is taken already
        # choices kept in the release's own .installer-ui (nothing in %LOCALAPPDATA%)
        ch = json.load(open(os.path.join(root, brand.UI_STATE, "choices.json")))
        assert ch == {"totk": totk, "kh2": kairi}, ch
        assert "kairi" not in json.dumps(s).lower(), "no Legend of Kairi anywhere in the page's state"
        # uninstall through the page keeps the saves
        r = req(port, "POST", "/api/uninstall", h, "tok", {"saves": "yes"})[1]     # only the JSON true deletes saves
        assert r.get("removed", 0) > 5 and os.path.isdir(os.path.join(root, "profile")), r
        assert fakes.digest(totk) == before[0] and fakes.digest(kairi) == before[1]
    finally:
        srv.shutdown()


def test_update(base):
    """an older install + this release in --update mode: the release files go into the old folder, then the steps run there"""
    totk = fakes.make_totk(base, name="TU")
    kairi = fakes.make_kh2(base, name="KH2U")
    old = fakes.make_release(base, name="Old", version="0.1.0-alpha")
    import kbuild
    kbuild.run_all(kbuild.Ctx(old, totk, kairi, log=lambda s: None, runner=fakes.FakeRunner()))
    fakes.write(os.path.join(old, "profile", "save", "mine.sav"), b"keep me")
    new = fakes.make_release(base, name="New", version="0.2.0-alpha")
    fakes.write(os.path.join(new, "kit", "recomp", "patches-v143.txt"), "site sora main 2b0390 # 0.2.0\n")
    fakes.write(os.path.join(new, "bin", "sora_mod.dll"), b"MZ sora 0.2.0")
    run = fakes.FakeRunner(exe=b"MZ totk 0.2.0")
    st = ks.State(argparse.Namespace(root=new, totk=None, kh2=None, sora=None, update=old), runner=run)
    assert st.mode == "update" and st.totk["ok"] and st.kh2["ok"], (st.totk, st.kh2)     # the old install's record
    assert st.start() == ""
    st.thread.join(30)
    assert st.status == "done", (st.status, st.error, list(st.log)[-5:])
    m = json.load(open(os.path.join(old, "manifest.json")))
    assert m["version"] == "0.2.0-alpha"
    assert open(os.path.join(old, "sora_mod.dll"), "rb").read() == b"MZ sora 0.2.0"
    assert open(os.path.join(old, "totk.exe"), "rb").read() == b"MZ totk 0.2.0" and [c[0] for c in run.calls] == ["sora", "lift", "compile"]
    # (the new release's tools/kh2bake runs the bake again; sorabuild skips every step it finished, so only changed ones bake)
    assert open(os.path.join(old, "profile", "save", "mine.sav"), "rb").read() == b"keep me"
    assert not os.path.exists(os.path.join(new, "totk.exe")), "an update builds in the old folder, not in the download"


def main():
    test_guards()
    with fakes.scratch("server") as base:
        test_install_via_api(base)
        test_update(base)
    print("test_server: ok")


if __name__ == "__main__":
    main()
