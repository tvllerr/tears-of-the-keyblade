// Sora in TotK (Tears of the Keyblade), s336 tlootprobe: create / delete / take-out exports for the shared-loot probes
// (runtime/sora_item.h has the addresses and how they were found). Nothing here runs unless a driver calls it (s337 tloot: the
// co-op driver's shared loot, key TOTK_SORA_NET_LOOT); TOTK_SORA_ITEM_CALLS=0 is a kill switch for the writers (refused, nothing called).
//
// Safety, as sora_warp_win.c: game thread only (kern_cpu() = that thread's Cpu, else -1), the Cpu saved and put back
// around each call, sp lowered 0x400 below the live one and the arguments in that gap (guest memory = host memory), and
// 0x4000 bytes under the new sp checked to be guest stack first. The created actor's name and InstanceName live in this
// file's static memory: the request may keep the pointer until it is done (main+0x599670 reads *name again after the pack
// load is queued: GUESS, so they are kept until the poll sees 3 / 4).
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "cfg.h"
#include "dispatch.h"
#include "host.h"
#include "layout.h"
#include "sora_host.h"
#include "sora_item.h"

#define SORA_API __declspec(dllexport)

#define IT_ACTOR_MGR 0x395e008ull     // [[main + X]] = ActorMgr (the node's PTR_DAT_700395e008; [main+0x3ad7450] in 1.4.3)
#define IT_CREATE 0x599670ull         // (mgr, char **name, CreateArg *, Handle *, 1, 0, 0, 0, u8 0, u32 *0, u64 *0)
#define IT_HANDLE_RELEASE 0x2ae4d2cull // (Handle *): release + zero
#define IT_HANDLE_TAKE 0x89fe48ull    // (Handle *, 1, 0) -> the created actor (status 3 only; zeroes the handle)
#define IT_DELETE 0x63baa8ull         // (actor, reason)
#define IT_GDM 0x395dff0ull           // [[main + X]] = GameDataMgr (TOTK_HOOKS_MAP s1 "Life, GameData route")
#define IT_B64_SET 0x2ab6e5cull       // (gdm, bool, u64 key)
#define IT_B64_COUNT 0xc58            // gdm + : u32 count, [gdm + 0xc60] = sorted {u64 key, ..., +0xc value} 0x10 each
#define IT_B64_ARRAY 0xc60
#define IT_INST 0x370                 // [actor + X] = the placement object (TE netedmg's te_hid_read)
#define IT_INST_HASH 0x88
#define IT_INST_FLAGS 0x14
#define IT_ID 0x10
#define IT_STATE 0x24

static int ok(uint64_t a, uint64_t n) { return a >= 0x10000 && a < (1ull << 47) && mem_guest_readable(a, n); }
static uint64_t q(uint64_t a) { return ok(a, 8) ? *(volatile const uint64_t *)(uintptr_t)a : 0; }
static uint32_t d32(uint64_t a) { return ok(a, 4) ? *(volatile const uint32_t *)(uintptr_t)a : 0; }

// (s337 tloot) TOTK_SORA_ITEM_CALLS is a kill switch now: unset / non-zero = the writers work (their only caller is the co-op
// driver's shared loot, tools/sora/driver/sora_totk_netloot.h, behind its own key TOTK_SORA_NET_LOOT); "0" = every writer
// refuses (-4) and calls nothing. (s336 tlootprobe: it was opt-in, default 0, for the probe DLL.)
static int g_on = -1;
static int item_on(void) {
    if (g_on < 0) {
        const char *v = cfg_get("TOTK_SORA_ITEM_CALLS");
        g_on = !(v && *v == '0');
        rt_logf("[sora-item] TOTK_SORA_ITEM_CALLS=%d (create / delete / no-respawn / Bool64bitKey set %s)\n", g_on,
                g_on ? "allowed: only the co-op shared loot calls them" : "REFUSED (kill switch 0)");
    }
    return g_on;
}
static int alive(uint64_t actor, uint32_t id) {
    return ok(actor, 0x2c0) && d32(actor + IT_ID) == id && d32(actor + IT_STATE) - 7u >= 5u;
}

SORA_API int sora_totk_actor_hash(uint64_t actor, uint32_t id, uint64_t *hash, uint32_t *flags) {
    if (hash) *hash = 0;
    if (flags) *flags = 0;
    if (rt_game_version != 143 || !alive(actor, id)) return -1;
    uint64_t in = q(actor + IT_INST);
    if (!in || !ok(in + IT_INST_HASH, 8)) return 0;
    if (hash) *hash = q(in + IT_INST_HASH);
    if (flags) *flags = d32(in + IT_INST_FLAGS);
    return 1;
}

#define IT_POOL_BASE 0x3ad6db8ull     // u64 base of the BaseProcUnit pool (sora_world_win.c UNIT_POOL_BASE), 0x60 per unit
#define IT_POOL_COUNT 0x3ad6db0ull    // u32 count
#define IT_UNIT 0x60
#define IT_UNIT_PROC 0x40
#define IT_UNIT_ID 0x48
#define IT_NAME 0x218
#define IT_POS 0x2b4
SORA_API int sora_totk_items(SoraTotkItem *out, int max, const float pos0[3], float radius) {
    float lp[3];
    if (!out || max <= 0 || rt_game_version != 143) return 0;
    if (pos0) memcpy(lp, pos0, 12);
    else if (!sora_totk_link_pos(lp)) return 0;
    uint64_t base = q(MOD_MAIN_BASE + IT_POOL_BASE);
    uint32_t n = d32(MOD_MAIN_BASE + IT_POOL_COUNT);
    if (!base || !n || n > 100000 || !ok(base, (uint64_t)n * IT_UNIT)) return 0;
    float r2 = radius > 0 ? radius * radius : 3.4e38f;
    int got = 0;
    for (uint32_t i = 0; i < n; i++) {
        uint64_t u = base + (uint64_t)i * IT_UNIT;
        uint32_t id = *(volatile const uint32_t *)(uintptr_t)(u + IT_UNIT_ID);
        uint64_t pr = *(volatile const uint64_t *)(uintptr_t)(u + IT_UNIT_PROC);
        if (id == 0xffffffffu || !pr || !alive(pr, id) || d32(pr + IT_STATE) < 4) continue;
        const float *p = (const float *)(uintptr_t)(pr + IT_POS);
        float dx = p[0] - lp[0], dy = p[1] - lp[1], dz = p[2] - lp[2], dd = dx * dx + dy * dy + dz * dz;
        if (!(dd <= r2)) continue;
        int at = got;
        while (at > 0 && out[at - 1].dist * out[at - 1].dist > dd) at--;
        if (at >= max) continue;
        uint64_t nm = q(pr + IT_NAME);
        if (!ok(nm, 8)) continue;
        char c0 = *(volatile const char *)(uintptr_t)nm;
        if (c0 != 'I' && c0 != 'W' && c0 != 'P') continue;   // (review337b F4: Item_ / Weapon_ / PutRupee only; quick first test)
        char b[48];
        int k = 0;
        for (; k < 47 && ok(nm + k, 1); k++) {
            char ch = *(volatile const char *)(uintptr_t)(nm + k);
            if (ch < 32 || ch > 126) break;
            b[k] = ch;
        }
        b[k] = 0;
        if (!sora_item_loot_name(b)) continue;
        int last = got < max ? got : max - 1;
        memmove(&out[at + 1], &out[at], (size_t)(last - at) * sizeof *out);
        if (got < max) got++;
        SoraTotkItem *e = &out[at];
        memset(e, 0, sizeof *e);
        e->actor = pr, e->id = id, e->state = (int32_t)d32(pr + IT_STATE);
        memcpy(e->pos, p, 12);
        e->dist = sqrtf(dd);
        uint64_t in = q(pr + IT_INST);
        if (in && ok(in + IT_INST_HASH, 8)) e->hash = q(in + IT_INST_HASH), e->inst_flags = d32(in + IT_INST_FLAGS);
        memcpy(e->name, b, sizeof b);
    }
    return got;
}

// ---- one guest call on the game thread (the Cpu saved / restored; 0x4000 bytes of stack checked); s = the new sp, the
// caller's data goes at s + 0x100 .. s + 0x3ff
static uint8_t g_save[sizeof(Cpu)];
static unsigned g_nostack;
static uint64_t call_sp(Cpu *c) {
    uint64_t s = (c->sp - 0x400) & ~15ull;
    if (!ok(s - 0x4000, 0x4000) || !ok(s, 0x400)) {
        if (!g_nostack++) rt_logf("[sora-item] refused: less than 0x4000 bytes of guest stack under sp %llx\n", (unsigned long long)c->sp);
        return 0;
    }
    g_nostack = 0;
    return s;
}

SORA_API int sora_totk_actor_delete(uint64_t actor, uint32_t id, int reason) {
    if (rt_game_version != 143 || reason < 0 || reason > 8) return -3;
    if (!item_on()) return -4;
    Cpu *c = kern_cpu();
    if (!c || !rt_dispatch_lookup(MOD_MAIN_BASE + IT_DELETE)) return -1;
    if (!alive(actor, id)) return -2;
    uint64_t s = call_sp(c);
    if (!s) return -1;
    memcpy(g_save, c, sizeof(Cpu));
    c->sp = s;
    rt_call(c, MOD_MAIN_BASE + IT_DELETE, 2, actor, (uint64_t)(uint32_t)reason);
    memcpy(c, g_save, sizeof(Cpu));
    rt_logf("[sora-item] delete actor %llx id %u reason %d: asked (main+0x63baa8); state now %u\n", (unsigned long long)actor, id,
            reason, d32(actor + IT_STATE));
    return 1;
}

// the pending create: the handle, name and InstanceName stay here until the poll sees 3 / 4 (one request at a time)
static uint64_t g_handle;
static char g_name[64];
static const char g_inst[8] = "";
// (s336 lp3) the CreateArg + the name pointer stay in static memory until the poll: lp3 had them on the guest stack and the
// take (main+0x89fe48 -> main+0x50d6bc -> main+0xa6d7f0) read its info from that stack area long after the create
// returned (x1 = old stack + 0x1c) and crashed on a -1 pointer.
static _Alignas(16) uint8_t g_arg[SORA_ITEM_ARG_SIZE + 8];
static uint64_t g_namep;
static int g_pending;

SORA_API int sora_totk_actor_create(const char *name, const float pos[3], float yaw) {
    if (rt_game_version != 143 || !name || !*name || strlen(name) >= sizeof g_name || !pos || !isfinite(pos[0]) || !isfinite(pos[1]) ||
        !isfinite(pos[2]) || !isfinite(yaw))
        return -3;
    for (const char *p = name; *p; p++)
        if (*p <= ' ' || *p > '~' || *p == '/' || *p == '\\' || *p == '.') return -3;   // (an actor name, no path)
    if (!item_on()) return -4;
    Cpu *c = kern_cpu();
    uint64_t mgr = q(q(MOD_MAIN_BASE + IT_ACTOR_MGR));
    if (!c || g_pending || !mgr || !rt_dispatch_lookup(MOD_MAIN_BASE + IT_CREATE)) return -1;
    uint64_t s = call_sp(c);
    if (!s) return -1;
    strcpy(g_name, name);
    g_handle = 0;
    memcpy(g_save, c, sizeof(Cpu));
    sora_item_arg_fill(g_arg, pos, cosf(yaw), sinf(yaw), (uint64_t)(uintptr_t)g_inst);
    g_namep = (uint64_t)(uintptr_t)g_name;
    uint64_t *st = (uint64_t *)(uintptr_t)s;            // stack arguments 9..11: u8 0, NULL, NULL
    st[0] = st[1] = st[2] = 0;
    c->sp = s;
    uint64_t r = rt_call(c, MOD_MAIN_BASE + IT_CREATE, 8, mgr, (uint64_t)(uintptr_t)&g_namep, (uint64_t)(uintptr_t)g_arg,
                         (uint64_t)(uintptr_t)&g_handle, 1, 0, 0, 0);
    memcpy(c, g_save, sizeof(Cpu));
    uint32_t hs = g_handle && ok(g_handle, 4) ? d32(g_handle) & 0xffff : 0;
    rt_logf("[sora-item] create %s at %.2f %.2f %.2f yaw %.2f: main+0x599670 returned %llx, handle %llx status %u\n", g_name, pos[0], pos[1],
            pos[2], yaw, (unsigned long long)r, (unsigned long long)g_handle, hs);
    if (!g_handle) return 0;
    g_pending = 1;
    return 1;
}

SORA_API int sora_totk_actor_create_poll(uint64_t *actor) {
    if (actor) *actor = 0;
    if (!g_pending) return 0;
    uint32_t hs = g_handle && ok(g_handle, 4) ? d32(g_handle) & 0xffff : 0;
    if (hs != 3 && hs != 4 && hs != 0) return 1;
    Cpu *c = kern_cpu();
    if (!c) return 1;   // (taken / released on the game thread only)
    uint64_t s = call_sp(c);
    if (!s) return 1;
    uint64_t a = 0;
    memcpy(g_save, c, sizeof(Cpu));
    c->sp = s;
    // created: TAKE the actor out of the request (main+0x89fe48 (&h, 1) -> main+0x50d6bc; it zeroes h), as the node's
    // update does through main+0x1877160 before it links the actor. s336 lp2: a request released at 3 without this
    // never brought its actor into the world. Failed / gone: release (main+0x2ae4d2c), as the node does.
    // (s336 lp4) x2 MUST be 0: main+0x89fe48 hands it on untouched to main+0x50d6bc -> main+0x9d5414 (actor, 1, x2), and the
    // node's main+0x1877160 sets x2 = 0 (mov x2, xzr); a 2-argument call left the Cpu's stale x2 there and crashed (lp3, lp4).
    if (hs == 3) a = rt_call(c, MOD_MAIN_BASE + IT_HANDLE_TAKE, 3, (uint64_t)(uintptr_t)&g_handle, 1, 0);
    if (g_handle) rt_call(c, MOD_MAIN_BASE + IT_HANDLE_RELEASE, 1, (uint64_t)(uintptr_t)&g_handle);
    memcpy(c, g_save, sizeof(Cpu));
    g_pending = 0;
    if (actor) *actor = a;
    rt_logf("[sora-item] create %s: handle status %u (%s), actor %llx (id %u state %u)\n", g_name, hs,
            hs == 3 ? "created, taken" : hs == 4 ? "FAILED, released" : "gone", (unsigned long long)a, a ? d32(a + IT_ID) : 0,
            a ? d32(a + IT_STATE) : 0);
    return hs ? (int)hs : 4;
}

// (review337b F6) the pending request given up: an actor made meanwhile is taken (as the poll does) and asked to delete; the
// handle is released (main+0x2ae4d2c, the node's leave). 1 = given up, 0 = none pending, -1 = not now.
SORA_API int sora_totk_actor_create_cancel(void) {
    if (!g_pending) return 0;
    Cpu *c = kern_cpu();
    if (!c) return -1;
    uint64_t s = call_sp(c);
    if (!s) return -1;
    uint32_t hs = g_handle && ok(g_handle, 4) ? d32(g_handle) & 0xffff : 0;
    uint64_t a = 0;
    memcpy(g_save, c, sizeof(Cpu));
    c->sp = s;
    if (hs == 3) a = rt_call(c, MOD_MAIN_BASE + IT_HANDLE_TAKE, 3, (uint64_t)(uintptr_t)&g_handle, 1, 0);
    if (g_handle) rt_call(c, MOD_MAIN_BASE + IT_HANDLE_RELEASE, 1, (uint64_t)(uintptr_t)&g_handle);
    memcpy(c, g_save, sizeof(Cpu));
    g_pending = 0;
    int del = 0;
    if (a) {
        uint32_t id = d32(a + IT_ID);
        del = sora_totk_actor_delete(a, id, 0);
    }
    rt_logf("[sora-item] create %s: given up (handle status %u)%s%s\n", g_name, hs, a ? ", its actor taken and asked to delete: " : "",
            a ? (del == 1 ? "asked" : "refused") : "");
    return 1;
}

// TotK's own "this placed actor does not come back" (main+0x195321c (actor, save 1); the AI node
// OneShotCraftSignboardSetNoRespawn's calc main+0x2514e2c makes exactly this call): sets the placement's +0x98 bit 0, and
// with save: placement flags bit 5 + [inst+8] != 0 -> a GameData record (struct 0xce0c4dfe, main+0x923d20); flags bit 3 +
// Hash != 0 -> Bool64bitKey[Hash] := 1 (main+0x2ab6dcc, the twin of main+0x2ab6e5c); both skipped while GameData Bool
// 0x2e23f646 is true (GUESS: a "do not save" state). VERIFIED static. 1 = asked, 0 = no placement (spawned actor),
// -1 = not now, -2 = no such actor, -4 = off. Game thread.
#define IT_NO_RESPAWN 0x195321cull
SORA_API int sora_totk_actor_no_respawn(uint64_t actor, uint32_t id) {
    if (rt_game_version != 143) return -3;
    if (!item_on()) return -4;
    Cpu *c = kern_cpu();
    if (!c || !rt_dispatch_lookup(MOD_MAIN_BASE + IT_NO_RESPAWN)) return -1;
    if (!alive(actor, id)) return -2;
    uint64_t in = q(actor + IT_INST);
    if (!in || !ok(in, 0xa0)) return 0;
    uint64_t s = call_sp(c);
    if (!s) return -1;
    uint32_t f0 = d32(in + 0x98);
    memcpy(g_save, c, sizeof(Cpu));
    c->sp = s;
    rt_call(c, MOD_MAIN_BASE + IT_NO_RESPAWN, 2, actor, 1);
    memcpy(c, g_save, sizeof(Cpu));
    rt_logf("[sora-item] no-respawn actor %llx id %u (main+0x195321c): placement flags %08x, +0x98 %08x -> %08x, Hash %016llx\n",
            (unsigned long long)actor, id, d32(in + IT_INST_FLAGS), f0, d32(in + 0x98), (unsigned long long)q(in + IT_INST_HASH));
    return 1;
}

SORA_API int sora_totk_gdt_b64_set(uint64_t key, int v) {
    if (rt_game_version != 143 || !key) return -3;
    if (!item_on()) return -4;
    Cpu *c = kern_cpu();
    uint64_t g = q(q(MOD_MAIN_BASE + IT_GDM));
    if (!c || !g || !rt_dispatch_lookup(MOD_MAIN_BASE + IT_B64_SET)) return -1;
    // the key must be in the sorted table (the setter does nothing otherwise): the same binary search, read only
    uint32_t n = d32(g + IT_B64_COUNT);
    uint64_t arr = q(g + IT_B64_ARRAY);
    if (!n || !arr || !ok(arr, (uint64_t)n * 0x10)) return -1;
    uint32_t lo = 0, hi = n - 1, at = UINT32_MAX;
    while (lo <= hi) {
        uint32_t mid = lo + (hi - lo) / 2;
        uint64_t k = q(arr + (uint64_t)mid * 0x10);
        if (k == key) { at = mid; break; }
        if (k < key) lo = mid + 1;
        else if (!mid) break;
        else hi = mid - 1;
    }
    if (at == UINT32_MAX) return 0;
    uint64_t s = call_sp(c);
    if (!s) return -1;
    uint8_t before = *(volatile const uint8_t *)(uintptr_t)(arr + (uint64_t)at * 0x10 + 0xc);
    memcpy(g_save, c, sizeof(Cpu));
    c->sp = s;
    rt_call(c, MOD_MAIN_BASE + IT_B64_SET, 3, g, (uint64_t)(v ? 1 : 0), key);
    memcpy(c, g_save, sizeof(Cpu));
    rt_logf("[sora-item] Bool64bitKey %016llx := %d (main+0x2ab6e5c, queued; index %u, value before %u)\n", (unsigned long long)key, v ? 1 : 0,
            at, before);
    return 1;
}
