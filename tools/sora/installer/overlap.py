"""Tears of the Keyblade installer (s340 overlap, research s339 row 1): run the KH2 bake (step `sora`, ~18 min, reads only the
player's KINGDOM HEARTS files) BESIDE the steps that need none of its files (lift -> compile -> game -> prompts -> the romfs
readers), and wait for it right before the first step that does (logo: the bake's sorabake + KH2 extract in
build-cache/kh2bake/work). kbuild.run_all calls in here unless TOK_OVERLAP=0 (compiled default ON since s343; off = the old order, the
old calls, the old log); in its own file so kbuild.py keeps one small hook.

What is checked (s340, kbuild.py + the step modules at b2b40ffa):
  - BAKE_FREE steps neither read nor write the bake's files: lift (exefs -> build-cache/gen), compile (gen -> build-cache/build,
    totk.exe), game (the TotK install's files + bin/sora_mod.dll), prompts (romfs -> romfs-patches-kh2*), shrines / chests / gear /
    updrafts / enemies / worldobj (romfs -> sora-data/world/*.txt; the bake has no world/ file: tools/kh2bake/expect.json, and
    kh2bake's made_for_guard only drops step markers in work/done, it never clears sora-data).
  - logo (logo.inputs: work/cs/sorabake/sorabake.exe + work/kh2) and heartless (the same) read the bake's work folder; finish
    writes the launchers + BUILD_ID (the install is complete). A step NOT in BAKE_FREE (a new one too) waits for the bake.
A failure in either branch stops the other (its tools killed with every process they started) and the install ends with that
first error, the words it has today; a stop by the player (Cancel, a closed window) stops both. The record
(keyblade-install.json) is written under kbuild's record lock: a bake that finished is kept even when the build failed, so the
next Install (or Update) skips it, as a sequential run would."""
import copy
import os
import subprocess
import sys
import threading
import time

ENV = "TOK_OVERLAP"          # "1" = on; anything else = the compiled default
DEFAULT = True               # (s342) ON by the user's word after the real timed install (1612 s vs 2058 s) + forced-fail check; TOK_OVERLAP=0 = the old order
SIDE = "sora"                # the step that runs beside the others
BAKE_FREE = ("lift", "compile", "game", "prompts", "shrines", "chests", "gear", "updrafts", "enemies", "worldobj")

# RAM. The bake's peak, from its jobs counts (GUESS, an upper bound): sorabuild runs 3 steps at once (DEFAULT_JOBS); its
# fxrec_record step (most of the bake's time) records fxrec_jobs = 2 files at once, each with 5 recorder processes of up to
# 768 MB arena (recordall.py docstring) = 7680 MB. Measured s168 (sb/s168inst/ram.log, 16 GB PC, whole-PC working set every
# 10 s): outside the old hb040 solve (one python at up to 10 GB, made streaming in s168: 0.37 GB) the bake stayed within
# ~1.6 GB of the starting level, so 7680 MB is generous. The bake also guards itself: sorabuild starts a step only with
# 2.5 GB free, recordall a file only with 4 GB free (they wait, then go on alone).
BAKE_PEAK_MB = 2 * 5 * 768
# = build_game.py compile_budget (MEM_BUDGET 50 GiB, MEM_SHARE 0.8, JOB_MEM 768 MiB) and recomp/gen.py pick_jobs (WORKER_MEM
# 1.5 GiB): those tools size their workers from the memory free when they start, which does not count what the bake will
# still take; with the bake beside them kbuild passes --jobs from the same rule with BAKE_PEAK_MB taken off first.
MEM_BUDGET_MB = 50 * 1024
MEM_SHARE = 0.8
COMPILE_JOB_MB = 768
LIFT_WORKER_MB = 1536


def enabled():
    v = os.environ.get(ENV, "").strip()
    return True if v == "1" else False if v == "0" else DEFAULT


def ram_mb():
    """(total MB, available MB) of this PC; (None, None) when unknown (not Windows, or the call failed)"""
    if sys.platform != "win32":
        return None, None
    import ctypes
    from ctypes import wintypes

    class MemStatus(ctypes.Structure):
        _fields_ = [("dwLength", wintypes.DWORD), ("dwMemoryLoad", wintypes.DWORD)] + \
                   [(n, ctypes.c_ulonglong) for n in ("total", "avail", "tpf", "apf", "tv", "av", "aev")]
    s = MemStatus()
    s.dwLength = ctypes.sizeof(s)
    if not ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(s)):
        return None, None
    return s.total >> 20, s.avail >> 20


# (s340 review A1) the overlap only pays when the build keeps most of its jobs: decided ONCE when the bake would start beside
# (decide); below MIN_TOTAL_MB of RAM, or when the reserve leaves compile under MIN_SHARE of the jobs it gets alone, the old order
# runs. Review math: a 16 GB PC with 10 GB free gets 10 compile jobs alone, 2 with the reserve (612 s compile -> 30-100 min, GUESS).
MIN_TOTAL_MB = 24 * 1024
MIN_SHARE = 0.75


def side_jobs(per_mb, total_mb, free_mb, cpus, reserve=None):
    """workers for a tool that starts while the bake runs beside it: the tools' own rule (the smaller of MEM_BUDGET, MEM_SHARE
    of the RAM and MEM_SHARE of the free memory, per_mb each, at most one per CPU, at least 1) with the bake's peak taken off the
    RAM and `reserve` (default the whole peak; 0 = the tool's own rule) off the free memory first. None when the memory is
    unknown (the tool then decides alone, as without the overlap)"""
    if total_mb is None or free_mb is None:
        return None
    reserve = BAKE_PEAK_MB if reserve is None else max(0, reserve)
    budget = min(MEM_BUDGET_MB, int(max(0, total_mb - (BAKE_PEAK_MB if reserve else 0)) * MEM_SHARE),
                 int(max(0, free_mb - reserve) * MEM_SHARE))
    return max(1, min(max(1, cpus), budget // per_mb))


def decide(ram=None, cpus=None):
    """(review A1) before the bake starts beside: -> (True, "") to overlap, or (False, the one "[overlap] off: ..." line)"""
    total, free = (ram or ram_mb)()
    cpus = cpus or os.cpu_count() or 1
    if total is None or free is None:
        return False, "[overlap] off: the free memory cannot be read here; the steps run in order"
    if total < MIN_TOTAL_MB:
        return False, "[overlap] off: %d MB of RAM (under %d MB); the steps run in order" % (total, MIN_TOTAL_MB)
    alone = side_jobs(COMPILE_JOB_MB, total, free, cpus, reserve=0)
    beside = side_jobs(COMPILE_JOB_MB, total, free, cpus)
    if beside < MIN_SHARE * alone:
        return False, ("[overlap] off: with %d MB kept for the KH2 bake the build would get %d of its %d jobs (%d MB free); the "
                       "steps run in order" % (BAKE_PEAK_MB, beside, alone, free))
    return True, ""


def tool_jobs(ctx, step, per_mb, ram=None, cpus=None):
    """-> ["--jobs", "N"] for lift / compile while the bake runs beside them (ctx.side), else [] (= the old arguments).
    (review A1) The free memory read now already lacks what the bake holds now: only the part of the peak the bake has not
    taken yet is kept (free when the bake started, ctx.bake_free0, minus free now = taken; GUESS: other programs' changes count
    as the bake's)."""
    if SIDE not in getattr(ctx, "side", ()):
        return []
    total, free = (ram or ram_mb)()
    free0 = getattr(ctx, "bake_free0", None)
    taken = max(0, free0 - free) if (free0 is not None and free is not None) else 0
    reserve = max(0, BAKE_PEAK_MB - taken)
    n = side_jobs(per_mb, total, free, cpus or os.cpu_count() or 1, reserve=reserve)
    if n is None:
        ctx.log("[overlap] %s: free memory unknown, %s picks its own jobs" % (step, step))
        return []
    ctx.log("[overlap] %s: %d jobs (%d MB free, %d MB of it kept for the KH2 bake beside it, which holds ~%d MB already)"
            % (step, n, free, reserve, taken))
    return ["--jobs", str(n)]


def _win_times(h):
    """(creation, exit) FILETIME ints of an open process handle; exit 0 while it runs"""
    import ctypes
    c, e, k, u = (ctypes.c_ulonglong() for _ in range(4))
    if not ctypes.WinDLL("kernel32").GetProcessTimes(ctypes.c_void_p(int(h)), ctypes.byref(c), ctypes.byref(e),
                                                       ctypes.byref(k), ctypes.byref(u)):
        return None
    return c.value, e.value


def _descendants(p):
    """(Windows) pids of every live process below the tool p, also when p has ended already (review A2: Windows keeps an
    orphan's parent pid). A process counts as a child only when it was created while its parent lived (no reused pid)."""
    import ctypes
    from ctypes import wintypes
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    k.OpenProcess.restype = wintypes.HANDLE
    k.CreateToolhelp32Snapshot.restype = wintypes.HANDLE

    class PE(ctypes.Structure):
        _fields_ = [("dwSize", wintypes.DWORD), ("cntUsage", wintypes.DWORD), ("th32ProcessID", wintypes.DWORD),
                    ("th32DefaultHeapID", ctypes.c_void_p), ("th32ModuleID", wintypes.DWORD), ("cntThreads", wintypes.DWORD),
                    ("th32ParentProcessID", wintypes.DWORD), ("pcPriClassBase", ctypes.c_long), ("dwFlags", wintypes.DWORD),
                    ("szExeFile", ctypes.c_wchar * 260)]
    snap = k.CreateToolhelp32Snapshot(2, 0)          # TH32CS_SNAPPROCESS
    if not snap or snap == wintypes.HANDLE(-1).value:
        return []
    kids = {}
    try:
        e = PE()
        e.dwSize = ctypes.sizeof(PE)
        ok = k.Process32FirstW(snap, ctypes.byref(e))
        while ok:
            kids.setdefault(e.th32ParentProcessID, []).append(e.th32ProcessID)
            ok = k.Process32NextW(snap, ctypes.byref(e))
    finally:
        k.CloseHandle(snap)

    def times(pid):
        h = k.OpenProcess(0x1000, False, pid)            # PROCESS_QUERY_LIMITED_INFORMATION
        if not h:
            return None
        try:
            return _win_times(h)
        finally:
            k.CloseHandle(h)
    root = _win_times(p._handle) if getattr(p, "_handle", None) else None
    if root is None:
        return []
    out, todo = [], [(p.pid, root)]
    while todo:
        pid, (c0, e0) = todo.pop()
        for kid in kids.get(pid, ()):
            if kid == pid or kid in out:
                continue
            t = times(kid)
            if t is None or t[0] < c0 or (e0 and t[0] > e0):
                continue                                  # created before its "parent", or after it ended: a reused pid
            out.append(kid)
            todo.append((kid, t))
    return out


def _terminate(pid):
    import ctypes
    from ctypes import wintypes
    k = ctypes.WinDLL("kernel32")
    k.OpenProcess.restype = wintypes.HANDLE
    h = k.OpenProcess(0x0001, False, pid)                # PROCESS_TERMINATE
    if not h:
        return False
    try:
        return bool(k.TerminateProcess(h, 1))
    finally:
        k.CloseHandle(h)


_JOBS = {}                 # (review A2) pid -> a job object holding that tool and every process it starts (track)
_JOBS_LOCK = threading.Lock()


def _k32():
    import ctypes
    from ctypes import wintypes
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    k.CreateJobObjectW.restype = wintypes.HANDLE
    k.CreateJobObjectW.argtypes = [ctypes.c_void_p, ctypes.c_wchar_p]
    k.AssignProcessToJobObject.argtypes = [wintypes.HANDLE, wintypes.HANDLE]
    k.TerminateJobObject.argtypes = [wintypes.HANDLE, wintypes.UINT]
    k.CloseHandle.argtypes = [wintypes.HANDLE]
    return k


def track(p):
    """(review A2) a tool started beside the bake goes into a job object of its own (nested in the installer's kill-on-close
    job): everything it starts is in it too, even below a process that ended, so kill_tree can end them all. -> True when held"""
    if sys.platform != "win32" or p is None or not getattr(p, "_handle", None):
        return False
    k = _k32()
    job = k.CreateJobObjectW(None, None)
    if not job:
        return False
    if not k.AssignProcessToJobObject(job, int(p._handle)):
        k.CloseHandle(job)
        return False
    with _JOBS_LOCK:
        _JOBS[p.pid] = job
    return True


def untrack(p):
    """the tool ended: let go of its job (no kill: KILL_ON_JOB_CLOSE is not set)"""
    with _JOBS_LOCK:
        job = _JOBS.pop(getattr(p, "pid", None), None)
        if job:
            _k32().CloseHandle(job)


def _kill_job(p):
    """-> True when p's job had live processes (they are ended)"""
    with _JOBS_LOCK:                                # (held: untrack must not close the handle meanwhile)
        job = _JOBS.get(p.pid)
        return bool(job) and _end_job(job)


def _end_job(job):
    import ctypes

    class Acct(ctypes.Structure):                   # JOBOBJECT_BASIC_ACCOUNTING_INFORMATION
        _fields_ = [("a", ctypes.c_longlong * 4), ("PageFaults", ctypes.c_ulong), ("Total", ctypes.c_ulong),
                    ("Active", ctypes.c_ulong), ("Terminated", ctypes.c_ulong)]
    k = ctypes.WinDLL("kernel32")
    info = Acct()
    if k.QueryInformationJobObject(ctypes.c_void_p(job), 1, ctypes.byref(info), ctypes.sizeof(info), None) \
            and info.Active == 0:
        return False
    return bool(_k32().TerminateJobObject(job, 1))


def kill_tree(p):
    """stop a tool and every process it started (Windows: taskkill /T /F, so the bake's recorders and sorabake do not run on
    alone), then p.kill(); (review A2) also when the tool itself has ended already: its children found by parent pid are
    ended one by one. -> True when anything was still running"""
    if p is None:
        return False
    alive = p.poll() is None
    if sys.platform == "win32" and p.pid in _JOBS:  # tracked (run_tool beside the bake): the job ends the whole tree
        return _kill_job(p)
    if sys.platform != "win32":
        if alive:
            try:
                p.kill()
            except OSError:
                pass
        return alive
    try:
        kids = _descendants(p)                       # before the kill: the tree as it is now
    except (OSError, AttributeError, ValueError):
        kids = []
    if not alive and not kids:
        return False
    if alive:
        exe = os.path.join(os.environ.get("SystemRoot", r"C:\Windows"), "System32", "taskkill.exe")
        try:
            subprocess.run([exe, "/T", "/F", "/PID", str(p.pid)], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                           stderr=subprocess.DEVNULL, timeout=30, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
        except (OSError, subprocess.SubprocessError):
            pass
        try:
            p.kill()
        except OSError:
            pass
    for pid in kids:
        _terminate(pid)
    return True


def active(ctx):
    """(review A2) True while ctx (the main line's or the bake's) runs inside an overlap: its stop flag is an AnyEvent"""
    return isinstance(getattr(ctx, "cancel", None), AnyEvent)


class AnyEvent:
    """a stop flag that is set when the player's (the installer's cancel event) or this branch's own is; set() sets the own"""

    def __init__(self, own, player):
        self.own, self.player = own, player

    def is_set(self):
        return self.own.is_set() or self.player.is_set()

    def set(self):
        self.own.set()

    def wait(self, timeout=None):
        end = None if timeout is None else time.time() + timeout
        while not self.is_set():
            if end is not None and time.time() >= end:
                return False
            time.sleep(0.05)
        return True


class Overlap:
    """the bake in a thread of its own (a shallow copy of the run's Ctx: its own tool slot `proc` and stop flag, the same record,
    log and progress), the main line goes on with ctx. run(fn, record) starts it; join(next step) waits for it (raises its
    error); fail(exc) is called with the main line's exception (stops the bake, raises the first error)."""

    POLL = 0.25
    FAIL_WAIT = 60.0      # (review A2) seconds fail() waits for a stopped bake before it reports the first error anyway

    def __init__(self, ctx, pid=SIDE):
        self.ctx, self.pid = ctx, pid
        self.player = ctx.cancel
        self.stop_side, self.stop_main = threading.Event(), threading.Event()
        self.bctx = copy.copy(ctx)
        self.bctx.proc = None
        self.bctx.cancel = AnyEvent(self.stop_side, self.player)
        self.lock = threading.Lock()
        self.err, self.first = None, None
        self.done, self.ended = threading.Event(), threading.Event()
        self.t0 = time.time()
        self.secs = None
        self.logged = set()

    def run(self, fn, record, ram=None):
        """record(bctx, res, t0) = kbuild's record write of the step (under its lock)"""
        self.ctx.bake_free0 = (ram or ram_mb)()[1]   # (review A1) free memory before the bake: tool_jobs counts what it took
        self.ctx.side.add(self.pid)
        self.ctx.cancel = AnyEvent(self.stop_main, self.player)
        self.ctx.log("[overlap] %s runs beside %s (on by default; %s=0 = one step at a time); the install waits for it before the first step that reads its files"
                     % (self.pid, ", ".join(BAKE_FREE), ENV))
        self.th = threading.Thread(target=self._side, args=(fn, record), name="overlap-" + self.pid, daemon=True)
        self.watch = threading.Thread(target=self._watch, name="overlap-watch", daemon=True)
        self.th.start()
        self.watch.start()
        return self

    def _side(self, fn, record):
        t0 = time.time()
        try:
            self.bctx.progress(self.pid, 0.0, "")
            res = fn(self.bctx) or {}
            record(self.bctx, res, t0)
            self.secs = time.time() - t0
            self.bctx.progress(self.pid, 1.0, "")
            self.ctx.log("[overlap] %s finished after %d s" % (self.pid, self.secs))
        except BaseException as e:          # noqa: BLE001 - handed to the main line (join / fail), never lost
            with self.lock:
                self.err = e
                if self.first is None:
                    self.first = "side"
            self.stop_main.set()             # the main line stops at its next check; the watcher kills its running tool
        finally:
            self.ctx.side.discard(self.pid)
            self.done.set()

    def _watch(self):
        """kills a stopped branch's tool tree; again every POLL while that tool is still in its slot (review A2: a python that
        ended first, its children still holding the output pipe). Runs on after _end until the bake's thread ended."""
        while not (self.ended.is_set() and self.done.is_set()):
            for stop, c in ((self.stop_side, self.bctx), (self.stop_main, self.ctx)):
                p = c.proc
                if p is not None and (stop.is_set() or self.player.is_set()) and kill_tree(p) and id(p) not in self.logged:
                    self.logged.add(id(p))
                    self.ctx.log("[overlap] stopped the running %s tool (pid %d) and what it started"
                                 % ("bake" if c is self.bctx else "build", p.pid))
            self.done.wait(self.POLL) if not self.done.is_set() else self.ended.wait(self.POLL)

    def _wait(self, limit=None):
        """-> True when the bake's thread ended (within limit seconds, None = no limit)"""
        end = None if limit is None else time.time() + limit
        while not self.done.wait(self.POLL):
            if end is not None and time.time() >= end:
                return False
        self.th.join()
        return True

    def _end(self):
        self.ended.set()
        if self.done.is_set():
            self.watch.join()
        self.ctx.cancel = self.player
        self.ctx.side.discard(self.pid)

    def join(self, nxt):
        """before step nxt (the first that may read the bake's files): wait for the bake; raise its error"""
        w0 = time.time()
        if not self.done.is_set():
            self.ctx.log("[overlap] waiting for %s before %s (%d s so far)" % (self.pid, nxt, w0 - self.t0))
            self.ctx.side.discard(self.pid)   # the page now shows the bake as the step that runs
        self._wait()
        self._end()
        if self.err is not None:
            raise self.err
        self.ctx.log("[overlap] %s joined before %s: it took %d s, the steps beside it then waited %d s"
                     % (self.pid, nxt, self.secs or 0, time.time() - w0))

    def fail(self, exc):
        """the main line raised exc: stop the bake, wait for it, raise the first error (the main line's, or the bake's when the
        main line only stopped because the bake had failed)"""
        with self.lock:
            if self.first is None:
                self.first = "main"
        self.stop_side.set()
        if not self._wait(self.FAIL_WAIT):            # (review A2) never hide the error behind a bake that does not stop
            self.ctx.log("[overlap] the KH2 bake did not stop within %d s; the error is shown now and its tools are still being "
                         "stopped" % self.FAIL_WAIT)
        self._end()
        if self.first == "side" and self.err is not None:
            raise self.err
        raise exc
