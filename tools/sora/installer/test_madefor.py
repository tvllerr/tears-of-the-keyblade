"""(s335 hotfix 0.1.3-alpha.1) The bake's "made for" guard: an update keeps build-cache/kh2bake/work, so a full bake whose work
folder was made for another release drops sorabuild's step markers (kh2bake.made_for_guard), and the disk check counts the
whole bake (kbuild.made_for_stale / bake_need_gb / need_gb). Duet J1 + J11: 0.1.2-alpha.2 -> 0.1.3-alpha kept the old cs_build
tools (kbcut_pics failed), camp_text and hud_text."""
import json
import os
import shutil
import subprocess
import sys
import tempfile
import types

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "kh2bake"))
import kh2bake  # noqa: E402
import kbuild  # noqa: E402
import brand  # noqa: E402
import setupguard  # noqa: E402  (sorabuild's copy: kh2bake put its folder on sys.path)

TAG = "0.1.3-alpha.1 abc123"


def work_with(marks, tag=None):
    base = tempfile.mkdtemp(prefix="tok_madefor_")
    work = os.path.join(base, "work")
    os.makedirs(os.path.join(work, "done"))
    for m in marks:
        open(os.path.join(work, "done", m), "w").write("1\n")
    if tag is not None:
        open(os.path.join(work, kh2bake.MADE_FOR), "w").write(tag + "\n")
    return base, work


def marks(work):
    return sorted(os.listdir(os.path.join(work, "done")))


def tagof(work):
    try:
        return open(os.path.join(work, kh2bake.MADE_FOR)).read().strip()
    except OSError:
        return None


def check(cond, what):
    if not cond:
        raise SystemExit("test_madefor: FAIL " + what)
    print("  ok", what)


def main():
    steps = ["cs_build", "camp_text", "hud_text", "_kh2pick", "_kh2pick_tears"]
    # 1 no tag file: markers dropped (pick markers kept), tag written
    b, w = work_with(steps)
    r = kh2bake.made_for_guard({"work": w, "made_for": TAG}, full=True)
    check(r == "wiped" and marks(w) == ["_kh2pick", "_kh2pick_tears"] and tagof(w) == TAG, "1 no tag -> markers dropped, tag written")
    shutil.rmtree(b)
    # 2 same tag: nothing touched
    b, w = work_with(steps, TAG)
    r = kh2bake.made_for_guard({"work": w, "made_for": TAG}, full=True)
    check(r == "same" and marks(w) == sorted(steps), "2 same tag -> markers kept")
    shutil.rmtree(b)
    # 3 other tag: dropped, new tag
    b, w = work_with(steps, "0.1.3-alpha 704dd88f")
    r = kh2bake.made_for_guard({"work": w, "made_for": TAG}, full=True)
    check(r == "wiped" and "cs_build" not in marks(w) and tagof(w) == TAG, "3 other tag -> markers dropped, new tag")
    shutil.rmtree(b)
    # 4 wipe stopped half way (tag gone, some markers left): the next run finishes it
    b, w = work_with(["hud_text", "_kh2pick"])
    r = kh2bake.made_for_guard({"work": w, "made_for": TAG}, full=True)
    check(r == "wiped" and marks(w) == ["_kh2pick"] and tagof(w) == TAG, "4 half-done wipe -> finished")
    # ... and a run stopped after the wipe carries on (tag already written: markers made since stay)
    open(os.path.join(w, "done", "cs_build"), "w").write("1\n")
    r = kh2bake.made_for_guard({"work": w, "made_for": TAG}, full=True)
    check(r == "same" and "cs_build" in marks(w), "4b re-run after the wipe keeps the new markers")
    shutil.rmtree(b)
    # 5 named steps / --list / selftest (full=False): nothing touched
    b, w = work_with(steps)
    r = kh2bake.made_for_guard({"work": w, "made_for": TAG}, full=False)
    check(r == "skip" and marks(w) == sorted(steps) and tagof(w) is None, "5 not a full bake -> nothing touched")
    # 6 no tag in the config (developer run): nothing touched
    r = kh2bake.made_for_guard({"work": w}, full=True)
    check(r == "skip" and marks(w) == sorted(steps) and tagof(w) is None, "6 no tag -> nothing touched")
    shutil.rmtree(b)
    # 7 pick markers: kept (each stores its list hash and re-picks by itself)
    check(kh2bake.KEEP_MARKS == ("_kh2pick", "_kh2pick_tears"), "7 only the two pick markers are kept")
    # 8 disk need: the whole bake when the tag is missing / other, the old share when it matches
    root = tempfile.mkdtemp(prefix="tok_madefor_root_")
    work = os.path.join(root, brand.BUILD_CACHE, "kh2bake", "work")
    os.makedirs(work)
    d = os.path.join(root, brand.SORA_DATA, "hud")
    os.makedirs(d)
    open(os.path.join(d, "a.bin"), "wb").write(b"x")
    ctx = types.SimpleNamespace(root=root, manifest={"version": "0.1.3-alpha.1", "commit": "abc123"}, sora_path="")
    old_expected = kbuild.expected
    kbuild.expected = lambda c: {"hud/a.bin": {"size": 100}, "hud/b.bin": {"size": 100}}
    try:
        check(kbuild.made_for_tag(ctx) == TAG, "9 tag from the manifest = '<version> <commit>'")
        check(kbuild.made_for_tag(types.SimpleNamespace(manifest={})) == "", "9b no manifest version -> no tag")
        check(kbuild.made_for_stale(ctx) and kbuild.bake_need_gb(ctx) == kbuild.NEED_GB_BAKE, "8 no tag file -> whole bake room")
        open(os.path.join(work, "made-for.txt"), "w").write("0.1.3-alpha old\n")
        check(kbuild.bake_need_gb(ctx) == kbuild.NEED_GB_BAKE, "8b other tag -> whole bake room")
        open(os.path.join(work, "made-for.txt"), "w").write(TAG + "\n")
        n = kbuild.bake_need_gb(ctx)
        check(not kbuild.made_for_stale(ctx) and n == round(max(1.0, kbuild.NEED_GB_BAKE * 0.5), 1), "8c same tag -> the old share (%s GB)" % n)
    finally:
        kbuild.expected = old_expected
        shutil.rmtree(root)
    test_lock_first()
    test_cannot_reset()
    print("test_madefor: ok")


class _Stop(Exception):
    pass


def _cfg_file(base, work, tag):
    cfgp = os.path.join(base, "config.json")
    cfg = {"work": work, "out": os.path.join(base, "out")}
    if tag:
        cfg["made_for"] = tag
    with open(cfgp, "w", encoding="utf-8") as f:
        json.dump(cfg, f)
    return cfgp


def _run_main(cfgp, sb_main):
    """kh2bake.main on a made-up config with sorabuild.main replaced by sb_main (no real step runs); -> the SystemExit text
    or "" (sb_main raising _Stop = it was reached)"""
    sbmod = kh2bake.sorabuild
    keep = (sbmod.main, sbmod.load_steps, sbmod.hold_run_lock, sys.argv)
    sbmod.main = sb_main
    try:
        kh2bake.main(["--config", cfgp])
    except _Stop:
        return ""
    except SystemExit as e:
        return str(e.code)
    finally:
        sbmod.main, sbmod.load_steps, sys.argv = keep[0], keep[1], keep[3]
        if sbmod.hold_run_lock is not keep[2]:
            sbmod.hold_run_lock = keep[2]
            raise SystemExit("test_madefor: FAIL kh2bake.main left sorabuild.hold_run_lock replaced")
    return "returned"


def _free(lockp):
    """True when another handle can take the lock now (then it is dropped again)"""
    fd = setupguard.take_lock(lockp, tries=1)
    if fd is None:
        return False
    setupguard.release_lock(fd)
    return True


def _drop_run_lock():
    sbmod = kh2bake.sorabuild
    if getattr(sbmod, "_RUN_LOCK", None) not in (None, setupguard.NO_LOCK):
        setupguard.release_lock(sbmod._RUN_LOCK)
    sbmod._RUN_LOCK = None


def test_lock_first():
    """(s336, Duet D3 item 3 / case H) a full bake with a tag takes sorabuild's run lock BEFORE the wipe, and sorabuild.main
    does not take it a second time; without a tag nothing changes (sorabuild.main takes it itself, as before)"""
    steps = ["cs_build", "camp_text", "hud_text", "_kh2pick"]
    sbmod = kh2bake.sorabuild
    # H1: another setup holds the folder's lock -> refused before anything is dropped
    b, w = work_with(steps, "0.1.3-alpha 704dd88f")
    lockp = os.path.join(w, setupguard.SORABUILD_LOCK)
    other = setupguard.take_lock(lockp)
    check(other not in (None, setupguard.NO_LOCK), "H0 a test lock can be taken on this drive")
    reached = []
    msg = _run_main(_cfg_file(b, w, TAG), lambda: reached.append(1))
    check("[sorabuild] refused" in msg and not reached, "H1 a second setup on a held folder is refused (%s)" % msg[:40])
    check(marks(w) == sorted(steps) and tagof(w) == "0.1.3-alpha 704dd88f", "H1b refused before the wipe: markers + tag untouched")
    setupguard.release_lock(other)
    _drop_run_lock()
    # H2: free folder -> the lock is held when sorabuild.main runs, its own hold_run_lock call is a no-op, the wipe happened
    seen = {}

    def sb_main():
        seen["held"] = not _free(lockp)
        sbmod.hold_run_lock(w)                    # what the real sorabuild.main does first: must not refuse / wait
        seen["second"] = True
        seen["marks"] = marks(w)
        raise _Stop()
    msg = _run_main(_cfg_file(b, w, TAG), sb_main)
    check(msg == "" and seen.get("held") and seen.get("second"), "H2 lock held before sorabuild.main, its 2nd take is a no-op")
    check(seen.get("marks") == ["_kh2pick"] and tagof(w) == TAG, "H2b markers dropped + tag written before sorabuild.main")
    check(sbmod.hold_run_lock.__name__ == "hold_run_lock", "H2c sorabuild.hold_run_lock put back after sorabuild.main")
    _drop_run_lock()
    check(_free(lockp), "H2d lock free again after the run (test cleanup)")
    # H3: no tag (developer run) -> exactly the old order: no lock before sorabuild.main, sorabuild's own hold_run_lock
    seen.clear()

    def sb_main3():
        seen["free"] = _free(lockp)
        seen["orig"] = sbmod.hold_run_lock.__name__ == "hold_run_lock"
        raise _Stop()
    msg = _run_main(_cfg_file(b, w, ""), sb_main3)
    check(msg == "" and seen.get("free") and seen.get("orig"), "H3 no tag -> lock not taken early, sorabuild's own lock call")
    _drop_run_lock()
    shutil.rmtree(b)


def test_cannot_reset():
    """(s336, Duet D3 item 9) a marker that cannot be deleted, or a tag that cannot be written: ONE plain line (SystemExit,
    no traceback), the old tag is already out, the next run wipes again"""
    steps = ["cs_build", "camp_text", "hud_text", "_kh2pick"]
    real_remove, real_replace = os.remove, os.replace
    # R1: a marker cannot be removed (os.remove fails on it)
    b, w = work_with(steps, "0.1.3-alpha 704dd88f")

    def bad_remove(p, *a, **k):
        if os.path.basename(p) == "hud_text":
            raise PermissionError(13, "Access is denied", p)
        return real_remove(p, *a, **k)
    os.remove = bad_remove
    try:
        kh2bake.made_for_guard({"work": w, "made_for": TAG}, full=True)
        msg = "no SystemExit"
    except SystemExit as e:
        msg = str(e.code)
    finally:
        os.remove = real_remove
    check(msg.startswith("[kh2bake] refused: could not reset") and "\n" not in msg and kbuild.BAKE_ERR.search(msg),
          "R1 marker held -> one plain 'refused' line the page shows")
    check(tagof(w) is None and "hud_text" in marks(w), "R1b old tag already out, the held marker still there")
    r = kh2bake.made_for_guard({"work": w, "made_for": TAG}, full=True)
    check(r == "wiped" and marks(w) == ["_kh2pick"] and tagof(w) == TAG, "R1c next run wipes again + writes the tag")
    # R2: the tag cannot be written (os.replace fails): no tag left -> the next run wipes again
    open(os.path.join(w, "done", "cs_build"), "w").write("1\n")
    os.replace = lambda *a, **k: (_ for _ in ()).throw(PermissionError(13, "Access is denied"))
    try:
        kh2bake.made_for_guard({"work": w, "made_for": "0.1.4-alpha def456"}, full=True)
        msg = "no SystemExit"
    except SystemExit as e:
        msg = str(e.code)
    finally:
        os.replace = real_replace
    check(msg.startswith("[kh2bake] refused: could not reset") and tagof(w) is None, "R2 tag write fails -> one line, no tag")
    r = kh2bake.made_for_guard({"work": w, "made_for": "0.1.4-alpha def456"}, full=True)
    check(r == "wiped" and tagof(w) == "0.1.4-alpha def456", "R2b next run wipes again")
    shutil.rmtree(b)
    # R3 (Windows, real): a marker another program keeps open, kh2bake.py run as the installer runs it -> exit 1, one line on
    # stderr, no traceback
    if sys.platform == "win32":
        b, w = work_with(steps, "0.1.3-alpha 704dd88f")
        held = open(os.path.join(w, "done", "camp_text"), "rb")     # Windows: no delete share -> os.remove fails
        try:
            r = subprocess.run([sys.executable, "-B", os.path.join(HERE, "..", "kh2bake", "kh2bake.py"), "--config",
                                _cfg_file(b, w, TAG)], capture_output=True, text=True, timeout=120)
        finally:
            held.close()
        lines = [x for x in (r.stdout + r.stderr).splitlines() if x.strip()]
        check(r.returncode == 1 and "Traceback" not in r.stderr and len(lines) == 1 and lines[0].startswith("[kh2bake] refused"),
              "R3 real held marker -> exit 1, one line (%s)" % (lines[-1][:60] if lines else "no output"))
        check(tagof(w) is None and "camp_text" in marks(w), "R3b tag out, the held marker still there")
        shutil.rmtree(b)
    else:
        print("  skip R3 (Windows only: a held file cannot be deleted there)")


if __name__ == "__main__":
    main()
