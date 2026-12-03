# Host test of tools/kh2_prompts.py (s320 prompts): the KH2 / LoK layout's prompt tables against the layout itself
# (runtime/sora_layout.h k_sora_layout_field / k_sora_layout_menu, parsed from the header) and the glyphs each pad family
# shows. Run by tools/sora/hosttest/test_prompts.sh; any python 3.
import importlib.util
import re
import sys
from pathlib import Path

repo = Path(__file__).resolve().parents[3]
spec = importlib.util.spec_from_file_location('kh2_prompts', repo / 'tools/kh2_prompts.py')
k = importlib.util.module_from_spec(spec)
spec.loader.exec_module(k)
passed = failed = 0


def check(cond, what):
    global passed, failed
    if cond:
        passed += 1
    else:
        failed += 1
        print('FAIL', what)


# the layout's tables: face index south, east, west, north -> B_<button>
header = (repo / 'runtime/sora_layout.h').read_text(encoding='utf-8')
positions = ('south', 'east', 'west', 'north')
for name, table in (('field', k.FIELD_POS), ('menu', k.MENU_POS)):
    m = re.search(r'k_sora_layout_%s\[SORA_LAYOUT_FACES\] = \{([^}]*)\}' % name, header)
    check(m is not None, f'{name} table in sora_layout.h')
    buttons = [b.strip().removeprefix('B_') for b in m[1].split(',')]
    from_header = {b: positions[i] for i, b in enumerate(buttons)}
    check(from_header == table, f'{name}: sora_layout.h {from_header} == kh2_prompts {table}')

# the world's table: what the action prompt shows
check(k.face(k.FIELD_POS, 'playstation') == {'A': '△', 'B': '□', 'X': '×', 'Y': '○'}, 'field playstation')
check(k.face(k.FIELD_POS, 'xbox') == {'A': 'Y', 'B': 'X', 'X': 'A', 'Y': 'B'}, 'field xbox')
check(k.face(k.FIELD_POS, 'nintendo') == {'A': 'X', 'B': 'Y', 'X': 'B', 'Y': 'A'}, 'field nintendo letters')
# the menus' table: what the button font shows = upstream's Nintendo-by-position prompts
check(k.face(k.MENU_POS, 'playstation') == {'A': '○', 'B': '×', 'X': '△', 'Y': '□'},
      'menu playstation = button_icons.PS_FACE nintendo')
check(k.face(k.MENU_POS, 'xbox') == {'A': 'B', 'B': 'A', 'X': 'Y', 'Y': 'X'}, 'menu xbox = KEY_LETTERS')
check(k.face(k.MENU_POS, 'nintendo') == {'A': 'A', 'B': 'B', 'X': 'X', 'Y': 'Y'}, 'menu nintendo = the game\'s own')
check(k.font_swaps('xbox') == ((0xE040, 0xE041), (0xE042, 0xE043)), 'xbox font = make_romfs_patches KEY_GLYPHS')
check(k.font_swaps('nintendo') == (), 'nintendo font unchanged')
try:
    k.font_swaps('playstation')   # shapes are drawn, not swapped
    check(False, 'font_swaps(playstation) refuses')
except (AssertionError, KeyError):
    check(True, '')
# the diamond: each piece where its physical button is
place = k.diamond_place(k.FIELD_POS)
check(place == {'A': 'X', 'B': 'Y', 'X': 'B', 'Y': 'A'}, f'field diamond {place}')
check(sorted(place.values()) == ['A', 'B', 'X', 'Y'], 'a permutation')
xbox_label = {'A': 'south', 'B': 'east', 'X': 'west', 'Y': 'north'}   # upstream xbox-label: DIAMOND_PARTNER
check(k.diamond_place(xbox_label) == {'A': 'B', 'B': 'A', 'X': 'Y', 'Y': 'X'}, 'xbox-label gives DIAMOND_PARTNER')
check(k.diamond_place(k.MENU_POS) == {b: b for b in 'ABXY'}, 'menu table = the Switch diamond')
# the letter images (FIELD): Nt_KeyTex<K>_00 takes the image of its label's letter
check(k.texture_sources('nintendo') == {'Nt_KeyTexA_00': 'Nt_KeyTexX_00', 'Nt_KeyTexB_00': 'Nt_KeyTexY_00',
                                        'Nt_KeyTexX_00': 'Nt_KeyTexB_00', 'Nt_KeyTexY_00': 'Nt_KeyTexA_00'},
      'nintendo textures')
check(k.texture_sources('xbox') == {'Nt_KeyTexA_00': 'Nt_KeyTexY_00', 'Nt_KeyTexB_00': 'Nt_KeyTexX_00',
                                    'Nt_KeyTexX_00': 'Nt_KeyTexA_00', 'Nt_KeyTexY_00': 'Nt_KeyTexB_00'}, 'xbox textures')
check(set(k.STYLES) == {'kh2', 'kh2-xbox', 'kh2-playstation'}, 'styles')
# the styles are the folder names runtime/sora_prompts.h loads
prompts_h = (repo / 'runtime/sora_prompts.h').read_text(encoding='utf-8')
for style in k.STYLES:
    check(f'"romfs-patches-{style}"' in prompts_h, f'sora_prompts.h names romfs-patches-{style}')
gen = (repo / 'tools/make_romfs_patches.py').read_text(encoding='utf-8')
for style in k.STYLES:
    check(f"'{style}'" in gen, f'make_romfs_patches.py --prompts {style}')
print(f'kh2_prompts_test: {passed} passed, {failed} failed')
sys.exit(1 if failed else 0)
