"""Tears of the Keyblade: the install's `heartless` step (s324 hltears), in its own file; kbuild.py registers it with one call
(register). Legend of Kairi's KH2 Heartless (Shadow, Soldier, Large Body) and (s324 dttears) its first KH2 boss Dark Thorn + KH2's
ballroom chandelier (model only), (s325 sephtears) KH2 FM's Sephiroth and (s325 lwtears) KH2 FM Lingering Will, baked at install from the player's own KINGDOM HEARTS, nothing shipped, Legend of Kairi never needed:

  tools/kh2bake/hl_bake.py on the bake kit's python, with the Sora bake's sorabake + KH2 extract (build-cache/kh2bake/work: the
  Heartless' files come in through tools/kh2bake/tears_kh2_files.json) -> <root>/sora-data/heartless/: kh2_heartless.json (the
  KH2 data-file numbers the driver fills into LoK's Heartless core, tools/sora/driver/sora_totk_hlbake.h) + <kind>_model.bin /
  _motion.bin / _pose.bin per kind + chand_* (LoK's data/heartless bake, the same sorabake calls).

The driver reads that folder while TOTK_SORA_HEARTLESS, TOTK_SORA_BOSS or TOTK_SORA_LW is on (default off; tools/sora/driver/sora_totk_heartless.h). Not fatal:
on any failure the step logs why and leaves no folder; the Debug Menu's Spawn rows then log "not baked" and nothing spawns. The
next Install tries again. The uninstall removes it with sora-data.
"""
import json
import os
import shutil

import brand
import logo

OUT = ("heartless",)   # under sora-data: = sora_totk_heartless.h's default TOTK_SORA_HL_DIR
KINDS = ("shadow", "soldier", "lbody", "dthorn", "seph", "lwill")   # (s324 dttears: + Dark Thorn; s325 sephtears: + Sephiroth; s325 lwtears: + Lingering Will) = kh2_heartless.json's kinds
MODELS = KINDS + ("chand",)                        # (s324 dttears: + KH2's ballroom chandelier F_BB050, model only)
FILES = ["kh2_heartless.json"] + ["%s_%s.bin" % (k, p) for k in MODELS for p in ("model", "motion", "pose")]
SCRIPT = ("tools", "kh2bake", "hl_bake.py")


def out_dir(ctx):
    return os.path.join(ctx.root, brand.SORA_DATA, *OUT)


def _sha(p):
    import kbuild
    return kbuild.sha256(p)


def make(ctx, run):
    """the bake into build-cache/heartless, checked, then moved to sora-data/heartless; run = ctx.runner. -> the record"""
    import kbuild
    work = ctx.guard.path(brand.BUILD_CACHE, "heartless")
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    sorabake, kh2, dotnet = logo.inputs(ctx)
    for p in (sorabake, kh2):
        if not os.path.exists(p):
            raise ValueError("%s is missing (the Sora bake makes it)" % p)
    ctx.progress("heartless", 0.2, "baking the KH2 Heartless from KINGDOM HEARTS")
    code = run(ctx, "heartless", os.path.join(ctx.release, *SCRIPT),
               ["--kh2", kh2, "--out", work, "--sorabake", sorabake, "--dotnet", dotnet], python=kbuild.bake_python(ctx))
    if code:
        raise ValueError("hl_bake.py exit code %d (log: %s)" % (code, os.path.join(ctx.root, brand.BUILD_CACHE, "logs",
                                                                                    "heartless.log")))
    missing = [f for f in FILES if not os.path.isfile(os.path.join(work, f)) or not os.path.getsize(os.path.join(work, f))]
    if missing:
        raise ValueError("hl_bake.py did not write %s" % ", ".join(missing))
    with open(os.path.join(work, "kh2_heartless.json"), encoding="utf-8") as f:
        kinds = json.load(f).get("kinds", {})
    if sorted(kinds) != sorted(KINDS):
        raise ValueError("kh2_heartless.json has kinds %s, not %s" % (sorted(kinds), list(KINDS)))
    final = ctx.guard.path(brand.SORA_DATA, *OUT)
    shutil.rmtree(final, ignore_errors=True)
    os.makedirs(final)
    rec = {}
    for f in FILES:
        rec[f] = _sha(os.path.join(work, f))
        os.replace(os.path.join(work, f), os.path.join(final, f))
    shutil.rmtree(work, ignore_errors=True)
    return {"files": rec}


def step_heartless(ctx):
    """(s324 hltears) the KH2 Heartless bake -> <root>/sora-data/heartless. Not fatal: no Heartless (logged)."""
    import kbuild
    ctx.progress("heartless", 0.05, "reading KINGDOM HEARTS' Heartless")
    try:
        rec = make(ctx, ctx.runner)
    except kbuild.Cancelled:
        raise
    except Exception as e:      # (no bake, a tool failure: the game still works, the Debug Menu's Spawn rows log "not baked")
        shutil.rmtree(out_dir(ctx), ignore_errors=True)
        ctx.log("[heartless] the KH2 Heartless could not be baked (%s); the Debug Menu's Spawn rows will not spawn any, and the "
                "next Install tries again" % e)
        return {"failed": True}
    ctx.log("[heartless] KH2 Heartless (Shadow, Soldier, Large Body) + Dark Thorn + Sephiroth + Lingering Will -> %s" % out_dir(ctx))
    return rec


def key_heartless(ctx):
    import kbuild
    script = os.path.join(ctx.release, *SCRIPT)
    return kbuild.fingerprint("heartless-4", kbuild.sha256(os.path.abspath(__file__)),
                              kbuild.sha256(script) if os.path.isfile(script) else "", kbuild.stat_key(logo.inputs(ctx)[0]))


def current_heartless(ctx, r):
    if r.get("failed") or not r.get("files"):
        return False
    d = out_dir(ctx)
    return all(os.path.isfile(os.path.join(d, f)) and _sha(os.path.join(d, f)) == h for f, h in r["files"].items())


def register(phases, weight, steps):
    """kbuild's one call: the heartless phase before `finish` (~40 s on the dev PC, measured s324: three sorabake runs; s324 dttears:
    five, ~1.5 min; s325 sephtears: + Sephiroth, ~1.5 min more at nice 19 (his pose bake is 46 MB))"""
    at = [k for k, _ in phases].index("finish")
    phases.insert(at, ("heartless", "Bake the KH2 Heartless"))
    weight["heartless"] = 1
    steps["heartless"] = (step_heartless, key_heartless, current_heartless)
