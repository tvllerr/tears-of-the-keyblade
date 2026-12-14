"""Tests for the .bat launchers with ")" "&" "^" in their paths (s319 review rev2 F7), run through the real cmd.exe.
Only fake folders in the scratch folder (TOK_TEST_TMP); nothing is started but cmd.exe (the checks stop the launcher before its
"start" line).   python tools/sora/installer/test_launcher.py"""
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import brand  # noqa: E402
import fakes  # noqa: E402
import kgame  # noqa: E402

CMD = os.path.join(os.environ.get("SystemRoot", r"C:\Windows"), "System32", "cmd.exe")


def run_bat(folder, name):
    """the bat by its fixed name from cwd=folder, as kgame.play starts it; pause reads EOF -> (exit code, output)"""
    r = subprocess.run([CMD, "/c", ".\\" + name], cwd=folder, stdin=subprocess.DEVNULL, capture_output=True, timeout=60)
    return r.returncode, (r.stdout + r.stderr).decode("mbcs", "replace")


def main():
    if sys.platform != "win32":
        print("test_launcher: skipped (Windows only)")
        return
    with fakes.scratch("launch") as base:
        root = os.path.join(base, "Program Files (x86)", "Tears (x86) & Co^")
        totk = os.path.join(base, "TotK Recomp (x86)")
        py = os.path.join(totk, "build-kit", "python (x86)", "python.exe")
        os.makedirs(root)
        os.makedirs(totk)
        for p in (root, totk, py):
            assert kgame.bat_ok(p), p
        info = {"path": totk, "python": py}

        # 1. the TotK folder has no romfs: the first block must print the whole path and stop with exit code 1
        kgame.write_bat(os.path.join(root, brand.LAUNCHER), kgame.launcher_text(info))
        code, out = run_bat(root, brand.LAUNCHER)
        assert code == 1, (code, out)
        assert "was unexpected" not in out and '"%s"' % kgame.bat_path(totk) in out, out
        # 2. romfs there, no totk.exe in the install folder: the second block, same
        fakes.write(os.path.join(totk, "romfs", "romfs.bin"))
        code, out = run_bat(root, brand.LAUNCHER)
        assert code == 1 and "totk.exe is missing here" in out and "was unexpected" not in out, (code, out)

        # 3. the Update / Uninstall launchers with a missing python whose path has (x86)
        kgame.write_bat(os.path.join(root, brand.UPDATER), kgame.tool_bat_text(py, "selfupdate.py", "update"))
        code, out = run_bat(root, brand.UPDATER)
        assert code == 1 and '"%s"' % kgame.bat_path(py) in out and "was unexpected" not in out, (code, out)

        # 4. every line that echoes a path quotes it, and the driver's files are set from sora-data (F6)
        text = kgame.launcher_text(info)
        for line in text.split("\r\n"):
            if line.strip().startswith("echo") and ("%" in line or "\\" in line):
                assert '"' in line, line
        for env, rel in (("TOTK_SORA_MOTION", "sora_motion.bin"), ("TOTK_SORA_HITS", "sora_hits.bin"),
                         ("TOTK_SORA_SFX", "sfx\\sfx.bin"), ("TOTK_SORA_HUD", "hud\\hud.bin"),
                         ("TOTK_SORA_HUD_CMD", "hud\\cmd.bin"), ("TOTK_SORA_FX", "fx\\fx.bin"),
                         ("TOTK_SORA_ITEMPIC", "hud\\itempic.bin"), ("TOTK_SORA_CAMPSEQ", "hud\\camp_seq.bin"),
                         ("TOTK_SORA_CAMP_BIN", "hud\\camp.bin"),
                         # (s320 kh2free) the driver's KH2 level table + the mimic's skeleton map
                         ("TOTK_SORA_LEVELS_FILE", "levels\\kh2_sora_levels.json"), ("TOTK_SORA_RAGMAP", "ragmap\\sora.bin"),
                         ("TOTK_SORA_KB_FILE", "keyblades\\kh2_keyblades.json"),   # (s320 menub: the Keyblade rows)
                         ("TOTK_SORA_LOCK_ICON", "hud\\lock.bin"),   # (s320 lockon: the lock-on icons)
                         ("TOTK_SORA_ITEMS_FILE", "items\\kh2_items.json"),   # (s320 items: the KH2 item names)
                         ("TOTK_SORA_ABIL_FILE", "abilities\\kh2_abilities.json")):   # (s320 menuc: the ability rows)
            assert 'set "%s=%%~dp0sora-data\\%s"' % (env, rel) in text, env
        # (s320 bake2) Legend of Kairi's bodies, HUD sheets and KH2's numbers: folders as folders (no trailing backslash)
        for env, rel in (("TOTK_SORA_FORMS_DIR", "forms"), ("TOTK_SORA_PARTY_DIR", "party"), ("TOTK_SORA_OUTFITS_DIR", "outfits"),
                         ("TOTK_SORA_PARAMS_DIR", "params"), ("TOTK_SORA_DRIVE_BIN", "hud\\drive.bin"),
                         ("TOTK_SORA_PARTY_BIN", "hud\\party.bin"), ("TOTK_SORA_DREAM_BIN", "hud\\dream.bin"),
                         ("TOTK_SORA_SUMFACE_BIN", "hud\\sumface.bin"), ("TOTK_SORA_MKFACE_BIN", "hud\\mkface.bin"),
                         ("TOTK_SORA_LVUP_BIN", "hud\\lvup.bin")):   # (s320 hud2: the level-up panels)
            assert 'set "%s=%%~dp0sora-data\\%s"\r\n' % (env, rel) in text, env
        assert kgame.LAUNCHER_REV >= 15
        # (s321 lokbugs #1) TotK's camera hook: without it Sora is never drawn (upstream default 0), before the start line
        assert 'set "TOTK_FREECAM_PATCH=1"\r\n' in text and text.index("TOTK_FREECAM_PATCH") < text.index('start "" ')
        # (s321 s2 sumlimit) the driver may set the camera (FPS Mode's KH2 first person; exe default 0), before the start line
        assert kgame.LAUNCHER_REV >= 18
        assert 'set "TOTK_SORA_CAMSET=1"\r\n' in text and text.index("TOTK_SORA_CAMSET") < text.index('start "" ')
        # (s320 kh2bake) TOTK_SORA_CAMP is the menu's on switch in the driver: a path there would turn the menu off
        assert 'set "TOTK_SORA_CAMP=' not in text
        # (s336 tnop5, Duet D5 feature 4) "menus don't pause in a room" is the co-op driver's own default (TNOP_KEY_DEFAULT,
        # tools/sora/driver/sora_totk_netnopause.h): neither launcher pins it (no TOTK_SORA_NET_NOPAUSE line, no netnopause
        # in a TOTK_SORA_NET_SET value). TOTK_SORA_NET_NOPAUSE=0 stays the player's way back (env or totk.ini).
        for multi in (False, True):
            t = kgame.launcher_text(info, multi=multi, peers="100.101.102.103", key="k" * 16)
            assert ("TOTK_SORA_NET=1" in t) == multi, multi
            assert "NOPAUSE" not in t.upper(), (multi, [ln for ln in t.split("\r\n") if "NOPAUSE" in ln.upper()])
            for ln in t.split("\r\n"):
                if "TOTK_SORA_NET_SET=" in ln.upper():
                    assert "netnopause" not in ln.lower(), ln

        # 5. (s321 zipfix, LoK e658be4e) the key files + sora-data\BUILD_ID checks, through the real cmd.exe. The start line is
        # swapped for an echo (nothing is started); "REACHED-START" = every check passed.
        assert kgame.LAUNCHER_REV >= 17
        fakes.write(os.path.join(root, "totk.exe"))
        probe = text.replace('start "" "%~dp0totk.exe"', "echo REACHED-START")
        assert probe != text
        kgame.write_bat(os.path.join(root, brand.LAUNCHER), probe)
        sd = os.path.join(root, brand.SORA_DATA)

        def keys(skip=None):
            for k in kgame.KEY_FILES:
                q = os.path.join(sd, *k.split("/"))
                if k == skip:
                    if os.path.exists(q):
                        os.remove(q)
                else:
                    fakes.write(q)

        def manifest(commit):
            with open(os.path.join(root, "manifest.json"), "w", encoding="utf-8", newline="\n") as f:
                json.dump({"release": brand.APP_ID, "version": "0.1.0-alpha", "commit": commit,
                           "files": {"commit": "x", "tools/installer/kgame.py": "ab" * 32}}, f, indent=1)

        def run(expect, label, missing=None):
            code, out = run_bat(root, brand.LAUNCHER)
            want = {"start": ["REACHED-START"],
                    "incomplete": ["files are incomplete", '"%s" is missing' % (missing or "").replace("/", "\\"), "Install Tears"],
                    "otherversion": ["files are from another version", "Install Tears"]}[expect]
            ok = all(w in out for w in want) and "was unexpected" not in out and (code == 0) == (expect == "start")
            if expect != "start":
                ok = ok and "REACHED-START" not in out
            assert ok, (label, code, out)

        cid = "e953d1b0123456789abcdef0123456789abcdef0"
        for k in kgame.KEY_FILES:          # each key file missing on its own
            keys(skip=k)
            run("incomplete", "missing " + k, missing=k)
        keys()
        if os.path.exists(os.path.join(root, "manifest.json")):
            os.remove(os.path.join(root, "manifest.json"))
        run("start", "no manifest: the id check is skipped")
        manifest("")
        run("start", "a manifest with no commit (dev): skipped")
        manifest(cid)
        run("otherversion", "BUILD_ID missing (an install that did not finish)")
        assert kgame.write_build_id(root, {"commit": cid}, log=lambda *a: None) == cid
        assert open(os.path.join(sd, "BUILD_ID"), "rb").read() == cid.encode() + b"\r\n"
        run("start", "BUILD_ID = manifest's commit")
        manifest("0123456789abcdef0123456789abcdef01234567")
        run("otherversion", "BUILD_ID of another version")
        kgame.clear_build_id(root)
        assert not os.path.exists(os.path.join(sd, "BUILD_ID"))
        kgame.clear_build_id(root)         # (twice: no error)
        run("otherversion", "cleared (an install / update running)")
        assert kgame.write_build_id(root, {"commit": "bad id & x"}, log=lambda *a: None) == "" and kgame.build_id_of({}) == ""
        assert not os.path.exists(os.path.join(sd, "BUILD_ID"))
    print("test_launcher: ok")


if __name__ == "__main__":
    main()
