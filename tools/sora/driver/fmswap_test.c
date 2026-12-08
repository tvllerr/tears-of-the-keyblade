// Host test of tools/sora/driver/sora_totk_fmswap.h's pure part (s324 mickey2, gap audit D3: LoK sora_form.h fm_swap_draw's
// weight + bone mix), no game. Build + run: sh tools/sora/driver/fmswap_test.sh
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#pragma clang diagnostic ignored "-Wunused-function"   // (the headers' other pure helpers)

#include "sora_retarget_core.h"   // (LoK runtime/: rgc_blend_bone + rgc_ortho_rows)
#define FMSWAP_HOST
#include "sora_totk_fmswap.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// LoK sora_form.h fm_swap_draw's own loop, copied as the reference (v3dot + ortho_rows = rgc_dot + rgc_ortho_rows)
static void lok_mix(const float *from, float *to, float wgt, int nb) {
    for (int k = 0; k < nb; k++) {
        float *d = to + k * 12, len[3];
        const float *a = from + k * 12;
        for (int r = 0; r < 3; r++) {
            float la = sqrtf(rgc_dot(a + 3 * r, a + 3 * r)), lb = sqrtf(rgc_dot(d + 3 * r, d + 3 * r));
            len[r] = la + (lb - la) * wgt;
        }
        for (int j = 0; j < 12; j++) d[j] = a[j] + (d[j] - a[j]) * wgt;
        rgc_ortho_rows(d, len);
    }
}

int main(void) {
    // the weight: LoK u = t / len, smoothstep
    CHECK(fmswap_weight(0, 10) == 0 && fmswap_weight(10, 10) == 1 && fabsf(fmswap_weight(5, 10) - 0.5f) < 1e-6f, "ends + middle");
    CHECK(fabsf(fmswap_weight(2, 10) - 0.104f) < 1e-5f, "smoothstep at 0.2: %.5f", fmswap_weight(2, 10));
    CHECK(fmswap_weight(12, 10) == 1 && fmswap_weight(-1, 10) == 0 && fmswap_weight(3, 0) == 1, "clamped; len 0 = the cut");
    float last = -1;
    bool up = true;
    for (int t = 0; t <= 10; t++) { float w = fmswap_weight((float)t, 10); up = up && w >= last; last = w; }
    CHECK(up, "rises");
    // the mix = LoK's loop exactly; bones past nb untouched (a form's own bones past 240)
    enum { NB = 6 };
    static float from[NB * 12], to[NB * 12], ref[NB * 12];
    for (int k = 0; k < NB; k++) {
        float c = cosf(0.4f * (float)k), s = sinf(0.4f * (float)k), sc = 1 + 0.1f * (float)k;
        float a[12] = {sc, 0, 0, 0, sc, 0, 0, 0, sc, (float)k, 2, 3};
        float b[12] = {c * 1.2f, s * 1.2f, 0, -s, c, 0, 0, 0, 0.9f, (float)k + 5, 6, -7};
        memcpy(from + k * 12, a, sizeof a), memcpy(to + k * 12, b, sizeof b);
    }
    memcpy(ref, to, sizeof to);
    float w = fmswap_weight(3, 10);
    fmswap_mix(from, to, w, NB - 1);
    lok_mix(from, ref, w, NB - 1);
    float dmax = 0;
    for (int i = 0; i < NB * 12; i++) dmax = fmaxf(dmax, fabsf(to[i] - ref[i]));
    CHECK(dmax < 1e-6f, "the mix = LoK's fm_swap_draw loop (max diff %.2g)", dmax);
    CHECK(to[(NB - 1) * 12 + 9] == (float)(NB - 1) + 5, "bone past nb untouched");
    for (int k = 0; k < NB - 1; k++) {   // rows orthogonal, lengths lerped
        float *m = to + k * 12, la = 1 + 0.1f * (float)k, lb = 1.2f, lx = la + (lb - la) * w;
        CHECK(fabsf(rgc_dot(m, m + 3)) < 1e-4f && fabsf(sqrtf(rgc_dot(m, m)) - lx) < 1e-4f, "bone %d rows orthogonal, x length %.4f", k, sqrtf(rgc_dot(m, m)));
    }
    memcpy(to, from, sizeof from);
    fmswap_mix(from, to, 0.7f, NB);
    dmax = 0;
    for (int i = 0; i < NB * 12; i++) dmax = fmaxf(dmax, fabsf(to[i] - from[i]));
    CHECK(dmax < 1e-5f, "same pose stays (%.2g)", dmax);
    printf("fmswap_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
