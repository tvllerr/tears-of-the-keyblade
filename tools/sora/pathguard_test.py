"""Tests for tools/sora/pathguard.py and the refusals of spot_save.py / chunk.py (s319 review rev2 F5).

Only temporary folders (fake repo, fake game folders with a fake totk-install.json / totk.exe) are used: nothing
points at a real install or the dev game folder. Run:  python tools/sora/pathguard_test.py
"""
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import pathguard  # noqa: E402

ROOT = HERE.parent.parent


class Names(unittest.TestCase):
    def test_plain(self):
        for ok in ('tk_sky_1201', 'spot_field', 'a.b'):
            self.assertIsNone(pathguard.plain_name(ok), ok)
        for bad in ('', '.', '..', 'a/b', 'a\\b', '../x', 'C:x', ' x', 'x '):
            self.assertIsNotNone(pathguard.plain_name(bad), bad)


class Dirs(unittest.TestCase):
    def setUp(self):
        self.t = tempfile.TemporaryDirectory()
        self.tmp = Path(self.t.name)
        self.root = self.tmp / 'repo'
        self.base = self.root / 'build' / 'save-backup'
        self.base.mkdir(parents=True)

    def tearDown(self):
        self.t.cleanup()

    def test_save_backup_out(self):
        src = self.tmp / 'profile' / 'save' / 'user'
        src.mkdir(parents=True)
        self.assertIsNone(pathguard.save_backup_out(self.base / 'spot_x', src, self.root))
        self.assertIsNotNone(pathguard.save_backup_out(self.base, src, self.root))              # the folder itself
        self.assertIsNotNone(pathguard.save_backup_out(self.tmp / 'elsewhere', src, self.root))  # outside it
        self.assertIsNotNone(pathguard.save_backup_out(self.base / '..', src, self.root))
        self.assertIsNotNone(pathguard.save_backup_out(self.root, src, self.root))
        inner = self.base / 'a'
        self.assertIsNotNone(pathguard.save_backup_out(inner, inner, self.root))                # = source
        self.assertIsNotNone(pathguard.save_backup_out(inner / 'sub', inner, self.root))        # inside source
        self.assertIsNotNone(pathguard.save_backup_out(inner, inner / 'b' / 'c', self.root))    # above source

    def test_work_dir(self):
        scratch = self.tmp / 'scratch' / 'chunk1'
        self.assertIsNone(pathguard.work_dir(scratch, self.root))
        inst = self.tmp / 'Fake TotK'
        inst.mkdir()
        (inst / 'totk-install.json').write_text('{}')
        self.assertIsNotNone(pathguard.work_dir(inst, self.root))
        self.assertIsNotNone(pathguard.work_dir(inst / 'sub' / 'deeper', self.root))
        game = self.tmp / 'fakegame'
        game.mkdir()
        (game / 'totk.exe').write_bytes(b'')
        self.assertIsNotNone(pathguard.work_dir(game, self.root))
        self.assertIsNotNone(pathguard.work_dir(self.tmp / 'recompiled games' / 'x', self.root))
        self.assertIsNotNone(pathguard.work_dir(self.tmp / 'Recompiled Games' / 'x', self.root))
        self.assertIsNotNone(pathguard.work_dir(self.root / 'game', self.root))
        self.assertIsNotNone(pathguard.work_dir(self.root / 'game' / 'out', self.root))
        self.assertIsNotNone(pathguard.work_dir(self.root, self.root))
        self.assertIsNotNone(pathguard.work_dir(self.tmp, self.root))
        self.assertIsNone(pathguard.work_dir(self.root / 'build' / 'chunk', self.root))


class Cli(unittest.TestCase):
    """The real tools refuse before they delete anything (a canary file in the target survives)."""

    def setUp(self):
        self.t = tempfile.TemporaryDirectory()
        self.tmp = Path(self.t.name)

    def tearDown(self):
        self.t.cleanup()

    def run_tool(self, *args):
        return subprocess.run([sys.executable, *map(str, args)], capture_output=True, text=True, timeout=60)

    def test_spot_save_refuses(self):
        src = self.tmp / 'src'
        (src / 'slot_00').mkdir(parents=True)
        (src / 'slot_00' / 'progress.sav').write_bytes(b'\x04\x03\x02\x01' + b'\0' * 28)
        out = self.tmp / 'not_save_backup'
        out.mkdir()
        (out / 'canary').write_text('x')
        for target in (out, src, self.tmp):
            r = self.run_tool(HERE / 'spot_save.py', '--src', src, '--out', target, '--spot', 'field')
            self.assertNotEqual(r.returncode, 0, target)
            self.assertIn('--out', r.stderr, r.stderr)
        self.assertTrue((out / 'canary').exists())
        self.assertTrue((src / 'slot_00' / 'progress.sav').exists())

    def test_chunk_refuses(self):
        inst = self.tmp / 'Fake TotK'
        (inst / 'profile').mkdir(parents=True)
        (inst / 'totk-install.json').write_text('{}')
        (inst / 'profile' / 'canary').write_text('x')
        script = self.tmp / 'none.txt'
        script.write_text('')
        base = ['--script', script, '--seconds', '1']
        cases = [
            (['--out', inst], 'game folder'),
            (['--out', self.tmp / 'recompiled games' / 'x'], 'recompiled games'),
            (['--out', self.tmp / 'ok', '--to', '..'], '--to'),
            (['--out', self.tmp / 'ok', '--to', 'a/b'], '--to'),
            (['--out', self.tmp / 'ok', '--from', '../x'], '--from'),
            (['--out', self.tmp / 'ok', '--from', 'no_such_backup_s319'], 'no folder'),
        ]
        for extra, want in cases:
            r = self.run_tool(HERE / 'chunk.py', *base, *extra)
            self.assertNotEqual(r.returncode, 0, extra)
            self.assertIn(want, r.stderr, (extra, r.stderr))
        self.assertTrue((inst / 'profile' / 'canary').exists())
        self.assertFalse((self.tmp / 'ok').exists())   # refused before it made --out


if __name__ == '__main__':
    unittest.main()
