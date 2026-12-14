// Sora in TotK (Tears of the Keyblade), s336 tlootprobe: the three game calls shared co-op loot needs (Duet D5 feature 1,
// "create an item, delete an actor, take a map item out"), as exe exports (s336: for a probe driver, recon only; no loot
// glue called them then; s337 tloot: sora_totk_netloot.h does). Report: D:/SoraBotW/recon/s336/S336_HELPER_TLOOTPROBE.md.
//
// TotK 1.4.3 (main = MOD_MAIN_BASE). Found with capstone + Ghidra headless on a copy of the s318 project
// (D:/SoraBotW/sb/s336/tlootprobe/ghidra). VERIFIED static = read in the code; live results are in the report.
//   CREATE  main+0x599670 (ActorMgr, char **name, CreateArg *arg, Handle *out, 1, 0, 0, 0, 0, NULL, NULL) = the call the AI node
//           ExecuteGenericRequestCreateActor makes (its enter main+0x231fa58; vtable main+0x3770d00, ctor main+0xf0ffdc; its
//           parameters IsDeleteWhenLeave +0x40, ActorName +0x48, InstanceName +0x58, Pos +0x68, Rot +0x70). It loads
//           "Pack/Actor/<name>.pack" and creates the actor later (asynchronous). ActorMgr = [[main+0x395e008]]. The
//           node's CreateArg (0x98 bytes, all zero but): +0x00 pos (3 floats), +0x0c rot (3x3 floats, the node's default is
//           the identity at main+0x2d02770), +0x30 scale (3 floats; the node copies main+0x2d02848 = 1, 1, 1), +0x40 char *
//           InstanceName, +0x90 u8 = 3. Handle = one u64: [h] u32 & 0xffff = 3 created (main+0x2ae4ca0), 4 failed
//           (main+0xc72a20), 0 none (main+0xc72a00 tests != 0); on 3 the actor must be TAKEN with main+0x89fe48 (&h, 1)
//           (the node update's main+0x1877160 does; s336 lp2: a request released at 3 without it never showed an actor).
//           Spawned actors (drops, created) DO have a placement object, Hash 0xffffffffffffffff (s336 lp2 live).
//           Release main+0x2ae4d2c(&h) (the node does it on 4 and in
//           its leave). VERIFIED static. Rot layout (row or column major) for a yaw: GUESS.
//   DELETE  main+0x63baa8 (actor, reason): the request the nodes OneShotGenericDeleteThisActor (calc main+0x2534c54,
//           reason 0, vtable main+0x37ef048) and OneShotGenericFarDeleteThisActor (calc main+0x2534d0c, reason 3,
//           vtable main+0x37ef170) make (their "fade" variant main+0x63b6b0 falls back to it). It returns at once for a
//           state 7..11 actor (already going) and walks BaseProcMgr [[main+0x395da68]]. VERIFIED static.
//   TAKEN   GameData Bool64bitKey, keyed by the PLACED actor's 64-bit instance Hash (Banc "Hash" = [[actor+0x370]+0x88]):
//           key = Hash for items / weapons / rupees / fruit / enemies (ResetTypeValue 336 for items), Hash ^ 2 for
//           breakables (Kibako, barrels, AsbObj: the getter main+0x1b55e18), Hash ^ 1 for enemies (main+0x1c954a8).
//           Measured on the romfs GameDataList.Product.140 (130,375 keys) against all 2,006,045 Banc placements: 16,760 of
//           17,238 Item_*, 19,805 of 19,805 MinusRupee_*, 1,679 of 1,687 Weapon_* have a Hash key. The game's setter
//           main+0x2ab6e5c (gdm, bool v, u64 key) (gdm = [[main+0x395dff0]]): 0 key = nothing; a binary search of the sorted
//           table (count gdm+0xc58, entries [gdm+0xc60], 0x10 each) then a QUEUED write main+0x2abcf5c (gdm+0xc58, v, index:
//           an interlocked ring push, applied later by main+0x2ab6eec which writes entry +0xc and the changed bits +0xe).
//           Callers: main+0x1b55ee4, main+0x1c954ac. VERIFIED static. That a set Hash flag keeps a map item out after a
//           reload: the probe's question (report).
// (s337 tloot) The writers' only caller is the co-op driver's shared loot (tools/sora/driver/sora_totk_netloot.h, its key
// TOTK_SORA_NET_LOOT): no call = the exe as before. Start-time kill switch TOTK_SORA_ITEM_CALLS=0: every writer below returns
// -4 and calls nothing (s336: it was opt-in for the probe). Readers (sora_totk_items, sora_totk_actor_hash) always work.
#pragma once

#include <stdint.h>
#include <string.h>

#define SORA_ITEM_ARG_SIZE 0x98

// The node's CreateArg for pos, a yaw (radians about +Y; 0 = the identity rot) and an InstanceName pointer (guest memory).
// Pure: the host test checks it byte for byte against the node's layout.
static inline void sora_item_arg_fill(uint8_t arg[SORA_ITEM_ARG_SIZE], const float pos[3], float c, float s, uint64_t inst) {
    float rot[9] = {c, 0, s, 0, 1, 0, -s, 0, c};   // (GUESS: row-major rotation about Y; identity for yaw 0 either way)
    const float one[3] = {1, 1, 1};
    memset(arg, 0, SORA_ITEM_ARG_SIZE);
    memcpy(arg + 0x00, pos, 12);
    memcpy(arg + 0x0c, rot, 36);
    memcpy(arg + 0x30, one, 12);
    memcpy(arg + 0x40, &inst, 8);
    arg[0x90] = 3;
}

// The co-op wire id of a 64-bit instance Hash: tools/sora/driver/sora_totk_netedmg_core.h te_fold, repeated (pure).
static inline uint32_t sora_item_fold(uint64_t h) {
    if (!h) return 0;
    uint32_t f = (uint32_t)(h ^ (h >> 32));
    return f ? f : 1;
}

// (s337 review337b F4) the names sora_totk_items lists: LoK's loot prefixes (sora_net_loot.h lt_is_loot: Item_ / Weapon_ /
// PutRupee; the driver filters the rest), so its max counts loot only (trees, rocks, NPCs, grass never fill it). Pure.
static inline int sora_item_loot_name(const char *n) {
    return n && (!strncmp(n, "Item_", 5) || !strncmp(n, "Weapon_", 7) || !strncmp(n, "PutRupee", 8));
}

typedef struct SoraTotkItem {
    uint64_t actor;      // the actor (BaseProc) address
    uint32_t id;         // its pool unit's id
    int32_t state;       // [actor + 0x24] (4 in the world; 7..11 going away are not listed)
    float pos[3];        // [actor + 0x2b4]
    float dist;          // metres from pos0
    uint64_t hash;       // [[actor + 0x370] + 0x88], 0 = no placement (spawned: drops, created actors)
    uint32_t inst_flags; // [[actor + 0x370] + 0x14]
    uint32_t pad;
    char name[48];       // [actor + 0x218]
} SoraTotkItem;

#ifdef _WIN32
// (Duet D5 step 3 "sora_totk_items") Every alive actor within radius metres of pos0 (NULL = Link's feet; radius <= 0 = any
// distance) whose name is a loot name (sora_item_loot_name; s337 review337b F4: was "not Enemy_ / Player"), nearest first,
// at most max. The driver picks the item names from its table. One walk of the actor pool (sora_world_win.c's walk). Any thread (reads only). Returns the count.
__declspec(dllexport) int sora_totk_items(SoraTotkItem *out, int max, const float pos0[3], float radius);
// [[actor+0x370]+0x88] (the placed actor's 64-bit instance Hash) and [[actor+0x370]+0x14] (its flags word; bit 4 = the
// breakable "broken" flag is kept, main+0x1b55e28). 1 = read, 0 = no instance object; spawned actors (drops, created) have one with Hash ~0 (s336 lp2),
// -1 = no such actor. Any thread (reads only).
__declspec(dllexport) int sora_totk_actor_hash(uint64_t actor, uint32_t id, uint64_t *hash, uint32_t *flags);
// Asks the game to delete the actor (main+0x63baa8, reason 0 = OneShotGenericDeleteThisActor's). Game thread.
// 1 = asked, -1 = not now (no game thread / stack), -2 = no such actor / already going, -4 = TOTK_SORA_ITEM_CALLS off.
__declspec(dllexport) int sora_totk_actor_delete(uint64_t actor, uint32_t id, int reason);
// Asks the game to create actor <name> at pos (main+0x599670, as ExecuteGenericRequestCreateActor). One request at a time.
// 1 = asked (poll), 0 = the game said no at once, -1 = not now / a request is still pending, -3 = bad name or numbers,
// -4 = off. Game thread.
__declspec(dllexport) int sora_totk_actor_create(const char *name, const float pos[3], float yaw);
// The pending request: 0 none, 1 pending, 3 created (the actor TAKEN from the request with main+0x89fe48 (&h, 1), as the
// node does; *actor = it, may be NULL), 4 failed (released). 3 / 4 are reported once. Game thread.
__declspec(dllexport) int sora_totk_actor_create_poll(uint64_t *actor);
// (s337 review337b F6) Gives the pending request up: released with main+0x2ae4d2c (&h), as the AI node does in its leave; an
// actor it made meanwhile is taken first and asked to delete. 1 = given up, 0 = none pending, -1 = not now. Game thread.
__declspec(dllexport) int sora_totk_actor_create_cancel(void);
// TotK's own "placed actor does not come back" main+0x195321c (actor, 1) (the node OneShotCraftSignboardSetNoRespawn's
// call): the placement's +0x98 bit 0 + Bool64bitKey[Hash] := 1 (when placement flags bit 3). 1 = asked, 0 = no placement
// (spawned actor), -1 = not now, -2 = no such actor, -4 = off. Game thread. Details in sora_item_win.c.
__declspec(dllexport) int sora_totk_actor_no_respawn(uint64_t actor, uint32_t id);
// Sets GameData Bool64bitKey[key] = v through the game's queued setter main+0x2ab6e5c. 1 = asked (key in the table),
// 0 = the key is not in the table (nothing called), -1 = not now, -4 = off. Game thread.
__declspec(dllexport) int sora_totk_gdt_b64_set(uint64_t key, int v);
#endif
