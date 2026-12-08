// Host test of tools/sora/driver/sora_totk_savept.h's pure part (LoK sora_savept.h's placement, ring and re-arm rules,
// the Save prompt's button), no game. Build + run: sh tools/sora/driver/savept_test.sh
#include <stdio.h>
#define SORA_SV_HOST
#include "sora_totk_savept.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int near(float a, float b, float e) { return fabsf(a - b) <= e; }

// (s320 shrines) the door file (tools/sora/installer/shrines.py's text), the near list, FLIPS. sky = the compiled points.
// The 4 Great Sky Island lines are the generator's own output for them (the same doors as SV_DOOR); the others are made up.
static const char SV_TEXT[] =
    "# TKSH 1: test\n# id\tx\ty\tz\tyaw\tkind\tname (7 doors)\n"
    "Dungeon060\t275.165\t1565.382\t911.742\t-0.26180\tsky\tUkouh Shrine\n"
    "Dungeon061\t709.017\t1689.750\t1383.680\t3.02815\tsky\tGutanbac Shrine\n"
    "Dungeon062\t25.067\t1513.850\t1503.598\t1.57080\tsky\tIn-isa Shrine\n"
    "Dungeon063\t390.495\t2404.007\t1661.954\t-2.09440\tsky\tNachoyah Shrine\n"
    "Dungeon061\t1.0\t2.0\t3.0\t0.0\tsurface\tdouble\n"        // (twice: the first kept)
    "Dungeon100\t1000.0\t100.0\t-2000.0\t0.0\tcave\t\n"         // (no name)
    "Dungeon300\t0\t0\t0\t0\tsurface\tout of range\n"            // (>= SV_MAX: skipped)
    "Dungeon101\tnan\t0\t0\t0\tsurface\tbad\n"                   // (not finite: skipped)
    "garbage\n"
    "Dungeon010\t-177.855\t385.200\t-1169.736\t-1.96350\tcastle\tCastle One";   // (no newline at the end)
static void shrines_checks(float sky[4][3]) {
    CHECK(sv_doors_parse("Dungeon060\t1\t2\t3\t4\tsky\tx\n") == -1 && sv_doors_parse(NULL) == -1, "no TKSH 1 line: not a door file");
    int n = sv_doors_parse(SV_TEXT);
    CHECK(n == 6 && SVD.n == 6 && SVD.from_file, "6 good doors (twice / out of range / nan / garbage skipped): %d", n);
    CHECK(SVD.kinds[0] == 0 && SVD.kinds[1] == 4 && SVD.kinds[2] == 1 && SVD.kinds[3] == 1, "kinds: sky 4, cave 1, castle 1");
    CHECK(SVD.num[0] == 60 && SVD.num[4] == 100 && SVD.num[5] == 10, "file order kept: 60 .. 63, 100, 10");
    CHECK(!strcmp(sv_name(0), "Ukouh Shrine") && !strcmp(sv_name(4), "Dungeon100") && !strcmp(sv_name(5), "Castle One") &&
              !strcmp(sv_name(SV_DBG), "the debug"), "names: the file's, else DungeonNNN; the debug point");
    CHECK(near(SVD.d[1][0], 709.017f, 1e-3f), "Dungeon061 twice: the first kept");
    // the regression: the 4 Great Sky Island points from the file = the compiled ones (s320 world) within 2 mm
    memset(SV.flipd, 0, sizeof SV.flipd);
    for (int i = 0; i < SVD.n; i++) sv_place(i);
    for (int i = 0; i < 4; i++)
        CHECK(near(SV.pos[i][0], sky[i][0], 2e-3f) && near(SV.pos[i][1], sky[i][1], 1e-4f) && near(SV.pos[i][2], sky[i][2], 2e-3f),
              "Sky Island point %d from the file = the compiled one (%.3f %.3f %.3f vs %.3f %.3f %.3f)", i, SV.pos[i][0], SV.pos[i][1],
              SV.pos[i][2], sky[i][0], sky[i][1], sky[i][2]);
    // FLIPS by Dungeon number
    CHECK(sv_flips("100, 10;x,999,-3") == 2 && SV.flipd[100] && SV.flipd[10] && !SV.flipd[60], "FLIPS 100,10 (999 / -3 ignored)");
    float before = SV.pos[4][0];
    sv_place(4);
    CHECK(near(SV.pos[4][0], 1000.0f + 10.5f, 1e-3f) && near(before, 1000.0f - 10.5f, 1e-3f), "Dungeon100 flipped: the other side");
    memset(SV.flipd, 0, sizeof SV.flipd);
    for (int i = 0; i < SVD.n; i++) sv_place(i), SV.armed[i] = true, SV.isnear[i] = false;
    // the near list: at Ukouh's point only Ukouh is within 100 m; a 30 m move or 1 s makes it due; far away = Ukouh leaves it
    SV.near_ok = false;
    float p[3] = {SV.pos[0][0], SV.pos[0][1], SV.pos[0][2]};
    CHECK(sv_near_due(p, 0), "first: due");
    int left[SV_MAX], nl = -1;
    CHECK(sv_near_build(p, 5000, left, &nl) == 1 && SV.nlist[0] == 0 && nl == 0 && SV.isnear[0], "at Ukouh: 1 near (Ukouh), none left");
    CHECK(!sv_near_due(p, 5999), "not due 999 ms later, same place");
    CHECK(sv_near_due(p, 6000), "due after 1 s");
    float q[3] = {p[0] + 24.0f, p[1], p[2]};
    CHECK(!sv_near_due(q, 5100), "a 24 m move: not due");
    q[0] = p[0] + 26.0f;
    CHECK(sv_near_due(q, 5100), "a 26 m move: due");
    SV.armed[0] = false;   // (Sora used it)
    float far[3] = {1000.0f, 100.0f, -2000.0f};
    CHECK(sv_near_build(far, 7000, left, &nl) == 1 && SV.nlist[0] == 4 && nl == 1 && left[0] == 0 && SV.armed[0] && !SV.isnear[0],
          "teleport to Dungeon100's door: only it near; Ukouh left the list and is re-armed");
    float none[3] = {-3000.0f, 0, 3000.0f};
    CHECK(sv_near_build(none, 8000, left, &nl) == 0 && nl == 1 && left[0] == 4, "nowhere near: 0 near, Dungeon100 left");
    // 152 doors spread like TotK's (a 12 x 13 grid 500 m apart): the near list holds at most a few
    char *big = malloc(200 * 64), *w = big;
    w += sprintf(w, "# TKSH 1\n");
    for (int i = 0; i < 152; i++) w += sprintf(w, "Dungeon%03d\t%d.0\t100.0\t%d.0\t0.0\tsurface\t\n", i, (i % 12) * 500 - 3000, (i / 12) * 500 - 3000);
    CHECK(sv_doors_parse(big) == 152 && SVD.kinds[0] == 152, "152 doors read");
    free(big);
    for (int i = 0; i < SVD.n; i++) sv_place(i), SV.isnear[i] = false;
    float mid[3] = {-3000.0f, 100.0f, -3000.0f};
    CHECK(sv_near_build(mid, 9000, NULL, NULL) == 1, "152 doors 500 m apart: 1 near (%d)", SV.nnear);
    // optional: the generator's real file (SV_DOORS_FILE=<sora-data/world/totk_shrines.txt>): all 152, the 4 Sky points as compiled
    const char *fp = getenv("SV_DOORS_FILE");
    if (fp && *fp) {
        FILE *f = fopen(fp, "rb");
        char *buf = malloc(256 * 1024);
        size_t got = f && buf ? fread(buf, 1, 256 * 1024 - 1, f) : 0;
        if (f) fclose(f);
        if (buf) buf[got] = 0;
        int nf = buf ? sv_doors_parse(buf) : -1;
        free(buf);
        CHECK(nf == 152 && SVD.kinds[0] == 90 && SVD.kinds[1] == 32 && SVD.kinds[2] == 29 && SVD.kinds[3] == 1,
              "%s: 152 doors (surface 90, sky 32, cave 29, castle 1): %d (%d %d %d %d)", fp, nf, SVD.kinds[0], SVD.kinds[1], SVD.kinds[2],
              SVD.kinds[3]);
        bool seen[SV_MAX] = {0};
        int distinct = 0;
        for (int i = 0; i < SVD.n; i++) distinct += !seen[SVD.num[i]], seen[SVD.num[i]] = true;
        CHECK(distinct == 152 && seen[0] && seen[151], "Dungeon000 .. Dungeon151, each once");
        int sky_ok = 0;
        for (int i = 0; i < SVD.n; i++) {
            sv_place(i);
            int s = SVD.num[i] - 60;
            if (s >= 0 && s < 4 && near(SV.pos[i][0], sky[s][0], 2e-3f) && near(SV.pos[i][1], sky[s][1], 1e-4f) &&
                near(SV.pos[i][2], sky[s][2], 2e-3f))
                sky_ok++;
        }
        CHECK(sky_ok == 4, "the file's 4 Great Sky Island points = the compiled ones within 2 mm (%d of 4)", sky_ok);
        printf("savept_test: read %s (%d doors)\n", fp, nf);
    }
}

int main(void) {
    // ---- LoK's compiled defaults (sora_savept.h SV = {...}); ON by default in Tears since s320 0334b59 (user: flip what passes)
    CHECK(SV.on == 1, "TOTK_SORA_SAVEPT default 1 (LoK, s320 flip)");
    CHECK(SV.fx == 1 && SV.log == 1 && SV.r == 18 && SV.size == 45 && SV.side == 105 && SV.fwd == 10 && SV.menu == 1 && SV.rcslot == 1,
          "LoK's defaults: fx 1 log 1 r 18 size 45 side 105 fwd 10 menu 1 rcslot 1");
    CHECK(SV.tab_btn == 7 && SV.tab_n == 1 && SV.tab_delay == 700 && SV.tab_gap == 250, "tab jump: R once after 700 ms, 250 ms apart (LoK)");
    // ---- the doors (S320_HELPER_RECON2 R10)
    CHECK(near(SV_DOOR[0][0], 275.165f, 1e-3f) && near(SV_DOOR[0][3], -0.2618f, 1e-4f), "Ukouh's door");
    CHECK(near(SV_DOOR[1][3], 3.14159265f - 0.1134f, 1e-3f), "Gutanbac: Rotate [-pi, 0.1134, -pi] = yaw pi - 0.1134");
    CHECK(near(SV_DOOR[3][3], -3.14159265f + 1.0472f, 1e-3f), "Nachoyah: Rotate [-pi, -1.0472, -pi] = yaw -pi + 1.0472");
    for (int i = 0; i < SV_NDOOR; i++) CHECK(SV_DOOR[i][4] > 0, "door %d known", i);
    // ---- sv_place: door + forward x 1.0 m - (cos, -sin) x 10.5 m (LoK's formula, written out again)
    sv_doors_sky();   // (s320 shrines: the compiled fallback = the s320 world points)
    CHECK(SVD.n == 4 && SVD.num[0] == 60 && SVD.num[3] == 63 && !SVD.from_file, "the 4 compiled doors = Dungeon060..063");
    for (int i = 0; i < SV_NDOOR; i++) sv_place(i);
    for (int i = 0; i < SV_NDOOR; i++) {
        double r = SV_DOOR[i][3];
        double x = SV_DOOR[i][0] + sin(r) * 1.0 - cos(r) * 10.5, z = SV_DOOR[i][2] + cos(r) * 1.0 + sin(r) * 10.5;
        CHECK(near(SV.pos[i][0], (float)x, 1e-3f) && near(SV.pos[i][2], (float)z, 1e-3f) && SV.pos[i][1] == SV_DOOR[i][1],
              "point %d at %.3f %.3f (got %.3f %.3f)", i, x, z, SV.pos[i][0], SV.pos[i][2]);
        float dx = SV.pos[i][0] - SV_DOOR[i][0], dz = SV.pos[i][2] - SV_DOOR[i][2];
        CHECK(near(sqrtf(dx * dx + dz * dz), sqrtf(1.0f + 10.5f * 10.5f), 1e-3f), "point %d is 10.55 m from its door", i);
    }
    CHECK(near(SV.pos[2][0], 26.067f, 1e-2f) && near(SV.pos[2][2], 1514.098f, 1e-2f), "In-isa (yaw pi/2): 1 m +x, 10.5 m +z");
    SV.flipd[62] = true, sv_place(2);
    CHECK(near(SV.pos[2][0], 26.067f, 1e-2f) && near(SV.pos[2][2], 1493.098f, 1e-2f), "In-isa flipped: the other side");
    SV.flipd[62] = false, sv_place(2);
    sv_place(-1), sv_place(SV_NDOOR);   // (no door: nothing written)
    float sky[4][3];
    memcpy(sky, SV.pos, sizeof sky);
    // ---- the ring: inside < 1.8 m and |dy| < 2 m; one refill per entry; re-armed beyond 4.3 m
    int i = 0;
    SV.armed[i] = true;
    float c[3] = {SV.pos[i][0], SV.pos[i][1], SV.pos[i][2]}, p[3];
    memcpy(p, c, sizeof p);
    p[0] += 5.0f;
    SV.inside = 0;
    CHECK(sv_step(i, p) == 0 && SV.inside == 0, "5 m out: nothing");
    p[0] = c[0] + 1.79f;
    SV.inside = 0;
    CHECK(sv_step(i, p) == 1 && SV.inside == 1 && !SV.armed[i], "1.79 m in, armed: the refill, inside = 1");
    SV.inside = 0;
    CHECK(sv_step(i, p) == 0 && SV.inside == 1, "still in: no second refill, still inside");
    p[0] = c[0] + 4.2f;
    SV.inside = 0;
    CHECK(sv_step(i, p) == 0 && SV.inside == 0 && !SV.armed[i], "4.2 m: out, not re-armed yet (r + 2.5 = 4.3)");
    p[0] = c[0] + 1.0f;
    CHECK(sv_step(i, p) == 0, "back in without re-arming: nothing");
    p[0] = c[0] + 4.4f;
    sv_step(i, p);
    CHECK(SV.armed[i], "4.4 m: re-armed");
    p[0] = c[0] + 1.81f;
    SV.inside = 0;
    CHECK(sv_step(i, p) == 0 && SV.inside == 0, "1.81 m: not inside");
    p[0] = c[0], p[1] = c[1] + 2.1f;
    CHECK(sv_step(i, p) == 0 && SV.inside == 0 && SV.armed[i], "2.1 m above: not inside");
    p[1] = c[1] - 1.9f;
    CHECK(sv_step(i, p) == 1 && SV.inside == 1, "1.9 m below: inside, refill");
    SV.r = 30, SV.armed[i] = true;
    p[0] = c[0] + 2.9f, p[1] = c[1];
    CHECK(sv_step(i, p) == 1, "TOTK_SORA_SAVEPT_R 30: 2.9 m is in");
    SV.r = 18;
    // ---- the debug point (LoK savehere): not armed at the feet
    memcpy(SV.pos[SV_DBG], c, sizeof c), SV.armed[SV_DBG] = false, SV.inside = 0;
    CHECK(sv_step(SV_DBG, c) == 0 && SV.inside == SV_DBG + 1, "debug point at the feet: inside, no refill until re-armed");
    // ---- the prompt's button + the offer
    CHECK(sv_tri_bit(true) == 1ull && sv_tri_bit(false) == 4ull, "Triangle = Switch A with KH2's layout, X without (LoK BTN_CLIMB)");
    CHECK(SV_PLUS == 0x400ull, "+ = bit 10");
    SV.on = 1, SV.menu = 1, SV.inside = 1, SV.tri_cool = 0;
    CHECK(sv_offer(10), "on + menu 1 + inside: offered");
    SV.tri_cool = 2000;
    CHECK(!sv_offer(1999) && sv_offer(2000), "after a use: not before tri_cool");
    SV.menu = 2;
    CHECK(!sv_offer(5000), "menu 2: no prompt");
    SV.menu = 1, SV.inside = 0;
    CHECK(!sv_offer(5000), "outside: no prompt");
    SV.on = 0, SV.inside = 1;
    CHECK(!sv_offer(5000), "off: no prompt");
    shrines_checks(sky);
    CHECK(sv_clampi(500, 5, 100) == 100 && sv_clampi(1, 5, 100) == 5 && sv_clampi(18, 5, 100) == 18, "clamps");
    {   // (s323 env) LoK sv_snap: 6 m above to 10 m below, a floor (normal y > 0.5) -> 5 cm above it, else unchanged
        float pos[3] = {10, 100, 20}, a[3], b[3], h[3] = {10, 98.5f, 20}, nf[3] = {0, 0.9f, 0}, nw[3] = {0.9f, 0.3f, 0};
        sv_snap_ray(pos, a, b);
        CHECK(a[0] == 10 && a[2] == 20 && a[1] == 106 && b[1] == 90 && b[0] == 10 && b[2] == 20, "snap ray ends");
        CHECK(fabsf(sv_snap_y(100, 1, h, nf) - 98.55f) < 1e-4f, "snap: floor hit -> +5 cm");
        CHECK(sv_snap_y(100, 1, h, nw) == 100, "snap: a wall (normal y 0.3) -> unchanged");
        CHECK(sv_snap_y(100, 0, h, nf) == 100 && sv_snap_y(100, -1, h, nf) == 100, "snap: no hit / no ray -> unchanged");
        sv_doors_sky();
        SV.snap_ms[0] = 123, sv_place(0);
        CHECK(SV.snap_ms[0] == 0, "a new place is snapped again (LoK sv_place)");
    }
    printf("savept_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
