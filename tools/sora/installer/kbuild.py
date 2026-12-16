"""Tears of the Keyblade: the install steps (s319). Everything is written inside the install folder (root); the TotK Recomp
install and the player's KINGDOM HEARTS folder are only read (Guard refuses any other write, and the folders may not nest).

  check    the TotK Recomp install + the KINGDOM HEARTS folder are (still) good, free space, our totk.exe is not running
  sora     (s320 kh2bake) BAKE every Sora file the mod reads from the player's own KINGDOM HEARTS HD 1.5+2.5 ReMIX (Steam or
           Epic) into <root>/sora-data, the way Legend of Kairi's installer does (tools/kh2bake: a copy of its sorabuild, run
           with the release's kit/kh2 = its kit; work files in <root>/build-cache/kh2bake/work). Every file is then checked
           (the game's own load checks) and compared with the release's pins (tools/kh2bake/expect.json). No Legend of Kairi
           needed. Dev shortcut only (--sora <folder>): copy the files from a folder that has them instead of baking.
           (s340 overlap, ON by default since s343; TOK_OVERLAP=0 = off) runs the bake beside lift ... worldobj and waits for it before logo
           (overlap.py: which steps, the RAM rule, failures, stops).
  lift     recomp/gen.py of OUR kit (TotK Recomp's lifter + Sora's patch site in patches-v143.txt) lifts the player's exefs
           into <root>/build-cache/gen (a re-run lifts only the chunks whose inputs changed)
  compile  tools/build_game.py of OUR kit compiles that C with the player's build kit (clang, deps, ninja, PGO profile: only
           read) and links it against OUR runtime library (libtotkrt.a with Sora's draw pass, built when the release is made)
           into <root>/build-cache/build; totk.exe + romfs-index.bin are then moved into <root>
  game     copy what totk.exe needs beside itself from the TotK install (DLLs, the shader translator and caches, the UI
           patch folders) + sora_mod.dll of the release; totk.ini and profile/ (saves) only the first time
  prompts  (s320 prompts) TotK's button prompts for the KH2 / Legend of Kairi pad layout (TOTK_SORA_LAYOUT, on by default):
           OUR kit's tools/make_romfs_patches.py --prompts kh2 | kh2-xbox | kh2-playstation draws them from the player's own
           romfs into <root>/romfs-patches-kh2[-xbox|-playstation] (the fonts of the last two are linked from the copied
           romfs-patches-xbox / -playstation: the same bytes). totk.exe loads the one for the prompts setting in place of
           the upstream folder (runtime/sora_prompts.h); a style that cannot be made is logged and the game keeps the
           upstream prompts for it (as TotK Recomp's own setup treats its prompt folders). 16:9 only for now.
  shrines  (s320 shrines) where TotK's 152 shrine doors are, read from the player's own romfs (shrines.py, in this process,
           ~3 s) into <root>/sora-data/world/totk_shrines.txt: Tears' KH2 save points stand beside them
           (tools/sora/driver/sora_totk_savept.h). A failure is logged and the install goes on (the save points then stay
           at the 4 Great Sky Island shrines); the next Install tries again.
  chests   (s320 chestabil) TotK's 1406 field chests (their instance hashes = GameData Bool64bitKey keys), read from the
           player's own romfs (chests.py, in this process, ~7 s) into <root>/sora-data/world/totk_chests.txt: Tears' chests
           teach KH2 abilities as Legend of Kairi's do (tools/sora/driver/sora_totk_chestabil.h). A failure is logged and
           the install goes on (no chest is counted then); the next Install tries again.
  gear     (s321 gear) Link's TotK weapons, shields, armour and Fuse materials (attack, guard, defense, durability, the blade's
           length, the English names), read from the player's own romfs (gear.py, in this process, ~3 s) into
           <root>/sora-data/world/totk_gear.txt: the KH2 Equipment page's Armor / Shield rows and TotK Weapons tab and the
           weapon Sora swings (tools/sora/driver/sora_totk_gear.h). A failure is logged and the install goes on (the gear then
           stays off in game, logged); the next Install tries again.
  updrafts (s322 updraft) TotK's 126 updraft columns (actors AscendingCurrent*, their WindSpeed), read from the player's own
           romfs (updrafts.py, in this process, ~2 s) into <root>/sora-data/world/totk_updrafts.txt (Legend of Kairi's
           "updrafts v1" file): they lift Sora's KH2 glide as LoK's do (tools/sora/driver/sora_totk_updraft.h). A failure
           is logged and the install goes on (no column lifts then; pots on fire still do); the next Install tries again.
  enemies  (s323 worldlv) TotK's enemies (life, DangerLevel, EnemyClass, English name), read from the player's own romfs
           (enemies.py, in this process, ~2 s) into <root>/sora-data/world/totk_enemies.txt ("TKEN 1"): each enemy's KH2
           level / HP% / EXP and the big ones' KH2 boss rows by Legend of Kairi's rules (tools/sora/driver/sora_totk_worldlv.h).
           A failure is logged and the install goes on (every enemy then takes its level from its life, as before); the
           next Install tries again.
  worldobj (s323 worldobj) TotK's world objects the Keyblade breaks, fells, chops, sets off or flips (crates, pots, ore,
           trees, trunks, explosive barrels, hit switches: life + damage rates), read from the player's own romfs
           (worldobj.py, in this process, ~2 s) into <root>/sora-data/world/totk_worldobj.txt ("TKWO 1"), for Legend of
           Kairi's rules (tools/sora/driver/sora_totk_world.h). A failure is logged and the install goes on (the Keyblade
           then passes through those objects, as before); the next Install tries again.
  finish   the launchers (Play / Update / Uninstall), the shortcut in the folder, the record

The release has no game code or data: like TotK Recomp's own setup, the game is built on the player's PC from their files.
Every step records a key of its inputs in <root>/keyblade-install.json; a re-run (an update, or a stopped install) skips a step
whose key and outputs are unchanged.
"""
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import threading
import time

import brand
import chests
import gear
import kgame
import kh2find
import logo
import overlap
import pkgkind
import heartless
import shrines
import totkfind
import updrafts
import enemies
import worldobj

HERE = os.path.dirname(os.path.abspath(__file__))
RELEASE = os.path.normpath(os.path.join(HERE, "..", ".."))   # the unpacked release folder (= the install folder)
PHASES = [("check", "Check your TotK Recomp and KINGDOM HEARTS"),
          ("sora", "Bake Sora from your KINGDOM HEARTS files"),
          ("lift", "Turn TotK's code into C with Sora's hook"),
          ("compile", "Build totk.exe with Sora"),
          ("game", "Copy your TotK settings, shaders and saves"),
          ("prompts", "Draw the button prompts for KH2's buttons"),
          ("shrines", "Find TotK's shrines for the save points"),
          ("chests", "Find TotK's treasure chests for Sora's abilities"),
          ("gear", "Read TotK's weapons, shields and armor"),
          ("updrafts", "Find TotK's updrafts for Sora's glide"),
          ("enemies", "Read TotK's enemies for their KH levels"),
          ("worldobj", "Read TotK's crates, trees and barrels for the Keyblade"),
          ("finish", "Make the launcher and shortcut")]
# (s320 tester) the share of the install's time, measured in a real install from the tester zip (dev PC, Steam KH2, below-
# normal priority, 29.0 min): bake 980 s, lift 140 s, compile 612 s, check + copies + launchers ~10 s (copies: same drive);
# (s320 main, prompts merge) prompts ~2 min (3 styles in parallel, prompts helper) -> about 3 of ~100
WEIGHT = {"check": 1, "sora": 53, "lift": 8, "compile": 33, "game": 2, "prompts": 3, "shrines": 1, "chests": 1, "gear": 1, "updrafts": 1, "enemies": 1, "worldobj": 1, "finish": 1}
# (s320 shrines: ~3 s measured on the dev PC, 76726 map units read; s320 chestabil: chests ~7 s, 137444 Banc units)
# (s321 gear: ~3 s on the dev PC, 1662 actor packs read; s322 updrafts: ~2 s, 25 map units with a column; s323 enemies: ~2 s,
# 4865 actor packs read, 270 rows; s323 worldobj: ~2 s, 13610 actor packs read, 264 rows)
NEED_GB = 6.5          # gen (~1 GB) + objects (~0.6 GB) + totk.exe (0.25 GB) + the copies (~2.2 GB) + sora-data (~0.41 GB:
                       # model 7 MB + pose 86 MB + sfx.bin 317 MB, measured s319 on D:/SoraBotW/data) + room (GUESS)
NEED_GB_BAKE = 11.0    # (s324 hlfx: + the Heartless fx / sfx rows: sora-data 3.4 GB + work 5.3 GB = 8.7 GB measured (du),
                       # + the same ~20 % margin; was 10.5) (s320 kh2bake) + the bake when not baked yet: measured on the dev PC (Steam KH2) sora-data 2.33 GB
                       # (fx.bin 1.97 GB) + build-cache/kh2bake/work 5.13 GB (the KH2 extract + fx recordings) = 7.5 GB, + margin
                       # (s320 bake2: + the Drive Forms / party / summons / outfits / HUD sheets / params, 84 steps) sora-data
                       # 3.20 GB + work 5.20 GB = 8.4 GB measured (du), + the same ~20 % margin
KH2BAKE = ("tools", "kh2bake", "kh2bake.py")   # in the release folder (repo: tools/sora/kh2bake)
KH2KIT = ("kit", "kh2")                         # the bake kit in the release folder (Legend of Kairi's kit/mkkit.py output)
EXPECT = ("tools", "kh2bake", "expect.json")    # sha256 + size of every baked file (the release's pins, made by pin_expect.py)
# the bake's config = Legend of Kairi's installer's (installer.py config()); kit, kh2img, kh2exe, out, work are added per run
BAKE_CFG = {"fx": "fxrec", "sounds": "recipe", "fx_keep": "used", "pose": "kh2",
            # (s324 hlfx) Legend of Kairi's opt-in sorabuild key: the KH2 Heartless' hl_* rows appended to fx.bin / sfx.bin (its
            # steps/heartless.py fx / sfx steps; tools/kh2bake/kh2bake.py). The driver plays them only with TOTK_SORA_HEARTLESS on.
            "heartless": True}
PROGRESS_LINE = re.compile(r"^\[progress\] (\d+)/(\d+) (\S+)")
RUN_SCRIPT = ("import os, runpy, sys; p = sys.argv[1]; sys.path.insert(0, os.path.dirname(p)); sys.argv = sys.argv[1:]; "
              "runpy.run_path(p, run_name='__main__')")      # = TotK Recomp's tools/extract.py RUN_SCRIPT
NINJA_LINE = re.compile(r"^\[(\d+)/(\d+)\]")
BELOW_NORMAL = 0x00004000


class InstallError(Exception):
    pass


class Cancelled(Exception):
    pass


class GuardError(InstallError):
    pass


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def fingerprint(*parts):
    h = hashlib.sha256()
    for p in parts:
        h.update(str(p).encode("utf-8", "replace") + b"\0")
    return h.hexdigest()


def stat_key(path):
    try:
        s = os.stat(path)
        return "%s:%d:%d" % (os.path.basename(path), s.st_size, s.st_mtime_ns)
    except OSError:
        return os.path.basename(path) + ":missing"


def tree_key(path):
    """size + mtime of every file under path (sorted): cheap, changes when anything in the folder does"""
    out = []
    for d, dirs, fs in os.walk(path):
        dirs.sort()
        dirs[:] = [x for x in dirs if x != "__pycache__"]
        for f in sorted(fs):
            p = os.path.join(d, f)
            out.append(os.path.relpath(p, path) + "=" + stat_key(p).split(":", 1)[1])
    return fingerprint(*out)


class Guard:
    """every write of the install goes through here: only inside root, never inside the TotK install or the Sora source"""

    def __init__(self, root, readonly=()):
        self.root = os.path.abspath(root)
        self.readonly = [os.path.abspath(p) for p in readonly if p]

    def check(self, p):
        if not totkfind.inside(p, self.root):
            raise GuardError("refused to write outside the install folder: %s" % p)
        for r in self.readonly:
            if totkfind.inside(p, r):
                raise GuardError("refused to write into a folder that is only read: %s" % p)
        return p

    def path(self, *parts):
        return self.check(os.path.join(self.root, *parts))


def read_record(root):
    return totkfind._read_json(os.path.join(root, brand.RECORD)) or {}


REC_LOCK = threading.RLock()   # (s340 overlap) the record is written from the bake's thread too: one writer at a time


def write_record(guard, rec):
    with REC_LOCK:
        _write_record(guard, rec)


def _write_record(guard, rec):
    p = guard.path(brand.RECORD)
    tmp = p + ".part"
    with open(tmp, "w", encoding="utf-8", newline="\n") as f:
        json.dump(rec, f, indent=1)
    for i in range(20):        # Windows: a reader that has the record open (the page's state poll) blocks the replace briefly
        try:
            os.replace(tmp, p)
            return
        except PermissionError:
            if i == 19:
                raise
            time.sleep(0.05)


def exe_running(path):
    """True when a process runs this very exe (Windows; elsewhere False)"""
    if sys.platform != "win32" or not os.path.isfile(path):
        return False
    import ctypes
    from ctypes import wintypes
    want = os.path.normcase(os.path.realpath(path))
    psapi, k = ctypes.WinDLL("psapi"), ctypes.WinDLL("kernel32")
    k.OpenProcess.restype = wintypes.HANDLE
    arr = (wintypes.DWORD * 4096)()
    got = wintypes.DWORD()
    if not psapi.EnumProcesses(arr, ctypes.sizeof(arr), ctypes.byref(got)):
        return False
    for pid in arr[:got.value // 4]:
        h = k.OpenProcess(0x1000, False, pid)
        if not h:
            continue
        try:
            buf, n = ctypes.create_unicode_buffer(1024), wintypes.DWORD(1024)
            if k.QueryFullProcessImageNameW(wintypes.HANDLE(h), 0, buf, ctypes.byref(n)):
                if os.path.normcase(os.path.realpath(buf.value)) == want:
                    return True
        finally:
            k.CloseHandle(wintypes.HANDLE(h))
    return False


class Ctx:
    """one install run. log(text); progress(phase, fraction 0-1, text); cancel = threading.Event; runner = run_tool (tests swap)"""

    def __init__(self, root, totk, kh2, release=None, log=print, progress=None, cancel=None, runner=None, sora=None):
        """kh2 = the player's KINGDOM HEARTS HD 1.5+2.5 ReMIX folder (Sora's files are baked from it); sora = dev shortcut only:
        a folder that already has Sora's files (copied instead of baked; then kh2 may be empty)"""
        self.root = os.path.abspath(root)
        self.release = os.path.abspath(release or root)
        self.kit = os.path.join(self.release, "kit")
        self.totk_path, self.kh2_path, self.sora_path = totk, kh2 or "", sora or ""
        self.totk, self.kh2, self.sora = {}, {}, {}
        self.log = log
        self.progress = progress or (lambda *a: None)
        self.cancel = cancel or threading.Event()
        self.runner = runner or run_tool
        self.proc = None
        self.guard = Guard(self.root, (totk, kh2, sora))
        self.rec = read_record(self.root)
        self.manifest = totkfind._read_json(os.path.join(self.release, "manifest.json")) or {}
        self.overlap = overlap.enabled()   # (s340 overlap) TOK_OVERLAP=1: the KH2 bake beside lift + compile (overlap.py)
        self.side = set()                  # (s340 overlap) the steps running beside the main line now (the page shows both)

    def check_cancel(self):
        if self.cancel.is_set():
            raise Cancelled()


# (s336 melty, Melty review: "an inherited SCCACHE must not choose the compiler wrapper in the managed build") settings the player's
# environment may hold that would put another program in front of clang or change what clang runs: SCCACHE (build_game.py's
# compiler-cache hook; it also needs build_game's dev switch --compiler-cache now), CCC_OVERRIDE_OPTIONS (clang rewrites its own
# command line from it) and COMPILER_PATH (where clang looks for the programs it starts: the linker, the assembler). None of them is
# passed to a tool the install runs. Nothing else is taken out.
BUILD_ENV_DROP = ("SCCACHE", "CCC_OVERRIDE_OPTIONS", "COMPILER_PATH")


def tool_env(env):
    """env without BUILD_ENV_DROP (names compared without case, as Windows does)"""
    return {k: v for k, v in env.items() if k.upper() not in BUILD_ENV_DROP}


def run_tool(ctx, step, script, args, parse=None, python=None):
    """script with the TotK install's build-kit python (it has the lifter's packages), output to build-cache/logs/<step>.log and
    line by line to parse; below-normal priority (the player can keep using the PC). -> exit code
    python = another python (s320 kh2bake: the bake kit's), run the way Legend of Kairi's installer runs its sorabuild
    (installer.py _popen): -E -P, no PYTHON* variables, PATH = Windows' own folders only, in the script's folder, in a hidden
    console of its own (the console tools it starts share it: no window pops up per tool)."""
    logs = ctx.guard.path(brand.BUILD_CACHE, "logs")
    os.makedirs(logs, exist_ok=True)
    logp = os.path.join(logs, "%s.log" % step)
    ctx.log("[%s] run %s %s" % (step, os.path.basename(script), " ".join(str(a) for a in args)))
    flags = BELOW_NORMAL if sys.platform == "win32" else 0
    kw = {"cwd": ctx.root}
    if python:
        cmd = [python, "-E", "-P", script] + [str(a) for a in args]
        sysroot = os.environ.get("SYSTEMROOT", r"C:\Windows")
        env = {k: v for k, v in os.environ.items() if not k.upper().startswith("PYTHON")}
        env["PATH"] = os.pathsep.join([os.path.join(sysroot, "System32"), sysroot,
                                       os.path.join(sysroot, "System32", "WindowsPowerShell", "v1.0")])
        env.update(PYTHONUTF8="1", PYTHONUNBUFFERED="1")
        kw["cwd"] = os.path.dirname(script)
        if sys.platform == "win32":
            si = subprocess.STARTUPINFO()
            si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
            si.wShowWindow = 0
            kw["startupinfo"] = si
            flags |= subprocess.CREATE_NEW_CONSOLE
    else:
        cmd = [ctx.totk["python"], "-c", RUN_SCRIPT, script] + [str(a) for a in args]
        env = dict(os.environ, PYTHONUNBUFFERED="1", PYTHONIOENCODING="utf-8")
    env = tool_env(env)          # (s336 melty) no inherited compiler wrapper
    with open(logp, "w", encoding="utf-8", newline="\n") as out:
        p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, env=env, text=True,
                             encoding="utf-8", errors="replace", bufsize=1, creationflags=flags, **kw)
        ctx.proc = p
        if getattr(ctx, "on_proc", None):
            ctx.on_proc(p)          # the installer puts it into its kill-on-close job
        tracked = overlap.active(ctx) and overlap.track(p)   # (s340 review A2) beside the bake: a job of its own (kill_tree)
        try:
            for line in p.stdout:
                out.write(line)
                out.flush()         # (s320 tester) "Open logs" during a long step shows what ran so far
                if parse:
                    parse(line.rstrip())
                if ctx.cancel.is_set():
                    if overlap.active(ctx):   # (s340 review A2) beside the bake: the whole tool tree, never only the python
                        overlap.kill_tree(p)
                    else:
                        p.kill()
            code = p.wait()
        finally:
            ctx.proc = None
            if tracked:
                overlap.untrack(p)
    ctx.log("[%s] %s: exit code %d (log %s)" % (step, os.path.basename(script), code, logp))
    ctx.check_cancel()
    return code


# ---------------------------------------------------------------- the steps

def step_check(ctx):
    ok, msg, info = totkfind.check_totk(ctx.totk_path, ctx.root)
    if not ok:
        raise InstallError(msg)
    ctx.totk = info
    tmsg = msg
    if ctx.sora_path:            # dev shortcut: Sora's files copied from a folder that has them
        ok, msg, s = totkfind.check_sora(ctx.sora_path)
        if not ok:
            raise InstallError(msg)
        ctx.sora = s
    else:
        ok, msg, k = kh2find.check_kh2(ctx.kh2_path)
        if not ok:
            raise InstallError(msg)
        ctx.kh2 = k
    if not ctx.root.isascii():
        raise InstallError("This folder's path has letters the build tools cannot open: move it to a plain path.")
    need_files = [os.path.join(ctx.kit, "recomp", "gen.py"), os.path.join(ctx.kit, "tools", "build_game.py"),
                  os.path.join(ctx.kit, "recomp", "patches-%s.txt" % brand.VTAG), runtime_lib(ctx),
                  os.path.join(ctx.release, "bin", "sora_mod.dll")]
    if not ctx.sora_path:
        need_files += [bake_python(ctx), os.path.join(ctx.release, *KH2KIT, "kit.json"), bake_script(ctx),
                       os.path.join(ctx.release, *EXPECT)]
    miss = [p for p in need_files if not os.path.isfile(p)]
    if miss:
        raise InstallError("This download is incomplete (missing %s). Download it again." % ", ".join(miss))
    if exe_running(os.path.join(ctx.root, "totk.exe")):
        raise InstallError("Tears of the Keyblade is running. Close the game first, then press Install again.")
    need = need_gb(ctx)
    free = totkfind.free_gb(ctx.root)
    if free < need:
        raise InstallError("Not enough free space on this drive: about %.0f GB is needed, %.1f GB is free." % (need, free))
    ctx.log("[check] %s; %s; %s; %.0f GB free" % (tmsg, ctx.totk["path"], msg, free))
    return {}


def runtime_lib(ctx):
    cpu = ctx.totk.get("cpu", "v3")
    return os.path.join(ctx.kit, "runtime", "libtotkrt.a" if cpu == "v3" else "libtotkrt-v2.a")


def copy_file(ctx, src, dst, done=None):
    """src -> dst through dst.part (an interrupted copy never leaves half a file under the real name)"""
    ctx.guard.check(dst)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    part = dst + ".part"
    with open(src, "rb") as a, open(part, "wb") as b:
        while True:
            chunk = a.read(4 << 20)
            if not chunk:
                break
            b.write(chunk)
            if done:
                done(len(chunk))
            if ctx.cancel.is_set():
                break
    if ctx.cancel.is_set():
        os.remove(part)
        raise Cancelled()
    shutil.copystat(src, part)
    os.replace(part, dst)


def same_file(a, b):
    try:
        x, y = os.stat(a), os.stat(b)
    except OSError:
        return False
    return x.st_size == y.st_size and abs(x.st_mtime - y.st_mtime) < 2


def copy_tree(ctx, src, dst, done=None):
    """every file of src into dst, skipping those already the same (size + mtime); files only dst has stay"""
    for d, dirs, fs in os.walk(src):
        dirs.sort()
        rel = os.path.relpath(d, src)
        for f in sorted(fs):
            s, t = os.path.join(d, f), os.path.normpath(os.path.join(dst, rel, f))
            if f.endswith(".part"):
                continue
            if same_file(s, t):
                if done:
                    done(os.path.getsize(s))
                continue
            copy_file(ctx, s, t, done)


def bake_python(ctx):
    return os.path.join(ctx.release, *KH2KIT, "python", "python.exe")


def bake_script(ctx):
    return os.path.join(ctx.release, *KH2BAKE)


def expected(ctx):
    """{rel under sora-data: {"sha256", "size"}}: the release's pins of every baked file (tools/kh2bake/expect.json)"""
    e = totkfind._read_json(os.path.join(ctx.release, *EXPECT)) or {}
    f = e.get("files") if isinstance(e, dict) else None
    return f if isinstance(f, dict) else {}


def need_gb(ctx):
    """GB the install still needs on the folder's drive: the check step's limit and (s320 tester) the number the page shows,
    so the page never says 6.5 GB while the check step asks for 15.5 GB on a first install that still has to bake"""
    need = NEED_GB - (1.0 if os.path.isdir(os.path.join(ctx.root, brand.BUILD_CACHE, "gen")) else 0.0)
    if not ctx.sora_path and (not baked(ctx) or made_for_stale(ctx)):
        need += bake_need_gb(ctx)
    return need


def made_for_tag(ctx):
    """(s335 hotfix 0.1.3-alpha.1) the release a bake is made for: "<version> <commit>" from the release's manifest.json;
    "" without a manifest version (a developer run: kh2bake then keeps every marker, as before)"""
    m = getattr(ctx, "manifest", None) or {}
    v = str(m.get("version") or "").strip()
    return ("%s %s" % (v, str(m.get("commit") or "").strip())).strip() if v else ""


def made_for_stale(ctx):
    """(s335 hotfix) True when the kept work folder was made for another release (or carries no tag): the bake then runs
    every step again (kh2bake.made_for_guard), so the disk check counts the whole bake"""
    tag = made_for_tag(ctx)
    if not tag:
        return False
    try:
        with open(os.path.join(ctx.root, brand.BUILD_CACHE, "kh2bake", "work", "made-for.txt"), encoding="utf-8") as f:
            return f.read().strip() != tag
    except OSError:
        return True


def bake_need_gb(ctx):
    """(s320 fixrev, review #14) GB the bake still needs. A first install = NEED_GB_BAKE. An update over an older install
    that kept its bake (build-cache/kh2bake/work, + sora-data with pinned files in it) only bakes what is missing: sorabuild
    skips the steps it finished, so only the missing pins' share of NEED_GB_BAKE (by their pinned sizes) is counted, at least
    1 GB. Legend of Kairi does the same with a flat number (installer.py disk: NEED_UPDATE_GB 5 on an update, else
    NEED_DISK_GB 15); Tears counts the share because a new release adds a known set of pinned files (bake2: 176 of 194)."""
    exp = expected(ctx)
    work = os.path.join(ctx.root, brand.BUILD_CACHE, "kh2bake", "work")
    d = os.path.join(ctx.root, brand.SORA_DATA)
    if not exp or not os.path.isdir(work):
        return NEED_GB_BAKE
    if made_for_stale(ctx):
        return NEED_GB_BAKE       # (s335 hotfix) another release's work folder: every step bakes again
    size = {rel: max(0, int((m or {}).get("size", 0) or 0)) for rel, m in exp.items()}
    have = [rel for rel in exp if os.path.isfile(os.path.join(d, *rel.split("/")))]
    total = sum(size.values())
    if not have or total <= 0:
        return NEED_GB_BAKE       # a work folder but nothing baked yet (a bake stopped early): the whole bake's room
    miss = total - sum(size[rel] for rel in have)
    return round(max(1.0, NEED_GB_BAKE * miss / total), 1)


def baked(ctx):
    """every pinned file is in sora-data already (a finished bake: its space is taken)"""
    d = os.path.join(ctx.root, brand.SORA_DATA)
    exp = expected(ctx)
    return bool(exp) and all(os.path.isfile(os.path.join(d, *rel.split("/"))) for rel in exp)


def sora_files(ctx):
    """dev shortcut (--sora <folder>): (name under sora-data, source) of every file the sora step copies: the draw bake + the
    driver's / HUD's / effect files + the menu's files the folder has + (s320 fixrev, review #19) every file of the folders the
    launcher sets as folders (totkfind.MENU_ENV: forms, party, outfits, params): MENU checks one file per folder, the driver
    opens the rest (one file per folder left the Drive OFF in a shortcut install)"""
    d = ctx.sora["dir"]
    out = [(totkfind.MODEL, ctx.sora["model"]), (totkfind.POSE, ctx.sora["pose"])] + [
        (rel, ctx.sora["extras"][rel]) for rel, _m, _w, _e in totkfind.EXTRAS] + [
        (rel, os.path.join(d, *rel.split("/"))) for rel, _m, _w in totkfind.MENU if os.path.isfile(os.path.join(d, *rel.split("/")))]
    seen = {n for n, _s in out}
    for rel, _env in totkfind.MENU_ENV:
        top = os.path.join(d, *rel.split("/"))
        if "." in os.path.basename(rel) or not os.path.isdir(top):
            continue
        for w, _dirs, fs in os.walk(top):
            for n in sorted(fs):
                name = os.path.relpath(os.path.join(w, n), d).replace(os.sep, "/")
                if name not in seen:
                    seen.add(name)
                    out.append((name, os.path.join(w, n)))
    return out


def check_data(ctx, dst):
    """the game's own load checks on sora-data (totkfind: bake_load, the driver's / HUD's / effect loaders) -> raises"""
    ok, msg, _s = totkfind.check_bakes(os.path.join(dst, totkfind.MODEL), os.path.join(dst, totkfind.POSE))
    if ok:
        ok, msg = totkfind.check_extras(dst)
    if ok and not ctx.sora_path:
        ok, msg = totkfind.check_menu(dst)
    if not ok:
        raise InstallError("Sora's files are not good (%s). Is the drive full?" % msg)


def copy_sora(ctx):
    """dev shortcut: copy Sora's files from ctx.sora_path"""
    dst = ctx.guard.path(brand.SORA_DATA)
    files = sora_files(ctx)
    total = sum(os.path.getsize(src) for _n, src in files)
    n = [0]

    def done(k):
        n[0] += k
        ctx.progress("sora", n[0] / max(total, 1), "")
    for name, src in files:
        copy_file(ctx, src, os.path.join(dst, *name.split("/")), done)
    check_data(ctx, dst)
    return {"mode": "copy", "files": {name: sha256(os.path.join(dst, *name.split("/"))) for name, _src in files}}


BAKE_ERR = re.compile(r"FAILED|refused|crash|missing|differ|inputs missing|not enough|no space", re.I)
STEP_START = re.compile(r"^\[([a-z0-9_]+)\] start$")
# (s320 tester) seconds of the bake's slow steps, measured in the s320 tester install (dev PC, Steam KH2, below-normal priority,
# other builds running); every other step counts BAKE_STEP_DEF. The bake's bar = the share of this time that is done, so it
# no longer sits at the same spot through the ~15 min fxrec_record.
# Measured: the 56-step bake took 980 s wall, fxrec_record 815 s of it; the other 55 steps (several at once) ~3 s each of wall.
BAKE_SECS = {"fxrec_record": 815}
BAKE_STEP_DEF = 3
BAKE_SLOW = {"fxrec_record": "recording Sora's effects with your KINGDOM HEARTS (it runs hidden, about 15 min)"}


class BakeProgress:
    """(s320 tester) the sora phase's bar + text from sorabuild's own lines: "[<step>] start" and "[progress] k/total <step> <s>".
    The bar is time-weighted (BAKE_SECS); a running step adds its elapsed time up to 95 % of its estimate; tick() (every few
    seconds from a thread) keeps the bar and the "still working" text moving while a long step prints nothing."""

    def __init__(self, ctx, now=time.time):
        self.ctx, self.now = ctx, now
        self.lock = threading.Lock()
        self.total, self.done, self.running, self.last = 0, set(), {}, ""

    def est(self, n):
        return BAKE_SECS.get(n, BAKE_STEP_DEF)

    def frac(self):
        if not self.total:
            return 0.04
        known = sum(BAKE_SECS.values())
        whole = known + BAKE_STEP_DEF * max(self.total - len(BAKE_SECS), 0)
        t = self.now()
        got = sum(self.est(n) for n in self.done) + sum(min(t - t0, 0.95 * self.est(n)) for n, t0 in self.running.items())
        return 0.04 + 0.92 * min(got / max(whole, 1), 1.0)

    def text(self):
        slow = [n for n in self.running if n in BAKE_SLOW]
        if slow:
            n = slow[0]
            return "%s: still working, %d min so far" % (BAKE_SLOW[n], int((self.now() - self.running[n]) // 60))
        if self.total:
            return "%d of %d (%s)" % (len(self.done), self.total, self.last or "starting")
        return "baking"

    def line(self, line):
        m = PROGRESS_LINE.match(line)
        s = STEP_START.match(line)
        with self.lock:
            if m:
                self.total = max(int(m.group(2)), 1)
                self.done.add(m.group(3))
                self.running.pop(m.group(3), None)
                self.last = m.group(3)
            elif s:
                self.running[s.group(1)] = self.now()
            else:
                mt = re.match(r"\[sorabuild\] (\d+) steps", line)
                if not mt:
                    return False
                self.total = int(mt.group(1))
            self.ctx.progress("sora", self.frac(), self.text())
        return True

    def tick(self):
        with self.lock:
            if self.running:
                self.ctx.progress("sora", self.frac(), self.text())


def bake_sora(ctx):
    """(s320 kh2bake) every Sora file from the player's own KINGDOM HEARTS files: tools/kh2bake/kh2bake.py (Legend of Kairi's
    sorabuild, copied) with the release's kit/kh2 python, out = sora-data, work = build-cache/kh2bake/work (a stopped bake
    carries on: sorabuild skips the steps it finished). Then the load checks and the release's pins (like Legend of Kairi's
    verify step: a file that came out different is deleted, so the next Install bakes it again)."""
    dst = ctx.guard.path(brand.SORA_DATA)
    work = ctx.guard.path(brand.BUILD_CACHE, "kh2bake", "work")
    code, err = run_bake(ctx)
    logp = os.path.join(ctx.root, brand.BUILD_CACHE, "logs", "sora.log")
    if code:
        raise InstallError("Baking Sora's files from your KINGDOM HEARTS failed: %s. The log is in %s (more in %s)." % (
            err or "exit code %d" % code, logp, os.path.join(work, "logs")))
    return check_sora_bake(ctx, dst, work)


def run_bake(ctx):
    """(s320 baketest, split out of bake_sora) the bake's start: config.json + kh2bake.py with the kit's python through ctx.runner
    (run_tool: -E -P, its env + cwd), progress lines parsed -> (exit code, first sorabuild error line or ""). One place, so
    test_bakelaunch.py starts the bake exactly as an install does (with kh2bake's SELFTEST_ENV on a made-up work folder)."""
    dst = ctx.guard.path(brand.SORA_DATA)
    bdir = ctx.guard.path(brand.BUILD_CACHE, "kh2bake")
    work = ctx.guard.path(brand.BUILD_CACHE, "kh2bake", "work")
    os.makedirs(work, exist_ok=True)
    os.makedirs(dst, exist_ok=True)
    cfg = dict(BAKE_CFG, kit=os.path.join(ctx.release, *KH2KIT).replace("\\", "/"), kh2img=ctx.kh2["img"],
               kh2exe=ctx.kh2["exe"], out=dst.replace("\\", "/"), work=work.replace("\\", "/"))
    tag = made_for_tag(ctx)
    if tag:
        cfg["made_for"] = tag    # (s335 hotfix) kh2bake.made_for_guard: another release's work folder bakes every step again
    cfgp = ctx.guard.check(os.path.join(bdir, "config.json"))
    with open(cfgp, "w", encoding="utf-8", newline="\n") as f:
        json.dump(cfg, f, indent=1)
    err = [""]
    bp = BakeProgress(ctx)

    def parse(line):
        if not bp.line(line) and "kh2pick: extracting" in line:
            ctx.progress("sora", 0.01, "unpacking your KINGDOM HEARTS files")
        # (s336, D3 item 9) kh2bake's own "refused" line (made_for_guard could not reset the work folder) shows like sorabuild's
        if line.startswith(("[sorabuild]", "[kh2bake]")) and BAKE_ERR.search(line) and not err[0]:
            err[0] = line.replace("[sorabuild] ", "", 1).replace("[kh2bake] ", "", 1)
    stop = threading.Event()

    def ticker():
        while not stop.wait(5.0):
            bp.tick()
    ctx.progress("sora", 0.0, "starting the bake tools")
    th = threading.Thread(target=ticker, daemon=True)
    th.start()
    try:
        code = ctx.runner(ctx, "sora", bake_script(ctx), ["--config", cfgp], parse, python=bake_python(ctx))
    finally:
        stop.set()
        th.join()
    return code, err[0]


def check_sora_bake(ctx, dst, work):
    """bake_sora after a bake that exited 0: the load checks + the release's pins -> the step's record"""
    check_data(ctx, dst)
    ctx.progress("sora", 0.97, "checking every file")
    files, bad = {}, []
    for rel, want in sorted(expected(ctx).items()):
        p = os.path.join(dst, *rel.split("/"))
        got = sha256(p) if os.path.isfile(p) else ""
        files[rel] = got
        if got != want.get("sha256"):
            bad.append(rel)
    if bad:
        for rel in bad:              # a file whose output is gone counts as not done: the next Install bakes it (and what follows)
            p = ctx.guard.check(os.path.join(dst, *rel.split("/")))
            if os.path.isfile(p):
                os.remove(p)
        with REC_LOCK:               # (s340 overlap: the main line may write the record at the same time)
            again = sorted(bad) == sorted(ctx.rec.get("bake_bad") or [])
            ctx.rec["bake_bad"] = sorted(bad)
            write_record(ctx.guard, ctx.rec)
        if again:
            raise InstallError("Some of Sora's files still did not come out right after baking them again: this PC seems to "
                               "bake them differently. Please attach the files in %s to an issue on github.com/tvllerr/tears-of-the-keyblade/issues. (%d file(s): %s)" % (
                                   os.path.join(work, "logs"), len(bad), ", ".join(bad[:3])))
        raise InstallError("Some of Sora's files did not come out right; press Install again to bake them again. (%d file(s): %s)"
                           % (len(bad), ", ".join(bad[:3])))
    with REC_LOCK:
        ctx.rec.pop("bake_bad", None)
    ctx.log("[sora] %d files baked from your KINGDOM HEARTS (%s) and checked" % (len(files), ctx.kh2.get("build") or "?"))
    return {"mode": "bake", "kh2": ctx.kh2.get("build", ""), "files": files}


def step_sora(ctx):
    return copy_sora(ctx) if ctx.sora_path else bake_sora(ctx)


def key_sora(ctx):
    if ctx.sora_path:
        return fingerprint("sora-copy-3", *(stat_key(src) for _n, src in sora_files(ctx)))
    return fingerprint("sora-bake-1", tree_key(os.path.dirname(bake_script(ctx))),
                       stat_key(os.path.join(ctx.release, *KH2KIT, "kit.json")), stat_key(ctx.kh2["exe"]), ctx.kh2["img"],
                       json.dumps(BAKE_CFG, sort_keys=True))


def current_sora(ctx, r):
    d = os.path.join(ctx.root, brand.SORA_DATA)
    if ctx.sora_path:
        names = [totkfind.MODEL, totkfind.POSE] + [rel for rel, _m, _w, _e in totkfind.EXTRAS]
    else:
        names = list(expected(ctx)) or ["(no pins)"]
    return all(os.path.isfile(os.path.join(d, *n.split("/"))) for n in names)


def gen_dir(ctx):
    return ctx.guard.path(brand.BUILD_CACHE, "gen")


def step_lift(ctx):
    gen = gen_dir(ctx)
    os.makedirs(os.path.dirname(gen), exist_ok=True)
    ctx.progress("lift", 0.02, "lifting")
    n = [0]

    def parse(line):
        n[0] += 1
        ctx.progress("lift", min(0.95, n[0] / 400.0), "")
    code = ctx.runner(ctx, "lift", os.path.join(ctx.kit, "recomp", "gen.py"),
                      ["--exefs", ctx.totk["exefs"], "--out", gen,
                       "--patches", os.path.join(ctx.kit, "recomp", "patches-%s.txt" % brand.VTAG)]
                      + overlap.tool_jobs(ctx, "lift", overlap.LIFT_WORKER_MB), parse)   # (s340: [] unless the bake runs beside)
    if code:
        raise InstallError("Turning the game's code into C failed (exit code %d). The log is in %s." % (
            code, os.path.join(ctx.root, brand.BUILD_CACHE, "logs", "lift.log")))
    return {}


def key_lift(ctx):
    return fingerprint("lift-1", tree_key(os.path.join(ctx.kit, "recomp")), tree_key(os.path.join(ctx.kit, "tools")),
                       stat_key(os.path.join(ctx.totk["exefs"], "main")), ctx.totk.get("release"))


def current_lift(ctx, r):
    return os.path.isdir(os.path.join(ctx.root, brand.BUILD_CACHE, "gen"))


def compile_args(ctx):
    kit = ctx.totk["kit"]
    out = ctx.guard.path(brand.BUILD_CACHE, "build")
    return ["--version", brand.VTAG, "--gen", gen_dir(ctx), "--out", out,
            "--toolchain", os.path.join(kit, "llvm"), "--cpu", ctx.totk.get("cpu", "v3"),
            "--deps", os.path.join(kit, "runtime", "deps"),
            "--runtime", os.path.join(ctx.kit, "runtime"), "--runtime-lib", runtime_lib(ctx),
            "--pgo", os.path.join(kit, "data", "pgo-%s.profdata" % brand.VTAG),
            "--ninja", os.path.join(kit, "bin", "ninja.exe"),
            "--expected", os.path.join(ctx.kit, "tools", "data", "expected-v%s.json" % brand.GAME_VERSION),
            "--exefs", ctx.totk["exefs"], "--romfs", ctx.totk["romfs"], "--profile", os.path.join(ctx.root, "profile")]


def step_compile(ctx):
    phase = ["compile"]
    why = [""]

    def parse(line):
        if line.startswith("romfs_index:") and not why[0]:
            why[0] = line.strip()         # (review339m L2) the RomFS pin's reason reaches the player, not only the log
        m = NINJA_LINE.match(line)
        if m:
            ctx.progress("compile", 0.97 * int(m.group(1)) / max(int(m.group(2)), 1), "%s of %s" % (m.group(1), m.group(2)))
        elif line.startswith("compile: "):
            phase[0] = "link"
            ctx.progress("compile", 0.97, "linking")
    build = os.path.join(ctx.root, brand.BUILD_CACHE, "build")
    code = ctx.runner(ctx, "compile", os.path.join(ctx.kit, "tools", "build_game.py"),
                      compile_args(ctx) + overlap.tool_jobs(ctx, "compile", overlap.COMPILE_JOB_MB), parse)   # (s340, as lift)
    exe = os.path.join(build, "totk.exe")
    if code or not os.path.isfile(exe):
        raise InstallError("Building totk.exe failed (exit code %d).%s The log is in %s." % (
            code, (" " + why[0].rstrip(".") + ".") if why[0] else "", os.path.join(ctx.root, brand.BUILD_CACHE, "logs", "compile.log")))
    for n in ("totk.exe", "romfs-index.bin"):
        src, dst = os.path.join(build, n), ctx.guard.path(n)
        if not os.path.isfile(src):
            raise InstallError("The build made no %s." % n)
        try:
            shutil.copy2(src, dst + ".part")
            os.replace(dst + ".part", dst)
        except PermissionError:
            raise InstallError("%s is in use: close Tears of the Keyblade and press Install again." % dst)
    return {"exe_sha256": sha256(ctx.guard.path("totk.exe")), "cpu": ctx.totk.get("cpu", "v3")}


def key_compile(ctx):
    kit = ctx.totk["kit"]
    return fingerprint("compile-1", ctx.rec.get("steps", {}).get("lift", {}).get("key"), tree_key(os.path.join(ctx.kit, "runtime")),
                       tree_key(os.path.join(ctx.kit, "tools")), ctx.totk.get("cpu"), stat_key(os.path.join(kit, "VERSION")),
                       stat_key(os.path.join(kit, "data", "pgo-%s.profdata" % brand.VTAG)), ctx.totk["romfs"])


def current_compile(ctx, r):
    exe = os.path.join(ctx.root, "totk.exe")
    return os.path.isfile(exe) and os.path.isfile(os.path.join(ctx.root, "romfs-index.bin")) and sha256(exe) == r.get("exe_sha256")


def step_game(ctx):
    t = ctx.totk["path"]
    files, dirs = totkfind.game_copy_list(t)
    once_f = [n for n in totkfind.KEEP_ONCE if os.path.isfile(os.path.join(t, n)) and not os.path.exists(os.path.join(ctx.root, n))]
    once_d = [n for n in totkfind.KEEP_ONCE_DIRS if os.path.isdir(os.path.join(t, n)) and not os.path.exists(os.path.join(ctx.root, n))]
    total = sum(totkfind.tree_size(os.path.join(t, n)) for n in files + dirs + once_f + once_d)
    n = [0]

    def done(k):
        n[0] += k
        ctx.progress("game", n[0] / max(total, 1), "%d of %d MB" % (n[0] >> 20, total >> 20))
    for f in files + once_f:
        s, d = os.path.join(t, f), ctx.guard.path(f)
        if same_file(s, d):
            done(os.path.getsize(s))
        else:
            copy_file(ctx, s, d, done)
    for dd in dirs + once_d:
        copy_tree(ctx, os.path.join(t, dd), ctx.guard.path(dd), done)
    if once_d or once_f:
        ctx.log("[game] copied once from your TotK Recomp: %s (from now on this folder keeps its own)" % ", ".join(once_f + once_d))
    os.makedirs(ctx.guard.path("profile"), exist_ok=True)
    copy_file(ctx, os.path.join(ctx.release, "bin", "sora_mod.dll"), ctx.guard.path("sora_mod.dll"))
    return {"files": files, "dirs": dirs}


def key_game(ctx):
    files, dirs = totkfind.game_copy_list(ctx.totk["path"])
    return fingerprint("game-1", *[stat_key(os.path.join(ctx.totk["path"], f)) for f in files], *dirs,
                       stat_key(os.path.join(ctx.release, "bin", "sora_mod.dll")))


def current_game(ctx, r):
    return all(os.path.exists(os.path.join(ctx.root, n)) for n in list(r.get("files", [])) + list(r.get("dirs", [])) + ["sora_mod.dll"])


# (s320 prompts) --prompts style -> the upstream folder (copied by the game step) whose fonts it shares (make_romfs_patches.py
# --reuse links them; checked s320: the same manifest as without it). Measured s320 on the dev PC: all three styles ~2 min in
# parallel; one alone up to ~7 min at low priority while two games ran (the fonts are most of it)
PROMPT_STYLES = (("kh2", None), ("kh2-xbox", "romfs-patches-xbox"), ("kh2-playstation", "romfs-patches-playstation"))
PROMPT_TOOLS = ("make_romfs_patches.py", "button_icons.py", "kh2_prompts.py", "ultrawide_layout.py")   # in kit/tools


def step_prompts(ctx):
    tool = os.path.join(ctx.kit, "tools", "make_romfs_patches.py")
    made, failed = [], []
    for i, (style, reuse) in enumerate(PROMPT_STYLES):
        ctx.progress("prompts", i / float(len(PROMPT_STYLES)), style)
        out = ctx.guard.path("romfs-patches-" + style)
        args = ["--version", brand.VTAG, "--romfs", ctx.totk["romfs"], "--prompts", style, "--out", out]
        if reuse and os.path.isdir(os.path.join(ctx.root, reuse)):   # (only files with the same bytes are linked)
            args += ["--reuse", ctx.guard.path(reuse)]
        code = ctx.runner(ctx, "prompts-" + style, tool, args)
        if code or not os.path.isfile(os.path.join(out, "manifest.tsv")):
            failed.append(style)
            ctx.log("[prompts] the %s prompts could not be made (exit code %d, log %s); the game shows TotK Recomp's prompts "
                    "for them, and the next Install tries again" % (style, code, os.path.join(
                        ctx.root, brand.BUILD_CACHE, "logs", "prompts-%s.log" % style)))
        else:
            made.append(style)
    return {"styles": made, "failed": failed}


def key_prompts(ctx):
    # the tools by their bytes (small): an update whose generator is unchanged does not draw the prompts again
    tools = [os.path.join(ctx.kit, "tools", f) for f in PROMPT_TOOLS]
    return fingerprint("prompts-1", *[sha256(t) if os.path.isfile(t) else t + ":missing" for t in tools],
                       stat_key(os.path.join(ctx.totk["romfs"], "romfs.bin")), ctx.totk.get("release"))


def current_prompts(ctx, r):
    return not r.get("failed") and all(os.path.isfile(os.path.join(ctx.root, "romfs-patches-" + s, "manifest.tsv"))
                                       for s, _ in PROMPT_STYLES)


SHRINES_OUT = ("world", "totk_shrines.txt")   # under sora-data; the launcher's TOTK_SORA_SAVEPT_FILE (totkfind.MENU_ENV)


def step_shrines(ctx):
    """(s320 shrines) TotK's shrine doors from the player's own romfs -> sora-data/world/totk_shrines.txt (shrines.py, in this
    process: ~3 s). Not fatal: the driver then keeps its 4 compiled Great Sky Island doors."""
    out = ctx.guard.path(brand.SORA_DATA, *SHRINES_OUT)
    ctx.progress("shrines", 0.1, "reading TotK's map")
    try:
        doors = shrines.find(ctx.totk["romfs"], ctx.log)
        if len(doors) < shrines.MIN_DOORS:
            raise ValueError("only %d shrine doors found" % len(doors))
        shrines.write(out, doors)
    except Exception as e:      # (a romfs this tool cannot read: the game still works)
        ctx.log("[shrines] TotK's shrine doors could not be read (%s); the save points stay at the 4 Great Sky Island shrines, "
                "and the next Install tries again" % e)
        return {"failed": True}
    ctx.log("[shrines] %d shrine doors for the save points -> %s" % (len(doors), out))
    return {"doors": len(doors), "sha256": sha256(out)}


def key_shrines(ctx):
    return fingerprint("shrines-1", sha256(shrines.__file__), stat_key(os.path.join(ctx.totk["romfs"], "romfs.bin")),
                       ctx.totk.get("release"))


def current_shrines(ctx, r):
    return not r.get("failed") and os.path.isfile(os.path.join(ctx.root, brand.SORA_DATA, *SHRINES_OUT))


CHESTS_OUT = ("world", "totk_chests.txt")   # under sora-data; the launcher's TOTK_SORA_CHESTS_FILE (totkfind.MENU_ENV)


def step_chests(ctx):
    """(s320 chestabil) TotK's field chests from the player's own romfs -> sora-data/world/totk_chests.txt (chests.py, in this
    process: ~7 s). Not fatal: the driver then counts no chest (chest abilities give nothing, logged in game)."""
    out = ctx.guard.path(brand.SORA_DATA, *CHESTS_OUT)
    ctx.progress("chests", 0.1, "reading TotK's map")
    try:
        found = chests.find(ctx.totk["romfs"], ctx.log)
        if len(found) < chests.MIN_CHESTS:
            raise ValueError("only %d chests found" % len(found))
        chests.write(out, found)
    except Exception as e:      # (a romfs this tool cannot read: the game still works)
        ctx.log("[chests] TotK's chests could not be read (%s); no chest teaches an ability until the next Install" % e)
        return {"failed": True}
    ctx.log("[chests] %d chests (%s) -> %s" % (len(found), chests.areas(found), out))
    return {"chests": len(found), "sha256": sha256(out)}


def key_chests(ctx):
    return fingerprint("chests-1", sha256(chests.__file__), sha256(shrines.__file__),
                       stat_key(os.path.join(ctx.totk["romfs"], "romfs.bin")), ctx.totk.get("release"))


def current_chests(ctx, r):
    return not r.get("failed") and os.path.isfile(os.path.join(ctx.root, brand.SORA_DATA, *CHESTS_OUT))


GEAR_OUT = ("world", "totk_gear.txt")   # under sora-data; the launcher's TOTK_SORA_GEAR_FILE (totkfind.MENU_ENV)


def step_gear(ctx):
    """(s321 gear) Link's TotK gear table from the player's own romfs -> sora-data/world/totk_gear.txt (gear.py, in this process:
    ~3 s). Not fatal: the driver then keeps the gear off (logged in game)."""
    out = ctx.guard.path(brand.SORA_DATA, *GEAR_OUT)
    ctx.progress("gear", 0.1, "reading TotK's weapons, shields and armor")
    try:
        rows = gear.find(ctx.totk["romfs"], ctx.log)
        bad = gear.check(rows)
        if bad:
            raise ValueError(bad)
        gear.write(out, rows)
    except Exception as e:      # (a romfs this tool cannot read: the game still works)
        ctx.log("[gear] TotK's weapons / shields / armor could not be read (%s); Link's gear stays off the KH2 menu, and the next "
                "Install tries again" % e)
        return {"failed": True}
    n = {k: len(v) for k, v in rows.items()}
    ctx.log("[gear] %d weapons, %d shields, %d armour pieces, %d fuse materials -> %s" % (n["W"], n["S"], n["A"], n["M"], out))
    return {"weapons": n["W"], "shields": n["S"], "armor": n["A"], "materials": n["M"], "sha256": sha256(out)}


def key_gear(ctx):
    return fingerprint("gear-1", sha256(gear.__file__), sha256(shrines.__file__),
                       stat_key(os.path.join(ctx.totk["romfs"], "romfs.bin")), ctx.totk.get("release"))


def current_gear(ctx, r):
    return not r.get("failed") and os.path.isfile(os.path.join(ctx.root, brand.SORA_DATA, *GEAR_OUT))


UPDRAFTS_OUT = ("world", "totk_updrafts.txt")   # under sora-data; the launcher's TOTK_SORA_UPDRAFTS_FILE (totkfind.MENU_ENV)


def step_updrafts(ctx):
    """(s322 updraft) TotK's updraft columns from the player's own romfs -> sora-data/world/totk_updrafts.txt (updrafts.py, in
    this process: ~2 s). Not fatal: the driver then lifts the glide over pots on fire only (logged in game)."""
    out = ctx.guard.path(brand.SORA_DATA, *UPDRAFTS_OUT)
    ctx.progress("updrafts", 0.1, "reading TotK's map")
    try:
        rows = updrafts.find(ctx.totk["romfs"], ctx.log)
        if not updrafts.MIN_ROWS <= len(rows) <= updrafts.MAX_ROWS:
            raise ValueError("%d updraft columns found" % len(rows))
        updrafts.write(out, rows)
    except Exception as e:      # (a romfs this tool cannot read: the game still works)
        ctx.log("[updrafts] TotK's updrafts could not be read (%s); Sora's glide rises over pots on fire only, and the next "
                "Install tries again" % e)
        return {"failed": True}
    ctx.log("[updrafts] %d updraft columns -> %s" % (len(rows), out))
    return {"columns": len(rows), "sha256": sha256(out)}


def key_updrafts(ctx):
    return fingerprint("updrafts-1", sha256(updrafts.__file__), sha256(shrines.__file__),
                       stat_key(os.path.join(ctx.totk["romfs"], "romfs.bin")), ctx.totk.get("release"))


def current_updrafts(ctx, r):
    return not r.get("failed") and os.path.isfile(os.path.join(ctx.root, brand.SORA_DATA, *UPDRAFTS_OUT))


ENEMIES_OUT = ("world", "totk_enemies.txt")   # under sora-data; the launcher's TOTK_SORA_ENEMIES_FILE (totkfind.MENU_ENV)


def step_enemies(ctx):
    """(s323 worldlv) TotK's enemy table from the player's own romfs -> sora-data/world/totk_enemies.txt (enemies.py, in this
    process: ~2 s). Not fatal: the driver then levels every enemy by its life, as before (logged in game)."""
    out = ctx.guard.path(brand.SORA_DATA, *ENEMIES_OUT)
    ctx.progress("enemies", 0.1, "reading TotK's enemies")
    try:
        rows = enemies.find(ctx.totk["romfs"], ctx.log)
        n = sum(1 for r in rows if r[0].startswith("Enemy_"))
        if n < enemies.MIN_ENEMIES:
            raise ValueError("%d enemies found" % n)
        enemies.write(out, rows)
    except Exception as e:      # (a romfs this tool cannot read: the game still works)
        ctx.log("[enemies] TotK's enemies could not be read (%s); every enemy takes its KH level from its life, and the next "
                "Install tries again" % e)
        return {"failed": True}
    ctx.log("[enemies] %d enemy rows -> %s" % (len(rows), out))
    return {"rows": len(rows), "sha256": sha256(out)}


def key_enemies(ctx):
    return fingerprint("enemies-1", sha256(enemies.__file__), sha256(gear.__file__), sha256(shrines.__file__),
                       stat_key(os.path.join(ctx.totk["romfs"], "romfs.bin")), ctx.totk.get("release"))


def current_enemies(ctx, r):
    return not r.get("failed") and os.path.isfile(os.path.join(ctx.root, brand.SORA_DATA, *ENEMIES_OUT))


WORLDOBJ_OUT = ("world", "totk_worldobj.txt")   # under sora-data; the launcher's TOTK_SORA_WORLDOBJ_FILE (totkfind.MENU_ENV)


def step_worldobj(ctx):
    """(s323 worldobj) TotK's world-object table from the player's own romfs -> sora-data/world/totk_worldobj.txt (worldobj.py,
    in this process: ~2 s). Not fatal: the driver then leaves world objects alone, as before (logged in game)."""
    out = ctx.guard.path(brand.SORA_DATA, *WORLDOBJ_OUT)
    ctx.progress("worldobj", 0.1, "reading TotK's crates, trees and barrels")
    try:
        rows = worldobj.find(ctx.totk["romfs"], ctx.log)
        if len(rows) < worldobj.MIN_ROWS:
            raise ValueError("%d world objects found" % len(rows))
        worldobj.write(out, rows)
    except Exception as e:      # (a romfs this tool cannot read: the game still works)
        ctx.log("[worldobj] TotK's world objects could not be read (%s); the Keyblade passes through crates and trees, and "
                "the next Install tries again" % e)
        return {"failed": True}
    ctx.log("[worldobj] %d world-object rows -> %s" % (len(rows), out))
    return {"rows": len(rows), "sha256": sha256(out)}


def key_worldobj(ctx):
    return fingerprint("worldobj-1", sha256(worldobj.__file__), sha256(gear.__file__), sha256(shrines.__file__),
                       stat_key(os.path.join(ctx.totk["romfs"], "romfs.bin")), ctx.totk.get("release"))


def current_worldobj(ctx, r):
    return not r.get("failed") and os.path.isfile(os.path.join(ctx.root, brand.SORA_DATA, *WORLDOBJ_OUT))


def step_finish(ctx):
    multi = pkgkind.is_multi(ctx.manifest)       # (s328 tmpzip, LoK twopkg) the multiplayer download also gets its launcher + shortcut
    made = kgame.write_launchers(ctx.root, ctx.totk, ctx.guard, ctx.log, ctx.manifest, getattr(ctx, "friends", None))
    lnk = kgame.folder_shortcut(ctx.root, ctx.log)
    out = {"launchers": made, "shortcut": lnk or ""}
    if multi:
        out["multi_shortcut"] = kgame.folder_shortcut(ctx.root, ctx.log, multi=True) or ""
    return out


def key_finish(ctx):
    # (s328 tmpzip) the version + kind: the Multiplayer launcher carries the release id, and another download over this folder rewrites it
    parts = ("finish-2", ctx.totk["path"], ctx.totk["python"], kgame.LAUNCHER_REV, ctx.manifest.get("version"),
             pkgkind.is_multi(ctx.manifest))
    if pkgkind.is_melty(ctx.manifest):      # (s336 melty) the Melty build's launchers differ (no Update .bat); GitHub keys stay as they were
        parts += ("melty",)
    return fingerprint(*parts)


def current_finish(ctx, r):
    return os.path.isfile(os.path.join(ctx.root, brand.LAUNCHER)) and \
        (os.path.isfile(os.path.join(ctx.root, brand.MULTI_LAUNCHER)) == pkgkind.is_multi(ctx.manifest)) and \
        not (pkgkind.is_melty(ctx.manifest) and os.path.lexists(os.path.join(ctx.root, brand.UPDATER)))


STEPS = {"check": (step_check, None, None), "sora": (step_sora, key_sora, current_sora),
         "lift": (step_lift, key_lift, current_lift), "compile": (step_compile, key_compile, current_compile),
         "game": (step_game, key_game, current_game), "prompts": (step_prompts, key_prompts, current_prompts),
         "shrines": (step_shrines, key_shrines, current_shrines),
         "chests": (step_chests, key_chests, current_chests),
         "gear": (step_gear, key_gear, current_gear),
         "updrafts": (step_updrafts, key_updrafts, current_updrafts),
         "enemies": (step_enemies, key_enemies, current_enemies),
         "worldobj": (step_worldobj, key_worldobj, current_worldobj),
         "finish": (step_finish, key_finish, current_finish)}
logo.register(PHASES, WEIGHT, STEPS)   # (s324 logo) the title logo step, before finish (logo.py)
heartless.register(PHASES, WEIGHT, STEPS)   # (s324 hltears) the KH2 Heartless bake, before finish (heartless.py)

# what the install made in root (uninstall removes these; profile/ = saves only on request)
MADE = ["totk.exe", "romfs-index.bin", "sora_mod.dll", brand.SORA_DATA, brand.BUILD_CACHE, brand.LAUNCHER, brand.UPDATER,
        brand.UNINSTALLER, brand.BUGREPORT, brand.BUGREPORT_PS1, brand.SHORTCUT, brand.MULTI_LAUNCHER, brand.MULTI_SHORTCUT, brand.RECORD, "logs"] + list(totkfind.GAME_FILES) + list(totkfind.GAME_DIRS)


def made_files(manifest):
    """(s336 melty) MADE for this download: the Melty build (pkgkind.is_melty) makes no Update .bat, so its list has none"""
    return [n for n in MADE if not (n == brand.UPDATER and pkgkind.is_melty(manifest))]


def _record_step(ctx, steps, pid, key, res, t0):
    if key:
        res.update(key=key, finished=time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()), seconds=round(time.time() - t0, 1))
        with REC_LOCK:
            steps[pid] = res
            write_record(ctx.guard, ctx.rec)


def _run_step(ctx, pid, steps, beside=False):
    """one step of run_all: skipped when its key and outputs are unchanged; beside (s340 overlap) = started in a thread of its
    own -> the overlap.Overlap to join, else None"""
    fn, keyf, curf = STEPS[pid]
    key = keyf(ctx) if keyf else None
    old = steps.get(pid) or {}
    if key and old.get("key") == key and curf(ctx, old):
        ctx.log("[%s] up to date" % pid)
        ctx.progress(pid, 1.0, "up to date")
        return None
    if beside:
        ok, why = overlap.decide()        # (s340 review A1) once: enough memory for the bake beside the build, else the old order
        if ok:
            return overlap.Overlap(ctx, pid).run(fn, lambda c, res, t0: _record_step(c, steps, pid, key, res, t0))
        ctx.log(why)
    ctx.progress(pid, 0.0, "")
    t0 = time.time()
    res = fn(ctx) or {}
    _record_step(ctx, steps, pid, key, res, t0)
    ctx.progress(pid, 1.0, "")
    return None


def run_all(ctx, only=None):
    """every step in order; a step whose key and outputs are unchanged is skipped. Raises InstallError / Cancelled."""
    ctx.rec.setdefault("format", 1)
    ctx.rec.pop("uninstalled", None)          # (the small record kuninstall leaves)
    ctx.rec.update(release=brand.APP_ID, version=ctx.manifest.get("version", brand.DEFAULT_VERSION),
                   totk=os.path.abspath(ctx.totk_path), kh2=os.path.abspath(ctx.kh2_path) if ctx.kh2_path else "",
                   sora=os.path.abspath(ctx.sora_path) if ctx.sora_path else "")
    steps = ctx.rec.setdefault("steps", {})
    kgame.clear_build_id(ctx.root)       # (s321 zipfix, LoK) until every step finished the launcher refuses to start
    # (s340 overlap) TOK_OVERLAP=1, a full run, a bake (not the --sora copy): the bake runs in a thread beside the BAKE_FREE
    # steps and is joined before the first other one (overlap.py). Off: ov stays None = exactly the old loop.
    side = ctx.overlap and not only and not ctx.sora_path
    ov = None
    try:
        for pid, _ in PHASES:
            if only and pid not in only:
                continue
            if ov is not None and pid not in overlap.BAKE_FREE:
                o, ov = ov, None
                o.join(pid)              # raises the bake's error (the record already has what finished)
            ctx.check_cancel()
            ov = _run_step(ctx, pid, steps, side and pid == overlap.SIDE) or ov
    except BaseException as e:           # noqa: BLE001 - (s340) only with the bake running beside: stop it, raise the first error
        if ov is None:
            raise
        ov.fail(e)
    if ov is not None:                   # (a run that ended on BAKE_FREE steps: not a full run today, kept safe)
        ov.join("the end")
    ctx.rec["done"] = True
    write_record(ctx.guard, ctx.rec)
    if not only:                         # (s321 zipfix, LoK write_build_id after verify: a full run only)
        kgame.write_build_id(ctx.root, ctx.manifest, ctx.log)
    return ctx.rec
