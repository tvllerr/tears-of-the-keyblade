"""(s341 tmeltynet, port of Legend of Kairi's test_meltycheck.py) Melty's connector stays out of everything public:
  1. the PUBLIC SOURCE: `git archive HEAD` of this tree (what tools/main/melty_release_tears.sh exports) has nothing of Melty's
     (meltycheck.scan), while the tree itself does hold the connector (third_party/legend-of-kairi/runtime/melty: the check is not
     empty) and the Melty bridge; mkzip.tree_blobs (the Melty zip's exact-source compare) leaves both export-ignore'd folders out;
  2. which DLL may carry the connector (mkzip.kind_mismatch): only the Melty multiplayer one, and that one must;
  3. meltycheck itself: folders, file names, licence lines, the connector's code words + DLL strings; this file and meltycheck.py
     never match (the words are put together at run time).
No game, no network, no socket. Scratch = TOK_TEST_TMP.        python tools/sora/installer/test_meltycheck.py"""
import io
import os
import shutil
import subprocess
import sys
import tarfile
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import meltycheck  # noqa: E402
import mkzip  # noqa: E402

REPO = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
CONN = "third_party/legend-of-kairi/runtime/melty"
_M = "Mel" + "ty"
V = "0.1.5-alpha"


def git(*a):
    return subprocess.run(["git", "-C", REPO] + list(a), capture_output=True, check=True).stdout


def test_public_source(tmp):
    files = git("ls-tree", "-r", "--name-only", "HEAD").decode("utf-8", "replace").splitlines()
    conn = [f for f in files if f.startswith(CONN + "/")]
    assert len(conn) >= 9 and CONN + "/melty_net.h" in conn, "the dev tree holds the connector at HEAD (%d files)" % len(conn)
    assert meltycheck.scan(os.path.join(REPO, *CONN.split("/"))), "meltycheck finds the connector in the dev tree"
    out = os.path.join(tmp, "export")
    with tarfile.open(fileobj=io.BytesIO(git("archive", "HEAD"))) as t:
        names = t.getnames()
        t.extractall(out, filter="data")
    assert not [n for n in names if n.startswith(CONN) or n.startswith("tools/sora/melty")], "export-ignore'd folders are not exported"
    assert any(n == "third_party/legend-of-kairi/runtime/sora_net.h" for n in names), "the MIT net core IS exported (rebuildable)"
    bad = meltycheck.scan(out)
    assert not bad, "the public source export has Melty's content:\n  " + "\n  ".join(bad[:20])
    blobs = mkzip.tree_blobs(REPO, "HEAD")
    assert not [p for p in blobs if p.startswith(CONN) or p.startswith("tools/sora/melty/")], "tree_blobs skips both folders"
    assert "third_party/legend-of-kairi/runtime/sora_net.h" in blobs
    print("OK   public source: git archive HEAD (%d entries) has nothing of Melty's; the tree has %d connector files" % (len(names), len(conn)))


def test_dll_kinds(tmp):
    dll = os.path.join(tmp, "sora_mod.dll")
    with open(dll, "wb") as f:
        f.write(b"MZ fake")
    udp, none = (lambda p: "udp"), (lambda p: "none")
    conn, plain = (lambda p: ["N5" + _M.lower() + "3net"]), (lambda p: [])
    km = mkzip.kind_mismatch
    assert km(True, dll, V, kind=udp, connector=plain) == [], "GitHub multiplayer: the UDP driver, no connector"
    assert "has " + _M + "'s connector" in km(True, dll, V, kind=udp, connector=conn)[0], "GitHub multiplayer with the connector: refused"
    assert "has " + _M + "'s connector" in km(False, dll, V, kind=none, connector=conn)[0], "GitHub single player with it: refused"
    assert km(True, dll, V, kind=udp, connector=conn, melty=True) == [], "Melty multiplayer: the connector"
    assert "has no " + _M + " connector" in km(True, dll, V, kind=udp, connector=plain, melty=True)[0], "Melty multiplayer without: refused"
    assert "has " + _M + "'s connector" in km(False, dll, V, kind=none, connector=conn, melty=True)[0], "Melty single player with it: refused"
    assert km(False, dll, V, kind=none, connector=plain, melty=True) == [], "Melty single player: none"
    assert "a multiplayer DLL" in km(False, dll, V, kind=udp, connector=plain)[0], "the UDP kind check runs first, as before"
    # the real marker read on fake DLL bytes
    with open(dll, "wb") as f:
        f.write(b"MZ\0" + b"N5" + _M.lower().encode() + b"3net" + b"\0x\0" + b"ws." + b".net." + _M.lower().encode() + b".gg/\0")
    assert meltycheck.dll_markers(dll) == ["N5" + _M.lower() + "3net", ".net." + _M.lower() + ".gg/"]
    with open(dll, "wb") as f:
        f.write(b"MZ\0 WS2_32.dll KairiRoom Noise_IXpsk2 TOTK_SORA_NET \0")
    assert meltycheck.dll_markers(dll) == [], "the GitHub multiplayer DLL's own strings are not Melty's"
    print("OK   DLL kinds: the connector only in the Melty multiplayer DLL (mkzip.kind_mismatch, meltycheck.dll_markers)")


def test_scan(tmp):
    root = os.path.join(tmp, "zip")
    os.makedirs(os.path.join(root, "tools", "installer"))
    with open(os.path.join(root, "tools", "installer", "kgame.py"), "w") as f:
        f.write("# the " + _M + " build has no Update .bat\n")
    assert meltycheck.scan(root) == [], "the word alone is not Melty's content"
    os.makedirs(os.path.join(root, "x", "runtime", "melty"))
    with open(os.path.join(root, "notes.txt"), "w") as f:
        f.write("licensed for " + _M + " mashups\n")
    with open(os.path.join(root, "melty_net.h"), "w") as f:
        f.write("x")
    with open(os.path.join(root, "bin.dll"), "wb") as f:
        f.write(b"\0SAVAGEWIND_SORA_" + _M.upper().encode() + b"_DIRECT\0")
    bad = meltycheck.scan(root)
    assert any("x/runtime/melty/" in b for b in bad) and any("melty_net.h" in b for b in bad), bad
    assert any("notes.txt" in b for b in bad) and any("bin.dll" in b for b in bad), bad
    for own in (os.path.abspath(__file__), os.path.join(HERE, "meltycheck.py")):
        assert meltycheck.scan(own) == [], "%s never matches itself" % os.path.basename(own)
    print("OK   meltycheck: folders, names, licence lines, code words, DLL strings; never its own files")


def main():
    base = os.environ.get("TOK_TEST_TMP") or tempfile.gettempdir()
    tmp = tempfile.mkdtemp(prefix="tok_meltycheck_", dir=base)
    try:
        test_public_source(tmp)
        test_dll_kinds(tmp)
        test_scan(tmp)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print("test_meltycheck: all passed")


if __name__ == "__main__":
    main()
