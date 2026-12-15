"""(s336 melty) Melty's review of Tears of the Keyblade, points 1, 2 and 5, on fake folders + small temp git repos only:
  1. the MELTY build (mkzip --melty, pkgkind.is_melty): no selfupdate.py / sigcheck.py in the zip, no Update .bat written (and the one
     of an earlier GitHub install removed), the made-files list + the done screen + the README name none; the GitHub downloads
     unchanged (their names, launchers, finish key, made-files list, manifest keys);
  2. the exact public source: check_public_source (pushed commit, clean tree, same files) + packed_problems (packed bytes = blobs);
  5. sorabuild's dev tools cmpone.sh / cmpall.sh / fetch_vgmstream.py left out at packing time, the kit's source hashes unchanged,
     and kh2bake.vgm_problem's plain words instead of a pointer at fetch_vgmstream.py.
No game, no network, no real zip. Scratch = TOK_TEST_TMP.        python tools/sora/installer/test_meltykind.py"""
import argparse
import json
import os
import shutil
import stat
import subprocess
import sys
import types
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import brand  # noqa: E402
import fakes  # noqa: E402
import kbuild  # noqa: E402
import keyblade_setup as ks  # noqa: E402
import kgame  # noqa: E402
import kuninstall  # noqa: E402
import mkzip  # noqa: E402
import meltycheck  # noqa: E402  (s342: the connector strings for the fake Melty multiplayer DLL)
import pkgkind  # noqa: E402
import test_mkzip  # noqa: E402
import test_twopkg as tp  # noqa: E402

V = "0.1.4-alpha"
GH_SP = {"release": brand.APP_ID, "version": V}
GH_MP = dict(GH_SP, multiplayer=True)
ME_SP = dict(GH_SP, melty=True)
ME_MP = dict(GH_MP, melty=True)


def refused(fn, words):
    try:
        fn()
    except SystemExit as e:
        assert words in str(e), (words, str(e))
        return str(e)
    raise AssertionError("not refused: " + words)


def test_kind():
    for m, want in ((ME_SP, True), (ME_MP, True), ({"melty": "yes"}, False), ({"melty": 1}, False), (GH_SP, False), (None, False), ("x", False)):
        assert pkgkind.is_melty(m) is want, m
    # GitHub names exactly as before; the Melty build adds -melty after the kind
    assert brand.asset_name(V) == "Tears-of-the-Keyblade-%s.zip" % V == pkgkind.win_asset(V, False)
    assert brand.asset_name(V, True) == "Tears-of-the-Keyblade-%s-multiplayer.zip" % V == pkgkind.win_asset(V, True)
    assert pkgkind.win_asset(V, False, True) == "Tears-of-the-Keyblade-%s-melty.zip" % V
    assert pkgkind.win_asset(V, True, True) == "Tears-of-the-Keyblade-%s-multiplayer-melty.zip" % V
    assert pkgkind.zip_top(V, True, True) == "Tears-of-the-Keyblade-%s-multiplayer-melty" % V and pkgkind.zip_top(V, False) == "Tears-of-the-Keyblade-%s" % V
    assert pkgkind.label(False) == "single player" and pkgkind.label(True) == "multiplayer" and pkgkind.label(True, True) == "multiplayer (Melty)"
    assert pkgkind.updater(GH_SP) == pkgkind.updater(GH_MP) == brand.UPDATER and pkgkind.updater(ME_SP) == pkgkind.updater(ME_MP) == ""
    assert set(pkgkind.MELTY_SKIP) == {"selfupdate.py", "sigcheck.py"}
    # nothing that ships imports the two files the Melty build leaves out (selfupdate imports sigcheck; signrel is dev only)
    for n in sorted(os.listdir(HERE)):
        if n.endswith(".py") and not n.startswith("test_") and n not in mkzip.DEV_ONLY and n not in pkgkind.MELTY_SKIP:
            src = open(os.path.join(HERE, n), encoding="utf-8").read()
            assert "import selfupdate" not in src and "import sigcheck" not in src, n
    print("OK   kinds: melty key, names (GitHub names unchanged), labels, updater name, nothing shipped imports the left-out files")


def test_launchers(d):
    root, info = tp.fake_install(d, "launchers")
    g = tp.G(root)
    upd = os.path.join(root, brand.UPDATER)
    # GitHub single player / multiplayer: the same launchers as before, the Update .bat among them
    assert kgame.write_launchers(root, info, g, lambda s: None, GH_SP) == [brand.LAUNCHER, brand.UPDATER, brand.UNINSTALLER, brand.BUGREPORT, brand.BUGREPORT_PS1]
    gh_text = open(upd, "rb").read()
    assert b"selfupdate.py" in gh_text and gh_text == kgame.tool_bat_text(info["python"], "selfupdate.py", "look for a newer release and update").encode("ascii")
    made = kgame.write_launchers(root, info, g, lambda s: None, GH_MP)
    assert made == [brand.LAUNCHER, brand.MULTI_LAUNCHER, brand.UPDATER, brand.UNINSTALLER, brand.BUGREPORT, brand.BUGREPORT_PS1], made
    # the Melty build over that folder: no Update .bat, the earlier one removed (read-only too), said once in the log
    os.chmod(upd, stat.S_IREAD)
    logs = []
    made = kgame.write_launchers(root, info, g, logs.append, ME_MP)
    assert made == [brand.LAUNCHER, brand.MULTI_LAUNCHER, brand.UNINSTALLER, brand.BUGREPORT, brand.BUGREPORT_PS1], made
    assert not os.path.lexists(upd), "the Update .bat of the earlier install is gone"
    assert sum("removed %s" % brand.UPDATER in l and "Melty" in l for l in logs) == 1, logs
    logs = []
    made = kgame.write_launchers(root, info, g, logs.append, ME_SP)
    assert made == [brand.LAUNCHER, brand.UNINSTALLER, brand.BUGREPORT, brand.BUGREPORT_PS1] and not os.path.lexists(upd), made
    assert not any(brand.UPDATER in l for l in logs), "nothing to remove: no line"
    for n in os.listdir(root):     # no launcher the Melty build wrote names selfupdate
        if n.endswith(".bat"):
            assert b"selfupdate" not in open(os.path.join(root, n), "rb").read(), n
    # and a GitHub download over the Melty one brings its updater back
    kgame.write_launchers(root, info, g, lambda s: None, GH_SP)
    assert open(upd, "rb").read() == gh_text
    print("OK   launchers: GitHub kinds as before; the Melty build writes no Update .bat and removes an earlier one (read-only too)")


def test_finish_and_made(d):
    root, info = tp.fake_install(d, "finish")
    fakes.write(os.path.join(root, brand.LAUNCHER))
    ctx = types.SimpleNamespace(root=root, totk=info, manifest=GH_SP)
    gh_key = kbuild.key_finish(ctx)
    assert gh_key == kbuild.fingerprint("finish-2", info["path"], info["python"], kgame.LAUNCHER_REV, V, False), "GitHub key as before"
    ctx.manifest = GH_MP
    assert kbuild.key_finish(ctx) == kbuild.fingerprint("finish-2", info["path"], info["python"], kgame.LAUNCHER_REV, V, True)
    keys = set()
    for m in (GH_SP, GH_MP, ME_SP, ME_MP):
        ctx.manifest = m
        keys.add(kbuild.key_finish(ctx))
    assert len(keys) == 4, "switching between any two kinds runs the finish step again"
    ctx.manifest = ME_SP
    fakes.write(os.path.join(root, brand.UPDATER))
    assert not kbuild.current_finish(ctx, {}), "a Melty install with an Update .bat left is not finished"
    os.remove(os.path.join(root, brand.UPDATER))
    assert kbuild.current_finish(ctx, {})
    ctx.manifest = GH_SP
    assert kbuild.current_finish(ctx, {}), "GitHub: as before (the Update .bat is not checked)"
    # the made-files list: GitHub = MADE as before; the Melty build's names no Update .bat
    assert kbuild.made_files(GH_SP) == kbuild.made_files(GH_MP) == kbuild.MADE and brand.UPDATER in kbuild.MADE
    assert brand.UPDATER not in kbuild.made_files(ME_SP) and kbuild.made_files(ME_MP) == [n for n in kbuild.MADE if n != brand.UPDATER]
    # (review336m F4) the uninstaller takes the FULL list for every kind: an Update .bat left from an earlier GitHub install goes too
    fakes.write(os.path.join(root, brand.UPDATER))
    for man in (GH_SP, ME_SP):
        fakes.write(os.path.join(root, "manifest.json"), json.dumps(man))
        t = [os.path.basename(p) for p in kuninstall.targets(root)]
        assert brand.UPDATER in t and brand.LAUNCHER in t, (man, t)
    print("OK   finish step + made files: GitHub keys / list as before; the Melty kind has its own key, no Update .bat in its list")


def test_state_and_page(d):
    rel = fakes.make_release(d, name="Tears-of-the-Keyblade-melty-state")
    for man, want in ((GH_SP, brand.UPDATER), (ME_SP, ""), (ME_MP, "")):
        fakes.write(os.path.join(rel, "manifest.json"), json.dumps(man))
        st = ks.State(argparse.Namespace(root=rel, totk=None, kh2=None, sora=None, update=None), runner=fakes.FakeRunner())
        assert st.snapshot()["updater"] == want, man
    html = open(os.path.join(HERE, "ui", "index.html"), encoding="utf-8").read()
    js = open(os.path.join(HERE, "ui", "app.js"), encoding="utf-8").read()
    assert brand.UPDATER not in html and 'id="upd-note"' in html, "the page names the Update .bat only through the state"
    assert "S.updater" in js and "looks for a newer release." in js
    print("OK   installer page: the done screen's Update sentence comes from the state ('' for the Melty build)")


def test_update_drops_selfupdate(d):
    """an update with the Melty build over an older GitHub install: tools/installer is replaced whole, so selfupdate.py goes"""
    old = os.path.join(d, "old-install")
    fakes.write(os.path.join(old, "manifest.json"), json.dumps(GH_SP))
    for n in ("selfupdate.py", "sigcheck.py", "kgame.py"):
        fakes.write(os.path.join(old, "tools", "installer", n), "# old\n")
    new = os.path.join(d, "melty-release")
    fakes.write(os.path.join(new, "manifest.json"), json.dumps(ME_SP))
    fakes.write(os.path.join(new, "tools", "installer", "kgame.py"), "# new\n")
    ks.apply_release(new, old, lambda s: None)
    names = sorted(os.listdir(os.path.join(old, "tools", "installer")))
    assert names == ["kgame.py"], names
    assert pkgkind.is_melty(json.load(open(os.path.join(old, "manifest.json"))))
    print("OK   update over a GitHub install: its selfupdate.py + sigcheck.py are gone with the old tools/installer")


def test_mkzip_melty(base):
    kh2src, kh2kit = test_mkzip.fake_kh2(base)
    libs = os.path.join(base, "libs")
    fakes.write(os.path.join(libs, "libtotkrt.a"), b"!<arch>\nfake v3")
    fakes.write(os.path.join(libs, "libtotkrt-v2.a"), b"!<arch>\nfake v2")
    sp_dll = fakes.write(os.path.join(base, "sp", "sora_mod.dll"), tp.SP_DLL)
    mp_dll = fakes.write(os.path.join(base, "mp", "sora_mod.dll"), tp.MP_DLL)
    # (s342) the Melty multiplayer DLL = the UDP driver + Melty's connector strings (SORA_TOTK_MELTY=1)
    mpm_dll = fakes.write(os.path.join(base, "mpm", "sora_mod.dll"), tp.MP_DLL + b"\0" + b"\0".join(meltycheck.BIN_MARKERS))
    seen = {}

    def src_ok(repo, public, rev):
        seen["src"] = (repo, public, rev)
        return "c0ffee" * 6 + "abcd", []

    def packed_ok(out, repo, public, commit, copied):
        seen["packed"] = (public, commit, len(copied))
        return []

    gh = mkzip.build_folder(os.path.join(base, "gh"), V, sp_dll, libs, commit="dev1", kh2kit=kh2kit, kh2src=kh2src)
    me = mkzip.build_folder(os.path.join(base, "me"), V, sp_dll, libs, kh2kit=kh2kit, kh2src=kh2src, melty=True, public="PUB",
                            source_check=src_ok, packed_check=packed_ok)
    mem = mkzip.build_folder(os.path.join(base, "mem"), V, mpm_dll, libs, kh2kit=kh2kit, kh2src=kh2src, multi=True, melty=True,
                             public="PUB", source_check=src_ok, packed_check=packed_ok)
    assert seen["src"][1:] == ("PUB", "HEAD") and seen["packed"][0] == "PUB" and seen["packed"][2] > 100, seen
    # (s342) the REAL Melty multiplayer DLL holds Melty's connector strings: build_folder must take it for --melty --multiplayer
    # (mkzip.py:351 once called kind_mismatch without melty= and refused it) and refuse it for the GitHub multiplayer download
    assert meltycheck.dll_markers(mpm_dll), "the fake Melty DLL has the connector markers"
    refused(lambda: mkzip.build_folder(os.path.join(base, "mem_nc"), V, mp_dll, libs, kh2kit=kh2kit, kh2src=kh2src, multi=True,
                                       melty=True, public="PUB", source_check=src_ok, packed_check=packed_ok), "has no Melty connector")
    refused(lambda: mkzip.build_folder(os.path.join(base, "gh_mpm"), V, mpm_dll, libs, commit="dev1", kh2kit=kh2kit, kh2src=kh2src,
                                       multi=True), "has Melty's connector")
    skip = {"tools/installer/" + n for n in pkgkind.MELTY_SKIP}
    assert skip <= set(gh["files"]), "the GitHub build keeps its self-updater"
    assert "melty" not in gh and gh["commit"] == "dev1" and sorted(gh) == ["channel", "commit", "files", "game_version", "name", "release",
                                                                         "single_player", "upstream_release", "version"], sorted(gh)
    for m, multi in ((me, False), (mem, True)):
        assert m["melty"] is True and pkgkind.is_melty(m) and pkgkind.is_multi(m) is multi and m["commit"] == "c0ffee" * 6 + "abcd"
        assert set(m["files"]) == set(gh["files"]) - skip, sorted(set(m["files"]) ^ (set(gh["files"]) - skip))[:5]
        assert not any(k.rsplit("/", 1)[-1] in pkgkind.MELTY_SKIP for k in m["files"])
    assert mkzip.melty_lint(os.path.join(base, "me")) == [] and mkzip.melty_lint(os.path.join(base, "gh")), "lint sees the updater"
    zp = os.path.join(base, pkgkind.win_asset(V, True, True))
    mkzip.write_zip(os.path.join(base, "mem"), zp, V, True, True)
    with zipfile.ZipFile(zp) as z:
        assert {n.split("/", 1)[0] for n in z.namelist()} == {"Tears-of-the-Keyblade-%s-multiplayer-melty" % V}
        assert not any(n.endswith(("/selfupdate.py", "/sigcheck.py")) for n in z.namelist())
    # refusals, before anything is written: a README naming the updater, a failed source check, a --commit that is not the public one
    rd = fakes.write(os.path.join(base, "rd", "README.txt"), "Updates: run \"%s\".\n" % brand.UPDATER)
    o = os.path.join(base, "me_rd")
    refused(lambda: mkzip.build_folder(o, V, sp_dll, libs, kh2kit=kh2kit, kh2src=kh2src, readme=rd, melty=True, public="PUB",
                                       source_check=src_ok, packed_check=packed_ok), "no self-updater")
    assert not os.path.exists(o)
    for txt in ("Update.bat stays on your download\n", "selfupdate.py\n"):
        assert mkzip.readme_problems(txt) and not mkzip.readme_problems("Updates come through Melty.\n")
    mkzip.build_folder(os.path.join(base, "gh_rd"), V, sp_dll, libs, kh2kit=kh2kit, kh2src=kh2src, readme=rd)   # GitHub: as before
    # the tester README's @UPDATES@: the GitHub line exactly as the template had it, the Melty build's names no Update .bat
    tpl = os.path.join(HERE, "templates", "README - tester build.txt")
    mkzip.build_folder(os.path.join(base, "gh_tpl"), V, sp_dll, libs, kh2kit=kh2kit, kh2src=kh2src, readme=tpl)
    mkzip.build_folder(os.path.join(base, "me_tpl"), V, sp_dll, libs, kh2kit=kh2kit, kh2src=kh2src, readme=tpl, melty=True,
                       public="PUB", source_check=src_ok, packed_check=packed_ok)
    gh_txt = open(os.path.join(base, "gh_tpl", os.path.basename(tpl)), encoding="utf-8").read()
    me_txt = open(os.path.join(base, "me_tpl", os.path.basename(tpl)), encoding="utf-8").read()
    assert 'thank you for trying it! Updates: run "Update Tears of the Keyblade.bat".\n' in gh_txt and "@" not in gh_txt
    assert "thank you for trying it! Updates come through Melty.\n" in me_txt and not mkzip.readme_problems(me_txt)
    assert gh_txt.replace('Updates: run "Update Tears of the Keyblade.bat".', "Updates come through Melty.") == me_txt
    refused(lambda: mkzip.build_folder(o, V, sp_dll, libs, kh2kit=kh2kit, kh2src=kh2src, melty=True, public="PUB",
                                       source_check=lambda r, p, v: ("x", ["the public commit x is on no pushed branch"]),
                                       packed_check=packed_ok), "must come from a pushed public commit")
    assert not os.path.exists(o)
    refused(lambda: mkzip.build_folder(o, V, sp_dll, libs, commit="dev1", kh2kit=kh2kit, kh2src=kh2src, melty=True, public="PUB",
                                       source_check=src_ok, packed_check=packed_ok), "is not the public commit")
    refused(lambda: mkzip.build_folder(os.path.join(base, "me_pk"), V, sp_dll, libs, kh2kit=kh2kit, kh2src=kh2src, melty=True,
                                       public="PUB", source_check=src_ok, packed_check=lambda *a: ["tools/installer/x.py is different"]),
            "does not match the public commit")
    # main(): --melty needs --public-repo; the zip name of each kind
    common = ["--dll", sp_dll, "--runtime-libs", libs, "--kh2kit", kh2kit]
    refused(lambda: mkzip.main(["--out", os.path.join(base, "m1"), "--melty"] + common), "needs --public-repo")
    refused(lambda: mkzip.main(["--out", os.path.join(base, "m2"), "--melty", "--public-repo", base, "--zip",
                                os.path.join(base, brand.asset_name(V))] + common), "must be named Tears-of-the-Keyblade-0.1.0-alpha-melty.zip")
    e = refused(lambda: mkzip.main(["--out", os.path.join(base, "m3"), "--zip", os.path.join(base, "x.zip")] + common), "must be named")
    assert e == "mkzip: the zip must be named Tears-of-the-Keyblade-0.1.0-alpha.zip (the name is part of what is signed)", e
    assert mkzip.kind_mismatch(False, sp_dll, V, os.path.join(base, brand.asset_name(V)), melty=True), "a GitHub name for the Melty build"
    assert mkzip.kind_mismatch(False, sp_dll, V, os.path.join(base, pkgkind.win_asset(V, False, True)), melty=True) == []
    print("OK   mkzip --melty: no selfupdate.py / sigcheck.py, melty key, public commit, -melty zip; GitHub manifest + files as before")


# ---------------------------------------------------------------- point 2: the exact public source (temp git repos)
def git(repo, *a):
    r = subprocess.run(["git", "-C", repo, "-c", "core.autocrlf=false", "-c", "user.name=t", "-c", "user.email=t@example.invalid",
                        "-c", "commit.gpgsign=false", "-c", "core.hooksPath=" + os.devnull] + list(a), capture_output=True, text=True)
    assert r.returncode == 0, (a, r.stderr)
    return r.stdout.strip()


def put(repo, files):
    for rel, data in files.items():
        fakes.write(os.path.join(repo, *rel.split("/")), data)


def test_public_source(base):
    src = {"LICENSE": "MIT\n", "tools/a.py": "print(1)\n", "tools/sora/installer/k.py": "x = 1\n", "runtime/r.h": "#pragma once\n",
           "third_party/lok/s.c": "int s;\n", "tools/sora/installer/templates/I.cmd": "@echo off\nrem x\n"}
    dev, pub, origin = os.path.join(base, "dev"), os.path.join(base, "pub"), os.path.join(base, "origin.git")
    for r in (dev, pub):
        os.makedirs(r)
        git(r, "init", "-q")
    put(dev, dict(src, **{"tools/sora/melty/build.py": "# dev only\n", "README.md": "dev readme\n"}))
    git(dev, "add", "-A")
    git(dev, "commit", "-q", "-m", "dev")
    put(pub, dict(src, **{"README.md": "public readme\n", "docs/a.gif": "GIF89a"}))   # the export: no melty/, its own README
    git(pub, "add", "-A")
    git(pub, "commit", "-q", "-m", "export")
    assert subprocess.run(["git", "init", "-q", "--bare", origin]).returncode == 0
    git(pub, "remote", "add", "origin", origin)
    git(pub, "push", "-q", "origin", "HEAD:refs/heads/main")
    git(pub, "fetch", "-q", "origin")
    head = git(pub, "rev-parse", "HEAD")
    c, bad = mkzip.check_public_source(dev, pub)
    assert c == head and bad == [], bad
    # packed files: the bytes of the public blob (a CRLF working copy of a text file too); anything else is named
    out = os.path.join(base, "rel")
    copied = {}
    for rel, dst in (("tools/a.py", "kit/tools/a.py"), ("tools/sora/installer/templates/I.cmd", "Install.cmd"),
                     ("tools/sora/installer/k.py", "tools/installer/k.py")):
        data = open(os.path.join(dev, *rel.split("/")), "rb").read()
        if dst.endswith(".cmd"):
            data = data.replace(b"\n", b"\r\n")
        copied[os.path.join(out, *dst.split("/"))] = os.path.join(dev, *rel.split("/"))
        fakes.write(os.path.join(out, *dst.split("/")), data)
    copied[os.path.join(out, "bin", "sora_mod.dll")] = os.path.join(base, "elsewhere", "sora_mod.dll")   # built outside: not compared
    # (review336m F1) built INSIDE the tree's ignored folders (build_driver.sh's default game/, build/): not compared either
    for rel, dst in (("game/sora_mod.dll", "bin/sora_mod2.dll"), ("build/rtlib/libtotkrt.a", "kit/lib/libtotkrt.a")):
        fakes.write(os.path.join(dev, *rel.split("/")), b"BUILT")
        fakes.write(os.path.join(out, *dst.split("/")), b"BUILT")
        copied[os.path.join(out, *dst.split("/"))] = os.path.join(dev, *rel.split("/"))
    assert mkzip.packed_problems(out, dev, pub, c, copied) == [], mkzip.packed_problems(out, dev, pub, c, copied)
    fakes.write(os.path.join(out, "tools", "installer", "k.py"), "x = 2\n")
    bad = mkzip.packed_problems(out, dev, pub, c, copied)
    assert len(bad) == 1 and "tools/installer/k.py" in bad[0] and "different" in bad[0], bad
    untracked = os.path.join(dev, "tools", "new.py")
    fakes.write(untracked, "n\n")
    copied[os.path.join(out, "kit", "tools", "new.py")] = untracked
    fakes.write(os.path.join(out, "kit", "tools", "new.py"), "n\n")
    assert any("new.py" in b and "not in the public commit" in b for b in mkzip.packed_problems(out, dev, pub, c, copied))
    # the tree: an untracked or changed source file, a dev commit the export does not have; export-ignored melty/ is fine
    assert any("uncommitted or untracked" in b for b in mkzip.check_public_source(dev, pub)[1])
    os.remove(untracked)
    fakes.write(os.path.join(dev, "tools", "sora", "melty", "scratch.txt"), "dev\n")
    assert mkzip.check_public_source(dev, pub)[1] == [], "tools/sora/melty is never exported"
    # (s341 tmeltynet) Melty's connector (third_party/legend-of-kairi/runtime/melty, export-ignore'd): in the dev tree only, LoK's way
    # (sw-a41 mkzip --track melty: Melty's code reaches only the Melty DLL, never the public source): untracked or committed, clean
    conn = os.path.join(dev, "third_party", "legend-of-kairi", "runtime", "melty", "sora_melty.cpp")
    fakes.write(conn, "// Melty's connector\n")
    assert mkzip.check_public_source(dev, pub)[1] == [], "the connector (untracked) is never exported"
    git(dev, "add", "third_party")
    git(dev, "commit", "-q", "-m", "the Melty connector")
    assert mkzip.check_public_source(dev, pub)[1] == [], "the connector (committed) is never exported"
    fakes.write(os.path.join(dev, "runtime", "r.h"), "#pragma once\n// changed\n")
    assert any("uncommitted" in b for b in mkzip.check_public_source(dev, pub)[1])
    git(dev, "commit", "-q", "-am", "dev change")
    bad = mkzip.check_public_source(dev, pub)[1]
    assert len(bad) == 1 and "differ in 1 file(s), e.g. runtime/r.h" in bad[0], bad
    # a public commit that was never pushed
    put(pub, {"runtime/r.h": "#pragma once\n// changed\n"})
    git(pub, "commit", "-q", "-am", "local only")
    c2, bad = mkzip.check_public_source(dev, pub)
    assert c2 != head and len(bad) == 1 and "on no pushed branch" in bad[0], bad
    git(pub, "push", "-q", "origin", "HEAD:refs/heads/main")
    git(pub, "fetch", "-q", "origin")
    assert mkzip.check_public_source(dev, pub) == (c2, [])
    # (review341m F3) a hand-made public commit that holds Melty's connector (or tools/sora/melty): flagged, not "SOURCE OK"
    for leak in ("third_party/legend-of-kairi/runtime/melty/sora_melty.cpp", "tools/sora/melty/recipe.json"):
        put(pub, {leak: "// Melty's connector\n"})
        git(pub, "add", "-A")
        git(pub, "commit", "-q", "-m", "leak " + leak)
        git(pub, "push", "-q", "origin", "HEAD:refs/heads/main")
        git(pub, "fetch", "-q", "origin")
        cl, bad = mkzip.check_public_source(dev, pub)
        assert len(bad) == 1 and "dev-only file(s)" in bad[0] and leak in bad[0], bad
        git(pub, "rm", "-q", leak)
        git(pub, "commit", "-q", "-m", "unleak " + leak)
        git(pub, "push", "-q", "origin", "HEAD:refs/heads/main")
        git(pub, "fetch", "-q", "origin")
        assert mkzip.check_public_source(dev, pub)[1] == [], "the leak removed: clean again"
    assert mkzip.check_public_source(dev, pub, head)[1], "--public-commit: an older public commit is compared as asked"
    assert "not a folder" in mkzip.check_public_source(dev, os.path.join(base, "nope"))[1][0]
    print("OK   exact source: pushed public commit, clean tree, same source files (export-ignore aside), packed bytes = blobs")


# ---------------------------------------------------------------- point 5: dev tools out of the player zip
def test_devfiles(base):
    tree = mkzip.KH2BAKE_SRC
    for rel in mkzip.KH2BAKE_PLAYER_SKIP:
        assert os.path.isfile(os.path.join(tree, *rel.split("/"))), "still in the tree (Legend of Kairi's copy stays verbatim): " + rel
    tk = mkzip.copy_kh2bake(os.path.join(base, "copy"))
    got = set()
    for d, _dirs, fs in os.walk(tk):
        got |= {os.path.relpath(os.path.join(d, f), tk).replace(os.sep, "/") for f in fs}
    assert not got & mkzip.KH2BAKE_PLAYER_SKIP, got & mkzip.KH2BAKE_PLAYER_SKIP
    assert "sorabuild/fxrec/texcheck.py" in got and "sorabuild/sounds/build_sounds.py" in got
    # the kit's source hashes (sb.kit_stale) are the same over the copy as over the tree: no left-out file is a kit source
    hashes = {}
    for where in (os.path.join(tree, "sorabuild"), os.path.join(tk, "sorabuild")):
        sys.path.insert(0, where)
        try:
            import sb
            hashes[where] = {t: sb.src_hash(t) for t in sb.KIT_SRC}
            srcs = {os.path.relpath(p, where).replace(os.sep, "/") for t in sb.KIT_SRC for p in sb.src_files(t)}
        finally:
            sys.path.pop(0)
            sys.modules.pop("sb", None)
        assert not {"fxrec/cmpone.sh", "fxrec/cmpall.sh", "sounds/fetch_vgmstream.py"} & srcs
    a, b = hashes.values()
    assert a == b, "kit source hashes changed"
    # kh2bake: a missing / changed kit vgmstream-cli is said in plain words before sorabuild could name fetch_vgmstream.py
    sys.path.insert(0, tree)
    try:
        import kh2bake
    finally:
        sys.path.pop(0)
    kit = os.path.join(base, "kit")
    assert kh2bake.vgm_problem({"work": "w"}) is None, "a dev config without a kit: sorabuild's own messages"
    p = kh2bake.vgm_problem({"kit": kit})
    assert p and "is missing" in p and "fetch_vgmstream" not in p and "unpack its zip again" in p, p
    assert p.startswith("refused: ") and kbuild.BAKE_ERR.search(p), "(review336m F3) the installer page shows it"
    fakes.write(os.path.join(kit, *kh2bake.VGM_EXE), b"MZ not the pinned build")
    sys.modules.pop("build_sounds", None)       # a fresh import: its own two sys.path inserts run
    before = list(sys.path)
    p = kh2bake.vgm_problem({"kit": kit})
    assert sys.path == before, "(review336m F2) sys.path put back whole after build_sounds' own inserts"
    assert p and "not the build this release was made with" in p and "fetch_vgmstream" not in p, p
    assert p.startswith("refused: ") and kbuild.BAKE_ERR.search(p), "(review336m F3) the installer page shows the changed-exe one too"
    # (review339m L1) an exe that exists but cannot be read: the same plain one-line problem, no traceback; no Melty-only wording
    import pesig
    real = pesig.matches
    def locked(*a, **k):
        raise PermissionError(13, "locked by the antivirus")
    pesig.matches = locked
    try:
        p = kh2bake.vgm_problem({"kit": kit})
    finally:
        pesig.matches = real
    assert p and "could not be read" in p and p.startswith("refused: ") and kbuild.BAKE_ERR.search(p), p
    assert "Melty" not in p and "fetch_vgmstream" not in p, p
    print("OK   dev files: cmpone.sh, cmpall.sh, fetch_vgmstream.py left out at packing, kit hashes unchanged, plain vgmstream message")


def main():
    with fakes.scratch("meltykind") as d:
        test_kind()
        test_launchers(os.path.join(d, "l"))
        test_finish_and_made(os.path.join(d, "f"))
        test_state_and_page(os.path.join(d, "s"))
        test_update_drops_selfupdate(os.path.join(d, "u"))
        test_mkzip_melty(os.path.join(d, "z"))
        test_public_source(os.path.join(d, "g"))
        test_devfiles(os.path.join(d, "v"))
    print("test_meltykind: ok")


if __name__ == "__main__":
    main()
