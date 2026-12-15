"""(s320 baketest) The KH2 bake started EXACTLY as a real install starts it, in seconds instead of ~35 min.
    python -B tools/sora/installer/test_bakelaunch.py          (run_tests.py runs it; scratch: TOK_TEST_TMP)

Why: the s320 test1 tester zip's real install died at the Keyblade bake: kbuild.run_tool starts kh2bake.py with the kit's python
as -E -P (no script folder on sys.path) and `import kb_bake` failed (fixed by c2627ae: kh2bake.py sys.path.insert(1, HERE)).
The other tests use a fake runner, and a real bake takes ~35 min, so nothing reached that line before a player did.

What it does:
 1. tools/kh2bake as the release has it (mkzip.copy_kh2bake, the very function mkzip uses) in a made-up release folder, with a
    REAL kit python in kit/kh2/python (its top-level files copied: python.exe, the DLLs, the stdlib zip, the ._pth that keeps
    the script's folder off sys.path; read only from where it lives, see kit_python()). With none found: this venv's python
    run through the same run_tool with the same -E -P flags (said in the output).
 2. A synthetic work folder (no KH2 byte: made-up tables, names and spheres in KH2's layouts, built here from the repo's own
    alt_main.txt / camp_text.txt and dev/test_params_bake.py's fixtures) as sorabuild leaves it: work/kh2 (the picked files),
    work/levels, the body headers + fxhdr, the kh2pick done marker.
 3. kbuild.run_bake(ctx) = the installer's own start (config.json, ctx.runner = kbuild.run_tool: -E -P, its env, cwd = the
    script's folder, argv --config <cfg>) with kh2bake's SELFTEST_ENV=1: sorabuild lists Tears' steps (real step loading),
    then the levels copy, bake_own (kb_bake, abil_bake, items_bake) and bake_params run as in a real install.
 4. Every module kh2bake.py imports (and what those import, recursively) is stdlib, the kit's, or IN the release copy, so a
    new bake module that mkzip leaves out fails here too (also checked on a copy with one module removed).
TOK_TEST_KH2BAKE_SRC = another tools/kh2bake source folder (dev: proving the test fails on the pre-c2627ae kh2bake.py).
TOK_BAKE_KIT_PYTHON = a kit python folder to use (copied, never written), or "none" (the venv fallback)."""
import ast
import hashlib
import json
import os
import shutil
import struct
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import fakes  # noqa: E402
import kbuild  # noqa: E402
import kh2find  # noqa: E402
import mkzip  # noqa: E402

KB_SRC = os.environ.get("TOK_TEST_KH2BAKE_SRC") or mkzip.KH2BAKE_SRC
# (dev PC) where a kit python lives, best first: Legend of Kairi's bake kit (kit/mkkit.py output = a release's kit/kh2, python
# 3.12), then the TotK Recomp build kit's (3.14, the same embeddable layout). Only read: its top-level files are copied.
KIT_PYTHONS = ["D:/SoraBotW/sb/s320/kh2bake/real/kit/kh2/python", "D:/SoraBotW/sb/s310/rc/kit300/python",
               "D:/recompiled games/TotK-0.5.2/build-kit/python"]
KIT_PACKAGES = {"numpy", "PIL", "oead"}       # in the kit's site-packages (mkzip: kit/kh2 = Legend of Kairi's kit)


def kit_python():
    """the folder of an embeddable kit python (python.exe + a ._pth), or None (TOK_BAKE_KIT_PYTHON=none: the venv fallback)"""
    if os.environ.get("TOK_BAKE_KIT_PYTHON") == "none":
        return None
    for d in ([os.environ["TOK_BAKE_KIT_PYTHON"]] if os.environ.get("TOK_BAKE_KIT_PYTHON") else []) + KIT_PYTHONS:
        if os.path.isfile(os.path.join(d, "python.exe")) and any(n.endswith("._pth") for n in os.listdir(d)):
            return d
    return None


# ------------------------------------------------------------------ the synthetic KH2 files (KH2's layouts, made-up content)

def kh2_text(s):
    """KH2 international text (kh2_levels.kh2_text's table, the other way): A-Z, a-z, 0-9, space"""
    out = bytearray()
    for ch in s:
        if ch == " ":
            out.append(0x01)
        elif "A" <= ch <= "Z":
            out.append(0x2e + ord(ch) - ord("A"))
        elif "a" <= ch <= "z":
            out.append(0x9a + ord(ch) - ord("a"))
        elif "0" <= ch <= "9":
            out.append(0x90 + ord(ch) - ord("0"))
        else:
            raise ValueError(ch)
    return bytes(out) + b"\0"


def bar(entries):
    """BAR\x01 with [(type, name, bytes)]"""
    head = b"BAR\x01" + struct.pack("<I", len(entries)) + b"\0" * 8
    off = 16 + 16 * len(entries)
    dirs, body = b"", b""
    for typ, name, data in entries:
        dirs += struct.pack("<HH4sII", typ, 0, name.encode(), off + len(body), len(data))
        body += data
        while len(body) % 16:
            body += b"\0"
    return head + dirs + body


def word(i):
    """a made-up name part: the number's digits as letters (1 -> b, 12 -> bc)"""
    return "".join(chr(ord("a") + int(c)) for c in str(i))


def make_kh2(kh2, tk, work):
    """kh2 = work/kh2 as sb.pick_kh2 + kh2bake.pick_tears leave it: 00battle.bin + 03system.bin (dev/test_params_bake.py's
    made-up tables, plus made-up item / stat / went rows for every Keyblade, ability and dish the bakes look up),
    00objentry.bin, msg/us/sys.bar, obj/<model>.mdlx (made-up attack spheres); work/levels/kh2_sora_levels.json"""
    sys.path.insert(0, os.path.join(KB_SRC, "dev"))
    sys.path.insert(0, KB_SRC)
    try:
        import test_params_bake as tpb
        import params_bake
        import kb_bake
        import abil_bake
        import items_bake
    finally:
        del sys.path[:2]
    tpb.make_kh2(kh2)                         # 00battle.bin + 03system.bin with cmd / item / pref (params_bake's tables)
    tpb.make_work(work)                       # the body headers + fxhdr bake_params reads (+ work/sounds_recipe.json's effects)
    tpb.make_data(os.path.join(work, "..", "..", "..", "sora-data"))   # (s321 s1) the summon motions + fx pack its cue sets read (out)
    orig = os.path.join(kh2, "kh2_first", "original")
    sy = open(os.path.join(orig, "03system.bin"), "rb").read()
    ent = params_bake.bar(sy)
    cmd = sy[ent["cmd"][0]:ent["cmd"][0] + ent["cmd"][1]]
    pref = sy[ent["pref"][0]:ent["pref"][0] + ent["pref"][1]]
    names, items, stats = {}, [], []
    # Keyblades (kb_bake: a type-2 item per KH2 model of alt_main.txt; went set at word 2; 00objentry id 1000 + alt)
    alts = [(a, m) for a, m, ours in kb_bake.alts(os.path.join(tk, "sorabuild", "ours", "kb", "alt_main.txt")) if m]
    sset, went_n = 2, max(a for a, _m in alts) + 1
    words = [0, sset] + [0] * went_n
    objs = []
    for a, m in alts:
        iid, mid = 0x40 + a, 0x6000 + a
        items.append(struct.pack("<HBBBBHH", iid, kb_bake.SORA_WEAPON, 0, a, 0, iid, mid))
        stats.append(struct.pack("<HHBB", iid, 0, a % 7 + 1, a % 5))
        names[mid] = "Fake Blade " + word(a)
        words[sset + a] = 1000 + a
        objs.append((1000 + a, m))
        rows = b"".join(struct.pack("<BBhBBhhhhhhh", 0, 0, 0, kb_bake.ATTACK_TYPE, kb_bake.SPHERE, kb_bake.GRIP_BONE,
                                    -20 * (k + 1), 0, 0, 0, 10 + k, 10 + k) for k in range(2))
        # (s323 wall) + the tip marker every KH2 Keyblade model has (kb_bake.tip_cm: one type-15 row on bone 2's -x)
        rows += struct.pack("<BBhBBhhhhhhh", 0, 0, 0, kb_bake.TIP_TYPE, 0, kb_bake.GRIP_BONE, -78 - a, 0, 0, 0, 0, 0)
        coll = struct.pack("<i", 3) + b"\0" * 60 + rows
        fakes.write(os.path.join(orig, "obj", m + ".mdlx"), bar([(23, "coll", coll)]))
    # abilities (abil_bake: one type-0x13 item per camp_text name message of the rows + the Keyblade abilities)
    keys = abil_bake.camp_keys(os.path.join(tk, "sorabuild", "ours", "hud", "camp_text.txt"))
    want, r = [], 0
    while True:
        k = abil_bake.KEY_A + 2 * r if r < abil_bake.ROWS_A else abil_bake.KEY_B + 2 * (r - abil_bake.ROWS_A)
        if k not in keys:
            break
        want.append(keys[k] & 0x7fff)
        r += 1
    want += [keys[k] & 0x7fff for k in abil_bake.KB_KEYS]
    ab_ids = {}
    for mid in dict.fromkeys(want):
        iid = 0x180 + len(ab_ids)
        ab_ids[mid] = iid
        items.append(struct.pack("<HBBHHH", iid, abil_bake.ABILITY, 0, len(ab_ids), (len(ab_ids) % 4) << 8 | 0, mid))
        names[mid] = "Fake Ability " + word(len(ab_ids))
    # dishes (items_bake: KH2's own item ids + types)
    for i, (_key, iid, typ) in enumerate(items_bake.ROWS):
        mid = 0x6100 + i
        items.append(struct.pack("<HBBBBHH", iid, typ, 0, 0, 0, 0, mid))
        names[mid] = "Fake Dish " + word(i)
    item = struct.pack("<II", 2, len(items)) + b"".join(x + b"\0" * (24 - len(x)) for x in items)
    item += struct.pack("<II", 2, len(stats)) + b"".join(x + b"\0" * (16 - len(x)) for x in stats)
    went = struct.pack("<%dI" % len(words), *words)
    fakes.write(os.path.join(orig, "03system.bin"), bar([(0, "cmd", cmd), (0, "item", item), (0, "went", went), (0, "pref", pref)]))
    fakes.write(os.path.join(orig, "00objentry.bin"), struct.pack("<II", 1, len(objs)) + b"".join(
        struct.pack("<I4x32s56x", i, m.encode()) for i, m in objs))
    mids = sorted(names)
    text, offs = b"", []
    base = 8 + 8 * len(mids)
    for mid in mids:
        offs.append(base + len(text))
        text += kh2_text(names[mid])
    msg = struct.pack("<II", 1, len(mids)) + b"".join(struct.pack("<II", m, o) for m, o in zip(mids, offs)) + text
    fakes.write(os.path.join(orig, "msg", "us", "sys.bar"), bar([(0, "sys", msg)]))
    # the levels table (sorabuild's levels step output): LV 2 sword teaches ability 1, a bonus gives ability 2, start item 3
    ids = list(ab_ids.values())
    lv = {"sora_levels": [{"level": 2, "sword": ids[0], "shield": 0, "staff": 0}],
          "sora_bonus": [{"reward": 3, "item1": ids[1], "item2": 0}],
          "sora_base": [{}] * 4 + [{"start_items": [ids[2]]}]}
    fakes.write(os.path.join(work, "levels", "kh2_sora_levels.json"), json.dumps(lv))
    # (s324 bustertears) a kh2cut row (Legend of Kairi's Buster Sword): its tip comes from the kit's sorabake kbcutinfo; no KH2 tool
    # runs in this test, so its output line stands in (kh2bake.KBCUT_SELFTEST, as the kh2pick done marker stands in for kh2pick)
    cuts = [v for _a, m, v in kb_bake.alts(os.path.join(tk, "sorabuild", "ours", "kb", "alt_main.txt")) if v and v.startswith(kb_bake.KH2CUT)]
    fakes.write(os.path.join(work, "kbcut", "selftest_kbcutinfo.txt"), "".join(
        "%s kh2cut made-up: 2 groups, tip 150.0 cm (KH2 150.0), pommel 20.0 cm\n" % v for v in cuts))
    return {"kb": len(alts) + len(kb_bake.OURS) + len(cuts), "cuts": len(cuts), "abil": len(ab_ids), "items": len(items_bake.ROWS),
            "params": params_bake.FILES}


# ------------------------------------------------------------------ the zip layout's imports

def py_imports(path):
    """every module name a .py imports (top level + inside functions), first dotted part"""
    tree = ast.parse(open(path, encoding="utf-8").read(), path)
    out = set()
    for n in ast.walk(tree):
        if isinstance(n, ast.Import):
            out |= {a.name.split(".")[0] for a in n.names}
        elif isinstance(n, ast.ImportFrom) and n.module and not n.level:
            out.add(n.module.split(".")[0])
    return out


def search_dirs(tk):
    """the folders kh2bake.py's run has on sys.path: tools/kh2bake (kh2bake: HERE), sorabuild (SBDIR), sorabuild/hud/text
    (kb_bake / abil_bake: the KH2 text reader); (s336 melty) sorabuild/sounds + sorabuild/fx: kh2bake.vgm_problem imports
    sounds/build_sounds.py (its VGM_KNOWN pins) with sounds/ on the path, and build_sounds puts fx/ there itself (mkextra)"""
    return [tk, os.path.join(tk, "sorabuild"), os.path.join(tk, "sorabuild", "hud", "text"), os.path.join(tk, "sorabuild", "sounds"),
            os.path.join(tk, "sorabuild", "fx")]


def find_mod(dirs, name):
    for d in dirs:
        for p in (os.path.join(d, name + ".py"), os.path.join(d, name, "__init__.py")):
            if os.path.isfile(p):
                return p
    return None


def missing_modules(tk, src=KB_SRC):
    """-> (problems, modules seen): every import reachable from tools/kh2bake/kh2bake.py in the release copy tk is stdlib,
    the kit's, or a file of tk; a module the source tree has but tk lacks = forgotten by mkzip"""
    bad, seen, todo = [], set(), [os.path.join(tk, "kh2bake.py")]
    done = set()
    while todo:
        p = todo.pop()
        if p in done:
            continue
        done.add(p)
        for name in sorted(py_imports(p)):
            seen.add(name)
            hit = find_mod(search_dirs(tk), name)
            if hit:
                todo.append(hit)
            elif name in sys.stdlib_module_names or name in KIT_PACKAGES:
                continue
            elif find_mod(search_dirs(src), name):
                bad.append("%s (imported by %s) is in %s but not in the release's tools/kh2bake (mkzip.KH2BAKE_DEV / "
                           "copy_kh2bake left it out)" % (name, os.path.relpath(p, tk), src))
            else:
                bad.append("%s (imported by %s) is found nowhere" % (name, os.path.relpath(p, tk)))
    return bad, seen


# ------------------------------------------------------------------ the test

def make_release(base, name):
    root = os.path.join(base, name)
    tk = mkzip.copy_kh2bake(root, KB_SRC)
    return root, tk


def test_imports(base):
    root, tk = make_release(base, "rel-imports")
    bad, seen = missing_modules(tk)
    assert not bad, "\n".join(bad)
    src = open(os.path.join(tk, "kh2bake.py"), encoding="utf-8").read()
    own = [ast.literal_eval(n.value) for n in ast.parse(src).body
           if isinstance(n, ast.Assign) and any(getattr(t, "id", "") == "TEARS_OWN" for t in n.targets)]
    need = set(own[0].values()) | {"params_bake", "sb", "sorabuild"}
    assert need <= seen, "kh2bake.py does not import %s" % sorted(need - seen)
    # a module mkzip forgot: the same check on a copy without items_bake.py must name it
    os.remove(os.path.join(tk, "items_bake.py"))
    bad, _ = missing_modules(tk)
    assert any(b.startswith("items_bake ") for b in bad), bad
    print("  imports: %d modules reachable from kh2bake.py, all in the release copy / stdlib / kit; a removed one is caught"
          % len(seen))


def test_launch(base):
    root, tk = make_release(base, "rel")
    kp = kit_python()
    runner = kbuild.run_tool
    if kp:
        dst = os.path.join(root, *kbuild.KH2KIT, "python")
        os.makedirs(dst)
        for n in os.listdir(kp):                     # top-level files only (python.exe, DLLs, stdlib zip, ._pth): no Lib/
            if os.path.isfile(os.path.join(kp, n)):
                shutil.copy2(os.path.join(kp, n), os.path.join(dst, n))
        how = "kit python %s (copied into the made-up release's kit/kh2/python)" % kp
    else:
        def runner(ctx, step, script, args, parse=None, python=None):       # same run_tool, same -E -P: only the interpreter
            return kbuild.run_tool(ctx, step, script, args, parse, python=sys.executable if python else None)
        how = "NO kit python found: this venv's %s with the same -E -P" % sys.executable
    print("  interpreter: " + how)
    kfolder = fakes.make_kh2(base)
    ok, msg, k = kh2find.check_kh2(kfolder)             # what step_check puts into ctx.kh2
    assert ok, msg
    logs = []
    ctx = kbuild.Ctx(root, "", kfolder, log=logs.append, runner=runner)
    ctx.kh2 = k
    work = os.path.join(root, "build-cache", "kh2bake", "work")
    fx = make_kh2(os.path.join(work, "kh2"), tk, work)
    tag = hashlib.sha256(open(os.path.join(tk, "tears_kh2_files.json"), "rb").read()).hexdigest()
    fakes.write(os.path.join(work, "done", "_kh2pick_tears"), tag + "\n")   # Tears' own picks done (no kh2pick.exe here)
    before = fakes.digest(kfolder)
    os.environ["TOK_KH2BAKE_SELFTEST"] = "1"
    t0 = time.time()
    try:
        code, err = kbuild.run_bake(ctx)
    finally:
        os.environ.pop("TOK_KH2BAKE_SELFTEST", None)
    dt = time.time() - t0
    logp = os.path.join(root, "build-cache", "logs", "sora.log")
    log = open(logp, encoding="utf-8", errors="replace").read() if os.path.isfile(logp) else "(no log)"
    assert code == 0, "the bake, started as an install starts it, failed (exit %d, %s):\n%s" % (code, err, log[-2500:])
    assert "[kh2bake] selftest:" in log and "[kh2bake] done" in log, log[-2500:]
    assert fakes.digest(kfolder) == before, "the KINGDOM HEARTS folder must never change"
    out = os.path.join(root, "sora-data")
    J = lambda rel: json.load(open(os.path.join(out, *rel.split("/")), encoding="utf-8"))
    kb = J("keyblades/kh2_keyblades.json")["keyblades"]
    assert len(kb) == fx["kb"] and kb[0]["model"] == "W_EX010", len(kb)
    assert kb[0]["name"] == "Fake Blade b" and kb[0]["reach"] == [[0, 20, 10], [0, 40, 11]], kb[0]
    cut = [r for r in kb if r["model"].startswith("kh2cut:")]
    assert len(cut) == fx["cuts"] and all(r["tip"] == 150 and r["id"] == 0x7e05 and r["str"] == 6 for r in cut), cut   # (s324)
    ab = J("abilities/kh2_abilities.json")
    assert len(ab["abilities"]) >= 26 and ab["abilities"][0]["lvup"][0] == 2 and len(ab["kb_abilities"]) == 8, ab["_meta"]
    it = J("items/kh2_items.json")["items"]
    assert len(it) == fx["items"] and it[0]["name"] == "Fake Dish a", it
    got = sorted("params/" + n for n in os.listdir(os.path.join(out, "params")))
    assert got == sorted(fx["params"]), set(got) ^ set(fx["params"])
    assert os.path.isfile(os.path.join(out, "levels", "kh2_sora_levels.json")), "the levels copy"
    cfg = json.load(open(os.path.join(root, "build-cache", "kh2bake", "config.json"), encoding="utf-8"))
    assert cfg["kh2img"] == k["img"] and cfg["out"].endswith("sora-data"), cfg
    print("  launch: exit 0 in %.1f s; %d Keyblades, %d abilities, %d dishes, %d params files" % (
        dt, len(kb), len(ab["abilities"]), len(it), len(got)))
    for line in log.splitlines():
        if line.startswith("[kh2bake]") and "steps:" not in line:
            print("    " + line)


def main():
    print("  kh2bake source: %s" % KB_SRC)
    with fakes.scratch("bakelaunch") as base:
        test_imports(base)
        test_launch(base)
    print("test_bakelaunch: ok")


if __name__ == "__main__":
    main()
