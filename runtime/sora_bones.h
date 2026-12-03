// Sora in TotK (s320 mimic): Link's bone world matrices for Sora's driver DLL (runtime/sora_bones_win.c, exported into
// totk.dll.a). Sora takes Link's pose bone for bone (the driver's retarget, tools/sora/driver/sora_totk_mimic.h) while
// he has no KH2 motion for what Link does: climbing, swimming, knockdowns, events, riding ... Windows only for now (the
// driver DLL is). GAME THREAD only: from inside sora_mod_frame (the player update), like the actor calls of sora_world.h.
// Research: D:/SoraBotW/recon/s320/S320_HELPER_MIMIC.md (TotK 1.4.3, helper "mimic").
//
// Link's body skeleton is the model unit (of the Player actor's model, [[comps + 8] + 0x28]) whose bone name table has
// "Skl_Root". Each bone = 16 floats, the game's own layout (nn::g3d world matrix, column-major 4x4 without the last
// row's meaning): floats 0..2 the bone's x axis, 4..6 its y axis, 8..10 its z axis, 12..14 its world position (metres;
// the model's origin shift already added, as the game's own getter main+0xabec does). Axes keep the model's scale.
#pragma once

#include <stdint.h>

#ifdef _WIN32
// Copies Link's bone world matrices (up to max bones, 16 floats each) into out and returns how many bones the skeleton
// has (> max: only max were copied), 0 when Link, his model or the skeleton is not there (nothing written then).
// out may be NULL (max 0) to ask for the count.
__declspec(dllexport) int sora_totk_link_bones(float *out, int max);
// The skeleton's bone index of a bone name ("Skl_Root", "Head", ...), -1 when there is no such bone (or no skeleton).
__declspec(dllexport) int sora_totk_link_bone_index(const char *name);
// The name of bone i into out (cap bytes, always 0-terminated); returns its length, -1 when there is no bone i.
__declspec(dllexport) int sora_totk_link_bone_name(int i, char *out, int cap);
#endif
