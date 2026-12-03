// Host test of tools/sora/driver/sora_totk_sumlimit.h's pure part (s321 s2), no game. Build + run: sh tools/sora/driver/sumlimit_test.sh
//  * the bake rows the summon Limits read (cmd.json Cost / Time, atkp.json Power / EnemyReaction / KnockbackStrength1 / 2 / Interval)
//    = Legend of Kairi's compiled numbers (sw-a41 sora_summon_fps.h / ohana.h / nl.h / gl.h), value for value (the Q-C differential)
//  * the hit-window FRAMES kept in code (Genie's GLV, Never Land's NL_W_*) = the motion bakes' RB_ATTACK runs (genie_motion.bin,
//    peterpan_motion.bin): each run = the merged windows of one motion (Never Land's Interval pieces merged back); the bake's 1-frame
//    run at f0 of Genie 266 is listed, not failed (LoK's table has no window there; why = not checked, a question in the s2 report)
//  * a missing row / column is refused with a reason
// Data (read only): FORMS_DIR (default D:/SoraBotW/data/forms), PARAMS_DIR (default D:/SoraBotW/data/params).
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#define SORA_SL_HOST
static void LOG(const char *f, ...) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); putchar('\n'); }
static const char *sora_totk_cfg(const char *k) { (void)k; return NULL; }
#include "sora_totk_kh2data.h"
#include "sora_totk_params.h"
#include "sora_totk_sumlimit.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// a slot of a motion bake (SKRM: <4s I n I>, rows <HHHHIIIHH> slot frames loop flags root bits ft nft start)
static uint8_t *g_buf;
static long g_len;
static bool skrm_load(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END), g_len = ftell(f), fseek(f, 0, SEEK_SET);
    free(g_buf), g_buf = malloc((size_t)g_len);
    bool ok = g_buf && fread(g_buf, 1, (size_t)g_len, f) == (size_t)g_len && g_len >= 16 && !memcmp(g_buf, "SKRM", 4);
    fclose(f);
    return ok;
}
static bool skrm_bits(int slot, int *frames, const uint32_t **bits) {
    uint32_t n;
    memcpy(&n, g_buf + 8, 4);
    for (uint32_t i = 0; i < n && 16 + 24 * (long)i + 24 <= g_len; i++) {
        const uint8_t *r = g_buf + 16 + 24 * i;
        uint16_t s, fr;
        uint32_t ob;
        memcpy(&s, r, 2), memcpy(&fr, r + 2, 2), memcpy(&ob, r + 12, 4);
        if (s != slot) continue;
        *frames = fr, *bits = (const uint32_t *)(g_buf + ob);
        return ob && ob + 4u * fr <= (uint32_t)g_len;
    }
    return false;
}
// RB_ATTACK runs [s, e]; e = the motion's frame count when the run reaches the last frame (S1's sm_bits_windows rule)
static int runs_of(const uint32_t *bits, int frames, int r[][2], int max) {
    int n = 0;
    for (int f = 0; f < frames;) {
        if (!(bits[f] & (1u << 23))) { f++; continue; }
        int s = f;
        while (f < frames && (bits[f] & (1u << 23))) f++;
        if (n < max) r[n][0] = s, r[n][1] = f >= frames ? frames : f - 1;
        n++;
    }
    return n;
}
// windows merged where one starts within a frame of the last one's end (the Interval pieces of one run)
static int merge_of(const SlW *w, int nw, int r[][2], int max) {
    int n = 0;
    for (int i = 0; i < nw; i++) {
        if (n > 0 && w[i].a <= (float)r[n - 1][1] + 1.0f) { if ((int)lroundf(w[i].b) > r[n - 1][1]) r[n - 1][1] = (int)lroundf(w[i].b); continue; }
        if (n < max) r[n][0] = (int)lroundf(w[i].a), r[n][1] = (int)lroundf(w[i].b);
        n++;
    }
    return n;
}
static void cmp_runs(const char *what, int slot, const SlW *w, int nw) {
    int frames;
    const uint32_t *bits;
    if (!skrm_bits(slot, &frames, &bits)) { CHECK(0, "%s: slot %d not in the bake", what, slot); return; }
    int br[24][2], wr[24][2], nb = runs_of(bits, frames, br, 24), nwr = merge_of(w, nw, wr, 24), k = 0;
    if (nb > 0 && br[0][0] == 0 && br[0][1] == 0 && !(nwr > 0 && wr[0][0] == 0)) {
        printf("  %s slot %d: the bake's 1-frame run at f0 has no LoK window (listed, not a failure)\n", what, slot);
        k = 1;
    }
    CHECK(nb - k == nwr, "%s slot %d: %d RB_ATTACK runs, LoK %d windows", what, slot, nb - k, nwr);
    for (int i = 0; i + k < nb && i < nwr; i++)
        CHECK(br[i + k][0] == wr[i][0] && br[i + k][1] == wr[i][1], "%s slot %d run %d: bake %d..%d, LoK %d..%d", what, slot, i, br[i + k][0], br[i + k][1], wr[i][0], wr[i][1]);
    printf("  %s slot %d: %d window run(s) = the bake's\n", what, slot, nwr);
}

int main(void) {
    const char *fd = getenv("FORMS_DIR"), *pd = getenv("PARAMS_DIR");
    if (!fd || !*fd) fd = "D:/SoraBotW/data/forms";
    if (!pd || !*pd) pd = "D:/SoraBotW/data/params";
    char path[600], why[240] = "";
    PjTab cmd, at;
    bool cok = pj_load_table(pd, "cmd.json", &cmd, why, sizeof why);
    CHECK(cok, "cmd.json: %s", why);
    bool aok = pj_load_table(pd, "atkp.json", &at, why, sizeof why);
    CHECK(aok, "atkp.json: %s", why);
    if (cok && aok) {
        bool ok = sl_rows_from(&cmd, &at, why, sizeof why);
        CHECK(ok, "the rows: %s", why);
        // ---- cmd Cost / Time = LoK's FP_COST_UNITS / FP_TIME (529), OH_COST_UNITS / OH_TIME_DEF (519), NL_COST_UNITS / NL_TIME_DEF (468), GLV cost / time
        static const int C[][3] = {{529, 250, 300}, {519, 250, 300}, {468, 250, 180}, {542, 50, 24}, {544, 50, 24}, {546, 150, 60}, {548, 250, 60}};
        for (int i = 0; i < (int)(sizeof C / sizeof C[0]); i++)
            CHECK(sl_cost(C[i][0]) == C[i][1] && sl_time(C[i][0]) == C[i][2], "cmd %d: bake Cost %d Time %d, LoK %d / %d", C[i][0], sl_cost(C[i][0]), sl_time(C[i][0]), C[i][1], C[i][2]);
        // ---- atkp rows = LoK's compiled numbers (Power, ER, kb1, kb2, Interval; -1 = LoK has no number for it)
        static const int R[][6] = {
            {1444, 25, 8, -1, -1, -1},   // FPS Balls (LoK: power 25 ER 8 from 00battle.bin)
            {1261, 1, 18, -1, -1, 8},    // FPS Firecracker
            {883, 20, 8, -1, -1, -1},    // Ohana! shots (S1's Stitch row)
            {1210, 0, 9, 5, -1, 22},     // Ohana! area (OH_AREA_REACT / KB1 / INTERVAL)
            {1225, 20, 18, -1, -1, 12}, {860, 20, 18, -1, -1, -1}, {1573, 20, 8, -1, -1, 12}, {855, 20, 8, -1, -1, -1},
            {1227, 20, 18, -1, -1, 8}, {1733, 50, 17, 40, -1, -1}, {1574, 0, 5, 175, 175, -1},   // Never Land
            {988, 100, 9, 10, 15, 10}, {996, 150, 11, 65, 15, -1}, {999, 10, 8, 1, 0, -1}, {1555, 20, 17, 8, 5, -1},
            {1478, 20, 9, 4, 0, 16}, {1373, 20, 17, 4, 1, -1}, {1629, 20, 9, 3, -1, 8}, {1631, 65, 17, 5, 5, 8},   // Genie (GLV)
        };
        for (int i = 0; i < (int)(sizeof R / sizeof R[0]); i++) {
            const SlRow *r = sl_row(R[i][0]);
            CHECK(r != NULL, "atkp %d not read", R[i][0]);
            if (!r) continue;
            CHECK(r->power == R[i][1] && r->react == R[i][2] && (R[i][3] < 0 || r->kb1 == R[i][3]) && (R[i][4] < 0 || r->kb2 == R[i][4]) && (R[i][5] < 0 || r->intv == R[i][5]),
                  "atkp %d: bake P%d ER%d kb %d/%d Intv %d; LoK P%d ER%d kb %d/%d Intv %d", R[i][0], r->power, r->react, r->kb1, r->kb2, r->intv, R[i][1], R[i][2], R[i][3], R[i][4], R[i][5]);
        }
        // every row the code uses was read
        for (int i = 0; i < SL_NATKP; i++) CHECK(sl_row(SL_ATKP_ID[i]) != NULL, "atkp %d (SL_ATKP_ID) not read", SL_ATKP_ID[i]);
        for (int v = 0; v < 4; v++)
            for (int s = 0; s < 2; s++) {
                const GlStage *G = &GLV[v].st[s];
                for (int w = 0; w < G->nwin; w++) CHECK(sl_row(G->w[w].atkp) != NULL, "Genie %s stage %d window atkp %d not in SL_ATKP_ID", GLV[v].name1, s + 1, G->w[w].atkp);
                if (G->ne) CHECK(sl_row(G->e_atkp) != NULL, "Genie %s stage %d emitter atkp %d not in SL_ATKP_ID", GLV[v].name1, s + 1, G->e_atkp);
            }
        printf("  bake rows: %d cmd + %d atkp rows = LoK's\n", SL_NCMD, SL_NATKP);
    }
    // ---- a missing row / column is refused
    if (cok && aok) {
        PjTab bad = cmd;
        int ci = pj_col(&bad, "Id"), r = pj_find(&bad, ci, 529, -1, 0, 0);
        CHECK(r >= 0, "cmd 529 row");
        if (r >= 0) {
            double keep = bad.v[(size_t)r * (size_t)bad.ncol + (size_t)ci];
            bad.v[(size_t)r * (size_t)bad.ncol + (size_t)ci] = 99999;
            CHECK(!sl_rows_from(&bad, &at, why, sizeof why) && strstr(why, "529"), "a cmd.json without row 529 is refused (%s)", why);
            bad.v[(size_t)r * (size_t)bad.ncol + (size_t)ci] = keep;
            CHECK(sl_rows_from(&cmd, &at, why, sizeof why), "the rows again: %s", why);
        }
    }
    // ---- the window frames vs the motion bakes
    snprintf(path, sizeof path, "%s/genie_motion.bin", fd);
    CHECK(skrm_load(path), "%s", path);
    if (g_buf) for (int v = 0; v < 4; v++)
        for (int s = 0; s < 2; s++) {
            const GlStage *G = &GLV[v].st[s];
            if (G->nwin) cmp_runs(s ? GLV[v].name2 : GLV[v].name1, G->sora_slot + 1, G->w, G->nwin);
            else {   // an emitter stage: Genie's motion has no RB_ATTACK run (the shots are bdx objects)
                int frames;
                const uint32_t *bits;
                int br[4][2];
                CHECK(skrm_bits(G->sora_slot + 1, &frames, &bits) && runs_of(bits, frames, br, 4) == 0, "%s slot %d: an emitter stage with RB_ATTACK runs in the bake",
                      s ? GLV[v].name2 : GLV[v].name1, G->sora_slot + 1);
            }
        }
    snprintf(path, sizeof path, "%s/peterpan_motion.bin", fd);
    CHECK(skrm_load(path), "%s", path);
    if (g_buf) {
        cmp_runs("Never Land group 4", 212, NL_W_G4, (int)(sizeof NL_W_G4 / sizeof NL_W_G4[0]));
        cmp_runs("Never Land group 2", 212, NL_W_G2, (int)(sizeof NL_W_G2 / sizeof NL_W_G2[0]));
        cmp_runs("Journey's End", 213, NL_W_END, (int)(sizeof NL_W_END / sizeof NL_W_END[0]));
    }
    // ---- the Interval pieces of Never Land = atkp Interval (1225 / 1573 every 12 f, 1227 every 8 f)
    if (cok && aok) {
        const SlRow *a = sl_row(1225), *b = sl_row(1573), *c = sl_row(1227);
        CHECK(a && b && c && NL_W_G4[1].a - NL_W_G4[0].a == (float)a->intv && NL_W_G2[1].a - NL_W_G2[0].a == (float)b->intv && NL_W_END[1].a - NL_W_END[0].a == (float)c->intv,
              "Never Land's window pieces = the atkp Interval (%d %d %d)", a ? a->intv : -1, b ? b->intv : -1, c ? c->intv : -1);
    }
    printf("sumlimit_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
