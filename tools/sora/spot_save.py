"""Sora in TotK test spots: write a save backup that starts Link at a chosen place with chosen gear (dev copies only).

Reads one user save folder (the one under <profile>/save/<user id>, as tools/run_game.py --save swaps in) and writes an
edited copy to <out>; the input is never written. Every slot_NN/progress.sav in the copy gets the same edits, so the
title's Continue loads the spot whichever slot is newest.

    python tools/sora/spot_save.py --src game/profile/save/<user> --out build/save-backup/spot_field --spot field

Save layout (game 1.4.3, measured on our own save; tools/sora/spots.md): progress.sav = u32 magic 0x01020304, u32
version, u32 data offset; from 0x20 a table of (u32 hash, u32 value) pairs split into type sections by a (0, type
index) pair, types in the order of TYPES below. Bool / Int / UInt / Float / Enum keep the value in the word; bigger
types keep an absolute file offset (arrays: u32 count, then the items; BoolArray: u32 count, then bit words). The
hash of a flag is murmur3_32 (seed 0) of its full name; the names below were matched against
GameData/GameDataList.Product.140.byml.zs of the user's romfs. Hashes written as 0x... have no known name.

DOES NOT WORK on the prologue save (the opening event loops; tools/sora/spots.md, "Status"). Standard library only. No game content is written into the repo: the output goes to an ignored folder.
"""
import argparse
import math
import shutil
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pathguard  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent.parent
TYPES = ['Bool', 'BoolArray', 'Int', 'IntArray', 'Float', 'FloatArray', 'Enum', 'EnumArray', 'Vector2', 'Vector2Array',
         'Vector3', 'Vector3Array', 'String16', 'String16Array', 'String32', 'String32Array', 'String64', 'String64Array',
         'Binary', 'BinaryArray', 'UInt', 'UIntArray', 'Int64', 'Int64Array', 'UInt64', 'UInt64Array', 'WString16',
         'WString16Array', 'WString32', 'WString32Array', 'WString64', 'WString64Array', 'Bool64bitKey']
ITEM = {'IntArray': 4, 'EnumArray': 4, 'String64Array': 64}


def murmur3(text, seed=0):
    data = text.encode()
    c1, c2, h, n = 0xcc9e2d51, 0x1b873593, seed, len(data) // 4

    def mix(k):
        k = (k * c1) & 0xffffffff
        k = ((k << 15) | (k >> 17)) & 0xffffffff
        return (k * c2) & 0xffffffff
    for i in range(n):
        h ^= mix(int.from_bytes(data[4 * i:4 * i + 4], 'little'))
        h = ((h << 13) | (h >> 19)) & 0xffffffff
        h = (h * 5 + 0xe6546b64) & 0xffffffff
    tail = data[4 * n:]
    if tail:
        h ^= mix(int.from_bytes(tail, 'little'))
    h ^= len(data)
    h ^= h >> 16
    h = (h * 0x85ebca6b) & 0xffffffff
    h ^= h >> 13
    h = (h * 0xc2b2ae35) & 0xffffffff
    return h ^ (h >> 16)


class Save:
    def __init__(self, path):
        self.b = bytearray(Path(path).read_bytes())
        magic, _ver, data = struct.unpack_from('<III', self.b, 0)
        if magic != 0x01020304:
            sys.exit(f'spot_save: {path} is not a progress.sav (magic {magic:#x})')
        self.ent, kind, o = {}, None, 0x20
        while o < data:
            h, v = struct.unpack_from('<II', self.b, o)
            if h == 0:
                kind = TYPES[v] if v < len(TYPES) else None
            elif kind:
                self.ent[h] = (kind, o)
            o += 8

    def _find(self, name):
        h = int(name, 16) if name.startswith('0x') else murmur3(name)
        if h not in self.ent:
            sys.exit(f'spot_save: flag {name} ({h:#010x}) is not in this save')
        return self.ent[h]

    def _word(self, o):
        return struct.unpack_from('<I', self.b, o + 4)[0]

    def get(self, name):
        kind, o = self._find(name)
        w = self._word(o)
        if kind == 'Int':
            return struct.unpack('<i', struct.pack('<I', w))[0]
        if kind == 'Float':
            return struct.unpack('<f', struct.pack('<I', w))[0]
        if kind == 'Vector3':
            return struct.unpack_from('<3f', self.b, w)
        if kind == 'String64':
            return bytes(self.b[w:w + 64]).split(b'\0')[0].decode()
        return w

    def set(self, name, value):
        kind, o = self._find(name)
        if kind in ('Bool', 'UInt', 'Enum'):
            struct.pack_into('<I', self.b, o + 4, value)
        elif kind == 'Int':
            struct.pack_into('<i', self.b, o + 4, value)
        elif kind == 'Float':
            struct.pack_into('<f', self.b, o + 4, value)
        elif kind == 'Vector3':
            struct.pack_into('<3f', self.b, self._word(o), *value)
        elif kind == 'String64':
            raw = value.encode()
            assert len(raw) < 64, value
            self.b[self._word(o):self._word(o) + 64] = raw + b'\0' * (64 - len(raw))
        else:
            sys.exit(f'spot_save: set() does not write {kind} ({name})')

    def set_item(self, name, i, value):
        kind, o = self._find(name)
        off = self._word(o)
        count = struct.unpack_from('<I', self.b, off)[0]
        if not 0 <= i < count:
            sys.exit(f'spot_save: {name}[{i}] is past its {count} items')
        if kind == 'BoolArray':   # u32 count, then bit words; bit i of the first word (measured: Pouch.Weapon.IsValid)
            word = struct.unpack_from('<I', self.b, off + 4 + 4 * (i // 32))[0]
            word = word | (1 << (i % 32)) if value else word & ~(1 << (i % 32))
            struct.pack_into('<I', self.b, off + 4 + 4 * (i // 32), word)
            return
        size = ITEM[kind]
        at = off + 4 + i * size
        if kind == 'IntArray':
            struct.pack_into('<i', self.b, at, value)
        elif kind == 'EnumArray':
            struct.pack_into('<I', self.b, at, value)
        else:
            raw = value.encode()
            assert len(raw) < size, value
            self.b[at:at + size] = raw + b'\0' * (size - len(raw))

    def item(self, name, i):
        kind, o = self._find(name)
        off = self._word(o)
        if kind == 'String64Array':
            return bytes(self.b[off + 4 + 64 * i:off + 4 + 64 * (i + 1)]).split(b'\0')[0].decode()
        return struct.unpack_from('<i', self.b, off + 4 + 4 * i)[0]


# Spots: Sequence_CurrentBanc + Link's position (x, y, z) + facing (radians about Y). Positions come from the actor
# placement files of the user's romfs (Banc/MainField/<tile>_Dynamic.bcett.byml.zs), y a little above the enemy's.
def facing(pos, target):
    """SavePosRadY that faces target: atan2(dx, dz) (checked in game: the field spot faces its camp)."""
    return math.atan2(target[0] - pos[0], target[2] - pos[2])


SPOTS = {
    # Hyrule Field east (tile F-5, F-5_Dynamic): two red Bokoblins (Enemy_Bokoblin_Junior, camp) at (687.9, 121.0,
    # 322.1) and (688.5, 121.3, 331.2), a camp fire between them. Link ~14 m south-west of them.
    'field': dict(banc='MainField', pos=(676.0, 123.0, 315.0), target=(688.0, 121.0, 326.0),
                  note='Hyrule Field (tile F-5): 2 Bokoblin_Junior + camp fire ~14 m ahead'),
    # Great Sky Island (Sky/StartIslandMerge2_Dynamic): two Soldier Constructs I (Enemy_Zonau_Robot_Junior) at
    # (715.8, 1538.6, 1178.3) and (717.9, 1538.5, 1189.8). Link ~12 m west of them.
    'sky': dict(banc='MainField', pos=(705.0, 1540.5, 1184.0), target=(716.8, 1538.5, 1184.0),
                note='Great Sky Island: 2 Soldier Construct I ~12 m ahead'),
}

# Gear every spot gets (pouch index 0, equipped). Names are actor names of the user's romfs (Pack/Actor/<name>.pack.zs).
GEAR = dict(
    weapon=('Weapon_Sword_001', 30),   # GUESS life: Pouch.*.Content.Life holds the durability (sword_077 had 40)
    shield=('Weapon_Shield_001', 30),
    bow=('Weapon_Bow_001', 30),
    arrows=('NormalArrow', 40),
    armor=('Armor_001_Head', 'Armor_001_Upper', 'Armor_001_Lower'),
    materials=[('Item_Fruit_A', 20), ('Item_Mushroom_E', 10)],
)


def edit(s, spot):
    sp = SPOTS[spot]
    s.set('Sequence_CurrentBanc', sp['banc'])
    s.set('PlayerStatus.SavePos', sp['pos'])
    s.set('0x8773f02d', sp['pos'])   # no name; held the same place as SavePos (+-0.2 m) in our prologue save
    s.set('PlayerStatus.SavePosRadY', facing(sp['pos'], sp['target']))
    # weapon: replace the prologue sword (Weapon_Sword_077) with a plain one in slot 0
    name, life = GEAR['weapon']
    s.set_item('Pouch.Weapon.Content.Name', 0, name)
    s.set_item('Pouch.Weapon.Content.Life', 0, life)
    s.set_item('Pouch.Weapon.Content.ExtraLife', 0, 0)
    s.set_item('Pouch.Weapon.Content.Combined.Life', 0, 0)
    s.set_item('Pouch.Weapon.IsValid', 1, True)
    s.set_item('Pouch.Weapon.EquipIndex', 0, 0)
    name, life = GEAR['shield']
    s.set_item('Pouch.Shield.Content.Name', 0, name)
    s.set_item('Pouch.Shield.Content.Life', 0, life)
    s.set_item('Pouch.Shield.Content.ExtraLife', 0, 0)
    s.set_item('Pouch.Shield.Content.Combined.Life', 0, 0)
    s.set_item('Pouch.Shield.EquipIndex', 0, 0)
    s.set_item('Pouch.Shield.IsValid', 1, True)
    name, life = GEAR['bow']
    s.set_item('Pouch.Bow.Content.Name', 0, name)
    s.set_item('Pouch.Bow.Content.Life', 0, life)
    s.set_item('Pouch.Bow.EquipIndex', 0, 0)
    s.set_item('Pouch.Bow.IsValid', 1, True)
    name, count = GEAR['arrows']
    s.set_item('Pouch.Arrow.Content.Name', 0, name)
    s.set_item('Pouch.Arrow.Content.StockNum', 0, count)
    s.set_item('Pouch.Arrow.EquipIndex', 0, 0)
    s.set_item('Pouch.Arrow.IsValid', 1, True)
    for i, name in enumerate(GEAR['armor']):
        s.set_item('Pouch.Armor.Content.Name', i, name)
    s.set_item('Pouch.Armor.IsValid', 1, True)   # worn pieces: 0x07d8b094.Head/Upper/Bottom = 0/1/2 already
    for i, (name, count) in enumerate(GEAR['materials']):
        s.set_item('Pouch.Material.Content.Name', i, name)
        s.set_item('Pouch.Material.Content.StockNum', i, count)
    s.set_item('Pouch.Material.IsValid', 1, True)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--src', type=Path, required=True, help='user save folder: <profile>/save/<user id>')
    ap.add_argument('--out', type=Path, required=True,
                    help='new save backup folder under build/save-backup (replaced); never the source, inside it or above it')
    ap.add_argument('--spot', choices=sorted(SPOTS), required=True)
    a = ap.parse_args()
    slots = sorted(a.src.glob('slot_*/progress.sav'))
    if not slots:
        sys.exit(f'spot_save: no slot_*/progress.sav in {a.src}')
    bad = pathguard.save_backup_out(a.out, a.src, ROOT)   # s319 rev2 F5: --out is deleted and replaced below
    if bad:
        sys.exit(f'spot_save: {bad}')
    if a.out.exists():
        shutil.rmtree(a.out)
    shutil.copytree(a.src, a.out)
    for p in sorted(a.out.glob('slot_*/progress.sav')):
        s = Save(p)
        edit(s, a.spot)
        p.write_bytes(s.b)
        print(f'{p}: {a.spot} {SPOTS[a.spot]["banc"]} {s.get("PlayerStatus.SavePos")}')


if __name__ == '__main__':
    main()
