"""Tests for heartless.py (s324 hltears: the install's KH2 Heartless bake step) with a fake hl_bake.py (the runner writes made-up
files). No game data, no KINGDOM HEARTS.
    python tools/sora/installer/test_heartless.py"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import brand  # noqa: E402
import fakes  # noqa: E402
import heartless  # noqa: E402
import kbuild  # noqa: E402
import logo  # noqa: E402


class _Ctx:
    def __init__(self, root, runner):
        self.root, self.release, self.totk = root, root, {"romfs": os.path.join(root, "romfs"), "release": "0.5.2-rc1"}
        self.guard = kbuild.Guard(root, [])
        self.logs, self.calls = [], []
        self.log = self.logs.append
        self.progress = lambda *a: None
        self.runner = runner


def bake(root):
    work = os.path.join(root, brand.BUILD_CACHE, "kh2bake", "work")
    fakes.write(os.path.join(work, "cs", "sorabake", "sorabake.exe"), b"MZ")
    os.makedirs(os.path.join(work, "kh2"), exist_ok=True)
    fakes.write(os.path.join(root, *heartless.SCRIPT), b"# the bake tool")


def tool(code=0, skip=None, kinds=heartless.KINDS):
    """the fake hl_bake.py: every file (skip = one it leaves out), kinds = the JSON's kinds"""
    def run(ctx, step, script, args, parse=None, python=None):
        ctx.calls.append((step, script, list(args), python))
        out = args[args.index("--out") + 1]
        for f in heartless.FILES:
            if f == skip:
                continue
            with open(os.path.join(out, f), "w", encoding="utf-8") as h:
                h.write(json.dumps({"format": 1, "kinds": {k: {} for k in kinds}}) if f.endswith(".json") else f * 10)
        return code
    return run


def test_step(base):
    root = os.path.join(base, "root")
    os.makedirs(root)
    c = _Ctx(root, tool())
    out = heartless.out_dir(c)
    r = heartless.step_heartless(c)
    assert r.get("failed") and not heartless.current_heartless(c, r), "no Sora bake yet: the step fails, not the install"
    assert any("could not be baked" in l and "sorabake" in l for l in c.logs), c.logs
    assert not os.path.exists(out)
    bake(root)
    r = heartless.step_heartless(c)
    assert not r.get("failed") and heartless.current_heartless(c, r), (r, c.logs)
    step, script, args, py = c.calls[-1]
    sb, kh2, dn = logo.inputs(c)
    assert step == "heartless" and script == os.path.join(root, *heartless.SCRIPT) and py == kbuild.bake_python(c)
    assert args[:2] == ["--kh2", kh2] and args[4:] == ["--sorabake", sb, "--dotnet", dn], args
    assert out == os.path.join(root, brand.SORA_DATA, "heartless")
    assert sorted(os.listdir(out)) == sorted(heartless.FILES) and sorted(r["files"]) == sorted(heartless.FILES)
    assert not os.path.exists(os.path.join(root, brand.BUILD_CACHE, "heartless")), "the work folder is cleaned"
    with open(os.path.join(out, "shadow_pose.bin"), "ab") as f:   # a changed file: not current, the step runs again
        f.write(b"x")
    assert not heartless.current_heartless(c, r)
    k1 = heartless.key_heartless(c)
    assert k1 == heartless.key_heartless(c) and len(k1) > 8
    fakes.write(os.path.join(root, *heartless.SCRIPT), b"# another bake tool")
    assert heartless.key_heartless(c) != k1, "a new bake tool: the step runs again"
    # failures leave no folder and never stop the install
    for runner, why in ((tool(code=2), "exit code 2"), (tool(skip="lbody_pose.bin"), "lbody_pose.bin"),
                        (tool(kinds=("shadow",)), "kinds")):
        heartless.step_heartless(c)
        assert os.path.isdir(out)
        c2 = _Ctx(root, runner)
        r = heartless.step_heartless(c2)
        assert r.get("failed") and not os.path.exists(out) and any(why in l for l in c2.logs), (why, c2.logs)


def test_register():
    ph = [p for p, _l in kbuild.PHASES]
    assert ph.count("heartless") == 1 and ph.index("heartless") == ph.index("finish") - 1 and ph[-1] == "finish", ph
    assert kbuild.STEPS["heartless"] == (heartless.step_heartless, heartless.key_heartless, heartless.current_heartless)
    assert kbuild.WEIGHT["heartless"] >= 1 and brand.SORA_DATA in kbuild.MADE
    here = os.path.dirname(os.path.abspath(__file__))
    drv = open(os.path.join(here, "..", "driver", "sora_totk_heartless.h"), encoding="utf-8").read()
    assert '"%s/sora-data/heartless"' % "%s" in drv and brand.SORA_DATA == "sora-data", "the driver reads the folder the step writes"
    for k in heartless.KINDS:
        assert '"%s"' % k in open(os.path.join(here, "..", "driver", "sora_totk_hlbake.h"), encoding="utf-8").read(), k
    assert os.path.isfile(os.path.join(here, "..", "kh2bake", "hl_bake.py"))
    lst = json.load(open(os.path.join(here, "..", "kh2bake", "tears_kh2_files.json"), encoding="utf-8"))["files"]
    for obj in ("M_EX020.mdlx", "M_EX020.mset", "M_EX020.a.us", "M_EX010.mdlx", "M_EX010.mset", "M_EX010.a.us", "M_EX050.mdlx",
                "B_BB110.mdlx", "B_BB110.mset", "F_BB050.mdlx", "F_BB050.mset",   # (s324 dttears: + Dark Thorn, the chandelier)
                "B_EX420.mdlx", "B_EX420.mset", "B_EX420.a.us"):   # (s325 lwtears: + Lingering Will; s327 seplw: + his a.us, PAX)
        assert any(f[0] == "kh2_fifth/original/obj/" + obj for f in lst), obj
    assert any(f[0] == "kh2_fourth/original/ard/us/bb05.ard" for f in lst), "(s324 dttears) the ballroom's spawns"
    assert "dthorn" in heartless.KINDS and "chand_pose.bin" in heartless.FILES and len(heartless.FILES) == 22
    assert "lwill" in heartless.KINDS and "lwill_pose.bin" in heartless.FILES   # (s325 lwtears)
    # (s325 sephtears) KH2 FM Sephiroth: his kh2_sixth files, his sounds + voices, Hollow Bastion's hb01.ard (his BattleLevel)
    assert "seph" in heartless.KINDS and "seph_pose.bin" in heartless.FILES
    for rel in ("kh2_sixth/original/obj/N_HB630.mdlx", "kh2_sixth/original/obj/N_HB630.mset", "kh2_sixth/original/obj/N_HB630.a.us",
                "kh2_sixth/original/se/se363.win32.scd", "kh2_sixth/original/voice/us/battle/sephiroth.win32.scd",
                "kh2_fourth/original/ard/us/hb01.ard", "kh2_sixth/remastered/obj/N_HB630.a.us/-0.dds"):
        assert any(f[0] == rel for f in lst), rel
    assert os.path.isfile(os.path.join(here, "..", "kh2bake", "hl_bake_seph.py"))
    # (s324 hlfx) the KH2 Heartless' fx / sfx rows: sorabuild's opt-in key on in the bake config, LoK's steps in the copy, and the
    # KH2 files they read (picked before sorabuild runs: kh2bake.main) in Tears' own pick list
    assert kbuild.BAKE_CFG.get("heartless") is True, kbuild.BAKE_CFG
    sbd = os.path.join(here, "..", "kh2bake", "sorabuild")
    for rel in ("steps/heartless.py", "fx/heartlessfx.py", "fx/sfxheartless.py", "fxrec/files_heartless.txt"):
        assert os.path.isfile(os.path.join(sbd, *rel.split("/"))), rel
    have = {f[0] for f in lst}
    for rel in ("kh2_fifth/original/obj/B_BB110.a.us", "kh2_sixth/original/se/se200.win32.scd",
                "kh2_sixth/original/se/se201.win32.scd", "kh2_sixth/original/se/se241.win32.scd",
                "kh2_fifth/remastered/obj/M_EX020.a.us/-0.dds", "kh2_fifth/remastered/obj/M_EX010.a.us/-0.dds",
                "kh2_fifth/remastered/obj/M_EX050.a.us/-9.dds", "kh2_fifth/remastered/obj/B_BB110.a.us/-14.dds"):
        assert rel in have, rel
    kb = open(os.path.join(here, "..", "kh2bake", "kh2bake.py"), encoding="utf-8").read()
    assert kb.index("pick_tears(cfg, kh2_root(cfg))") < kb.index("sorabuild.main()"), "Tears' picks before sorabuild"
    melty = open(os.path.join(here, "..", "melty", "build.py"), encoding="utf-8").read()
    assert '"heartless": (' in melty, "the Melty bridge's stage row"


def main():
    with fakes.scratch("tokheartless") as base:
        test_register()
        test_step(base)
    print("test_heartless: OK")


if __name__ == "__main__":
    main()
