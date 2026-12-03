// Sora in TotK (s321 padfind): the dark red "crown" on top of Sora's head. It is NOT something of Link's: it is a group of
// KH2 Sora's own model, drawn by the body pass (runtime/sora_draw_win.c group_drawn) as Legend of Kairi's draw does
// (D:/SoraBotW/src/sw-a41 runtime/sora_draw.c, since s10; s263 chars helper saw it in LoK pictures too).
// VERIFIED (D:/SoraBotW/data bakes, sb/s321/padfind/groups.py): P_EX100's group 3 = texture 2 (128x64, a dark red crown with
// alpha; the bake stores BGRA), KH2 group attr 0x843 (alpha phase + alpha + bits 6 and 11), 48 triangles, all on bone 140
// (the head), top of the head (idle: 124.7 .. 140.4 cm). The same group is in every bake made from P_EX100's mesh: sora,
// anti / final / limit / master / valor / wisdom (forms/), gt_sora (outfits/), skate_sora (attr 0x842); no other bake has a
// 128x64 group with these bits (Roxas, Kairi, Halloween, Christmas, Timeless River, Space Paranoids, the summons).
// GUESS: KH2 does not show it in normal play (no crown on Sora's head in KH2), so KH2 hides it by a part / texture
// animation the bake does not carry; which one is not found (the KH2 FM exe was not read for it).
// TOTK_SORA_CROWN (exe knob, read like the light knobs: env / totk.ini, again when the settings change):
//   1 = drawn (Legend of Kairi's look, today's: the default, see SORA_CROWN_DEF)
//   0 = that group is not drawn (body pass and drop-shadow mask)
#pragma once
#include <stdint.h>

#ifndef SORA_CROWN_DEF
#define SORA_CROWN_DEF 0   // (user s321: removed in both mods; 1 = the old look)
#endif

// Is a draw-bake group P_EX100's head crown? attr = the bake's group attr (KH2 bits; 0x100 = our weapon bit), tw x th =
// its texture's size.
static inline int sora_crown_group(uint32_t attr, uint32_t tw, uint32_t th) {
    return !(attr & 0x100u) && (attr & 0xFFEu) == 0x842u && tw == 128 && th == 64;
}
