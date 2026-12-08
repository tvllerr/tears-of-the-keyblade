"""Tears of the Keyblade: the install's `logo` step (s324 logo), in its own file; kbuild.py registers it with one call
(register). The title screen's "Tears of the Keyblade" logo, made the way Legend of Kairi makes its KAIRI logo: at install, from
the player's own files, nothing shipped.

  1. TotK's UI/LayoutArchive/Title.Product.140.Nin_NX_NVN.blarc.zs from the player's romfs (shrines.Romfs, read only), checked
     against TotK 1.4.3's SHA-256 and zstd-decoded with the romfs' own dictionary -> build-cache/logo/Title.blarc
  2. tools/kh2bake/logo_tears.py on the bake kit's python (it has Pillow, which Legend of Kairi's kbpaint.py needs): the Kingdom
     Key from the player's KINGDOM HEARTS (the bake's sorabake + KH2 extract in build-cache/kh2bake/work, `sorabake kbexport
     W_EX010`), the logo texture redrawn -> its swizzled bytes, <root>/sora-data/logo/tears_title_logo.bin (OUT; LoK's
     data/logo/Logo3DGameTitle_00.bin)

totk.exe reads that file at start while TOTK_SORA_LOGO is on (default on) and serves TotK's two layout archives with the logo
(Common and Title, as the port's folders or a mod serve them; made again at each start, ~0.2 s; runtime/sora_logo.h,
sora_logo.c, romfs.c sora_logo_overlay). Not fatal: on any failure the step logs why, leaves no file, and the title screen keeps
TotK's own logo; the next Install tries again. The uninstall removes it with sora-data.
"""
import hashlib
import os
import shutil

import brand
import shrines

TITLE = "UI/LayoutArchive/Title.Product.140.Nin_NX_NVN.blarc.zs"
TITLE_SHA = "690ab77d71700b08ba889a69a84934a4cded9d25b61bf9acbd6ff594e4491da8"   # TotK 1.4.3's, measured s324
OUT = ("logo", "tears_title_logo.bin")   # under sora-data: = runtime/sora_logo.h SORA_LOGO_FILE
SIZE = 172032                            # = runtime/sora_logo.h SORA_LOGO_SIZE
SCRIPT = ("tools", "kh2bake", "logo_tears.py")
TOOLS = (("tools", "kh2bake", "logo_tears.py"), ("tools", "kh2bake", "astc4.py"))
LOK_LOGO = ("tools", "kh2bake", "sorabuild", "logo")   # Legend of Kairi's kbpaint / swz / sarc / bntx (the copy)


def _sha(b):
    return hashlib.sha256(b).hexdigest()


def out_path(ctx):
    return os.path.join(ctx.root, brand.SORA_DATA, *OUT)


def inputs(ctx):
    """-> (sorabake exe, KH2 extract, the kit's .NET folder) of the Sora bake (kbuild run_bake: config kh2img -> work/kh2)"""
    work = os.path.join(ctx.root, brand.BUILD_CACHE, "kh2bake", "work")
    return (os.path.join(work, "cs", "sorabake", "sorabake.exe"), os.path.join(work, "kh2"),
            os.path.join(ctx.release, "kit", "kh2", "dotnet"))


def make(ctx, run):
    """steps 1-2 above; run = kbuild.run_tool-like (ctx, step, script, args, python=) -> exit code. -> the record"""
    import kbuild
    work = ctx.guard.path(brand.BUILD_CACHE, "logo")
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    rom = shrines.Romfs(ctx.totk["romfs"])
    try:
        raw = rom.raw(TITLE)
        if _sha(raw) != TITLE_SHA:
            raise ValueError("%s is not TotK 1.4.3's (SHA-256 %s)" % (TITLE, _sha(raw)))
        arc = rom.get(TITLE)
    finally:
        rom.close()
    src = os.path.join(work, "Title.blarc")
    with open(src, "wb") as f:
        f.write(arc)
    sorabake, kh2, dotnet = inputs(ctx)
    for p in (sorabake, kh2):
        if not os.path.exists(p):
            raise ValueError("%s is missing (the Sora bake makes it)" % p)
    tex = os.path.join(work, "tears_title_logo.bin")
    ctx.progress("logo", 0.2, "drawing the Kingdom Key into TotK's logo")
    code = run(ctx, "logo", os.path.join(ctx.release, *SCRIPT),
               [src, tex, os.path.join(work, "kb"), "--sorabake", sorabake, "--kh2", kh2, "--dotnet", dotnet],
               python=kbuild.bake_python(ctx))
    if code:
        raise ValueError("logo_tears.py exit code %d (log: %s)" % (code, os.path.join(ctx.root, brand.BUILD_CACHE, "logs",
                                                                                      "logo.log")))
    if not os.path.isfile(tex) or os.path.getsize(tex) != SIZE:
        raise ValueError("logo_tears.py wrote %s bytes, not %d" % (os.path.getsize(tex) if os.path.isfile(tex) else "no",
                                                                    SIZE))
    with open(tex, "rb") as f:
        data = f.read()
    final = ctx.guard.path(brand.SORA_DATA, *OUT)
    os.makedirs(os.path.dirname(final), exist_ok=True)
    os.replace(tex, final)
    shutil.rmtree(work, ignore_errors=True)
    return {"sha256": _sha(data), "size": len(data)}


def step_logo(ctx):
    """(s324 logo) the title logo -> <root>/sora-data/logo/tears_title_logo.bin. Not fatal: TotK's logo stays (logged)."""
    import kbuild
    ctx.progress("logo", 0.05, "reading TotK's title screen")
    try:
        rec = make(ctx, ctx.runner)
    except kbuild.Cancelled:
        raise
    except Exception as e:      # (no bake, a romfs this step cannot read, a tool failure: the game still works)
        try:
            os.remove(out_path(ctx))
        except OSError:
            pass
        ctx.log("[logo] the Tears of the Keyblade title logo could not be made (%s); the title screen keeps TotK's logo, and "
                "the next Install tries again" % e)
        return {"failed": True}
    ctx.log("[logo] Tears of the Keyblade title logo -> %s" % out_path(ctx))
    return rec


def key_logo(ctx):
    import kbuild
    rel = ctx.release
    tools = [kbuild.sha256(os.path.join(rel, *t)) if os.path.isfile(os.path.join(rel, *t)) else "" for t in TOOLS]
    lok = os.path.join(rel, *LOK_LOGO)
    return kbuild.fingerprint("logo-1", kbuild.sha256(os.path.abspath(__file__)), *tools,
                              kbuild.tree_key(lok) if os.path.isdir(lok) else "",
                              kbuild.stat_key(os.path.join(ctx.totk["romfs"], "romfs.bin")), ctx.totk.get("release"),
                              kbuild.stat_key(inputs(ctx)[0]))


def current_logo(ctx, r):
    import kbuild
    p = out_path(ctx)
    return not r.get("failed") and os.path.isfile(p) and kbuild.sha256(p) == r.get("sha256")


def register(phases, weight, steps):
    """kbuild's one call: the logo phase before `finish` (~30 s: the art + our ASTC encoder, measured s324 on the dev PC)"""
    at = [k for k, _ in phases].index("finish")
    phases.insert(at, ("logo", "Draw the Tears of the Keyblade title logo"))
    weight["logo"] = 1
    steps["logo"] = (step_logo, key_logo, current_logo)
