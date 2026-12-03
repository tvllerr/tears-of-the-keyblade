"""Tests for the one-installer-per-folder lock + the non-ASCII refusal (port of Legend of Kairi's test_lock.py).
python tools/sora/installer/test_lock.py"""
import json
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import brand  # noqa: E402
import fakes  # noqa: E402
import keyblade_setup as ks  # noqa: E402

CHILD = "import sys; sys.path.insert(0, %r); import keyblade_setup; print(keyblade_setup.acquire_lock(%r))"


def child(root):
    return subprocess.run([sys.executable, "-B", "-c", CHILD % (HERE, root)], capture_output=True, text=True).stdout.strip()


def main():
    with fakes.scratch("lock") as r:
        assert ks.acquire_lock(r), "first lock"
        assert child(r) == "False", "a second installer must be refused while the first lives"
        lp = os.path.join(r, ".installer-ui", "lock")
        ks.release_lock(lp)
        assert not os.path.exists(lp), "released"
        p = subprocess.Popen([sys.executable, "-c", "pass"])           # a pid that has exited
        p.wait()
        open(lp, "w").write(str(p.pid))
        assert child(r) == "True", "a stale lock must not block"
        q = subprocess.Popen([os.path.join(os.environ.get("SystemRoot", "C:/Windows"), "System32", "PING.EXE"), "-n", "20", "127.0.0.1"],
                             stdout=subprocess.DEVNULL)
        try:
            open(lp, "w").write(str(q.pid))
            assert child(r) == "True", "a live pid that is not a python must not block"
        finally:
            q.kill()
            q.wait()
        open(lp, "w").write("4")
        assert child(r) == "True", "a system process's pid must not block"
        q = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(60)"])
        try:
            open(lp, "w").write(str(q.pid))
            old = time.time() - 60
            os.utime(lp, (old, old))
            assert child(r) == "True", "a python born after the lock was written must not block"
            open(lp, "w").write(str(q.pid))
            assert child(r) == "False", "a live python born before the lock was written holds it"
            os.remove(lp)
        finally:
            q.kill()
            q.wait()
        open(lp, "w").write("garbage")
        assert child(r) == "True", "a garbage lock must not block"
    # (s319 rev2 N4) an update locks the folder it writes (--update <old install>), not the new release folder
    with fakes.scratch("lockupd") as b:
        rel, old = os.path.join(b, "new release"), os.path.join(b, "old install")
        os.makedirs(rel)
        os.makedirs(old)
        # (s320 rev3 N5) a folder that is not ours is refused BEFORE the lock: nothing is written into it
        shown = []
        ks.message_box = shown.append
        assert ks.main(["--root", rel, "--update", old]) == 1 and shown and "manifest.json" in shown[0], shown
        assert not os.path.exists(os.path.join(old, ".installer-ui")), "no lock folder in a folder that is not ours"
        fakes.write(os.path.join(old, "manifest.json"), json.dumps({"release": brand.APP_ID}))
        shown.clear()
        assert ks.main(["--root", rel, "--update", old]) == 1 and shown and brand.RECORD in shown[0], shown
        fakes.write(os.path.join(old, brand.RECORD), json.dumps({"release": brand.APP_ID}))
        fakes.write(os.path.join(old, "totk-install.json"), "{}")       # a TotK Recomp folder with a copied manifest + record
        shown.clear()
        assert ks.main(["--root", rel, "--update", old]) == 1 and shown and "TotK Recomp folder" in shown[0], shown
        assert not os.path.exists(os.path.join(old, ".installer-ui")), "no lock folder in TotK Recomp's folder"
        os.remove(os.path.join(old, "totk-install.json"))
        assert ks.update_folder_problem(old) == "", "manifest + record: ours"
        assert ks.acquire_lock(old), "lock the old install"
        r = subprocess.run([sys.executable, "-B", "-c", "import sys; sys.path.insert(0, %r); import keyblade_setup; "
                            "sys.exit(keyblade_setup.main(['--root', %r, '--update', %r, '--serve']))" % (HERE, rel, old)],
                           capture_output=True, text=True, timeout=60)
        assert r.returncode == 0 and "already running" in r.stdout, (r.returncode, r.stdout, r.stderr)
        assert not os.path.exists(os.path.join(rel, ".installer-ui", "lock")), "the release folder is not where the lock goes"
        ks.release_lock(os.path.join(old, ".installer-ui", "lock"))
        shown = []
        ks.message_box = shown.append
        gone = os.path.join(b, "no such install")
        assert ks.main(["--root", rel, "--update", gone]) == 1 and shown and "does not exist" in shown[0]
        assert not os.path.exists(gone), "a missing update folder is not made"
    shown = []
    ks.message_box = shown.append
    assert ks.main(["--root", "C:/Users/J\u00f6rg/Tears of the Keyblade"]) == 1 and shown and "plain letters" in shown[0]
    print("test_lock: ok")


if __name__ == "__main__":
    main()
