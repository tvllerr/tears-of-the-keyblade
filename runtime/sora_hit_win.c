// Sora in TotK: Sora's hits on actors through the game's own damage calls (s319 research helper "flinch"; probe
// tools/sora/flinch/flinch_probe.c). RESEARCH STATE, NOT A WORKING FEATURE: the set sorahit is OFF by default
// (default ON since s320; TOTK_SORA_HIT=0 turns it off). See D:/SoraBotW/recon/s319/S319_HELPER_FLINCH.md.
//
// TotK 1.4.3 (main+X = 0x7000000000 + X). The driver queues a hit with sora_totk_hit. The set sorahit's site
// (main+0x41cd7c, in the per-actor calc main+0x41bb20 right before it calls the Life update main+0x4400b0 with x0 = lc
// = [[actor+0x228]+0x2f8]) calls sora_hit_hook through patch page +0xf30; the hook delivers the queued hits for
// [lc+0x18] the way the damage step main+0x300a30 delivers a hit record: listener [lc+0x1b0] vt+0x38, main+0x1cd0d24,
// listener vt+0x48, addDamage main+0x31dbc0(lc+0x190, lc+0x18d0, info), then the step's "take damage" request bit.
// s319 flinch2 (a real Link sword hit on Soldier Construct I, watched with x86 debug registers, tools/sora/flinch/
// watch_probe.c): the damage step adds the hit (lr main+0x301590) and in the same frame main+0x4400b0 (the Life update
// of enemies too, not only the Player's) writes the lower life, and the per-actor calc sets the reaction verb (0x97).
// Round 1 delivered after the actor update's reset (main+0x245e5c): the calc held the hit for a frame but the Life
// update never applied it. Fields marked GUESS are named from code only.
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

#include "host.h"
#include "sora_nofall_core.h"   // (s322 nofall: nf_decide, shared with its host test)
#include "sora_hurt_core.h"     // (s322 hurtdef: hs_apply, shared with its host test)
#include "sora_icex3_core.h"    // (s324 t013c icex3: ix_breaks, shared with its host test)

#if __has_include("patches.h")
#include "patches.h"
#endif

#ifdef RT_PATCH_PAGE

#define SORA_API __declspec(dllexport)
#define HOST_SORA_HIT (RT_PATCH_PAGE + 0xf30)
#define MAIN 0x7000000000ull
#define FN_ADD_DAMAGE (MAIN + 0x31dbc0)
#define GOT_ACTOR_LINK_VT (MAIN + 0x395d8c8)   // [this] + 0x10 = the ActorLink vtable the damage step puts in its info
#define POOL_BASE (MAIN + 0x3ad6db8)           // BaseProcUnit pool: units of 0x60, +0x40 proc, +0x48 id
#define POOL_COUNT (MAIN + 0x3ad6db0)
#define QUEUE 16
#define KEEP_UPDATES 30                        // a hit whose target's job never ran within 30 player updates is dropped

int sora_totk_player(uint64_t *state, uint64_t *actor);   // sora_host_win.c
unsigned sora_totk_updates(void);

typedef struct {
    uint64_t actor;
    uint32_t id;
    int32_t damage, type, intensity;
    float pos[3], dir[3];
    unsigned stamp;
    uint64_t attrs;   // (s323 worldobj, sora_totk_hit2) info +0x68 DamageAttributes mask; 0 = none (sora_totk_hit)
    uint32_t elem;    // (s323 worldobj, sora_totk_hit2) info +0x70 element bits; 0 = none (sora_totk_hit)
} Hit;

static SRWLOCK g_lock = SRWLOCK_INIT;
static Hit g_q[QUEUE];
static atomic_int g_n;   // read without the lock by every actor's job: 0 = nothing to do

#define FN_DMG_PREP (MAIN + 0x1cd0d24)
static int g_diag;
static int g_listener = 1;   // TOTK_SORA_HIT_LISTENER=0: skip the listener / prep calls (tests)
static int g_req = 1;  // TOTK_SORA_HIT_REQ=0: leave the "take damage" request bit alone (tests)
static int readable(uint64_t a, uint64_t n) { return a && mem_guest_readable(a, n); }
static uint64_t q64(uint64_t a) { return readable(a, 8) ? *(const uint64_t *)(uintptr_t)a : 0; }
static uint32_t q32(uint64_t a) { return readable(a, 4) ? *(const uint32_t *)(uintptr_t)a : 0; }

// TOTK_SORA_HIT_LOG=1 (start env, default 0): after each delivered hit, follow that actor's next Life updates and log
// its life and action verb when they change ("[sora-hit] after: ..."), the proof that the game took the life and played
// its own reaction (verbs: 0x97 small, 0x98 medium, 0x99 huge, 0x9a smash, 0x9d / 0x9f seen live s319: 0x9f = die).
// The verb is the actor's [[[actor+0x228]+0x158]+0x1f0] +0x28, or +0x4c while +0x28 holds 0x11c (sora_totk_verb's read).
#define WATCH_UPDATES 90
static int g_hitlog;
static uint64_t g_w_lc;   // the actor's Life component under watch (only its own Life update reads / writes these)
static unsigned g_w_left;
static int32_t g_w_life;
static uint32_t g_w_verb;
static uint32_t actor_verb(uint64_t actor) {
    uint64_t as = q64(q64(q64(actor + 0x228) + 0x158) + 0x1f0);
    uint32_t v = as ? q32(as + 0x28) : 0xffffffffu;
    return v == 0x11c ? q32(as + 0x4c) : v;
}
static void watch_after(uint64_t lc) {
    uint64_t actor = q64(lc + 0x18);
    int32_t life = (int32_t)q32(q64(lc + 0x1830) + 8);
    uint32_t v = actor_verb(actor);
    if (life != g_w_life || v != g_w_verb)
        rt_logf("[sora-hit] after: actor 0x%llx life %d -> %d, verb 0x%x -> 0x%x (%u Life updates after the hit)\n",
                (unsigned long long)actor, g_w_life, life, g_w_verb, v, WATCH_UPDATES - g_w_left);
    g_w_life = life, g_w_verb = v;
    if (!--g_w_left) g_w_lc = 0;
}

// Queue a hit on an actor (its proc and id from the BaseProcUnit pool). type = the AttackType enum (0 Undefined,
// 1 Body, 2 SmallWeapon, 3 LargeWeapon, 4 ThrustWeapon, 5 Shield, 6 Arrow, 7 Bomb, 8 Impulse, 9 Shockwave, 10 Fire,
// 11 Ice, 12 Electric, 13 Durability, 14 Beam, 15 Purification, 16 Miasma, 17 Gust, 18 Spike, 19 EnergyWall,
// 20 Water: the string table at main+0x3647b20), intensity 0 None, 1 Weak, 2 Moderate, 3 Strong, 4 Smash (table at
// main+0x36515f3), damage in life points (an enemy's own units; Link's are quarter hearts). pos = the hit point (GUESS:
// info +0x38), dir = the hit direction (GUESS: info +0x50); either may be NULL (0 = not given). Returns 1 when queued,
// 0 when the queue is full or the actor is not live. Any thread; delivered in the target's next Life job.
// (s324 wake round 2, set sorafull, page +0xf10) the actors the per-actor calc main+0x41bb20 must run in full although
// their actor+0x3fc bits 0..1 ask for the reduced path main+0x41cab0 (no Life update there): Sora's world-object
// targets, from the hit's queueing until FULL_KEEP player updates after its delivery (the reaction / fall / break).
#define HOST_SORA_FULL (RT_PATCH_PAGE + 0xf10)
#define FULL_SLOTS 8
#define FULL_KEEP 90
static _Atomic uint64_t g_fa[FULL_SLOTS];
static atomic_uint g_fu[FULL_SLOTS];   // until (sora_totk_updates)
static atomic_int g_fon;               // 0 = no actor ever marked (the hook only loads)
static void full_mark(uint64_t actor, unsigned until) {
    unsigned now = sora_totk_updates();
    int pick = -1;
    for (int i = 0; i < FULL_SLOTS; i++) {
        uint64_t a = atomic_load(&g_fa[i]);
        if (a == actor) { pick = i; break; }
        if (pick < 0 && (!a || (int)(atomic_load(&g_fu[i]) - now) < 0)) pick = i;
    }
    if (pick < 0) return;
    atomic_store(&g_fu[pick], until);
    atomic_store(&g_fa[pick], actor);
    atomic_store_explicit(&g_fon, 1, memory_order_release);
}
static void sora_full_hook(Cpu *c) {
    uint64_t a = c->x[9];
    uint32_t b = *(const volatile uint8_t *)(uintptr_t)(a + 0x3fc);   // (the replaced ldrb w9, [x9, #0x3fc])
    if ((b & 3) && atomic_load_explicit(&g_fon, memory_order_acquire)) {
        unsigned now = sora_totk_updates();
        for (int i = 0; i < FULL_SLOTS; i++)
            if (atomic_load_explicit(&g_fa[i], memory_order_relaxed) == a && (int)(atomic_load(&g_fu[i]) - now) >= 0) {
                if (g_diag) {
                    static uint64_t last;
                    if (last != a) last = a, rt_logf("[sora-full] actor 0x%llx +0x3fc %#x: full calc (bits 0..1 cleared)\n",
                                                     (unsigned long long)a, b);
                }
                b &= ~3u;
                break;
            }
    }
    c->x[9] = b;
}
static int hit_queue(uint64_t actor, uint32_t id, int damage, int type, int intensity, const float pos[3],
                     const float dir[3], uint64_t attrs, uint32_t elem) {
    if (!readable(actor + 0x10, 0x18) || q32(actor + 0x10) != id || q32(actor + 0x24) - 7u < 5u) return 0;
    if (damage <= 0 || type <= 0 || type > 31) return 0;
    unsigned now = sora_totk_updates();
    AcquireSRWLockExclusive(&g_lock);
    int n = atomic_load(&g_n), k = 0;
    for (int i = 0; i < n; i++)   // drop stale hits (target gone or not updated)
        if (now - g_q[i].stamp <= KEEP_UPDATES) g_q[k++] = g_q[i];
    n = k;
    int ok = n < QUEUE;
    if (ok) {
        Hit *h = &g_q[n++];
        memset(h, 0, sizeof *h);
        h->actor = actor, h->id = id, h->damage = damage, h->type = type, h->intensity = intensity, h->stamp = now;
        if (pos) memcpy(h->pos, pos, sizeof h->pos);
        if (dir) memcpy(h->dir, dir, sizeof h->dir);
        h->attrs = attrs, h->elem = elem;
    }
    atomic_store(&g_n, n);
    ReleaseSRWLockExclusive(&g_lock);
    if (ok && (q32(actor + 0x3fc) & 3)) full_mark(actor, now + KEEP_UPDATES + 1);
    return ok;
}
SORA_API int sora_totk_hit(uint64_t actor, uint32_t id, int damage, int type, int intensity, const float pos[3],
                           const float dir[3]) {
    return hit_queue(actor, id, damage, type, intensity, pos, dir, 0, 0);
}
// (s323 worldobj, D:/SoraBotW/recon/s323/S323_HELPER_WORLDRECON.md section 0) sora_totk_hit with the two info fields the
// game's own hit records carry and sora_totk_hit leaves 0: attrs = the u64 DamageAttributes mask at info +0x68 (bit =
// the enum index, text main+0x3665d80: Sharp 19, Sweep 20, TreeCut 22, EnviromentDestruction 36; VERIFIED static: the
// record builder main+0x1cd263c fills it from the record's +0x1b0) and elem = the element bits at info +0x70 (Fire 1,
// Ice 2, Electric 4, Water 0x10; same function). A standing tree's damage rule NullifyDamageOutsideSettings (romfs) only
// lets a hit through with Sharp + Sweep (below 2.3 m), TreeCut, a Bomb or EnviromentDestruction. attrs 0 + elem 0 =
// exactly sora_totk_hit. Same returns as sora_totk_hit. Read by tools/sora/driver/sora_totk_world.h by name.
SORA_API int sora_totk_hit2(uint64_t actor, uint32_t id, int damage, int type, int intensity, uint64_t attrs, uint32_t elem,
                            const float pos[3], const float dir[3]) {
    return hit_queue(actor, id, damage, type, intensity, pos, dir, attrs, elem);
}

// The pool unit of a proc (the ActorLink's +8; valid when unit+0x48 == id, main+0x1b2f20).
static uint64_t unit_of(uint64_t proc) {
    uint64_t base = q64(POOL_BASE);
    uint32_t n = q32(POOL_COUNT), id = q32(proc + 0x10);
    if (!base || !n || n > 100000 || !readable(base, (uint64_t)n * 0x60)) return 0;
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t *u = (const uint8_t *)(uintptr_t)(base + (uint64_t)i * 0x60);
        if (*(const uint64_t *)(u + 0x40) == proc && *(const uint32_t *)(u + 0x48) == id) return base + (uint64_t)i * 0x60;
    }
    return 0;
}

static void deliver(Cpu *c, uint64_t lc, const Hit *h) {
    uint64_t link = 0, lu = 0, lvt = q64(GOT_ACTOR_LINK_VT);
    sora_totk_player(NULL, &link);
    if (link) lu = unit_of(link);
    Cpu save;
    memcpy(&save, c, offsetof(Cpu, tpidr));   // x0..x30, sp, pc, nzcv
    uint64_t s = (c->sp - 0x400) & ~15ull;
    uint8_t *I = (uint8_t *)(uintptr_t)s;
    memset(I, 0, 0x100);
    *(int32_t *)(I + 0x00) = h->damage;
    *(int32_t *)(I + 0x14) = 2;                        // info type 2: an attack hit (the damage step's records)
    *(uint64_t *)(I + 0x20) = lvt ? lvt + 0x10 : 0;    // attacker ActorLink {vt, unit, id, u8 1, u8 0, u8 0}
    *(uint32_t *)(I + 0x30) = 0xffffffffu;
    *(uint16_t *)(I + 0x34) = 1;
    if (link && lu && lvt) *(uint64_t *)(I + 0x28) = lu, *(uint32_t *)(I + 0x30) = q32(link + 0x10);
    memcpy(I + 0x38, h->pos, 12);                      // record +0x40 (GUESS hit point)
    if (link && readable(link + 0x2b4, 12)) memcpy(I + 0x44, (void *)(uintptr_t)(link + 0x2b4), 12);   // record +0x0c (GUESS)
    memcpy(I + 0x50, h->dir, 12);                      // record +0x4c (GUESS direction)
    *(int32_t *)(I + 0x5c) = h->intensity;             // record +0x91
    *(uint32_t *)(I + 0x60) = 1u << h->type;           // record +0x90 as a mask
    *(uint64_t *)(I + 0x68) = h->attrs;                // (s323 worldobj) DamageAttributes mask (0 = sora_totk_hit's)
    *(uint32_t *)(I + 0x70) = h->elem;                 // (s323 worldobj) element bits (0 = sora_totk_hit's)
    *(int32_t *)(I + 0x78) = h->type;                  // record +0x90
    *(uint32_t *)(I + 0xb0) = 0x7fc00000;              // NaN = not given (the damage step's default)
    *(uint32_t *)(I + 0xbc) = 0x7fc00000;
    for (int k = 0xc8; k <= 0xd8; k += 4) *(int32_t *)(I + k) = 0xc;
    *(int32_t *)(I + 0xdc) = 0x27;
    // As the damage step does for a hit record (main+0x301544..0x30158c): the calc's listener [lc+0x1b0] (the
    // actor's damage receiver) vt+0x38 (info), then main+0x1cd0d24(calc, info), then listener vt+0x48 (x1, info),
    // then addDamage(calc, x1, info).
    uint64_t lis = g_listener ? q64(lc + 0x1b0) : 0, lisvt = lis ? q64(lis) : 0;
    uint64_t f38 = lisvt ? q64(lisvt + 0x38) : 0, f48 = lisvt ? q64(lisvt + 0x48) : 0;
    if (f38) { c->sp = s - 0x100; rt_call(c, f38, 2, lis, s); }
    if (g_listener) { c->sp = s - 0x100; rt_call(c, FN_DMG_PREP, 2, lc + 0x190, s); }
    if (f48) { c->sp = s - 0x100; rt_call(c, f48, 3, lis, lc + 0x18d0, s); }
    if (g_diag) rt_logf("[sora-hit] listener 0x%llx vt main+0x%llx\n", (unsigned long long)lis,
                        (unsigned long long)(lisvt ? lisvt - MAIN : 0));
    c->sp = s - 0x100;
    rt_call(c, FN_ADD_DAMAGE, 3, lc + 0x190, lc + 0x18d0, s);
    // The damage step's tail (main+0x3014ec): when the calc holds damage, ask the actor to take it: the component
    // [[actor+0x228]+0xb0] word +0x90 = (v & ~6) | 4. Enemies only run the damage step when they have hit records.
    uint64_t comps = q64(h->actor + 0x228), rq = comps ? q64(comps + 0xb0) : 0;
    if (g_req && rq && readable(rq + 0x90, 4) && ((int32_t)q32(lc + 0x1a8) > 0 || (q32(lc + 0x250) >> 16 & 0xff) == 4)) {
        volatile LONG *w = (volatile LONG *)(uintptr_t)(rq + 0x90);
        LONG v;
        do v = *w; while (InterlockedCompareExchange(w, (v & ~6) | 4, v) != v);
    }
    rt_logf("[sora-hit] actor 0x%llx id 0x%x: %d damage type %d intensity %d -> calc sum %d state %u%s\n",
            (unsigned long long)h->actor, h->id, h->damage, h->type, h->intensity, (int32_t)q32(lc + 0x1a8),
            q32(lc + 0x250) >> 16 & 0xff, h->attrs || h->elem ? " (hit2: attrs / elem set)" : "");
    memcpy(c, &save, offsetof(Cpu, tpidr));
}

static atomic_uint g_calls;
// Life jobs the hook saw (tests: is the site reached). 0 before the first.
SORA_API unsigned sora_totk_hit_jobs(void) { return atomic_load(&g_calls); }

// s320 guard (helper "guard", D:/SoraBotW/recon/s320/S320_HELPER_GUARD.md): KH2's Guard drops the hit on Link before it
// lands, as Legend of Kairi's linkpos_guard_set / linkpos_guard_blocks do in BotW. At this same site (right before
// Link's Life update main+0x4400b0 takes the pending damage off his life), while the driver keeps the drop armed, a
// pending hit on LINK's Life component (sum lc+0x1a8 or lc+0x1230 > 0) is thrown away by the game's own damage
// calculator reset main+0x24e530(lc) (s319 flinch round 1, VERIFIED: clears lc+0x1a8, lc+0x1230, lc+0x17b8, the calc
// lc+0x190 through its vt+0x20, and lc+0x1968 bits 3 / 0x400; the reset every actor update runs at main+0x245e5c), so
// the Life update finds nothing to apply. Whether TotK's own hit reaction (Link's verb 152) is skipped too depends on
// where the Player picks it (after this Life update, from the calc = skipped; earlier, from the damage step's listener =
// still plays): the drop logs Link's verb for the next Life updates ("[sora-guard] verb"), see the report.
// Hits of 0 damage (a push with no life loss) are not dropped (GUESS).
// Start switch TOTK_SORA_GUARD_DROP=1 (default 0): off = sora_totk_guard_set does nothing and returns 0, and this hook
// runs exactly as before (the driver then refunds the life instead; TotK's knockback still plays).
#define FN_DMG_RESET (MAIN + 0x24e530)
#define GUARD_STALE_UPDATES 2   // the drop lapses this many player updates after the driver's last arm
#define GUARD_WATCH 60          // Link Life updates whose verb changes are logged after a drop
static int g_guard_drop;        // TOTK_SORA_GUARD_DROP
static atomic_int g_guard_on, g_guard_last;
static atomic_uint g_guard_stamp, g_guard_blocks;
static int g_guard_seen_link;
static unsigned g_gw_left;      // (only Link's own Life update touches these two)
static uint32_t g_gw_verb;
// Arm (1) / disarm (0) the drop; the driver renews it every player update while Sora's guard window is live. Returns 1
// when the exe drops hits (TOTK_SORA_GUARD_DROP=1 and the sorahit site has run), 0 when the driver must refund instead.
SORA_API int sora_totk_guard_set(int on) {
    if (!g_guard_drop) return 0;
    atomic_store(&g_guard_stamp, sora_totk_updates());
    atomic_store(&g_guard_on, on ? 1 : 0);
    return atomic_load(&g_calls) ? 1 : 0;
}
// Hits dropped since the start (the driver compares it with the count it saw last) and the damage of the newest one.
SORA_API unsigned sora_totk_guard_blocks(int32_t *last_damage) {
    if (last_damage) *last_damage = atomic_load(&g_guard_last);
    return atomic_load(&g_guard_blocks);
}
static void guard_drop(Cpu *c, uint64_t lc) {
    uint64_t link = 0;
    if (!g_gw_left && !atomic_load_explicit(&g_guard_on, memory_order_acquire)) return;
    sora_totk_player(NULL, &link);
    if (!link || q64(lc + 0x18) != link || q64(q64(link + 0x228) + 0x2f8) != lc) return;
    if (!g_guard_seen_link) g_guard_seen_link = 1, rt_logf("[sora-guard] Link's Life update seen: lc 0x%llx\n", (unsigned long long)lc);
    if (g_gw_left) {   // after a drop: did TotK play its own hit reaction anyway?
        uint32_t v = actor_verb(link);
        if (v != g_gw_verb) rt_logf("[sora-guard] verb 0x%x -> 0x%x (%u Link Life updates after the drop)\n", g_gw_verb, v, GUARD_WATCH - g_gw_left + 1);
        g_gw_verb = v, g_gw_left--;
    }
    if (!atomic_load(&g_guard_on) || sora_totk_updates() - atomic_load(&g_guard_stamp) > GUARD_STALE_UPDATES) return;
    int32_t sum = (int32_t)q32(lc + 0x1a8), sum2 = (int32_t)q32(lc + 0x1230);
    if (sum <= 0 && sum2 <= 0) return;
    int32_t life = (int32_t)q32(q64(lc + 0x1830) + 8);
    Cpu save;
    memcpy(&save, c, offsetof(Cpu, tpidr));   // x0..x30, sp, pc, nzcv (as deliver)
    c->sp = ((c->sp - 0x400) & ~15ull) - 0x100;
    rt_call(c, FN_DMG_RESET, 1, lc);
    memcpy(c, &save, offsetof(Cpu, tpidr));
    atomic_store(&g_guard_last, sum > 0 ? sum : sum2);
    unsigned n = atomic_fetch_add(&g_guard_blocks, 1) + 1;
    g_gw_verb = actor_verb(link), g_gw_left = GUARD_WATCH;
    rt_logf("[sora-guard] dropped hit #%u on Link: pending %d (+%d), life %d kept, verb 0x%x, after the reset %d / %d\n", n,
            sum, sum2, life, g_gw_verb, (int32_t)q32(lc + 0x1a8), (int32_t)q32(lc + 0x1230));
}

// s320 chestabil (D:/SoraBotW/recon/s320/S320_HELPER_CHESTABIL.md): Legend of Kairi's "survive" clamp (its exe's
// linkpos.c survive_clamp, LOKPLAN R2) at this same site, right before Link's Life update takes the pending damage off:
// the driver arms a mask every player update (tools/sora/driver/sora_totk_chestabil.h ca_survive), bit 0 = Second
// Chance (a hit that would take Link from > 1 quarter heart to 0 leaves 1), bit 1 = Once More (at 1 quarter heart, a
// hit within a combo: < SV_GAP_MS after the hit before and <= SV_COMBO_MS from the combo's first hit, leaves 1), bit 2
// = any fatal hit leaves 1 (LoK's Mickey rescue: nothing in Tears arms it yet). KH2: both unlimited, no re-arm. The mask
// lapses SV_STALE_UPDATES player updates after the driver's last arm (a hot reload, no driver) = 0 = exactly as before.
// How (GUESS-free parts only): the pending hit is thrown away by the game's own reset (FN_DMG_RESET, as the guard drop
// above, VERIFIED s320 guard) and Link's life holder (the one sora_totk_link_set_life writes, VERIFIED: PlayerStatus + HUD
// follow) is set to 1 quarter heart. LoK instead shortened the damage to life - 1 so BotW's flinch still played; whether
// TotK's own hit reaction still plays after the reset is the guard's open question (GUESS: as the guard's drops).
#define SV_GAP_MS 1500
#define SV_COMBO_MS 3000
#define SV_STALE_UPDATES 3
static atomic_int g_surv_mask, g_surv_n, g_surv_what;
static atomic_uint g_surv_stamp;
// the driver, every player update: the abilities that may save Link now (0 = none)
SORA_API void sora_totk_survive_set(int mask) {
    atomic_store(&g_surv_stamp, sora_totk_updates());
    atomic_store(&g_surv_mask, mask);
}
// the saves done since the start; *what = the last one's kind (1 Second Chance, 2 Once More, 3 any fatal hit)
SORA_API int sora_totk_survive_count(int *what) {
    if (what) *what = atomic_load(&g_surv_what);
    return atomic_load(&g_surv_n);
}
static void survive_clamp(Cpu *c, uint64_t lc) {
    static uint64_t last_ms, chain_ms;   // (only Link's own Life update touches these)
    int mask = atomic_load_explicit(&g_surv_mask, memory_order_acquire);
    if (!mask || sora_totk_updates() - atomic_load(&g_surv_stamp) > SV_STALE_UPDATES) return;
    uint64_t link = 0;
    sora_totk_player(NULL, &link);
    if (!link || q64(lc + 0x18) != link || q64(q64(link + 0x228) + 0x2f8) != lc) return;
    int32_t sum = (int32_t)q32(lc + 0x1a8), sum2 = (int32_t)q32(lc + 0x1230), dmg = sum > 0 ? sum : sum2;
    if (dmg <= 0) return;
    uint64_t now = GetTickCount64();
    int chain = last_ms && now - last_ms < SV_GAP_MS && now - chain_ms <= SV_COMBO_MS;
    if (!chain) chain_ms = now;
    last_ms = now;
    uint64_t hv = q64(lc + 0x1830);
    if (!readable(hv + 8, 4)) return;
    int32_t left = *(volatile const int32_t *)(uintptr_t)(hv + 8);
    if (left < 1 || dmg < left) return;
    int what = left > 1 && (mask & 1) ? 1 : left == 1 && (mask & 2) && chain ? 2 : (mask & 4) ? 3 : 0;
    if (!what) return;
    Cpu save;
    memcpy(&save, c, offsetof(Cpu, tpidr));   // x0..x30, sp, pc, nzcv (as guard_drop)
    c->sp = ((c->sp - 0x400) & ~15ull) - 0x100;
    rt_call(c, FN_DMG_RESET, 1, lc);
    memcpy(c, &save, offsetof(Cpu, tpidr));
    __atomic_store_n((int32_t *)(uintptr_t)(hv + 8), 1, __ATOMIC_SEQ_CST);
    atomic_store(&g_surv_what, what);
    int n = atomic_fetch_add(&g_surv_n, 1) + 1;
    rt_logf("[sora-surv] %s (#%d): hit %d (+%d) on life %d -> 1 quarter heart left, the hit dropped (after the reset %d / %d)\n",
            what == 1 ? "Second Chance" : what == 2 ? "Once More" : "any fatal hit", n, sum, sum2, left,
            (int32_t)q32(lc + 0x1a8), (int32_t)q32(lc + 0x1230));
}

// s322 nofall (D:/SoraBotW/recon/s322/S322_HELPER_NOFALL.md): Legend of Kairi drops ALL of BotW's fall damage in Sora
// mode (sw-a41 linkpos.c fall_gather_hook / the addDamage override: "KH2 has no fall damage"); Tears does it at this same
// site, right before Link's Life update main+0x4400b0 applies the pending damage. What the game does (code read in the
// lifted main+0x300a30, the damage step, at main+0x301754..0x30179c and 0x3018b0..0x3018f8): a damage record of one
// path sets bit (1 << its info +0x14) in lc+0x122c and adds its damage into lc+0x1230 (an attack hit goes to the calc's
// sum lc+0x1a8); the Life update adds lc+0x1a8 + lc+0x1230 and zeroes both + lc+0x122c. s321 kh2glide's drops (logs
// sb/s321/kh2glide/runs g2 / g4 / g7): every touch-down fall hit was pending 0 (+16..18).
// The driver arms a type mask every player update (tools/sora/driver/sora_totk_nofall.h, key TOTK_SORA_NOFALL): when
// Link's pending damage is ONLY lc+0x1230 (sum lc+0x1a8 <= 0) and every bit of lc+0x122c is in the mask, the hit is
// thrown away by the game's own reset main+0x24e530 (VERIFIED s320 guard: the Life update then finds nothing). A mix (an
// attack hit or another type in the same update) is left to TotK (logged). The mask lapses NF_STALE_UPDATES player
// updates after the driver's last arm (no driver / a hot reload / the key off = 0 = exactly as before: returns at once).
// Every Link update with lc+0x1230 > 0 while armed and not dropped is logged with its type bits (how the fall bit was
// measured).
#define NF_STALE_UPDATES 3
static atomic_uint g_nf_mask, g_nf_stamp, g_nf_n;
static atomic_int g_nf_last;
// the driver, every player update: the lc+0x122c type bits that are fall damage (0 = off)
SORA_API void sora_totk_nofall_set(uint32_t mask) {
    atomic_store(&g_nf_stamp, sora_totk_updates());
    atomic_store(&g_nf_mask, mask);
}
// fall hits dropped since the start; *last_damage = the newest one's
SORA_API unsigned sora_totk_nofall_count(int32_t *last_damage) {
    if (last_damage) *last_damage = atomic_load(&g_nf_last);
    return atomic_load(&g_nf_n);
}
static void nofall_drop(Cpu *c, uint64_t lc) {
    uint32_t mask = atomic_load_explicit(&g_nf_mask, memory_order_acquire);
    if (!mask || sora_totk_updates() - atomic_load(&g_nf_stamp) > NF_STALE_UPDATES) return;
    int32_t sum2 = (int32_t)q32(lc + 0x1230);
    if (sum2 <= 0) return;
    uint64_t link = 0;
    sora_totk_player(NULL, &link);
    if (!link || q64(lc + 0x18) != link || q64(q64(link + 0x228) + 0x2f8) != lc) return;
    int32_t sum = (int32_t)q32(lc + 0x1a8);
    uint32_t bits = q32(lc + 0x122c), verb = actor_verb(link);
    int32_t life = (int32_t)q32(q64(lc + 0x1830) + 8);
    if (nf_decide(sum, sum2, bits, mask) != NF_DROP) {
        static uint32_t said_bits;   // (only Link's own Life update touches these two) a line when the types change or
        static unsigned said_at;     // 60 player updates passed: a burn / cold tick is not a line every update
        unsigned now = sora_totk_updates();
        if (bits == said_bits && now - said_at < 60) return;
        said_bits = bits, said_at = now;
        rt_logf("[sora-nofall] kept: Link pending %d (+%d) types 0x%x (fall mask 0x%x), life %d, verb 0x%x\n", sum, sum2,
                bits, mask, life, verb);
        return;
    }
    Cpu save;
    memcpy(&save, c, offsetof(Cpu, tpidr));   // x0..x30, sp, pc, nzcv (as guard_drop)
    c->sp = ((c->sp - 0x400) & ~15ull) - 0x100;
    rt_call(c, FN_DMG_RESET, 1, lc);
    memcpy(c, &save, offsetof(Cpu, tpidr));
    atomic_store(&g_nf_last, sum2);
    unsigned n = atomic_fetch_add(&g_nf_n, 1) + 1;
    rt_logf("[sora-nofall] dropped fall hit #%u on Link: +%d types 0x%x, life %d kept, verb 0x%x, after the reset %d / %d\n",
            n, sum2, bits, life, verb, (int32_t)q32(lc + 0x1a8), (int32_t)q32(lc + 0x1230));
}

// s322 hurtdef (D:/SoraBotW/recon/s322/S322_HELPER_HURTDEF.md): KH2's Defense on the damage Link TAKES, as Legend of
// Kairi's exe (sw-a41 runtime/linkpos.c linkpos_hurt_scale_set + hurt_scale in BotW's player addDamage hook): the driver
// (tools/sora/driver/sora_totk_def.h, LoK sora_levels.h sl_def_tick) sets the incoming percent every player update
// (Sora's level Def + shield Def + Defender vs the nearest enemy's KH2 Str, Damage Control); at this same site, right
// before Link's Life update main+0x4400b0 takes the pending damage off his life, Link's pending sums lc+0x1a8 (attack
// hits) and lc+0x1230 (non-attack damage, not a fall: type bit HS_FALL_BITS) become x pct %, rounded up, at least 1
// (runtime/sora_hurt_core.h hs_apply). Runs after the nofall / guard drops (nothing left to scale) and before the
// survive clamp (Second Chance sees the scaled hit, as LoK's order). The percent lapses HS_STALE_UPDATES player updates
// after the driver's last set (no driver / a hot reload / the keys off = 100 = returns at once, exactly as before).
#define HS_STALE_UPDATES 3
static atomic_int g_hs_pct = 100, g_hs_last_in, g_hs_last_out;
static atomic_uint g_hs_stamp, g_hs_n;
// the driver, every player update: Link's incoming damage percent (100 = as TotK deals it; 0..1000)
SORA_API void sora_totk_hurt_scale(int pct) {
    atomic_store(&g_hs_stamp, sora_totk_updates());
    atomic_store(&g_hs_pct, hs_clamp_pct(pct));
}
// hits scaled since the start; *in / *out = the newest one's pending damage before / after (both sums added)
SORA_API unsigned sora_totk_hurt_count(int32_t *in, int32_t *out) {
    if (in) *in = atomic_load(&g_hs_last_in);
    if (out) *out = atomic_load(&g_hs_last_out);
    return atomic_load(&g_hs_n);
}
static void hurt_scale(uint64_t lc) {
    int pct = atomic_load_explicit(&g_hs_pct, memory_order_acquire);
    if (pct == 100 || sora_totk_updates() - atomic_load(&g_hs_stamp) > HS_STALE_UPDATES) return;
    int32_t sum = (int32_t)q32(lc + 0x1a8), sum2 = (int32_t)q32(lc + 0x1230), out, out2;
    if (sum <= 0 && sum2 <= 0) return;
    uint64_t link = 0;
    sora_totk_player(NULL, &link);
    if (!link || q64(lc + 0x18) != link || q64(q64(link + 0x228) + 0x2f8) != lc) return;
    uint32_t bits = q32(lc + 0x122c);
    if (!hs_apply(sum, sum2, bits, pct, &out, &out2)) return;
    // (a compare-and-swap: a damage record added by another thread since the read keeps its own value, not lost)
    if (out != sum) InterlockedCompareExchange((volatile LONG *)(uintptr_t)(lc + 0x1a8), out, sum);
    if (out2 != sum2) InterlockedCompareExchange((volatile LONG *)(uintptr_t)(lc + 0x1230), out2, sum2);
    int32_t in_all = (sum > 0 ? sum : 0) + (sum2 > 0 ? sum2 : 0), out_all = (out > 0 ? out : 0) + (out2 > 0 ? out2 : 0);
    atomic_store(&g_hs_last_in, in_all), atomic_store(&g_hs_last_out, out_all);
    unsigned n = atomic_fetch_add(&g_hs_n, 1) + 1;
    rt_logf("[sora-hurtdef] hit #%u on Link: pending %d (+%d) types 0x%x -> %d (+%d) (x%d%%), life %d\n", n, sum, sum2, bits,
            (int32_t)q32(lc + 0x1a8), (int32_t)q32(lc + 0x1230), pct, (int32_t)q32(q64(lc + 0x1830) + 8));
}

// (s324 t013c icex3, D:/SoraBotW/recon/s324/S324_HELPER_T013C.md; rules in runtime/sora_icex3_core.h) Legend of Kairi's
// ice break with its frozen-hit bonus, TotK's way: after Sora's hits are added to an actor right before its Life update,
// a frozen condition unit of [lc+0x1908] that TotK's own frozen-update rule (ix_breaks) says these hit kinds break gets
// the FrozenBreak event (+0x28 |= 2), which the Life update right after reads to add (int)(FrozenBreakDamageRate x
// lc+0x1a8) - lc+0x1a8 itself (main+0x441144..0x441190), and the thaw request +0x24 |= 0x20 (the frozen update's own
// thaw next update; VERIFIED live s323 magicelem2). The condition update main+0x2ff5d0 clears every unit's +0x28 at its
// start each update (VERIFIED static), so the event lives for this Life update only. The driver arms it every player
// update (tools/sora/driver/sora_totk_magicelem.h, key TOTK_SORA_ME_ICEX3); it lapses IX_STALE_UPDATES player updates
// after the last arm (no driver / a hot reload / the key off = 0 = exactly as before: one load, nothing else).
#define IX_STALE_UPDATES 3
#define IX_MAX_UNITS 32
static atomic_int g_ix_on;
static atomic_uint g_ix_stamp, g_ix_n;
static atomic_int g_ix_last_sum, g_ix_last_extra;
// the driver, every player update: 1 = Sora's hits break TotK's ice with TotK's frozen-hit bonus (0 = off)
SORA_API void sora_totk_icex3_set(int on) {
    atomic_store(&g_ix_stamp, sora_totk_updates());
    atomic_store(&g_ix_on, on ? 1 : 0);
}
// ice breaks marked since the start; *sum / *extra = the newest one's pending damage and TotK's bonus for it (the
// Life update's own formula with the rate read from the ConditionParam when it has its own value, else -1)
SORA_API unsigned sora_totk_icex3_count(int32_t *sum, int32_t *extra) {
    if (sum) *sum = atomic_load(&g_ix_last_sum);
    if (extra) *extra = atomic_load(&g_ix_last_extra);
    return atomic_load(&g_ix_n);
}
static float qf(uint64_t a) {
    uint32_t v = q32(a);
    float f;
    memcpy(&f, &v, 4);
    return f;
}
static void icex3_mark(uint64_t lc, uint32_t kinds) {
    if (!atomic_load_explicit(&g_ix_on, memory_order_acquire) || sora_totk_updates() - atomic_load(&g_ix_stamp) > IX_STALE_UPDATES)
        return;
    if (!(kinds & IX_BREAK_KINDS)) return;
    uint64_t cond = q64(lc + 0x1908), units = cond ? q64(cond + 0x148) : 0;
    uint32_t n = cond ? q32(cond + 0x140) : 0;
    if (!units || !n || n > IX_MAX_UNITS || !readable(units, (uint64_t)n * 0x100)) return;
    for (uint32_t i = 0; i < n; i++)   // TotK broke ice itself this update: its Life update already adds the bonus
        if (q32(units + (uint64_t)i * 0x100 + 0x28) & 2u) return;
    uint32_t lc248 = q32(lc + 0x248);
    for (uint32_t i = 0; i < n; i++) {
        uint64_t u = units + (uint64_t)i * 0x100;
        IxUnit x = {q32(u + 0x24), q32(u + 0x28), q32(u + 0x2c), qf(u + 0x74), qf(u + 0x78), q32(u + 0x3c), q32(u + 0x44)};
        if (!ix_breaks(&x, kinds, lc248)) continue;
        InterlockedOr((volatile LONG *)(uintptr_t)(u + 0x28), 2);      // FrozenBreak: the Life update adds TotK's bonus
        InterlockedOr((volatile LONG *)(uintptr_t)(u + 0x24), 0x20);   // TotK's own thaw at its next frozen update
        int32_t sum = (int32_t)q32(lc + 0x1a8), extra = -1;
        uint64_t prm = q64(q64(cond + 0x20) + 0x150);
        float rate = -1.0f;
        if (prm && readable(prm + 0x5e0, 4) && readable(prm + 0x6aa, 1) && (*(const uint8_t *)(uintptr_t)(prm + 0x6aa) & 1))
            rate = qf(prm + 0x5e0), extra = ix_extra(rate, sum);   // (its own value; else inherited: TotK's getter walks it)
        atomic_store(&g_ix_last_sum, sum), atomic_store(&g_ix_last_extra, extra);
        unsigned k = atomic_fetch_add(&g_ix_n, 1) + 1;
        char rs[64];
        if (rate < 0) snprintf(rs, sizeof rs, "inherited (TotK's getter reads the parent param)");
        else snprintf(rs, sizeof rs, "%.2f -> +%d", (double)rate, extra);
        rt_logf("[sora-icex3] ice break #%u: actor 0x%llx unit %u (state %#x, forbid %.0f / %.0f): Sora's hit kinds %#x -> "
                "FrozenBreak event + thaw; pending %d, TotK's FrozenBreakDamageRate %s (TotK's Life update adds it)\n",
                k, (unsigned long long)q64(lc + 0x18), i, x.st2c, (double)x.forbid, (double)x.forbid_left, kinds, sum, rs);
        return;   // one ice per call (the exe marks the first breaking unit; TotK's own Life update reads any unit's event)
    }
}

// (s324 wake, D:/SoraBotW/recon/s324/S324_HELPER_WAKE.md) Waking a sleeping world actor (a tree, a sign: out of every
// calc job list, its +0x5b4 frozen, so a queued hit goes stale). The actor is a BaseProc: +0x24 state (4 calc, 5 asleep
// with reasons, 6 paused, 7..11 going away), +0x28 request word (bit 17 delete, 21 sleep, 22 wake, bits 11..16 sleep
// reasons). The game's own "clear sleep reasons" main+0x1b4884(proc, mask) (VERIFIED static: clears mask << 11; state 5
// with none left -> wake request + the BaseProcMgr state-update list; locks its recursive mutex mgr+0x3a0 off the manager's
// threads; the game calls it from inside calc jobs, e.g. main+0x63a590 from job main+0x1951660). The next state update
// (main+0x54cb00) runs onWake, sets state 4 and adds the jobs back. sora_totk_wake only queues; the sorahit hook (a guest
// job thread) makes the call. Never called = this hook does one atomic load more and nothing else.
#define FN_PROC_WAKE (MAIN + 0x1b4884)
#define WAKE_SLOTS 8
typedef struct {
    uint64_t actor;
    uint32_t id;
    atomic_int st;   // 0 free, 1 queued, 2 being done, 3 being filled
} Wake;
static Wake g_wq[WAKE_SLOTS];
static atomic_int g_wn;
// 1 = queued, 0 = nothing to do (awake, or no sleep reason), -1 = not live (id / going away / delete request),
// -2 = another non-calc state (6 paused etc., not handled), -3 = queue full. Any thread.
SORA_API int sora_totk_wake(uint64_t actor, uint32_t id) {
    if (!readable(actor + 0x10, 0x20) || q32(actor + 0x10) != id) return -1;
    uint32_t st = q32(actor + 0x24), fl = q32(actor + 0x28);
    if (st - 7u < 5u || (fl >> 17 & 1)) return -1;
    if (st == 4) return 0;
    if (st != 5) return -2;
    if (!((fl >> 11) & 0x3f) || (fl >> 22 & 1)) return 0;   // no reason left / a wake already requested
    for (int i = 0; i < WAKE_SLOTS; i++)   // already queued
        if (atomic_load(&g_wq[i].st) == 1 && g_wq[i].actor == actor && g_wq[i].id == id) return 1;
    for (int i = 0; i < WAKE_SLOTS; i++) {
        int exp = 0;
        if (!atomic_compare_exchange_strong(&g_wq[i].st, &exp, 3)) continue;
        g_wq[i].actor = actor, g_wq[i].id = id;
        atomic_fetch_add(&g_wn, 1);
        atomic_store_explicit(&g_wq[i].st, 1, memory_order_release);
        return 1;
    }
    return -3;
}
// TEST AID: the BaseProc words out[0] +0x24 state, [1] +0x28 flags, [2] +0x2c, [3] +0x444, [4] +0x3fc, [5] +0x5b4.
// 1 = read, 0 = not readable.
SORA_API int sora_totk_proc_words(uint64_t actor, uint32_t out[6]) {
    static const uint32_t off[6] = {0x24, 0x28, 0x2c, 0x444, 0x3fc, 0x5b4};
    if (!out || !readable(actor, 0x5b8)) return 0;
    for (int i = 0; i < 6; i++) out[i] = q32(actor + off[i]);
    return 1;
}
static void wake_run(Cpu *c) {
    for (int i = 0; i < WAKE_SLOTS; i++) {
        int exp = 1;
        if (!atomic_compare_exchange_strong(&g_wq[i].st, &exp, 2)) continue;
        uint64_t a = g_wq[i].actor;
        uint32_t id = g_wq[i].id;
        if (readable(a + 0x10, 0x20) && q32(a + 0x10) == id) {
            uint32_t st = q32(a + 0x24), fl = q32(a + 0x28), mask = (fl >> 11) & 0x3f;
            if (st == 5 && !(fl >> 17 & 1) && mask) {
                Cpu save;
                memcpy(&save, c, offsetof(Cpu, tpidr));   // x0..x30, sp, pc, nzcv (as deliver)
                c->sp = ((c->sp - 0x400) & ~15ull) - 0x100;
                uint64_t r = rt_call(c, FN_PROC_WAKE, 2, a, (uint64_t)mask);
                memcpy(c, &save, offsetof(Cpu, tpidr));
                rt_logf("[sora-wake] actor 0x%llx id %u state 5 flags 0x%x mask 0x%x -> %d (flags now 0x%x)\n",
                        (unsigned long long)a, id, fl, mask, (int)(r & 1), q32(a + 0x28));
            } else {
                rt_logf("[sora-wake] actor 0x%llx id %u: no call (state %u flags 0x%x)\n", (unsigned long long)a, id, st, fl);
            }
        }
        atomic_fetch_sub(&g_wn, 1);
        atomic_store_explicit(&g_wq[i].st, 0, memory_order_release);
    }
}

static void sora_hit_hook(Cpu *c) {
    unsigned seen = atomic_fetch_add_explicit(&g_calls, 1, memory_order_relaxed);
    if (!seen) {
        rt_logf("[sora-hit] first Life update: lc 0x%llx\n", (unsigned long long)c->x[0]);
        // (s320 rev3 N2) the mod off (set sora, TOTK_SORA=0) = no hits: this set switches itself off at its first call,
        // so from then on every actor's Life update runs the game's own code (mov x0, x24) and never calls the hook
        int sora = rt_patch_set("sora"), self = rt_patch_set("sorahit");
        if (sora >= 0 && !rt_patch_enabled(sora) && self >= 0) {
            rt_patch_switch(self, 0);
            rt_logf("[sora-hit] off: the set sora is off (TOTK_SORA=0), so sorahit is too\n");
            return;
        }
    }
    if (g_w_lc && g_w_lc == c->x[0]) watch_after(c->x[0]);
    nofall_drop(c, c->x[0]);   // (s322 nofall: Sora takes no fall damage, as LoK; mask 0 = returns at once, as before)
    if (g_guard_drop) guard_drop(c, c->x[0]);
    hurt_scale(c->x[0]);   // (s322 hurtdef: KH2 Defense on Link's incoming damage, LoK; pct 100 = returns at once, as before)
    survive_clamp(c, c->x[0]);   // (s320 chestabil: Second Chance / Once More; mask 0 = returns at once, as before)
    if (atomic_load_explicit(&g_wn, memory_order_acquire)) wake_run(c);   // (s324 wake: nothing queued = skipped)
    if (!atomic_load_explicit(&g_n, memory_order_acquire)) return;
    uint64_t lc = c->x[0], actor = q64(lc + 0x18), comps = actor ? q64(actor + 0x228) : 0;
    if (!comps || q64(comps + 0x2f8) != lc) return;
    if (g_diag) {   // TOTK_SORA_HIT_DIAG=1: name the first actors whose damage step runs while a hit waits
        static uint64_t seen_a[24];
        static int n_seen;
        int known = 0;
        for (int i = 0; i < n_seen; i++) known |= seen_a[i] == actor;
        if (!known && n_seen < 24) {
            seen_a[n_seen++] = actor;
            char nm[48] = "";
            uint64_t s = q64(actor + 0x218);
            for (int i = 0; i < 47 && readable(s + i, 1); i++) {
                char ch = *(const char *)(uintptr_t)(s + i);
                if (ch < 32 || ch > 126) break;
                nm[i] = ch;
            }
            rt_logf("[sora-hit] step runs: %s actor 0x%llx lc 0x%llx\n", nm, (unsigned long long)actor,
                    (unsigned long long)lc);
        }
    }
    Hit mine[QUEUE];
    int got = 0, stale = 0;
    unsigned now = sora_totk_updates();
    AcquireSRWLockExclusive(&g_lock);
    int n = atomic_load(&g_n), k = 0;
    for (int i = 0; i < n; i++) {
        if (now - g_q[i].stamp > KEEP_UPDATES) {
            stale++;   // (s320 rev3 N1) its target's Life update never came within KEEP_UPDATES: dropped here too, so an
                       // old hit is neither delivered late nor keeps every actor's update on this lock path
        } else if (g_q[i].actor == actor) {
            if (q32(actor + 0x10) == g_q[i].id) mine[got++] = g_q[i];
        } else {
            g_q[k++] = g_q[i];
        }
    }
    atomic_store(&g_n, k);
    ReleaseSRWLockExclusive(&g_lock);
    if (stale && g_diag) rt_logf("[sora-hit] dropped %d stale hit(s) (older than %d player updates)\n", stale, KEEP_UPDATES);
    if (got && g_hitlog)   // follow this actor's next Life updates (watch_after)
        g_w_life = (int32_t)q32(q64(lc + 0x1830) + 8), g_w_verb = actor_verb(actor), g_w_left = WATCH_UPDATES, g_w_lc = lc;
    for (int i = 0; i < got; i++) deliver(c, lc, &mine[i]);
    if (got && atomic_load_explicit(&g_ix_on, memory_order_acquire)) {   // (s324 t013c icex3: off = skipped, as before)
        uint32_t kinds = 0;
        for (int i = 0; i < got; i++) kinds |= 1u << mine[i].type;
        icex3_mark(lc, kinds);
    }
    if (got && atomic_load_explicit(&g_fon, memory_order_acquire)) {   // (s324 sorafull: keep it in full calc a while)
        for (int i = 0; i < FULL_SLOTS; i++)
            if (atomic_load(&g_fa[i]) == actor) { full_mark(actor, now + FULL_KEEP); break; }
    }
}

__attribute__((constructor)) static void sora_hit_register(void) {
    if (rt_game_version != 143) return;
    char v[4] = "";
    g_diag = GetEnvironmentVariableA("TOTK_SORA_HIT_DIAG", v, sizeof v) && v[0] == '1';
    if (GetEnvironmentVariableA("TOTK_SORA_HIT_REQ", v, sizeof v) && v[0] == '0') g_req = 0;
    if (GetEnvironmentVariableA("TOTK_SORA_HIT_LISTENER", v, sizeof v) && v[0] == '0') g_listener = 0;
    g_hitlog = GetEnvironmentVariableA("TOTK_SORA_HIT_LOG", v, sizeof v) && v[0] == '1';
    g_guard_drop = !(GetEnvironmentVariableA("TOTK_SORA_GUARD_DROP", v, sizeof v) && v[0] == '0');   // default ON since s320 (check PASS)
    if (g_guard_drop) rt_logf("[sora-guard] TOTK_SORA_GUARD_DROP=1: a guarded hit on Link is dropped before his Life update\n");
    rt_register_host(HOST_SORA_HIT, sora_hit_hook);
    rt_register_host(HOST_SORA_FULL, sora_full_hook);
}

#endif
