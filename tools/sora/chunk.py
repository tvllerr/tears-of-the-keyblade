"""Sora in TotK: run one scripted play chunk on a KEPT profile copy and back up the save it ends with.

tools/run_game.py deletes its profile copy after the run, so a play-through could never go on from where a run
stopped. This runs the same way (TOTK_ASSUME_FOCUS=1, TOTK_INPUT=none, the window behind the user's windows, the
profile copied from build/profile with a save backup swapped in) but keeps the copy and then copies its save folder
to build/save-backup/<to>, which the next chunk (or run_game.py --save <to>) starts from.

    python tools/sora/chunk.py --from tk_prologue_a --to tk_prologue_b --script tools/sora/play/02.txt --seconds 120 \
        --out <dir for log + shots> [--shots w1-120:10] [--env K=V]

--from omitted = build/profile's save as it is. The game saves by itself (autosaves on its events); a chunk only
counts when the save it wrote is newer than the one it started from (the copy is made either way; check the log's
'save:' lines and the shots). One game at a time: helpers run this through the session's gamelock.sh.
"""
import argparse
import os
import shutil
import subprocess
import sys
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import run_game  # noqa: E402  (profile_copy, keep_in_background, stop_process)
sys.path.insert(0, str(ROOT / 'tools' / 'sora'))
import pathguard  # noqa: E402  (s319 rev2 F5)


def newest_slot(user):
    slots = [p for p in user.glob('slot_*/progress.sav')]
    return max(slots, key=lambda p: p.stat().st_mtime) if slots else None


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--from', dest='src', help='save backup to start from (build/save-backup/<name>)')
    ap.add_argument('--to', help='save backup to write after the run (replaced)')
    ap.add_argument('--script', type=Path, required=True)
    ap.add_argument('--seconds', type=float, required=True, help='world-clock seconds to run')
    ap.add_argument('--out', type=Path, required=True, help='folder for the log, shots and the kept profile')
    ap.add_argument('--shots', help='TOTK_SHOTS value, e.g. w1-120:10 (480x270 PNGs into --out)')
    ap.add_argument('--env', action='append', default=[], metavar='KEY=VALUE')
    a = ap.parse_args()
    # s319 rev2 F5: <out>/profile and build/save-backup/<to> are deleted and replaced, <from> is copied from
    for opt, name in (('--from', a.src), ('--to', a.to)):
        bad = name is not None and pathguard.plain_name(name)
        if bad:
            sys.exit(f'chunk: {opt} {bad}')
    if a.src is not None and not (ROOT / 'build' / 'save-backup' / a.src).is_dir():
        sys.exit(f'chunk: --from {a.src}: no folder build/save-backup/{a.src}')
    bad = pathguard.work_dir(a.out, ROOT)
    if bad:
        sys.exit(f'chunk: {bad}')

    exe_dir = ROOT / 'game'
    out = a.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    prof = out / 'profile'
    run_game.profile_copy(prof, a.src)
    env = dict(os.environ, TOTK_ASSUME_FOCUS='1', TOTK_INPUT='none', TOTK_BACKGROUND_WINDOW='1',
               TOTK_INPUT_SCRIPT=str(a.script.resolve()), TOTK_SORA_DRAW='0', TOTK_SORA_HIDE='0',
               TOTK_TRACE='perf', TOTK_SPEED_PROBE='1')
    if a.shots:
        env['TOTK_SHOTS'] = a.shots
        env['TOTK_SHOTS_DIR'] = str(out)
    for kv in a.env:
        k, _, v = kv.partition('=')
        env[k] = v
    users = [d for d in (prof / 'save').iterdir() if d.is_dir()]
    user = users[0]
    before = newest_slot(user)
    before_t = before.stat().st_mtime if before else 0
    args = [str(exe_dir / 'totk.exe'), '--profile', str(prof), '--seconds', str(a.seconds),
            '--shot', str(out / 'last.png')]
    log = out / 'run.log'
    start = time.time()
    with open(log, 'w', encoding='utf-8', errors='replace') as f:
        proc = subprocess.Popen(args, cwd=exe_dir, env=env, stdout=f, stderr=subprocess.STDOUT)
        try:
            threading.Thread(target=run_game.keep_in_background, args=(proc,), daemon=True).start()
            rc = proc.wait()
        finally:
            run_game.stop_process(proc)
    after = newest_slot(user)
    saved = after is not None and after.stat().st_mtime > before_t
    print(f'chunk: rc={rc} wall={time.time() - start:.0f}s newest save {after.parent.name if after else None} '
          f'{"NEW" if saved else "not newer than the start"}')
    if a.to:
        dest = ROOT / 'build' / 'save-backup' / a.to
        if dest.exists():
            shutil.rmtree(dest)
        shutil.copytree(user, dest)
        print(f'chunk: save backup {dest}')
    sys.exit(rc)


if __name__ == '__main__':
    main()
