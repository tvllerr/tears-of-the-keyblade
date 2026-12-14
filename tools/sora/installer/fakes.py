"""Test helpers (dev only, not in the release): small fake folders that look like a TotK Recomp install, a KINGDOM HEARTS HD
1.5+2.5 ReMIX folder, a folder with Sora's files (the --sora dev shortcut) and a Tears of the Keyblade release, and a fake build
runner (lift, compile, and the KH2 bake). Nothing here reads or writes a real game folder.
Scratch: TOK_TEST_TMP (a folder on D:, e.g. D:/SoraBotW/sb/s319/installer/tmp) or the system temp folder."""
import hashlib
import json
import os
import struct
import tempfile

import brand
import kh2find
import totkfind

TMP = os.environ.get("TOK_TEST_TMP") or None


def scratch(prefix="tok"):
    if TMP:
        os.makedirs(TMP, exist_ok=True)
    return tempfile.TemporaryDirectory(prefix=prefix + "-", dir=TMP)


def write(p, data=b"x"):
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, "wb") as f:
        f.write(data if isinstance(data, bytes) else data.encode("utf-8"))
    return p


def make_extras(d, skip=(), bad=()):
    """the driver's sora_motion.bin, sora_hits.bin, sfx/sfx.bin and the HUD's hud/hud.bin, hud/cmd.bin (magic + version 1 +
    zeros, long enough for each loader's size test); names in skip are not written, names in bad get a wrong magic"""
    for rel, magic, _what, _env in totkfind.EXTRAS:
        if rel in skip:
            continue
        write(os.path.join(d, *rel.split("/")), (b"XXXX" if rel in bad else magic) + struct.pack("<3I", 1, 1, 0) + b"\0" * 120)
    return d


def make_bakes(d, bones=4, slots=2, ntex=1, model_magic=b"SKRG", pose_bones=None, tex_past_end=False, short_pose=False,
               extras=True):
    """a sora_model.bin + sora_pose.bin pair in the format runtime/sora_draw_win.c bake_load reads (+ the driver's files)"""
    ngroups, nverts, ninfl, nidx = 1, 3, 3, 3
    hdr = model_magic + struct.pack("<I", 1) + struct.pack("<6I", bones, ngroups, ntex, nverts, ninfl, nidx)
    t = 32
    tables = 16 * ntex + 16 * ngroups + 16 * nverts + 20 * ninfl + 4 * nidx
    tex_off = t + tables
    texs = b"".join(struct.pack("<4I", 2, 2, tex_off + (1 << 20 if tex_past_end else 0), 0) for _ in range(ntex))
    groups = struct.pack("<4I", 0, 0, 0, nidx)
    verts = b"".join(struct.pack("<2I2f", i, 1, 0.0, 0.0) for i in range(nverts))
    infl = b"".join(struct.pack("<I4f", 0, 0, 0, 0, 1) for _ in range(ninfl))
    idx = struct.pack("<3I", 0, 1, 2)
    model = hdr + texs + groups + verts + infl + idx + b"\x7f" * (16 * ntex)
    pb = bones if pose_bones is None else pose_bones
    dir_ = b""
    off = 16 + 8 * slots
    body = b""
    for s in range(slots):
        dir_ += struct.pack("<2HI", s, 1, off + len(body))
        body += b"\0" * (bones * 48)
    pose = b"SKRP" + struct.pack("<3I", 1, slots, pb) + dir_ + body
    if short_pose:
        pose = pose[:-10]
    write(os.path.join(d, "sora_model.bin"), model)
    write(os.path.join(d, "sora_pose.bin"), pose)
    if extras:
        make_extras(d)
    return d


def make_menu(d):
    """the menu's files (totkfind.MENU): magic + zeros, or a little text"""
    for rel, magic, _what in totkfind.MENU:
        write(os.path.join(d, *rel.split("/")), (magic + struct.pack("<I", 1) + b"\0" * 24) if magic else b"menu text\n")
    return d


def fake_bake(d):
    """what the fake KH2 bake writes into sora-data (always the same bytes: the fake release's pins are of these)"""
    make_bakes(d)
    make_menu(d)
    # a bake Tears does not read (s320 bake2: genie_model.bin is read now, TEARS_LOK; form_roxas is not picked)
    write(os.path.join(d, "forms", "roxas_model.bin"), b"SKRG roxas")
    return d


def bake_pins():
    """{rel: {sha256, size}} of fake_bake's files Tears reads (= tools/kh2bake/expect.json of the fake release)"""
    with tempfile.TemporaryDirectory(dir=TMP) as t:
        fake_bake(t)
        rels = [totkfind.MODEL, totkfind.POSE] + [r for r, _m, _w, _e in totkfind.EXTRAS] + [r for r, _m, _w in totkfind.MENU
                                                                                         if not r.startswith("levels/")]
        return {r: {"sha256": hashlib.sha256(open(os.path.join(t, *r.split("/")), "rb").read()).hexdigest(),
                    "size": os.path.getsize(os.path.join(t, *r.split("/")))} for r in rels}


FAKE_STEAM_EXE, FAKE_EPIC_EXE = b"fake steam kh2 exe", b"fake epic kh2 exe"


def make_kh2(base, name="KINGDOM HEARTS -HD 1.5+2.5 ReMIX-", store="Steam"):
    """a fake KINGDOM HEARTS HD 1.5+2.5 ReMIX folder (the KH2 FM exe + Image/dt or Image/en/kh2_first.hed); its exe's sha1 is
    put into kh2find.KH2_BUILDS (this test process only)"""
    root = os.path.join(base, name)
    exe = FAKE_STEAM_EXE if store == "Steam" else FAKE_EPIC_EXE
    sub = "dt" if store == "Steam" else "en"
    kh2find.KH2_BUILDS[hashlib.sha1(exe).hexdigest().upper()] = (store, sub)
    write(os.path.join(root, kh2find.KH2_EXE), exe)
    write(os.path.join(root, "Image", sub, "kh2_first.hed"), b"hed")
    write(os.path.join(root, "Image", sub, "kh2_first.pkg"), b"pkg")
    return root


def make_kairi(base, name="Legend of Kairi"):
    """a folder with Sora's files (a Legend of Kairi install's data/): the --sora dev shortcut"""
    root = os.path.join(base, name)
    make_bakes(os.path.join(root, "data"))
    write(os.path.join(root, "Play Legend of Kairi.bat"), "@echo off\r\n")
    return root


def make_totk(base, name="TotK-0.5.2", release="0.5.2-rc1+9109efab", version="1.4.3", cpu="v3", kit_version=None, extra=True):
    """a TotK Recomp install as its setup leaves it (tiny files)"""
    t = os.path.join(base, name)
    rec = {"format": 1, "release": release, "version": version, "lang": "en-US",
           "steps": {"extract": {}, "lift": {}, "compile": {"cpu": cpu, "exe_sha256": "0" * 64}}}
    write(os.path.join(t, "totk-install.json"), json.dumps(rec))
    write(os.path.join(t, "exefs", "main.npdm"), b"npdm")
    write(os.path.join(t, "exefs", "main"), b"main-code")
    write(os.path.join(t, "romfs", "romfs.bin"), b"romfs")
    write(os.path.join(t, "romfs", "index.json"), "{}")
    kit = os.path.join(t, "build-kit")
    write(os.path.join(kit, "VERSION"), (kit_version or release) + "\n")
    for p in (("python", "python.exe"), ("python", "pythonw.exe"), ("llvm", "bin", "clang.exe"), ("runtime", "deps", "lib", "x.a"),
              ("bin", "ninja.exe"), ("data", "pgo-v143.profdata")):
        write(os.path.join(kit, *p), b"kit")
    write(os.path.join(t, "totk.exe"), b"their exe")
    for n in ("SDL3.dll", "libopus-0.dll", "totk_xlate.exe", "totk_xlate.id", "pipeline-cache.bin", "shader-prepared.bin"):
        write(os.path.join(t, n), n.encode())
    if extra:
        write(os.path.join(t, "nvngx_dlss.dll"), b"dlss")
        write(os.path.join(t, "shader-cache", "shader-cache.pack"), b"pack" * 100)
        write(os.path.join(t, "romfs-patches", "UI", "a.bin"), b"ui")
        write(os.path.join(t, "romfs-patches-xbox", "UI", "a.bin"), b"uix")
        write(os.path.join(t, "romfs-patches-xbox.part-123", "junk"), b"half")
    write(os.path.join(t, "totk.ini"), "# their settings\n")
    write(os.path.join(t, "profile", "save", "slot0", "progress.sav"), b"their save")
    return t


def make_release(base, name="Tears-of-the-Keyblade-0.1.0-alpha", version="0.1.0-alpha"):
    """a release folder with the files kbuild checks for (fake kit + DLL)"""
    r = os.path.join(base, name)
    write(os.path.join(r, "manifest.json"), json.dumps({"release": brand.APP_ID, "version": version}))
    write(os.path.join(r, "kit", "recomp", "gen.py"), "# fake lifter\n")
    write(os.path.join(r, "kit", "recomp", "patches-v143.txt"), "site sora main 2b0390\n")
    write(os.path.join(r, "kit", "tools", "build_game.py"), "# fake build\n")
    for t in ("make_romfs_patches.py", "button_icons.py", "kh2_prompts.py", "ultrawide_layout.py"):   # (s320 prompts)
        write(os.path.join(r, "kit", "tools", t), "# fake %s\n" % t)
    write(os.path.join(r, "kit", "tools", "data", "expected-v1.4.3.json"), "{}")
    write(os.path.join(r, "kit", "runtime", "libtotkrt.a"), b"lib v3")
    write(os.path.join(r, "kit", "runtime", "libtotkrt-v2.a"), b"lib v2")
    write(os.path.join(r, "kit", "runtime", "sora_host_win.c"), "// host\n")
    write(os.path.join(r, "bin", "sora_mod.dll"), b"MZ sora")
    # (s320 kh2bake) the bake: kit/kh2 (Legend of Kairi's kit), tools/kh2bake (its sorabuild copy + kh2bake.py), the pins
    write(os.path.join(r, "kit", "kh2", "python", "python.exe"), b"kit python")
    write(os.path.join(r, "kit", "kh2", "kit.json"), json.dumps({"src": {}}))
    write(os.path.join(r, "tools", "kh2bake", "kh2bake.py"), "# fake bake\n")
    write(os.path.join(r, "tools", "kh2bake", "sorabuild", "sorabuild.py"), "# fake sorabuild\n")
    write(os.path.join(r, "tools", "kh2bake", "expect.json"), json.dumps({"files": bake_pins()}))
    return r


def digest(path):
    """rel path -> sha256 of every file under path (the 'nothing changed here' check)"""
    out = {}
    for d, dirs, fs in os.walk(path):
        dirs.sort()
        for f in sorted(fs):
            p = os.path.join(d, f)
            out[os.path.relpath(p, path)] = hashlib.sha256(open(p, "rb").read()).hexdigest()
    return out


class FakeRunner:
    """stands in for kbuild.run_tool: the bake ("sora", with the kit's python) writes fake_bake into the config's out, lift
    writes gen/, compile writes build/totk.exe + romfs-index.bin; records every call. bad = names the bake writes wrong."""

    def __init__(self, fail=None, exe=b"MZ built totk", bad=()):
        self.calls, self.fail, self.exe, self.bad = [], fail, exe, bad

    def __call__(self, ctx, step, script, args, parse=None, python=None):
        self.calls.append((step, script, [str(a) for a in args]))
        if step == "sora":
            self.python = python
        if self.fail == step:
            if parse:
                parse("[sorabuild] kh2pick: your KH2 files differ from the original KH2 FM release (Steam / Epic)")
            return 3
        a = [str(x) for x in args]
        if step == "sora":
            cfg = json.load(open(a[a.index("--config") + 1], encoding="utf-8"))
            ctx.guard.check(cfg["out"])
            ctx.guard.check(cfg["work"])
            if parse:
                parse("[sorabuild] kh2pick: extracting the needed KH2 files from x")
                parse("[sorabuild] 2 steps, up to 3 at once (free RAM 9000 MB)")
                parse("[progress] 1/2 sora_model 1.0 s")
                parse("[progress] 2/2 fx_final 1.0 s")
            fake_bake(cfg["out"])
            write(os.path.join(cfg["work"], "done", "fx_final"), "{}")
            if cfg.get("made_for"):         # (s335 hotfix) as kh2bake.made_for_guard: the work folder's release tag
                write(os.path.join(cfg["work"], "made-for.txt"), cfg["made_for"] + "\n")
            for rel in self.bad:            # still loads (same header), but not the release's bytes
                q = os.path.join(cfg["out"], *rel.split("/"))
                write(q, open(q, "rb").read() + b"another PC's bytes")
        elif step == "lift":
            gen = a[a.index("--out") + 1]
            ctx.guard.check(gen)
            write(os.path.join(gen, "main", "chunk_000.c"), "/* lifted */\n")
            if parse:
                parse("lift: 10 chunks")
        elif step == "compile":
            out = a[a.index("--out") + 1]
            ctx.guard.check(out)
            if parse:
                parse("[1/2] cc chunk_000.c")
                parse("[2/2] cc sora_host_win.c")
                parse("compile: link")
            write(os.path.join(out, "totk.exe"), self.exe)
            write(os.path.join(out, "romfs-index.bin"), b"index")
        elif step.startswith("prompts-"):   # (s320 prompts) make_romfs_patches.py: the folder + its manifest
            out = a[a.index("--out") + 1]
            ctx.guard.check(out)
            write(os.path.join(out, "manifest.tsv"), "# path\tsize\tsha256\toriginal_sha256\n")
            write(os.path.join(out, "UI", "kh2.bin"), a[a.index("--prompts") + 1])
        return 0
