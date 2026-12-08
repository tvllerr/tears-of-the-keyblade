// Host test of the pure part of tools/sora/driver/sora_totk_gameover.h (KH2's Game Over float, LoK sora.c gameover_*), no game.
// Build + run: sh tools/sora/driver/gameover_test.sh [out dir]. Reads the dev bake D:/SoraBotW/data/gameover_pose.bin when it
// is there (TOTK_SORA_GO_POSE = another path); without it those checks are skipped (said once).
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SORA_GO_HOST
#include "sora_totk_gameover.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int near(double a, double b, double e) { return fabs(a - b) <= e; }

// the picture's vertical fraction (0 top .. 1 bottom) of point p under a look-at camera eye -> target with world up, fovy
static double frac_y(const double eye[3], const double tg[3], float fovy, const float p[3]) {
    double f[3] = {tg[0] - eye[0], tg[1] - eye[1], tg[2] - eye[2]}, l = sqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
    for (int i = 0; i < 3; i++) f[i] /= l;
    double r[3] = {f[1] * 0 - f[2] * 1, f[2] * 0 - f[0] * 0, f[0] * 1 - f[1] * 0};   // f x up
    double rl = sqrt(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]);
    for (int i = 0; i < 3; i++) r[i] /= rl;
    double u[3] = {r[1] * f[2] - r[2] * f[1], r[2] * f[0] - r[0] * f[2], r[0] * f[1] - r[1] * f[0]};   // r x f
    double d[3] = {p[0] - eye[0], p[1] - eye[1], p[2] - eye[2]};
    double z = d[0] * f[0] + d[1] * f[1] + d[2] * f[2], y = d[0] * u[0] + d[1] * u[1] + d[2] * u[2];
    return 0.5 - 0.5 * (y / z) / tan(fovy / 2);
}

int main(void) {
    // ---- defaults: the new key starts OFF (skill rule), LoK's numbers otherwise (sora.c:2132)
    CHECK(GO_DEFAULT == 1, "TOTK_SORA_KH2GO default 1 after the s323 live PASS (LoK 1)");
    CHECK(GO_CFG_LOK.on == 1 && GO_CFG_LOK.hold == 0 && GO_CFG_LOK.fade == 800 && GO_CFG_LOK.dist == 900 && GO_CFG_LOK.el == 8 &&
          GO_CFG_LOK.yaw == 0 && GO_CFG_LOK.spin == 0 && GO_CFG_LOK.fov == 30 && GO_CFG_LOK.sy == 55 && GO_CFG_LOK.kb == 0 &&
          GO_CFG_LOK.log == 1, "LoK g_kh2go 1, gohold 0, gofade 800, godist 900, goel 8, goyaw 0, gospin 0, gofov 30, gosy 55, gokb 0, golog 1");

    // ---- TotK's Game Over screen (VERIFIED name: GameOver_00, s321 m1 log)
    CHECK(go_screen_open("AttentionLockOn_00 EnemyInfo_00 PlayerStatus_00 GameOver_00"), "the s321 m1 screens line");
    CHECK(go_screen_open("GameOver_01"), "a sibling");
    CHECK(!go_screen_open("PauseMenuBG_00 MyGameOver_00 Location_00"), "GameOver_ only at a name's start");
    CHECK(!go_screen_open("") && !go_screen_open(NULL), "nothing open");

    // ---- the bake reader (LoK gameover_ready)
    {
        size_t poses = 3, n = 24 + poses * GO_BONES * 12 * sizeof(float);
        uint8_t *b = calloc(1, n);
        uint32_t h[4] = {0x50524B53u, 1, 1, GO_BONES};
        uint16_t slot = 252, np = (uint16_t)poses;
        uint32_t off = 24;
        memcpy(b, h, 16), memcpy(b + 16, &slot, 2), memcpy(b + 18, &np, 2), memcpy(b + 20, &off, 4);
        float *v = (float *)(b + 24);
        v[1 * GO_BONES * 12 + 9] = 7.0f;   // (pose 1, bone 0, x)
        float *p = NULL;
        CHECK(go_pose_parse(b, n, &p) == 3 && p && p[GO_BONES * 12 + 9] == 7.0f, "a 3-pose synthetic bake");
        free(p);
        CHECK(go_pose_parse(b, n - 4, &p) == 0 && !p, "a short file: refused");
        h[3] = 228, memcpy(b, h, 16);
        CHECK(go_pose_parse(b, n, &p) == 0 && !p, "another bone count: refused");
        h[3] = GO_BONES, h[0] = 0x50524B54u, memcpy(b, h, 16);
        CHECK(go_pose_parse(b, n, &p) == 0 && !p, "not SKRP: refused");
        free(b);
    }
    const char *path = getenv("TOTK_SORA_GO_POSE");
    if (!path || !*path) path = "D:/SoraBotW/data/gameover_pose.bin";
    FILE *f = fopen(path, "rb");
    float *pose = NULL;
    int np = 0;
    if (f) {
        fseek(f, 0, SEEK_END);
        long n = ftell(f);
        fseek(f, 0, SEEK_SET);
        uint8_t *b = malloc((size_t)n);
        if (fread(b, 1, (size_t)n, f) == (size_t)n) np = go_pose_parse(b, (size_t)n, &pose);
        fclose(f);
        free(b);
        CHECK(np == 301, "the real bake: 301 poses (LoK: 60 Hz ticks 0..300), got %d", np);
        if (pose) {
            float c[3];
            go_centre(pose, c);
            printf("bake %s: %d poses, centre %.1f %.1f %.1f cm\n", path, np, c[0], c[1], c[2]);
            CHECK(c[1] > 20 && c[1] < 200, "his centre is up off the ground (lying in the air), %.1f cm", c[1]);
            // pose n-1 = pose 0 (a seamless loop, LoK)
            double dmax = 0;
            for (int k = 0; k < GO_SORA_BONES * 12; k++) dmax = fmax(dmax, fabs(pose[k] - pose[(size_t)(np - 1) * GO_BONES * 12 + k]));
            CHECK(dmax < 0.5, "the last pose = the first (max %.3f)", dmax);
            // the blend between poses
            float *out = malloc(sizeof(float) * GO_BONES * 12);
            go_bones_at(pose, np, 10.5f, out);
            CHECK(near(out[9], (pose[10 * GO_BONES * 12 + 9] + pose[11 * GO_BONES * 12 + 9]) / 2, 1e-3), "tick 10.5 = half way 10 -> 11");
            go_bones_at(pose, np, 299.9f, out);
            CHECK(isfinite(out[9]), "the last tick reads inside the bake");
            // LoK keyblade_hide = rgc_hide_bones(bones, 178, 228, 240)
            go_kb_hide(out);
            int ok = 1;
            for (int b = GO_SORA_BONES; b < GO_BONES; b++) {
                for (int k = 0; k < 9; k++) ok &= out[b * 12 + k] == 0;
                for (int k = 9; k < 12; k++) ok &= out[b * 12 + k] == out[GO_KB_PARENT * 12 + k];
            }
            CHECK(ok, "the Keyblade's 12 bones collapsed onto the palm (bone 178)");
            free(out);
            // the camera: LoK's numbers put his centre 55 % down the picture, 9 m away
            double eye[3], tg[3];
            float fovy;
            go_camera(&GO_CFG_LOK, c, 0.01f, 0, eye, tg, &fovy);
            float cm[3] = {c[0] * 0.01f, c[1] * 0.01f, c[2] * 0.01f};
            double fy = frac_y(eye, tg, fovy, cm), d = sqrt((eye[0] - cm[0]) * (eye[0] - cm[0]) + (eye[1] - cm[1]) * (eye[1] - cm[1]) + (eye[2] - cm[2]) * (eye[2] - cm[2]));
            printf("camera eye %.2f %.2f %.2f -> %.2f %.2f %.2f fovy %.3f: centre at %.3f of the height, %.2f m away\n", eye[0], eye[1], eye[2],
                   tg[0], tg[1], tg[2], fovy, fy, d);
            CHECK(near(fy, 0.55, 0.002), "his centre 55 %% down (gosy), got %.4f", fy);
            CHECK(near(fovy, 30 * 3.14159265 / 180, 1e-5), "fovy 30 deg");
            CHECK(eye[2] > cm[2] + 8.5 && eye[1] > cm[1], "the camera on his +z side, 8 deg up");
            GoCfg sp = GO_CFG_LOK;
            sp.spin = 90;
            double e2[3], t2[3];
            go_camera(&sp, c, 0.01f, 1000, e2, t2, &fovy);
            CHECK(near(e2[0] - cm[0], 9 * cos(8 * 3.14159265 / 180), 0.15) && fabs(e2[2] - cm[2]) < 0.2, "gospin 90: after 1 s on his +x side");
            free(pose);
        }
    } else printf("(no %s: the real-bake checks skipped)\n", path);

    // ---- the clock + the fade (LoK)
    CHECK(go_tick(0, 301) == 0 && near(go_tick(1000, 301), 60, 1e-3) && near(go_tick(5000, 301), 0, 1e-3), "60 Hz ticks, 300 = 0 again");
    CHECK(go_tick(1000, 1) == 0, "a one-pose bake stands still");
    CHECK(go_fade(800, 0) == 1 && near(go_fade(800, 400), 0.5, 1e-6) && go_fade(800, 800) == 0 && go_fade(0, 0) == 0, "the fade 1 -> 0 over 800 ms");

    printf("%s: %d checks, %d failed\n", g_fail ? "FAIL" : "PASS", g_n, g_fail);
    return g_fail ? 1 : 0;
}
