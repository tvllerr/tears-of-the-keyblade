"""mkzip: make the Tears of the Keyblade release folder + zip (dev PC only; players never run this). s319.

  python tools/sora/installer/mkzip.py --out <empty release dir> --version 0.1.0-alpha --dll <sora_mod.dll>
        --runtime-libs <dir with libtotkrt.a + libtotkrt-v2.a built from THIS tree>
        --kh2kit <Legend of Kairi's bake kit (its kit/mkkit.py output, e.g. D:/SoraBotW/sb/s310/rc/kit300)>
        [--zip <file.zip>] [--commit <hash>] [--readme <a .txt for the folder's top, e.g. templates/README - tester build.txt>]
        [--multiplayer]   (s328 tmpzip, LoK twopkg) the MULTIPLAYER download (pkgkind.py): manifest.json "multiplayer": true; --dll must be
                          the co-op driver (SORA_TOTK_NET=1 sh tools/sora/build_driver.sh: udpnet_markers kind udp); the zip is
                          Tears-of-the-Keyblade-<v>-multiplayer.zip. Without it: the single-player download (a DLL with no UDP net,
                          the old zip name, no "multiplayer" key). A DLL of the other kind stops the build before anything is written.
        [--melty --public-repo <clone of the public repo> [--public-commit <rev>]]
                          (s336 melty, Melty's review) the MELTY build of either kind (pkgkind.py): no self-updater (selfupdate.py +
                          sigcheck.py left out, pkgkind.MELTY_SKIP; its install writes no Update .bat), manifest.json "melty": true,
                          the zip Tears-of-the-Keyblade-<v>[-multiplayer]-melty.zip. Exact source: manifest.json "commit" is the
                          PUBLIC commit (the clone's HEAD or --public-commit), which must be on a pushed branch of that clone
                          (refs/remotes: push + git fetch first), and this tree must be that commit's source: no uncommitted or
                          untracked file under SOURCE_PATHS, HEAD's files there = the public commit's (export-ignore'd
                          tools/sora/melty aside), and every packed file = its blob in the public commit (check_public_source,
                          packed_problems). Build bin/sora_mod.dll + the runtime libraries from this same clean HEAD.
                          Steps: DESIGN.md "The Melty build".

  The two runtime libraries (TotK Recomp's runtime + Sora's draw pass) are built from this tree the way TotK Recomp's own
  tools/make_release.py runtime_lib() builds them (one per CPU level, x86-64-v3 and v2):
      python tools/build_game.py --make-runtime-lib --toolchain <llvm> --cpu v3 --version v143 --deps <deps> --ninja <ninja>
             --gen generated/v143 --out <scratch>/rtlib-v3 [--pgo <pgo-v143.profdata>]        (then --cpu v2 the same)
  (--toolchain / --deps / --ninja / --pgo may be READ from a TotK Recomp 0.5.2-rc1 install's build-kit.)

Release folder (= what the player unpacks; the installer's root is this folder, and everything it builds stays in it):
  Install Tears of the Keyblade.cmd   starts tools/installer/start.ps1 (finds the TotK Recomp install, runs its python)
  manifest.json                       release, version, TotK Recomp release + game update it is for, source commit, sha256 of
                                      every file
  bin/sora_mod.dll                    Sora's driver DLL (loaded by totk.exe from its own folder)
  kit/recomp/                         TotK Recomp's lifter + this tree's patches-v143.txt (Sora's game-thread hook site)
  kit/tools/                          the tools build_game.py and gen.py import (make_release.TOOLS_FILES / TOOLS_DIRS)
  kit/runtime/                        libtotkrt.a, libtotkrt-v2.a, the runtime headers, the install-side sources
  tools/installer/                    this folder without its tests and dev tools
  tools/kh2bake/                      (s320 kh2bake) the KH2 bake: kh2bake.py + sorabuild/ (Legend of Kairi's, COPIED:
                                      tools/sora/kh2bake/COPIED_FROM.txt) + expect.json (the pins of the baked files)
  kit/kh2/                            Legend of Kairi's bake kit (python 3.12 + numpy/Pillow/oead, dotnet 8, ffmpeg, openkh,
                                      vgmstream, the built bake tools), without its installer_host; kit.json's source hashes
                                      must fit the sorabuild copy (sb.kit_stale)
  LICENSES/                           the repo's LICENSE (MIT), THIRD_PARTY_NOTICES.md, the font license
Nothing of the game and nothing of KH2 goes in (check_content + kh2_lint run over the folder; a hit stops the build): the
player's PC builds totk.exe from their own TotK Recomp install, and bakes Sora's files from their own KINGDOM HEARTS.
"""
import argparse
import fnmatch
import hashlib
import json
import os
import shutil
import subprocess
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import brand  # noqa: E402
import pkgkind  # noqa: E402  (s328 tmpzip: the single-player / multiplayer download names + manifest key)
import udpnet_markers  # noqa: E402  (s328 tmpzip: the DLL of each download: no UDP net / the UDP room)
import meltycheck  # noqa: E402  (s341 tmeltynet: Melty's connector only in the Melty multiplayer DLL, nothing of Melty's in a GitHub zip)

REPO = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
DEV_ONLY = {"mkzip.py", "signrel.py", "make_icon.py", "fakes.py", "run_tests.py", "DESIGN.md", "templates",
            "udpnet_markers.py", "meltycheck.py"}      # (s328 tmpzip: dev check of the DLL kind; pkgkind.py ships, selfupdate + kgame import it)
# the tools/ files gen.py + build_game.py need (a subset of make_release.TOOLS_FILES: the installer runs only those two)
TOOLS_FILES = ["build_game.py", "build_shaders.py", "check_content.py", "check_isa.py", "hostmem.py", "romfs_index.py",
               # (s320 prompts) the install's prompts step: kbuild.PROMPT_TOOLS
               "make_romfs_patches.py", "button_icons.py", "kh2_prompts.py", "ultrawide_layout.py"]
TOOLS_DIRS = ["data"]                       # data/: expected-v<version>.json (build_game.py --expected)
RUNTIME_SUFFIXES = {".h", ".inc", ".ico"}   # = make_release.RUNTIME_SUFFIXES
KH2BAKE_SRC = os.path.normpath(os.path.join(HERE, "..", "kh2bake"))
KH2BAKE_DEV = {"pin_expect.py", "COPIED_FROM.txt", "dev"}     # tools/sora/kh2bake files that stay on the dev PC
# (s336 melty, Melty's review: "remove dev-only files from the player zip") sorabuild dev tools left out at PACKING time: the tree keeps
# Legend of Kairi's copy byte for byte (COPIED_FROM.txt), and none of them is a kit source (sb.KIT_SRC: cs/*, hud/hudbake,
# fx/trigjson and fxrec's FXREC_SRC / KH2MOT_SRC .c/.h only), so sb.kit_stale is unchanged. cmpone.sh = an effect compare with dev
# PC paths; cmpall.sh runs cmpone.sh; fetch_vgmstream.py downloads vgmstream-cli (the release's kit/kh2 has the pinned one, and
# kh2bake.vgm_problem stops a bake in plain words before sorabuild could point a player at this file)
KH2BAKE_PLAYER_SKIP = {"sorabuild/fxrec/cmpone.sh", "sorabuild/fxrec/cmpall.sh", "sorabuild/sounds/fetch_vgmstream.py"}
KIT_SKIP = ("tools/installer_host/",)       # Legend of Kairi's installer host: not used by Tears

# (s320 kh2bake) kh2_lint: nothing baked from or extracted out of KINGDOM HEARTS may ship (the player bakes it on their PC).
# The magics of every sorabuild bake (Legend of Kairi tools/sorabuild: sorabake / partybake / hudbake / fx, sfx packers);
# SKKB (our own Keyblade models, tools/kh2bake/sorabuild/ours/kb/*.skkb) is not one of them.
BAKE_MAGICS = {b"SKRG", b"SKRP", b"SKRM", b"SKRH", b"SKSF", b"SKFX", b"SKHD", b"SKCM", b"SKCP", b"SKCQ", b"SKIP", b"SKLK",
               b"SKLV", b"SKDR", b"SKDM", b"SKPT", b"SKRF", b"SRAG"}
BAKE_NAMES = ["*.bin", "camp_text.txt", "kh2_sora_levels.json", "kh2_sora_levels*.h", "kh2_keyblades.json", "kh2_items.json", "kh2_abilities.json"]   # (s320 menub: + the Keyblade rows)
# (s320 fixrev, review #19) bakes named by their folder, matched on the path in the release (params_bake.py's 40 KH2 tables
# sstm.json, fmlv.json, body_*.json ...: plain names, caught only by the folder names before)
BAKE_PATHS = ["*params/*.json"]
# KINGDOM HEARTS II's own file kinds (kit/kh2_files.json of the sorabuild copy) + its archives
KH2_EXT = (".mdlx", ".mset", ".a.us", ".a.fm", ".a.jp", ".a.uk", ".scd", ".bar", ".2ld", ".2dd", ".dpd", ".mag", ".imd", ".imz",
           ".bdx", ".hed", ".pkg", ".dds", ".pax", ".apdx", ".mdls", ".arc", ".bop", ".vsb", ".vas", ".wd", ".vag")
MEDIA_EXT = (".wav", ".png", ".ogg", ".tga", ".bmp", ".jpg", ".jpeg", ".gif", ".webm", ".mp4")
MEDIA_OK = ("tools/kh2bake/sorabuild/ours/", "tools/kh2bake/sorabuild/logo/")   # our own Keyblades / logo (Legend of Kairi's)
BAD_DIRS = {"extracted", "work", "sora-data", "build-cache", "data"}             # a bake's or an extract's folders


def sha256(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def install_side(repo):
    """build_game.INSTALL_SIDE of this tree, read from its source (importing build_game would need its environment)"""
    import re
    src = open(os.path.join(repo, "tools", "build_game.py"), encoding="utf-8").read()
    m = re.search(r"^INSTALL_SIDE = \{([^}]*)\}", src, re.M)
    if not m:
        raise SystemExit("mkzip: INSTALL_SIDE not found in tools/build_game.py")
    return sorted(x.strip().strip("'\"") for x in m.group(1).split(",") if x.strip())


_COPIED = None       # (s336 melty) {release path: source path} of one build_folder run (packed_problems)


def copy(src, dst):
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copy2(src, dst)
    if _COPIED is not None:
        _COPIED[os.path.abspath(dst)] = os.path.abspath(src)


def copy_dir(src, dst, keep=lambda rel: True):
    for d, dirs, fs in os.walk(src):
        dirs[:] = sorted(x for x in dirs if x != "__pycache__")
        for f in sorted(fs):
            p = os.path.join(d, f)
            rel = os.path.relpath(p, src).replace(os.sep, "/")
            if keep(rel):
                copy(p, os.path.join(dst, rel))


def copy_kh2bake(out, src=KH2BAKE_SRC):
    """(s320 baketest, split out of copy_kh2) tools/kh2bake as the release has it (test_bakelaunch.py starts the bake from this
    very copy) -> its folder"""
    tk = os.path.join(out, "tools", "kh2bake")
    copy_dir(src, tk, lambda r: r.split("/")[0] not in KH2BAKE_DEV and r not in KH2BAKE_PLAYER_SKIP and not r.endswith(".pyc"))
    return tk


def copy_kh2(out, kh2kit, src=KH2BAKE_SRC):
    """(s320 kh2bake) tools/kh2bake (the bake wrapper + Legend of Kairi's sorabuild, copied) and kit/kh2 (its kit); the kit's
    tools must be built from these very sources (sorabuild sb.kit_stale, as Legend of Kairi's mkzip checks)"""
    kj = os.path.join(kh2kit or "", "kit.json")
    if not kh2kit or not os.path.isfile(kj) or not os.path.isfile(os.path.join(kh2kit, "python", "python.exe")):
        raise SystemExit("mkzip: --kh2kit %s is not a Legend of Kairi bake kit (kit.json + python/python.exe)" % kh2kit)
    if not os.path.isfile(os.path.join(src, "expect.json")):
        raise SystemExit("mkzip: %s has no expect.json (make it with pin_expect.py from a real bake)" % src)
    tk = copy_kh2bake(out, src)
    sys.path.insert(0, os.path.join(tk, "sorabuild"))
    try:
        import sb
        stale = sb.kit_stale(json.load(open(kj, encoding="utf-8")))
    finally:
        sys.path.pop(0)
        sys.modules.pop("sb", None)
    if stale:
        raise SystemExit("mkzip: the kit's %s were built from other sources than tools/kh2bake/sorabuild (rebuild the kit with "
                         "Legend of Kairi's kit/mkkit.py from the commit in COPIED_FROM.txt)" % ", ".join(stale))
    copy_dir(kh2kit, os.path.join(out, "kit", "kh2"), lambda r: not r.startswith(KIT_SKIP) and "__pycache__/" not in r)


def kh2_lint(out):
    """(s320 kh2bake) -> [problems]: a KH2 bake (by magic or name), a KINGDOM HEARTS file kind, media outside our own folders,
    a bake's / extract's folder. The release carries the tools only; every KH2-derived byte is made on the player's PC."""
    bad = []
    for d, dirs, fs in os.walk(out):
        for n in dirs:
            if n.lower() in BAD_DIRS and os.path.relpath(os.path.join(d, n), out).replace(os.sep, "/") != "kit/tools/data":
                rel = os.path.relpath(os.path.join(d, n), out).replace(os.sep, "/")
                if not rel.startswith("kit/kh2/python/"):          # the kit's python packages have their own data/ dirs
                    bad.append(rel + "/  (a bake's or an extract's folder)")
        for n in fs:
            p = os.path.join(d, n)
            rel = os.path.relpath(p, out).replace(os.sep, "/")
            low = n.lower()
            with open(p, "rb") as f:
                head = f.read(4)
            if head in BAKE_MAGICS:
                bad.append(rel + "  (a KH2 bake: %s)" % head.decode())
            elif (any(fnmatch.fnmatch(low, g) for g in BAKE_NAMES) or any(fnmatch.fnmatch(rel.lower(), g) for g in BAKE_PATHS)) \
                    and not rel.startswith(MEDIA_OK[0]):   # ours/hud/camp_text.txt = ours
                bad.append(rel + "  (named like a KH2 bake)")
            elif low.endswith(KH2_EXT):
                bad.append(rel + "  (a KINGDOM HEARTS file kind)")
            elif low.endswith(MEDIA_EXT) and not rel.startswith(MEDIA_OK):
                bad.append(rel + "  (a picture / sound outside our own folders)")
    return bad


# (s336 melty, Melty's review: "push the exact source") the paths a Melty zip's source check compares: everything mkzip packs
# from this tree (recomp/, runtime/, tools/, LICENSE, THIRD_PARTY_NOTICES.md) + the sources of the DLL (tools/sora/driver,
# third_party/legend-of-kairi) and of the runtime libraries (runtime/)
SOURCE_PATHS = ("LICENSE", "THIRD_PARTY_NOTICES.md", "recomp", "runtime", "tools", "third_party")
EXPORT_SKIP = ("tools/sora/melty/",    # .gitattributes export-ignore: dev only, never in the public tree
               "third_party/legend-of-kairi/runtime/melty/")    # (s341 tmeltynet) Melty's connector: not MIT, never public


def git(repo, *args):
    try:
        r = subprocess.run(["git", "-C", repo] + list(args), capture_output=True, text=True, encoding="utf-8", errors="replace")
    except OSError as e:
        raise SystemExit("mkzip: git did not run (%s)" % e)
    if r.returncode:
        raise SystemExit("mkzip: git %s in %s: %s" % (" ".join(args[:3]), repo, (r.stderr or r.stdout).strip()[:300]))
    return r.stdout


def tree_blobs(repo, rev):
    """{path: blob sha1} of rev under SOURCE_PATHS, export-ignore'd paths left out"""
    out = {}
    for ln in git(repo, "ls-tree", "-r", "--full-tree", rev, "--", *SOURCE_PATHS).splitlines():
        meta, _, path = ln.partition("\t")
        parts = meta.split()
        if len(parts) == 3 and parts[1] == "blob" and not path.startswith(EXPORT_SKIP):
            out[path] = parts[2]
    return out


def blob_sha(data):
    return hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest()


def check_public_source(repo, public, rev="HEAD"):
    """(s336 melty) -> (the public commit, [problems]): the commit is on a pushed branch of the public clone (a refs/remotes ref
    holds it: no network here, so `git fetch` the clone first), this tree has no uncommitted / untracked file under SOURCE_PATHS,
    and its HEAD's files there are the public commit's (the export is `git archive <dev commit>` + the public README, so the source
    files keep their blobs)."""
    if not public or not os.path.isdir(public):
        return "", ["--public-repo %s is not a folder (a clone of the public repo)" % public]
    commit = git(public, "rev-parse", "--verify", rev + "^{commit}").strip()
    bad = []
    if not git(public, "for-each-ref", "--contains", commit, "--format=%(refname)", "refs/remotes").strip():
        bad.append("the public commit %s is on no pushed branch of %s (push it, then git fetch, and pack again)" % (commit[:12], public))
    dirty = [ln for ln in git(repo, "status", "--porcelain", "--untracked-files=all", "--", *SOURCE_PATHS).splitlines()
             if ln[3:].strip('"') and not ln[3:].strip('"').startswith(EXPORT_SKIP)]
    if dirty:
        bad.append("this tree has %d uncommitted or untracked file(s) under %s, e.g. %s" % (len(dirty), ", ".join(SOURCE_PATHS), dirty[0][3:]))
    # (review341m F3) tree_blobs leaves EXPORT_SKIP out of both sides: the public commit must not hold any of it at all (a hand-made
    # public commit with Melty's connector would else still be "SOURCE OK")
    leaked = [p for p in git(public, "ls-tree", "-r", "--name-only", "--full-tree", commit, "--", *[s.rstrip("/") for s in EXPORT_SKIP]).splitlines() if p]
    if leaked:
        bad.append("the public commit %s holds %d dev-only file(s) (export-ignore: %s), e.g. %s"
                   % (commit[:12], len(leaked), ", ".join(EXPORT_SKIP), ", ".join(leaked[:3])))
    dev, pub = tree_blobs(repo, "HEAD"), tree_blobs(public, commit)
    diff = sorted(p for p in set(dev) | set(pub) if dev.get(p) != pub.get(p))
    if diff:
        bad.append("this tree's HEAD and the public commit %s differ in %d file(s), e.g. %s" % (commit[:12], len(diff), ", ".join(diff[:5])))
    return commit, bad


def packed_problems(out, repo, public, commit, copied):
    """(s336 melty) every release file copied out of this tree has the bytes of its blob in the public commit (git's text files are
    stored with LF: a CRLF working copy, *.cmd / *.ps1 / *.bat, is compared with LF line ends too). Only SOURCE_PATHS files are
    compared: a DLL / runtime library built inside the tree (game/, build/: git-ignored) is a built output like one built outside
    it (review336m F1). -> [problems]"""
    pub = tree_blobs(public, commit)
    root, bad = os.path.normcase(os.path.abspath(repo)) + os.sep, []
    for dst, src in sorted(copied.items()):
        if not os.path.normcase(os.path.abspath(src)).startswith(root):
            continue        # the DLL, the runtime libraries, the bake kit: built / made outside the tree
        rel = os.path.relpath(src, repo).replace(os.sep, "/")
        if not any(rel == p or rel.startswith(p + "/") for p in SOURCE_PATHS):
            continue        # (review336m F1) built inside the tree: game/sora_mod.dll (build_driver.sh's default), build/...
        with open(dst, "rb") as f:
            data = f.read()
        want = pub.get(rel)
        if want not in (blob_sha(data), blob_sha(data.replace(b"\r\n", b"\n"))):
            bad.append("%s (from %s) is %s in the public commit" % (os.path.relpath(dst, out).replace(os.sep, "/"), rel,
                                                                    "not" if want is None else "different"))
    return bad


UPDATER_WORDS = (brand.UPDATER, "Update.bat", "selfupdate")
# (s336 melty) a --readme's @UPDATES@: the GitHub downloads' line as the tester README had it; the Melty build has no Update .bat
GITHUB_UPDATES = 'Updates: run "%s".' % brand.UPDATER
MELTY_UPDATES = "Updates come through Melty."


def melty_lint(out):
    """(s336 melty) -> [problems]: the Melty build has no self-updater file (pkgkind.MELTY_SKIP)"""
    bad = []
    for d, dirs, fs in os.walk(out):
        for n in fs:
            if n in pkgkind.MELTY_SKIP:
                bad.append(os.path.relpath(os.path.join(d, n), out).replace(os.sep, "/") + "  (the self-updater: not in the Melty build)")
    return bad


def readme_problems(text):
    """(s336 melty) -> [problems]: a Melty build's README names no Update .bat / selfupdate (it has none: updates come through Melty)"""
    hit = [w for w in UPDATER_WORDS if text and w.lower() in text.lower()]
    return ["the README names %s: the Melty build has no self-updater (updates come through Melty)" % hit[0]] if hit else []


def kind_mismatch(multi, dll, version, zip_path=None, kind=None, melty=False, connector=None):
    """(s328 tmpzip, LoK mkzip.kind_mismatch) -> [problems]: the DLL must be the one of the download being built (single player =
    no UDP net, multiplayer = the SORA_TOTK_NET=1 driver with the UDP room) and the zip must have the name Update looks for
    (pkgkind.win_asset). kind: tests (udpnet_markers.kind)"""
    bad = []
    want = "udp" if multi else "none"
    try:
        got = (kind or udpnet_markers.kind)(dll)
    except OSError as e:
        return ["cannot read the DLL %s (%s)" % (dll, e)]
    if got != want:
        bad.append("%s is %s, but this is the %s download (single player = SORA_TOTK_NET unset: build_driver.sh as is, multiplayer = "
                   "SORA_TOTK_NET=1 build_driver.sh, with --multiplayer)" % (
                       dll, "a multiplayer DLL" if got == "udp" else "a DLL without UDP net" if got == "none" else got,
                       pkgkind.label(multi)))
    # (s341 tmeltynet, LoK s223 meltycheck) Melty's connector (build_driver.sh SORA_TOTK_MELTY=1) is in the Melty MULTIPLAYER DLL and
    # in no other: a GitHub download never carries Melty's client (LoK: its GitHub DLL is NO_MELTY), the Melty single-player one has no
    # room. connector: tests (meltycheck.dll_markers)
    if not bad:
        try:
            has = (connector or meltycheck.dll_markers)(dll)
        except OSError as e:
            return ["cannot read the DLL %s (%s)" % (dll, e)]
        if melty and multi and not has:
            bad.append("%s has no Melty connector, but this is the Melty multiplayer download (build it with SORA_TOTK_NET=1 "
                       "SORA_TOTK_MELTY=1 build_driver.sh: Melty's co-op runs on Melty Net only)" % dll)
        elif has and not (melty and multi):
            bad.append("%s has Melty's connector (%s), but this is the %s download (only the Melty multiplayer DLL may: build "
                       "without SORA_TOTK_MELTY)" % (dll, ", ".join(has), pkgkind.label(multi, melty)))
    if zip_path and os.path.basename(zip_path) != pkgkind.win_asset(version, multi, melty):
        if melty:           # (s336 melty) no updater looks for it: the name only tells the kinds apart
            bad.append("the zip is named %s, but the %s download of %s is %s" % (os.path.basename(zip_path), pkgkind.label(multi, True),
                                                                               version, pkgkind.win_asset(version, multi, True)))
        else:
            bad.append("the zip is named %s, but Update Tears of the Keyblade looks for %s for the %s download of %s (the name is part "
                       "of what is signed)" % (os.path.basename(zip_path), pkgkind.win_asset(version, multi), pkgkind.label(multi), version))
    return bad


def build_folder(out, version, dll, libs, repo=REPO, commit="", kh2kit=None, kh2src=KH2BAKE_SRC, readme=None, multi=False,
                 melty=False, public=None, public_rev="HEAD", source_check=None, packed_check=None):
    """melty (s336) = the Melty build: public = the public clone; source_check / packed_check = tests' stand-ins of
    check_public_source / packed_problems"""
    global _COPIED
    if os.path.exists(out) and os.listdir(out):
        raise SystemExit("mkzip: %s is not empty" % out)
    for n in ("libtotkrt.a", "libtotkrt-v2.a"):
        if not os.path.isfile(os.path.join(libs, n)):
            raise SystemExit("mkzip: %s missing in %s" % (n, libs))
    if not os.path.isfile(dll):
        raise SystemExit("mkzip: no DLL %s" % dll)
    wrong = kind_mismatch(multi, dll, version, melty=melty)   # (s328 tmpzip) before anything is written; (s342) melty: the Melty
    # multiplayer DLL carries Melty's connector (without melty= the check took it for the GitHub multiplayer download)
    if wrong:
        raise SystemExit("mkzip: nothing was packed:\n  " + "\n  ".join(wrong))
    text = None
    if readme:              # (s320 tester) a plain-words note for the folder's top (in the manifest; check_content + kh2_lint see it)
        if not readme.lower().endswith(".txt") or not os.path.isfile(readme):
            raise SystemExit("mkzip: --readme %s is not a .txt file" % readme)
        text = open(readme, encoding="utf-8").read().replace("@VERSION@", version)      # the placeholders: @VERSION@, @UPDATES@
        text = text.replace("@UPDATES@", MELTY_UPDATES if melty else GITHUB_UPDATES)    # (s336 melty) how updates come, per kind
        todo = [ln for ln in text.splitlines() if "@TODO@" in ln]                         # (s324 relprep) a spot left to fill
        if todo:            # (checked before anything is copied)
            raise SystemExit("mkzip: --readme %s still has %d @TODO@ line(s), fill them first: %s" % (readme, len(todo), todo[0][:100]))
    if melty:               # (s336 melty) before anything is copied: the README, then the exact public source
        bad = readme_problems(text)
        if bad:
            raise SystemExit("mkzip: nothing was packed:\n  " + "\n  ".join(bad))
        pub_commit, bad = (source_check or check_public_source)(repo, public, public_rev)
        if bad:
            raise SystemExit("mkzip: the Melty build must come from a pushed public commit; nothing was packed:\n  " + "\n  ".join(bad))
        if commit and commit != pub_commit:
            raise SystemExit("mkzip: --commit %s is not the public commit %s (leave --commit out for the Melty build)" % (commit, pub_commit))
        commit = pub_commit
    os.makedirs(out, exist_ok=True)
    _COPIED = {} if melty else None
    kit = os.path.join(out, "kit")
    copy_dir(os.path.join(repo, "recomp"), os.path.join(kit, "recomp"), lambda r: r.endswith((".py", ".txt")))
    for f in TOOLS_FILES:
        copy(os.path.join(repo, "tools", f), os.path.join(kit, "tools", f))
    for d in TOOLS_DIRS:
        copy_dir(os.path.join(repo, "tools", d), os.path.join(kit, "tools", d), lambda r: not r.endswith(".md"))
    rt = os.path.join(repo, "runtime")
    copy_dir(rt, os.path.join(kit, "runtime"), lambda r: os.path.splitext(r)[1] in RUNTIME_SUFFIXES)
    for n in install_side(repo):
        copy(os.path.join(rt, n), os.path.join(kit, "runtime", n))
    for n in ("libtotkrt.a", "libtotkrt-v2.a"):
        copy(os.path.join(libs, n), os.path.join(kit, "runtime", n))
    copy(dll, os.path.join(out, "bin", "sora_mod.dll"))
    copy_dir(HERE, os.path.join(out, "tools", "installer"),
             lambda r: r.split("/")[0] not in DEV_ONLY and not os.path.basename(r).startswith("test_")
             and not (melty and r in pkgkind.MELTY_SKIP))     # (s336 melty) the Melty build: no self-updater
    copy(os.path.join(HERE, "templates", "Install %s.cmd" % brand.NAME), os.path.join(out, "Install %s.cmd" % brand.NAME))
    for n, dst in (("LICENSE", "LICENSE.txt"), ("THIRD_PARTY_NOTICES.md", "THIRD_PARTY_NOTICES.md")):
        if os.path.isfile(os.path.join(repo, n)):
            copy(os.path.join(repo, n), os.path.join(out, "LICENSES", dst))
    copy(os.path.join(HERE, "ui", "fonts", "FiraSans-OFL.txt"), os.path.join(out, "LICENSES", "FiraSans-OFL.txt"))
    copy_kh2(out, kh2kit, kh2src)
    if readme:              # (the text was read + checked above)
        with open(os.path.join(out, os.path.basename(readme)), "w", encoding="utf-8", newline="\r\n") as f:
            f.write(text)                                                                 # CRLF: Notepad on any Windows
    copied, _COPIED = _COPIED, None
    if melty:               # (s336 melty) the packed sources = the public commit's blobs; no self-updater file
        bad = melty_lint(out) + (packed_check or packed_problems)(out, repo, public, commit, copied)
        if bad:
            raise SystemExit("mkzip: the Melty build does not match the public commit %s:\n  %s" % (commit[:12], "\n  ".join(bad[:20])))
    files = {}
    for d, dirs, fs in os.walk(out):
        dirs.sort()
        for f in sorted(fs):
            p = os.path.join(d, f)
            files[os.path.relpath(p, out).replace(os.sep, "/")] = sha256(p)
    if not commit:
        try:
            commit = subprocess.run(["git", "-C", repo, "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
        except OSError:
            commit = ""
    man = {"release": brand.APP_ID, "name": brand.NAME, "version": version, "upstream_release": brand.UPSTREAM_RELEASE,
           "game_version": brand.GAME_VERSION, "channel": brand.CHANNEL, "commit": commit, "single_player": not multi, "files": files}
    if multi:               # (s328 tmpzip) no key = single player (pkgkind.is_multi): the single-player manifest stays as it was
        man["multiplayer"] = True
    if melty:               # (s336 melty) no key = a GitHub download (pkgkind.is_melty): their manifests stay as they were
        man["melty"] = True
    with open(os.path.join(out, "manifest.json"), "w", encoding="utf-8", newline="\n") as f:
        json.dump(man, f, indent=1)
    check(out, repo)
    bad = kh2_lint(out)
    if bad:
        raise SystemExit("mkzip: KH2-derived files in the release folder:\n" + "\n".join(bad))
    print("mkzip: kh2_lint: no hit")
    if not melty:           # (s341 tmeltynet, LoK mkzip s223) a GitHub download: nothing of Melty's (its connector, its bridge)
        bad = meltycheck.scan(out)
        if bad:
            raise SystemExit("mkzip: Melty's content in a GitHub download (only the Melty build may carry it):\n  " + "\n  ".join(bad[:20]))
        print("mkzip: meltycheck: nothing of Melty's")
    return man


def check(out, repo=REPO):
    """TotK Recomp's check_content over every file (game content, keys, generated code); a hit stops the build"""
    sys.path.insert(0, os.path.join(repo, "tools"))
    from pathlib import Path
    import check_content
    bad = []
    for d, dirs, fs in os.walk(out):
        if os.path.normcase(d) == os.path.normcase(os.path.join(out, "kit")):
            dirs[:] = [x for x in dirs if x != "kh2"]    # the third-party bake kit (python, dotnet, ffmpeg): kh2_lint scans it
        for f in fs:
            p = Path(d) / f
            bad += ["%s: %s" % (p.relative_to(out), x) for x in check_content.problems_for(p, allow_large=True)]
    if bad:
        raise SystemExit("mkzip: game-derived content in the release folder:\n" + "\n".join(bad))
    print("mkzip: check_content: no hit")


def write_zip(out, zpath, version, multi=False, melty=False):
    top = pkgkind.zip_top(version, multi, melty)
    with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for d, dirs, fs in os.walk(out):
            dirs.sort()
            for f in sorted(fs):
                p = os.path.join(d, f)
                z.write(p, top + "/" + os.path.relpath(p, out).replace(os.sep, "/"))
    print("mkzip: wrote %s" % zpath)


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    ap.add_argument("--version", default=brand.DEFAULT_VERSION)
    ap.add_argument("--dll", required=True)
    ap.add_argument("--runtime-libs", required=True)
    ap.add_argument("--kh2kit", required=True, help="Legend of Kairi's bake kit (kit/mkkit.py output) that fits the sorabuild copy")
    ap.add_argument("--zip")
    ap.add_argument("--commit", default="")
    ap.add_argument("--readme", help="a .txt copied to the release folder's top (s320: the tester build's README)")
    ap.add_argument("--multiplayer", action="store_true",
                    help="(s328 tmpzip) the multiplayer download: the SORA_TOTK_NET=1 DLL, manifest.json multiplayer: true, the zip "
                         "name %s" % pkgkind.win_asset("<v>", True))
    ap.add_argument("--melty", action="store_true",
                    help="(s336) the Melty build: no self-updater, manifest.json melty: true, the zip name %s; needs --public-repo"
                         % pkgkind.win_asset("<v>", False, True))
    ap.add_argument("--public-repo", help="(--melty) a clone of the public repo, fetched: its commit becomes the manifest's commit")
    ap.add_argument("--public-commit", default="HEAD", help="(--melty) the public commit (default: the clone's HEAD)")
    a = ap.parse_args(argv)
    if a.zip and os.path.basename(a.zip) != pkgkind.win_asset(a.version, a.multiplayer, a.melty):
        raise SystemExit("mkzip: the zip must be named %s%s" % (pkgkind.win_asset(a.version, a.multiplayer, a.melty),
                                                               "" if a.melty else " (the name is part of what is signed)"))
    if a.melty and not a.public_repo:
        raise SystemExit("mkzip: --melty needs --public-repo <clone of the public repo> (Melty checks the source at the manifest's commit)")
    man = build_folder(os.path.abspath(a.out), a.version, a.dll, a.runtime_libs, commit=a.commit, kh2kit=a.kh2kit,
                       readme=a.readme, multi=a.multiplayer, melty=a.melty, public=a.public_repo, public_rev=a.public_commit)
    print("mkzip: %s %s (%s), %d files%s" % (brand.NAME, a.version, pkgkind.label(a.multiplayer, a.melty), len(man["files"]),
                                             ", public commit %s" % man["commit"] if a.melty else ""))
    if a.zip:
        write_zip(os.path.abspath(a.out), a.zip, a.version, a.multiplayer, a.melty)
    return 0


if __name__ == "__main__":
    sys.exit(main())
