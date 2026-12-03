// Host test of tools/sora/driver/sora_totk_kbthrow.h's pure part (LoK's Keyblade throw: the flight, hits, aim cone, atkp
// read), no game. Since s321 share4 the flight / cone / power are LoK's cores (sw-a41 runtime/sora_limit_core.h +
// sora_kbthrow_core.h): these checks now run them in Tears' setup (the blade = an LmShot of kind LMA_RAID, as kt_spawn makes it).
// Build + run: sh tools/sora/driver/kbthrow_test.sh
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#define KT_HOST
#include "sora_totk_kbthrow.h"   // (+ LoK's sora_kbthrow_core.h / sora_limit_core.h through -I: s321 share4)
static bool lmc_has_motion(int motion) { (void)motion; return true; }   // (the core's host API: every motion baked)

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define NEAR(a, b, eps) (fabsf((a) - (b)) <= (eps))
#define U 0.01f   // KH cm -> metres (sora_totk.c KH_SCALE)

static LmShot shot(float x, float y, float z, float dx, float dz) {
    LmShot o;
    memset(&o, 0, sizeof o);
    o.on = true, o.kind = LMA_RAID, o.speed = 30, o.turn = 0.087266f, o.r = 160, o.life = 90, o.out = 24, o.power = 200, o.pct = 50;
    o.pos[0] = x, o.pos[1] = y, o.pos[2] = z, o.dir[0] = dx, o.dir[2] = dz;
    return o;
}

int main(void) {
    // frame triggers: 8-byte rows (u16 frame, u8 id); LoK default when absent
    uint8_t ft[16] = {0};
    ft[0] = 3, ft[2] = 17, ft[8] = 9, ft[10] = 9;
    CHECK(kt_frame_trigger(ft, 2, 9, 8) == 9, "trigger 9 at frame 9");
    CHECK(kt_frame_trigger(ft, 2, 5, 8) == 8, "no trigger 5 -> default 8");
    CHECK(kt_frame_trigger(NULL, 0, 9, 8) == 8, "no table -> default");

    // the cone (LoK s262: an auto target kept only inside cone deg of the aim)
    float fwd[3] = {0, 0, 1};
    float in[3] = {100 * sinf(0.4f), 0, 100 * cosf(0.4f)}, out[3] = {100 * sinf(0.6f), 0, 100 * cosf(0.6f)};   // (cm from his chest)
    CHECK(ktc_cone_keep(fwd, in, 30), "23 deg is inside 30");
    CHECK(!ktc_cone_keep(fwd, out, 30), "34 deg is outside 30");
    CHECK(ktc_cone_keep(fwd, out, 0), "cone 0 keeps all");
    float up[3] = {0, 100, 1};
    CHECK(!ktc_cone_keep(fwd, up, 30), "a target straight above is outside");

    // homing: at most lim rad a call, unit kept, lands on the aim when within
    float d[3] = {0, 0, 1}, aim[3] = {10, 0, 0};
    lmc_home(d, aim, 0.1f);
    CHECK(NEAR(atan2f(d[0], d[2]), 0.1f, 1e-4f), "turned 0.1 rad, got %f", atan2f(d[0], d[2]));
    CHECK(NEAR(d[0] * d[0] + d[1] * d[1] + d[2] * d[2], 1, 1e-4f), "unit");
    lmc_home(d, aim, 9);
    CHECK(NEAR(d[0], 1, 1e-5f) && NEAR(d[2], 0, 1e-5f), "no limit = straight at the aim");

    // a straight flight with no target: 30 KH cm a frame; turns back after `out` frames; caught near the chest
    float feet[3] = {0, 0, 0};
    LmShot o = shot(0, 1.1f, 0.5f, 0, 1);
    lmc_fly(&o, 1, feet, NULL, U);
    CHECK(NEAR(o.pos[2], 0.8f, 1e-4f), "moved 0.3 m, at %f", o.pos[2]);
    lmc_tail(&o, 1);
    CHECK(!o.back && NEAR(o.spin, 0.6f, 1e-5f), "out, spun 0.6");
    for (int f = 1; f < 24; f++) lmc_fly(&o, 1, feet, NULL, U), lmc_tail(&o, 1);
    CHECK(o.back, "back after 24 frames (t %f)", o.t);
    float far_z = o.pos[2];
    CHECK(NEAR(far_z, 0.5f + 24 * 0.3f, 0.01f), "7.7 m out, at %f", far_z);
    int f = 0;
    bool caught = false;
    for (; f < 200 && !caught; f++) caught = lmc_fly(&o, 1, feet, NULL, U), lmc_tail(&o, 1);
    CHECK(caught && !o.on, "caught on the way back");
    CHECK(f >= 24 && f <= 30, "back in ~26 frames, took %d", f);

    // homing on a target to its side, +90 cm aim height; the hit test (r 160 cm, dy -50..220 cm)
    float tp[3] = {3, 0, 3};
    LmShot h = shot(0, 1.1f, 0.5f, 0, 1);
    for (int k = 0; k < 40 && !lmc_touch(&h, tp, U); k++) lmc_fly(&h, 1, feet, tp, U), lmc_tail(&h, 1);
    CHECK(lmc_touch(&h, tp, U), "reached the target (at %f %f %f)", h.pos[0], h.pos[1], h.pos[2]);
    float hi[3] = {h.pos[0], h.pos[1] - 2.3f, h.pos[2]}, lo[3] = {h.pos[0], h.pos[1] + 0.6f, h.pos[2]};
    CHECK(!lmc_touch(&h, hi, U), "2.3 m above the enemy's feet: no hit");
    CHECK(!lmc_touch(&h, lo, U), "0.6 m below the enemy's feet: no hit");
    float side[3] = {h.pos[0] + 1.7f, h.pos[1], h.pos[2]};
    CHECK(!lmc_touch(&h, side, U), "1.7 m aside: no hit");

    // each enemy once a leg
    LmShot g = shot(0, 0, 0, 0, 1);
    CHECK(lmc_first_hit(&g, 7) && !lmc_first_hit(&g, 7) && lmc_first_hit(&g, 8), "once each");
    g.back = false, g.t = 30, lmc_tail(&g, 1);
    CHECK(g.back && g.nhit == 0 && lmc_first_hit(&g, 7), "a new leg hits again");

    // damage: Power x pct, rounded, >= 1
    CHECK(lmc_power(200, 50) == 100, "200 x 50%% = 100");
    CHECK(lmc_power(15, 50) == 8, "15 x 50%% = 7.5 -> 8");
    CHECK(lmc_power(1, 10) == 1, ">= 1");

    // the installer's atkp.json (params_bake.py layout)
    const char *js = "{\"_meta\": {\"x\": 1}, \"cols\": [\"SubId\", \"Id\", \"Type\", \"CriticalAdjust\", \"Power\", \"Team\"],\n"
                     " \"rows\": [[0, 126, 0, 0, 100, 0],\n  [0, 1866, 1, 0, 200, 0], [1, 1866, 1, 0, 300, 0]]}";
    CHECK(kt_atkp_value(js, 1866, "Power") == 200, "atkp 1866 Power 200 (the first row)");
    CHECK(kt_atkp_value(js, 126, "Power") == 100, "atkp 126 Power 100");
    CHECK(kt_atkp_value(js, 999, "Power") == -1, "no such row");
    CHECK(kt_atkp_value(js, 1866, "Nope") == -1, "no such column");
    CHECK(kt_atkp_value("{}", 1866, "Power") == -1, "no table");

    // the real file, when the bake is here (dev PC; skipped elsewhere)
    FILE *fp = fopen(getenv("KT_ATKP") ? getenv("KT_ATKP") : "D:/SoraBotW/sb/s320/bake2/real/sora-data/params/atkp.json", "rb");
    if (fp) {
        fseek(fp, 0, SEEK_END);
        long n = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        char *b = malloc((size_t)n + 1);
        if (b && fread(b, 1, (size_t)n, fp) == (size_t)n) {
            b[n] = 0;
            int p = kt_atkp_value(b, 1866, "Power");
            CHECK(p == 200, "the bake's atkp 1866 Power = %d (KH2: 200)", p);
            printf("real atkp.json: 1866 Power %d, 126 Power %d\n", p, kt_atkp_value(b, 126, "Power"));
        }
        free(b), fclose(fp);
    } else printf("(no real atkp.json here: skipped)\n");

    printf("kbthrow_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
