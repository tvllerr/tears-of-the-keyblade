// Sora in TotK: the enemy body-velocity bridge (runtime/sora_ebody_win.c, s321 helper `airhold`): Legend of Kairi's
// KH2 air hit reactions (sw-a41 runtime/sora_airhold.h) move a hit enemy on KH2's blow / hop curve. LoK does it with
// BotW's own RigidBody::setLinearVelocity on the ragdoll bodies and an exe "controller lift" (sw-a41 runtime/linkpos.c
// linkpos_enemy_vel: the enemy's character controller velocity written after its step, the game's gravity replaced).
// Tears' equivalents: the enemy's Cct velocity step (main+0x560ab0, the same step sora_host_win.c reroutes for Link's
// KH2 movement) and setLinearVelocity on the actor's main body (main+0x567750, S320_HELPER_RECON2.md R4).
// The driver looks the exports up by name (an older exe has none: then no air reactions, logged).
#pragma once
#include <stdint.h>

#ifdef _WIN32
// What the bridge knows about one actor (sora_totk_enemy_body): its Cct and main body, and the Cct steps it saw.
typedef struct SoraTotkEBody {
    uint64_t cct;        // the actor's character controller ([[[[actor+0x228]+0x50]+0x20]+0x10]+8), 0 = none
    uint64_t body;       // its main rigid body (main+0x98b050: [[[actor+0x228]+0x50]+0x20]+0x150), 0 = none
    int mode;            // the Cct step mode at its last lifted step (0 ground, 1 air, 2+ other; -1 none yet)
    unsigned steps;      // Cct steps of this actor's lift seen since it was turned on (all modes)
    unsigned lifted;     // ... of those, steps whose velocity was ours (mode 0 / 1)
    float game_v[3];     // the velocity the game's own step gave at the last lifted step (m/s)
    float our_v[3];      // the velocity written there (m/s)
    float body_v[3];     // the body's pending / last linear velocity (setLinearVelocity's own read; m/s)
} SoraTotkEBody;

// The controller lift (LoK linkpos_enemy_vel): while on and renewed every player update, the actor's Cct step returns
// exactly (vx, vy, vz) m/s world (the game's own share and gravity replaced; Havok still collides); a step in mode 2+
// (not on the ground / in the air) stays the game's. on 0 = let go at once. Lapses 2 player updates after the last
// renewal (a driver that stopped). Game thread (the driver frame). Returns 1 = lifted, 0 = the actor has no Cct (use
// sora_totk_body_vel), -1 = refused (not a live actor / id, no Cct step to reroute, 8 lifts already).
// (s324 tcoop03d) on 2 = keep the row (for sora_totk_enemy_face) but leave the velocity to the game's own step: a
// co-op puppet standing on its owner's spot (s324 probe p5: an enemy whose Cct velocity is replaced lands no attack).
__declspec(dllexport) int sora_totk_enemy_vel(uint64_t actor, uint32_t id, int on, float vx, float vy, float vz);
// One setLinearVelocity(v) on the actor's main body (LoK ah_body_vel), now. Game thread. 1 = called, 0 = no body,
// -1 = refused / no guest cpu.
__declspec(dllexport) int sora_totk_body_vel(uint64_t actor, uint32_t id, const float v[3]);
// The bridge's view of the actor (diag + the driver's floor / landing checks). 1 = read, 0 = refused.
__declspec(dllexport) int sora_totk_enemy_body(uint64_t actor, uint32_t id, SoraTotkEBody *out);

// (s324 tcoop03d, co-op puppets) The lifted actor's facing: while its lift is on (sora_totk_enemy_vel) and this is
// renewed every player update, the Cct's apply module turns its body to yaw (rad, direction (sin, cos) in world x, z, as
// atan2f(m02, m22) of the actor rotation reads it) in one step, as sora_totk_set_link_yaw does for Link (sora_host_win.c
// cct_face_hook); NaN = off. Lapses with the lift. 1 = set, 0 = no lift on this actor, -1 = no apply module to reroute.
__declspec(dllexport) int sora_totk_enemy_face(uint64_t actor, uint32_t id, float yaw);

// (exe side) sora_host_win.c's Cct step reroute hands every non-Link Cct step here: 1 = handled (orig was called and
// the output replaced), 0 = not lifted (the caller runs the step as before).
typedef struct Cpu Cpu;
int sora_ebody_step(Cpu *c, uint64_t cct, void (*orig)(Cpu *));
int sora_host_cct_hook(void);   // (sora_host_win.c) the Cct step reroute on (once); 0 = none
int sora_ebody_face(Cpu *c, uint64_t cct);   // (sora_host_win.c cct_face_hook) every non-Link Cct apply step: 1 = turned
int sora_host_face_hook(void);  // (sora_host_win.c) the Cct apply module reroute on (once); 0 = none
#endif
