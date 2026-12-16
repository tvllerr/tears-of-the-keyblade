"""(s340 overlap) the KH2 bake beside lift + compile (TOK_OVERLAP=1, overlap.py) with fake folders and fake runners: OFF = the
old order and arguments; ON = the bake starts first, the BAKE_FREE steps run beside it, the join is right before logo (the first
step that reads the bake's work folder); a failure in either branch stops the other (its tool tree killed) with today's error
words; the player's stop stops both; a re-run after any of these finishes; the page's text names both running steps; the RAM rule.
    python tools/sora/installer/test_overlap.py"""
import os
import subprocess
import sys
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fakes  # noqa: E402
import kbuild  # noqa: E402
import kgame  # noqa: E402
import keyblade_setup as ks  # noqa: E402
import overlap  # noqa: E402

kgame.make_shortcut = lambda *a, **k: (_ for _ in ()).throw(RuntimeError("no shortcuts in this test"))
overlap.Overlap.POLL = 0.05
LIMIT = 20.0                      # seconds a fake tool may block before the test calls it a hang
RAM = (32768, 20000)              # the fake PC for the --jobs rule: 32 GB, 20 GB free
FREE_ORDER = ["lift", "compile", "game", "prompts", "shrines", "chests", "gear", "updrafts", "enemies", "worldobj"]


def ctx_for(root, totk, kh2, runner, logs, on=True, cancel=None):
    c = kbuild.Ctx(root, totk, kh2, log=logs.append, runner=runner, cancel=cancel)
    c.overlap = on
    return c


def folders(base, name):
    return fakes.make_totk(base, name="T" + name), fakes.make_kh2(base, name="K" + name), fakes.make_release(base, name="R" + name)


class Events:
    """the start / end order of every step (STEPS wrapped)"""

    def __init__(self):
        self.lock, self.seq = threading.Lock(), []
        self.hooks = {}               # (pid, "start" | "end") -> callable

    def add(self, pid, what):
        with self.lock:
            self.seq.append((pid, what))
        h = self.hooks.get((pid, what))
        if h:
            h()

    def index(self, pid, what):
        return self.seq.index((pid, what))

    def __enter__(self):
        self.saved = dict(kbuild.STEPS)
        for pid, (fn, keyf, curf) in self.saved.items():
            def wrap(ctx, _fn=fn, _pid=pid):
                self.add(_pid, "start")
                r = _fn(ctx)
                self.add(_pid, "end")
                return r
            kbuild.STEPS[pid] = (wrap, keyf, curf)
        self.ram = overlap.ram_mb
        overlap.ram_mb = lambda: RAM
        return self

    def __exit__(self, *a):
        kbuild.STEPS.clear()
        kbuild.STEPS.update(self.saved)
        overlap.ram_mb = self.ram


def block(ctx, release, what):
    """a long quiet tool: waits for release (-> 0) or the run's stop (-> run_tool's end: check_cancel raises Cancelled)"""
    t0 = time.time()
    while not release.is_set():
        if ctx.cancel.is_set():
            ctx.check_cancel()
        if time.time() - t0 > LIMIT:
            raise AssertionError("%s hung" % what)
        time.sleep(0.01)
    return 0


# the tools' python: the base one, not the venv's launcher (D:/SoraTotK/.venv/Scripts/python.exe starts the real python with
# a silent job breakaway, so its children never stay in a job; the release's kit python is a plain python.exe)
TOOL_PY = getattr(sys, "_base_executable", None) or sys.executable
SLEEPER = ("import subprocess, sys, time; c = subprocess.Popen([sys.executable, '-c', 'import time; time.sleep(60)']); "
           "print(c.pid, flush=True); time.sleep(60)")


def real_tool(ctx, step):
    """a real tool with a child (as the bake's python starts recorders): ctx.proc as run_tool sets it -> (exit code, child pid)"""
    p = subprocess.Popen([TOOL_PY, "-c", SLEEPER], stdout=subprocess.PIPE, stdin=subprocess.DEVNULL, text=True)
    ctx.proc = p
    try:
        child = int(p.stdout.readline())
        KIDS.extend((child, p.pid))
        code = p.wait(timeout=LIMIT)
    finally:
        ctx.proc = None
    ctx.check_cancel()
    return code, child


def alive(pid):
    if sys.platform != "win32":
        try:
            os.kill(pid, 0)
            return True
        except OSError:
            return False
    import ctypes
    k = ctypes.WinDLL("kernel32")
    h = k.OpenProcess(0x00100000 | 0x1000, False, pid)        # SYNCHRONIZE | QUERY_LIMITED_INFORMATION
    if not h:
        return False
    try:
        return k.WaitForSingleObject(h, 0) != 0                # 0 = WAIT_OBJECT_0: it has ended
    finally:
        k.CloseHandle(h)


def no_threads():
    left = [t.name for t in threading.enumerate() if t.name.startswith("overlap")]
    assert not left, left


def test_off(base):
    """(s342) compiled default ON (user's word); TOK_OVERLAP=0 = the old order, no --jobs, no [overlap] line"""
    assert overlap.DEFAULT is True
    old = os.environ.pop(overlap.ENV, None)
    try:
        totk, kh2, root = folders(base, "off")
        assert kbuild.Ctx(root, totk, kh2).overlap is True
        os.environ[overlap.ENV] = "1"
        assert kbuild.Ctx(root, totk, kh2).overlap is True
        os.environ[overlap.ENV] = "0"
        assert kbuild.Ctx(root, totk, kh2).overlap is False
    finally:
        os.environ.pop(overlap.ENV, None)
        if old is not None:
            os.environ[overlap.ENV] = old
    run, logs = fakes.FakeRunner(), []
    with Events() as ev:
        rec = kbuild.run_all(ctx_for(root, totk, kh2, run, logs, on=False))
    assert rec["done"]
    order = [p for p, w in ev.seq if w == "start"]
    assert order == [k for k, _ in kbuild.PHASES], order
    assert all(ev.seq[2 * i] == (k, "start") and ev.seq[2 * i + 1] == (k, "end") for i, k in enumerate(order)), "one at a time"
    assert [c[0] for c in run.calls] == ["sora", "lift", "compile", "prompts-kh2", "prompts-kh2-xbox", "prompts-kh2-playstation"]
    assert all("--jobs" not in c[2] for c in run.calls), run.calls
    assert not any("[overlap]" in x for x in logs), logs


def test_order_and_join(base):
    """ON: the bake starts, the BAKE_FREE steps all run while it runs, the main line waits right before logo"""
    assert [k for k, _ in kbuild.PHASES][1:len(FREE_ORDER) + 3] == ["sora"] + FREE_ORDER + ["logo"], kbuild.PHASES
    assert list(overlap.BAKE_FREE) == FREE_ORDER
    totk, kh2, root = folders(base, "on")
    release = threading.Event()

    class R(fakes.FakeRunner):
        def __call__(self, ctx, step, script, args, parse=None, python=None):
            if step == "sora":
                block(ctx, release, "the bake")
                assert ctx.proc is None
            return super().__call__(ctx, step, script, args, parse, python)
    run, logs = R(), []
    with Events() as ev:
        def late():                   # the bake ends only after the main line has waited at the join for a moment
            time.sleep(0.3)
            release.set()
        ev.hooks[("worldobj", "end")] = lambda: threading.Thread(target=late).start()
        c = ctx_for(root, totk, kh2, run, logs)
        rec = kbuild.run_all(c)
    assert rec["done"] and set(rec["steps"]) >= set(FREE_ORDER) | {"sora", "logo", "heartless", "finish"}, rec["steps"].keys()
    i = ev.index
    assert i("sora", "start") < i("lift", "start"), ev.seq
    for p in FREE_ORDER:
        assert i(p, "end") < i("sora", "end"), (p, ev.seq)
    assert i("sora", "end") < i("logo", "start") < i("heartless", "start") < i("finish", "start"), ev.seq
    assert any("[overlap] waiting for sora before logo" in x for x in logs), logs
    assert any("[overlap] sora joined before logo" in x for x in logs), logs
    # the RAM rule reached lift + compile only, the bake's own arguments are the old ones
    want = {"lift": overlap.side_jobs(overlap.LIFT_WORKER_MB, *RAM, os.cpu_count() or 1),
            "compile": overlap.side_jobs(overlap.COMPILE_JOB_MB, *RAM, os.cpu_count() or 1)}
    for st, _sc, a in run.calls:
        if st in want:
            assert a[-2:] == ["--jobs", str(want[st])], (st, a)
        else:
            assert "--jobs" not in a, (st, a)
    assert sum("[overlap] compile:" in x for x in logs) == 1 and sum("[overlap] lift:" in x for x in logs) == 1, logs
    assert all("\n" not in x for x in logs)
    assert c.cancel is not None and isinstance(c.cancel, threading.Event), "the player's stop flag is put back"
    assert not c.side
    no_threads()
    # a second run with the overlap on: everything up to date, nothing runs, no thread
    run2, logs2 = fakes.FakeRunner(), []
    kbuild.run_all(ctx_for(root, totk, kh2, run2, logs2))
    assert run2.calls == [] and not any("[overlap]" in x for x in logs2), logs2
    # a new step that is not in BAKE_FREE (inserted after prompts) gets the join before it: the safe default
    root2 = fakes.make_release(base, name="Rnew")
    kbuild.PHASES.insert([k for k, _ in kbuild.PHASES].index("shrines"), ("newstep", "A new step"))
    kbuild.STEPS["newstep"] = (lambda ctx: {}, None, None)
    try:
        with Events() as ev3:
            logs3 = []
            kbuild.run_all(ctx_for(root2, totk, kh2, fakes.FakeRunner(), logs3))
        assert ev3.index("sora", "end") < ev3.index("newstep", "start") < ev3.index("shrines", "start"), ev3.seq
        assert any("[overlap] waiting for sora before newstep" in x or "[overlap] sora joined before newstep" in x for x in logs3)
    finally:
        kbuild.PHASES.remove(("newstep", "A new step"))
        kbuild.STEPS.pop("newstep", None)


def test_bake_fails_mid_compile(base):
    """the bake fails while compile runs (a real tool with a child): compile's tree is killed, the bake's words are the error"""
    totk, kh2, root = folders(base, "bf")
    in_compile = threading.Event()

    class R(fakes.FakeRunner):
        def __call__(self, ctx, step, script, args, parse=None, python=None):
            if step == "sora":
                if not in_compile.wait(LIMIT):
                    raise AssertionError("compile never started")
                time.sleep(0.3)
                self.calls.append((step, script, list(args)))
                parse("[sorabuild] kh2pick: your KH2 files differ from the original KH2 FM release (Steam / Epic)")
                return 3
            if step == "compile":
                self.calls.append((step, script, list(args)))
                in_compile.set()
                return real_tool(ctx, step)[0]       # killed: never returns normally (check_cancel raises)
            return super().__call__(ctx, step, script, args, parse, python)
    logs = []
    t0 = time.time()
    try:
        kbuild.run_all(ctx_for(root, totk, kh2, R(), logs))
        raise AssertionError("must fail")
    except kbuild.InstallError as e:
        assert "Baking Sora's files" in str(e) and "your KH2 files differ" in str(e) and "sora.log" in str(e), str(e)
    assert time.time() - t0 < LIMIT
    assert any("[overlap] stopped the running build tool" in x for x in logs), logs
    rec = kbuild.read_record(root)
    assert "lift" in rec["steps"] and "compile" not in rec["steps"] and "sora" not in rec["steps"] and not rec.get("done"), rec
    no_threads()
    if sys.platform == "win32":
        _gone_children()
    # re-run (overlap on, a good bake): the bake + compile run again, lift is up to date
    run2, logs2 = fakes.FakeRunner(), []
    assert kbuild.run_all(ctx_for(root, totk, kh2, run2, logs2))["done"]
    assert sorted(c[0] for c in run2.calls[:2]) == ["compile", "sora"], run2.calls
    assert "[lift] up to date" in logs2, logs2
    no_threads()


def _gone_children():
    """every python this test file started is gone (the killed tools' children too): only real_tool starts any"""
    t0 = time.time()
    while time.time() - t0 < 10:
        if not any(alive(p) for p in KIDS):
            return
        time.sleep(0.1)
    raise AssertionError("a tool's child is still running (orphan): %s" % [p for p in KIDS if alive(p)])


KIDS = []


def test_compile_fails_mid_bake(base):
    """compile fails while the bake runs (a real tool with a child, as the bake's recorders): the bake's tree is killed,
    compile's words are the error, nothing is left running; the re-run bakes + compiles"""
    totk, kh2, root = folders(base, "cf")
    bake_up = threading.Event()

    class R(fakes.FakeRunner):
        def __call__(self, ctx, step, script, args, parse=None, python=None):
            if step == "sora":
                self.calls.append((step, script, list(args)))
                p = subprocess.Popen([TOOL_PY, "-c", SLEEPER], stdout=subprocess.PIPE, stdin=subprocess.DEVNULL, text=True)
                ctx.proc = p
                try:
                    KIDS.append(int(p.stdout.readline()))
                    KIDS.append(p.pid)
                    bake_up.set()
                    code = p.wait(timeout=LIMIT)
                finally:
                    ctx.proc = None
                ctx.check_cancel()
                return code
            if step == "compile":
                if not bake_up.wait(LIMIT):
                    raise AssertionError("the bake never started")
                self.calls.append((step, script, list(args)))
                return 1
            return super().__call__(ctx, step, script, args, parse, python)
    logs = []
    t0 = time.time()
    try:
        kbuild.run_all(ctx_for(root, totk, kh2, R(), logs))
        raise AssertionError("must fail")
    except kbuild.InstallError as e:
        assert "Building totk.exe failed (exit code 1)" in str(e) and "compile.log" in str(e), str(e)
    assert time.time() - t0 < LIMIT
    assert any("[overlap] stopped the running bake tool" in x for x in logs), logs
    rec = kbuild.read_record(root)
    assert "lift" in rec["steps"] and "compile" not in rec["steps"] and "sora" not in rec["steps"] and not rec.get("done"), rec
    no_threads()
    if sys.platform == "win32":
        _gone_children()
    # re-run with the overlap OFF (the old path, as an Update without the switch): bake + compile run, lift up to date
    run2, logs2 = fakes.FakeRunner(), []
    assert kbuild.run_all(ctx_for(root, totk, kh2, run2, logs2, on=False))["done"]
    assert [c[0] for c in run2.calls][:2] == ["sora", "compile"], run2.calls
    assert "[lift] up to date" in logs2


def test_bake_done_then_compile_fails(base):
    """the bake finished, then compile failed: the bake is kept in the record, the re-run skips it"""
    totk, kh2, root = folders(base, "bk")
    baked = threading.Event()

    class R(fakes.FakeRunner):
        def __call__(self, ctx, step, script, args, parse=None, python=None):
            r = super().__call__(ctx, step, script, args, parse, python)
            if step == "sora":
                baked.set()
            if step == "compile":
                baked.wait(LIMIT)
                time.sleep(0.2)            # the bake's record write is done
                return 1
            return r
    try:
        kbuild.run_all(ctx_for(root, totk, kh2, R(), []))
        raise AssertionError("must fail")
    except kbuild.InstallError as e:
        assert "Building totk.exe failed" in str(e), str(e)
    rec = kbuild.read_record(root)
    assert "sora" in rec["steps"] and "compile" not in rec["steps"], rec["steps"].keys()
    run2, logs2 = fakes.FakeRunner(), []
    assert kbuild.run_all(ctx_for(root, totk, kh2, run2, logs2))["done"]
    assert "[sora] up to date" in logs2 and [c[0] for c in run2.calls][0] == "compile", (logs2, run2.calls)
    no_threads()


def test_cancel(base):
    """the player's Stop while both run (both quiet): both stop, Cancelled, the record keeps lift; the re-run finishes"""
    totk, kh2, root = folders(base, "cx")
    ev = threading.Event()
    never = threading.Event()
    in_compile = threading.Event()

    class R(fakes.FakeRunner):
        def __call__(self, ctx, step, script, args, parse=None, python=None):
            if step == "sora":
                return block(ctx, never, "the bake")
            if step == "compile":
                in_compile.set()
                return block(ctx, never, "compile")
            return super().__call__(ctx, step, script, args, parse, python)
    threading.Thread(target=lambda: (in_compile.wait(LIMIT), time.sleep(0.2), ev.set())).start()
    c = ctx_for(root, totk, kh2, R(), [], cancel=ev)
    try:
        kbuild.run_all(c)
        raise AssertionError("must stop")
    except kbuild.Cancelled:
        pass
    assert c.cancel is ev
    rec = kbuild.read_record(root)
    assert "lift" in rec["steps"] and "sora" not in rec["steps"] and not rec.get("done")
    no_threads()
    assert kbuild.run_all(ctx_for(root, totk, kh2, fakes.FakeRunner(), []))["done"]
    # the player's stop while the main line waits at the join (the bake is the only one running)
    root2 = fakes.make_release(base, name="Rcx2")
    ev2 = threading.Event()

    class R2(fakes.FakeRunner):
        def __call__(self, ctx, step, script, args, parse=None, python=None):
            if step == "sora":
                return block(ctx, never, "the bake")
            return super().__call__(ctx, step, script, args, parse, python)
    logs = []
    with Events() as e2:
        e2.hooks[("worldobj", "end")] = lambda: threading.Thread(target=lambda: (time.sleep(0.2), ev2.set())).start()
        try:
            kbuild.run_all(ctx_for(root2, totk, kh2, R2(), logs, cancel=ev2))
            raise AssertionError("must stop")
        except kbuild.Cancelled:
            pass
    assert any("waiting for sora before logo" in x for x in logs), logs
    assert "logo" not in [p for p, _ in e2.seq]
    no_threads()


def test_page_text():
    """keyblade_setup.State.progress: two steps at once = both in the text, the bake is not marked done by the build's lines;
    no side step = the old text exactly"""
    class S:
        pass
    s = S()
    s.lock = threading.Lock()
    s.prog = {k: 0.0 for k, _ in kbuild.PHASES}
    s.pstate = {k: "wait" for k, _ in kbuild.PHASES}
    s.now, s.side, s.side_now, s.main_now = "", set(), {}, ""
    lbl = dict(kbuild.PHASES)
    ks.State.progress(s, "lift", 0.5, "")
    assert s.now == lbl["lift"] and s.pstate["sora"] == "done" and s.pstate["check"] == "done", "the old rule"
    s.prog = {k: 0.0 for k, _ in kbuild.PHASES}
    s.pstate = {k: "wait" for k, _ in kbuild.PHASES}
    s.side = {"sora"}
    ks.State.progress(s, "sora", 0.2, "3 of 89 (cs_build)")
    ks.State.progress(s, "lift", 0.4, "")
    assert s.pstate["sora"] == "run" and s.prog["sora"] == 0.2 and s.pstate["check"] == "done", s.pstate
    assert s.now == lbl["lift"] + "  +  at the same time: " + lbl["sora"] + " - 3 of 89 (cs_build)", s.now
    ks.State.progress(s, "compile", 0.1, "7 of 433")
    ks.State.progress(s, "sora", 0.3, "4 of 89 (kh2mot)")
    assert s.now == lbl["compile"] + " - 7 of 433  +  at the same time: " + lbl["sora"] + " - 4 of 89 (kh2mot)", s.now
    assert s.pstate["lift"] == "done" and s.pstate["sora"] == "run"
    s.side.discard("sora")                 # the join: the bake is the one step the page shows
    ks.State.progress(s, "sora", 0.9, "88 of 89")
    assert s.now == lbl["sora"] + " - 88 of 89", s.now
    ks.State.progress(s, "sora", 1.0, "")
    ks.State.progress(s, "logo", 0.1, "x")
    assert s.now == lbl["logo"] + " - x" and s.pstate["sora"] == "done"


def test_ram_rule():
    """the --jobs rule: the tools' own budget with the bake's peak taken off first; unknown memory = no --jobs"""
    assert overlap.BAKE_PEAK_MB == 7680
    assert overlap.side_jobs(768, 32768, 20000, 12) == 12           # this PC: 0.8 * (20000 - 7680) = 9856 MB = 12 jobs
    assert overlap.side_jobs(768, 32768, 12000, 12) == 4            # 0.8 * 4320 = 3456 MB
    assert overlap.side_jobs(768, 16384, 9000, 8) == 1              # a 16 GB PC: 0.8 * 1320 = 1056 MB -> 1 job (never 0)
    assert overlap.side_jobs(768, 16384, 5000, 8) == 1
    assert overlap.side_jobs(1536, 32768, 20000, 12) == 6           # lift workers: 9856 // 1536
    assert overlap.side_jobs(768, None, None, 12) is None

    class C:
        side, logs = {"sora"}, []

        def log(self, x):
            self.logs.append(x)
    c = C()
    assert overlap.tool_jobs(c, "compile", 768, ram=lambda: (32768, 20000), cpus=12) == ["--jobs", "12"]
    assert overlap.tool_jobs(c, "compile", 768, ram=lambda: (None, None), cpus=12) == [] and "unknown" in c.logs[-1]
    c.side = set()
    assert overlap.tool_jobs(c, "compile", 768, ram=lambda: (32768, 20000), cpus=12) == [], "no bake beside: the old arguments"
    # the same rule as build_game.compile_budget when the peak is 0 (the repo's tools/build_game.py)
    tools = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
    src = open(os.path.join(tools, "build_game.py"), encoding="utf-8").read()
    for line in ("JOB_MEM = 768 << 20", "MEM_BUDGET = 50 * GiB", "MEM_SHARE = 0.8"):
        assert line in src, line
    g = open(os.path.join(tools, "..", "recomp", "gen.py"), encoding="utf-8").read()
    assert "WORKER_MEM = 1536 << 20" in g, "gen.py worker size moved: update overlap.LIFT_WORKER_MB"


def test_kill_tree():
    """kill_tree stops a tool and the process it started (the orphan case of the bake's recorders)"""
    p = subprocess.Popen([TOOL_PY, "-c", SLEEPER], stdout=subprocess.PIPE, stdin=subprocess.DEVNULL, text=True)
    child = int(p.stdout.readline())
    assert alive(child) and alive(p.pid)
    assert overlap.kill_tree(p) is True
    p.wait(timeout=LIMIT)
    if sys.platform == "win32":
        t0 = time.time()
        while alive(child) and time.time() - t0 < 10:
            time.sleep(0.1)
        assert not alive(child), "the child must not run on alone"
    assert overlap.kill_tree(p) is False and overlap.kill_tree(None) is False


def test_a1_decide(base):
    """(review A1) decided once: under 24 GB of RAM, or when the reserve leaves the build under 75 % of its jobs, the old order"""
    off, why = overlap.decide(ram=lambda: (16384, 10000), cpus=12)
    assert not off and why.startswith("[overlap] off: 16384 MB of RAM"), why
    off, why = overlap.decide(ram=lambda: (32768, 12000), cpus=12)        # 4 of 12 jobs
    assert not off and "4 of its 12 jobs" in why, why
    assert overlap.decide(ram=lambda: (32768, 20000), cpus=12) == (True, "")   # this PC: 12 of 12
    assert overlap.decide(ram=lambda: (None, None), cpus=12)[0] is False
    totk, kh2, root = folders(base, "a1")
    run, logs = fakes.FakeRunner(), []
    with Events() as ev:
        overlap.ram_mb = lambda: (16384, 10000)
        assert kbuild.run_all(ctx_for(root, totk, kh2, run, logs))["done"]
    order = [p for p, w in ev.seq if w == "start"]
    assert order == [k for k, _ in kbuild.PHASES], order
    assert all(ev.seq[2 * i] == (k, "start") and ev.seq[2 * i + 1] == (k, "end") for i, k in enumerate(order)), "one at a time"
    ov = [x for x in logs if "[overlap]" in x]
    assert len(ov) == 1 and ov[0].startswith("[overlap] off: 16384 MB"), ov
    assert all("--jobs" not in c[2] for c in run.calls), run.calls
    no_threads()


def test_a1_double_count():
    """(review A1) compile starts when the bake holds memory already: only the part of the peak it has not taken is kept"""
    class C:
        side, logs = {"sora"}, []

        def log(self, x):
            self.logs.append(x)
    c = C()
    c.bake_free0 = 20000                   # free when the bake started; 14000 now = the bake holds ~6000
    assert overlap.tool_jobs(c, "compile", 768, ram=lambda: (32768, 14000), cpus=16) == ["--jobs", "12"]   # 0.8 x (14000 - 1680)
    assert "1680 MB of it kept" in c.logs[-1] and "holds ~6000 MB" in c.logs[-1], c.logs[-1]
    c.bake_free0 = None                    # unknown start: the whole peak, as before
    assert overlap.tool_jobs(c, "compile", 768, ram=lambda: (32768, 14000), cpus=16) == ["--jobs", "6"]    # 0.8 x (14000 - 7680)
    c.bake_free0 = 30000                   # more than the peak taken (other programs too): nothing more kept
    assert overlap.tool_jobs(c, "compile", 768, ram=lambda: (32768, 14000), cpus=16) == ["--jobs", "14"]   # 0.8 x 14000 = 11200


def test_a2_dead_parent():
    """(review A2) the tool's python ended first (run_tool's p.kill), its child still runs: kill_tree ends the child"""
    if sys.platform != "win32":
        return
    p = subprocess.Popen([TOOL_PY, "-c", SLEEPER], stdout=subprocess.PIPE, stdin=subprocess.DEVNULL, text=True)
    assert overlap.track(p), "run_tool does this beside the bake"
    child = int(p.stdout.readline())
    p.kill()
    p.wait(timeout=LIMIT)
    assert alive(child), "the child outlives its parent (the case to fix)"
    assert overlap.kill_tree(p) is True
    t0 = time.time()
    while alive(child) and time.time() - t0 < 10:
        time.sleep(0.1)
    assert not alive(child), "the dead tool's child must be ended"
    t0 = time.time()
    while overlap.kill_tree(p) and time.time() - t0 < 10:
        time.sleep(0.1)
    assert overlap.kill_tree(p) is False, "nothing left"
    overlap.untrack(p)
    assert p.pid not in overlap._JOBS


TALKER = ("import subprocess, sys, time\n"
          "c = subprocess.Popen([sys.executable, '-c', 'import time; time.sleep(60)'], stdout=None if sys.argv[1:] == ['pipe'] "
          "else subprocess.DEVNULL, stderr=None if sys.argv[1:] == ['pipe'] else subprocess.DEVNULL)\n"
          "print('child', c.pid, flush=True)\n"
          "while True:\n"
          "    print('tick', flush=True)\n"
          "    time.sleep(0.05)\n")


def test_a2_run_tool(base):
    """(review A2) kbuild.run_tool's own stop: beside the bake (AnyEvent) the whole tree; off = p.kill() as before"""
    if sys.platform != "win32":
        return
    totk, kh2, root = folders(base, "a2")
    script = fakes.write(os.path.join(base, "a2tool", "talker.py"), TALKER)
    # beside: the child keeps the tool's output pipe (as the bake's recorders do): only a tree kill lets run_tool end.
    # off: the old p.kill() leaves the child; it gets no pipe here, so the old path's test does not wait for it
    calls = []
    real = overlap.kill_tree
    overlap.kill_tree = lambda p: (calls.append(p.pid), real(p))[1]
    try:
        for beside in (True, False):
            c = kbuild.Ctx(root, totk, kh2, log=lambda x: None)
            own, player = threading.Event(), threading.Event()
            c.cancel = overlap.AnyEvent(own, player) if beside else own
            kid = []

            def parse(line):
                if line.startswith("child "):
                    kid.append(int(line.split()[1]))
                    own.set()
            del calls[:]
            try:
                kbuild.run_tool(c, "a2", script, ["pipe"] if beside else [], parse, python=TOOL_PY)
                raise AssertionError("must stop")
            except kbuild.Cancelled:
                pass
            assert kid, "the talker never started its child"
            if beside:
                assert calls, "beside the bake run_tool must use kill_tree"
                t0 = time.time()
                while alive(kid[0]) and time.time() - t0 < 10:
                    time.sleep(0.1)
                assert not alive(kid[0]), "the tool's child must be ended"
            else:
                assert not calls, "off: run_tool kills the python only, as before"
                overlap._terminate(kid[0])            # (the old behaviour leaves it: the test cleans up)
    finally:
        overlap.kill_tree = real


def test_a2_state_cancel():
    """(review A2) the page's Cancel: beside the bake the whole tree of the slot's tool; off = p.kill() as before"""
    if sys.platform != "win32":
        return
    for beside in (True, False):
        p = subprocess.Popen([TOOL_PY, "-c", SLEEPER], stdout=subprocess.PIPE, stdin=subprocess.DEVNULL, text=True)
        child = int(p.stdout.readline())

        class S:
            pass
        s, c = S(), S()
        s.cancel_ev = threading.Event()
        c.proc = p
        c.cancel = overlap.AnyEvent(threading.Event(), s.cancel_ev) if beside else s.cancel_ev
        s.ctx = c
        ks.State.cancel(s)
        p.wait(timeout=LIMIT)
        assert s.cancel_ev.is_set()
        t0 = time.time()
        while beside and alive(child) and time.time() - t0 < 10:
            time.sleep(0.1)
        assert alive(child) is (not beside), (beside, "beside: the child too; off: the python only, as before")
        if not beside:
            overlap._terminate(child)


def test_a2_fail_bounded(base):
    """(review A2) compile fails, the bake does not stop (a tool that ignores the stop): the error comes after FAIL_WAIT, the
    bake's thread is left to end by itself and leaves nothing behind"""
    totk, kh2, root = folders(base, "a2f")
    release, bake_up = threading.Event(), threading.Event()

    class R(fakes.FakeRunner):
        def __call__(self, ctx, step, script, args, parse=None, python=None):
            if step == "sora":
                bake_up.set()
                release.wait(LIMIT)            # deaf to the stop
                return 3
            if step == "compile":
                bake_up.wait(LIMIT)
                return 1
            return super().__call__(ctx, step, script, args, parse, python)
    old = overlap.Overlap.FAIL_WAIT
    overlap.Overlap.FAIL_WAIT = 1.0
    logs = []
    try:
        t0 = time.time()
        try:
            kbuild.run_all(ctx_for(root, totk, kh2, R(), logs))
            raise AssertionError("must fail")
        except kbuild.InstallError as e:
            assert "Building totk.exe failed (exit code 1)" in str(e), str(e)
        assert time.time() - t0 < 1.0 + 5.0, time.time() - t0
        assert any("did not stop within 1 s" in x for x in logs), logs
        assert any(t.name.startswith("overlap") for t in threading.enumerate()), "the bake still runs (on purpose)"
    finally:
        overlap.Overlap.FAIL_WAIT = old
        release.set()
    t0 = time.time()
    while any(t.name.startswith("overlap") for t in threading.enumerate()) and time.time() - t0 < LIMIT:
        time.sleep(0.05)
    no_threads()
    rec = kbuild.read_record(root)
    assert "sora" not in rec["steps"] and "compile" not in rec["steps"] and not rec.get("done")


def main():
    overlap.ram_mb = lambda: RAM          # (review A1: decide() reads the memory) the fake PC, never this PC's real free memory
    test_ram_rule()
    test_a1_double_count()
    test_a2_dead_parent()
    test_a2_state_cancel()
    test_page_text()
    test_kill_tree()
    with fakes.scratch("overlap") as base:
        test_off(base)
        test_order_and_join(base)
        test_bake_fails_mid_compile(base)
        test_compile_fails_mid_bake(base)
        test_bake_done_then_compile_fails(base)
        test_cancel(base)
        test_a1_decide(base)
        test_a2_run_tool(base)
        test_a2_fail_bounded(base)
    print("test_overlap: ok")


if __name__ == "__main__":
    main()
