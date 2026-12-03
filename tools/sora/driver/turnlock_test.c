// Host test of tools/sora/driver/sora_totk_turnlock.h (s322 lokgaps item 2), no game. Build + run: sh tools/sora/driver/turnlock_test.sh
//  * the bake's per-body "turn_lock" rows (PARAMS_DIR, default D:/SoraBotW/data/params: body_sora / valor / wisdom / limit / master /
//    final / anti / mickey.json) = Legend of Kairi's compiled tables (sw-a41 sora_params*.h kh_ / valor_ / wisdom_ / limit_ /
//    master_ / final_ / anti_ / mickey_turn_lock), row for row, value for value (the Q-C differential: Tears reads the bake, LoK
//    compiled the same KH2 numbers)
//  * through the shared core (sora_target_core.h tgc_window_deg): a form slot's window differs from base Sora's where LoK's
//    tables differ (why the per-form pick matters), and equals the form's own table
//  * a body JSON without / with a bad turn_lock table is refused with a reason (the glue then keeps base Sora's windows)
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-variable"
static void LOG(const char *f, ...) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); putchar('\n'); }
static const char *sora_totk_cfg(const char *k) { (void)k; return NULL; }
#include "sora_params.h"
#include "sora_params_valor.h"
#include "sora_params_wisdom.h"
#include "sora_params_limit.h"
#include "sora_params_master.h"
#include "sora_params_final.h"
#include "sora_params_mickey.h"
#include "sora_params_anti.h"
#include "sora_totk_kh2data.h"
#include "sora_totk_params.h"
#include "sora_totk_turnlock.h"
// the shared core's turn windows (tgc_window_deg only; the host API stubs as tgtcore_test.c)
static const KhPtya *g_ptya = kh_ptya;
static int g_nptya = (int)(sizeof kh_ptya / sizeof *kh_ptya);
#define NPTYA g_nptya
#define PTYA g_ptya
static struct { int motion; } S;
#include "sora_combo_core.h"
static int cbc_lim(int which) { (void)which; abort(); }
static bool cbc_ability_ok(const KhPtya *e) { (void)e; abort(); }
static bool cbc_no_finisher(void) { abort(); }
static bool tgc_eligible(const KhPtya *e, uint32_t bits, bool air) { (void)e, (void)bits, (void)air; abort(); }
#include "sora_target_core.h"
static float tgc_reach(const Target *e, bool release) { (void)e; return release ? KH_LOCK_RELEASE : KH_LOCK_RANGE; }

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static const char *g_dir;
static bool load(const char *name, TlkTab *t) {
    char w[200] = "", *txt = pj_read(g_dir, name, w, sizeof w);
    if (!txt) { printf("  %s: %s\n", name, w); return false; }
    bool ok = tlk_load(txt, t, w, sizeof w);
    if (!ok) printf("  %s: %s\n", name, w);
    free(txt);
    return ok;
}
static void same(const char *name, const KhTurnLock *lok, int nlok) {
    TlkTab t;
    bool ok = load(name, &t);
    CHECK(ok, "%s: not read", name);
    if (!ok) return;
    CHECK(t.n == nlok, "%s: %d rows, LoK %d", name, t.n, nlok);
    int bad = 0;
    for (int i = 0; i < t.n && i < nlok; i++)
        if (t.r[i].slot != lok[i].slot || t.r[i].start != lok[i].start || t.r[i].end != lok[i].end || t.r[i].deg != lok[i].deg) {
            if (!bad++) printf("  %s row %d: bake %u %u %u %u, LoK %u %u %u %u\n", name, i, t.r[i].slot, t.r[i].start, t.r[i].end, t.r[i].deg,
                               lok[i].slot, lok[i].start, lok[i].end, lok[i].deg);
        }
    CHECK(!bad, "%s: %d rows differ from LoK's compiled table", name, bad);
    printf("  %s: %d rows = LoK's\n", name, t.n);
}
#define SAME(n, tab) same(n, tab, (int)(sizeof tab / sizeof *tab))

int main(void) {
    g_dir = getenv("PARAMS_DIR");
    if (!g_dir || !*g_dir) g_dir = "D:/SoraBotW/data/params";
    printf("turnlock_test: bake %s vs sw-a41 sora_params*.h\n", g_dir);
    SAME("body_sora.json", kh_turn_lock);
    SAME("body_valor.json", valor_turn_lock);
    SAME("body_wisdom.json", wisdom_turn_lock);
    SAME("body_limit.json", limit_turn_lock);
    SAME("body_master.json", master_turn_lock);
    SAME("body_final.json", final_turn_lock);
    SAME("body_anti.json", anti_turn_lock);
    SAME("body_mickey.json", mickey_turn_lock);

    // the pick matters: Valor's B302 (slot 612) frames 0-8 turn 6 deg, base Sora's 612 window turns 15 (LoK valor_turn_lock / kh_turn_lock)
    TlkTab v;
    if (load("body_valor.json", &v)) {
        int db = -1, dv = -1;
        bool ib = tgc_window_deg(kh_turn_lock, sizeof kh_turn_lock / sizeof *kh_turn_lock, 612, 4.0f, &db);
        bool iv = tgc_window_deg(v.r, (size_t)v.n, 612, 4.0f, &dv);
        CHECK(ib && db == 15, "base 612 f4: %d %d", ib, db);
        CHECK(iv && dv == 6, "Valor 612 f4 (bake): %d %d", iv, dv);
        // Valor's B300 (604) has a second window at 22-30 that base Sora's 604 (0-12) has not
        int d2 = -1;
        CHECK(!tgc_window_deg(kh_turn_lock, sizeof kh_turn_lock / sizeof *kh_turn_lock, 604, 25.0f, &d2), "base 604 f25 in a window");
        CHECK(tgc_window_deg(v.r, (size_t)v.n, 604, 25.0f, &d2) && d2 == 22, "Valor 604 f25: %d", d2);
    }
    // refusals
    {
        TlkTab t;
        char w[120];
        CHECK(!tlk_load("{\"ptya\":{}}", &t, w, sizeof w) && t.n == 0 && strstr(w, "no turn_lock"), "missing table: %s", w);
        CHECK(!tlk_load("{\"turn_lock\":{\"cols\":[\"slot\",\"start\",\"end\"],\"rows\":[[1,2,3]]}}", &t, w, sizeof w) && t.n == 0, "missing column: %s", w);
        CHECK(!tlk_load("{\"turn_lock\":{\"cols\":[\"slot\",\"start\",\"end\",\"deg\"],\"rows\":[[1,2,3,-4]]}}", &t, w, sizeof w) && t.n == 0, "negative: %s", w);
        CHECK(!tlk_load("{\"turn_lock\":{\"cols\":[\"slot\",\"start\",\"end\",\"deg\"],\"rows\":[]}}", &t, w, sizeof w) && t.n == 0, "no rows: %s", w);
        CHECK(tlk_load("{\"turn_lock\":{\"cols\":[\"deg\",\"slot\",\"end\",\"start\"],\"rows\":[[22,604,8,0]]}}", &t, w, sizeof w) && t.n == 1 &&
              t.r[0].slot == 604 && t.r[0].start == 0 && t.r[0].end == 8 && t.r[0].deg == 22, "columns by name: %s", w);
    }
    printf("turnlock_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
