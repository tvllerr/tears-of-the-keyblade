"""Run every test_*.py of the Tears of the Keyblade installer, one process each (dev only, not in the release).
    python tools/sora/installer/run_tests.py [scratch folder]        (default scratch: TOK_TEST_TMP, else the system temp)
No test reads or writes a real game folder, the real Desktop or %LOCALAPPDATA%; nothing opens a network port except
127.0.0.1 (the installer's own page server)."""
import glob
import os
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))


def main():
    env = dict(os.environ)
    env.setdefault("TOK_KH2_DIR", "")       # (s320 kh2bake) never find the real KINGDOM HEARTS (kh2find.find_kh2) in a test
    if len(sys.argv) > 1:
        env["TOK_TEST_TMP"] = sys.argv[1]
    bad = []
    for t in sorted(glob.glob(os.path.join(HERE, "test_*.py"))):
        t0 = time.time()
        r = subprocess.run([sys.executable, "-B", t], env=env, capture_output=True, text=True, timeout=900)
        ok = r.returncode == 0
        print("%-24s %s  %.1f s" % (os.path.basename(t), "PASS" if ok else "FAIL", time.time() - t0), flush=True)
        if not ok:
            bad.append(t)
            print((r.stdout + r.stderr)[-3000:])
    print("%d of %d passed" % (len(glob.glob(os.path.join(HERE, "test_*.py"))) - len(bad), len(glob.glob(os.path.join(HERE, "test_*.py")))))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
