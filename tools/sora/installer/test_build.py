"""Tests for the install steps (kbuild) with fake folders and a fake build runner: what is written where, that the TotK Recomp
install and the KINGDOM HEARTS folder are never changed, the commands the bake + lift + compile get, re-runs skip what is
unchanged, the bake's pins, the --sora dev shortcut, the launchers, the uninstaller.   python tools/sora/installer/test_build.py"""
import json
import os
os.environ["TOK_OVERLAP"] = "0"   # (s342) this file pins the OLD step order; overlap ON (the default) is test_overlap.py's
import shutil
import sys
import threading

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import brand  # noqa: E402
import fakes  # noqa: E402
import kbuild  # noqa: E402
import kgame  # noqa: E402
import kuninstall  # noqa: E402

kgame.make_shortcut = lambda *a, **k: (_ for _ in ()).throw(RuntimeError("no shortcuts in this test"))   # test_shortcut has them


def ctx_for(root, totk, kh2, runner, logs=None, cancel=None, sora=None):
    return kbuild.Ctx(root, totk, kh2, log=(logs.append if logs is not None else (lambda s: None)), runner=runner, cancel=cancel,
                      sora=sora)


def test_full(base):
    totk = fakes.make_totk(base)
    kairi = fakes.make_kh2(base)
    root = fakes.make_release(base)
    before_t, before_k = fakes.digest(totk), fakes.digest(kairi)
    run = fakes.FakeRunner()
    logs = []
    prog = []
    c = ctx_for(root, totk, kairi, run, logs)
    c.progress = lambda p, f, t: prog.append((p, f))
    rec = kbuild.run_all(c)
    assert rec["done"] and set(rec["steps"]) == {"sora", "lift", "compile", "game", "prompts", "shrines", "chests", "gear", "updrafts", "enemies", "worldobj", "logo", "heartless", "finish"}, rec
    assert fakes.digest(totk) == before_t, "the TotK Recomp install must never change"
    assert fakes.digest(kairi) == before_k, "the KINGDOM HEARTS folder must never change"
    # what the install made
    for n in ("totk.exe", "romfs-index.bin", "sora_mod.dll", "SDL3.dll", "libopus-0.dll", "nvngx_dlss.dll", "totk_xlate.exe",
              "totk.ini", brand.LAUNCHER, brand.UPDATER, brand.UNINSTALLER, brand.RECORD, brand.BUGREPORT, brand.BUGREPORT_PS1,
              os.path.join("sora-data", "sora_model.bin"), os.path.join("sora-data", "sora_pose.bin"),
              os.path.join("sora-data", "sora_motion.bin"), os.path.join("sora-data", "sora_hits.bin"),
              os.path.join("sora-data", "sfx", "sfx.bin"), os.path.join("sora-data", "hud", "hud.bin"),
              os.path.join("sora-data", "hud", "cmd.bin"), os.path.join("sora-data", "fx", "fx.bin"),
              os.path.join("sora-data", "hud", "camp.bin"), os.path.join("sora-data", "hud", "camp_seq.bin"),
              os.path.join("sora-data", "hud", "itempic.bin"), os.path.join("sora-data", "levels", "kh2_sora_levels.json"),
              os.path.join("shader-cache", "shader-cache.pack"), os.path.join("romfs-patches-xbox", "UI", "a.bin"),
              os.path.join("profile", "save", "slot0", "progress.sav")):
        assert os.path.isfile(os.path.join(root, n)), n
    assert not os.path.exists(os.path.join(root, "romfs-patches-xbox.part-123")), "a stopped generator's .part folder is not copied"
    # (s321 zipfix, LoK e658be4e) sora-data/BUILD_ID: none while the manifest has no commit (the launcher skips its check) ...
    bid = os.path.join(root, "sora-data", "BUILD_ID")
    assert not os.path.exists(bid) and any("no build id in manifest.json" in x for x in logs), logs[-5:]
    # ... the manifest's commit once a run finished (an up-to-date run too: every step skipped, the id still written)
    with open(os.path.join(root, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump({"release": brand.APP_ID, "version": "0.1.0-alpha", "commit": "e953d1b0123456789abcdef0123456789abcdef0"}, f)
    kbuild.run_all(ctx_for(root, totk, kairi, fakes.FakeRunner()))
    assert open(bid, "rb").read() == b"e953d1b0123456789abcdef0123456789abcdef0\r\n"
    assert not os.path.exists(os.path.join(root, "exefs")) and not os.path.exists(os.path.join(root, "romfs")), \
        "the game files stay in the TotK install (the launcher points at them)"
    assert open(os.path.join(root, "totk.exe"), "rb").read() == b"MZ built totk"
    # the bake: the kit's python runs tools/kh2bake/kh2bake.py with a config of Legend of Kairi's installer's keys
    (s0, sc0, a0), (s1, sc1, a1), (s2, sc2, a2) = run.calls[:3]
    # (s320 prompts) the KH2 layout's prompts: OUR kit's make_romfs_patches.py on the TotK romfs, into root, fonts reused
    assert [c[0] for c in run.calls[3:]] == ["prompts-kh2", "prompts-kh2-xbox", "prompts-kh2-playstation"], run.calls
    for st, sc, a in run.calls[3:]:
        style = st[len("prompts-"):]
        assert sc == os.path.join(root, "kit", "tools", "make_romfs_patches.py"), sc
        assert a[a.index("--romfs") + 1] == os.path.join(totk, "romfs") and a[a.index("--prompts") + 1] == style
        assert a[a.index("--out") + 1] == os.path.join(root, "romfs-patches-" + style) and a[a.index("--version") + 1] == "v143"
        assert os.path.isfile(os.path.join(root, "romfs-patches-" + style, "manifest.tsv")), style
    assert "--reuse" not in run.calls[3][2], "kh2 has no fonts to link"
    xa = run.calls[4][2]
    assert xa[xa.index("--reuse") + 1] == os.path.join(root, "romfs-patches-xbox"), xa
    assert "--reuse" not in run.calls[5][2], "the fake TotK has no romfs-patches-playstation"
    assert s0 == "sora" and sc0 == os.path.join(root, "tools", "kh2bake", "kh2bake.py") and a0[0] == "--config", run.calls[0]
    assert run.python == os.path.join(root, "kit", "kh2", "python", "python.exe")
    cfg = json.load(open(a0[1], encoding="utf-8"))
    assert cfg["kh2img"] == os.path.join(kairi, "Image", "dt").replace("\\", "/") and cfg["kh2exe"].endswith("KINGDOM HEARTS II FINAL MIX.exe")
    assert {k: cfg[k] for k in ("fx", "sounds", "fx_keep", "pose")} == {"fx": "fxrec", "sounds": "recipe", "fx_keep": "used", "pose": "kh2"}
    assert cfg.get("heartless") is True, "(s324 hlfx) the KH2 Heartless' fx / sfx rows (sorabuild's opt-in key)"
    assert os.path.normcase(cfg["out"]) == os.path.normcase(os.path.join(root, "sora-data").replace("\\", "/"))
    assert os.path.normcase(cfg["work"]) == os.path.normcase(os.path.join(root, "build-cache", "kh2bake", "work").replace("\\", "/"))
    assert os.path.normcase(cfg["kit"]) == os.path.normcase(os.path.join(root, "kit", "kh2").replace("\\", "/"))
    rec0 = kbuild.read_record(root)
    assert rec0["steps"]["sora"]["mode"] == "bake" and rec0["kh2"] == os.path.abspath(kairi) and not rec0["sora"], rec0
    assert set(rec0["steps"]["sora"]["files"]) == set(fakes.bake_pins()), rec0["steps"]["sora"]["files"]
    # the two build commands
    assert s1 == "lift" and sc1 == os.path.join(root, "kit", "recomp", "gen.py")
    assert a1[a1.index("--exefs") + 1] == os.path.join(totk, "exefs")
    assert a1[a1.index("--patches") + 1] == os.path.join(root, "kit", "recomp", "patches-v143.txt")
    assert s2 == "compile" and sc2 == os.path.join(root, "kit", "tools", "build_game.py")
    kit = os.path.join(totk, "build-kit")
    want = {"--toolchain": os.path.join(kit, "llvm"), "--deps": os.path.join(kit, "runtime", "deps"),
            "--ninja": os.path.join(kit, "bin", "ninja.exe"), "--pgo": os.path.join(kit, "data", "pgo-v143.profdata"),
            "--runtime": os.path.join(root, "kit", "runtime"), "--runtime-lib": os.path.join(root, "kit", "runtime", "libtotkrt.a"),
            "--romfs": os.path.join(totk, "romfs"), "--exefs": os.path.join(totk, "exefs"), "--profile": os.path.join(root, "profile"),
            "--version": "v143", "--cpu": "v3", "--out": os.path.join(root, "build-cache", "build"),
            "--expected": os.path.join(root, "kit", "tools", "data", "expected-v1.4.3.json")}
    for k, v in want.items():
        assert a2[a2.index(k) + 1] == v, (k, a2[a2.index(k) + 1], v)
    # the progress reached every phase and ended at 1.0
    last = dict(prog)          # the last value of each phase
    assert set(last) == {k for k, _ in kbuild.PHASES} and all(last[k] == 1.0 for k, _ in kbuild.PHASES), last
    # the launcher
    bat = open(os.path.join(root, brand.LAUNCHER), "rb").read().decode()
    assert '\r\n' in bat and 'set "TOK_TOTK=%s"' % os.path.normpath(totk) in bat and 'start "" "%~dp0totk.exe"' in bat
    for line in ('set "TOTK_SORA_MODEL=%~dp0sora-data\\sora_model.bin"', 'set "TOTK_SORA_RELOAD=0"', 'set "TOTK_ROMFS=%TOK_TOTK%\\romfs"',
                 'set "TOTK_SORA_FX=%~dp0sora-data\\fx\\fx.bin"',
                 'set "TOTK_PROFILE_DIR=%~dp0profile"'):
        assert line in bat, line
    upd = open(os.path.join(root, brand.UPDATER), "rb").read().decode()
    assert os.path.normpath(os.path.join(totk, "build-kit", "python", "python.exe")) in upd and "selfupdate.py" in upd
    # a second run: every step up to date, nothing rebuilt
    run2 = fakes.FakeRunner()
    logs2 = []
    kbuild.run_all(ctx_for(root, totk, kairi, run2, logs2))
    assert run2.calls == [] and sum("up to date" in l for l in logs2) == 6, logs2
    # the player's own settings + saves in the mod folder are never overwritten by a re-run
    fakes.write(os.path.join(root, "totk.ini"), "# mine now\n")
    fakes.write(os.path.join(root, "profile", "save", "slot0", "progress.sav"), b"mod save")
    # a new sora_mod.dll (an update) re-runs the game step only
    fakes.write(os.path.join(root, "bin", "sora_mod.dll"), b"MZ sora v2")
    run3 = fakes.FakeRunner()
    logs3 = []
    kbuild.run_all(ctx_for(root, totk, kairi, run3, logs3))
    assert run3.calls == [] and open(os.path.join(root, "sora_mod.dll"), "rb").read() == b"MZ sora v2"
    assert open(os.path.join(root, "totk.ini")).read() == "# mine now\n"
    assert open(os.path.join(root, "profile", "save", "slot0", "progress.sav"), "rb").read() == b"mod save"
    # a changed patch file (an update's lifter) lifts + compiles again
    fakes.write(os.path.join(root, "kit", "recomp", "patches-v143.txt"), "site sora main 2b0390 # v2\n")
    run4 = fakes.FakeRunner(exe=b"MZ totk v2")
    kbuild.run_all(ctx_for(root, totk, kairi, run4))
    assert [c[0] for c in run4.calls] == ["lift", "compile"] and open(os.path.join(root, "totk.exe"), "rb").read() == b"MZ totk v2"
    # a totk.exe changed by hand is rebuilt
    fakes.write(os.path.join(root, "totk.exe"), b"tampered")
    run5 = fakes.FakeRunner()
    kbuild.run_all(ctx_for(root, totk, kairi, run5))
    assert [c[0] for c in run5.calls] == ["compile"], run5.calls
    assert fakes.digest(totk) == before_t and fakes.digest(kairi) == before_k
    # the uninstaller: removes what the install made, keeps the saves + settings, never touches the other folders
    # (s320 prompts) a style that failed: logged, the install still finishes, the next run makes it again
    import shutil as _sh
    _sh.rmtree(os.path.join(root, "romfs-patches-kh2-xbox"))
    rf = fakes.FakeRunner(fail="prompts-kh2-xbox")
    logs6 = []
    rec6 = kbuild.run_all(ctx_for(root, totk, kairi, rf, logs6))
    assert rec6["done"] and rec6["steps"]["prompts"]["failed"] == ["kh2-xbox"], rec6["steps"]["prompts"]
    assert any("kh2-xbox prompts could not be made" in l for l in logs6), logs6
    rg = fakes.FakeRunner()
    kbuild.run_all(ctx_for(root, totk, kairi, rg))
    assert [c[0] for c in rg.calls] == ["prompts-kh2", "prompts-kh2-xbox", "prompts-kh2-playstation"], rg.calls
    assert kbuild.read_record(root)["steps"]["prompts"]["failed"] == []
    removed = kuninstall.uninstall(root, desktop="")
    assert removed and not os.path.exists(os.path.join(root, "totk.exe")) and not os.path.exists(os.path.join(root, "build-cache"))
    assert not os.path.exists(os.path.join(root, "romfs-patches-xbox")) and not os.path.exists(os.path.join(root, "sora-data"))
    assert not [n for n in os.listdir(root) if n.startswith("romfs-patches-kh2")], "the KH2 prompts go too"
    assert not os.path.exists(os.path.join(root, "build-cache", "kh2bake")), "the bake's work files go with build-cache"
    assert os.path.isfile(os.path.join(root, "profile", "save", "slot0", "progress.sav")) and os.path.isfile(os.path.join(root, "totk.ini"))
    assert os.path.isfile(os.path.join(root, brand.UNINSTALLER)), "the running uninstaller .bat stays"
    assert not os.path.exists(os.path.join(root, brand.BUGREPORT)) and not os.path.exists(os.path.join(root, brand.BUGREPORT_PS1))   # (s324 polish L1)
    assert os.path.isfile(os.path.join(root, "kit", "recomp", "gen.py")) and os.path.isfile(os.path.join(root, "manifest.json"))
    left = kbuild.read_record(root)      # (s319 rev2 N3) a small record stays: ours, uninstalled, not done
    assert left.get("release") == brand.APP_ID and left.get("uninstalled") and not left.get("done") and "steps" not in left, left
    kuninstall.uninstall(root, delete_saves=True, desktop="")
    assert not os.path.exists(os.path.join(root, "profile")) and not os.path.exists(os.path.join(root, "totk.ini"))
    assert fakes.digest(totk) == before_t and fakes.digest(kairi) == before_k
    try:
        kuninstall.uninstall(totk, desktop="")
        raise AssertionError("uninstall must refuse a folder that is not ours")
    except RuntimeError as e:
        assert "not a Tears of the Keyblade folder" in str(e)
    # (s319 rev2 N3) our manifest alone is not enough: no install record, or TotK Recomp's own record = refused, nothing removed
    stray = fakes.make_release(base, name="Stray")
    fakes.write(os.path.join(stray, "totk.exe"), b"MZ keep")
    for extra, want in (({}, "no Tears of the Keyblade install record"), ({"totk-install.json": "{}"}, "TotK Recomp folder")):
        for n, data in extra.items():
            fakes.write(os.path.join(stray, n), data)
        if not extra:
            assert not os.path.exists(os.path.join(stray, brand.RECORD))
        else:
            fakes.write(os.path.join(stray, brand.RECORD), json.dumps({"release": brand.APP_ID}))
        try:
            kuninstall.uninstall(stray, desktop="")
            raise AssertionError("uninstall must refuse %s" % extra)
        except RuntimeError as e:
            assert want in str(e), (want, str(e))
        assert open(os.path.join(stray, "totk.exe"), "rb").read() == b"MZ keep"
    # a new install over the uninstalled folder drops the "uninstalled" mark
    rec = kbuild.run_all(ctx_for(root, totk, kairi, fakes.FakeRunner()))
    assert rec["done"] and "uninstalled" not in rec and "uninstalled" not in kbuild.read_record(root)


def test_v2_and_failures(base):
    totk = fakes.make_totk(base, name="T2", cpu="v2", extra=False)
    kairi = fakes.make_kh2(base, name="KH2b", store="Epic")
    root = fakes.make_release(base, name="R2")
    run = fakes.FakeRunner()
    kbuild.run_all(ctx_for(root, totk, kairi, run))
    cfg = json.load(open(run.calls[0][2][1], encoding="utf-8"))
    assert cfg["kh2img"] == os.path.join(kairi, "Image", "en").replace("\\", "/"), cfg     # Epic: Image/en
    a = run.calls[2][2]
    assert a[a.index("--cpu") + 1] == "v2" and a[a.index("--runtime-lib") + 1].endswith("libtotkrt-v2.a")
    # a failed compile: plain words + the log path, the record keeps the lift
    root2 = fakes.make_release(base, name="R3")
    try:
        kbuild.run_all(ctx_for(root2, totk, kairi, fakes.FakeRunner(fail="compile")))
        raise AssertionError("must fail")
    except kbuild.InstallError as e:
        assert "Building totk.exe failed" in str(e) and "compile.log" in str(e)
    # (review339m L2) the RomFS pin's reason line reaches the player's error, not only the log
    class PinRunner(fakes.FakeRunner):
        def __call__(self, ctx, step, script, args, parse=None, python=None):
            if step == "compile":
                if parse:
                    parse("romfs_index: X/index.json is not the RomFS this build is for: romfs_size is 1, the pinned RomFS has 2 bytes")
                return 1
            return super().__call__(ctx, step, script, args, parse, python)
    root2b = fakes.make_release(base, name="R3b")
    try:
        kbuild.run_all(ctx_for(root2b, totk, kairi, PinRunner()))
        raise AssertionError("must fail")
    except kbuild.InstallError as e:
        assert "romfs_index: " in str(e) and "is not the RomFS this build is for" in str(e) and "compile.log" in str(e), str(e)
    rec = kbuild.read_record(root2)
    assert "lift" in rec["steps"] and "compile" not in rec["steps"] and not rec.get("done")
    # (s321 zipfix) a run that failed leaves no BUILD_ID (an old one is cleared when the run starts): the launcher refuses
    with open(os.path.join(root2, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump({"release": brand.APP_ID, "version": "0.1.0-alpha", "commit": "0123456789abcdef"}, f)
    fakes.write(os.path.join(root2, "sora-data", "BUILD_ID"), b"0123456789abcdef\r\n")
    try:
        kbuild.run_all(ctx_for(root2, totk, kairi, fakes.FakeRunner(fail="compile")))
        raise AssertionError("must fail")
    except kbuild.InstallError:
        pass
    assert not os.path.exists(os.path.join(root2, "sora-data", "BUILD_ID")), "a failed run must clear the build id"
    # a release with a file missing
    root3 = fakes.make_release(base, name="R4")
    os.remove(os.path.join(root3, "kit", "runtime", "libtotkrt-v2.a"))
    try:
        kbuild.run_all(ctx_for(root3, totk, kairi, fakes.FakeRunner()))
        raise AssertionError("must fail")
    except kbuild.InstallError as e:
        assert "incomplete" in str(e) and "libtotkrt-v2.a" in str(e)
    # Stop: the next step does not start
    ev = threading.Event()
    root4 = fakes.make_release(base, name="R5")

    class StopAfterLift(fakes.FakeRunner):
        def __call__(self, ctx, step, script, args, parse=None, python=None):
            r = super().__call__(ctx, step, script, args, parse, python)
            if step == "lift":
                ev.set()
            return r
    sr = StopAfterLift()
    try:
        kbuild.run_all(ctx_for(root4, totk, kairi, sr, cancel=ev))
        raise AssertionError("must stop")
    except kbuild.Cancelled:
        pass
    assert [c[0] for c in sr.calls] == ["sora", "lift"]
    # (s320 kh2bake) a failed bake: its own words (kh2pick: a modded KH2) + the log path, nothing else runs
    root5 = fakes.make_release(base, name="R6")
    fr = fakes.FakeRunner(fail="sora")
    try:
        kbuild.run_all(ctx_for(root5, totk, kairi, fr))
        raise AssertionError("must fail")
    except kbuild.InstallError as e:
        assert "Baking Sora's files" in str(e) and "your KH2 files differ" in str(e) and "sora.log" in str(e), str(e)
    assert [c[0] for c in fr.calls] == ["sora"]
    # a baked file that is not the release's pin: deleted (the next Install bakes it again), then "still" when it repeats
    root6 = fakes.make_release(base, name="R6b")
    for i in range(2):
        try:
            kbuild.run_all(ctx_for(root6, totk, kairi, fakes.FakeRunner(bad=("fx/fx.bin",))))
            raise AssertionError("must fail")
        except kbuild.InstallError as e:
            assert "fx/fx.bin" in str(e) and ("still did not" in str(e)) == (i == 1), str(e)
        assert not os.path.exists(os.path.join(root6, "sora-data", "fx", "fx.bin")), "the wrong file is deleted"
    kbuild.run_all(ctx_for(root6, totk, kairi, fakes.FakeRunner()))
    assert "bake_bad" not in kbuild.read_record(root6)
    # a bake whose model + pose do not fit together: refused by the game's own load check
    root7 = fakes.make_release(base, name="R6c")

    class BadPose(fakes.FakeRunner):
        def __call__(self, ctx, step, script, args, parse=None, python=None):
            r = super().__call__(ctx, step, script, args, parse, python)
            if step == "sora":
                fakes.make_bakes(os.path.join(root7, "sora-data"), pose_bones=9)
            return r
    try:
        kbuild.run_all(ctx_for(root7, totk, kairi, BadPose()))
        raise AssertionError("must fail")
    except kbuild.InstallError as e:
        assert "bone count" in str(e)
    # no KINGDOM HEARTS folder / not one: refused before anything runs
    for k, want in (("", "Choose your KINGDOM HEARTS"), (totk, "not the KINGDOM HEARTS")):
        try:
            kbuild.run_all(ctx_for(fakes.make_release(base, name="R8" + str(len(k))), totk, k, fakes.FakeRunner()))
            raise AssertionError("must fail")
        except kbuild.InstallError as e:
            assert want in str(e), str(e)
    # a release without the bake kit is incomplete
    root9 = fakes.make_release(base, name="R9")
    os.remove(os.path.join(root9, "kit", "kh2", "python", "python.exe"))
    try:
        kbuild.run_all(ctx_for(root9, totk, kairi, fakes.FakeRunner()))
        raise AssertionError("must fail")
    except kbuild.InstallError as e:
        assert "incomplete" in str(e) and "python.exe" in str(e)


def test_dev_copy(base):
    """--sora <folder> (dev shortcut only): Sora's files are copied from it, no KH2 folder, no bake"""
    totk = fakes.make_totk(base, name="T4", extra=False)
    kairi = fakes.make_kairi(base, name="KairiDev")
    root = fakes.make_release(base, name="R10")
    before = fakes.digest(kairi)
    run = fakes.FakeRunner()
    rec = kbuild.run_all(ctx_for(root, totk, "", run, sora=kairi))
    assert [c[0] for c in run.calls][:2] == ["lift", "compile"] and rec["steps"]["sora"]["mode"] == "copy"
    assert os.path.isfile(os.path.join(root, "sora-data", "fx", "fx.bin")) and fakes.digest(kairi) == before
    # (s320 fixrev, review #19) the folders the launcher sets as folders are copied whole (the Drive opens more than one file)
    kd = fakes.make_kairi(base, name="KairiDir")
    for rel in ("forms/valor_model.bin", "forms/wisdom_model.bin", "forms/sub/x.bin", "params/sstm.json", "params/fmlv.json"):
        fakes.write(os.path.join(kd, "data", *rel.split("/")), b"SKRG" + b"\0" * 60 if rel.endswith(".bin") else b"{}")
    root2 = fakes.make_release(base, name="R10b")
    kbuild.run_all(ctx_for(root2, totk, "", fakes.FakeRunner(), sora=kd))
    for rel in ("forms/wisdom_model.bin", "forms/sub/x.bin", "params/fmlv.json", "params/sstm.json"):
        assert os.path.isfile(os.path.join(root2, "sora-data", *rel.split("/"))), rel
    bad = fakes.make_kairi(base, name="KairiBad")
    fakes.make_bakes(os.path.join(bad, "data"), pose_bones=9)
    try:
        kbuild.run_all(ctx_for(fakes.make_release(base, name="R11"), totk, "", fakes.FakeRunner(), sora=bad))
        raise AssertionError("must fail")
    except kbuild.InstallError as e:
        assert "bone count" in str(e)


def test_guard(base):
    totk = fakes.make_totk(base, name="T3", extra=False)
    root = fakes.make_release(base, name="R7")
    g = kbuild.Guard(root, [totk])
    g.check(os.path.join(root, "a", "b"))
    for bad in (os.path.join(totk, "totk.exe"), os.path.join(base, "elsewhere"), os.path.join(root, "..", "x"), totk):
        try:
            g.check(bad)
            raise AssertionError("guard let through " + bad)
        except kbuild.GuardError:
            pass
    # a release unpacked INSIDE the TotK install: refused before anything is written
    inner = fakes.make_release(totk, name="TearsInside")
    kairi = fakes.make_kh2(base, name="KH2c")
    before = fakes.digest(totk)
    try:
        kbuild.run_all(ctx_for(inner, totk, kairi, fakes.FakeRunner()))
        raise AssertionError("must refuse")
    except kbuild.InstallError as e:
        assert "own folder" in str(e)
    assert fakes.digest(totk) == before


def test_need_update(base):
    """(s320 fixrev, review #14) the space an update over an older install needs: only the missing pins' share of the bake"""
    totk = fakes.make_totk(base, name="T4")
    kairi = fakes.make_kh2(base, name="KH2u")
    root = fakes.make_release(base, name="R8")
    c = ctx_for(root, totk, kairi, fakes.FakeRunner())
    first = kbuild.NEED_GB + kbuild.NEED_GB_BAKE
    assert kbuild.need_gb(c) == first, kbuild.need_gb(c)                      # a first install: the whole bake
    pins = kbuild.expected(c)
    total = sum(m["size"] for m in pins.values())
    d = os.path.join(root, brand.SORA_DATA)
    big = max(pins, key=lambda r: pins[r]["size"])
    for rel in pins:                                                          # an older install: everything but the biggest pin
        if rel != big:
            fakes.write(os.path.join(d, *rel.split("/")))
    assert kbuild.need_gb(c) == first, "sora-data without the kept work folder: the whole bake"
    os.makedirs(os.path.join(root, brand.BUILD_CACHE, "kh2bake", "work"))
    assert kbuild.need_gb(c) == first, "(s335 hotfix) a kept work folder with no release tag bakes every step again"
    fakes.write(os.path.join(root, brand.BUILD_CACHE, "kh2bake", "work", "made-for.txt"), kbuild.made_for_tag(c) + "\n")
    share = round(max(1.0, kbuild.NEED_GB_BAKE * pins[big]["size"] / total), 1)
    assert kbuild.need_gb(c) == kbuild.NEED_GB + share < first, (kbuild.need_gb(c), share)
    # the bake2 case (s320 review #14): an older zip's install has 18 of 194 pins (3.20 GB, the new 176 = ~0.87 GB missing)
    fake = {"old%d" % i: {"size": 2330 * 2**20 // 18} for i in range(18)}
    fake.update({"new%d" % i: {"size": 890 * 2**20 // 176} for i in range(176)})
    old_exp = kbuild.expected
    kbuild.expected = lambda _c: fake
    try:
        for rel in list(pins):
            p = os.path.join(d, *rel.split("/"))
            if os.path.isfile(p):
                os.remove(p)
        for i in range(18):
            fakes.write(os.path.join(d, "old%d" % i))
        g = kbuild.need_gb(c)
        assert 8.5 < g < 10.0 and g < first - 6, g                            # 6.5 + ~2.9, not 17.0
        for i in range(18):
            os.remove(os.path.join(d, "old%d" % i))
        assert kbuild.need_gb(c) == first, "a work folder but nothing baked (a bake stopped early): the whole bake"
    finally:
        kbuild.expected = old_exp
    os.makedirs(os.path.join(root, brand.BUILD_CACHE, "gen"))
    assert kbuild.need_gb(c) == first - 1.0, "lifted already: 1 GB less, as before"


def main():
    with fakes.scratch("build") as base:
        test_full(base)
        test_v2_and_failures(base)
        test_dev_copy(base)
        test_guard(base)
        test_need_update(base)
    print("test_build: ok")


if __name__ == "__main__":
    main()
