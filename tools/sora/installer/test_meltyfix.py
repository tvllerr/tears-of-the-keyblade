"""(s336 melty) Melty's review of Tears of the Keyblade, points 3, 4 and 6 (fake folders only, no build, no game):
  3. tools/romfs_index.write compares the PARSED romfs_sha256 + romfs_size of index.json with the pinned RomFS (the "romfs" entry
     of tools/data/expected-v1.4.3.json, which build_game.py passes) and writes nothing on a mismatch;
  4. an inherited SCCACHE (+ CCC_OVERRIDE_OPTIONS, COMPILER_PATH) never reaches the installer's tools (kbuild.tool_env / run_tool),
     and build_game.py's cc line uses SCCACHE only with its dev switch --compiler-cache;
  6. docs/pr-review-kit/README.md has no line addressed to a reviewer's coding agent.
    python tools/sora/installer/test_meltyfix.py"""
import json
import os
import re
import sys
import threading
import types

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
TOOLS = os.path.join(REPO, "tools")
sys.path.insert(0, HERE)
import fakes  # noqa: E402
import kbuild  # noqa: E402

sys.path.insert(0, TOOLS)
import romfs_index  # noqa: E402
from pathlib import Path  # noqa: E402

PIN = json.load(open(os.path.join(TOOLS, "data", "expected-v1.4.3.json"), encoding="utf-8"))["romfs"]


def exits(fn, words):
    try:
        fn()
    except SystemExit as e:
        assert words in str(e), (words, str(e))
        return
    raise AssertionError("did not stop: " + words)


def fake_romfs(d, sha, size=16, status="pass"):
    fakes.write(os.path.join(d, "romfs.bin"), b"\0" * size)
    fakes.write(os.path.join(d, "index.json"), json.dumps({"status": status, "romfs_size": size, "romfs_sha256": sha,
                                                           "files": [{"path": "a/b.txt", "offset": 0, "size": 4}]}))
    return Path(d)


def test_romfs_pin(base):
    pin = {"size": 16, "sha256": PIN["sha256"]}
    good = fake_romfs(os.path.join(base, "good"), PIN["sha256"].upper())
    out = Path(base) / "out"
    count, size, _ = romfs_index.write(good, out, pin)
    assert count == 1 and (out / "romfs-index.bin").is_file()
    assert ('ROMFS_IMAGE_SHA256 "%s"' % PIN["sha256"]) in (out / "romfs_config.h").read_text()
    for name, sha, psize, words in (("sha", "1" * 64, 16, "romfs_sha256 is 1111"), ("size", PIN["sha256"], 17, "romfs_size is 16"),
                                    ("none", "", 16, "romfs_sha256 is missing")):
        o = Path(base) / ("out_" + name)
        exits(lambda: romfs_index.write(fake_romfs(os.path.join(base, name), sha), o, dict(pin, size=psize)), words)
        assert not o.exists(), "nothing is written on a mismatch"
    assert romfs_index.pin_problem({"romfs_sha256": "x"}, {}) == "the pinned RomFS has no sha256"
    # without a pin: the old behaviour (status + size of romfs.bin only)
    romfs_index.write(fake_romfs(os.path.join(base, "nopin"), "2" * 64), Path(base) / "out_nopin")
    # the real pin = the one the Melty bridge checks; build_game passes the expected file's "romfs" entry to write
    sys.path.insert(0, os.path.join(REPO, "tools", "sora", "melty"))
    try:
        import build as melty_build
        assert PIN == {"size": melty_build.TOTK_ROMFS_SIZE, "sha256": melty_build.TOTK_ROMFS_SHA}
    except ImportError:
        pass            # a public export has no tools/sora/melty
    finally:
        sys.path.pop(0)
    bg = open(os.path.join(TOOLS, "build_game.py"), encoding="utf-8").read()
    assert "romfs_pin = expected_json.get('romfs')" in bg and "romfs_index.write(paths['romfs'], out, romfs_pin)" in bg
    assert "read(4096)" not in open(os.path.join(TOOLS, "romfs_index.py"), encoding="utf-8").read()
    print("OK   romfs_index: the parsed digest + size must be the pinned RomFS (nothing written otherwise); build_game passes the pin")


def test_compiler_env(base):
    env = {"SCCACHE": "C:/evil/sccache.exe", "sccache": "x", "CCC_OVERRIDE_OPTIONS": "+-O0", "Compiler_Path": "C:/evil",
           "PATH": "C:/Windows", "CCACHE_DIR": "keep", "TOTK_LIFT_JOBS": "4"}
    assert kbuild.BUILD_ENV_DROP == ("SCCACHE", "CCC_OVERRIDE_OPTIONS", "COMPILER_PATH")
    assert kbuild.tool_env(env) == {"PATH": "C:/Windows", "CCACHE_DIR": "keep", "TOTK_LIFT_JOBS": "4"}
    # run_tool for real (both of its ways: the TotK build kit's python, and the bake kit's -E -P python): the child sees none of them
    probe = fakes.write(os.path.join(base, "probe.py"), "import os, sys\nprint('ENV ' + ' '.join(sorted(k.upper() for k in os.environ)))\n")
    root = os.path.join(base, "root")
    os.makedirs(root)
    ctx = types.SimpleNamespace(root=root, guard=kbuild.Guard(root), totk={"python": sys.executable}, proc=None, cancel=threading.Event(),
                                log=lambda s: None, check_cancel=lambda: None)
    saved = {k: os.environ.get(k) for k in ("SCCACHE", "CCC_OVERRIDE_OPTIONS", "COMPILER_PATH")}
    os.environ.update(SCCACHE="C:/evil/sccache.exe", CCC_OVERRIDE_OPTIONS="+-O0", COMPILER_PATH="C:/evil")
    try:
        for step, py in (("probe", None), ("probe_kit", sys.executable)):
            lines = []
            assert kbuild.run_tool(ctx, step, probe, [], lines.append, python=py) == 0
            seen = next(l for l in lines if l.startswith("ENV ")).split()
            assert not set(seen) & set(kbuild.BUILD_ENV_DROP) and "PATH" in seen, (step, seen)
    finally:
        for k, v in saved.items():
            if v is None:
                os.environ.pop(k, None)
            else:
                os.environ[k] = v
    # build_game.py: SCCACHE only behind --compiler-cache (dev builds: build_dev.sh passes it when it sets SCCACHE)
    bg = open(os.path.join(TOOLS, "build_game.py"), encoding="utf-8").read()
    assert "if COMPILER_CACHE and os.environ.get('SCCACHE')" in bg and "'--compiler-cache'" in bg and "COMPILER_CACHE = False" in bg
    assert len(re.findall(r"os\.environ\[.SCCACHE.\]|os\.environ\.get\(.SCCACHE.\)", bg)) == 2, "SCCACHE is read in cc_line only"
    dev = open(os.path.join(TOOLS, "sora", "build_dev.sh"), encoding="utf-8").read()
    assert "${SCCACHE:+--compiler-cache}" in dev
    kb = open(os.path.join(HERE, "kbuild.py"), encoding="utf-8").read()
    assert "--compiler-cache" not in kb.split("BUILD_ENV_DROP = ")[1], "the installer's build never passes the dev switch"
    doc = open(os.path.join(REPO, "docs", "building.md"), encoding="utf-8").read()
    assert "--compiler-cache" in doc and "is ignored" in doc
    print("OK   compiler wrapper: SCCACHE / CCC_OVERRIDE_OPTIONS / COMPILER_PATH never reach the install's tools; "
          "build_game uses SCCACHE only with --compiler-cache")


def test_cc_line():
    """build_game.cc_line itself, when build_game imports on this host (it needs only the repo's tools/)"""
    try:
        import build_game
    except Exception as e:      # noqa: BLE001  (an import that needs a build environment: the source checks above stand)
        print("SKIP cc_line import (%s)" % e)
        return
    old = os.environ.get("SCCACHE")
    os.environ["SCCACHE"] = "C:/evil/sccache.exe"
    try:
        build_game.COMPILER_CACHE = False
        assert "sccache" not in build_game.cc_line().lower(), build_game.cc_line()
        build_game.COMPILER_CACHE = True
        assert "sccache" in build_game.cc_line().lower(), build_game.cc_line()
    finally:
        build_game.COMPILER_CACHE = False
        if old is None:
            os.environ.pop("SCCACHE", None)
        else:
            os.environ["SCCACHE"] = old
    print("OK   build_game.cc_line: SCCACHE ignored without --compiler-cache, used with it")


def test_review_note():
    p = os.path.join(REPO, "docs", "pr-review-kit", "README.md")
    text = open(p, encoding="utf-8").read().lower()
    for words in ("coding agent", "give it this folder", "before the first review"):
        assert words not in text, words
    assert "| [05-checklist.md](05-checklist.md) |" in open(p, encoding="utf-8").read(), "the rest of the README stays"
    print("OK   docs/pr-review-kit/README.md: no line addressed to a reviewer's coding agent")


def main():
    with fakes.scratch("meltyfix") as d:
        test_romfs_pin(os.path.join(d, "r"))
        test_compiler_env(os.path.join(d, "e"))
    test_cc_line()
    test_review_note()
    print("test_meltyfix: ok")


if __name__ == "__main__":
    main()
