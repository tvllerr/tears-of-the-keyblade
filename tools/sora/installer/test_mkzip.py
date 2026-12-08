"""Tests for mkzip (the release folder + zip) on THIS tree with a fake DLL, fake runtime libraries and a fake bake kit: the
layout, the manifest, no dev files / tests in the release, check_content passes, the zip is one top folder with the release
name, the folder's installer reaches its own files; (s320 kh2bake) tools/kh2bake + kit/kh2 are in, a kit built from other
sources is refused, and kh2_lint refuses every KH2-derived file.   python tools/sora/installer/test_mkzip.py"""
import json
import os
import shutil
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import brand  # noqa: E402
import fakes  # noqa: E402
import mkzip  # noqa: E402


def fake_kh2(base):
    """(kh2bake source = this tree's tools/sora/kh2bake + an expect.json, a kit whose kit.json fits its sorabuild)"""
    src = os.path.join(base, "kh2src")
    shutil.copytree(mkzip.KH2BAKE_SRC, src, ignore=shutil.ignore_patterns("__pycache__"))
    fakes.write(os.path.join(src, "expect.json"), json.dumps({"files": {"sora_model.bin": {"sha256": "0" * 64, "size": 1}}}))
    sys.path.insert(0, os.path.join(src, "sorabuild"))
    import sb
    hashes = {t: sb.src_hash(t) for t in sb.KIT_SRC}
    sys.path.pop(0)
    sys.modules.pop("sb", None)
    kit = os.path.join(base, "kh2kit")
    fakes.write(os.path.join(kit, "kit.json"), json.dumps({"src": hashes}))
    fakes.write(os.path.join(kit, "python", "python.exe"), b"MZ kit python")
    fakes.write(os.path.join(kit, "python", "Lib", "site-packages", "numpy", "data", "x.npy"), b"\x93NUMPY")
    fakes.write(os.path.join(kit, "tools", "sorabake", "sorabake.exe"), b"MZ sorabake")
    fakes.write(os.path.join(kit, "tools", "installer_host", "installer_host.exe"), b"MZ host")
    return src, kit


def test_lint(base):
    """kh2_lint: each kind of KH2-derived file is refused; our own Keyblades + the kit's python data are not"""
    clean = os.path.join(base, "lint")
    fakes.write(os.path.join(clean, "tools", "kh2bake", "sorabuild", "ours", "kb", "a.skkb"), b"SKKB ours")
    fakes.write(os.path.join(clean, "tools", "kh2bake", "sorabuild", "ours", "kb", "a.png"), b"\x89PNG ours")
    fakes.write(os.path.join(clean, "kit", "kh2", "python", "Lib", "data", "x.txt"), "x")
    fakes.write(os.path.join(clean, "kit", "tools", "data", "expected-v1.4.3.json"), "{}")
    assert mkzip.kh2_lint(clean) == [], mkzip.kh2_lint(clean)
    for rel, data in (("x/model.dat", b"SKRG...."), ("x/fx.dat", b"SKFX...."), ("x/cmd", b"SKCM...."), ("x/a.txt", b"SKLV...."),
                      ("x/sora_model.bin", b"junk"), ("x/anything.bin", b"junk"), ("x/kh2_sora_levels.json", b"{}"), ("x/kh2_keyblades.json", b"{}"), ("x/kh2_items.json", b"{}"), ("x/kh2_abilities.json", b"{}"), ("x/params/sstm.json", b"{}"), ("params/fmlv.json", b"{}"),
                      ("x/camp_text.txt", b"x"), ("x/P_EX100.mdlx", b"x"), ("x/obj/P_EX100.a.us", b"x"), ("x/se.win32.scd", b"x"),
                      ("x/kh2_first.hed", b"x"), ("x/t.dds", b"x"), ("tools/installer/x.wav", b"RIFF"), ("x/pic.png", b"x"),
                      ("x/work/a.txt", b"x"), ("x/extracted/a.txt", b"x"), ("sora-data/x.txt", b"x")):
        d = os.path.join(base, "lint_" + rel.replace("/", "_"))
        shutil.copytree(clean, d)
        fakes.write(os.path.join(d, *rel.split("/")), data)
        assert mkzip.kh2_lint(d), rel


def main():
    with fakes.scratch("mkzip") as base:
        test_lint(base)
        kh2src, kh2kit = fake_kh2(base)
        libs = os.path.join(base, "libs")
        fakes.write(os.path.join(libs, "libtotkrt.a"), b"!<arch>\nfake v3")
        fakes.write(os.path.join(libs, "libtotkrt-v2.a"), b"!<arch>\nfake v2")
        dll = fakes.write(os.path.join(base, "sora_mod.dll"), b"MZ fake")
        out = os.path.join(base, "rel")
        man = mkzip.build_folder(out, "0.1.0-alpha", dll, libs, commit="abc123", kh2kit=kh2kit, kh2src=kh2src)
        assert man["release"] == brand.APP_ID and man["upstream_release"] == "0.5.2-rc1" and man["game_version"] == "1.4.3"
        f = man["files"]
        for need in ("Install Tears of the Keyblade.cmd", "bin/sora_mod.dll", "kit/recomp/gen.py", "kit/recomp/patches-v143.txt",
                     "kit/tools/build_game.py", "kit/tools/check_content.py", "kit/tools/hostmem.py", "kit/tools/data/expected-v1.4.3.json",
                     "kit/runtime/libtotkrt.a", "kit/runtime/libtotkrt-v2.a", "kit/runtime/sora_host_win.c", "kit/runtime/romfs.c",
                     "kit/runtime/host.h", "tools/installer/keyblade_setup.py", "tools/installer/kbuild.py", "tools/installer/start.ps1",
                     "tools/installer/shortcut.ps1", "tools/installer/selfupdate.py", "tools/installer/sigcheck.py",
                     "tools/installer/kuninstall.py", "tools/installer/ui/index.html", "tools/installer/ui/keyblade.ico",
                     "tools/installer/ui/fonts/FiraSans-Medium.ttf", "LICENSES/LICENSE.txt", "LICENSES/FiraSans-OFL.txt",
                     "tools/installer/kh2find.py", "tools/kh2bake/kh2bake.py", "tools/kh2bake/expect.json",
                     "tools/kh2bake/sorabuild/sorabuild.py", "tools/kh2bake/sorabuild/sb.py", "tools/kh2bake/sorabuild/kit/kh2_files.json",
                     "kit/kh2/kit.json", "kit/kh2/python/python.exe", "kit/kh2/tools/sorabake/sorabake.exe"):
            assert need in f, need
        assert not any(x.startswith("kit/kh2/tools/installer_host/") for x in f), "Legend of Kairi's installer host stays out"
        assert not any(x.startswith("tools/kh2bake/") and x.split("/")[2] in mkzip.KH2BAKE_DEV for x in f)
        for bad in f:     # (sorabuild's own test_*.py ship as Legend of Kairi ships them: the copy stays verbatim)
            n = bad.rsplit("/", 1)[-1]
            assert (not n.startswith("test_") or bad.startswith("tools/kh2bake/sorabuild/")) and n not in ("mkzip.py", "signrel.py", "make_icon.py", "fakes.py", "DESIGN.md"), bad
            assert "__pycache__" not in bad and not bad.endswith((".key", ".pyc")), bad
            assert "sora_draw_win.c" not in bad, "library sources stay out (they are in libtotkrt.a)"
        text = json.dumps(man).lower()
        assert "kairi" not in json.dumps({k: v for k, v in man.items() if k != "files"}).lower()
        assert "melty" not in text
        # the gen.py of the kit imports from kit/tools and kit/recomp: every tools import of gen.py + build_game.py is there
        zp = os.path.join(base, brand.asset_name("0.1.0-alpha"))
        mkzip.write_zip(out, zp, "0.1.0-alpha")
        with zipfile.ZipFile(zp) as z:
            tops = {n.split("/", 1)[0] for n in z.namelist()}
            assert tops == {"Tears-of-the-Keyblade-0.1.0-alpha"}, tops
        try:
            mkzip.main(["--out", os.path.join(base, "rel2"), "--dll", dll, "--runtime-libs", libs, "--kh2kit", kh2kit,
                        "--zip", os.path.join(base, "x.zip")])
            raise AssertionError("a zip under another name must be refused")
        except SystemExit as e:
            assert "must be named" in str(e)
        try:
            mkzip.build_folder(out, "0.1.0-alpha", dll, libs)
            raise AssertionError("a non-empty out must be refused")
        except SystemExit as e:
            assert "not empty" in str(e)
        # (s320 tester) --readme: the .txt lands at the folder's top and in the manifest; anything else is refused
        rd = fakes.write(os.path.join(base, "README - tester build.txt"), "plain words\nv @VERSION@\n")
        man = mkzip.build_folder(os.path.join(base, "rel_rd"), "0.1.0-alpha.test1", dll, libs, kh2kit=kh2kit, kh2src=kh2src,
                                 readme=rd)
        assert "README - tester build.txt" in man["files"], "the readme is in the manifest"
        with open(os.path.join(base, "rel_rd", "README - tester build.txt"), "rb") as f:
            assert f.read() == b"plain words\r\nv 0.1.0-alpha.test1\r\n", "version filled in, CRLF lines"
        try:
            mkzip.build_folder(os.path.join(base, "rel_rd2"), "0.1.0-alpha", dll, libs, kh2kit=kh2kit, kh2src=kh2src, readme=dll)
            raise AssertionError("a readme that is not a .txt must be refused")
        except SystemExit as e:
            assert "not a .txt" in str(e)
        # (s324 relprep) a README with a @TODO@ spot left to fill is refused
        rd3 = fakes.write(os.path.join(base, "todo", "README - tester build.txt"), "plain words\n@TODO@ a line goes here\n")
        try:
            mkzip.build_folder(os.path.join(base, "rel_rd3"), "0.1.0-alpha", dll, libs, kh2kit=kh2kit, kh2src=kh2src, readme=rd3)
            raise AssertionError("a readme with a @TODO@ line must be refused")
        except SystemExit as e:
            assert "@TODO@" in str(e)
        assert not os.path.exists(os.path.join(base, "rel_rd3")), "refused before anything is copied"
        # a kit whose tools were built from other sources, no kit, no expect.json: refused
        kj = os.path.join(kh2kit, "kit.json")
        good = open(kj, encoding="utf-8").read()
        fakes.write(kj, json.dumps({"src": dict(json.loads(good)["src"], sorabake="0" * 64)}))
        for k, src, want in ((kh2kit, kh2src, "sorabake"), (None, kh2src, "not a Legend of Kairi bake kit"),
                             (os.path.join(base, "libs"), kh2src, "not a Legend of Kairi bake kit")):
            try:
                mkzip.build_folder(os.path.join(base, "rel_%d" % len(want + str(k))), "0.1.0-alpha", dll, libs, kh2kit=k, kh2src=src)
                raise AssertionError("must be refused: " + want)
            except SystemExit as e:
                assert want in str(e), str(e)
        fakes.write(kj, good)
        os.remove(os.path.join(kh2src, "expect.json"))
        try:
            mkzip.build_folder(os.path.join(base, "rel_noexp"), "0.1.0-alpha", dll, libs, kh2kit=kh2kit, kh2src=kh2src)
            raise AssertionError("no expect.json must be refused")
        except SystemExit as e:
            assert "expect.json" in str(e)
    print("test_mkzip: ok")


if __name__ == "__main__":
    main()
