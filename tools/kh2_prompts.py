# Sora in TotK (Tears of the Keyblade), s320 prompts: the button prompts of the KH2 / Legend of Kairi pad layout.
"""The glyph tables of the KH2 / LoK layout's button prompts (tools/make_romfs_patches.py --prompts kh2 | kh2-xbox |
kh2-playstation; runtime/sora_prompts.h picks the folder). Pure tables, no game files.

With TOTK_SORA_LAYOUT on (default since s320) the gamepad's four face buttons press the Switch buttons by POSITION
through two tables (runtime/sora_layout.h k_sora_layout_field / k_sora_layout_menu):
  FIELD (in the world):           south = X (jump), east = Y (attack), west = B (Sora's guard / roll / glide),
                                  north = A (talk / pick up)
  MENU  (menus, talks, events):   south = B (back), east = A (confirm), west = Y, north = X (= Nintendo by position)
A prompt names a Switch button, so it must show the label of the PHYSICAL button that presses it. TotK draws its
prompts from two sources (tools/make_romfs_patches.py docstring, docs/controls.md):
  - the action prompt in play (blyt/DoCommand_00.bflyt: "A Talk", "A Pick up" ...): the images Nt_KeyTex<K>_00 of the
    Common archive, the one-letter panes of its diamond (+ LayoutMsg/DoCommand_00.msbt) and the diamond's shape. Only
    DoCommand_00 uses those images in the 1.4.3 Common archive (s320 scan). It is drawn in the world: FIELD table.
  - every other prompt (menu footers, talks, tutorial popups, the dialogue log): the glyphs U+E040..E043 of the button
    font. One glyph per button for the whole game, and most of them sit in menus / talks / popups that stop the world:
    MENU table. (In-world text guides, e.g. an ability's own guide, therefore show the MENU glyph: known limit.)
The family is the pad's labels: playstation (shapes), xbox (letters A B X Y at south east west north) or nintendo
(the game's own letters at a Switch pad's places: B A Y X).
"""

# Switch button -> the physical position that presses it (must match runtime/sora_layout.h; tools/sora_prompts_test.py)
FIELD_POS = {'A': 'north', 'B': 'west', 'X': 'south', 'Y': 'east'}
MENU_POS = {'A': 'east', 'B': 'south', 'X': 'north', 'Y': 'west'}
# Where each button sits on a Switch pad, as the action prompt's diamond draws it (A right, B bottom, X top, Y left)
SWITCH_POS = {'A': 'east', 'B': 'south', 'X': 'north', 'Y': 'west'}
# The label on each position of a pad family
LABELS = {
    'playstation': {'south': '×', 'east': '○', 'west': '□', 'north': '△'},
    'xbox': {'south': 'A', 'east': 'B', 'west': 'X', 'north': 'Y'},
    'nintendo': {'south': 'B', 'east': 'A', 'west': 'Y', 'north': 'X'},
}
# --prompts style -> pad family; the folder is romfs-patches-<style> (runtime/sora_prompts.h sora_prompts_folder)
STYLES = {'kh2': 'nintendo', 'kh2-xbox': 'xbox', 'kh2-playstation': 'playstation'}


def face(positions, family):
    """Switch button -> the label of the physical button that presses it under positions (FIELD_POS or MENU_POS)."""
    return {button: LABELS[family][pos] for button, pos in positions.items()}


def diamond_place(positions):
    """Switch button -> the Switch button whose place in the action prompt's diamond it takes, so each piece sits where
    its physical button is (make_romfs_patches.py bflyt_diamond). xbox-label's is {A: B, B: A, X: Y, Y: X}."""
    at = {pos: button for button, pos in SWITCH_POS.items()}
    return {button: at[pos] for button, pos in positions.items()}


def texture_sources(family):
    """Nt_KeyTex<K>_00 -> the original image it takes in the FIELD table, for the letter families (nintendo, xbox):
    the game's own letter image of the label (an Xbox label is the same letter). PlayStation draws shapes instead."""
    assert family in ('nintendo', 'xbox'), family
    return {f'Nt_KeyTex{button}_00': f'Nt_KeyTex{label}_00' for button, label in face(FIELD_POS, family).items()}


def font_swaps(family):
    """The (code point, code point) glyph pairs of the button font that trade places for the MENU table, for the letter
    families: nintendo none (the game's own), xbox A with B and X with Y (as --prompts xbox)."""
    labels = face(MENU_POS, family)
    cp = {'A': 0xE040, 'B': 0xE041, 'X': 0xE042, 'Y': 0xE043}
    pairs = []
    for button, label in labels.items():
        assert labels[label] == button, f'MENU {family}: not a swap of pairs'
        if button < label:
            pairs.append((cp[button], cp[label]))
    return tuple(sorted(pairs))
