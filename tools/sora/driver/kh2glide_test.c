// Host test of the KH2 glide math in tools/sora/driver/sora_totk_movek.h (s321 kh2glide), no game. Build + run:
// sh tools/sora/driver/kh2glide_test.sh [params dir]
// The reference is Legend of Kairi's own code, copied VERBATIM from D:/SoraBotW/src/sw-a41 runtime/sora.c (KH_GLIDE_ROWS
// :344, section 5's glide physics :9750-9762, section 4's pick :9647-9657, glide_start's / glide_end's height tests :7613 /
// :7630, glidestam_tick's grace + rate :7556-7560): same inputs -> the same per-frame velocity, sink, motion and stamina.
// The baked fmab.json (params_bake.py, the player's own 03system.bin) must give LoK's compiled rows.
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
static void LOG(const char *f, ...) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); putchar('\n'); }
static const char *sora_totk_cfg(const char *k) { (void)k; return NULL; }
#include "sora_totk_movek.h"
#include "sora_totk_kh2data.h"
#include "sora_totk_params.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ================= LoK (sw-a41 runtime/sora.c), verbatim but for the row argument
typedef struct { float speed, accel, fall_ratio, fall_height, fall_max, start_height, end_height, turn; } GlideRow;
static const GlideRow KH_GLIDE_ROWS[5] = {
    /* LV1 */ {16, 0.91f, 0.015f, 0, 3.0f, 60, 10, 0.05235988f},
    /* LV2 */ {20, 0.93f, 0.015f, 30, 2.5f, 60, 10, 0.05235988f},
    /* LV3 */ {24, 0.95f, 0.015f, 30, 2.0f, 60, 10, 0.05235988f},
    /* LV4 */ {32, 0.97f, 0.010f, 30, 1.0f, 60, 10, 0.05235988f},
    /* LV5 */ {64, 0.98f, 0.0f, 30, 0.0f, 20, 10, 0.05235988f},  // (Glide MAX: no sink)
};
#define KH_GLIDE_HOVER_BRAKE 0.9f
enum { ACT_GLIDE_HOVER = 17, ACT_GLIDE = 18 };
enum { MOT_GLIDE_MOVE = 205, MOT_GLIDE_LEFT = 206, MOT_GLIDE_RIGHT = 207, MOT_GLIDE_HOVER = 208 };
#define GLIDE_BANK_COS 0.98f
static struct { int act; float vel[2], face; } S;
static void lok_section5(const GlideRow *G, float h, float ratio, float kh, float move[2], float *dz) {
    float d = h - G->fall_height;
    float sink = d > 0 ? d * G->fall_ratio : 0;  // cm/frame
    if (sink > G->fall_max) sink = G->fall_max;
    if (S.act == ACT_GLIDE_HOVER) {  // the hover brakes what he came in with, 0.9 per physics step
        float brake = powf(KH_GLIDE_HOVER_BRAKE, ratio);  // (once per PHYS_STEP KH frames, like KH_AIR_BRAKE)
        S.vel[0] *= brake, S.vel[1] *= brake;
    } else {  // the glide: a fixed speed along his facing, eased from the speed he had by GlideAcceleration
        float acc = powf(G->accel, ratio);  // (once per PHYS_STEP KH frames)
        float sp = (1 - acc) * G->speed + hypotf(S.vel[0], S.vel[1]) * acc;
        S.vel[0] = sinf(S.face) * sp, S.vel[1] = cosf(S.face) * sp;  // (PHH cos/sin on x/y == our sin/cos on x/z)
    }
    move[0] = S.vel[0] * kh, move[1] = S.vel[1] * kh;
    *dz = -sink * kh;
}
static int lok_section4(float sspeed, const float sdir[2]) {
    if (S.act == ACT_GLIDE_HOVER && sspeed <= 0) return MOT_GLIDE_HOVER;
    S.act = ACT_GLIDE;
    int want = MOT_GLIDE_MOVE;
    if (sspeed > 0) {
        float fx = sinf(S.face), fz = cosf(S.face);
        if (fx * sdir[0] + fz * sdir[1] < GLIDE_BANK_COS)
            want = fz * sdir[0] - fx * sdir[1] > 0 ? MOT_GLIDE_LEFT : MOT_GLIDE_RIGHT;
    }
    return want;
}
// glidestam_tick at 30 game frames a second (dt 1): grace 30, then 28 / 30 a frame (the frame the grace runs out pays nothing)
static float lok_stam_after(int frames) {
    float grace = 30, paid = 0;
    for (int i = 0; i < frames; i++) {
        if (grace > 0) grace -= 1;
        else paid += 28.0f / 30.0f * 1;
    }
    return paid;
}
// ================= end of LoK

static MvkGlideRow row_of(const GlideRow *g) {
    return (MvkGlideRow){g->speed, g->accel, g->fall_ratio, g->fall_height, g->fall_max, g->start_height, g->end_height, g->turn};
}
static uint32_t g_rng = 12345;
static float rnd(float a, float b) { g_rng = g_rng * 1664525u + 1013904223u; return a + (b - a) * (float)(g_rng >> 8) / 16777216.0f; }

int main(int argc, char **argv) {
    // ---- 1. the bake = LoK's rows
    const char *dir = argc > 1 ? argv[1] : "D:/SoraBotW/data/params";
    PjTab t;
    char why[240] = "";
    if (pj_load_table(dir, "fmab.json", &t, why, sizeof why)) {
        static const char *const C[8] = {"GlideSpeed", "GlideAcceleration", "GlideFallRatio", "GlideFallHeight", "GlideFallMax",
                                         "GlideStartHeight", "GlideEndHeight", "GlideTurnSpeed"};
        CHECK(t.nrow == 5, "fmab.json has 5 rows (%d)", t.nrow);
        for (int r = 0; r < 5 && r < t.nrow; r++) {
            const float *lok = &KH_GLIDE_ROWS[r].speed;
            for (int k = 0; k < 8; k++) {
                int c = pj_col(&t, C[k]);
                double v = c >= 0 ? pj_at(&t, r, c) : NAN;
                CHECK(c >= 0 && fabs(v - lok[k]) < 1e-6, "LV%d %s: bake %.8g, LoK %.8g", r + 1, C[k], v, lok[k]);
            }
        }
        pj_free(&t);
    } else CHECK(0, "fmab.json not read from %s (%s)", dir, why);

    // ---- 2. per-frame velocity + sink: Tears = LoK, every level, hover + glide, 30 and 60 fps, random state
    int bad = 0;
    float worst = 0;
    for (int lv = 0; lv < 5; lv++) {
        MvkGlideRow r = row_of(&KH_GLIDE_ROWS[lv]);
        for (int i = 0; i < 4000; i++) {
            bool hover = i & 1;
            float kh = (i & 2) ? 2.0f : 1.0f, ratio = kh / 2.0f, h = rnd(-50, 3000), face = rnd(-3.2f, 3.2f);
            float v0[2] = {rnd(-40, 40), rnd(-40, 40)};
            S.act = hover ? ACT_GLIDE_HOVER : ACT_GLIDE, S.face = face, S.vel[0] = v0[0], S.vel[1] = v0[1];
            float lm[2], ldz;
            lok_section5(&KH_GLIDE_ROWS[lv], h, ratio, kh, lm, &ldz);
            float tv[2] = {v0[0], v0[1]};
            mvk_glide_vel(&r, hover, face, ratio, tv);
            float tdz = -mvk_glide_sink(&r, h) * kh;
            float e = fabsf(tv[0] * kh - lm[0]) + fabsf(tv[1] * kh - lm[1]) + fabsf(tdz - ldz);
            if (e > worst) worst = e;
            if (e > 1e-4f) bad++;
        }
    }
    CHECK(bad == 0, "velocity / sink differ from LoK in %d of 20000 cases (worst %.6f cm)", bad, worst);
    // a long glide from a 9.6 m/s walk-off carry: the speed per frame over 3 s at 30 fps, LV3 (ends at GlideSpeed 24)
    {
        MvkGlideRow r = row_of(&KH_GLIDE_ROWS[2]);
        float tv[2] = {5, 0};
        S.act = ACT_GLIDE, S.face = 0.7f, S.vel[0] = 5, S.vel[1] = 0;
        float lm[2], ldz, maxd = 0;
        for (int f = 0; f < 90; f++) {
            lok_section5(&KH_GLIDE_ROWS[2], 800, 1, 2, lm, &ldz);
            mvk_glide_vel(&r, false, 0.7f, 1, tv);
            float d = fabsf(hypotf(tv[0], tv[1]) - hypotf(S.vel[0], S.vel[1]));
            if (d > maxd) maxd = d;
        }
        CHECK(maxd < 1e-4f && fabsf(hypotf(tv[0], tv[1]) - 24) < 0.25f, "LV3 eases to GlideSpeed 24 cm/f (24 - 19 x 0.95^90) (%.3f, max diff %.6f)", hypotf(tv[0], tv[1]), maxd);
        printf("LV3 glide: %.2f cm/f = %.2f m/s after 3 s; sink far %.1f cm/f = %.2f m/s, at h 100: %.3f cm/f\n", hypotf(tv[0], tv[1]),
               mvk_ms(hypotf(tv[0], tv[1]), 1), mvk_glide_sink(&r, 1000), mvk_ms(mvk_glide_sink(&r, 1000), 1), mvk_glide_sink(&r, 100));
        // hover: 0.9 a physics step: 10 m/s carry -> under 1 % in 44 physics steps
        float hv[2] = {16.67f, 0};
        for (int f = 0; f < 44; f++) mvk_glide_vel(&r, true, 0, 1, hv);
        CHECK(hypotf(hv[0], hv[1]) < 0.17f, "hover brakes 16.7 cm/f to under 0.17 in 44 steps (%.3f)", hypotf(hv[0], hv[1]));
    }
    // per level: the far sink and the top speed (the numbers the live log is compared with)
    for (int lv = 0; lv < 5; lv++) {
        MvkGlideRow r = row_of(&KH_GLIDE_ROWS[lv]);
        CHECK(mvk_glide_sink(&r, MVK_GLIDE_FLOOR_FAR) == KH_GLIDE_ROWS[lv].fall_max || KH_GLIDE_ROWS[lv].fall_ratio == 0, "LV%d far sink = GlideFallMax", lv + 1);
        printf("LV%d: GlideSpeed %.0f cm/f = %.2f m/s, far sink %.1f cm/f = %.2f m/s\n", lv + 1, r.speed, mvk_ms(r.speed, 1), mvk_glide_sink(&r, MVK_GLIDE_FLOOR_FAR),
               mvk_ms(mvk_glide_sink(&r, MVK_GLIDE_FLOOR_FAR), 1));
    }

    // ---- 3. the motion pick + the ACTION change (section 4)
    bad = 0;
    for (int i = 0; i < 20000; i++) {
        int act0 = (i & 1) ? MVK_GLIDE_HOVER : MVK_GLIDE;
        float face = rnd(-3.2f, 3.2f), a = rnd(-3.2f, 3.2f), sd[2] = {sinf(a), cosf(a)}, ss = (i & 2) ? 0 : rnd(0.1f, 8);
        if ((i & 12) == 4) sd[0] = sinf(face + rnd(-0.19f, 0.19f)), sd[1] = cosf(face + rnd(-0.19f, 0.19f));   // (near the 0.98 line)
        S.act = act0, S.face = face;
        int lm = lok_section4(ss, sd), ta = act0, tm = mvk_glide_pick(&ta, ss, sd, face);
        if (lm != tm || ta != S.act) bad++;
    }
    CHECK(bad == 0, "motion / ACTION pick differ from LoK in %d of 20000", bad);
    {
        int a = MVK_GLIDE_HOVER;
        float sd[2] = {0, 1};
        CHECK(mvk_glide_pick(&a, 0, sd, 0) == 208 && a == MVK_GLIDE_HOVER, "hover stays hover with no stick");
        CHECK(mvk_glide_pick(&a, 8, sd, 0) == 205 && a == MVK_GLIDE, "a stick push: glide");
        CHECK(mvk_glide_pick(&a, 0, sd, 0) == 205 && a == MVK_GLIDE, "the stick let go: still the glide (LoK: hover only from the start)");
        float left[2] = {1, 0}, right[2] = {-1, 0};   // (face 0 = +z; left = (fz, -fx) = +x)
        CHECK(mvk_glide_pick(&a, 8, left, 0) == 206 && mvk_glide_pick(&a, 8, right, 0) == 207, "banks: +x = left (206), -x = right (207)");
    }

    // ---- 4. start / end heights
    for (int lv = 0; lv < 5; lv++) {
        MvkGlideRow r = row_of(&KH_GLIDE_ROWS[lv]);
        const GlideRow *G = &KH_GLIDE_ROWS[lv];
        float hs[] = {0, 5, 9.9f, 10, 10.1f, 19.9f, 20, 20.1f, 59.9f, 60, 60.1f, 1000};
        for (unsigned k = 0; k < sizeof hs / sizeof *hs; k++) {
            float h = hs[k];
            CHECK(mvk_glide_can_start(&r, h) == (h > G->start_height), "LV%d start at h %.1f", lv + 1, h);   // (LoK :7613)
            for (int held = 0; held < 2; held++)
                CHECK(mvk_glide_ends(&r, held, h) == !(held && G->end_height <= h), "LV%d end at h %.1f held %d", lv + 1, h, held);   // (LoK :7630)
        }
    }

    // ---- 5. stamina: LoK's grace + rate (30 fps frames) vs Tears' seconds
    for (int fr = 0; fr <= 300; fr += 15) {
        float tears = 0;
        for (int f = 0; f < fr; f++) tears += mvk_glide_stam(f / 30.0f, 1 / 30.0f);
        float lok = lok_stam_after(fr);
        CHECK(fabsf(tears - lok) <= 28.0f / 30.0f + 1e-3f, "stamina after %d frames: Tears %.2f, LoK %.2f (one frame apart at most)", fr, tears, lok);
    }
    CHECK(fabsf(mvk_glide_stam(1, 1) - 28) < 1e-4f && mvk_glide_stam(0, 1) == 0 && fabsf(mvk_glide_stam(0.5f, 1) - 14) < 1e-4f, "28 a second after a 1 s grace");

    printf("kh2glide_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
