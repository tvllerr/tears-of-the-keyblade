// Sora in TotK (s320 abilcmd): Link's TotK abilities for the driver's KH2 command menu (runtime/sora_ability.h has the
// layout and where each offset comes from). TotK 1.4.3 only. Every guest pointer is checked with mem_guest_readable
// before it is read or written (the runtime/sora_world_win.c rule: no VirtualQuery, no blind scan).
#include <stdint.h>
#include <string.h>

#include "host.h"
#include "layout.h"
#include "sora_ability.h"

int sora_totk_player(uint64_t *state, uint64_t *actor);   // (runtime/sora_host_win.c: the last player update's actor)

#define GDM_PTR 0x395dff0ull   // [[main + X]] = GameDataMgr (main+0x1c94780 / main+0xb6bcfc pass it to main+0x4561c)
enum { ACT_COMPS = 0x228, COMP_AS = 0x158, AS_SLOTS = 0x1f0, AS_VERB = 0x28, AS_VERB2 = 0x4c, COMP_SP = 0x478,
       SP_OBJS = 0x20, SP_REQ = 0x68, SP_CUR = 0x6c, SPO_USE = 0xc };
enum { GD_COUNT = 0x10, GD_ENTRIES = 0x18, GD_MAP = 0x20, GD_MAP_N = 0x2c, GD_STRIDE = 0x18, GD_VALUE = 0x16 };

// the abilities' item flags (murmur3 of "IsGet.Obj_<item>", all Bool in GameDataList, default false)
static const uint32_t ISGET[SORA_AB_TYPES] = {
    0, 0x8816dc32u /* UltraHand */, 0xa2e3b2aau /* OneTouchBond */, 0xfcd13c80u /* Tooreroof */,
    0x21eededeu /* ReverseRecorder */, 0x51330f2bu /* AutoBuilder */, 0xb8a1847fu /* Camera */, 0, 0};
#define FORCE_OFF_HASH 0x7152c6f4u   // PlayerStatus.IsForceDisableUseSpecialPower

static int ok(uint64_t a, uint64_t n) { return a >= 0x10000 && a < (1ull << 47) && mem_guest_readable(a, n); }
static uint64_t q(uint64_t a) { return ok(a, 8) ? *(volatile const uint64_t *)(uintptr_t)a : 0; }
static uint32_t d(uint64_t a) { return ok(a, 4) ? *(volatile const uint32_t *)(uintptr_t)a : 0; }
static int in_main(uint64_t v) { return v >= MOD_MAIN_BASE && v < MOD_MAIN_BASE + MOD_MAIN_SIZE; }

SORA_ABIL_API int sora_totk_gdt_bool(uint32_t hash, int *v) {
    if (rt_game_version != 143 || !hash) return 0;
    uint64_t g = q(q(MOD_MAIN_BASE + GDM_PTR));
    if (!g || !ok(g, 0x30)) return 0;
    uint64_t map = q(g + GD_MAP), ent = q(g + GD_ENTRIES);
    uint32_t n = d(g + GD_MAP_N), cnt = d(g + GD_COUNT);
    if (!map || !ent || !n || n > (1u << 24) || !cnt) return 0;
    uint32_t start = hash % n, i = start;
    for (int k = 0; k < 4096; k++) {   // (main+0x4561c: linear probe, a 0 key ends it, wraps at n)
        uint64_t s = map + 8ull * i;
        if (!ok(s, 8)) return 0;
        uint32_t key = *(volatile const uint32_t *)(uintptr_t)s;
        if (key == hash) {
            uint32_t idx = *(volatile const uint32_t *)(uintptr_t)(s + 4);
            if (idx >= cnt) idx = 0;
            uint64_t e = ent + (uint64_t)idx * GD_STRIDE + GD_VALUE;
            if (!ok(e, 1)) return 0;
            if (v) *v = *(volatile const uint8_t *)(uintptr_t)e != 0;
            return 1;
        }
        if (!key) return 0;
        i = i + 1 < n ? i + 1 : 0;
        if (i == start) return 0;
    }
    return 0;
}

// (s320 kbmile) the same lookup for one typed table of GameDataMgr's static part: at base T, count T+0, entries T+8,
// the key/index map T+0x10 of size T+0x1c. VERIFIED Ghidra 1.4.3 (the typed getters, found by their callers' hash
// immediates per GameDataList type): Bool main+0x4561c T 0x10, entries 0x18 B, value byte +0x16 (= sora_totk_gdt_bool);
// Int main+0x61fdd0 T 0xd0, entries 0x28 B, value u32 +0x1c; Enum main+0x3cf578 T 0x250, entries 0x38 B, value u32
// +0x1c. Their second (dynamic) table (Bool +0x70.., Int +0x128.., Enum +0x2b0..) goes through a virtual call: not read.
typedef struct { uint32_t base, stride, value, size; } GdTab;
static const GdTab GD_TABS[] = {{0x10, 0x18, 0x16, 1}, {0xd0, 0x28, 0x1c, 4}, {0x250, 0x38, 0x1c, 4}};

SORA_ABIL_API int sora_totk_gdt_u32(int type, uint32_t hash, uint32_t *v) {
    if (rt_game_version != 143 || !hash || type < SORA_GDT_BOOL || type > SORA_GDT_ENUM) return 0;
    const GdTab *t = &GD_TABS[type];
    uint64_t g = q(q(MOD_MAIN_BASE + GDM_PTR));
    if (!g || !ok(g, t->base + 0x20)) return 0;
    uint64_t map = q(g + t->base + 0x10), ent = q(g + t->base + 8);
    uint32_t n = d(g + t->base + 0x1c), cnt = d(g + t->base);
    if (!map || !ent || !n || n > (1u << 24) || !cnt) return 0;
    uint32_t start = hash % n, i = start;
    for (int k = 0; k < 4096; k++) {   // (the getters: linear probe, a 0 key ends it, wraps at n)
        uint64_t s = map + 8ull * i;
        if (!ok(s, 8)) return 0;
        uint32_t key = *(volatile const uint32_t *)(uintptr_t)s;
        if (key == hash) {
            uint32_t idx = *(volatile const uint32_t *)(uintptr_t)(s + 4);
            if (idx >= cnt) idx = 0;
            uint64_t e = ent + (uint64_t)idx * t->stride + t->value;
            if (!ok(e, t->size)) return 0;
            if (v) *v = t->size == 1 ? *(volatile const uint8_t *)(uintptr_t)e : *(volatile const uint32_t *)(uintptr_t)e;
            return 1;
        }
        if (!key) return 0;
        i = i + 1 < n ? i + 1 : 0;
        if (i == start) return 0;
    }
    return 0;
}

// (s320 chestabil) GameDataMgr's Bool64bitKey array, as the getter main+0x2ab6d34 (QueryGetGameDataBool64bitKey's calc
// main+0x26535a4 calls it with this same GameDataMgr; read in the lifted C, generated/v143 main_0348.c f_7002ab6d34):
// count u32 at +0xc58, entries at [+0xc60], 0x10 bytes each sorted by their u64 key at +0, the value byte at +0xc.
// A binary search (lo 0, hi count - 1, mid = (lo + hi) / 2, unsigned compare); not found = 0 (the getter returns 0 too).
enum { GD_B64_COUNT = 0xc58, GD_B64_ARRAY = 0xc60, GD_B64_STRIDE = 0x10, GD_B64_VALUE = 0xc };
SORA_ABIL_API int sora_totk_gdt_b64(uint64_t key, int *v) {
    if (rt_game_version != 143 || !key) return 0;
    uint64_t g = q(q(MOD_MAIN_BASE + GDM_PTR));
    if (!g || !ok(g + GD_B64_COUNT, 0x10)) return 0;
    uint32_t n = d(g + GD_B64_COUNT);
    uint64_t arr = q(g + GD_B64_ARRAY);
    if (!n || n > (1u << 24) || !arr) return 0;
    int64_t lo = 0, hi = (int64_t)n - 1;
    for (int k = 0; k < 40 && lo <= hi; k++) {
        int64_t mid = (lo + hi) / 2;
        uint64_t e = arr + (uint64_t)mid * GD_B64_STRIDE;
        if (!ok(e, GD_B64_STRIDE)) return 0;
        uint64_t got = *(volatile const uint64_t *)(uintptr_t)e;
        if (got == key) {
            if (v) *v = *(volatile const uint8_t *)(uintptr_t)(e + GD_B64_VALUE) != 0;
            return 1;
        }
        if (got < key) lo = mid + 1;
        else hi = mid - 1;
    }
    return 0;
}

// the SpecialPower component of the last player update's actor (0 = none)
static uint64_t sp_comp(void) {
    uint64_t actor = 0;
    if (rt_game_version != 143 || !sora_totk_player(NULL, &actor) || !actor) return 0;
    uint64_t sp = q(q(actor + ACT_COMPS) + COMP_SP);
    return sp && !(sp & 7) && ok(sp, SP_CUR + 4) && in_main(q(sp)) ? sp : 0;   // (a game object: its vtable in main)
}

SORA_ABIL_API int sora_totk_ability(SoraTotkAbility *out) {
    if (!out) return 0;
    uint32_t size = out->size;
    SoraTotkAbility a;
    memset(&a, 0, sizeof a);
    a.current = a.requested = a.force_off = -1;
    for (int i = 0; i < 5; i++) a.verb[i] = -1;
    for (int t = 1; t < SORA_AB_TYPES; t++) {
        int v = 0;
        if (ISGET[t] && sora_totk_gdt_bool(ISGET[t], &v)) a.known |= 1u << t, a.unlocked |= v ? 1u << t : 0;
    }
    int fo = 0;
    if (sora_totk_gdt_bool(FORCE_OFF_HASH, &fo)) a.force_off = fo;
    uint64_t sp = sp_comp();
    if (sp) {
        a.current = (int32_t)d(sp + SP_CUR), a.requested = (int32_t)d(sp + SP_REQ);
        for (int t = 1; t < SORA_AB_TYPES; t++) {
            uint64_t o = q(sp + SP_OBJS + 8ull * t);
            if (o && ok(o + SPO_USE, 4) && d(o + SPO_USE) == 1) a.in_use |= 1u << t;
        }
        uint64_t actor = 0;
        sora_totk_player(NULL, &actor);
        uint64_t as = q(q(actor + ACT_COMPS) + COMP_AS);
        for (int i = 0; as && i < 5; i++) {
            uint64_t s = q(as + AS_SLOTS + 8ull * i);
            if (!s || !ok(s + AS_VERB, AS_VERB2 + 4 - AS_VERB)) continue;
            uint32_t v = d(s + AS_VERB);
            a.verb[i] = (int32_t)(v == 0x11c ? d(s + AS_VERB2) : v);
        }
    }
    if (!size || size > sizeof a) size = sizeof a;
    a.size = size;
    memcpy(out, &a, size);
    return sp != 0;
}

SORA_ABIL_API int sora_totk_ability_select(int type, int how) {
    if (type < 1 || type > SORA_AB_CAMERA || !(how & 3)) return 0;
    uint64_t sp = sp_comp();
    if (!sp) return 0;
    if (how & 1) *(volatile uint32_t *)(uintptr_t)(sp + SP_REQ) = (uint32_t)type;
    if (how & 2) *(volatile uint32_t *)(uintptr_t)(sp + SP_CUR) = (uint32_t)type;
    return 1;
}
