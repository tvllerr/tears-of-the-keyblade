// Sora in TotK: the world as Sora's driver DLL sees it (runtime/sora_world_win.c): the enemies near Link, their life,
// damage, Link's own life, and whether an event, a load or a menu holds the world. Windows only for now (the driver
// DLL is), like sora_host.h. Research: D:/SoraBotW/recon/s319/S319_HELPER_ENEMY.md (TotK 1.4.3, helper "enemy").
//
// THREADS: every call but sora_totk_world_flags, sora_totk_screens and sora_totk_since_update_ms is for the GAME
// THREAD that runs the driver, i.e. from inside sora_mod_frame (the player update, sora_host_win.c sora_player_hook).
// There the actors cannot be freed under the call. sora_totk_set_life calls the game and refuses (-1) on a thread that
// runs no guest code. The three named calls only read and may run on any thread.
//
// Actors are named by (actor, id): the actor address and the id of its pool unit, as sora_totk_enemies returns them.
// Every call checks the pair again (readable, the game object's vtable in main, [actor + 0x10] == id, not dying)
// before it reads or writes anything, so a pair whose actor went away (or is not in the world yet, state < 4) is
// refused (-1), never followed. Life numbers are the game's own: Keese 1, Soldier Construct I 15, Link quarter hearts
// (120 = 30 hearts).
#pragma once

#include <stdint.h>

typedef struct SoraTotkEnemy {
    uint64_t actor;     // the actor (BaseProc) address
    uint32_t id;        // its pool unit's id: pass it with the actor to the calls below
    int32_t state;      // [actor + 0x24]: 4 in the world (Keese, Constructs); below 4 (not in the world yet) and 7..11
                        // (going away) are never listed
    float pos[3];       // [actor + 0x2b4] world position, metres
    float dist;         // metres from Link
    int32_t life, max_life;   // the Life component's numbers, -1 when it has none
    char name[48];      // the actor name ("Enemy_Keese"), cut at 47 characters
} SoraTotkEnemy;

#ifdef _WIN32
// The alive actors whose name starts "Enemy_", nearest first, at most max of them within radius metres of Link
// (radius <= 0: any distance). Returns how many were written; 0 before Link is in the world. One walk of the game's
// actor pool (~2500 units, ~0.2 ms).
__declspec(dllexport) int sora_totk_enemies(SoraTotkEnemy *out, int max, float radius);
// The actor's life and max life (either pointer may be NULL). 1 = read, -1 = no such actor or no Life component.
__declspec(dllexport) int sora_totk_enemy_life(uint64_t actor, uint32_t id, int32_t *life, int32_t *max);
// (s320 world) The nearest alive actor whose name starts "TBox_" (a treasure chest: field TBox_Field_*, shrine
// TBox_Dungeon_*), Sora in BotW's linkpos_tbox_near for Tears: its distance from Link in metres (-1 = none / no Link),
// its position (pos may be NULL) and name (name may be NULL). One walk of the actor pool, as sora_totk_enemies.
// Read by tools/sora/driver/sora_totk_chestanim.h (by name: an older exe lacks it).
__declspec(dllexport) float sora_totk_tbox_near(float pos[3], char *name, int n);
// (s323 worldobj) The alive actors whose name does NOT start "Enemy_" and that have a Life component (crates, pots, ore,
// trees, trunks, explosive barrels, hit switches ... and also animals, NPCs, items: the driver picks by name from its
// table, tools/sora/driver/sora_totk_world.h), nearest first, at most max of them within radius metres of Link
// (radius <= 0: any distance), filled as sora_totk_enemies fills its list. One walk of the actor pool, as sora_totk_enemies.
// Read by the driver by name (an older exe lacks it: the world objects then stay off).
__declspec(dllexport) int sora_totk_objects(SoraTotkEnemy *out, int max, float radius);
// Takes amount from the actor's life at once (an interlocked subtract, like the game's own; clamped to 0..max).
// Returns the new life, -1 when refused. A negative amount heals (up to max). At 0 the game kills the actor by itself
// (Keese 144 m away: falls, ~1.5 s later dying, then out of the pool); one 327 m away stayed alive at 0 for 6 s (GUESS:
// far actors' Life update does not run). Works on Soldier Construct I too (15 -> 14 kept, healed back to 15).
// No hit reaction (flinch) and no hit-stop: those are not found yet.
__declspec(dllexport) int sora_totk_damage(uint64_t actor, uint32_t id, int32_t amount);
// (s326 hpscale) Writes the actor's life holder: life (>= 1), only while it still holds cur (an interlocked compare and
// swap; no clamp here). max >= 0 writes the max holder first (put back when the life was not cur): TotK's Life update
// clamps life to max (s326 lab), so the co-op HP scaling raises both; -1 = the max untouched. 1 = written, 0 = its life was not cur (changed under us), -1 = refused (no actor / no Life
// component / life < 1). Read by the co-op driver by name (tools/sora/driver/sora_totk_nethps.h; an older exe lacks it).
__declspec(dllexport) int sora_totk_enemy_life_write(uint64_t actor, uint32_t id, int32_t cur, int32_t life, int32_t max);
// Sets the actor's life through the game's own "set life" message (Life component vt+0x90), applied at its next Life
// update. 1 = the game took it, 0 = it said no, -1 = refused (no actor, no Life component, or not on a guest thread).
// LIMIT (s319 live): it set a Keese to 0, but on a Soldier Construct I it returned 1 and changed nothing, neither
// lower (14 -> 10) nor higher (14 -> 15). Use sora_totk_damage to change an enemy's life.
__declspec(dllexport) int sora_totk_set_life(uint64_t actor, uint32_t id, int32_t life);
// Link's life and max life in quarter hearts (either pointer may be NULL). 1 = read, 0 = Link is not in the world.
__declspec(dllexport) int sora_totk_link_life(int32_t *life, int32_t *max);
// Sets Link's life (clamped to 0..max), written into his Life holder; the game's PlayerStatus and the hearts on the
// HUD follow. Returns the life written, -1 when Link is not in the world. 0 = Link dies: the driver's own call.
__declspec(dllexport) int sora_totk_link_set_life(int32_t life);

#define SORA_WORLD_EVENT 1u    // an event (cutscene) runs: EventMgr +0x58 set (the game skips the player's input)
#define SORA_WORLD_LOADING 2u  // the load fade is up (screen LoadingFade_00 open)
#define SORA_WORLD_SCREEN 4u   // a menu / system screen is open (title, pause menu, save / load, event fade ...): the deny
                               // list of sora_world_screens.h; any other screen counts as free play (s320 rev3 F2)
// The bits above, 0 = free play. Any thread. The Purah Pad and the pause menu stop the player update itself (no
// sora_mod_frame at all while they are open), see sora_totk_since_update_ms.
__declspec(dllexport) unsigned sora_totk_world_flags(void);
// The open screens' layout names, space separated, into out (n bytes, always 0-terminated); returns how many are
// open. Any thread. For logs (which screen set SORA_WORLD_SCREEN).
__declspec(dllexport) int sora_totk_screens(char *out, int n);
// Milliseconds since the latest player update began (any thread: large while a menu stops the world; -1 before the
// first), and between the latest two (from inside sora_mod_frame: how long the world stood still before this update,
// ~4000 after a few seconds of Purah Pad; -1 before the second).
__declspec(dllexport) int sora_totk_since_update_ms(void);
__declspec(dllexport) int sora_totk_update_gap_ms(void);

// (s320 target) TotK's own ZL lock-on, read only (game thread, like the enemy calls). *flags gets SORA_LOCK_CAMERA
// when the game camera is in its lock-on mode, SORA_LOCK_SCREEN when the lock-on marker screen (UIAttentionLockOnScreen,
// layout AttentionLockOn_00) is open, SORA_LOCK_LINK when that screen's actor link is set. Returns 1 and the linked
// actor as an (actor, id) pair (checked like the enemy list's: in the world, not going away) when there is one, else 0
// (*actor = 0, *id = -1). Any pointer may be NULL. Research: D:/SoraBotW/recon/s320/S320_HELPER_TARGET.md.
#define SORA_LOCK_CAMERA 1u
#define SORA_LOCK_SCREEN 2u
#define SORA_LOCK_LINK 4u
__declspec(dllexport) int sora_totk_lock_target(uint64_t *actor, uint32_t *id, unsigned *flags);

// (s320 moves) Link's stamina (game thread, like the enemy calls). TotK 1.4.3, Ghidra headless on the exefs
// (D:/SoraBotW/recon/s320/S320_HELPER_MOVES.md): the stamina block sits in the player component (actor comps +0x3a8,
// the player update's x19) at +0x1390; its update main+0x31d1e8 (called from main+0x89f3cc, next to the Life update)
// applies the frame's delta to the green stamina, spills a negative rest into the yellow extra, regenerates
// (max / 1000) * rate after the recovery wait, sets the exhausted bit when both are empty (kept until the green is full
// again) and mirrors the numbers into GameData. The AI node OneShotSetStamina (main+0x258b2c4) reaches it through the
// message 0x4b240002 (main+0x1cd9afc).
typedef struct SoraTotkStamina {
    float cur;          // +0x74 green stamina (1000 = one wheel: the update's own default max)
    float extra;        // +0x78 yellow (extra) stamina
    float wait;         // +0x40 recovery wait left (no regeneration while > 0); the game sets 10 (30 when exhausted)
    float wait_reload;  // +0x44 the value the wait was last set to
    uint32_t flags;     // +0x58 byte: bit 0 exhausted, bit 1 the frame's delta was positive
    int32_t delta;      // +0x18 this frame's delta accumulator (whole units; the update clears it) ...
    int32_t delta_milli;// +0x7c ... and its thousandths
    float regen, scale; // +0x50 regeneration rate, +0x54 the factor both the delta and the regeneration are scaled by
} SoraTotkStamina;
// 1 = read (Link in the world, the block checked: player component's actor = Link, its vtable in main), 0 = not.
__declspec(dllexport) int sora_totk_stamina(SoraTotkStamina *out);
// Pays cost stamina at once (green first, the rest from the yellow extra, nothing below 0), as the update itself takes
// a negative delta; then, when hold_wait > 0, restarts the recovery wait at hold_wait unless more is left (the game's
// own three writes: +0x40 = +0x44 = hold_wait, +0x48 = -1). cost 0 + hold_wait = only the wait. Returns what was paid
// (less than cost when there was not enough), -1 = Link not in the world. The game sets the exhausted bit itself at
// its next stamina update when both are empty.
__declspec(dllexport) float sora_totk_stamina_pay(float cost, float hold_wait);
// (s321 bstance, runtime/sora_equip_win.c) Equips pouch entry `index` of pouch type `type` (0 weapon, 3 shield; s323: 1 bow) through
// TotK's own pouch equip (main+0x20a1128: Pouch.<..>.EquipIndex = index, then Link's EquipmentUser lets go of the old
// actor and builds the new one), as TotK's pause menu does. Game thread only (inside the player update). 1 = taken,
// 0 = TotK said no (an empty entry / the one already equipped), -1 = not now (not the game thread), -2 = no pouch
// manager / Link yet (or its EquipmentUser is not Link's), -3 = a bad type / index or not TotK 1.4.3.
// Legend of Kairi's linkpos_pouch_equip. Read by tools/sora/driver/sora_totk_gear.h by name.
__declspec(dllexport) int sora_totk_pouch_equip(int type, int index);
// (s321 polish, runtime/sora_equip_win.c) Takes the equipped item of pouch type `type` off (only 3, the shield: Legend of
// Kairi's eqshield "None", linkpos_pouch_unequip) through TotK's own pouch unequip (main+0x20a9a28 with the arguments TotK's
// pause menu passes at main+0x2126bc8: Pouch.Shield.EquipIndex = -1). hand = 1: then also Link's EquipmentUser lets go of
// the slot's actor (main+0x1b70a04(eu, 4, 0, 0, 0, 0, 1), the call TotK's BSA node OneShotChangeEquipmentForPouch makes
// for an EquipIndex < 0). Game thread only. 1 = done (also when nothing was equipped), 0 = TotK said no, -1 not now,
// -2 no pouch manager / Link, -3 a bad type or not TotK 1.4.3. Read by tools/sora/driver/sora_totk_gear.h by name.
__declspec(dllexport) int sora_totk_pouch_unequip(int type, int hand);
// (s323 armour) Armour (Legend of Kairi's eqarmor): sora_totk_pouch_equip(4, Pouch.Armor entry 0..299) wears the piece in the
// slot of its PouchSort tag (main+0x20a8e54); sora_totk_pouch_unequip(4 + slot, any) takes slot 0 Head / 1 Upper / 2 Lower
// off (main+0x20aa9d4 / 0x20aaae4 / 0x20aabf4, LoK's pouch types 4..6). The pouch's types the bridge takes: bit t = the equip
// takes type t, bit 8 + t = the unequip takes type t (an exe without this export: equip 0 / 3 (+ 1 since s323 bow), unequip 3 only).
__declspec(dllexport) int sora_totk_pouch_caps(void);
// (s328 twarp) TotK's own fast travel to a spot (runtime/sora_warp_win.c: the map's Travel call main+0x1fd1470 on the
// scene's WarpMgr; event DmF_SY_WarpIn, NextBanc "MainField"). For the co-op "warp to a friend" (Legend of Kairi sora_warp.h).
// sora_totk_warp_to: game thread only; 1 = the EventMgr took it, 2 = asked (not known), 0 = refused, -1 = not now (not the
// game thread), -2 = no WarpMgr / EventMgr refusing (nothing called), -3 = another version / bad numbers. yaw = radians (GUESS).
// sora_totk_warp_ready: any thread (reads only); 1 = both managers there and the EventMgr takes requests, 0 = not now.
__declspec(dllexport) int sora_totk_warp_ready(void);
__declspec(dllexport) int sora_totk_warp_to(const float pos[3], float yaw);
#endif
