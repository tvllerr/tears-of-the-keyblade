"""(s320 tester) the bake's bar + text (kbuild.BakeProgress) and the phase weights: the bar is time-weighted, moves while the long
fxrec_record prints nothing, says so in plain words, and the sora phase is a fair share of the whole install.
    python tools/sora/installer/test_progress.py"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kbuild  # noqa: E402


class Ctx:
    def __init__(self):
        self.calls = []

    def progress(self, phase, frac, text):
        self.calls.append((phase, frac, text))


def main():
    clock = [1000.0]
    ctx = Ctx()
    bp = kbuild.BakeProgress(ctx, now=lambda: clock[0])
    assert bp.line("[sorabuild] 56 steps, up to 4 at once (free RAM 20000 MB)")
    assert not bp.line("kh2pick: extracting 792 files")
    for i, n in enumerate(("cs_build", "kh2mot", "sora_model")):
        assert bp.line("[%s] start" % n)
        clock[0] += 3
        assert bp.line("[progress] %d/56 %s 3.0 s" % (i + 1, n))
    small = ctx.calls[-1][1]
    assert ctx.calls[-1][2] == "3 of 56 (sora_model)", ctx.calls[-1]
    # 3 small steps of 56 are a small share of the time: fxrec_record is most of it
    assert small < 0.1, small
    bp.line("[fxrec_record] start")
    clock[0] += 5 * 60
    bp.tick()
    ph, f5, t5 = ctx.calls[-1]
    assert ph == "sora" and f5 > small + 0.2, (small, f5)
    assert "recording Sora's effects" in t5 and "still working, 5 min so far" in t5, t5
    clock[0] += 60 * 60                     # far past its estimate: the bar stops short of the step's end
    bp.tick()
    f_late = ctx.calls[-1][1]
    assert f_late < 0.96 and f_late > f5, (f5, f_late)
    bp.line("[progress] 4/56 fxrec_record 900.0 s")
    assert "recording" not in ctx.calls[-1][2], ctx.calls[-1]
    n0 = len(ctx.calls)
    bp.tick()                               # nothing running: no new call
    assert len(ctx.calls) == n0
    for i in range(5, 57):
        bp.line("[progress] %d/56 s%d 1.0 s" % (i, i))
    assert abs(ctx.calls[-1][1] - 0.96) < 1e-6, ctx.calls[-1]
    # every phase's weight: the bake is a real share of the install, not 2 %
    w = kbuild.WEIGHT
    assert w["sora"] / float(sum(w.values())) > 0.3, w
    print("test_progress: ok")


if __name__ == "__main__":
    main()
