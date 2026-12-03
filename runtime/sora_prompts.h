// Sora in TotK (Tears of the Keyblade), s320 prompts: TotK's button prompts for the KH2 / Legend of Kairi pad layout.
//
// With the KH2 layout on (TOTK_SORA_LAYOUT, default ON since s320; runtime/sora_layout.h) the pad's face buttons press
// the Switch buttons by position, one table in the world and one in menus, so the game's own prompts name the wrong
// button. The prompts are data the game reads once at boot (fonts, the Common UI archive, the messages), so they come
// from a RomFS overlay folder as upstream's Xbox / PlayStation prompts do: tools/make_romfs_patches.py --prompts kh2 |
// kh2-xbox | kh2-playstation (tables: tools/kh2_prompts.py) writes romfs-patches-kh2[-xbox|-playstation] next to
// romfs-index.bin, made at install from the player's own game files (never shipped). runtime/romfs.c overlay_init
// loads that folder in place of the folder of the same prompts (TOTK_PROMPTS: nintendo, xbox, playstation; pc keeps its
// own: the keys are not remapped). The action prompt in play shows the world's table, every other prompt the menus'.
// TOTK_SORA_PROMPTS=0, the layout off, or the folder missing: exactly the upstream prompts.
// Pure (no Win32, no game): host test tools/sora/hosttest/sora_prompts_test.c.
#pragma once
#include <stddef.h>

#include "input_map.h"   // PROMPTS_NINTENDO, PROMPTS_XBOX, PROMPTS_PLAYSTATION, PROMPTS_PC

// 1 when the KH2 prompts apply: the layout is on (sora_input_layout_on) and TOTK_SORA_PROMPTS is not "0".
static inline int sora_prompts_want(int layout_on, const char *setting) {
    return layout_on && !(setting && setting[0] == '0' && setting[1] == 0);
}

// The KH2 prompts' folder for an input_prompts_pick value, NULL for the keyboard and mouse ones (and anything else).
// The name after "romfs-patches-" is make_romfs_patches.py's --prompts style.
static inline const char *sora_prompts_folder(int pick) {
    return pick == PROMPTS_NINTENDO      ? "romfs-patches-kh2"
           : pick == PROMPTS_XBOX        ? "romfs-patches-kh2-xbox"
           : pick == PROMPTS_PLAYSTATION ? "romfs-patches-kh2-playstation"
                                         : NULL;
}
