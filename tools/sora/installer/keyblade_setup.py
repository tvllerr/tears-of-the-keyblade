"""Tears of the Keyblade installer (Sora in Tears of the Kingdom, s319): a local web page in an Edge app window, like Legend of
Kairi's installer (its server, guards, lock and folder picker are reused here with Tears of the Keyblade's names).

  <TotK Recomp>/build-kit/python/pythonw.exe -c <RUN_SCRIPT> tools/installer/keyblade_setup.py [--root <install folder>]
        [--totk <TotK Recomp folder>] [--kh2 <KINGDOM HEARTS HD 1.5+2.5 ReMIX folder>] [--update <older install>] [--port N]
        [--serve] [--browser] [--sora <folder with Sora's files: dev shortcut only>]

(Install Tears of the Keyblade.cmd starts it through tools/installer/start.ps1, which finds the TotK Recomp install.)
- Serves ui/ on 127.0.0.1 (random port; a random token guards the API, only Host 127.0.0.1:<port> / localhost:<port>).
- The player picks two folders: their TotK Recomp install (release brand.UPSTREAM_RELEASE, game 1.4.3; found through TotK Recomp's
  own setup.json when it can be) and their KINGDOM HEARTS HD 1.5+2.5 ReMIX folder (Steam or Epic, found through Steam / the Epic
  launcher when it can be, like Legend of Kairi's installer: kh2find.py). Both are only read. No Legend of Kairi is needed.
- Install = kbuild.run_all in <root> (= this release folder): bake Sora's files from the player's own KINGDOM HEARTS (s320
  kh2bake), lift + compile our totk.exe with the player's build kit, copy the game's side files, write the launchers. Update =
  this release's files into the older folder first, then the same.
- --sora <folder> (dev shortcut only, never needed): copy Sora's files from a folder that has them instead of baking.
- Single player only. No network code at all except the update check of selfupdate.py (Update Tears of the Keyblade.bat, the
  GitHub downloads only: the Melty build has no self-updater, pkgkind.is_melty).
"""
import argparse
import collections
import hmac
import http.server
import json
import mimetypes
import os
import secrets
import shutil
import socketserver
import subprocess
import sys
import threading
import time
import urllib.parse

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import brand  # noqa: E402
import friends  # noqa: E402
import kbuild  # noqa: E402
import kgame  # noqa: E402
import kh2find  # noqa: E402
import kuninstall  # noqa: E402
import pkgkind  # noqa: E402  (s336 melty: the Melty build has no Update .bat)
import totkfind  # noqa: E402

UI = os.path.join(HERE, "ui")
WINDOW_TITLE = brand.WINDOW_TITLE
# what an update copies from the new release folder into the older install (the rest of that folder is the install's own)
RELEASE_ITEMS = ("manifest.json", "kit", "bin", os.path.join("tools", "installer"), os.path.join("tools", "kh2bake"), "LICENSES",
                 "THIRD_PARTY_NOTICES.md", "Install %s.cmd" % brand.NAME)


# ------------------------------------------------------------------------------------------------ folder picker (Windows)
def pick_folder(title, start=""):
    """the Windows folder picker (IFileOpenDialog, FOS_PICKFOLDERS) owned by our window; '' when cancelled"""
    import ctypes
    from ctypes import POINTER, byref, c_long, c_uint32, c_void_p, c_wchar_p, cast
    ole32, shell32, user32 = ctypes.windll.ole32, ctypes.windll.shell32, ctypes.windll.user32
    ole32.CoInitializeEx(None, 2)

    class GUID(ctypes.Structure):
        _fields_ = [("a", c_uint32), ("b", ctypes.c_uint16), ("c", ctypes.c_uint16), ("d", ctypes.c_ubyte * 8)]

    def guid(s):
        g = GUID()
        ole32.CLSIDFromString(c_wchar_p(s), byref(g))
        return g

    def call(obj, idx, *args, argtypes=()):
        vt = cast(obj, POINTER(POINTER(c_void_p)))[0]
        fn = ctypes.WINFUNCTYPE(c_long, c_void_p, *argtypes)(vt[idx])
        return fn(obj, *args) & 0xFFFFFFFF

    dlg = c_void_p()
    if ole32.CoCreateInstance(byref(guid("{DC1C5A9C-E88A-4dde-A5A1-60F82A20AEF7}")), None, 1,
                              byref(guid("{d57c7288-d4ad-4768-be02-9d969532d960}")), byref(dlg)) & 0xFFFFFFFF:
        raise OSError("folder dialog not available")
    try:
        opts = c_uint32()
        call(dlg, 10, byref(opts), argtypes=(POINTER(c_uint32),))
        call(dlg, 9, opts.value | 0x20 | 0x40 | 0x800, argtypes=(c_uint32,))     # PICKFOLDERS FORCEFILESYSTEM PATHMUSTEXIST
        call(dlg, 17, title, argtypes=(c_wchar_p,))
        if start and os.path.isdir(start):
            item = c_void_p()
            if not shell32.SHCreateItemFromParsingName(c_wchar_p(os.path.normpath(start)), None,
                                                       byref(guid("{43826d1e-e718-42ee-bc55-a1e261c37bfe}")), byref(item)):
                call(dlg, 12, item, argtypes=(c_void_p,))
                call(item, 2)
        owner = user32.FindWindowW(None, c_wchar_p(WINDOW_TITLE))
        hr = call(dlg, 3, owner or None, argtypes=(c_void_p,))
        if hr == 0x800704C7:        # cancelled
            return ""
        if hr:
            raise OSError("folder dialog failed (%08x)" % hr)
        res = c_void_p()
        hr = call(dlg, 20, byref(res), argtypes=(POINTER(c_void_p),))
        if hr or not res.value:
            raise OSError("folder dialog gave no result (%08x)" % hr)
        name = c_wchar_p()
        call(res, 5, 0x80058000, byref(name), argtypes=(c_uint32, POINTER(c_wchar_p)))     # SIGDN_FILESYSPATH
        out = name.value or ""
        ole32.CoTaskMemFree(name)
        call(res, 2)
        return out
    finally:
        call(dlg, 2)


# ------------------------------------------------------------------------------------------------ job object (Windows)
def make_job():
    """a job with KILL_ON_JOB_CLOSE: the build processes die with the installer (killed or crashed), so a later Install never
    races an orphaned build"""
    if sys.platform != "win32":
        return None
    import ctypes
    from ctypes import wintypes
    k32 = ctypes.windll.kernel32
    k32.CreateJobObjectW.restype = wintypes.HANDLE

    class BASIC(ctypes.Structure):
        _fields_ = [("a", ctypes.c_int64), ("b", ctypes.c_int64), ("LimitFlags", wintypes.DWORD), ("c", ctypes.c_size_t),
                    ("d", ctypes.c_size_t), ("e", wintypes.DWORD), ("f", ctypes.c_size_t), ("g", wintypes.DWORD), ("h", wintypes.DWORD)]

    class EXT(ctypes.Structure):
        _fields_ = [("basic", BASIC), ("io", ctypes.c_uint64 * 6), ("p1", ctypes.c_size_t), ("p2", ctypes.c_size_t),
                    ("p3", ctypes.c_size_t), ("p4", ctypes.c_size_t)]
    job = k32.CreateJobObjectW(None, None)
    if not job:
        return None
    info = EXT()
    info.basic.LimitFlags = 0x2000          # JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
    if not k32.SetInformationJobObject(wintypes.HANDLE(job), 9, ctypes.byref(info), ctypes.sizeof(info)):
        return None
    return job


def job_add(job, proc):
    if job and sys.platform == "win32":
        import ctypes
        from ctypes import wintypes
        ctypes.windll.kernel32.AssignProcessToJobObject(wintypes.HANDLE(job), wintypes.HANDLE(int(proc._handle)))


# ------------------------------------------------------------------------------------------------ state
class State:
    def __init__(self, a, runner=None):
        self.lock = threading.Lock()
        self.release = os.path.abspath(a.root)
        self.target = os.path.abspath(a.update) if getattr(a, "update", None) else self.release   # where the install runs
        self.manifest = totkfind._read_json(os.path.join(self.release, "manifest.json")) or {}
        self.version = str(self.manifest.get("version") or brand.DEFAULT_VERSION + "-dev")
        self.status = "setup"              # setup | running | done | failed | cancelled | removed
        self.mode = "update" if self.target != self.release else "install"
        self.totk = {"path": "", "ok": False, "msg": "", "auto": False}
        self.kh2 = {"path": "", "ok": False, "msg": "", "auto": False, "build": ""}
        self.sora_dev = os.path.abspath(a.sora) if getattr(a, "sora", None) else ""     # dev shortcut (--sora) only
        self.log, self.seq = collections.deque(maxlen=800), 0
        self.prog = {k: 0.0 for k, _ in kbuild.PHASES}
        self.pstate = {k: "wait" for k, _ in kbuild.PHASES}
        self.now = ""
        self.side, self.side_now, self.main_now = set(), {}, ""   # (s340 overlap) progress: kbuild Ctx.side + the texts of both
        self.t0 = self.t1 = None
        self.error = ""
        self.cancel_ev = threading.Event()
        self.thread = None
        self.runner = runner
        self.job = make_job()
        self.pick_lock = threading.Lock()
        self.desktop_dir = ""              # tests only: where /api/shortcut puts the .lnk instead of the real Desktop
        self.choices_file = os.path.join(self.release, brand.UI_STATE, "choices.json")
        prev = totkfind._read_json(self.choices_file) or {}
        friends.init_state(self, prev)      # (s328 tinvite) the Invite friends box (the multiplayer download only)
        rec = kbuild.read_record(self.target)
        self.installed = bool(rec.get("done"))     # (the page polls: the record is read here and after a run, never per poll)
        self.need_gb = self.need_now()
        t = getattr(a, "totk", None) or rec.get("totk") or prev.get("totk") or totkfind.recent_totk()
        self.set_totk(t or "", auto=not (getattr(a, "totk", None) or rec.get("totk") or prev.get("totk")))
        k = getattr(a, "kh2", None) or rec.get("kh2") or prev.get("kh2") or kh2find.find_kh2()
        self.set_kh2(k or "", auto=not (getattr(a, "kh2", None) or rec.get("kh2") or prev.get("kh2")))
        if self.sora_dev:
            ok, msg, _ = totkfind.check_sora(self.sora_dev)
            self.add_log("[installer] dev: Sora's files are copied from %s (%s), not baked" % (self.sora_dev, msg))
        if rec.get("done") and self.mode == "install":
            self.add_log("[installer] this folder is installed already (%s); Install again checks it and rebuilds what changed"
                         % rec.get("version", "?"))

    def need_now(self):
        """(s320 tester) the check step's own space limit (kbuild.need_gb: + the bake while sora-data is not baked), read here
        and after a run, never per poll"""
        try:
            return round(kbuild.need_gb(kbuild.Ctx(self.target, "", "", release=self.release, sora=self.sora_dev)), 1)
        except OSError:
            return kbuild.NEED_GB

    def add_log(self, line):
        with self.lock:
            self.seq += 1
            self.log.append((self.seq, line))

    def set_totk(self, p, auto=False):
        ok, msg, _ = totkfind.check_totk(p, self.target) if p else (False, "", {})
        self.totk = {"path": p, "ok": ok, "msg": msg, "auto": bool(auto and ok)}

    def set_kh2(self, p, auto=False):
        ok, msg, info = kh2find.check_kh2(p) if p else (False, "", {})
        self.kh2 = {"path": p, "ok": ok, "msg": msg, "auto": bool(auto and ok), "build": info.get("build", "")}

    def kh2_ready(self):
        """the KINGDOM HEARTS folder is good (or the dev shortcut has Sora's files)"""
        return self.kh2["ok"] or bool(self.sora_dev and totkfind.check_sora(self.sora_dev)[0])

    def save_choices(self):
        try:
            os.makedirs(os.path.dirname(self.choices_file), exist_ok=True)
            with open(self.choices_file, "w", encoding="utf-8", newline="\n") as f:
                ch = {"totk": self.totk["path"], "kh2": self.kh2["path"]}
                if friends.friends_for_choices(self) is not None:
                    ch["friends"] = friends.friends_for_choices(self)
                json.dump(ch, f)
        except OSError:
            pass

    def snapshot(self, since=0):
        with self.lock:
            lines = [l for s, l in self.log if s > since]
            tot = sum(kbuild.WEIGHT.values())
            frac = sum(kbuild.WEIGHT[k] * self.prog[k] for k, _ in kbuild.PHASES) / tot
            el = (time.time() - self.t0) if self.t0 and self.status == "running" else ((self.t1 - self.t0) if self.t0 and self.t1 else 0)
            return {"name": brand.NAME, "version": self.version, "status": self.status, "mode": self.mode, "root": self.target,
                    "release": self.release, "totk": self.totk, "kh2": self.kh2, "dev_sora": self.sora_dev,
                    "upstream": brand.UPSTREAM_RELEASE,
                    "game": brand.GAME_VERSION, "phases": [{"key": k, "label": l, "state": self.pstate[k], "frac": round(self.prog[k], 3)}
                                                          for k, l in kbuild.PHASES],
                    "frac": round(frac, 4), "now": self.now, "elapsed": round(el), "error": self.error, "seq": self.seq,
                    "lines": lines, "installed": self.installed, "multiplayer": self.multiplayer,
                    "updater": pkgkind.updater(self.manifest),     # (s336 melty) "" = the Melty build: the done screen names no Update .bat
                    "friends": friends.friends_summary(self),
                    "free_gb": round(totkfind.free_gb(self.target), 1), "need_gb": self.need_gb}

    # -------------------------------------------------------------------------------------------- the run
    def progress(self, phase, frac, text):
        side = getattr(self, "side", None) or ()      # (s340 overlap) kbuild's Ctx.side: steps running beside the main line
        with self.lock:
            for k, _ in kbuild.PHASES:          # every phase before this one is done
                if k == phase:
                    break
                if self.pstate[k] != "done" and k not in side:
                    self.pstate[k], self.prog[k] = "done", 1.0
            self.prog[phase] = max(0.0, min(1.0, frac))
            self.pstate[phase] = "done" if frac >= 1.0 else "run"
            lbl = dict(kbuild.PHASES)[phase]
            if not side and not self.side_now:
                self.now = self.main_now = lbl + (" - " + text if text else "")
                return
            # (s340 overlap) two steps at once: the main line's text + "at the same time: <the bake's>"
            if phase in side:
                if frac >= 1.0:
                    self.side_now.pop(phase, None)
                else:
                    self.side_now[phase] = lbl + (" - " + text if text else "")
            else:
                self.side_now.pop(phase, None)
                self.main_now = lbl + (" - " + text if text else "")
            also = [t for k, t in self.side_now.items() if k in side]
            if not also:
                self.side_now.clear()
            self.now = self.main_now + ("  +  at the same time: " + "; ".join(also) if also else "")

    def start(self):
        with self.lock:
            if self.status == "running":
                return "the install is running already"
            if not (self.totk["ok"] and self.kh2_ready()):
                return "Choose your TotK Recomp folder and your KINGDOM HEARTS HD 1.5+2.5 ReMIX folder first."
            self.status, self.error = "running", ""
            self.t0, self.t1 = time.time(), None
            self.cancel_ev = threading.Event()
            self.prog = {k: 0.0 for k, _ in kbuild.PHASES}
            self.pstate = {k: "wait" for k, _ in kbuild.PHASES}
            self.side, self.side_now, self.main_now = set(), {}, ""
        self.save_choices()
        self.thread = threading.Thread(target=self._run, daemon=True)
        self.thread.start()
        return ""

    def _runner(self, ctx, step, script, args, parse=None, **kw):
        """kbuild.run_tool, with each build process put into our kill-on-close job"""
        if self.runner:
            return self.runner(ctx, step, script, args, parse, **kw)
        ctx.on_proc = lambda p: job_add(self.job, p)
        self.ctx = ctx
        return kbuild.run_tool(ctx, step, script, args, parse, **kw)

    def _run(self):
        try:
            if self.mode == "update":
                self.add_log("[update] bringing %s up to %s" % (self.target, self.version))
                apply_release(self.release, self.target, self.add_log)
            ctx = kbuild.Ctx(self.target, self.totk["path"], self.kh2["path"], log=self.add_log, progress=self.progress,
                             cancel=self.cancel_ev, runner=self._runner, sora=self.sora_dev)
            ctx.friends = dict(self.friends, now=self.friends_now)     # (s328 tinvite) kbuild's launcher step: kgame.write_launchers(friends=)
            self.side = ctx.side                # (s340 overlap) progress() reads which steps run beside the main line
            kbuild.run_all(ctx)
            self._finish(status="done", installed=True, now="%s is ready" % brand.NAME)
            friends.flush_friends(self)         # (review328g L7) a Save sent during the run: the launcher gets it too
            self.add_log("[installer] done")
        except kbuild.Cancelled:
            self._finish(status="cancelled", now="Stopped. Press Install to carry on where it stopped.")
            self.add_log("[installer] stopped")
            friends.flush_friends(self)
        except (kbuild.InstallError, OSError, RuntimeError) as e:
            self._finish(status="failed", error=str(e))
            self.add_log("[installer] FAILED: %s" % e)
            friends.flush_friends(self)
        except Exception as e:  # noqa: BLE001 - shown to the player, never a silent end
            import traceback
            self.add_log(traceback.format_exc())
            self._finish(status="failed", error="Something unexpected went wrong: %s" % e)

    def _finish(self, **fields):
        """(s339 tflaky) the end of a run: need_gb + t1 + the end status are published in ONE step. Before, status went to
        "done" first and the finally block refreshed need_gb / t1 afterwards, so a page poll in between saw "done" with the
        old space number (17.5 GB) and elapsed 0"""
        try:                            # the disk walk happens before the lock, never while the status says done
            need = self.need_now()
        except Exception:               # noqa: BLE001 (main s339) never leave the page on "running": the end status comes first
            need = kbuild.NEED_GB
        with self.lock:
            self.need_gb, self.t1 = need, time.time()
            for k, v in fields.items():
                setattr(self, k, v)

    def cancel(self):
        self.cancel_ev.set()
        c = getattr(self, "ctx", None)
        p = getattr(c, "proc", None)
        if p is not None:
            if kbuild.overlap.active(c):    # (s340 review A2) beside the KH2 bake: the whole tool tree (overlap.kill_tree)
                kbuild.overlap.kill_tree(p)
                return
            try:
                p.kill()            # a quiet build step stops now, not at its next output line
            except OSError:
                pass

    def uninstall(self, delete_saves):
        with self.lock:
            if self.status == "running":
                return {"error": "the install is running"}
        try:
            n = kuninstall.uninstall(self.target, bool(delete_saves), self.add_log,
                                     desktop=(os.path.join(self.desktop_dir, brand.SHORTCUT) if self.desktop_dir else None))
        except (RuntimeError, OSError) as e:
            return {"error": str(e)}
        with self.lock:
            self.status, self.installed = "removed", False
            self.prog = {k: 0.0 for k, _ in kbuild.PHASES}
            self.pstate = {k: "wait" for k, _ in kbuild.PHASES}
        return {"removed": len(n)}


def apply_release(new, root, log=print):
    """an update: this release's own files (RELEASE_ITEMS) replace the older install's; everything else there stays"""
    m = totkfind._read_json(os.path.join(root, "manifest.json")) or {}
    if m.get("release") != brand.APP_ID:
        raise kbuild.InstallError("%s is not a %s folder." % (root, brand.NAME))
    g = kbuild.Guard(root)
    for item in RELEASE_ITEMS:
        src, dst = os.path.join(new, item), g.path(item)
        if not os.path.exists(src):
            continue
        if os.path.isdir(src):
            tmp = dst + ".new"
            shutil.rmtree(tmp, ignore_errors=True)
            shutil.copytree(src, tmp, ignore=shutil.ignore_patterns("__pycache__"))
            if os.path.isdir(dst):
                old = dst + ".old"
                shutil.rmtree(old, ignore_errors=True)
                os.replace(dst, old)
                os.replace(tmp, dst)
                shutil.rmtree(old, ignore_errors=True)
            else:
                os.replace(tmp, dst)
        else:
            shutil.copy2(src, dst + ".new")
            os.replace(dst + ".new", dst)
    log("[update] release files copied: %s" % ", ".join(RELEASE_ITEMS))


# ------------------------------------------------------------------------------------------------ server
def make_handler(st, token):
    class H(http.server.BaseHTTPRequestHandler):
        def log_message(self, *a):
            pass

        def _send(self, code, body, ctype="application/json"):
            b = body if isinstance(body, bytes) else json.dumps(body).encode()
            self.send_response(code)
            self.send_header("Content-Type", ctype)
            self.send_header("Content-Length", str(len(b)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(b)

        def _host_ok(self):
            """only 127.0.0.1:<port> / localhost:<port> as Host (a DNS-rebinding page gets 403, also for the static files)"""
            port = self.server.server_address[1]
            h = (self.headers.get("Host") or "").strip().lower()
            return h in ("127.0.0.1:%d" % port, "localhost:%d" % port)

        def _tok_ok(self):
            return hmac.compare_digest((self.headers.get("X-Token") or "").encode("utf-8", "replace"), token.encode("utf-8"))

        def do_GET(self):
            if not self._host_ok():
                return self._send(403, {"error": "host"})
            u = urllib.parse.urlparse(self.path)
            if u.path.startswith("/api/"):
                if not self._tok_ok():
                    return self._send(403, {"error": "token"})
                if u.path == "/api/state":
                    q = urllib.parse.parse_qs(u.query)
                    try:
                        since = int(q.get("since", ["0"])[0])
                    except ValueError:
                        since = 0
                    return self._send(200, st.snapshot(since))
                if u.path == "/api/friends":    # (s328 tinvite) the Invite friends box
                    return self._send(200, friends.friends_view(st))
                return self._send(404, {"error": "no such api"})
            rel = "index.html" if u.path in ("/", "") else u.path.lstrip("/")
            p = os.path.normpath(os.path.join(UI, rel))
            if os.path.commonpath([p, UI]) != UI or not os.path.isfile(p):
                return self._send(404, b"not found", "text/plain")
            ctype = mimetypes.guess_type(p)[0] or "application/octet-stream"
            if p.endswith(".js"):
                ctype = "text/javascript"
            self._send(200, open(p, "rb").read(), ctype)

        def do_POST(self):
            if not self._host_ok():
                return self._send(403, {"error": "host"})
            if not self._tok_ok():
                return self._send(403, {"error": "token"})
            n = int(self.headers.get("Content-Length") or 0)
            try:
                body = json.loads(self.rfile.read(min(n, 1 << 16)) or b"{}")
            except ValueError:
                body = {}
            if not isinstance(body, dict):
                body = {}
            u = urllib.parse.urlparse(self.path).path
            if u == "/api/pick":
                what = body.get("what")
                if what not in ("totk", "kh2"):
                    return self._send(200, {"error": "nothing to pick"})
                cur = (st.totk if what == "totk" else st.kh2)["path"]
                if not st.pick_lock.acquire(blocking=False):
                    return self._send(200, {"picked": ""})     # a picker is open already
                try:
                    p = pick_folder("Choose your TotK Recomp folder (the one with totk.exe)" if what == "totk" else
                                    "Choose your KINGDOM HEARTS HD 1.5+2.5 ReMIX folder (Sora is baked from it)", cur)
                except OSError as e:
                    return self._send(200, {"error": str(e)})
                finally:
                    st.pick_lock.release()
                if p:
                    with st.lock:
                        if st.status == "running":
                            return self._send(200, {"error": "the install is running"})
                    (st.set_totk if what == "totk" else st.set_kh2)(p)
                    st.save_choices()
                return self._send(200, {"picked": p})
            if u == "/api/install":
                return self._send(200, {"error": st.start()})
            if u == "/api/cancel":
                st.cancel()
                return self._send(200, {})
            if u == "/api/open":
                what = body.get("what")
                p = {"log": os.path.join(st.target, brand.BUILD_CACHE, "logs"), "root": st.target,
                     "licenses": os.path.join(st.release, "LICENSES")}.get(what)
                if what == "log" and p and not os.path.isdir(p):
                    p = st.target
                if not p or not os.path.exists(p):
                    return self._send(200, {"error": "That folder does not exist yet:\n%s" % (p or what)})
                if sys.platform == "win32":
                    os.startfile(os.path.normpath(p))  # noqa: S606 - one of our own folders in Explorer
                return self._send(200, {})
            if u == "/api/play":            # fixed path, only after a finished install; no request field is used
                if body.get("multi") is True and not st.multiplayer:
                    return self._send(200, {"error": friends.NO_MULTI})
                if st.status != "done":
                    return self._send(200, {"error": "The install is not finished yet."})
                return self._send(200, kgame.play(st.target, multi=body.get("multi") is True))
            if u == "/api/shortcut":
                if body.get("multi") is True and not st.multiplayer:
                    return self._send(200, {"error": friends.NO_MULTI})
                if st.status != "done":
                    return self._send(200, {"error": "The install is not finished yet."})
                try:
                    p = kgame.desktop_shortcut(st.target, st.desktop_dir, multi=body.get("multi") is True)
                except RuntimeError as e:
                    return self._send(200, {"error": str(e)})
                st.add_log("[installer] desktop shortcut: %s" % p)
                return self._send(200, {"ok": True})
            if u == "/api/friends":     # (s328 tinvite) the Invite friends box: checked here, written only into the fixed launcher path
                return self._send(200, friends.friends_save(st, body))
            if u == "/api/friends/key":
                return self._send(200, {"error": friends.NO_MULTI} if not st.multiplayer else {"key": friends.make_room_key()})
            if u == "/api/uninstall":
                return self._send(200, st.uninstall(body.get("saves") is True))
            return self._send(404, {"error": "no such api"})
    return H


class Server(socketserver.ThreadingMixIn, http.server.HTTPServer):
    daemon_threads = True


# ------------------------------------------------------------------------------------------------ one installer per folder
def _lock_live(pid, lp):
    """True when the installer that wrote lock file lp (its pid) still runs: a python process that started before the lock was
    written (Legend of Kairi's s183 / s257 rules: a reused pid, a service or a non-python never holds the lock)"""
    if pid <= 0:
        return False
    if sys.platform != "win32":
        try:
            os.kill(pid, 0)
            return True
        except OSError:
            return False
    import ctypes
    from ctypes import wintypes
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    k.OpenProcess.restype = wintypes.HANDLE
    h = k.OpenProcess(0x1000, False, pid)
    if not h:
        return False
    h = wintypes.HANDLE(h)
    try:
        code = wintypes.DWORD()
        if not k.GetExitCodeProcess(h, ctypes.byref(code)) or code.value != 259:      # STILL_ACTIVE
            return False
        buf, n = ctypes.create_unicode_buffer(1024), wintypes.DWORD(1024)
        if k.QueryFullProcessImageNameW(h, 0, buf, ctypes.byref(n)) and not os.path.basename(buf.value).lower().startswith("python"):
            return False
        ft = [wintypes.FILETIME() for _ in range(4)]
        if k.GetProcessTimes(h, *[ctypes.byref(f) for f in ft]):
            born = (ft[0].dwHighDateTime << 32) | ft[0].dwLowDateTime
            try:
                written = os.stat(lp).st_mtime_ns // 100 + 116444736000000000
            except OSError:
                return True
            if born > written + 50000000:
                return False
        return True
    finally:
        k.CloseHandle(h)


def acquire_lock(root):
    d = os.path.join(root, brand.UI_STATE)
    os.makedirs(d, exist_ok=True)
    lp = os.path.join(d, "lock")
    for _ in range(3):
        try:
            fd = os.open(lp, os.O_CREAT | os.O_EXCL | os.O_WRONLY)
        except FileExistsError:
            try:
                pid = int(open(lp).read().strip() or 0)
            except (OSError, ValueError):
                pid = 0
            if pid and pid != os.getpid() and _lock_live(pid, lp):
                return False
            try:
                os.remove(lp)
            except OSError:
                pass
            continue
        os.write(fd, str(os.getpid()).encode())
        os.close(fd)
        import atexit
        atexit.register(release_lock, lp)
        return True
    return False


def update_folder_problem(p):
    """(s320 rev3 N5) "" when p is a Tears of the Keyblade install --update may write into, else why not (plain words).
    Same test as kuninstall.uninstall: never a TotK Recomp folder, our manifest.json AND our install record."""
    if os.path.exists(os.path.join(p, "totk-install.json")):
        return "It is a TotK Recomp folder (it has totk-install.json), not a %s install." % brand.NAME
    m = totkfind._read_json(os.path.join(p, "manifest.json")) or {}
    if not isinstance(m, dict) or m.get("release") != brand.APP_ID:
        return "It is not a %s folder (no manifest.json of it)." % brand.NAME
    rec = kbuild.read_record(p)
    if not isinstance(rec, dict) or rec.get("release") != brand.APP_ID:
        return "%s was never installed there (no %s)." % (brand.NAME, brand.RECORD)
    return ""


def release_lock(lp):
    try:
        if int(open(lp).read().strip() or 0) == os.getpid():
            os.remove(lp)
    except (OSError, ValueError):
        pass


def front_window():
    if sys.platform == "win32":
        import ctypes
        h = ctypes.windll.user32.FindWindowW(None, WINDOW_TITLE)
        if h:
            ctypes.windll.user32.ShowWindow(h, 9)
            ctypes.windll.user32.SetForegroundWindow(h)


def message_box(text):
    print(text, flush=True)
    if sys.platform == "win32":
        import ctypes
        ctypes.windll.user32.MessageBoxW(None, text, WINDOW_TITLE, 0x10)


def find_edge():
    for base in (os.environ.get("ProgramFiles(x86)"), os.environ.get("ProgramFiles"), os.environ.get("LOCALAPPDATA")):
        if base:
            p = os.path.join(base, "Microsoft", "Edge", "Application", "msedge.exe")
            if os.path.isfile(p):
                return p
    return ""


def show_window(st, url):
    """a locked-down Edge app window (own profile in .installer-ui, InPrivate, no extensions / sync). Returns after it closed;
    False when Edge is not there. (Legend of Kairi's WebView2 host program is not reused: it needs a .NET runtime this release
    does not carry.)"""
    edge = find_edge()
    if not edge:
        return False
    prof = os.path.join(st.release, brand.UI_STATE, "edge")
    subprocess.run([edge, "--app=" + url, "--user-data-dir=" + prof, "--inprivate", "--disable-extensions", "--disable-sync",
                    "--no-first-run", "--no-default-browser-check", "--window-size=1280,760", "--disable-features=Translate",
                    "--hide-crash-restore-bubble", "--disable-background-networking", "--disable-default-apps"])
    return True


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=os.path.normpath(os.path.join(HERE, "..", "..")))
    ap.add_argument("--totk", help="the TotK Recomp install folder (else: the last choice, or TotK Recomp's own setup.json)")
    ap.add_argument("--kh2", help="the KINGDOM HEARTS HD 1.5+2.5 ReMIX folder, Steam or Epic (else: the last choice, or found "
                                  "through Steam / the Epic launcher)")
    ap.add_argument("--sora", help="DEV SHORTCUT, never needed: a folder that has Sora's files (sora_model.bin ...): copied "
                                   "instead of baked from KINGDOM HEARTS")
    ap.add_argument("--update", help="the older Tears of the Keyblade folder to update (the GitHub downloads' selfupdate.py passes it)")
    ap.add_argument("--totk-python", help="(the GitHub downloads' selfupdate.py) the python that started it; informational")
    ap.add_argument("--port", type=int, default=0)
    ap.add_argument("--browser", action="store_true", help="dev: open in the default browser, serve until Ctrl+C")
    ap.add_argument("--serve", action="store_true", help="dev / screenshots: only serve (print the URL), until Ctrl+C")
    a = ap.parse_args(argv)
    root = os.path.abspath(a.root)
    if not root.isascii():
        message_box("The folder this is in has letters in its name that the build tools cannot handle:\n\n%s\n\nMove the whole "
                    "%s folder to a path with plain letters only, for example C:\\Games\\%s, and start the installer from there."
                    % (root, brand.NAME, brand.NAME))
        return 1
    # (s319 rev2 N4) the lock sits in the folder the install writes: with --update that is the older install, so two
    # updaters of one folder (or an update + an install there) cannot run together
    target = os.path.abspath(a.update) if a.update else root
    if a.update and not os.path.isdir(target):
        message_box("The folder to update does not exist:\n\n%s" % target)
        return 1
    why = update_folder_problem(target) if a.update else ""
    if why:                     # (s320 rev3 N5) before the lock: nothing is written into a folder that is not ours
        message_box("This folder cannot be updated:\n\n%s\n\n%s" % (target, why))
        return 1
    if not acquire_lock(target):
        front_window()
        print("installer: another installer is already running on this folder", flush=True)
        return 0
    st = State(a)
    token = secrets.token_urlsafe(18)
    srv = Server(("127.0.0.1", a.port), make_handler(st, token))
    url = "http://127.0.0.1:%d/?t=%s" % (srv.server_address[1], token)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    print("installer: %s (root %s)" % (url, st.target), flush=True)
    shown = False
    if not (a.browser or a.serve):
        shown = show_window(st, url)
    if not shown:
        if not a.serve:
            import webbrowser
            webbrowser.open(url)
        try:
            while True:
                time.sleep(3600)
        except KeyboardInterrupt:
            pass
    st.cancel()
    srv.shutdown()
    return 0


if __name__ == "__main__":
    sys.exit(main())
