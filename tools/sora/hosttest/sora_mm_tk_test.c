// Host test of runtime/sora_mm_tk.h (s332 tminimap): the friends' minimap dots as camp quads. Checks LoK's numbers
// (sora_hud_mm.h: the disc at 2299.5, 1200 r 158 on a 2560x1440 picture, 1 px per metre), the 16:9 rule, round dots on
// screen (the camp frame's x is 416 / 384 wider), the 0xAABBGGRR / 0x80 colours of LoK's three slot colours + the dark rim,
// the rim arrow pointing out, NaN / alpha 0 skipped, the quad cap.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "sora_mm_tk.h"

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define NEAR(a, b, e) (fabsf((float)(a) - (float)(b)) <= (e))

_Static_assert(sizeof(struct SoraTkMapDot) == 16, "LoK SoraHudMapDot layout: float x, y; uint32 rgb; float a");

static void to_px(const int to[4], float u, float v, float *X, float *Y) {   // camp units -> picture px (sora_camp_win.c)
    TmmFrame f = tmm_frame(to);
    *X = f.cx + (u - 256.0f) * f.sx, *Y = f.vy + v * f.sy;
}

int main(void) {
    TmmGeo g;
    const int big[4] = {0, 0, 2560, 1440}, hd[4] = {0, 0, 1280, 720}, win[4] = {22, 0, 2515, 1415}, wide[4] = {0, 0, 3440, 1440};
    CHECK(tmm_geo(big, 0, &g) && NEAR(g.cx, 2299.5f, 0.01f) && NEAR(g.cy, 1200, 0.01f) && NEAR(g.r, 158, 0.01f) && NEAR(g.ppm, 1, 1e-4f),
          "2560x1440 = LoK's measured disc: %.2f %.2f r %.2f ppm %.3f", g.cx, g.cy, g.r, g.ppm);
    CHECK(tmm_geo(hd, 0, &g) && NEAR(g.cx, 1149.75f, 0.01f) && NEAR(g.cy, 600, 0.01f) && NEAR(g.r, 79, 0.01f) && NEAR(g.ppm, 0.5f, 1e-4f),
          "1280x720 = the M1 shots' disc: %.2f %.2f r %.2f", g.cx, g.cy, g.r);
    CHECK(tmm_geo(win, 0, &g) && NEAR(g.cx, 22 + 2515 - 260.5f * 1415 / 1440, 0.01f), "a fitted 16:9 picture in a wider window");
    CHECK(!tmm_geo(wide, 0, &g), "21:9 picture: no dots");
    CHECK(tmm_geo(hd, 1.08f, &g) && NEAR(g.ppm, 0.54f, 1e-4f), "the ppm override");

    // LoK's slot colours (mm_colour: E83A3A, 3CC850, A855F0) -> 0xAABBGGRR, 0x80 = 1.0
    CHECK(tmm_col(0xE83A3A, 1) == (0x80u << 24 | 0x1du << 16 | 0x1du << 8 | 0x74u), "red %08x", tmm_col(0xE83A3A, 1));
    CHECK(tmm_col(0x3CC850, 1) == (0x80u << 24 | 0x28u << 16 | 0x64u << 8 | 0x1eu), "green %08x", tmm_col(0x3CC850, 1));
    CHECK(tmm_col(0xA855F0, 1) == (0x80u << 24 | 0x78u << 16 | 0x2bu << 8 | 0x54u), "purple %08x (B stays blue-ish, R red)", tmm_col(0xA855F0, 1));
    CHECK((tmm_col(0x0F0F0F, 0.85f) >> 24) == 109, "the rim's 0.85 alpha = 109 / 128");
    CHECK(tmm_col(0xFFFFFF, 2) == 0x80808080u && (tmm_col(0xFFFFFF, -1) >> 24) == 0, "alpha clamped");

    // one dot 20 m ahead (y up = -20): a disc of 8 + 8 quads at (cx, cy - 20 ppm), round in px
    struct SoraTkQuad q[64];
    struct SoraTkMapDot d[5] = {{0, -20, 0xE83A3A, 1}};
    TmmGeo geo;
    int m = tmm_quads(d, 1, hd, 0, q, 64, &geo);
    CHECK(m == TMM_QUADS_PER_DOT, "a dot = %d quads (got %d)", TMM_QUADS_PER_DOT, m);
    CHECK(q[0].flags == (SORA_HUD_Q_SOLID | SORA_HUD_Q_CORNERS) && q[0].tex == 2, "solid corner quads");
    float X, Y;
    to_px(hd, q[0].cx[0], q[0].cy[0], &X, &Y);
    CHECK(NEAR(X, 1149.75f, 0.01f) && NEAR(Y, 590, 0.01f), "the dot's centre %.2f %.2f (20 m = 10 px at 720p)", X, Y);
    float rmin = 1e9f, rmax = 0, wx = 0, hy = 0;
    for (int i = 0; i < 8; i++)
        for (int k = 1; k < 4; k++) {
            float x, y;
            to_px(hd, q[i].cx[k], q[i].cy[k], &x, &y);
            float r = hypotf(x - X, y - Y);
            rmin = fminf(rmin, r), rmax = fmaxf(rmax, r);
            wx = fmaxf(wx, fabsf(x - X)), hy = fmaxf(hy, fabsf(y - Y));
        }
    CHECK(NEAR(rmin, 5, 0.01f) && NEAR(rmax, 5, 0.01f) && NEAR(wx, hy, 0.01f), "the rim disc is round in px: r %.3f..%.3f, w %.3f h %.3f", rmin, rmax, wx, hy);
    CHECK(q[0].ccol[0] == tmm_col(0x0F0F0F, 0.85f) && q[8].ccol[0] == tmm_col(0xE83A3A, 1), "rim first, colour on top");
    to_px(hd, q[8].cx[1], q[8].cy[1], &X, &Y);
    CHECK(NEAR(hypotf(X - 1149.75f, Y - 590), 3.5f, 0.01f), "the colour disc = (10 - 3) px at 1440p");

    // LoK's 400 m north-east friend, camera north: off the disc = a rim arrow (2 quads), tip outward, up-right
    d[0] = (struct SoraTkMapDot){283, -283, 0x3CC850, 1};
    m = tmm_quads(d, 1, hd, 0, q, 64, &geo);
    CHECK(m == 2, "a rim arrow = 2 quads (got %d)", m);
    float tx, ty, bx, by;
    to_px(hd, q[1].cx[0], q[1].cy[0], &tx, &ty);
    to_px(hd, q[1].cx[2], q[1].cy[2], &bx, &by);
    float dt = hypotf(tx - geo.cx, ty - geo.cy), db = hypotf(bx - geo.cx, by - geo.cy);
    CHECK(dt > db && tx > geo.cx && ty < geo.cy && dt < geo.r + 6, "the tip outward up-right on the rim: tip %.1f base %.1f r %.1f", dt, db, geo.r);

    // NaN / alpha 0 skipped, a 5th dot dropped, the cap
    d[0] = (struct SoraTkMapDot){NAN, 0, 0xE83A3A, 1};
    d[1] = (struct SoraTkMapDot){0, 10, 0xE83A3A, 0};
    d[2] = (struct SoraTkMapDot){10, 10, 0xE83A3A, 1};
    d[3] = (struct SoraTkMapDot){-10, 10, 0xE83A3A, 1};
    d[4] = (struct SoraTkMapDot){-10, -10, 0xE83A3A, 1};
    CHECK(tmm_quads(d, 5, hd, 0, q, 64, NULL) == 2 * TMM_QUADS_PER_DOT, "NaN + alpha 0 skipped, the 5th dropped");
    CHECK(tmm_quads(d, 5, hd, 0, q, TMM_QUADS_PER_DOT + 3, NULL) == TMM_QUADS_PER_DOT, "the cap stops at a whole dot");
    CHECK(tmm_quads(d, 5, wide, 0, q, 64, NULL) == -1, "21:9: none");
    printf("%s: %d checks, %d failed\n", fails ? "FAIL" : "PASS", checks, fails);
    return fails != 0;
}
