// Host test of the pure rules in tools/sora/driver/sora_totk_growth.h (s323 growth), no game. Build + run:
// sh tools/sora/driver/growth_test.sh [out dir] [params dir]
// The reference is Legend of Kairi's own code, copied VERBATIM from D:/SoraBotW/src/sw-a41 runtime/sora_valor_lv.h
// (VL_GROWTH / VL_HIGH_JUMP :13-14, vl_jump_h / vl_base_jump_h :67-72), sora_qrun.h (QR_GROWTH / QR_ROW :24-26, qr_lv :34-44,
// qr_tick's timer :70, qr_move :89-96) and sora_dbgmenu.h dbm_set's clamps (:634, :693, :703, :685): same inputs -> the same
// heights, levels, dash velocity and distance. The baked fmab.json / fmlv.json (params_bake.py, the player's own 03system.bin)
// must give LoK's compiled rows.
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
static void LOG(const char *f, ...) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); putchar('\n'); }
static const char *sora_totk_cfg(const char *k) { (void)k; return NULL; }
#include "sora_totk_kh2data.h"
#include "sora_totk_params.h"
#define GROWTH_HOST
#include "sora_totk_growth.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ================= LoK (sw-a41 runtime/), verbatim but for the state passed in as globals
#define VL_MAX_LV 7
static const uint8_t VL_GROWTH[VL_MAX_LV] = {1, 1, 2, 2, 3, 3, 4};
static const float VL_HIGH_JUMP[4] = {235, 310, 385, 585};  // fmab HighJumpHeight LV1-4
static struct { int grow_base; } VL = {.grow_base = 1};
static int g_vl_lv = 1, g_dbm_hjump_l;
static int vl_lv(void) { return g_vl_lv; }
#define g_dbm_hjump g_dbm_hjump_l
static float vl_jump_h(void) { return VL_HIGH_JUMP[VL_GROWTH[vl_lv() - 1] - 1]; }
static float vl_base_jump_h(float base) {
    int g = VL.grow_base ? VL_GROWTH[vl_lv() - 1] - 1 : 0;
    if (g_dbm_hjump > g) g = g_dbm_hjump > 3 ? 3 : g_dbm_hjump;  // (dbgjump: the Debug Menu's High Jump row, LV1-3 = 235 / 310 / 385 cm)
    return g > 0 && VL_HIGH_JUMP[g - 1] > base ? VL_HIGH_JUMP[g - 1] : base;
}
#undef g_dbm_hjump
static const uint8_t QR_GROWTH[7] = {1, 1, 2, 2, 3, 3, 4};  // Wisdom fmlv growth byte per form level
static const struct { float time, speed, brake, stop, inv; } QR_ROW[4] = {
    {14, 30, 0.94f, 0.93f, 0}, {18, 34, 0.95f, 0.93f, 8}, {40, 38, 0.96f, 0.93f, 12}, {40, 38, 0.98f, 0.93f, 16}};
static int g_qrun_l = 1, g_wl_lv = 1, g_dbm_qrun_l;
static bool g_in_guest, g_in_wisdom, g_in_form;
static int qr_lv_lok(void) {  // 0 = none
    if (!g_qrun_l || g_in_guest) return 0;
    int g = QR_GROWTH[g_wl_lv - 1];
    if (g_in_wisdom) return g;
    if (g_in_form) return 0;
    int lv = g - 1;
    if (g_dbm_qrun_l > lv) lv = g_dbm_qrun_l > 3 ? 3 : g_dbm_qrun_l;  // (the Debug Menu's Quick Run row)
    return lv < 0 ? 0 : lv;
}
static struct { int ph, lv; float t, vel[2], brake, dist; } QRL;
static void qr_tick_timer_lok(bool held, float ratio) {  // (qr_tick's ph 1 branch, the timer + the brake-out switch)
    if (QRL.ph == 1) {
        QRL.t = held ? QRL.t - ratio : 0;  // (released: over at once, GUESS)
        if (QRL.t <= 0) QRL.ph = 2, QRL.brake = QR_ROW[QRL.lv - 1].stop;
    }
}
static void qr_move_lok(float move[2], float kh, float ratio) {
    if (!QRL.ph) return;
    float k = powf(QRL.brake, ratio);
    QRL.vel[0] *= k, QRL.vel[1] *= k;
    move[0] = QRL.vel[0] * kh, move[1] = QRL.vel[1] * kh;
    QRL.dist += hypotf(move[0], move[1]);
}
// ================= end of LoK

static uint32_t g_rng = 4242;
static float rnd(float a, float b) { g_rng = g_rng * 1664525u + 1013904223u; return a + (b - a) * (float)(g_rng >> 8) / 16777216.0f; }

// one dash at kh KH frames an update (ratio = kh / 2), Square held `hold` KH frames: LoK's frames (203 60 frames, then 204
// 36 frames: the special ends at clock >= frames) vs Tears' functions; returns the distance (cm), *ok = same per update
static float dash(int lv, float kh, float hold, bool tears, bool *ok) {
    const float ratio = kh / 2;
    float vel[2] = {QR_ROW[lv - 1].speed, 0}, t = QR_ROW[lv - 1].time, brake = QR_ROW[lv - 1].brake, dist = 0, clock = 0, held_for = 0;
    int ph = 1;
    QRL.ph = 1, QRL.lv = lv, QRL.t = t, QRL.brake = brake, QRL.vel[0] = vel[0], QRL.vel[1] = 0, QRL.dist = 0;
    for (int u = 0; u < 400 && ph; u++) {
        clock += kh, held_for += kh;
        bool held = held_for <= hold;
        if (clock >= (ph == 1 ? 60 : 36)) { ph = 0, QRL.ph = 0; break; }   // (LoK's special end at the motion's last frame)
        // presses: the timer
        qr_tick_timer_lok(held, ratio);
        if (ph == 1) {
            t = gw_qr_timer(t, held, ratio);
            if (t <= 0) ph = 2, brake = QR_ROW[lv - 1].stop, clock = 0;
        }
        if (QRL.ph == 2 && ph == 2 && clock == 0) {}   // (both switched)
        if ((QRL.ph == 2) != (ph == 2)) *ok = false;
        // step 5: the move
        float lm[2] = {0, 0}, tm[2] = {0, 0};
        qr_move_lok(lm, kh, ratio);
        gw_qr_step(vel, brake, kh, ratio, tm);
        dist += hypotf(tm[0], tm[1]);
        if (fabsf(lm[0] - tm[0]) > 1e-4f || fabsf(lm[1] - tm[1]) > 1e-4f) *ok = false;
    }
    return tears ? dist : QRL.dist;
}

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : "D:/SoraBotW/data/params";
    // ---- 1. the bake = LoK's compiled rows (fmab HighJumpHeight + AirSlide*, fmlv Valor / Wisdom Growth)
    PjTab t;
    char why[240] = "";
    float hj[GR_NROW] = {0};
    int nhj = 0;
    if (pj_load_table(dir, "fmab.json", &t, why, sizeof why)) {
        int ch = pj_col(&t, "HighJumpHeight");
        static const char *const C[5] = {"AirSlideTime", "AirSlideSpeed", "AirSlideBrake", "AirSlideStopBrake", "AirSlideInvulnerableFrames"};
        CHECK(t.nrow == 5 && ch >= 0, "fmab.json: 5 rows + HighJumpHeight (%d rows, col %d)", t.nrow, ch);
        for (int r = 0; r < t.nrow && r < GR_NROW; r++) hj[r] = (float)pj_at(&t, r, ch), nhj = r + 1;
        for (int r = 0; r < 4 && r < t.nrow; r++) {
            CHECK(fabsf(hj[r] - VL_HIGH_JUMP[r]) < 1e-6f, "LV%d HighJumpHeight: bake %.1f, LoK %.1f", r + 1, hj[r], VL_HIGH_JUMP[r]);
            const float *lok = &QR_ROW[r].time;
            for (int k = 0; k < 5; k++) {
                int c = pj_col(&t, C[k]);
                double v = c >= 0 ? pj_at(&t, r, c) : NAN;
                CHECK(c >= 0 && fabs(v - lok[k]) < 1e-6, "LV%d %s: bake %.8g, LoK %.8g", r + 1, C[k], v, lok[k]);
            }
        }
        pj_free(&t);
    } else CHECK(0, "fmab.json not read from %s (%s)", dir, why);
    if (pj_load_table(dir, "fmlv.json", &t, why, sizeof why)) {   // (the Growth column per form: Valor = form 0, Wisdom = form 1)
        int cf = pj_col(&t, "Form"), cl = pj_col(&t, "Level"), cg = pj_col(&t, "Growth"), seen = 0;
        for (int r = 0; cf >= 0 && cl >= 0 && cg >= 0 && r < t.nrow; r++) {
            int f = (int)pj_at(&t, r, cf), l = (int)pj_at(&t, r, cl), g = (int)pj_at(&t, r, cg);
            if ((f == 1 || f == 2) && l >= 1 && l <= 7) {   // (KH2 fmlv form ids: 1 Valor, 2 Wisdom)
                seen++;
                CHECK(g == (f == 1 ? VL_GROWTH[l - 1] : QR_GROWTH[l - 1]), "fmlv form %d LV%d Growth %d, LoK %d", f, l, g, f == 1 ? VL_GROWTH[l - 1] : QR_GROWTH[l - 1]);
            }
        }
        if (cf < 0 || cl < 0 || cg < 0) printf("note: fmlv.json columns Form / Level / Growth not all found (%d %d %d): growth bytes not compared here\n", cf, cl, cg);
        else CHECK(seen == 14, "fmlv: Valor + Wisdom LV1-7 rows (%d)", seen);
        pj_free(&t);
    } else printf("note: fmlv.json not read (%s): growth bytes not compared\n", why);

    // ---- 2. High Jump: every Valor LV x every Debug row value x base heights = LoK
    int bad = 0;
    for (int lv = 1; lv <= 7; lv++)
        for (int d = -1; d <= 5; d++)
            for (int b = 0; b < 3; b++) {
                float base = b == 0 ? 185 : b == 1 ? 300 : 600;
                g_vl_lv = lv, g_dbm_hjump_l = d;
                float lok = vl_base_jump_h(base), tears = gw_base_jump_h(hj, nhj, VL_GROWTH[lv - 1], d, base);
                if (lok != tears) bad++, printf("  base jump: Valor LV%d row %d base %.0f: LoK %.0f Tears %.0f\n", lv, d, base, lok, tears);
                float lv_ = vl_jump_h(), tv = gw_valor_jump_h(hj, nhj, VL_GROWTH[lv - 1], 235);
                if (lv_ != tv) bad++, printf("  Valor jump LV%d: LoK %.0f Tears %.0f\n", lv, lv_, tv);
            }
    CHECK(bad == 0, "High Jump heights differ from LoK in %d cases", bad);
    g_vl_lv = 1;
    for (int d = 0; d <= 3; d++) {
        float want = d == 0 ? 185 : VL_HIGH_JUMP[d - 1];
        CHECK(gw_base_jump_h(hj, nhj, 1, d, 185) == want, "Debug row LV%d at Valor LV1 = %.0f cm (%.0f)", d, want, gw_base_jump_h(hj, nhj, 1, d, 185));
    }
    CHECK(gw_base_jump_h(hj, nhj, 0, 0, 185) == 185 && gw_base_jump_h(hj, nhj, 0, 2, 185) == 310, "no Drive (growth 0): the row alone");
    CHECK(gw_valor_jump_h(hj, 0, 3, 235) == 235, "no fmab: Valor keeps its body's 235");
    printf("High Jump: base Sora +%.0f / %.0f / %.0f / %.0f cm at row Off / LV1 / LV2 / LV3 (Valor LV1); Valor Form %.0f / %.0f / %.0f / %.0f at LV1 / 3 / 5 / 7\n",
           gw_base_jump_h(hj, nhj, 1, 0, 185), gw_base_jump_h(hj, nhj, 1, 1, 185), gw_base_jump_h(hj, nhj, 1, 2, 185), gw_base_jump_h(hj, nhj, 1, 3, 185),
           gw_valor_jump_h(hj, nhj, 1, 235), gw_valor_jump_h(hj, nhj, 2, 235), gw_valor_jump_h(hj, nhj, 3, 235), gw_valor_jump_h(hj, nhj, 4, 235));

    // ---- 3. Quick Run level: every Wisdom LV x Debug row x form state x the option = LoK
    bad = 0;
    for (int q = 0; q <= 1; q++)
        for (int wl = 1; wl <= 7; wl++)
            for (int d = -1; d <= 5; d++)
                for (int st = 0; st < 4; st++) {
                    g_qrun_l = q, g_wl_lv = wl, g_dbm_qrun_l = d, g_in_guest = st == 3, g_in_wisdom = st == 1, g_in_form = st == 1 || st == 2;
                    int lok = qr_lv_lok(), tears = q && st != 3 ? gw_qr_lv(QR_GROWTH[wl - 1], st == 1, st == 2, d) : 0;
                    if (lok != tears) bad++, printf("  qr_lv: qrun %d Wisdom LV%d row %d state %d: LoK %d Tears %d\n", q, wl, d, st, lok, tears);
                }
    CHECK(bad == 0, "Quick Run levels differ from LoK in %d cases", bad);
    CHECK(gw_qr_lv(0, false, false, 0) == 0 && gw_qr_lv(0, false, false, 2) == 2, "no Drive (growth 0): the row alone");

    // ---- 4. the dash: Tears' timer + brake = LoK's per update, 60 and 30 fps, held / tapped; the distances the live log is compared with
    for (int lv = 1; lv <= 4; lv++)
        for (int f = 0; f < 2; f++) {
            float kh = f ? 2.0f : 1.0f;
            for (int h = 0; h < 3; h++) {
                float hold = h == 0 ? 999 : h == 1 ? 6 : rnd(0, 90);
                bool ok = true;
                float tl = dash(lv, kh, hold, false, &ok), tt = dash(lv, kh, hold, true, &ok);
                CHECK(ok && fabsf(tl - tt) < 1e-3f, "LV%d kh %.0f hold %.1f: Tears %.2f cm vs LoK %.2f cm per update the same (%d)", lv, kh, hold, tt, tl, ok);
            }
        }
    for (int lv = 1; lv <= 4; lv++) {
        bool ok = true;
        printf("Quick Run LV%d held: %.0f cm at 60 fps, %.0f cm at 30 fps (dash %s)\n", lv, dash(lv, 1, 999, true, &ok), dash(lv, 2, 999, true, &ok),
               QR_ROW[lv - 1].time * 2 > 60 ? "cut at 203's 60 KH frames, as LoK" : "to its timer");
    }

    // ---- 5. the Debug rows' clamps (LoK dbm_set)
    CHECK(gw_row_clamp(GR_ROW_LV, -3) == 0 && gw_row_clamp(GR_ROW_LV, 50) == 50 && gw_row_clamp(GR_ROW_LV, 150) == 99, "row 0 Sora Level 0..99");
    CHECK(gw_row_clamp(GR_ROW_HJUMP, 7) == 3 && gw_row_clamp(GR_ROW_QRUN, -1) == 0 && gw_row_clamp(GR_ROW_QRUN, 2) == 2, "rows 16 / 19 0..3");
    CHECK(gw_row_clamp(GR_ROW_INFMP, 5) == 1 && gw_row_clamp(GR_ROW_GYRO, 0) == 0 && gw_row_clamp(GR_ROW_CLIP, -2) == 1, "toggles 0 / 1");

    printf("growth_test: %d / %d checks passed\n", g_n - g_fail, g_n);
    return g_fail ? 1 : 0;
}
