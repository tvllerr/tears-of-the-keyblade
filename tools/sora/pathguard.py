"""Sora in TotK: path checks for the dev tools that delete and replace folders (s319 review rev2 F5).

tools/sora/spot_save.py replaces its --out folder and tools/sora/chunk.py replaces <out>/profile and
build/save-backup/<to>. A typo there must never reach the user's install, the dev game folder or the folder being
read. Each check returns None when the path is fine, else the reason (the caller exits with it). Standard library only.
"""
from pathlib import Path

GAME_MARKERS = ('totk.exe', 'totk-install.json')


def plain_name(value):
    """A save backup name (build/save-backup/<name>): one plain folder name, nothing that leaves that folder."""
    if not value or value in ('.', '..') or any(c in value for c in '/\\:') or value != value.strip():
        return f'{value!r} is not a plain folder name (no path separators, ":", "." or "..")'
    return None


def save_backup_out(out, src, root):
    """spot_save.py --out: a folder strictly under <root>/build/save-backup, neither inside nor above --src."""
    base = (Path(root) / 'build' / 'save-backup').resolve()
    o, s = Path(out).resolve(), Path(src).resolve()
    if o == base or not o.is_relative_to(base):
        return f'--out must be a folder under {base} (got {o})'
    if o.is_relative_to(s) or s.is_relative_to(o):
        return f'--out {o} must not be the source folder, inside it or above it ({s})'
    return None


def work_dir(out, root):
    """chunk.py --out (its <out>/profile is deleted and copied again): never a game folder or anything in one."""
    o = Path(out).resolve()
    if 'recompiled games' in str(o).lower().replace('\\', '/'):
        return f'--out {o} is inside a "recompiled games" folder (the user\'s installs)'
    for d in (o, *o.parents):
        for m in GAME_MARKERS:
            if (d / m).exists():
                return f'--out {o} is in a game folder ({d / m} exists)'
    r = Path(root).resolve()
    if o.is_relative_to(r / 'game'):
        return f'--out {o} is inside the repo\'s dev game folder {r / "game"}'
    if r.is_relative_to(o):
        return f'--out {o} is the repo folder or above it'
    return None
