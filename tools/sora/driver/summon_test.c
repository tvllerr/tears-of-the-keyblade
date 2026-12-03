// Host test of tools/sora/driver/sora_totk_summon.h's pure part (s321 s1), no game. Build + run: sh tools/sora/driver/summon_test.sh
//  * the hit windows derived from the summons' motion bakes + atkp.json (Peter Pan's RB_ATTACK runs split by Interval, Stitch's
//    shot triggers) = Legend of Kairi's compiled sora_summon_tbl.h rows, value for value (the differential)
//  * the summon_cues.json reader (sets + fxse; bad JSON refused)
//  * Summon EXP / LV (LoK sora_sumlv.h): the table from fmlv form 0 = LoK's SU_EXP_AT, the cap by charms, the bar crossing EXP,
//    the hit refill; the summon gauge on the Drive plate
// Data (read only): FORMS_DIR (default D:/SoraBotW/data/forms), PARAMS_DIR (default D:/SoraBotW/data/params).
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#define SORA_SM_HOST
static void LOG(const char *f, ...) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); putchar('\n'); }
static const char *sora_totk_cfg(const char *k) { (void)k; return NULL; }
#include "sora_totk_kh2data.h"
#include "sora_totk_params.h"
#include "sora_totk_summon.h"

static int g_charms = 4, g_dbg;
static int su_charms_(void) { return g_charms; }
static bool su_debug_(void) { return g_dbg != 0; }
static void su_persist(void) {}
static void su_init(void) { SU.init = true; }

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// a slot of the kit's motion bake (SKRM: <4s I n I>, rows <HHHHIIIHH> slot frames loop flags root bits ft nft start)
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
static bool skrm_slot(int slot, int *frames, const uint32_t **bits, const uint8_t **ft, int *nft) {
    uint32_t n;
    memcpy(&n, g_buf + 8, 4);
    for (uint32_t i = 0; i < n && 16 + 24 * (long)i + 24 <= g_len; i++) {
        const uint8_t *r = g_buf + 16 + 24 * i;
        uint16_t s, fr, nf;
        uint32_t ob, of;
        memcpy(&s, r, 2), memcpy(&fr, r + 2, 2), memcpy(&ob, r + 12, 4), memcpy(&of, r + 16, 4), memcpy(&nf, r + 20, 2);
        if (s != slot) continue;
        *frames = fr, *bits = (const uint32_t *)(g_buf + ob), *ft = g_buf + of, *nft = nf;
        return ob + 4u * fr <= (uint32_t)g_len && of + 8u * nf <= (uint32_t)g_len;
    }
    return false;
}
static bool row_of(const PjTab *t, int id, SmHitW *row, int *interval) {
    int ci = pj_col(t, "Id"), cp = pj_col(t, "Power"), cr = pj_col(t, "EnemyReaction"), k1 = pj_col(t, "KnockbackStrength1"),
        k2 = pj_col(t, "KnockbackStrength2"), cv = pj_col(t, "Interval");
    int r = pj_find(t, ci, id, -1, 0, 0);
    if (r < 0) return false;
    *row = (SmHitW){0, 0, (int)pj_at(t, r, cp), 1, id, (int)pj_at(t, r, cr), (int)pj_at(t, r, k1), (int)pj_at(t, r, k2)};
    *interval = (int)pj_at(t, r, cv);
    return true;
}
static int same_w(const SmHitW *a, const SmHitW *b) {
    return a->a == b->a && a->b == b->b && a->power == b->power && a->n == b->n && a->atkp == b->atkp && a->react == b->react && a->kb1 == b->kb1 && a->kb2 == b->kb2;
}

int main(void) {
    const char *fd = getenv("FORMS_DIR"), *pd = getenv("PARAMS_DIR");
    if (!fd || !*fd) fd = "D:/SoraBotW/data/forms";
    if (!pd || !*pd) pd = "D:/SoraBotW/data/params";
    char path[600], why[240] = "";
    PjTab at;
    bool atok = pj_load_table(pd, "atkp.json", &at, why, sizeof why);
    CHECK(atok, "atkp.json: %s", why);
    // ---- Peter Pan (LoK sora_summon_tbl.h row 3: 201 {14 27 20 1 690 17 15 40}, 202 {14 21 1 1 691 8 0 0}, 203 three 1135 windows)
    static const SmHitW PP[3][3] = {{{14, 27, 20, 1, 690, 17, 15, 40}},
                                    {{14, 21, 1, 1, 691, 8, 0, 0}},
                                    {{37, 54, 1, 1, 1135, 18, 5, 0}, {55, 72, 1, 1, 1135, 18, 5, 0}, {73, 78, 1, 1, 1135, 18, 5, 0}}};
    static const int PPN[3] = {1, 1, 3}, PPS[3] = {201, 202, 203}, PPA[3] = {690, 691, 1135};
    snprintf(path, sizeof path, "%s/peterpan_motion.bin", fd);
    if (atok && skrm_load(path)) {
        for (int k = 0; k < 3; k++) {
            int fr = 0, nft = 0, iv = 0;
            const uint32_t *bits = NULL;
            const uint8_t *ft = NULL;
            SmHitW row = {0}, w[SM_MAXWIN];
            CHECK(skrm_slot(PPS[k], &fr, &bits, &ft, &nft) && row_of(&at, PPA[k], &row, &iv), "peter %d: slot / atkp row", PPS[k]);
            int n = sm_bits_windows(bits, fr, iv, &row, w, SM_MAXWIN);
            CHECK(n == PPN[k], "peter %d: %d windows, LoK %d", PPS[k], n, PPN[k]);
            for (int i = 0; i < n && i < PPN[k]; i++)
                CHECK(same_w(&w[i], &PP[k][i]), "peter %d window %d: %g-%g p%d n%d atkp %d r%d kb %d/%d vs LoK %g-%g", PPS[k], i, w[i].a, w[i].b, w[i].power,
                      w[i].n, w[i].atkp, w[i].react, w[i].kb1, w[i].kb2, PP[k][i].a, PP[k][i].b);
        }
    } else CHECK(0, "%s not read", path);
    // ---- Stitch (LoK row 1: 201 / 202 / 206 = {10 12 20 2}, {24 26 20 2}; 242 = 15 one-shot windows, Power 20; atkp 0 = the row's 883)
    static const int ST242[15] = {0, 12, 30, 36, 56, 68, 80, 90, 112, 124, 136, 172, 184, 196, 208};
    snprintf(path, sizeof path, "%s/stitch_motion.bin", fd);
    if (atok && skrm_load(path)) {
        static const int SS[4] = {201, 202, 206, 242};
        for (int k = 0; k < 4; k++) {
            int fr = 0, nft = 0, iv = 0;
            const uint32_t *bits = NULL;
            const uint8_t *ft = NULL;
            SmHitW row = {0}, w[SM_MAXWIN];
            CHECK(skrm_slot(SS[k], &fr, &bits, &ft, &nft) && row_of(&at, 883, &row, &iv), "stitch %d: slot / atkp row", SS[k]);
            row.atkp = 0;   // (the shots use the row's atkp, as LoK's windows)
            int n = sm_shot_windows(ft, nft, &row, w, SM_MAXWIN);
            if (k < 3) {
                SmHitW e0 = {10, 12, 20, 2, 0, 8, 0, 0}, e1 = {24, 26, 20, 2, 0, 8, 0, 0};
                CHECK(n == 2 && same_w(&w[0], &e0) && same_w(&w[1], &e1), "stitch %d: %d windows %g-%g n%d / %g-%g n%d", SS[k], n, w[0].a, w[0].b, w[0].n, w[1].a, w[1].b, w[1].n);
            } else {
                CHECK(n == 15, "stitch 242: %d windows, LoK 15", n);
                for (int i = 0; i < n && i < 15; i++) {
                    SmHitW e = {(float)ST242[i], (float)ST242[i] + 2, 20, 1, 0, 8, 0, 0};
                    CHECK(same_w(&w[i], &e), "stitch 242 window %d: %g-%g n%d vs LoK %d", i, w[i].a, w[i].b, w[i].n, ST242[i]);
                }
            }
        }
    } else CHECK(0, "%s not read", path);
    if (atok) pj_free(&at);
    // ---- the window rules on made-up bits: no Interval = one window per run; a run to the last frame ends at frames
    {
        uint32_t b[20] = {0};
        for (int f = 3; f <= 5; f++) b[f] = SM_RB_ATTACK;
        for (int f = 10; f < 20; f++) b[f] = SM_RB_ATTACK;
        SmHitW row = {0, 0, 7, 1, 99, 1, 2, 3}, w[8];
        int n = sm_bits_windows(b, 20, 0, &row, w, 8);
        CHECK(n == 2 && w[0].a == 3 && w[0].b == 5 && w[1].a == 10 && w[1].b == 20 && w[1].power == 7, "bits: %d windows %g-%g %g-%g", n, w[0].a, w[0].b, w[1].a, w[1].b);
        n = sm_bits_windows(b, 20, 4, &row, w, 8);
        CHECK(n == 4 && w[1].a == 10 && w[1].b == 13 && w[2].a == 14 && w[2].b == 17 && w[3].a == 18 && w[3].b == 20, "bits interval 4: %d", n);
        CHECK(sm_bits_windows(b, 20, 4, &row, w, 2) == 2, "bits: capped at max");
    }
    // ---- the cue reader
    {
        const char *doc = "{\"_meta\": {}, \"cols\": [\"slot\"], \"sets\": {\"chicken\": [[231, 4, \"SMC_SUMMON\", \"SMC_FX\", 0, 16384, \"cl_fx_1\"],"
                          " [252, 10, \"SMC_SORA\", \"SMC_SFX\", 1, 0, \"cl_se3\"]], \"genie\": [[900, 0, \"SMC_SUMMON\", \"SMC_VOICE\", 0, 0, \"gn_v19\"]],"
                          " \"tink\": []}, \"fxse_cols\": [\"fx\", \"se\", \"wait\"], \"fxse\": {\"genie\": [[\"gn_fx_4\", \"gn_se12\", 0.5]], \"tink\": []}}";
        SmCue c[8];
        SmFxSe x[4];
        int n = sm_cues_parse(doc, "chicken", c, 8);
        CHECK(n == 2 && c[0].slot == 231 && c[0].frame == 4 && c[0].who == SMC_SUMMON && c[0].kind == SMC_FX && c[0].bone == SM_BONE_ROOT && !strcmp(c[0].name, "cl_fx_1")
                  && c[1].who == SMC_SORA && c[1].kind == SMC_SFX && c[1].guess == 1 && !strcmp(c[1].name, "cl_se3"), "cues chicken: %d", n);
        n = sm_cues_parse(doc, "genie", c, 8);
        CHECK(n == 1 && c[0].kind == SMC_VOICE && c[0].slot == 900, "cues genie: %d", n);
        CHECK(sm_cues_parse(doc, "tink", c, 8) == 0 && sm_cues_parse(doc, "peterpan", c, 8) == -1, "cues: empty set 0, no set -1");
        CHECK(sm_cues_parse(doc, "chicken", c, 1) == -1, "cues: over max refused");
        n = sm_fxse_parse(doc, "genie", x, 4);
        CHECK(n == 1 && !strcmp(x[0].fx, "gn_fx_4") && !strcmp(x[0].se, "gn_se12") && x[0].wait == 0.5f, "fxse genie: %d", n);
        CHECK(sm_fxse_parse(doc, "tink", x, 4) == 0 && sm_fxse_parse(doc, "chicken", x, 4) == -1, "fxse: empty 0, none -1");
        CHECK(sm_cues_parse("{\"sets\": {\"chicken\": [[231, 4, \"SMC_SUMMON\"]]}}", "chicken", c, 8) == -1, "cues: short row refused");
        CHECK(sm_cues_parse("{\"sets\": {\"chicken\": [[231, \"x\", \"SMC_SUMMON\", \"SMC_FX\", 0, 0, \"a\"]]}}", "chicken", c, 8) == -1, "cues: bad number refused");
        const char *cp = getenv("SUMMON_CUES");   // (optional: a real bake's file)
        if (cp && *cp) {
            char *d = pj_read(cp, "summon_cues.json", why, sizeof why);
            static SmCue big[SM_MAXCUE];
            static const char *const K[5] = {"chicken", "stitch", "genie", "peterpan", "tink"};
            static SmFxSe bx[SM_MAXFXSE];
            for (int k = 0; d && k < 5; k++) printf("bake %s: %d cues, %d fxse\n", K[k], sm_cues_parse(d, K[k], big, SM_MAXCUE), sm_fxse_parse(d, K[k], bx, SM_MAXFXSE));
            CHECK(d && sm_cues_parse(d, "genie", big, SM_MAXCUE) > 0 && sm_cues_parse(d, "peterpan", big, SM_MAXCUE) > 0, "bake: genie / peterpan cue sets");
            free(d);
        }
    }
    // ---- Summon EXP (fmlv form 0 -> LoK's SU_EXP_AT {0, 6, 22, 47, 89, 152, 250})
    {
        PjTab t;
        uint32_t nx[SU_MAX_LV] = {0};
        int nn = 0;
        CHECK(su_lv_of(1000) == 1, "no table: LV1");
        if (pj_load_table(pd, "fmlv.json", &t, why, sizeof why)) {
            int cf = pj_col(&t, "Form"), cl = pj_col(&t, "Level"), ce = pj_col(&t, "Exp");
            for (int lv = 1; lv < SU_MAX_LV; lv++) {
                int r = pj_find(&t, cf, 0, cl, lv, 0);
                if (r < 0) break;
                nx[nn++] = (uint32_t)pj_at(&t, r, ce);
            }
            pj_free(&t);
        }
        CHECK(su_table(nx, nn), "fmlv form 0: %d rows (%s)", nn, why);
        static const uint32_t LOK[SU_MAX_LV] = {0, 6, 22, 47, 89, 152, 250};
        for (int i = 0; i < SU_MAX_LV; i++) CHECK(SU_EXP_AT[i] == LOK[i], "SU_EXP_AT[%d] %u, LoK %u", i, SU_EXP_AT[i], LOK[i]);
        uint32_t bad[6] = {6, 16, 0, 42, 63, 98};
        CHECK(!su_table(bad, 6) && !su_table(nx, 3), "a 0 step / short table refused");
        su_table(nx, nn);
        CHECK(su_cap_of(1) == 3 && su_cap_of(2) == 4 && su_cap_of(3) == 5 && su_cap_of(4) == 7 && su_cap_of(0) == 3, "the cap by charms");
        CHECK(su_lv_of(5) == 1 && su_lv_of(6) == 2 && su_lv_of(21) == 2 && su_lv_of(22) == 3 && su_lv_of(250) == 7 && su_lv_of(9999) == 7, "LV of EXP");
        g_charms = 1, SU.exp = 0;
        su_exp_add(100, "test");
        CHECK(SU.exp == 22 && su_lv() == 3 && SU.queue == 2, "1 charm: EXP stops at LV3's 22 (%u, LV%d, queue %d)", SU.exp, su_lv(), SU.queue);
        su_exp_add(5, "test");
        CHECK(SU.exp == 22, "at the cap: dropped");
        g_charms = 4;
        CHECK(su_gauge_bars() == 6, "LV3 -> 6 bars");
        // bars crossed: a 6-bar gauge of 600 frames each, full -> 5 bars + 10 left = idx 5 -> 4 (full counts one less) ...
        SU.exp = 0, SU.queue = 0;
        float total = 3600, bar = 600;
        su_track_start(total);
        su_track(total - 1, total, bar, "g");
        CHECK(SU.exp == 0, "full -> just under: no EXP (%u)", SU.exp);
        su_track(3010, total, bar, "g");
        CHECK(SU.exp == 0, "still in the top bar (%u)", SU.exp);
        su_track(2990, total, bar, "g");
        CHECK(SU.exp == 1, "one bar down: 1 EXP (%u)", SU.exp);
        su_track(0, total, bar, "g");
        CHECK(SU.exp == 5, "to empty: 5 more (%u)", SU.exp);
        su_track_stop();
        su_track(-5, total, bar, "g");
        CHECK(SU.exp == 5, "stopped: no EXP");
        // the hit refill (sstm ChangeTimeAddRate 12): only while > 0, clamped
        SU.add_rate = 12, SU.refill = 1;
        float tt = 100;
        CHECK(su_refill(2, &tt, 200) == 24 && tt == 124, "refill 2 x 12 (%g)", tt);
        CHECK(su_refill(20, &tt, 200) == 76 && tt == 200, "clamped (%g)", tt);
        tt = 0;
        CHECK(su_refill(5, &tt, 200) == 0 && tt == 0, "empty gauge: no refill");
    }
    // ---- the summon gauge on the Drive plate
    {
        int b, f, m;
        CHECK(sm_gauge_of(3600, 3600, 600, &b, &f, &m) && b == 6 && f == 100 && m == 6, "full: 6 + 100 of 6");
        CHECK(sm_gauge_of(1950, 3600, 600, &b, &f, &m) && b == 3 && f == 25 && m == 6, "1950: 3 + 25 (%d %d)", b, f);
        CHECK(sm_gauge_of(-3, 3600, 600, &b, &f, &m) && b == 0 && f == 0, "below 0: empty");
        CHECK(!sm_gauge_of(5, 0, 600, &b, &f, &m), "no total: no plate");
    }
    printf("summon_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
