// Host test of tools/sora/driver/sora_totk_target.h's KH2 target rules after they started compiling LoK's own (sw-a41
// runtime/sora_target_core.h, s321 share7), no game. Two parts:
//  1. DIFFERENTIAL: the pinned pre-share code (target_old_s321.inc, sora-totk d9363ce, names renamed) and today's
//     header (its host part: SORA_TGT_HOST) side by side on random worlds: random target clouds (duplicate actors,
//     twins, centres at 0 cm, 0 - 80 m away, above / below, numbers on the rules' edges), the 9 ptya tables of
//     sora_params*.h (a Drive Form's bake swaps g_ptya) + made-up tables, random motions + frame triggers + clocks on
//     kh_turn_lock's window edges. Ops: target_auto / target_of / target_surface / target_lock / target_switch /
//     ptya_select_t (the pick with the playing motion) / turn_window_deg / turn_to_lock / turn_to_lock_once /
//     lock_auto_tick / lock_press. Every return, the facing (bits), the lock block and EVERY call out (the eligibility
//     hook: arguments + results, in order) must be the same;
//  2. the glue check: today's sora_totk_target.h (read in at compile time with #embed) still holds the driver lines that
//     part 1 cannot run (tgc_eligible = tgt_eligible, tgt_select's call).
// The old ptya_select_t took the eligibility + pick as callbacks: given the same logged hook and sora_totk_combo.h's
// ptya_pick (cbc_pick over PTYA / NPTYA with S.motion), as tgt_select passed them.
// Build + run: sh tools/sora/driver/tgtcore_test.sh [out dir] [scenarios] [steps]
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wunused-variable"
#pragma clang diagnostic ignored "-Wc23-extensions"

static int fails, runs;
#define CHECK(c) do { runs++; if (!(c)) { fails++; printf("  FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

#include "sora_params.h"
#include "sora_params_valor.h"
#include "sora_params_wisdom.h"
#include "sora_params_limit.h"
#include "sora_params_master.h"
#include "sora_params_final.h"
#include "sora_params_roxas.h"
#include "sora_params_mickey.h"
#include "sora_params_anti.h"

// ---------------------------------------------------------------- the world both sides see (stubs, = the driver's names)
static const KhPtya *g_ptya = kh_ptya;
static int g_nptya = (int)(sizeof kh_ptya / sizeof *kh_ptya);
#define NPTYA g_nptya
#define PTYA g_ptya
static struct { int motion; } S;
static int64_t g_log[16384];
static int g_nlog;
static void lg(int64_t a, int64_t b, int64_t c) {
    if (g_nlog + 3 <= (int)(sizeof g_log / sizeof *g_log)) g_log[g_nlog++] = a, g_log[g_nlog++] = b, g_log[g_nlog++] = c;
}
#include "sora_combo_core.h"
static int cbc_lim(int which) { abort(); }
static bool cbc_ability_ok(const KhPtya *e) { abort(); }
static bool cbc_no_finisher(void) { abort(); }
static const KhPtya *ptya_pick(const bool *marks) { return cbc_pick(PTYA, NPTYA, marks, S.motion); }   // (= sora_totk_combo.h)
static uint32_t w_elig_seed;
static long n_elig;
static bool tgc_eligible(const KhPtya *e, uint32_t bits, bool air) {   // (stands in for tgt_eligible; logged)
    uint32_t h = (uint32_t)(e - g_ptya) * 2654435761u ^ bits * 40503u ^ (air ? 0x9e37u : 0) ^ w_elig_seed;
    h ^= h >> 15, h *= 2246822519u, h ^= h >> 13;
    bool r = air == ((e->flag & PTYA_AIR) != 0) ? h % 5 != 0 : h % 9 == 0;
    lg(20, e - g_ptya, r), n_elig++;
    return r;
}

// ---------------------------------------------------------------- side 1: today's header (host part) + LoK's core
#define SORA_TGT_HOST
#include "sora_totk_target.h"

// ---------------------------------------------------------------- side 0: the pinned pre-share code, renamed
#define Target O_Target
#define tgt_wrap o_tgt_wrap
#define target_of o_target_of
#define target_auto o_target_auto
#define target_surface o_target_surface
#define target_lock o_target_lock
#define target_switch o_target_switch
#define ptya_in_range o_ptya_in_range
#define TgtEligible O_TgtEligible
#define TgtPick O_TgtPick
#define ptya_mark_target o_ptya_mark_target
#define ptya_select_t o_ptya_select_t
#define turn_window_deg o_turn_window_deg
#define turn_to_lock o_turn_to_lock
#define turn_to_lock_once o_turn_to_lock_once
#define TgtLock O_TgtLock
#define lock_auto_tick o_lock_auto_tick
#define lock_press o_lock_press
#include "target_old_s321.inc"
#undef Target
#undef tgt_wrap
#undef target_of
#undef target_auto
#undef target_surface
#undef target_lock
#undef target_switch
#undef ptya_in_range
#undef TgtEligible
#undef TgtPick
#undef ptya_mark_target
#undef ptya_select_t
#undef turn_window_deg
#undef turn_to_lock
#undef turn_to_lock_once
#undef TgtLock
#undef lock_auto_tick
#undef lock_press

static const char *const GLUE_LINES[] = {
    "#include \"sora_target_core.h\"",
    "static bool tgc_eligible(const KhPtya *e, uint32_t bits, bool air) { return tgt_eligible(e, bits, air); }",
    "const KhPtya *e = ptya_select_t(NPTYA, PTYA, bits, air, g_tg, g_ntg, lock, S.face, S.motion);",
};
static const char HDR[] = {
#embed "sora_totk_target.h"
    , 0};

// ---------------------------------------------------------------- part 1: the differential
static uint64_t g_rng = 0x7ea27c0b0ull;
static uint32_t rr(void) { g_rng ^= g_rng << 13, g_rng ^= g_rng >> 7, g_rng ^= g_rng << 17; return (uint32_t)(g_rng >> 11); }
static int ri(int lo, int hi) { return lo + (int)(rr() % (uint32_t)(hi - lo + 1)); }
static float rf(float lo, float hi) { return lo + (hi - lo) * (float)(rr() % 1000001) / 1000000.0f; }
static const struct { const KhPtya *t; int n; } TABS[] = {
    {kh_ptya, (int)(sizeof kh_ptya / sizeof *kh_ptya)}, {valor_ptya, VALOR_PTYA_N}, {wisdom_ptya, WISDOM_PTYA_N}, {limit_ptya, LIMIT_PTYA_N},
    {master_ptya, MASTER_PTYA_N}, {final_ptya, FINAL_PTYA_N}, {roxas_ptya, ROXAS_PTYA_N}, {mickey_ptya, MICKEY_PTYA_N}, {anti_ptya, ANTI_PTYA_N},
};
#define NKT ((int)(sizeof kh_turn_lock / sizeof *kh_turn_lock))
static KhPtya g_fake[64];
static Target TN[64];
static O_Target TO[64];
static int w_n;
static uint8_t w_ft[4][32];
static int w_nft[4];
static int g_bad;
static long n_ops[11], n_t1, n_t2, n_t3, n_dflt, n_none, n_turned, n_once, n_in, n_locks, n_rel, n_auto_hit;
static int64_t L0[16384];
static int nL0;
static void begin(void) { g_nlog = 0; }
static void mid(void) { memcpy(L0, g_log, sizeof(int64_t) * (size_t)g_nlog), nL0 = g_nlog; }
static void cmp(bool same, int sc, int step, const char *what) {
    bool ok = same && nL0 == g_nlog && !memcmp(L0, g_log, sizeof(int64_t) * (size_t)g_nlog);
    if (!ok && g_bad++ < 12) printf("  MISMATCH scenario %d step %d (%s): ret %s, calls out %d vs %d\n", sc, step, what, same ? "same" : "DIFFER", nL0, g_nlog);
    runs++, fails += !ok;
}
static int ixn(const Target *p) { return p ? (int)(p - TN) : -1; }
static int ixo(const O_Target *p) { return p ? (int)(p - TO) : -1; }
static void put(int i, const Target *t) {
    TN[i] = *t;
    O_Target o;
    memset(&o, 0, sizeof o);
    o.actor = t->actor, o.id = t->id, o.d[0] = t->d[0], o.d[1] = t->d[1], o.dy = t->dy, o.hd = t->hd, o.radius = t->radius;
    o.height = t->height, o.life = t->life;
    TO[i] = o;
}
static void gen_target(Target *t) {   // (Tears' targets: never big / air / duel)
    memset(t, 0, sizeof *t);
    t->actor = rr() % 6 == 0 ? (uint64_t)ri(1, 8) : (uint64_t)ri(1, 90) + (rr() % 8 == 0 ? 0x7FF6000000000000ull : 0);
    t->id = rr();
    float ang = rf(-3.3f, 3.3f), hd;
    int k = ri(0, 9);
    hd = k == 0 ? 0 : k <= 2 ? rf(0, 80) : k <= 6 ? rf(40, 450) : k <= 8 ? rf(300, 2600) : rf(2000, 8000);
    t->hd = hd, t->d[0] = sinf(ang) * hd, t->d[1] = cosf(ang) * hd;
    if (rr() % 25 == 0) t->hd = rf(0, 500);
    t->dy = rr() % 10 == 0 ? rf(-900, 400) : rf(-400, 120);
    t->radius = rr() % 4 == 0 ? rf(0, 400) : rf(30, 70), t->height = rr() % 4 == 0 ? rf(0, 300) : rf(40, 100);
    t->life = ri(-1, 300);
    if (rr() % 4 == 0) {   // (edges: a number exactly on a rule's boundary)
        const KhPtya *e = &g_ptya[ri(0, g_nptya - 1)];
        t->radius = (float)ri(30, 70), t->height = (float)ri(20, 100);
        switch (ri(0, 9)) {
        case 8: hd = t->radius + KH_AUTO_RANGE; break;
        case 0: t->dy = KH_AUTO_MAX_H + t->height; break;
        case 1: t->dy = KH_AUTO_MIN_H - t->height; break;
        case 2: t->dy = (e->flag & PTYA_LOW_MINUS) ? e->low - t->height : e->low + t->height; break;
        case 3: t->dy = ((e->flag & PTYA_HIGH_PLUS) ? e->high + t->height : e->high - t->height) - ((e->flag & PTYA_JUMP_HIGH) ? KH_JUMP_H : 0); break;
        case 4: hd = KH_TURN_MIN_DIST; break;
        case 5: hd = t->radius + e->far_; break;
        case 6: hd = t->radius + e->near_; break;
        case 7: hd = KH_LOCK_RANGE + t->radius; t->dy = -KH_SORA_PART_H; break;
        default: hd = t->radius + (float)ri(0, 400); break;
        }
        t->hd = hd, t->d[0] = sinf(ang) * hd, t->d[1] = cosf(ang) * hd;
    }
}
static void scenario_world(int sc) {
    int tb = sc % 4 == 3 ? -1 : ri(0, 8);
    if (tb < 0) {
        int n = rr() % 3 == 0 ? 64 : ri(1, 64);   // (64: the cap's edge)
        for (int i = 0; i < n; i++) {
            KhPtya *e = &g_fake[i];
            *e = kh_ptya[ri(0, (int)(sizeof kh_ptya / sizeof *kh_ptya) - 1)];
            if (rr() % 2) e->id = (uint8_t)(rr() % 3 ? ri(0, 12) : ri(0, 60));
            if (rr() % 2) e->type = (uint8_t)ri(0, 4);
            e->sub = (int8_t)ri(-2, 12);
            if (rr() % 2) e->flag = rr() & 0x1f;
            if (rr() % 3 == 0) e->motion = (uint16_t)ri(0, 300);
            if (rr() % 2) e->near_ = rr() % 3 ? 0 : rf(-50, 300), e->far_ = rf(-50, 900);
            if (rr() % 2) e->low = rf(-300, 200), e->high = rf(-700, 50);
            if (rr() % 2) e->inner_min = rf(-1.2f, 1), e->inner_max = rf(-0.5f, 1.2f);
            if (rr() % 3 == 0) e->jump = rr() % 2 ? 0 : rf(-5, 60);
        }
        g_ptya = g_fake, g_nptya = n;
    } else g_ptya = TABS[tb].t, g_nptya = TABS[tb].n;
    w_elig_seed = rr();
    w_n = rr() % 10 == 0 ? 0 : ri(1, rr() % 3 ? 12 : 32);
    for (int i = 0; i < w_n; i++) {
        Target t;
        gen_target(&t);
        if (i && rr() % 30 == 0) t.actor = TN[ri(0, i - 1)].actor;
        if (i && rr() % 8 == 0) {
            uint64_t a = t.actor;
            t = TN[ri(0, i - 1)], t.actor = a;
        } else if (i && rr() % 8 == 0) {
            const Target *o = &TN[ri(0, i - 1)];
            float ang = atan2f(o->d[0], o->d[1]) + TGT_PI + (rr() % 2 ? 0 : rf(-0.003f, 0.003f));
            t.d[0] = sinf(ang) * t.hd, t.d[1] = cosf(ang) * t.hd;
        }
        put(i, &t);
    }
    for (int k = 0; k < 4; k++) {
        w_nft[k] = ri(0, 4);
        for (int j = 0; j < 4; j++) {
            uint16_t fr = (uint16_t)(rr() % 3 ? 0 : ri(1, 30));
            int16_t p1 = (int16_t)(rr() % 3 == 0 ? ri(-20, 0) : rr() % 2 ? 360 : ri(1, 400));
            memcpy(w_ft[k] + j * 8, &fr, 2), w_ft[k][j * 8 + 2] = (uint8_t)(rr() % 2 ? 21 : ri(0, 40)), w_ft[k][j * 8 + 3] = 0;
            memcpy(w_ft[k] + j * 8 + 4, &p1, 2), w_ft[k][j * 8 + 6] = w_ft[k][j * 8 + 7] = 0;
        }
    }
}
static uint32_t rbits(void) {
    uint32_t b = rr() % 2 ? RB_TURN_TO_LOCK : 0;
    if (rr() % 3 == 0) b |= RB_KEEP_KINETICS;
    if (rr() % 3 == 0) b |= rr() & ~(RB_TURN_TO_LOCK | RB_KEEP_KINETICS);
    return b;
}
static const Target *rlock_n(int *ix) {   // the block's target: none, or one of the list
    *ix = w_n && rr() % 4 ? ri(0, w_n - 1) : -1;
    return *ix >= 0 ? &TN[*ix] : NULL;
}
static void slot_clock(int *slot, float *clock) {   // a slot of kh_turn_lock (or not) and a clock on its window's edges
    int k = ri(0, NKT - 1);
    *slot = rr() % 5 ? kh_turn_lock[k].slot : ri(0, 900);
    int c = ri(0, 5);
    *clock = c == 0 ? kh_turn_lock[k].start : c == 1 ? kh_turn_lock[k].end : c == 2 ? kh_turn_lock[k].end + 1.0f : c == 3 ? kh_turn_lock[k].end + rf(0.5f, 1.5f)
           : c == 4 ? (float)ri(0, 50) : rf(0, 60);
}
static void differential(int scenarios, int steps) {
    TgtLock Ln = {0};
    O_TgtLock Lo = {0};
    for (int sc = 0; sc < scenarios; sc++) {
        scenario_world(sc);
        memset(&Ln, 0, sizeof Ln), memset(&Lo, 0, sizeof Lo);
        S.motion = -1;
        for (int st = 0; st < steps; st++) {
            if (rr() % 8 == 0) S.motion = rr() % 3 && g_nptya ? g_ptya[ri(0, g_nptya - 1)].motion : -1;
            if (rr() % 40 == 0 && w_n) {
                int i = ri(0, w_n - 1);
                Target t;
                gen_target(&t);
                t.actor = TN[i].actor;
                put(i, &t);
            }
            float face = rr() % 30 == 0 ? (rr() % 2 ? TGT_PI : -TGT_PI) + rf(-0.002f, 0.002f) : rf(-3.3f, 3.3f);
            int op = ri(0, 10);
            n_ops[op]++;
            if (op == 0) {
                float range = rr() % 2 ? KH_AUTO_RANGE : rf(0, 1500);
                int n = rr() % 8 == 0 ? 0 : w_n;
                begin();
                int r0 = ixo(o_target_auto(TO, n, face, range));
                mid();
                begin();
                int r1 = ixn(target_auto(TN, n, face, range));
                cmp(r0 == r1, sc, st, "target_auto");
                n_auto_hit += r1 >= 0;
            } else if (op == 1) {
                uint64_t act = w_n && rr() % 4 ? TN[ri(0, w_n - 1)].actor : (uint64_t)ri(0, 100);
                int i = w_n ? ri(0, w_n - 1) : 0;
                begin();
                int r0 = ixo(o_target_of(TO, w_n, act));
                float f0 = w_n ? o_target_surface(&TO[i]) : 0, w0 = o_tgt_wrap(face * 3);
                mid();
                begin();
                int r1 = ixn(target_of(TN, w_n, act));
                float f1 = w_n ? target_surface(&TN[i]) : 0, w1 = tgt_wrap(face * 3);
                cmp(r0 == r1 && !memcmp(&f0, &f1, 4) && !memcmp(&w0, &w1, 4), sc, st, "target_of / target_surface / tgt_wrap");
            } else if (op == 2) {
                begin();
                int r0 = ixo(o_target_lock(TO, w_n));
                mid();
                begin();
                int r1 = ixn(target_lock(TN, w_n));
                cmp(r0 == r1, sc, st, "target_lock");
            } else if (op == 3) {
                if (!w_n) continue;
                int c = ri(0, w_n - 1);
                float sign = rr() % 2 ? 1.0f : -1.0f;
                begin();
                int r0 = ixo(o_target_switch(TO, w_n, &TO[c], sign));
                mid();
                begin();
                int r1 = ixn(target_switch(TN, w_n, &TN[c], sign));
                cmp(r0 == r1, sc, st, "target_switch");
            } else if (op <= 5) {
                uint32_t bits = rbits();
                bool air = rr() % 3 == 0;
                int li, n = rr() % 8 == 0 ? 0 : w_n;
                const Target *lk = rlock_n(&li);
                begin();
                const KhPtya *e0 = o_ptya_select_t(NPTYA, PTYA, bits, air, TO, n, li >= 0 ? &TO[li] : NULL, face, tgc_eligible, ptya_pick);
                mid();
                begin();
                const KhPtya *e1 = ptya_select_t(NPTYA, PTYA, bits, air, TN, n, lk, face, S.motion);
                cmp(e0 == e1, sc, st, "ptya_select_t");
                if (!e1) n_none++;
                else if (e1->type == PTYA_LOCK) n_t1++;
                else if (e1->type == PTYA_ENEMY) n_t2++;
                else if (e1->type == PTYA_ALWAYS) n_t3++;
                else n_dflt++;
            } else if (op == 6) {
                int slot, d0 = ri(0, 99), d1 = d0;
                float clock;
                slot_clock(&slot, &clock);
                begin();
                bool r0 = o_turn_window_deg(slot, clock, &d0);
                mid();
                begin();
                bool r1 = turn_window_deg(slot, clock, &d1);
                cmp(r0 == r1 && d0 == d1, sc, st, "turn_window_deg");
                n_in += r1;
            } else if (op == 7) {
                int slot, li;
                float clock, kh = rr() % 2 ? 1.0f : rf(0, 4), f0 = face, f1 = face;
                slot_clock(&slot, &clock);
                const Target *lk = rlock_n(&li);
                uint32_t bits = rbits();
                begin();
                bool r0 = o_turn_to_lock(&f0, bits, slot, clock, kh, li >= 0 ? &TO[li] : NULL);
                mid();
                begin();
                bool r1 = turn_to_lock(&f1, bits, slot, clock, kh, lk);
                cmp(r0 == r1 && !memcmp(&f0, &f1, 4), sc, st, "turn_to_lock");
                n_turned += r1 && f1 != face;
            } else if (op == 8) {
                int k = ri(0, 3), li;
                const Target *lk = rlock_n(&li);
                const uint8_t *ft = rr() % 12 == 0 ? NULL : w_ft[k];
                float f0 = face, f1 = face;
                begin();
                bool r0 = o_turn_to_lock_once(&f0, ft, w_nft[k], li >= 0 ? &TO[li] : NULL);
                mid();
                begin();
                bool r1 = turn_to_lock_once(&f1, ft, w_nft[k], lk);
                cmp(r0 == r1 && !memcmp(&f0, &f1, 4), sc, st, "turn_to_lock_once");
                n_once += r1;
            } else {   // the lock block: the AUTO tick (the hold, gone targets, a lock past 1500) or ZL
                if (rr() % 12 == 0) {   // (the block as another route left it)
                    int i = w_n ? ri(0, w_n - 1) : 0;
                    Ln.actor = Lo.actor = rr() % 3 == 0 || !w_n ? (rr() % 2 ? 0x5555 : 0) : TN[i].actor;
                    Ln.id = Lo.id = rr(), Ln.locked = Lo.locked = rr() % 3 == 0, Ln.timer = Lo.timer = rr() % 3 == 0 ? rf(0, 70) : 0;
                }
                bool was = Ln.locked;
                if (op == 9 || rr() % 4) {
                    float kh = rr() % 2 ? 1.0f : rf(0, 4);
                    bool in_window = rr() % 3 == 0;
                    begin();
                    bool r0 = o_lock_auto_tick(&Lo, TO, w_n, kh, in_window, face);
                    mid();
                    begin();
                    bool r1 = lock_auto_tick(&Ln, TN, w_n, kh, in_window, face);
                    cmp(r0 == r1 && Lo.actor == Ln.actor && Lo.id == Ln.id && !memcmp(&Lo.timer, &Ln.timer, 4) && Lo.locked == Ln.locked, sc, st, "lock_auto_tick");
                } else {
                    begin();
                    int r0 = ixo(o_lock_press(&Lo, TO, w_n));
                    mid();
                    begin();
                    int r1 = ixn(lock_press(&Ln, TN, w_n));
                    cmp(r0 == r1 && Lo.actor == Ln.actor && Lo.id == Ln.id && !memcmp(&Lo.timer, &Ln.timer, 4) && Lo.locked == Ln.locked, sc, st, "lock_press");
                }
                n_locks += !was && Ln.locked, n_rel += was && !Ln.locked;
            }
        }
    }
    printf("  differential: %d scenarios x %d steps: auto %ld (%ld found), of/surface/wrap %ld, lock %ld, switch %ld, select %ld (Type 1 %ld, "
           "Type 2 %ld, Type 3 %ld, default %ld, none %ld), window %ld (%ld in), turn_to_lock %ld (%ld turned), once %ld (%ld turned), "
           "lock block %ld (%ld locks, %ld releases), %ld eligibility calls; %d mismatches\n",
           scenarios, steps, n_ops[0], n_auto_hit, n_ops[1], n_ops[2], n_ops[3], n_ops[4] + n_ops[5], n_t1, n_t2, n_t3, n_dflt, n_none, n_ops[6], n_in,
           n_ops[7], n_turned, n_ops[8], n_once, n_ops[9] + n_ops[10], n_locks, n_rel, n_elig, g_bad);
    CHECK(n_t1 > scenarios / 4 && n_t2 > scenarios / 4 && n_t3 > scenarios && n_turned > scenarios && n_once > scenarios / 4 &&
          n_locks > scenarios / 4 && n_rel > scenarios / 4 && n_in > scenarios);
}

// ---------------------------------------------------------------- part 2
static void glue_check(void) {
    int miss = 0;
    for (size_t i = 0; i < sizeof GLUE_LINES / sizeof *GLUE_LINES; i++)
        if (!strstr(HDR, GLUE_LINES[i])) miss++, printf("  FAIL glue: sora_totk_target.h no longer has: %s\n", GLUE_LINES[i]);
    runs++, fails += miss != 0;
    int all = (int)(sizeof GLUE_LINES / sizeof *GLUE_LINES);
    printf("  glue: %d of %d driver lines found in today's sora_totk_target.h\n", all - miss, all);
}

int main(int argc, char **argv) {
    differential(argc > 1 ? atoi(argv[1]) : 400, argc > 2 ? atoi(argv[2]) : 600);
    glue_check();
    printf("tgtcore_test: %d/%d passed\n", runs - fails, runs);
    return fails ? 1 : 0;
}
