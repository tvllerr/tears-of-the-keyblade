// Sora in TotK (s322 updraft2): the exe bridge to TotK's chemical system for Sora's KH2 glide (the driver's
// tools/sora/driver/sora_totk_updraft.h). Legend of Kairi lifts the glide over BURNING campfires / cooking pots (sw-a41
// runtime/sora.c fireup_at + linkpos_fire_burning: BotW's chemical state 2) and in the map's updraft columns; Tears needs
// TotK's own burning state and TotK's own wind at Link (columns TotK has switched off, Tulin's gust) for the same rules.
// The driver looks every call up by name (GetProcAddress): an older exe = the round-1 rules (logged once by the driver).
//
// TotK 1.4.3 facts (main+X = 0x7000000000 + X; VERIFIED static s322 updraft2, the flat image of the s318 Ghidra folder):
//   - An actor's chemical component = [[actor+0x228]+0x180] (main+0xb2b7ec; the AI query nodes below fetch it so).
//   - AI node QueryChecmicalGetState (name main+0x2ca4cab, vtable main+0x3857f60, calc main+0x260e7e8; FireWood.root.ainb
//     reads IsBurning / IsBurnt / IsFrozen / IsExplode from it) calls four checks with (chem, -1 = any of its elements):
//     main+0x1b3035c state == 2, main+0x1b31634 == 3, main+0x1b31760 == 4, main+0x1b3188c == 1. Each walks the element
//     list at chem+0x40 (count +0x50, link offset +0x54), takes the state from main+0x3267d4(element+0x50) or, when that
//     returns 0xff, element+0x7d. State 2 = burning: BotW's (LoK linkpos_fire_burning reads chemical state 2); which of
//     the four outputs is which name = GUESS (state 2 first, IsBurning first: the same order).
//   - AI node QueryChemicalGetContactWindVelocity (name main+0x2cef103, vtable main+0x3858928 - 0x88, calc main+0x2610110):
//     main+0x25f864(chem, float out[3]) = the wind the actor's chemical elements touch now (per element three vec3s of its
//     current state buffer, element+0xc0 + 0xc8 * [element+0x251], at +0x1c / +0x28 / +0x7c, joined per axis: same sign =
//     the larger, opposite signs = the sum; an owner hook vt+0x28 may change it). Units (m/s) and which wind sources reach
//     it (ExecuteChemicalActivateWindBox columns, fire WarmAir, ExecuteTulinSageSkillWind) = GUESS until measured live.
// Game thread only (guest calls on kern_cpu(), the Cpu saved and restored, sp lowered as sora_totk_link_vel does);
// -1 = not callable here (no cpu / no chemical component / not 1.4.3). Never called = nothing changes.
#include <stdint.h>
#include <string.h>
#include <windows.h>

#include "dispatch.h"
#include "host.h"
#include "layout.h"

#define SORA_API __declspec(dllexport)

#define CH_COMP_CHEM 0x180              // [actor+0x228]+0x180 = the chemical component (main+0xb2b7ec)
#define CH_WIND_FN 0x25f864ull          // main+: contact wind (chem, float out[3])
static const uint64_t CH_STATE_FN[5] = {0, 0x1b3035cull, 0x1b31634ull, 0x1b31760ull, 0x1b3188cull};  // which 1..4: state 2 / 3 / 4 / 1
#define CH_POOL_BASE 0x3ad6db8ull       // u64: the BaseProcUnit pool (sora_world_win.c UNIT_POOL_BASE)
#define CH_POOL_COUNT 0x3ad6db0ull      // u32: its unit count
enum { CH_UNIT = 0x60, CH_PROC = 0x40, CH_UID = 0x48, CH_ID = 0x10, CH_STATE = 0x24, CH_NAME = 0x218, CH_COMPS = 0x228 };

static int ok(uint64_t a, uint64_t n) { return a >= 0x10000 && a < (1ull << 47) && mem_guest_readable(a, n); }
static uint64_t q(uint64_t a) { return ok(a, 8) ? *(volatile const uint64_t *)(uintptr_t)a : 0; }
static uint32_t d(uint64_t a) { return ok(a, 4) ? *(volatile const uint32_t *)(uintptr_t)a : 0; }

// (actor, id) still a live actor (not going away: state 7..11), as sora_menu_win.c actor_alive
static int alive(uint64_t actor, uint32_t id) {
    if (!ok(actor, 0x2c0) || d(actor + CH_ID) != id) return 0;
    return d(actor + CH_STATE) - 7u >= 5u;
}
static uint64_t chem_of(uint64_t actor) {
    uint64_t c = q(q(actor + CH_COMPS) + CH_COMP_CHEM);
    return ok(c, 0x58) ? c : 0;
}

static uint8_t g_ch_cpu_save[sizeof(Cpu)];
// one guest call fn(a0, a1, a2) on the game thread's Cpu (saved + restored); 1 = called, *r = x0
static int ch_call3(uint64_t fn, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t *r) {
    Cpu *c = kern_cpu();
    if (!c || !rt_dispatch_lookup(fn)) return 0;
    memcpy(g_ch_cpu_save, c, sizeof(Cpu));
    c->sp = ((c->sp - 0x400) & ~15ull) - 0x100;
    uint64_t x = rt_call(c, fn, 3, a0, a1, a2);
    memcpy(c, g_ch_cpu_save, sizeof(Cpu));
    if (r) *r = x;
    return 1;
}
// one guest call fn(a0, a1) on the game thread's Cpu (saved + restored); 1 = called, *r = x0
static int ch_call(uint64_t fn, uint64_t a0, uint64_t a1, uint64_t *r) {
    Cpu *c = kern_cpu();
    if (!c || !rt_dispatch_lookup(fn)) return 0;
    memcpy(g_ch_cpu_save, c, sizeof(Cpu));
    c->sp = ((c->sp - 0x400) & ~15ull) - 0x100;
    uint64_t x = rt_call(c, fn, 2, a0, a1);
    memcpy(c, g_ch_cpu_save, sizeof(Cpu));
    if (r) *r = x;
    return 1;
}

// TotK's own chemical state check of <actor> (any of its elements): which 1 = state 2 (burning), 2 = state 3, 3 = state 4,
// 4 = state 1 (names GUESS, see above). 1 / 0, -1 = not callable (no chemical component, not the game thread, ...).
SORA_API int sora_totk_chem_state(uint64_t actor, uint32_t id, int which) {
    if (rt_game_version != 143 || which < 1 || which > 4 || !alive(actor, id)) return -1;
    uint64_t chem = chem_of(actor), r = 0;
    if (!chem || !ch_call(MOD_MAIN_BASE + CH_STATE_FN[which], chem, (uint64_t)(int64_t)-1, &r)) return -1;
    return (r & 1) ? 1 : 0;
}

// The wind TotK's chemical system has <actor>'s elements touching now (main+0x25f864, the AI query
// QueryChemicalGetContactWindVelocity's value). actor 0 = Link. 1 = out written, else -1 (out = 0).
SORA_API int sora_totk_chem_wind(uint64_t actor, uint32_t id, float out[3]) {
    if (!out) return -1;
    out[0] = out[1] = out[2] = 0;
    if (rt_game_version != 143) return -1;
    if (!actor) {
        extern int sora_totk_player(uint64_t *state, uint64_t *actor);
        if (!sora_totk_player(NULL, &actor) || !actor) return -1;
        id = d(actor + CH_ID);
    }
    if (!alive(actor, id)) return -1;
    uint64_t chem = chem_of(actor);
    Cpu *c = kern_cpu();
    if (!chem || !c) return -1;
    // the out vector on the guest stack, below the lowered sp of the call (as sora_totk_raycast's query)
    uint64_t buf = ((c->sp - 0x400) & ~15ull) - 0x80;
    if (!ok(buf, 16)) return -1;
    memset((void *)(uintptr_t)buf, 0, 16);
    if (!ch_call(MOD_MAIN_BASE + CH_WIND_FN, chem, buf, NULL)) return -1;
    float v[3];
    memcpy(v, (const void *)(uintptr_t)buf, 12);
    for (int i = 0; i < 3; i++)
        if (!(v[i] == v[i]) || v[i] > 1e4f || v[i] < -1e4f) return -1;
    memcpy(out, v, 12);
    return 1;
}

// (s337 tfire, fixed s339 tfirere) TotK's own "ignite" request on <actor> (Legend of Kairi linkpos.c linkpos_fire_ignite:
// Sora's Fire sets a campfire / pot / torch burning). VERIFIED static (s339 tfirere, Ghidra on the s318 project + capstone):
// the AI node OneShotChemicalRequestIgnite = vtable main+0x37daf00 (name slot +0x48 = main+0x250cb48 -> the string at
// main+0x2bed8ea); its run slot +0xd0 = main+0x250cab0 does chem = main+0xb2b7ec(actor) (= chem_of) and
// main+0x1b34a44(chem, 2, -1). That walks the element list (head chem+0x40, next pointer at node+8, link offset s32 chem+0x54;
// -1 = every element) and calls main+0x18dcf64(body+0x50, 2), body = [element+0x10]: when u16 [+0x40] bit 0 (GUESS: "can
// burn") is set it stores byte [+0x36] = 2 (a requested state; 0xff = none, read at main+0x18dd3ec; state 2 = burning, the
// value QueryChemicalIsBurning main+0x26236c compares at body+0x7d) and u32 [+0x44] |= 2. The game's own uses of the same
// call: the arrow that passes through fire ("ShootableArrow_IsAdditionalArrowBurn", main+0x1d1ed1c), message 0x69060000
// (main+0x242ed70), and more (main+0x324fe8, 0x1d9ab40, 0x1c97a90, 0x22f45dc). s337 called main+0x1b35038 instead: that is
// the run slot of the NEXT-LOWER vtable main+0x37dadd8 = OneShotChemicalRequestDry (string main+0x2bfe26b), which is why
// 81+ s337 / s339 requests never burned anything. Before the call (read only, as LoK skips a material without its burnable
// bit): the elements are walked here and counted by that bit 0; none = nothing to do. (s339 tfire3c, review339f L1) Only an
// actor that runs: BaseProc state +0x24 == 4 and no delete (bit 17) / sleep (bit 21) request in its request word +0x28 (S324
// WAKE table: 0x20000 delete request, 0x200000 sleep request, static RE; VERIFIED live that a paused state-6 torch never consumed
// the request, s339 tfirere): a paused / asleep / half-built one's chemical is not updated, so the request would linger and
// could light it much later.
// Returns LoK's codes: 1 = TotK's burning query read true right after the call (NOT proof: s339 tfire3 r2 had 1 on a
// FireWoodDie that never burned; the caller's read-back decides), 2 = asked (the request is set; TotK acts on it at its next
// chemical update), 0 = nothing to do (burning already / no element can burn), -1 = not callable (not 1.4.3, gone, not
// running, a delete / sleep request pending, no chemical component, the guest call not dispatchable). No thread check here:
// the callers (the driver's update) run on the game thread.
#define CH_IGNITE_FN 0x1b34a44ull       // main+: (chem, u8 state, int idx) the request; 2 = burning, -1 = every element
#define CH_IGNITE_STATE 2
#define CH_ELEM_MAX 64                  // (a walk cap: a chemical has a handful of elements)
#define CH_REQ 0x28                     // u32 BaseProc request word (bits 0..10 pause reasons, see S324_HELPER_WAKE.md)
#define CH_REQ_NOIGN ((1u << 17) | (1u << 21))   // (review339f L1) delete / sleep requested: no ignite
SORA_API int sora_totk_ignite(uint64_t actor, uint32_t id) {
    if (rt_game_version != 143 || !alive(actor, id)) return -1;
    if (d(actor + CH_STATE) != 4 || (d(actor + CH_REQ) & CH_REQ_NOIGN)) return -1;   // (s339 tfire3c: running only)
    uint64_t chem = chem_of(actor), r = 0;
    if (!chem) return -1;
    uint64_t head = chem + 0x40, p = q(chem + 0x48);
    int64_t off = (int32_t)d(chem + 0x54);
    int can = 0, n = 0;
    while (p && p != head && n < CH_ELEM_MAX) {
        uint64_t el = p - (uint64_t)off, body = q(el + 0x10);
        if (ok(body + 0x90, 2) && (*(volatile const uint16_t *)(uintptr_t)(body + 0x90) & 1)) can++;
        p = q(p + 8), n++;
    }
    if (p != head) return -1;   // (a list that did not close: not walked by the game either way; refused)
    if (!can) return 0;
    if (!ch_call(MOD_MAIN_BASE + CH_STATE_FN[1], chem, (uint64_t)(int64_t)-1, &r)) return -1;
    if (r & 1) return 0;        // (burning already)
    // (exactly the AI node's call; s337's extra main+0xb2b804(chem, 10, -1) is gone: the node does not make it)
    if (!ch_call3(MOD_MAIN_BASE + CH_IGNITE_FN, chem, CH_IGNITE_STATE, 0xffffffffull, NULL)) return -1;
    if (!ch_call(MOD_MAIN_BASE + CH_STATE_FN[1], chem, (uint64_t)(int64_t)-1, &r)) return 2;
    return (r & 1) ? 1 : 2;
}

// Every live actor whose name CONTAINS <sub> (LoK fireup_at: strstr(name, "FireWood") / "CookSet"), pool order, up to max:
// the count written to actors / ids (names into names[i][48] when names != NULL). Reads only the pool's own units.
SORA_API int sora_totk_find_actors(const char *sub, uint64_t *actors, uint32_t *ids, char (*names)[48], int max) {
    if (!sub || !*sub || max <= 0 || rt_game_version != 143) return 0;
    uint64_t base = q(MOD_MAIN_BASE + CH_POOL_BASE);
    uint32_t n = d(MOD_MAIN_BASE + CH_POOL_COUNT);
    if (!base || !n || n > 100000 || !ok(base, (uint64_t)n * CH_UNIT)) return 0;
    size_t sl = strlen(sub);
    int k = 0;
    for (uint32_t i = 0; i < n && k < max; i++) {
        uint64_t u = base + (uint64_t)i * CH_UNIT;
        int32_t uid = *(volatile const int32_t *)(uintptr_t)(u + CH_UID);
        uint64_t a = *(volatile const uint64_t *)(uintptr_t)(u + CH_PROC);
        if (uid == -1 || !a || !alive(a, (uint32_t)uid)) continue;
        uint64_t s = q(a + CH_NAME);
        char nm[48];
        size_t L = 0;
        if (!ok(s, sizeof nm)) continue;   // (one range check; actor names live in the game's own string data)
        while (L < sizeof nm - 1 && ((volatile const char *)(uintptr_t)s)[L]) nm[L] = ((volatile const char *)(uintptr_t)s)[L], L++;
        nm[L] = 0;
        if (L < sl || !strstr(nm, sub)) continue;
        if (actors) actors[k] = a;
        if (ids) ids[k] = (uint32_t)uid;
        if (names) memcpy(names[k], nm, sizeof nm);
        k++;
    }
    return k;
}
