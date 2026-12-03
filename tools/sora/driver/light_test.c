// Host test of tools/sora/driver/sora_totk_light.h's pure part (LoK's light block by the hour, TotK's clock -> hour), no
// game. Build + run: sh tools/sora/driver/light_test.sh (needs Legend of Kairi's runtime/sora_light.h: SORA_BOTW_SRC)
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SORA_LIGHT_HOST
#include "sora_totk_light.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static float lum(const float *c) { return 0.3f * c[0] + 0.59f * c[1] + 0.11f * c[2]; }
static void blk(float h, float p[16]) { lt_block(h, 0, 0, 0, 0, 1, 70, 65, 105, 0, 130, p); }   // (LoK's defaults)

int main(void) {
    float p[16], q[16];
    // ---- TotK's clock (engine.md 11.1: second of the day, 0..86400)
    CHECK(lt_hour_of(0) == 0 && fabsf(lt_hour_of(43200) - 12) < 1e-4f && fabsf(lt_hour_of(30600) - 8.5f) < 1e-4f, "seconds -> hour");
    CHECK(lt_hour_of(86400) == 0, "86400 = midnight again");
    CHECK(lt_hour_of(-1) < 0 && lt_hour_of(90000) < 0 && lt_hour_of(NAN) < 0, "out of range / NaN = none");
    CHECK(LT_WM_PTR == 0x3a83968ull && LT_WM_TIME == 0x98 && LT_TIME_SEC == 0x28, "engine.md 11.1 offsets");

    // ---- the block = LoK light_tick's (a1 + cap + warmth + lightsat)
    blk(13, p);
    CHECK(p[3] == 1 && fabsf(p[7] - 0.70f) < 1e-6f && fabsf(p[15] - 0.30f) < 1e-6f, "style 1, amount 0.70, sat +0.30");
    CHECK(fmaxf(p[4], fmaxf(p[5], p[6])) <= 1.05f + 1e-5f, "sun capped at 105 %%");
    float d = sqrtf(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
    CHECK(fabsf(d - 1) < 1e-4f && p[1] > 0.7f, "13:00: unit direction, sun high (y %.2f)", p[1]);
    float noon_l = lum(p + 4);
    blk(8, q);
    CHECK(q[1] > 0 && q[1] < p[1], "08:00: the sun lower than at 13:00 (%.2f < %.2f)", q[1], p[1]);
    CHECK(q[4] / fmaxf(q[6], 1e-3f) >= p[4] / fmaxf(p[6], 1e-3f), "08:00 warmer (r/b) than 13:00");
    blk(20, q);
    CHECK(q[4] / fmaxf(q[6], 1e-3f) < 1.0f || lum(q + 4) < noon_l, "20:00 = dusk / night: dimmer or bluer");
    blk(2, q);
    CHECK(lum(q + 4) < noon_l && q[6] >= q[4], "02:00: the moon, dim + blue (lum %.2f, b %.2f r %.2f)", lum(q + 4), q[6], q[4]);
    CHECK(q[1] > 0, "02:00: the light from above (the moon)");
    // the same as LoK's own light_compose + its light_tick steps
    float r[16];
    light_compose(13, 0, 0, 0, 0, 1, 0.70f, 0.65f, r);
    float mx = fmaxf(r[4], fmaxf(r[5], r[6]));
    if (mx > 1.05f) { float k = 1.05f / mx; r[4] *= k, r[5] *= k, r[6] *= k, r[11] /= k; }
    CHECK(!memcmp(r, p, 15 * sizeof(float)), "13:00 = LoK light_compose + cap, float for float");
    lt_block(13, 0, 0, 0, 0, 1, 70, 65, 0, 0, 100, q);
    CHECK(q[15] == 0, "lightsat 100 = 0 (unchanged)");
    lt_block(13, 0, 0, 0, 0, 1, 70, 65, 105, 20, 130, q);
    CHECK(fabsf(q[4] - p[4] * 1.2f) < 1e-5f && fabsf(q[6] - p[6] * 0.8f) < 1e-5f, "lwarm 20: r x1.2, b x0.8");
    printf("light_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
