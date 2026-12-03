"""Tests for totkfind: the TotK Recomp install check, the Sora bake check (= runtime/sora_draw_win.c bake_load), finding a
Legend of Kairi folder. Fake folders only.   python tools/sora/installer/test_totkfind.py"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fakes  # noqa: E402
import totkfind  # noqa: E402


def test_totk(base):
    t = fakes.make_totk(base)
    ok, msg, info = totkfind.check_totk(t, os.path.join(base, "Tears"))
    assert ok, msg
    assert info["cpu"] == "v3" and info["exefs"].endswith("exefs") and info["python"].endswith(os.path.join("python", "python.exe"))
    assert "0.5.2-rc1" in msg and "1.4.3" in msg
    # another TotK Recomp release / game update / unfinished setup / missing kit / missing game files
    for kw, want in (({"release": "0.6.0+abc"}, "0.5.2-rc1"), ({"version": "1.2.1"}, "1.4.3"), ({"kit_version": "0.4.0"}, "build kit")):
        t2 = fakes.make_totk(base, name="T-%s" % list(kw.values())[0], **kw)
        ok, msg, _ = totkfind.check_totk(t2)
        assert not ok and want in msg, (kw, msg)
    t3 = fakes.make_totk(base, name="T-nocompile")
    rec = json.load(open(os.path.join(t3, "totk-install.json")))
    del rec["steps"]["compile"]
    json.dump(rec, open(os.path.join(t3, "totk-install.json"), "w"))
    ok, msg, _ = totkfind.check_totk(t3)
    assert not ok and "did not finish" in msg, msg
    t4 = fakes.make_totk(base, name="T-noninja")
    os.remove(os.path.join(t4, "build-kit", "bin", "ninja.exe"))
    ok, msg, _ = totkfind.check_totk(t4)
    assert not ok and "ninja" in msg, msg
    t5 = fakes.make_totk(base, name="T-noromfs")
    os.remove(os.path.join(t5, "romfs", "romfs.bin"))
    ok, msg, _ = totkfind.check_totk(t5)
    assert not ok and "romfs" in msg, msg
    t6 = fakes.make_totk(base, name="T-nosdl")
    os.remove(os.path.join(t6, "SDL3.dll"))
    ok, msg, _ = totkfind.check_totk(t6)
    assert not ok and "SDL3.dll" in msg, msg
    # nested folders are refused both ways
    assert not totkfind.check_totk(t, os.path.join(t, "Tears"))[0]
    assert not totkfind.check_totk(t, base)[0]
    assert not totkfind.check_totk(os.path.join(base, "nope"))[0]
    assert not totkfind.check_totk("")[0]
    assert not totkfind.check_totk("C:/Spiele/J\u00f6rg/TotK")[0]
    assert not totkfind.check_totk(os.path.join(base, "Legend of Kairi"))[0]
    # TotK Recomp's own setup.json (TOK_TOTK_RECENT stands in for %LOCALAPPDATA%\TotK Recomp\setup.json)
    sj = fakes.write(os.path.join(base, "recent", "setup.json"), json.dumps({"format": 1, "dest": t}))
    os.environ["TOK_TOTK_RECENT"] = sj
    try:
        assert os.path.normcase(totkfind.recent_totk()) == os.path.normcase(t)
        fakes.write(sj, "{broken")
        assert totkfind.recent_totk() == ""
    finally:
        del os.environ["TOK_TOTK_RECENT"]
    # the copy list: what exists, never the .part folder of a stopped generator
    files, dirs = totkfind.game_copy_list(t)
    assert "SDL3.dll" in files and "nvngx_dlss.dll" in files and "amd_fidelityfx_loader_vk.dll" not in files
    assert dirs == ["shader-cache", "romfs-patches", "romfs-patches-xbox"], dirs


def test_bakes(base):
    good = fakes.make_bakes(os.path.join(base, "good"))
    ok, msg, s = totkfind.check_bakes(os.path.join(good, "sora_model.bin"), os.path.join(good, "sora_pose.bin"))
    assert ok and s["bones"] == 4 and s["slots"] == 2, msg
    for name, kw, want in (("magic", {"model_magic": b"XXXX"}, "not Sora bakes"), ("bones", {"pose_bones": 5}, "bone count"),
                           ("tex", {"tex_past_end": True}, "texture past the end"), ("short", {"short_pose": True}, "pose slot")):
        d = fakes.make_bakes(os.path.join(base, name), **kw)
        ok, msg, _ = totkfind.check_bakes(os.path.join(d, "sora_model.bin"), os.path.join(d, "sora_pose.bin"))
        assert not ok and want in msg, (name, msg)
    ok, msg, _ = totkfind.check_bakes(os.path.join(base, "none", "a"), os.path.join(base, "none", "b"))
    assert not ok and "could not be read" in msg


def test_sora(base):
    k = fakes.make_kairi(base)
    ok, msg, info = totkfind.check_sora(k)
    assert ok and info["dir"] == os.path.join(k, "data"), msg
    flat = fakes.make_bakes(os.path.join(base, "flat"))
    assert totkfind.check_sora(flat)[0]
    empty = os.path.join(base, "empty")
    os.makedirs(empty)
    ok, msg, _ = totkfind.check_sora(empty)
    assert not ok and "No Sora files" in msg
    assert not totkfind.check_sora("")[0]
    # s319 rev2 F6: the driver's three files are needed too (an older Legend of Kairi folder without them is refused)
    assert sorted(info["extras"]) == ["fx/fx.bin", "hud/cmd.bin", "hud/hud.bin", "sfx/sfx.bin", "sora_hits.bin",
                                      "sora_motion.bin"], info
    assert all(os.path.isfile(p) for p in info["extras"].values())
    for rel, _m, what, _e in totkfind.EXTRAS:
        d = fakes.make_bakes(os.path.join(base, "miss_" + rel.replace("/", "_")), extras=False)
        fakes.make_extras(d, skip=(rel,))
        ok, msg, _ = totkfind.check_sora(d)
        assert not ok and what in msg and "missing" in msg, (rel, msg)
        d = fakes.make_bakes(os.path.join(base, "bad_" + rel.replace("/", "_")), extras=False)
        fakes.make_extras(d, bad=(rel,))
        ok, msg, _ = totkfind.check_sora(d)
        assert not ok and what in msg and "damaged" in msg, (rel, msg)
    tiny = fakes.make_bakes(os.path.join(base, "tiny"))
    fakes.write(os.path.join(tiny, "sora_hits.bin"), b"SKRH")         # the magic alone: the driver wants more than 16 bytes
    assert not totkfind.check_sora(tiny)[0]
    sfx2 = fakes.make_bakes(os.path.join(base, "sfx2"))
    fakes.write(os.path.join(sfx2, "sfx", "sfx.bin"), b"SKSF" + b"\2\0\0\0" + b"\0" * 16)   # sfx.bin version 2
    assert not totkfind.check_sora(sfx2)[0]
    # (s319 hudpkg) the HUD files' own size + version tests
    short = fakes.make_bakes(os.path.join(base, "hudshort"))
    fakes.write(os.path.join(short, "hud", "hud.bin"), b"SKHD" + b"\1\0\0\0" + b"\0" * 40)      # 48 bytes: the HUD wants more
    assert not totkfind.check_sora(short)[0]
    cmd2 = fakes.make_bakes(os.path.join(base, "cmd2"))
    fakes.write(os.path.join(cmd2, "hud", "cmd.bin"), b"SKCM" + b"\2\0\0\0" + b"\0" * 200)     # cmd.bin version 2
    assert not totkfind.check_sora(cmd2)[0]
    # (s320 kh2bake) fx.bin version 2 / too short, and the menu's files (check_menu)
    fx2 = fakes.make_bakes(os.path.join(base, "fx2"))
    fakes.write(os.path.join(fx2, "fx", "fx.bin"), b"SKFX" + b"\2\0\0\0" + b"\0" * 60)
    assert not totkfind.check_sora(fx2)[0]
    fakes.write(os.path.join(fx2, "fx", "fx.bin"), b"SKFX" + b"\1\0\0\0" + b"\0" * 20)
    assert not totkfind.check_sora(fx2)[0]
    m = fakes.make_menu(os.path.join(base, "menu"))
    assert totkfind.check_menu(m) == (True, "")
    for rel, magic, what in totkfind.MENU:
        d = fakes.make_menu(os.path.join(base, "menu_" + rel.replace("/", "_")))
        os.remove(os.path.join(d, *rel.split("/")))
        ok, msg = totkfind.check_menu(d)
        assert not ok and "missing" in msg and what[1:] in msg, (rel, msg)
        if magic:
            fakes.write(os.path.join(d, *rel.split("/")), b"XXXX\1\0\0\0")
            ok, msg = totkfind.check_menu(d)
            assert not ok and "damaged" in msg, (rel, msg)


def main():
    with fakes.scratch("find") as base:
        test_totk(base)
        test_bakes(base)
        test_sora(base)
    print("test_totkfind: ok")


if __name__ == "__main__":
    main()
