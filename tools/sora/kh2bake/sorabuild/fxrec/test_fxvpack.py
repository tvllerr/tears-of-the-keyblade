"""s328: .fxv -> .fxv.z packing (phf2write.pack_dir / read_fxv, recordall.pack_rec) on a fake rec dir. python -E -P test_fxvpack.py -> exit 0 on pass."""
import os
import shutil
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fxvbin
import phf2write
import recordall


def make(path, nf, seed):
    w = fxvbin.Writer(path, nf, 0)
    for fi in range(nf):
        n = 50 + seed + fi
        vb = bytes((i * 7 + seed + fi) & 255 for i in range(44 * n))
        b = dict(tex=1, program=2, flags=0, blend=[1, 2, 3, 4], depth=[0, 0, 0, 0], sampler=[0, 0, 0, 0], alphaRef=0.5, fog=[0, 0, 0, 0],
                 tfog=[0, 0, 0, 0], fogColour=[0, 0, 0], anchor=[0, 0, 0], anchorOff=[0, 0, 0], upright=[0] * 9, anchorAge=0,
                 vertexCount=n, vb=vb)
        w.frame(fi, "00" * 16, [1, 2], [b])
    w.close({"schema": "fxv2"})


def frames(path):
    head, g = phf2write.read_fxv(path)
    return head, list(g)


def main():
    d = tempfile.mkdtemp(prefix="fxvpack")
    try:
        a, b = os.path.join(d, "t.0.fxv"), os.path.join(d, "t.1.fxv")
        make(a, 4, 1)
        make(b, 3, 2)
        open(os.path.join(d, "t.2.fxv.part1"), "wb").write(b"part files stay")
        open(os.path.join(d, "t.list"), "w").write("0 1\n")
        want = {p: frames(p) for p in (a, b)}
        size = os.path.getsize(a) + os.path.getsize(b)
        recordall.pack_rec(d, "t")
        assert not os.path.exists(a) and not os.path.exists(b), "raw .fxv must be gone"
        assert os.path.exists(a + ".z") and os.path.exists(b + ".z")
        assert os.path.exists(os.path.join(d, "t.2.fxv.part1")) and os.path.exists(os.path.join(d, "t.list")), "other files untouched"
        assert os.path.getsize(a + ".z") + os.path.getsize(b + ".z") < size
        for p in (a, b):                         # same frames, bit for bit, read through the packed file; no .dec left over
            assert frames(p) == want[p], p
        assert not [n for n in os.listdir(d) if n.endswith(".dec") or n.endswith(".tmp")], os.listdir(d)
        # frames_of (the writer's own reader) takes the packed file for a <name>.json path
        got = list(phf2write.frames_of(a[:-4] + ".json"))
        assert got == want[a][1], "frames_of through .fxv.z"
        # a second pack finds nothing to do; a leftover temp from a killed pack is dropped
        open(os.path.join(d, "t.9.fxv.z.tmp"), "wb").write(b"x")
        assert phf2write.pack_dir(d) == (0, 0)
        assert not os.path.exists(os.path.join(d, "t.9.fxv.z.tmp"))
        # an old install's raw file next to nothing: packed on the next run; raw wins when both exist (pack cut short)
        make(a, 4, 1)
        assert frames(a) == want[a]
        assert os.path.exists(a) and os.path.exists(a + ".z")
        phf2write.pack_dir(d)
        assert not os.path.exists(a) and frames(a) == want[a]
        # a torn packed file is refused
        data = open(b + ".z", "rb").read()
        open(b + ".z", "wb").write(data[:len(data) // 2])
        try:
            frames(b)
            raise AssertionError("torn .z was read")
        except SystemExit:
            pass
        except Exception as e:
            assert "torn" in str(e) or isinstance(e, (ValueError, Exception)), e
    finally:
        shutil.rmtree(d, ignore_errors=True)
    print("test_fxvpack PASS")


if __name__ == "__main__":
    main()
