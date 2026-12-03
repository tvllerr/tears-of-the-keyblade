"""(Sora in TotK s320 prompts) tools/make_romfs_patches.py --prompts kh2 | kh2-xbox | kh2-playstation on the synthetic
RomFS of tests/romfs_prompts_test.py (no game files): the action prompt (its letter images, the diamond's letters and
messages, the diamond's shape) names the label of the button that presses each Switch button in the WORLD under the
KH2 / Legend of Kairi layout (runtime/sora_layout.h FIELD: south X, east Y, west B, north A), the button font the one
in MENUS (south B, east A, west Y, north X = upstream's Nintendo layout: kh2-xbox's font is xbox's, kh2-playstation's
playstation's, kh2 keeps the game's), and the upstream styles are unchanged by the generalised diamond.

Run: .venv-py314\\Scripts\\python tests\\sora_kh2_prompts_test.py (or the TotK build kit's python 3.14)
"""
import importlib.util
import inspect
import json
import struct
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location('romfs_prompts_test', ROOT / 'tests' / 'romfs_prompts_test.py')
rp = importlib.util.module_from_spec(spec)
spec.loader.exec_module(rp)
spec = importlib.util.spec_from_file_location('kh2_prompts', ROOT / 'tools' / 'kh2_prompts.py')
kh2 = importlib.util.module_from_spec(spec)
spec.loader.exec_module(kh2)

# The upstream fixture's DoCommand_00 has the bar panes of X and Y only (the ones xbox-label mirrors); the KH2 layout puts
# B on the left, so B's bar panes are added (same generator, a longer name list), with distinct positions per pane.
_src = inspect.getsource(rp.diamond_bflyt).replace(
    "'T_GuideX_00', 'T_GuideY_00', 'T_GuideX_TW', 'T_GuideY_TW']",
    "'T_GuideX_00', 'T_GuideY_00', 'T_GuideX_TW', 'T_GuideY_TW',\n"
    "             'P_CaptureB_00', 'W_BaseB_00', 'T_GuideB_00', 'T_GuideB_TW']")
assert _src != inspect.getsource(rp.diamond_bflyt), 'fixture name list not found'
exec(_src, rp.__dict__)   # rp.diamond_bflyt is looked up by name when Romfs builds the archive

STYLES = ('kh2', 'kh2-xbox', 'kh2-playstation')
FIELD, MENU = kh2.FIELD_POS, kh2.MENU_POS
SLOTS = {'A': (39.0, 1.0), 'B': (2.0, -39.0), 'X': (1.0, 39.0), 'Y': (-38.0, 0.0)}   # make_romfs_patches DIAMOND_SLOTS


def pane_raw(data, name):
    """The raw section bytes of a pane of a synthetic layout."""
    pos = 20
    while pos < len(data):
        magic, size = data[pos:pos + 4], struct.unpack_from('<I', data, pos + 4)[0]
        if magic in (b'pan1', b'pic1', b'txt1') and data[pos + 12:pos + 36].split(b'\0')[0].decode() == name:
            return data[pos:pos + size]
        pos += size
    raise KeyError(name)


class Kh2PromptsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory(prefix='totk-kh2-prompts-')
        base = Path(cls.tmp.name)
        cls.romfs = rp.Romfs(base / 'romfs', 'v143')
        cls.outs = {}
        for style in STYLES + ('xbox', 'playstation', 'xbox-label', 'playstation-xbox'):
            out = base / style
            proc = cls.romfs.run(out, '--prompts', style)
            assert proc.returncode == 0, proc.stderr
            cls.outs[style] = (out, json.loads(proc.stdout.strip().splitlines()[-1]))

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def common(self, style):
        return rp.sarc_files(self.romfs.read(self.outs[style][0], self.romfs.common))

    def test_action_prompt_names_the_world_button(self):
        before = rp.sarc_files(self.romfs.contents[self.romfs.common])
        old = rp.bntx_images(before['timg/__Combined.bntx'])
        for style, family in kh2.STYLES.items():
            with self.subTest(style=style):
                out = self.outs[style][0]
                after = self.common(style)
                label = kh2.face(FIELD, family)
                panes = rp.pane_texts(after['blyt/DoCommand_00.bflyt'])
                new = rp.bntx_images(after['timg/__Combined.bntx'])
                for b in 'ABXY':
                    self.assertEqual(panes[f'T_{b}_00'], label[b], f'diamond letter of {b}')
                    for path in self.romfs.mals:
                        texts = rp.message_texts(rp.sarc_files(self.romfs.read(out, path))['LayoutMsg/DoCommand_00.msbt'])
                        self.assertEqual(texts[f'T_{b}_00'], label[b], f'{path}: message of {b}')
                    if family != 'playstation':   # the game's own letter image of the label
                        self.assertEqual(new[f'Nt_KeyTex{b}_00'], old[f'Nt_KeyTex{label[b]}_00'], f'image of {b}')
                    else:
                        self.assertNotEqual(new[f'Nt_KeyTex{b}_00'], old[f'Nt_KeyTex{b}_00'], f'image of {b} drawn')
                self.assertEqual(panes['T_Name_00'], 'A', 'a pane that only looks like a letter stays')
        # PlayStation: every face button's image is another shape than the playstation (MENU table) style's, since
        # each button sits elsewhere in the world (the shapes are drawn with each glyph's own advance, so the pixels of
        # one button's shape are not compared with another's); L and ZL are the same drawings
        ps = rp.bntx_images(self.common('playstation')['timg/__Combined.bntx'])
        k = rp.bntx_images(self.common('kh2-playstation')['timg/__Combined.bntx'])
        for b in 'ABXY':
            self.assertNotEqual(FIELD[b], MENU[b])
            self.assertNotEqual(k[f'Nt_KeyTex{b}_00'], ps[f'Nt_KeyTex{b}_00'], f'shape image of {b}')
        for name in ('Nt_KeyTexL_00', 'Nt_KeyTexZL_00'):
            self.assertEqual(k[name], ps[name], name)

    def test_button_font_names_the_menu_button(self):
        for style, like in (('kh2-xbox', 'xbox'), ('kh2-playstation', 'playstation')):
            with self.subTest(style=style):
                mk, ml = rp.manifest(self.outs[style][0]), rp.manifest(self.outs[like][0])
                fonts = [p for p in mk if p.startswith('Font/')]
                self.assertTrue(fonts)
                for p in fonts:   # byte for byte the upstream Nintendo-layout prompts' font
                    self.assertEqual(mk[p][1], ml[p][1], p)
        mk = rp.manifest(self.outs['kh2'][0])
        self.assertFalse([p for p in mk if p.startswith('Font/') or 'ResourceSizeTable' in p],
                         'kh2 keeps the game\'s font (and needs no size table)')
        self.assertEqual(self.outs['kh2'][1]['prompts']['hud'], [])

    def test_diamond_puts_each_button_where_it_is_pressed(self):
        place = kh2.diamond_place(FIELD)   # A <- X's place (top), B <- Y's (left), X <- B's (bottom), Y <- A's (right)
        before = rp.sarc_files(self.romfs.contents[self.romfs.common])['blyt/DoCommand_00.bflyt']
        old = rp.pane_positions(before)
        for style in STYLES:
            with self.subTest(style=style):
                data = self.common(style)['blyt/DoCommand_00.bflyt']
                new = rp.pane_positions(data)
                for b in 'ABXY':
                    self.assertEqual(new[f'T_{b}_00'], SLOTS[place[b]], f'letter {b}')
                    self.assertEqual(new[f'N_Btn{b}_00'], old[f'N_Btn{place[b]}_00'], f'button {b}')
                    for n in (1, 2, 3):
                        self.assertEqual(new[f'P_Capture{b}_{n:02}'], old[f'P_Capture{place[b]}_{n:02}'])
                self.assertEqual(new['N_BtnA_01'], old['N_BtnX_00'])
                self.assertEqual(new['N_CompanionBtnA_00'], old['N_BtnX_00'])
                self.assertEqual(new['N_LoopA_03'], tuple(a + b - c for a, b, c in
                                 zip(old['N_LoopA_03'], old['P_CaptureX_01'], old['P_CaptureA_01'])))
                # B, now on the left, reaches left as Y did and Y right as B did: origin + transform swapped
                for a, b in (('W_BaseB_00', 'W_BaseY_00'), ('T_GuideB_00', 'T_GuideY_00'), ('P_CaptureB_00', 'P_CaptureY_00')):
                    ra, rb = pane_raw(before, a), pane_raw(before, b)
                    na, nb = pane_raw(data, a), pane_raw(data, b)
                    self.assertEqual((na[9], na[0x2C:0x4C]), (rb[9], rb[0x2C:0x4C]), a)
                    self.assertEqual((nb[9], nb[0x2C:0x4C]), (ra[9], ra[0x2C:0x4C]), b)
                # X's bar stays (X is at the bottom now, its bar still reaches right)
                self.assertEqual(pane_raw(data, 'W_BaseX_00')[0x2C:0x4C], pane_raw(before, 'W_BaseX_00')[0x2C:0x4C])

    def test_upstream_diamonds_unchanged(self):
        # the generalised bflyt_diamond with DIAMOND_PARTNER: the expectations of romfs_prompts_test.py
        before = rp.sarc_files(self.romfs.contents[self.romfs.common])['blyt/DoCommand_00.bflyt']
        old = rp.pane_positions(before)
        for style in ('xbox-label', 'playstation-xbox'):
            new = rp.pane_positions(self.common(style)['blyt/DoCommand_00.bflyt'])
            self.assertEqual((new['T_A_00'], new['T_B_00'], new['T_X_00'], new['T_Y_00']),
                             ((2, -39), (39, 1), (-38, 0), (1, 39)))
            self.assertEqual(new['N_BtnA_00'], old['N_BtnB_00'])
            self.assertEqual(new['W_BaseB_00'], old['W_BaseB_00'], 'B keeps its bar on an Xbox layout')
        for style in ('xbox', 'playstation'):
            self.assertEqual(rp.pane_positions(self.common(style)['blyt/DoCommand_00.bflyt']), old)


if __name__ == '__main__':
    unittest.main()
