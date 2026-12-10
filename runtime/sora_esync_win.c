// Sora in TotK (Tears of the Keyblade), s324 helper tcoop03c: co-op enemy sync, the exe's "brain off" (Legend of Kairi
// sw-a41 runtime/linkpos_esync_block.inc esx_rootai_hook: an actor in its table skips RootAi::calc, physics / animation /
// damage keep running). Report D:/SoraBotW/recon/s324/S324_HELPER_TCOOP03C.md.
//
// TotK 1.4.3 (main+X = 0x7000000000 + X). The per-actor calc main+0x41bb20 calls the AI component's calc main+0x43c798
// (x0 = the AI component, [[actor+0x228]+0x158], vtable main+0x366dfe0, owner actor at +0x18; the component that holds
// the five brain-verb layers at +0x1f0..+0x210 the driver reads as the "action verb"), which calls main+0x443b08:
//   +0x74 == 0 -> the ROOT graph: main+0x50b404 (the ainb graph runner: Element_* nodes through main+0x1920) on
//                 [[[comp+0x1e0]+8]+0x28]+0x18, then main+0x1b0834(comp+0x78). The game itself sets +0x74 non-zero on
//                 the frames it skips the root (s324 probe o1: it flips between 0 and 1 by itself).
//   main+0x44ff30(comp+0x1a88)            the brain-verb layers (game::bsa): each layer's verb graph; s324 probe w1 saw the
//                                          verb write main+0x50ad74 come from here (Wait <-> Search on an idle Construct)
//   graphs 6 / 7 of [comp+0x1e0]          (count [[comp+0x1e0]] > 6 / > 7) main+0x50b404 again (GUESS: other AI refs)
// Three sites of the patch set soraai (TOTK_SORA_AI, default 0 = the game's own instructions, recomp/patches-v143.txt):
//   main+0x443b18 ldr w8, [x0, #0x74] -> bl page+0xe00: the load; 1 for a puppet with mode >= 1 (the game's own root skip)
//   main+0x443b38 bl main+0x44ff30    -> bl page+0xe20: the call; skipped for a puppet with mode 3 (s324 tcoop03d: a queued
//                                      owner's verb runs here first, any mode)
//   main+0x443b40 ldr w9, [x8]        -> bl page+0xe10: the load; at most 6 for a puppet with mode >= 2 (graphs 6 / 7 skipped)
//   main+0x450078 bl main+0x46edd4    -> bl page+0xe30: (s324 tcoop03d) the BSA sequence player inside the brain-verb
//                                      calc; skipped for a puppet with mode 4 (the rest of the brain-verb calc runs)
// x30 is dead at all three (saved in main+0x443b08's prologue), no flags are live (cbz / cmp follow). The rest of the
// component calc (the request bits at [[actor+0x228]+0xb0]+0x90) and every other component (model, physics, Life) run.
// The driver (co-op only) sets / renews a puppet with sora_totk_ai_set; one not renewed for AI_HOLD player updates gets
// its brain back (a DLL that stopped ticking never leaves an enemy frozen).
#include <stdatomic.h>
#include <stdint.h>
#include <string.h>
#include <windows.h>

#include "dispatch.h"
#include "host.h"

#if __has_include("patches.h")
#include "patches.h"
#endif
#ifdef RT_PATCH_PAGE

#define SORA_API __declspec(dllexport)
#define MAIN 0x7000000000ull
#define HOST_AI_ROOT (RT_PATCH_PAGE + 0xe00)
#define HOST_AI_GRAPHS (RT_PATCH_PAGE + 0xe10)
#define HOST_AI_BSA (RT_PATCH_PAGE + 0xe20)
#define HOST_AI_SEQ (RT_PATCH_PAGE + 0xe30)   // (s324 tcoop03d)
#define FN_BSA (MAIN + 0x44ff30)
#define AI_MAX 32
#define AI_HOLD 90   // player updates (3 s at 30)

unsigned sora_totk_updates(void);   // sora_host_win.c

typedef struct {
    _Atomic uint64_t actor;
    _Atomic uint32_t id, until;
    _Atomic int mode;
    _Atomic uint32_t vreq[2];   // (s324 tcoop03d) a queued verb for brain-verb layer 0 / 1 (AI_VREQ_SET | ...), 0 = none
} Pup;
static Pup g_p[AI_MAX];
static atomic_int g_n;   // entries in use (the hooks' first test)
static SRWLOCK g_lock = SRWLOCK_INIT;
static int g_on = -1;    // the soraai set is on (the sites are in); -1 = not read yet
static _Atomic uint32_t g_st[6];   // root calls seen, root skips, graph caps, bsa skips, lapsed, bad id
static _Atomic uint32_t g_vst[4];  // (s324 tcoop03d) verbs run, ... that returned 0 (started), not started (2 no layer / 3 busy), queue refused

static int readable(uint64_t a, uint64_t n) { return a && mem_guest_readable(a, n); }
static uint32_t q32(uint64_t a) { return readable(a, 4) ? *(const volatile uint32_t *)(uintptr_t)a : 0; }
static uint64_t q64(uint64_t a) { return readable(a, 8) ? *(const volatile uint64_t *)(uintptr_t)a : 0; }

// the mode of the AI component comp's owner (0 = the game's own brain); *slot = its entry (when mode > 0)
static int pup_mode_at(uint64_t comp, int *slot) {
    if (!atomic_load_explicit(&g_n, memory_order_acquire)) return 0;
    uint64_t actor = q64(comp + 0x18);
    if (!actor) return 0;
    for (int i = 0; i < AI_MAX; i++) {
        if (atomic_load_explicit(&g_p[i].actor, memory_order_relaxed) != actor) continue;
        if ((int)(atomic_load(&g_p[i].until) - sora_totk_updates()) < 0) return 0;   // lapsed: sora_totk_ai_set clears it
        if (q32(actor + 0x10) != atomic_load(&g_p[i].id)) { atomic_fetch_add(&g_st[5], 1); return 0; }
        if (slot) *slot = i;
        return atomic_load(&g_p[i].mode);
    }
    return 0;
}
static int pup_mode(uint64_t comp) { return pup_mode_at(comp, NULL); }

// ---- (s324 tcoop03d) the owner's verb on a puppet: LoK's puppet_apply starts the owner's AS on the puppet (sw-a41
// runtime/linkpos_esync_block.inc). TotK's AS is the action verb of a brain-verb layer, and the game starts one with
// main+0x50ad74 ExecuteActionVerb(AI component, const ActionVerbArg *arg, bool changed) (strings OriginalActionVerbArg /
// AdjustedActionVerbArg; 22 callers, the AI nodes among them): it copies the arg into layer [comp + 0x1f0 + 8 * arg+0x48]
// (the layer's first 0x60 bytes ARE the arg), finds the layer graph's state "<form>_<VerbName>[:<key>]"
// (main+0x50c36c) and runs the layer graph once (main+0x50b404). The arg as the game's own default callers build it
// (main+0x23004fc / main+0x23005e8 / main+0xa58a08): three NaN vectors (+0x00 / +0x0c / +0x18), +0x24 = 4,
// +0x28 = 0x11c (none) or a verb that overrides +0x4c, +0x2c / +0x30 NaN, +0x34 = 0x12, +0x38 key char* + its bool
// +0x40 (0 = none), +0x48 layer, +0x4c verb, +0x50 flags (bit 8: run it again when it is the same verb), +0x58 the
// requester (the AI node; 0 here: GUESS it is only kept). changed = the layer's verb differs (the callers' own test).
// The verb runs INSIDE that actor's own AI calc (the bsa site), so the layer is never touched from another thread.
#define FN_VERB (MAIN + 0x50ad74)
#define AI_VREQ_SET 0x80000000u     // request present
#define AI_VREQ_AGAIN 0x40000000u   // the same verb again (flags bit 8)
static uint32_t verb_eff(uint32_t v28, uint32_t v4c) { return v28 != 0x11c ? v28 : v4c; }
static _Thread_local int t_owner_verb;   // (s325 tcoop03f) 1 while run_verbs runs the owner's verb: ai_noreact_hook lets it through
static void run_verbs(Cpu *c, int slot) {
    uint64_t comp = c->x[19];
    for (int l = 0; l < 2; l++) {
        uint32_t r = atomic_exchange(&g_p[slot].vreq[l], 0);
        if (!(r & AI_VREQ_SET)) continue;
        uint64_t layer = q64(comp + 0x1f0 + 8u * (unsigned)l);
        uint32_t v28 = r & 0x1ff, v4c = r >> 16 & 0x1ff;
        if (!layer || !readable(layer, 0x80)) { atomic_fetch_add(&g_vst[2], 1); continue; }
        int changed = verb_eff(q32(layer + 0x28), q32(layer + 0x4c)) != verb_eff(v28, v4c) || (r & AI_VREQ_AGAIN);
        Cpu save;
        memcpy(&save, c, offsetof(Cpu, tpidr));   // x0..x30, sp, pc, nzcv (as sora_hit_win.c deliver)
        uint64_t s = (c->sp - 0x400) & ~15ull;
        uint8_t *a = (uint8_t *)(uintptr_t)s;
        memset(a, 0, 0x60);
        *(uint32_t *)(a + 0x00) = *(uint32_t *)(a + 0x0c) = *(uint32_t *)(a + 0x18) = 0x7fc00000;
        *(uint32_t *)(a + 0x24) = 4, *(uint32_t *)(a + 0x28) = v28;
        *(uint32_t *)(a + 0x2c) = *(uint32_t *)(a + 0x30) = 0x7fc00000;
        *(uint32_t *)(a + 0x34) = 0x12;
        *(uint32_t *)(a + 0x48) = (uint32_t)l, *(uint32_t *)(a + 0x4c) = v4c;
        *(uint16_t *)(a + 0x50) = r & AI_VREQ_AGAIN ? 0x100 : 0;
        c->sp = s - 0x100;
        t_owner_verb = 1;
        uint64_t ret = rt_call(c, FN_VERB, 3, comp, s, (uint64_t)changed);
        t_owner_verb = 0;
        memcpy(c, &save, offsetof(Cpu, tpidr));
        atomic_fetch_add(&g_vst[0], 1);
        atomic_fetch_add(&g_vst[(uint32_t)ret == 0 ? 1 : 2], 1);
    }
}

static void ai_root_hook(Cpu *c) {   // replaces ldr w8, [x0, #0x74]
    uint64_t comp = c->x[0];
    uint32_t v = *(const volatile uint32_t *)(uintptr_t)(comp + 0x74);
    atomic_fetch_add_explicit(&g_st[0], 1, memory_order_relaxed);
    if (!v && pup_mode(comp) >= 1) v = 1, atomic_fetch_add_explicit(&g_st[1], 1, memory_order_relaxed);
    c->x[8] = v;
}
static void ai_graphs_hook(Cpu *c) {   // replaces ldr w9, [x8] (x19 = the component)
    uint32_t v = *(const volatile uint32_t *)(uintptr_t)c->x[8];
    if (v > 6 && pup_mode(c->x[19]) >= 2) v = 6, atomic_fetch_add_explicit(&g_st[2], 1, memory_order_relaxed);
    c->x[9] = v;
}
static void ai_bsa_hook(Cpu *c) {   // replaces bl main+0x44ff30 (x0 = component + 0x1a88, x19 = the component)
    int slot = -1, m = pup_mode_at(c->x[19], &slot);
    if (m >= 1 && slot >= 0 && (atomic_load_explicit(&g_p[slot].vreq[0], memory_order_relaxed) | atomic_load_explicit(&g_p[slot].vreq[1], memory_order_relaxed)))
        run_verbs(c, slot);   // (s324 tcoop03d: the owner's verb, before the layers' own calc)
    if (m == 3) { atomic_fetch_add_explicit(&g_st[3], 1, memory_order_relaxed); return; }
    c->pc = FN_BSA;   // (the game's own call, as an indirect jump: x30 is already the site's return address)
    __attribute__((musttail)) return rt_dispatch(c);
}

// (s324 tcoop03d) replaces bl main+0x46edd4 at main+0x450078 inside the brain-verb calc main+0x44ff30 (x0 = x19 = the
// verb-layer block, AI component + 0x1a88; its +0xb78 = the component): the BSA sequence player (it steps the current
// sequence's verbs and, between sequences, executes the layers' default verbs through main+0x50ad74: s324 probe p2 saw
// it replace an injected verb at once, and the Wait / Search idle swap). Skipped for a mode-4 puppet: the rest of the
// brain-verb calc (the layers' own element ticks) runs, so a verb the owner started keeps playing (GUESS: incl. its
// attack). x30 is dead (the prologue saved it), no flags are live after it.
#define FN_SEQ (MAIN + 0x46edd4)
static _Atomic uint32_t g_seq_skips;
static void ai_seq_hook(Cpu *c) {
    if (pup_mode(c->x[19] - 0x1a88) == 4) { atomic_fetch_add_explicit(&g_seq_skips, 1, memory_order_relaxed); return; }
    c->pc = FN_SEQ;
    __attribute__((musttail)) return rt_dispatch(c);
}

// ---- (s325 tcoop03f) no own hit reaction on a puppet: Legend of Kairi's brain off skips RootAi::calc, and BotW's hit
// reactions are its AI's, so a LoK puppet takes the shared hit's HP (EDMG, the game's own damage path) without playing a
// reaction of its own; the owner's reaction reaches it as the owner's AS (sw-a41 runtime/linkpos_esync_block.inc
// esx_rootai_hook, linkpos.c dmg_add_common). TotK starts its hit reaction outside the AI component calc (s319 flinch2:
// from the per-actor calc main+0x41bb20 in the frame of the Life update; s325 tcoop03e: B's puppet showed 0x97
// InterruptSmallHit after each EDMG ride and refused the owner's 0x98), so the brain-off sites never stop it.
// The site (patch set soraai, main+0x50aedc in ExecuteActionVerb main+0x50ad74, VERIFIED Ghidra s325 tcoop03f):
//   ldrb w8, [x19, #0x7c]; tbnz w8, #1, -> return 3 (the layer already ran a verb this frame); tbz w8, #0, ...
// x19 = the layer, x20 = the AI component (owner actor at +0x18), [sp+0x28] / [sp+0x4c] = the function's own copy of
// the arg's verb words (the effective verb = +0x28 unless it is 0x11c, then +0x4c: the function's next instructions
// main+0x50aee8..0x50aef4). The hook does the same byte load into w8 and, while sora_totk_ai_noreact is on, for a
// puppet (sora_totk_ai_set, any mode) that is still alive (life > 0: LoK gives a dying puppet its brain back for its
// death) and a hit-reaction verb that is not the owner's (run_verbs), sets bit 1 in w8 only (memory untouched): the
// game's own "busy" answer, ExecuteActionVerb returns 3 and the layer stays free for the owner's verb.
// Hit reactions = 0x97 InterruptSmallHit .. 0x9e InterruptHelmetHit (the exe's verb name table, main+0x36370b8;
// 0x9f InterruptDie is not one of them). x30 is dead (saved in the prologue at main+0x50ad80), no flags are live
// (tbnz / tbz follow). Off (the default) = the byte as loaded.
#define HOST_AI_NOREACT (RT_PATCH_PAGE + 0xe40)
#define AI_REACT_LO 0x97u   // InterruptSmallHit
#define AI_REACT_HI 0x9eu   // InterruptHelmetHit
static atomic_int g_noreact;
static _Atomic uint32_t g_nrst[3];   // refused (a puppet's own hit reaction), let through (puppet dying / life unread), owner's verbs seen
// (s327 flinchclass) the elemental reactions, a set of their own (TOTK_SORA_NET_ESNOELEM, sora_totk_ai_noelem): 0xa7
// InterruptCombust, 0xa8 InterruptFrozen, 0xa9 InterruptParalyze (verbs143.txt). The interrupt picker main+0x616e7c
// (SelectorBSAInterruptAction) starts them from the puppet's OWN condition unit / chemistry (s322 magicelem: unit +0x2c bit 3
// -> 0xa8, bit 1 -> 0xa9), which the shared-HP ride never sets (it is AttackType 2/3, no element); a Tears freeze / shock on
// a puppet comes from the friend's own Blizzard / Thunder (sora_totk_magicelem.h) or TotK's own fire / ice there.
#define AI_ELEM_LO 0xa7u    // InterruptCombust
#define AI_ELEM_HI 0xa9u    // InterruptParalyze
static atomic_int g_noelem;
static _Atomic uint32_t g_nest[3];   // refused (a puppet's own elemental reaction), let through (dying / life unread), owner's seen
static void ai_noreact_hook(Cpu *c) {   // replaces ldrb w8, [x19, #0x7c] (x19 = the layer, x20 = the AI component)
    uint32_t b = *(const volatile uint8_t *)(uintptr_t)(c->x[19] + 0x7c);
    int hit = atomic_load_explicit(&g_noreact, memory_order_relaxed), el = atomic_load_explicit(&g_noelem, memory_order_relaxed);
    if (!(b & 2) && (hit || el) && atomic_load_explicit(&g_n, memory_order_acquire) && pup_mode(c->x[20]) >= 1) {
        uint32_t v = verb_eff(q32(c->sp + 0x28), q32(c->sp + 0x4c));
        _Atomic uint32_t *st = hit && v >= AI_REACT_LO && v <= AI_REACT_HI ? g_nrst : el && v >= AI_ELEM_LO && v <= AI_ELEM_HI ? g_nest : NULL;
        if (st) {
            if (t_owner_verb) atomic_fetch_add_explicit(&st[2], 1, memory_order_relaxed);
            else {
                uint64_t actor = q64(c->x[20] + 0x18), lc = actor ? q64(q64(actor + 0x228) + 0x2f8) : 0, lh = lc ? q64(lc + 0x1830) : 0;
                int32_t life = lh && readable(lh + 8, 4) ? (int32_t)q32(lh + 8) : 0;   // (sora_hit_win.c: the Life holder [lc+0x1830] +8)
                if (life > 0) b |= 2, atomic_fetch_add_explicit(&st[0], 1, memory_order_relaxed);
                else atomic_fetch_add_explicit(&st[1], 1, memory_order_relaxed);
            }
        }
    }
    c->x[8] = b;
}

// (s325 tcoop06) the soraai set as rt_patches_init switched it (TOTK_SORA_AI from the environment or totk.ini, else the
// Tears co-op default: on with TOTK_SORA_NET=1, runtime/patches.c sora_coop_default); was the environment's TOTK_SORA_AI only,
// which missed the co-op default and a totk.ini line
static int ai_on(void) {
    if (g_on < 0) g_on = rt_patch_enabled(rt_patch_set("soraai"));
    return g_on;
}

// Puppet brain for one actor: mode 0 = the game's own (removes it), 1 = the root graph skipped, 2 = + graphs 6 / 7,
// 3 = + the brain-verb layers (the whole AI component calc but its request bits), 4 = as 2 + the BSA sequence player
// (s324 tcoop03d). Renew at least every AI_HOLD player
// updates. 1 = set, 0 = removed / not live, -1 = the soraai sites are off (TOTK_SORA_AI != 1) or the table is full.
// Any thread.
SORA_API int sora_totk_ai_set(uint64_t actor, uint32_t id, int mode) {
    if (!ai_on()) return -1;
    int ret = 0, k = -1, free_i = -1;
    unsigned now = sora_totk_updates();
    AcquireSRWLockExclusive(&g_lock);
    for (int i = 0; i < AI_MAX; i++) {
        uint64_t a = atomic_load(&g_p[i].actor);
        if (a && (int)(atomic_load(&g_p[i].until) - now) < 0) {   // lapsed
            atomic_store(&g_p[i].actor, 0), atomic_fetch_sub(&g_n, 1), atomic_fetch_add(&g_st[4], 1);
            rt_logf("[sora-ai] brain of %llx back (not renewed for %d updates)\n", (unsigned long long)a, AI_HOLD);
            a = 0;
        }
        if (a == actor && actor) k = i;
        else if (!a && free_i < 0) free_i = i;
    }
    int live = actor && readable(actor + 0x10, 0x18) && q32(actor + 0x10) == id && q32(actor + 0x24) - 7u >= 5u;
    if (mode <= 0 || !live) {
        if (k >= 0) atomic_store(&g_p[k].actor, 0), atomic_fetch_sub(&g_n, 1);
        ret = 0;
    } else if (k < 0 && free_i < 0) {
        ret = -1;
    } else {
        if (k < 0) {
            k = free_i;
            atomic_store(&g_p[k].id, id), atomic_store(&g_p[k].mode, mode), atomic_store(&g_p[k].until, now + AI_HOLD);
            atomic_store(&g_p[k].vreq[0], 0), atomic_store(&g_p[k].vreq[1], 0);
            atomic_store(&g_p[k].actor, actor), atomic_fetch_add(&g_n, 1);
        }
        atomic_store(&g_p[k].id, id), atomic_store(&g_p[k].mode, mode > 4 ? 4 : mode), atomic_store(&g_p[k].until, now + AI_HOLD);
        ret = 1;
    }
    ReleaseSRWLockExclusive(&g_lock);
    return ret;
}
// out[0..6]: root calls seen, root skips, graph caps, brain-verb skips, lapsed, bad ids, puppets now. 1 = the sites are on.
SORA_API int sora_totk_ai_stats(uint32_t out[7]) {
    for (int i = 0; i < 6; i++) out[i] = atomic_load(&g_st[i]);
    out[6] = (uint32_t)atomic_load(&g_n);
    return ai_on();
}
// (s324 tcoop03d) Queue the action verb for brain-verb layer 0 / 1 of a puppet (an actor sora_totk_ai_set holds, any
// mode): it runs at that actor's next AI calc, inside it, before its layers' own calc (run_verbs above). v28 / v4c = the
// owner's layer +0x28 / +0x4c (0x11c = none; verbs < 0x11c), again = start it once more when it is the same verb (the
// owner restarted it). A newer request for the same layer replaces one not yet run. Any thread.
// 1 = queued, 0 = not a puppet now, -1 = the sites are off / bad arguments.
SORA_API int sora_totk_ai_verb(uint64_t actor, uint32_t id, int layer, uint32_t v28, uint32_t v4c, int again) {
    if (!ai_on() || layer < 0 || layer > 1 || v28 > 0x11c || v4c > 0x11c) { atomic_fetch_add(&g_vst[3], 1); return -1; }
    int ret = 0;
    unsigned now = sora_totk_updates();
    AcquireSRWLockShared(&g_lock);
    for (int i = 0; i < AI_MAX; i++)
        if (actor && atomic_load(&g_p[i].actor) == actor && atomic_load(&g_p[i].id) == id && (int)(atomic_load(&g_p[i].until) - now) >= 0) {
            atomic_store(&g_p[i].vreq[layer], AI_VREQ_SET | (again ? AI_VREQ_AGAIN : 0) | v28 | v4c << 16);
            ret = 1;
            break;
        }
    ReleaseSRWLockShared(&g_lock);
    if (!ret) atomic_fetch_add(&g_vst[3], 1);
    return ret;
}
// out[0..3]: verbs run, started (ExecuteActionVerb returned 0), not started (no layer / it said 2 none or 3 busy),
// requests refused. 1 = the sites are on.
SORA_API int sora_totk_ai_verb_stats(uint32_t out[4]) {
    for (int i = 0; i < 4; i++) out[i] = atomic_load(&g_vst[i]);
    return ai_on();
}

// (s325 tcoop03f) on = 1: a puppet plays no hit reaction of its own (ai_noreact_hook), 0 = off (the default), < 0 = only
// read. out[0..2] (may be NULL): refused own hit reactions, let through (dying / life unread), owner's hit verbs seen.
// 1 = the soraai sites are on (TOTK_SORA_AI, on by default in a co-op start), 0 = off (nothing happens). Any thread.
SORA_API int sora_totk_ai_noreact(int on, uint32_t out[3]) {
    if (on >= 0) atomic_store(&g_noreact, on ? 1 : 0);
    if (out)
        for (int i = 0; i < 3; i++) out[i] = atomic_load(&g_nrst[i]);
    return ai_on();
}

// (s327 flinchclass) on = 1: a puppet plays no ELEMENTAL reaction of its own (0xa7..0xa9, ai_noreact_hook), 0 = off (the
// default), < 0 = only read. out[0..2] (may be NULL): refused, let through (dying / life unread), owner's elemental verbs
// seen. Independent of sora_totk_ai_noreact. Returns as sora_totk_ai_noreact (1 = the soraai sites are on). Any thread.
SORA_API int sora_totk_ai_noelem(int on, uint32_t out[3]) {
    if (on >= 0) atomic_store(&g_noelem, on ? 1 : 0);
    if (out)
        for (int i = 0; i < 3; i++) out[i] = atomic_load(&g_nest[i]);
    return ai_on();
}
// (s327 flinchclass) the puppet mode the exe holds for this actor now (sora_totk_ai_set; 0 = the game's own brain, also when
// the soraai sites are off or the entry lapsed). Any thread (read only).
SORA_API int sora_totk_ai_puppet(uint64_t actor) {
    if (!actor || !atomic_load_explicit(&g_n, memory_order_acquire)) return 0;
    for (int i = 0; i < AI_MAX; i++) {
        if (atomic_load_explicit(&g_p[i].actor, memory_order_relaxed) != actor) continue;
        if ((int)(atomic_load(&g_p[i].until) - sora_totk_updates()) < 0) return 0;
        return q32(actor + 0x10) == atomic_load(&g_p[i].id) ? atomic_load(&g_p[i].mode) : 0;
    }
    return 0;
}

__attribute__((constructor)) static void sora_ai_register(void) {
    if (rt_game_version != 143) return;
    rt_register_host(HOST_AI_ROOT, ai_root_hook);
    rt_register_host(HOST_AI_GRAPHS, ai_graphs_hook);
    rt_register_host(HOST_AI_BSA, ai_bsa_hook);
    rt_register_host(HOST_AI_SEQ, ai_seq_hook);
    rt_register_host(HOST_AI_NOREACT, ai_noreact_hook);   // (s325 tcoop03f)
}

#endif
