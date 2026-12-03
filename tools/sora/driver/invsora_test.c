// Host test of the pure parts of tools/sora/driver/sora_totk_invsora.h (Sora in TotK's inventory, LoK sora_invsora.h) and
// sora_totk_padhip.h (the Purah Pad on Sora's hip, LoK sora_slatehip.h), no game.
// Build + run: sh tools/sora/driver/invsora_test.sh
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SORA_INV_HOST
#define SORA_PAD_HOST
#include "sora_totk_invsora.h"
#include "sora_totk_padhip.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int near(double a, double b, double e) { return fabs(a - b) <= e; }

// project a point with the screen camera (eye on +z looking down -z, fovy, 16:9) -> picture fraction (0..1, y down)
static void proj(const double eye[3], float fovy, const float p[3], double *fx, double *fy) {
    double dz = eye[2] - p[2], t = tan(fovy / 2);
    double ny = (p[1] - eye[1]) / (dz * t), nx = (p[0] - eye[0]) / (dz * t * 16.0 / 9.0);
    *fx = 0.5 + nx * 0.5, *fy = 0.5 - ny * 0.5;
}

int main(void) {
    // ---- defaults: new keys start OFF (skill rule), LoK's numbers otherwise
    CHECK(INVSORA_DEFAULT == 3, "invsora default 3 = LoK (s321 lab PASS)");
    CHECK(PADHIP_DEFAULT == 0, "padhip default 0 (LoK 1; not seen drawn in s321)");
    CHECK(PAD_CFG_DEFAULT.snap == 2 && PAD_CFG_DEFAULT.bone == 39, "LoK shsnap 2 on bone 39");
    CHECK(PAD_CFG_DEFAULT.off[0] == 26 && PAD_CFG_DEFAULT.off[1] == -4 && PAD_CFG_DEFAULT.off[2] == -8, "LoK s113 left hip 26 -4 -8 cm");
    CHECK(PAD_CFG_DEFAULT.hand == 1 && PAD_CFG_DEFAULT.hr == 50 && PAD_CFG_DEFAULT.wr == 75, "LoK shhand 1, shhr 50, shwr 75");

    // ---- the inventory screen
    CHECK(inv_pouch_open("AttentionLockOn_00 PauseMenuBG_00 Pouch_00 BoxCursor_00"), "Pouch_00 in the middle");
    CHECK(inv_pouch_open("Pouch_01"), "Pouch_01 alone");
    CHECK(!inv_pouch_open("PauseMenuBG_00 MapPouchX_00 Location_00"), "Pouch_ only at a name's start");
    CHECK(!inv_pouch_open("") && !inv_pouch_open(NULL), "nothing open");

    // ---- the idle clock (LoK mw_clock)
    CHECK(inv_clock(5, 1, 0) == 0, "a 1-frame motion stands still");
    CHECK(near(inv_clock(10, 60, 0), 10, 1e-4), "before the end: the frame itself");
    CHECK(near(inv_clock(70, 60, 0), 10, 1e-4), "loops from 0");
    CHECK(near(inv_clock(70, 60, 20), 30, 1e-4), "loops from the loop frame (20 + (70-20) mod 40)");
    CHECK(near(inv_clock(70, 60, 59.5f), 10, 1e-4), "a loop frame past frames-1 = loop from 0");

    // ---- the screen camera: Sora's feet land at (x, y) of the picture, his height = h %
    InvPlace pl = INV_PLACE_DEFAULT;
    double eye[3], tg[3], fx, fy, hx, hy;
    float fov, feet[3];
    inv_screen_cam(&pl, eye, tg, &fov, feet);
    CHECK(near(fov, 30 * 3.14159265 / 180, 1e-5) && eye[0] == 0 && tg[2] == 0 && near(eye[1], tg[1], 1e-9), "LoK camera: fovy 30, level, down -z");
    proj(eye, fov, feet, &fx, &fy);
    CHECK(near(fx, pl.x / 1000.0, 1e-3) && near(fy, pl.y / 1000.0, 1e-3), "feet at isx/isy: %.4f %.4f", fx, fy);
    float head[3] = {feet[0], feet[1] + 1.65f, feet[2]};
    proj(eye, fov, head, &hx, &hy);
    CHECK(near(fy - hy, pl.h / 100.0, 1e-3), "165 cm = iss %% of the picture: %.4f", fy - hy);
    pl.h = 1;
    inv_screen_cam(&pl, eye, tg, &fov, feet);
    proj(eye, fov, feet, &fx, &fy);
    head[0] = feet[0], head[1] = feet[1] + 1.65f, head[2] = feet[2];
    proj(eye, fov, head, &hx, &hy);
    CHECK(near(fy - hy, 0.10, 1e-3), "iss clamped to 10 %%");

    // ---- facing
    pl = INV_PLACE_DEFAULT;
    CHECK(near(inv_face(&pl, false, 0, 90), -15 * 3.14159265 / 180, 1e-6), "no preview yaw: isface only");
    CHECK(near(inv_face(&pl, true, 10, 40), 15 * 3.14159265 / 180, 1e-5), "isyaw 1: + the preview's turn (30)");
    CHECK(near(inv_face(&pl, true, 170, -170), 5 * 3.14159265 / 180, 1e-5), "the turn wraps (+20 across 180)");
    pl.yaw = 0;
    CHECK(near(inv_face(&pl, true, 10, 40), -15 * 3.14159265 / 180, 1e-6), "isyaw 0: the turn ignored");
    float id[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}, r90[12] = {0, 0, 1, 0, 0, 1, 0, 0, -1, 0, 0, 0}, flat[12] = {1, 0, 0, 0, 0, 0, 1, 0, 0, -1, 0, 0};
    float d = 99;
    CHECK(inv_mtx_yaw(id, &d) && near(d, 0, 1e-4), "identity yaw 0");
    CHECK(inv_mtx_yaw(r90, &d) && near(d, 90, 1e-4), "forward +x = yaw 90: %.3f", d);
    CHECK(!inv_mtx_yaw(flat, &d), "forward straight up/down: no yaw");

    // ---- the Pad: shown (LoK sh_tick)
    PadCfg c = PAD_CFG_DEFAULT;
    c.mode = 0;
    CHECK(!pad_show(&c, true, PAD_HAND), "mode 0: never");
    c.mode = 1;
    CHECK(!pad_show(&c, false, PAD_HIP) && pad_show(&c, true, PAD_HIP) && pad_show(&c, false, PAD_HAND) && pad_show(&c, false, PAD_WORLD),
          "mode 1: events + out of the hip");
    c.mode = 2;
    CHECK(pad_show(&c, false, PAD_HIP), "mode 2: always");

    // ---- the Pad: Link's frame (x = his left, z forward)
    float rel[3], ft[3] = {10, 5, -3};
    float p1[3] = {10, 6, -2};   // 1 m up, 1 m along +z
    pad_to_link(p1, ft, 0, rel);
    CHECK(near(rel[0], 0, 1e-5) && near(rel[1], 1, 1e-5) && near(rel[2], 1, 1e-5), "yaw 0: +z = forward");
    pad_to_link(p1, ft, 3.14159265f / 2, rel);   // facing +x: the +z point is on his left? (x = c*dx - s*dz = -1)
    CHECK(near(rel[0], -1, 1e-5) && near(rel[2], 0, 1e-5), "yaw 90: +z is x -1 (%.3f %.3f)", rel[0], rel[2]);
    float p2[3] = {11, 5, -3};
    pad_to_link(p2, ft, 3.14159265f / 2, rel);
    CHECK(near(rel[2], 1, 1e-5) && near(rel[0], 0, 1e-5), "yaw 90: +x is forward");

    // ---- the Pad: hip / hand / world with the dwell
    c = PAD_CFG_DEFAULT;
    CHECK(pad_state(&c, PAD_HIP, 5, 2.0f) == PAD_HIP, "inside the dwell: no change");
    CHECK(pad_state(&c, PAD_HIP, 21, 0.3f) == PAD_HIP, "30 cm: the hip");
    CHECK(pad_state(&c, PAD_HIP, 21, 0.6f) == PAD_HAND, "60 cm: a hand");
    CHECK(pad_state(&c, PAD_HIP, 21, 0.9f) == PAD_WORLD, "90 cm: the world");
    CHECK(pad_state(&c, PAD_WORLD, 21, 0.1f) == PAD_HIP, "world -> back on the hip (LoK s112)");
    CHECK(pad_state(&c, PAD_HAND, 21, 0.1f) == PAD_HIP, "hand -> hip");
    c.wr = 20;
    CHECK(pad_state(&c, PAD_HIP, 21, 0.6f) == PAD_WORLD, "shwr below shhr = shhr");
    c = PAD_CFG_DEFAULT, c.hand = 0;
    CHECK(pad_state(&c, PAD_WORLD, 0, 2.0f) == PAD_HIP, "shhand 0: always the hip");
    CHECK(!strcmp(pad_state_name(PAD_HAND), "hand"), "names");

    printf("invsora_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
