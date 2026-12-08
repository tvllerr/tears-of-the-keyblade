"""Tests for logo.py (s324 logo: the install's title-logo step) on a made-up romfs (romfs.bin + index.json, a zstd "Title"
archive, an empty ZsDic pack) and a fake logo tool (the runner writes a made-up texture). No game data, no KINGDOM HEARTS.
    python tools/sora/installer/test_logo.py"""
import hashlib
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import brand  # noqa: E402
import fakes  # noqa: E402
import kbuild  # noqa: E402
import logo  # noqa: E402

try:
    from compression import zstd as _z

    def zc(b):
        return _z.compress(b)
except ImportError:
    import zstandard as _zs

    def zc(b):
        return _zs.ZstdCompressor().compress(b)

ARC = b"SARC" + bytes(range(256)) * 64


def make_romfs(base, title=ARC):
    files = {"Pack/ZsDic.pack.zs": zc(b"SARC\x14\x00\xff\xfe" + b"\0" * 12 + b"SFAT\x0c\x00\x00\x00\x00\x00\x00\x00SFNT\x08\x00\x00\x00"),
             logo.TITLE: zc(title)}
    rom = os.path.join(base, "romfs")
    os.makedirs(rom)
    index, blob = [], bytearray()
    for p, b in files.items():
        index.append({"path": p, "offset": len(blob), "size": len(b)})
        blob += b
    with open(os.path.join(rom, "romfs.bin"), "wb") as f:
        f.write(blob)
    with open(os.path.join(rom, "index.json"), "w", encoding="utf-8") as f:
        json.dump({"status": "ok", "files": index}, f)
    return rom, hashlib.sha256(files[logo.TITLE]).hexdigest()


class _Ctx:
    def __init__(self, root, romfs, runner):
        self.root, self.release, self.totk = root, root, {"romfs": romfs, "release": "0.5.2-rc1"}
        self.guard = kbuild.Guard(root, [romfs])
        self.logs, self.calls = [], []
        self.log = self.logs.append
        self.progress = lambda *a: None
        self.runner = runner


def bake(root):
    work = os.path.join(root, brand.BUILD_CACHE, "kh2bake", "work")
    fakes.write(os.path.join(work, "cs", "sorabake", "sorabake.exe"), b"MZ")
    os.makedirs(os.path.join(work, "kh2"), exist_ok=True)
    fakes.write(os.path.join(root, *logo.SCRIPT), b"# the art tool")


def tool(size=logo.SIZE, code=0):
    def run(ctx, step, script, args, parse=None, python=None):
        ctx.calls.append((step, script, list(args), python))
        assert open(args[0], "rb").read() == ARC, "the tool gets the unpacked Title archive"
        if size:
            with open(args[1], "wb") as f:
                f.write(bytes(range(256)) * (size // 256) + b"" * (size % 256))
        return code
    return run


def test_step(base):
    rom, sha = make_romfs(os.path.join(base, "t"))
    root = os.path.join(base, "root")
    os.makedirs(root)
    old = logo.TITLE_SHA
    logo.TITLE_SHA = sha
    try:
        c = _Ctx(root, rom, tool())
        out = logo.out_path(c)
        r = logo.step_logo(c)
        assert r.get("failed") and not logo.current_logo(c, r), "no bake yet: the step fails, not the install"
        assert any("could not be made" in l and "sorabake" in l for l in c.logs), c.logs
        assert not os.path.exists(out)
        bake(root)
        r = logo.step_logo(c)
        assert not r.get("failed") and logo.current_logo(c, r), (r, c.logs)
        step, script, args, py = c.calls[-1]
        assert step == "logo" and script == os.path.join(root, *logo.SCRIPT) and py == kbuild.bake_python(c)
        assert args[3:] == ["--sorabake", logo.inputs(c)[0], "--kh2", logo.inputs(c)[1], "--dotnet", logo.inputs(c)[2]], args
        assert out == os.path.join(root, brand.SORA_DATA, "logo", "tears_title_logo.bin")
        assert os.path.getsize(out) == logo.SIZE and r == {"sha256": kbuild.sha256(out), "size": logo.SIZE}, r
        assert not os.path.exists(os.path.join(root, brand.BUILD_CACHE, "logo")), "the work folder is cleaned"
        with open(out, "ab") as f:          # a changed file: not current, the step runs again
            f.write(b"x")
        assert not logo.current_logo(c, r)
        k1 = logo.key_logo(c)
        assert k1 == logo.key_logo(c) and len(k1) > 8
        fakes.write(os.path.join(root, *logo.SCRIPT), b"# another art tool")
        assert logo.key_logo(c) != k1, "a new art tool: the step runs again"
        # failures leave TotK's logo (no file) and never stop the install
        for runner, why in ((tool(code=1), "exit code 1"), (tool(size=1000), "1000 bytes"), (tool(size=0), "no bytes")):
            logo.step_logo(c)                 # a good file first: a failure removes it
            assert os.path.isfile(out)
            c2 = _Ctx(root, rom, runner)
            r = logo.step_logo(c2)
            assert r.get("failed") and not os.path.exists(out) and any(why in l for l in c2.logs), (why, c2.logs)
        logo.TITLE_SHA = "0" * 64
        r = logo.step_logo(_Ctx(root, rom, tool()))
        assert r.get("failed") and not os.path.exists(out), "another TotK version's Title archive: refused"
    finally:
        logo.TITLE_SHA = old


def test_register():
    ph = [p for p, _l in kbuild.PHASES]
    assert ph.count("logo") == 1 and ph.index("logo") == ph.index("finish") - 1 and ph[-1] == "finish", ph
    assert kbuild.STEPS["logo"] == (logo.step_logo, logo.key_logo, logo.current_logo) and kbuild.WEIGHT["logo"] >= 1
    assert brand.SORA_DATA in kbuild.MADE, "the uninstall removes sora-data, the logo with it"
    here = os.path.dirname(os.path.abspath(__file__))
    h = open(os.path.join(here, "..", "..", "..", "runtime", "sora_logo.h"), encoding="utf-8").read()
    assert '#define SORA_LOGO_FILE "%s/%s"' % (brand.SORA_DATA, "/".join(logo.OUT)) in h, "the game reads the file the step writes"
    assert "#define SORA_LOGO_SIZE %du" % logo.SIZE in h


def main():
    with fakes.scratch("toklogo") as base:
        test_register()
        test_step(base)
    print("test_logo: OK")


if __name__ == "__main__":
    main()
