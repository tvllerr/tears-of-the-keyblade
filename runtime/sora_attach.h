// Sora in TotK (s321 gear2): the general attach bridge. Any TotK actor that the game hangs on a bone of its owner (Link's
// weapon, shield, bow, quiver, the Purah Pad on his hip, a fused material on its weapon ...) is drawn on one of SORA's
// bones instead, with TotK's own model: TotK keeps drawing it (its materials, fused parts, glow, effects), only its place
// changes. Ported from Legend of Kairi (D:/SoraBotW/src/sw-a41 runtime/linkpos.c "Link's BotW melee weapon in Sora's
// hand": linkpos_weapon_hand2 + wpn_hand_actor / wpn_show / wpn_model), made general (one slot per attached actor).
// runtime/sora_attach_win.c; Windows only for now, like the driver DLL loader.
//
// HOW (TotK 1.4.3, main+X = 0x7000000000 + X; recon D:/SoraBotW/recon/s321/S321_HELPER_GEAR2.md):
//   Every update the generic actor calc main+0x245030 (x19 = the actor) copies the actor's world matrix into its model
//   M = [[actor+0x228]+8] vt+0xe8 (= [+0x28]): M+0x1f8..0x227 (sead::Matrix34f, row-major: columns = the model's x / y / z
//   axes, column 3 = its world position, metres; M+0x228 = its scale). Found live with a write watch on Link's weapon's
//   model (Link drawn and hidden alike). The set sorattach's site (main+0x245b54, right after the copy) calls
//   sora_attach_hook through patch page +0xf20: for an actor in a live slot it writes Sora's bone x the slot's offset over
//   M+0x1f8. So ANY actor with a model can be moved (gear on Link's bones, an effect owner, a loose object); a slot only
//   changes where it is drawn, never its physics or its own actor position. (The gear attach main+0x3205b0 that the s320
//   mimic recon named was NOT seen running in play: not the per-update path.)
//   The model calc main+0x24cc30 builds the units from M+0x1f8 only for a unit with no bind (unit +0x40 == 0; with one it
//   uses an identity). VERIFIED live s321: Link's Weapon_Sword_002 (fused) = 1 unit, +0x40 0 -> moved, drawn in Sora's
//   hand (FULL shot sb/s321/gear2/shots/f2). A gear actor's MC copies Link's hidden switch (MC +0x108 bit 11, see
//   sora_host_win.c gear_inherit): SORA_ATTACH_SHOW clears that bit while the slot is live.
//
// GAME THREAD (the driver, from sora_mod_frame) for every call below; the hook runs on TotK's worker threads.
#pragma once

#include <stdint.h>

// (s328 holdshow) 8 -> 12: slots 0..4 are taken (gear 0, padhip 1, bow 2..4); the held items (sora_totk_holdshow.h) ask
// for 5..9 = TotK's 5 held materials (s328 probe: one actor each). An older exe refuses slots past its count (attach = 0).
// (s337 tgear) 12 -> 16: 12..14 = a co-op friend's held weapon each (tools/sora/driver/sora_totk_netgear.h, NET_MAX_PEERS 3).
#define SORA_ATTACH_SLOTS 16
// flags
#define SORA_ATTACH_SHOW 1   // its model is drawn even while Link is hidden (sora_host_win.c hide_link_frame leaves it shown)
#define SORA_ATTACH_KEEP 2   // leave it where the game puts it (bone / off unused): with SHOW = Link's own gear drawn in its own place
                             // while Link is hidden (LoK s251 bowshow: the bow in a mimic, where Sora takes Link's pose)
#define SORA_ATTACH_POS 4    // (s321 menus, LoK slatehip shsnap 2 + shkeep 1) only the PLACE moves: bone + off[5..7] (metres) in Sora's
                             // facing frame (+x = his LEFT, y up, z forward), the rotation stays the game's own this update
#define SORA_ATTACH_WORLD 8  // (s337 tgear) set by sora_totk_attach_world only: the model matrix is the driver's own world matrix
                             // (a friend's Sora: the exe has no bones of his body), written as given; no bone, no lead
// bone: an index into the body's bake (sora_draw.h actor 0 / the body drawn), or one of these
#define SORA_ATTACH_GRIP (-1)   // the Keyblade grip bone (LoK GRIP_BONE_OF: 228 of 240 bones, 229 of Roxas' 241)

#include <math.h>
#include <string.h>
// The model matrix a slot writes (pure, host-tested in tools/sora/driver/gear_test.c): g = the bone in the world
// (row-major 3x4, columns = its axes, column 3 = its place), off[8] as sora_totk_attach -> out (row-major 3x4, M+0x1f8).
// LoK linkpos.c wpn_model: model X = bone A0, Y = A2, Z = -A1; turns roll (about Z) / pitch (X) / yaw (Y); origin = bone -
// Z x back - s x (X gx + Y gy + Z gz); axes x s.
static inline void sora_attach_mtx(const float g[12], const float off[8], float out[12]) {
    float X[3] = {g[0], g[4], g[8]}, Y[3] = {g[2], g[6], g[10]}, Z[3] = {-g[1], -g[5], -g[9]};
    for (int t = 1; t <= 3; t++) {
        if (off[t] == 0) continue;
        float r = off[t] * 0.0174533f, cs = cosf(r), sn = sinf(r);
        float *p = t == 1 ? X : t == 2 ? Y : Z, *q = t == 1 ? Y : t == 2 ? Z : X;
        float np[3], nq[3];
        for (int i = 0; i < 3; i++) np[i] = cs * p[i] + sn * q[i], nq[i] = -sn * p[i] + cs * q[i];
        memcpy(p, np, sizeof np), memcpy(q, nq, sizeof nq);
    }
    float s = off[4] > 0.05f && off[4] < 4.0f ? off[4] : 1.0f;
    for (int i = 0; i < 3; i++) out[i * 4 + 0] = X[i] * s, out[i * 4 + 1] = Y[i] * s, out[i * 4 + 2] = Z[i] * s;
    for (int i = 0; i < 3; i++) out[i * 4 + 3] = g[3 + 4 * i] - Z[i] * off[0] - s * (X[i] * off[5] + Y[i] * off[6] + Z[i] * off[7]);
}

#ifdef _WIN32
// Put <actor> (guest pointer; <id> = its u32 at actor+0x10, checked by the hook so a freed + reused actor is never moved)
// on Sora's bone <bone> with off[8] (NULL = all 0, scale 1), as LoK's linkpos_weapon_hand2:
//   off[0] back (m): the model's origin is pulled back along its +Z by this much from the bone
//   off[1..3] roll / pitch / yaw (deg): turns about the model's own Z, then X, then Y (LoK wroll / wpitch / wyaw)
//   off[4] scale (<= 0.05 or >= 4 = 1), off[5..7] the model-space point (m, unscaled) that sits on the bone
// The model's axes from the bone's (LoK's BotW weapon frame): model +X = bone X, +Y = bone Z, +Z = bone -Y (KH2's grip
// bone points the blade down its -Y; a BotW / TotK weapon model runs along +Z). Call it EVERY player update while wanted:
// a slot not called for SORA_ATTACH_FRESH updates lets go (the game's own place again; a stopped / reloaded DLL = gone).
// Returns 1 when set, 0 when the slot / actor is bad.
__declspec(dllexport) int sora_totk_attach(int slot, uint64_t actor, uint32_t id, int bone, const float off[8], int flags);
__declspec(dllexport) void sora_totk_detach(int slot);   // at once
// (s337 tgear) As sora_totk_attach, but the model matrix is <mtx> (row-major 3x4 = M+0x1f8: columns = the model's x / y / z
// axes incl. its scale, column 3 = its place in the world, metres), written as given every update the slot is fresh (call it
// every player update, like sora_totk_attach). For an actor the driver made itself (a co-op friend's weapon). flags: SHOW
// may be added; KEEP / POS are ignored. 1 = set, 0 = bad slot / actor / matrix (a NaN).
__declspec(dllexport) int sora_totk_attach_world(int slot, uint64_t actor, uint32_t id, const float mtx[12], int flags);
// 1 when the hook moved the slot's actor within the last 2 player updates (LoK linkpos_weapon_shown: then hide the Keyblade)
__declspec(dllexport) int sora_totk_attach_shown(int slot);
// (LoK linkpos_weapon_lead) the hook leads the bone by Sora's feet velocity x ms (-200..200; LoK's s130 value 17 = default)
__declspec(dllexport) void sora_totk_attach_lead(int ms);

// Link's gear: the actor in EquipmentUser slot <eu> (0..7, [[Link+0x228]+0x230]+0x20 + eu x 0x18; s319 hide), its id
// and actor name (cap bytes). 1 = there is one, 0 = none. Lets a driver find the actor to attach without guest reads.
__declspec(dllexport) int sora_totk_link_gear(int eu, uint64_t *actor, uint32_t *id, char *name, int cap);
// (durability) the Life component of <actor> ([[actor+0x228]+0x2f8], its life [[lc+0x1830]+8]): *life = its life now.
// 1 = read, 0 = no such component. For a weapon TotK keeps its durability there (VERIFIED s321: Soldier's Broadsword life
// 23 = the pouch's 23/23; a Durability hit (sora_totk_hit type 13, 1) took it and the pouch to 22, then 21).
__declspec(dllexport) int sora_totk_actor_life(uint64_t actor, uint32_t id, int *life);

// (s321 menus, LoK linkpos_slate_model_game) the model matrix the GAME wrote for the slot's actor at the hook's last move,
// before the slot replaced it (row-major 3x4, column 3 = its place): where the game has it (hip, hand, a pedestal). 1 = one
// within the last 2 player updates.
__declspec(dllexport) int sora_totk_attach_game(int slot, float out[12]);

// exe-internal: hide_link_frame asks whether a gear actor stays shown while Link is hidden
int sora_attach_shows(uint64_t actor);
// (s321 menus) the live SHOW slots' actors + ids (for actors that are not in Link's EquipmentUser slots, e.g. the Purah Pad):
// returns how many (<= SORA_ATTACH_SLOTS)
int sora_attach_show_list(uint64_t actors[SORA_ATTACH_SLOTS], uint32_t ids[SORA_ATTACH_SLOTS]);
#endif
