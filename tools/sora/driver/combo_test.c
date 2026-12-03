// Host test of tools/sora/driver/sora_totk_combo.h's KH2 combo rules after they started compiling LoK's own (sw-a41
// runtime/sora_combo_core.h, s321 share6), no game. Two parts:
//  1. DIFFERENTIAL: the pinned pre-share code (combo_old_s321.inc, sora-totk 9961521, names renamed) and today's side by
//     side on random worlds: the 9 ptya tables of sora_params*.h (base Sora's is Tears' own; the forms' stand in for a
//     Drive Form's body_<form>.json swap) + made-up tables (shared motions, Subs that point nowhere), random combo limits
//     (the combo_lim hooks), Combo Master (flag / hook), the ability hook, base table or a form's; random presses (the
//     gate, then the pick plays) and direct calls (finisher_ok, combo_over, ptya_eligible, ptya_index, ptya_pick,
//     ptya_select, hit_slot). Every return, A (d74, d75, hit), S.motion and EVERY call out (combo_lim, the Combo Master
//     hook, the ability hook: arguments + results, in order) must be the same;
//  2. the glue check: today's sora_totk_combo.h (read in at compile time with #embed) still holds the mirrored lines.
// combo_over / ptya_index / ptya_pick (s321 share7) have no forward in today's header (nothing calls them): the old ones are compared with the
// core's cbc_combo_over / cbc_index / cbc_pick.
// Build + run: sh tools/sora/driver/combo_test.sh [out dir] [scenarios] [steps]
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

// ---------------------------------------------------------------- the world both sides see (stubs, = sora_totk_combo.h)
#define PTYA_MAX 64
static const KhPtya *g_ptya = kh_ptya;
static int g_nptya = (int)(sizeof kh_ptya / sizeof *kh_ptya);
#define NPTYA g_nptya
#define PTYA g_ptya
static struct { int special, d74, d75; bool hit, air; } A;
static struct { int motion; } S;
static int g_combo_master;
static int w_lim[3], w_cm_hook = -1;   // (-1: no Combo Master hook)
static uint8_t w_ab[64];                 // ability hook: entry index -> ok (by the entry's ability value)
static bool w_ab_hook;
static int64_t g_log[4096];
static int g_nlog;
static void lg(int64_t a, int64_t b, int64_t c) {
    if (g_nlog + 3 <= (int)(sizeof g_log / sizeof *g_log)) g_log[g_nlog++] = a, g_log[g_nlog++] = b, g_log[g_nlog++] = c;
}
static int combo_lim(int which) { int r = w_lim[which]; lg(1, which, r); return r; }   // (stands in for the form / abilities / Keyblade hooks)
#define F_COMBO_GROUND combo_lim(0)
#define F_COMBO_AIR combo_lim(1)
#define F_COMBO_FINISHERS combo_lim(2)
static bool cm_hook(void) { lg(2, 0, w_cm_hook); return w_cm_hook > 0; }
static bool ab_hook(const KhPtya *e) { bool r = w_ab[e->ability % 64] != 0; lg(3, e->ability, r); return r; }
static bool (*g_combo_master_hook)(void);
static bool (*g_ptya_ab_hook)(const KhPtya *e);
static int g_nhslots;

// one hit-slot table (the core's type); the old side reads it through its own type (the same layout)
#include "sora_combo_core.h"
static HitSlot T_hslots[64];

// ---------------------------------------------------------------- side 0: the pinned pre-share code, renamed
#define HitWin O_HitWin
#define HitSlot O_HitSlot
#define finisher_ok o_finisher_ok
#define combo_over o_combo_over
#define ptya_eligible o_ptya_eligible
#define ptya_index o_ptya_index
#define ptya_pick o_ptya_pick
#define ptya_select o_ptya_select
#define combo_gate o_combo_gate
#define hit_slot o_hit_slot
#define g_hslots ((O_HitSlot *)T_hslots)
#include "combo_old_s321.inc"
#undef HitWin
#undef HitSlot
#undef finisher_ok
#undef combo_over
#undef ptya_eligible
#undef ptya_index
#undef ptya_pick
#undef ptya_select
#undef combo_gate
#undef hit_slot
#undef g_hslots

// ---------------------------------------------------------------- side 1: the core + today's glue (each GLUE block is
// compiled here AND looked up in today's sora_totk_combo.h, part 2)
#define g_hslots T_hslots
static const char *g_glue[32];
static int g_nglue;
#define GLUE(name, ...)                                         \
    __VA_ARGS__                                                 \
    static const char name##_glue[] = #__VA_ARGS__;             \
    __attribute__((constructor)) static void name##_reg(void) { g_glue[g_nglue++] = name##_glue; }
GLUE(g_lim, static int cbc_lim(int which) { return combo_lim(which); })
GLUE(g_cab, static bool cbc_ability_ok(const KhPtya *e) { return g_ptya == kh_ptya && g_ptya_ab_hook && g_ptya_ab_hook(e); })
static bool (*g_combo_no_fin_hook)(void);   // (s322 cust: Berserk Charge's hook; NULL here = the old "never")
GLUE(g_cnf, static bool cbc_no_finisher(void) { return g_combo_no_fin_hook && g_combo_no_fin_hook(); })
GLUE(g_fin, static bool finisher_ok(uint32_t bits, int offset, bool air) { return cbc_finisher_ok(A.d74, bits, offset, air); })
GLUE(g_elig, static bool ptya_eligible(const KhPtya *e, uint32_t bits, bool air) { return cbc_eligible(e, A.d74, A.d75, bits, air); })
GLUE(g_sel, static const KhPtya *ptya_select(uint32_t bits, bool air) {
    bool marks[PTYA_MAX];
    return cbc_select(PTYA, NPTYA, marks, A.d74, A.d75, S.motion, bits, air);
})
GLUE(g_gate, static bool combo_gate(uint32_t bits, bool free) {
    bool cont = A.hit || g_combo_master || (g_combo_master_hook && g_combo_master_hook());
    return cbc_gate(&A.d74, &A.d75, &A.hit, cont, bits, free);
})
GLUE(g_hs, static const HitSlot *hit_slot(int slot) { return cbc_hit_slot(g_hslots, g_nhslots, slot); })
static const char *const GLUE_LINES[] = {"#include \"sora_combo_core.h\""};
static const char HDR[] = {
#embed "sora_totk_combo.h"
    , 0};

// ---------------------------------------------------------------- part 1: the differential
static uint64_t g_rng = 0x7ea25c0b0ull;
static uint32_t rr(void) { g_rng ^= g_rng << 13, g_rng ^= g_rng >> 7, g_rng ^= g_rng << 17; return (uint32_t)(g_rng >> 11); }
static int ri(int lo, int hi) { return lo + (int)(rr() % (uint32_t)(hi - lo + 1)); }
static const struct { const KhPtya *t; int n; } TABS[] = {
    {kh_ptya, (int)(sizeof kh_ptya / sizeof *kh_ptya)}, {valor_ptya, VALOR_PTYA_N}, {wisdom_ptya, WISDOM_PTYA_N}, {limit_ptya, LIMIT_PTYA_N},
    {master_ptya, MASTER_PTYA_N}, {final_ptya, FINAL_PTYA_N}, {roxas_ptya, ROXAS_PTYA_N}, {mickey_ptya, MICKEY_PTYA_N}, {anti_ptya, ANTI_PTYA_N},
};
static KhPtya g_fake[PTYA_MAX];
static int g_bad;
static long n_press, n_play, n_drop, n_fin, n_restart, n_sub, n_direct, n_hs, n_hs_hit, n_abcalls;
typedef struct { int d74, d75; bool hit; int motion; } SS;
static SS ss_get(void) { SS s = {A.d74, A.d75, A.hit, S.motion}; return s; }
static void ss_set(SS s) { A.d74 = s.d74, A.d75 = s.d75, A.hit = s.hit, S.motion = s.motion; }
static int64_t L0[4096];
static int nL0;
static void begin(SS s) { ss_set(s), g_nlog = 0; }
static void mid(SS *out) { *out = ss_get(), memcpy(L0, g_log, sizeof(int64_t) * (size_t)g_nlog), nL0 = g_nlog; }
static void cmp(bool same, SS a, int sc, int step, const char *what) {
    SS b = ss_get();
    bool ok = same && a.d74 == b.d74 && a.d75 == b.d75 && a.hit == b.hit && a.motion == b.motion && nL0 == g_nlog &&
              !memcmp(L0, g_log, sizeof(int64_t) * (size_t)g_nlog);
    if (!ok && g_bad++ < 12)
        printf("  MISMATCH scenario %d step %d (%s): ret %s, A/S old %d/%d/%d/%d new %d/%d/%d/%d, calls out %d vs %d\n", sc, step, what,
               same ? "same" : "DIFFER", a.d74, a.d75, a.hit, a.motion, b.d74, b.d75, b.hit, b.motion, nL0, g_nlog);
    runs++, fails += !ok;
}
static uint32_t rbits(void) {
    static const uint32_t B[] = {0, RB_ALLOW_COMBO, RB_ALLOW_FINISHER, RB_ALLOW_COMBO | RB_ALLOW_FINISHER};
    uint32_t b = B[rr() % 4];
    if (rr() % 4 == 0) b |= rr() & ~(RB_ALLOW_COMBO | RB_ALLOW_FINISHER);
    return b;
}
static void scenario_world(int sc) {
    int t = sc % 10 == 9 ? -1 : (rr() % 2 ? 0 : ri(1, 8));   // (base Sora's table half the time; -1 = made up)
    if (t < 0) {
        int n = ri(1, PTYA_MAX);
        for (int i = 0; i < n; i++) {
            KhPtya *e = &g_fake[i];
            memset(e, 0, sizeof *e);
            e->id = (uint8_t)ri(0, 14), e->type = (uint8_t)ri(0, 4), e->sub = (int8_t)ri(-2, 14), e->combo_offset = (int8_t)ri(-2, 3);
            e->flag = rr() & 0x1f, e->motion = (uint16_t)(rr() % 2 ? ri(150, 154) : rr() % 4 ? ri(150, 200) : ri(0, 3) == 0 ? 0 : ri(0, 511));
            e->ability = (uint16_t)(rr() % 3 == 0 ? ri(0, 200) : 0);
        }
        g_ptya = g_fake, g_nptya = n;
    } else g_ptya = TABS[t].t, g_nptya = TABS[t].n;
    g_combo_master = rr() % 6 == 0;
    w_cm_hook = rr() % 3 == 0 ? -1 : (int)(rr() % 4 == 0);
    g_combo_master_hook = w_cm_hook < 0 ? NULL : cm_hook;
    w_ab_hook = rr() % 4 != 0;
    g_ptya_ab_hook = w_ab_hook ? ab_hook : NULL;
    for (int i = 0; i < 64; i++) w_ab[i] = rr() % 3 == 0;
    for (int k = 0; k < 3; k++) w_lim[k] = rr() % 8 == 0 ? 99 : ri(k == 2 ? 0 : 1, k == 2 ? 3 : 6);
    g_nhslots = ri(0, 3) == 0 ? 0 : ri(1, 64);
    for (int i = 0; i < 64; i++) {
        HitSlot h = {0};
        h.slot = (uint16_t)(rr() % 3 ? ri(150, 200) * 4 : ri(0, 2047));
        h.nwin = (uint16_t)ri(0, 4), h.nseg = (uint16_t)ri(0, 80);
        T_hslots[i] = h;
    }
}
static void differential(int scenarios, int steps) {
    for (int sc = 0; sc < scenarios; sc++) {
        scenario_world(sc);
        A.d74 = ri(0, 2), A.d75 = ri(0, 2), A.hit = rr() % 2, S.motion = -1;
        for (int st = 0; st < steps; st++) {
            if (rr() % 40 == 0) w_lim[ri(0, 2)] = ri(0, 6);
            if (rr() % 40 == 0 && w_cm_hook >= 0) w_cm_hook = !w_cm_hook;
            if (rr() % 30 == 0) A.d74 = ri(-1, 8), A.d75 = ri(-1, 4);
            if (rr() % 30 == 0) S.motion = rr() % 2 ? -1 : ri(0, 511);
            SS s0 = ss_get(), a;
            int op = ri(0, 9);
            if (op <= 3) {   // a press: the gate, then the pick plays
                uint32_t bits = rbits();
                bool free = rr() % 3 == 0, air = rr() % 3 == 0;
                if (rr() % 2) s0.hit = rr() % 3 != 0;
                begin(s0);
                const KhPtya *e0 = NULL;
                bool g0 = o_combo_gate(bits, free);
                if (g0) e0 = o_ptya_select(bits, air);
                if (e0) S.motion = e0->motion;
                mid(&a);
                begin(s0);
                const KhPtya *e1 = NULL;
                bool g1 = combo_gate(bits, free);
                if (g1) e1 = ptya_select(bits, air);
                if (e1) S.motion = e1->motion;
                cmp(g0 == g1 && e0 == e1, a, sc, st, "press");
                n_press++, n_play += g1 && e1, n_drop += !g1, n_fin += e1 && (e1->flag & PTYA_FINISHER);
                n_restart += g1 && A.d74 == 1 && A.d75 == 1, n_sub += e1 && e1->motion == s0.motion;
                for (int k = 2; k < g_nlog; k += 3) n_abcalls += g_log[k - 2] == 3;
            } else if (op == 4) {
                uint32_t bits = rbits();
                int off = ri(-2, 3);
                bool air = rr() % 2;
                begin(s0);
                bool r0 = o_finisher_ok(bits, off, air), q0 = o_combo_over(bits, air);
                mid(&a);
                begin(s0);
                bool r1 = finisher_ok(bits, off, air), q1 = cbc_combo_over(A.d74, A.d75, bits, air);
                cmp(r0 == r1 && q0 == q1, a, sc, st, "finisher_ok / combo_over");
                n_direct++;
            } else if (op == 5) {
                KhPtya fk;
                const KhPtya *e = &g_ptya[ri(0, g_nptya - 1)];
                if (rr() % 3 == 0) {
                    fk = *e;
                    fk.flag ^= rr() & 7, fk.combo_offset = (int8_t)ri(-3, 3);
                    if (rr() % 2) fk.ability = (uint16_t)ri(0, 200);
                    if (rr() % 5 == 0) fk.motion = 0;
                    e = &fk;
                }
                uint32_t bits = rbits();
                bool air = rr() % 2;
                begin(s0);
                bool r0 = o_ptya_eligible(e, bits, air);
                mid(&a);
                begin(s0);
                bool r1 = ptya_eligible(e, bits, air);
                cmp(r0 == r1, a, sc, st, "ptya_eligible");
                n_direct++;
            } else if (op == 6) {
                int id = ri(-1, 16);
                bool marks[PTYA_MAX] = {0};
                for (int i = 0; i < g_nptya; i++) marks[i] = rr() % 4 == 0;
                if (rr() % 2 && g_nptya) S.motion = s0.motion = g_ptya[ri(0, g_nptya - 1)].motion;
                if (rr() % 2)
                    for (int i = 0; i < g_nptya; i++) marks[i] = g_ptya[i].motion == s0.motion && rr() % 4 != 0;
                begin(s0);
                int x0 = o_ptya_index(id);
                const KhPtya *p0 = o_ptya_pick(marks);
                mid(&a);
                begin(s0);
                int x1 = cbc_index(PTYA, NPTYA, id);
                const KhPtya *p1 = cbc_pick(PTYA, NPTYA, marks, S.motion);
                cmp(x0 == x1 && p0 == p1, a, sc, st, "ptya_index / ptya_pick");
                n_direct++;
            } else if (op == 7) {
                uint32_t bits = rbits();
                bool air = rr() % 2;
                begin(s0);
                const KhPtya *e0 = o_ptya_select(bits, air);
                mid(&a);
                begin(s0);
                const KhPtya *e1 = ptya_select(bits, air);
                cmp(e0 == e1, a, sc, st, "ptya_select");
                n_direct++;
            } else {
                int slot = rr() % 2 ? T_hslots[ri(0, 63)].slot : rr() % 2 ? ri(150, 200) * 4 : ri(0, 2047);
                begin(s0);
                const void *h0 = o_hit_slot(slot);
                mid(&a);
                begin(s0);
                const void *h1 = hit_slot(slot);
                cmp(h0 == h1, a, sc, st, "hit_slot");
                n_hs++, n_hs_hit += h1 != NULL;
            }
        }
    }
    printf("  differential: %d scenarios x %d steps: %ld presses (%ld played, %ld dropped, %ld finishers, %ld restarts, %ld repeats), "
           "%ld direct calls, %ld hit-slot lookups (%ld found), %ld ability-hook calls; %d mismatches\n",
           scenarios, steps, n_press, n_play, n_drop, n_fin, n_restart, n_sub, n_direct, n_hs, n_hs_hit, n_abcalls, g_bad);
    CHECK(n_play > scenarios && n_drop > scenarios && n_fin > scenarios / 4 && n_restart > scenarios && n_hs_hit > scenarios && n_abcalls > scenarios);
}

// ---------------------------------------------------------------- part 2
static size_t norm(const char *s, char *o, size_t cap) {   // comments -> a space, white space folded (strings kept)
    size_t n = 0;
    bool sp = false;
    for (const char *p = s; *p && n + 2 < cap;) {
        if (*p == '"' || *p == '\'') {
            char q = *p;
            if (sp && n) o[n++] = ' ';
            sp = false;
            o[n++] = *p++;
            while (*p && *p != q && n + 2 < cap) { if (*p == '\\' && p[1]) o[n++] = *p++; o[n++] = *p++; }
            if (*p) o[n++] = *p++;
            continue;
        }
        if (p[0] == '/' && p[1] == '/') { while (*p && *p != '\n') p++; sp = true; continue; }
        if (p[0] == '/' && p[1] == '*') { p += 2; while (*p && !(p[0] == '*' && p[1] == '/')) p++; if (*p) p += 2; sp = true; continue; }
        if (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') { sp = true, p++; continue; }
        if (sp && n) o[n++] = ' ';
        sp = false;
        o[n++] = *p++;
    }
    o[n] = 0;
    return n;
}
static void glue_check(void) {
    static char src[sizeof HDR + 16], g[8192];
    norm(HDR, src, sizeof src);
    int miss = 0;
    for (int i = 0; i < g_nglue; i++) {
        norm(g_glue[i], g, sizeof g);
        if (!strstr(src, g)) miss++, printf("  FAIL glue: sora_totk_combo.h no longer has: %.300s\n", g);
    }
    for (size_t i = 0; i < sizeof GLUE_LINES / sizeof *GLUE_LINES; i++)
        if (!strstr(HDR, GLUE_LINES[i])) miss++, printf("  FAIL glue: sora_totk_combo.h no longer has: %s\n", GLUE_LINES[i]);
    runs++, fails += miss != 0;
    int all = g_nglue + (int)(sizeof GLUE_LINES / sizeof *GLUE_LINES);
    printf("  glue: %d of %d glue blocks / lines found in today's sora_totk_combo.h\n", all - miss, all);
}

int main(int argc, char **argv) {
    differential(argc > 1 ? atoi(argv[1]) : 400, argc > 2 ? atoi(argv[2]) : 600);
    glue_check();
    printf("combo_test: %d/%d passed\n", runs - fails, runs);
    return fails ? 1 : 0;
}
