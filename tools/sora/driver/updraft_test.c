// Host test of Tears' updraft lift (tools/sora/driver/sora_totk_updraft.h, s322 updraft) against Legend of Kairi's own code,
// no game. Build + run: sh tools/sora/driver/updraft_test.sh [table file]
// The reference: LoK's runtime/sora_updraft.h (D:/SoraBotW/src/sw-a41, included with its SORA_UPDRAFT_TEST: the pure part)
// and LoK sora.c's glide section 5 updraft block + fireup_at (copied verbatim below). Same table text / points -> the same
// parse result, column, push and lift. An optional real table (updrafts.py's output; arg 1) must parse with both.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SORA_UPDRAFT_TEST
#include "sora_updraft.h"   // (LoK, -I sw-a41/runtime)
#define TUD_HOST
#include "sora_totk_updraft.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ================= LoK sora.c, verbatim but for the arguments (section 5's block :9652-9656, fireup_at's test :2335-2337)
static void lok_lift(const float push[3], int g_updraft_k, float to_u, float kh, float move[2], float *dz) {
    float k = (float)g_updraft_k / 100.0f / to_u / 60.0f;  // (u/s -> cm per KH frame)
    move[0] += push[0] * k * kh, move[1] += push[2] * k * kh;
    *dz += push[1] * k * kh;
}
static bool lok_fire_in(const float p[3], const float o[3], int g_fireup_r, int g_fireup_h) {
    float r = g_fireup_r / 10.0f, h = g_fireup_h / 10.0f;
    float dx = p[0] - o[0], dy = p[1] - o[1], dz = p[2] - o[2];
    return !(dx * dx + dz * dz > r * r || dy < 0 || dy > h);
}

static unsigned g_seed = 12345;
static float rnd(float lo, float hi) { g_seed = g_seed * 1103515245u + 12345u; return lo + (hi - lo) * ((g_seed >> 8) & 0xffffff) / (float)0xffffff; }

static void rot(float rx, float ry, float rz, float R[9]) {   // (updrafts.py rot_matrix: R = Rz Ry Rx, rows)
    float cx = cosf(rx), sx = sinf(rx), cy = cosf(ry), sy = sinf(ry), cz = cosf(rz), sz = sinf(rz);
    float m[9] = {cz * cy, cz * sy * sx - sz * cx, cz * sy * cx + sz * sx, sz * cy, sz * sy * sx + cz * cx, sz * sy * cx - cz * sx, -sy, cy * sx, cy * cx};
    memcpy(R, m, sizeof m);
}

static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *b = malloc((size_t)n + 1);
    size_t got = fread(b, 1, (size_t)n, f);
    fclose(f);
    b[got] = 0;
    return b;
}

int main(int argc, char **argv) {
    static Updraft lt[UPDRAFT_MAX];
    static TudCol tt[TUD_MAX];
    // 1. parse: good + bad texts, the same verdict and rows
    const char *texts[] = {
        "updrafts v1 2\n1 2 3 1 0 0 0 1 0 0 0 1 4 5 6 30\n-10.5 20 7 0.7071 0 -0.7071 0 1 0 0.7071 0 0.7071 2 3 2 15\n",
        "updrafts v1 1\r\n\r\n 0 0 0 1 0 0 0 1 0 0 0 1 1 1 1 30 \r\n",
        "updrafts v1 0\n",
        "updrafts v2 1\n0 0 0 1 0 0 0 1 0 0 0 1 1 1 1 30\n",
        "updrafts v1 2\n0 0 0 1 0 0 0 1 0 0 0 1 1 1 1 30\n",
        "updrafts v1 1\n0 0 0 1 0 0 0 1 0 0 0 1 1 1 1\n",
        "updrafts v1 1\n0 0 0 1 0 0 0 1 0 0 0 1 1 1 1 30 9\n",
        "updrafts v1 1\n0 0 0 1 0 0 0 1 0 0 0 1 -1 1 1 30\n",
        "updrafts v1 1\n0 0 0 1 0 0 0 1 0 0 0 1 1 1 1 nan\n",
        "updrafts v1 1\n0 0 0 1 0 0 0 1 0 0 0 1 1 1 1 30\n0 0 0 1 0 0 0 1 0 0 0 1 1 1 1 30\n",
        "updrafts v1 99999\n",
        "",
    };
    for (unsigned i = 0; i < sizeof texts / sizeof *texts; i++) {
        const char *w1, *w2;
        int a = updraft_parse(texts[i], lt, UPDRAFT_MAX, &w1), b = tud_parse(texts[i], tt, TUD_MAX, &w2);
        CHECK(a == b && !strcmp(w1, w2), "text %u: LoK %d (%s) vs Tears %d (%s)", i, a, w1, b, w2);
        for (int r = 0; r < a; r++) CHECK(!memcmp(&lt[r], &tt[r], sizeof tt[r]), "text %u row %d differs", i, r);
    }
    CHECK(tud_parse(NULL, tt, TUD_MAX, NULL) == -1, "NULL text");

    // 2. find + lift: random columns (rotated, scaled) and points, the same column, push and lift
    int nin = 0;
    for (int trial = 0; trial < 200; trial++) {
        int n = 1 + trial % 8;
        for (int i = 0; i < n; i++) {
            float R[9];
            rot(rnd(-3.2f, 3.2f) * (trial % 3 == 0), rnd(-3.2f, 3.2f), rnd(-0.3f, 0.3f) * (trial % 2), R);
            Updraft u = {{rnd(-50, 50), rnd(-10, 10), rnd(-50, 50)}, {0}, {rnd(0.5f, 20), rnd(1, 40), rnd(0.5f, 20)}, trial % 5 ? 30.0f : 15.0f};
            memcpy(u.r, R, sizeof R);
            lt[i] = u;
            memcpy(&tt[i], &u, sizeof u);
        }
        for (int k = 0; k < 500; k++) {
            float p[3] = {rnd(-80, 80), rnd(-20, 90), rnd(-80, 80)}, pa[3] = {0}, pb[3] = {0};
            int a = updraft_find(lt, n, p, pa), b = tud_find(tt, n, p, pb);
            CHECK(a == b && !memcmp(pa, pb, sizeof pa), "trial %d point %d: LoK col %d vs Tears %d", trial, k, a, b);
            if (a < 0) continue;
            nin++;
            float kh = rnd(0.5f, 4), ma[2] = {rnd(-30, 30), rnd(-30, 30)}, mb[2] = {ma[0], ma[1]}, da = rnd(-3, 0), db = da;
            int kp = trial % 4 == 0 ? 100 : 50;
            lok_lift(pa, kp, 0.01f, kh, ma, &da);
            tud_apply(pb, kp, kh, mb, &db);
            CHECK(fabsf(ma[0] - mb[0]) < 1e-4f && fabsf(ma[1] - mb[1]) < 1e-4f && fabsf(da - db) < 1e-4f, "lift differs: %f %f %f vs %f %f %f", ma[0], ma[1], da, mb[0], mb[1], db);
        }
    }
    CHECK(nin > 1000, "only %d points fell in a column", nin);
    // a known case: an upright default column (30 m/s) at LoK's 50 %: +25 cm a KH frame (= 15 m/s), sink 2 cm/f -> rising 23
    {
        TudCol c = {{0, 100, 0}, {1, 0, 0, 0, 1, 0, 0, 0, 1}, {5, 20, 5}, 30};
        float p[3] = {1, 110, -2}, push[3], mv[2] = {0, 0}, dz = -2.0f;
        CHECK(tud_find(&c, 1, p, push) == 0 && push[1] == 30 && push[0] == 0 && push[2] == 0, "upright column");
        tud_apply(push, 50, 1.0f, mv, &dz);
        CHECK(fabsf(dz - 23.0f) < 1e-4f, "dz %f (want 23)", dz);
        float below[3] = {1, 99.9f, -2}, above[3] = {1, 140.1f, -2}, side[3] = {5.1f, 110, 0};
        CHECK(tud_find(&c, 1, below, push) < 0 && tud_find(&c, 1, above, push) < 0 && tud_find(&c, 1, side, push) < 0, "column edges");
        // a Side column (Rotate x -90 deg: its up = world -z... R's y column)
        TudCol s;
        rot(-1.5707963f, 0, 0, s.r);
        s.pos[0] = s.pos[1] = s.pos[2] = 0, s.half[0] = s.half[1] = s.half[2] = 10, s.push = 30;
        float q[3] = {0, 0, 0}, sp[3];
        CHECK(tud_find(&s, 1, q, sp) == 0 && fabsf(sp[1]) < 1e-4f && fabsf(fabsf(sp[2]) - 30) < 1e-3f, "side column push %f %f %f", sp[0], sp[1], sp[2]);
    }

    // 3. fire: LoK fireup_at's test at LoK's numbers and others
    for (int k = 0; k < 20000; k++) {
        float o[3] = {rnd(-5, 5), rnd(-5, 5), rnd(-5, 5)}, p[3] = {o[0] + rnd(-3, 3), o[1] + rnd(-2, 20), o[2] + rnd(-3, 3)};
        int r = k % 3 ? 15 : 1 + k % 40, h = k % 3 ? 150 : 1 + k % 200;
        CHECK(lok_fire_in(p, o, r, h) == tud_fire_in(p, o, r / 10.0f, h / 10.0f), "fire point %d", k);
    }
    {   // LoK's numbers: 20 m/s up x 50 % = +16.67 cm a KH frame (10 m/s)
        float push[3] = {0, 200 / 10.0f, 0}, mv[2] = {0, 0}, dz = 0;
        tud_apply(push, 50, 1, mv, &dz);
        CHECK(fabsf(dz - 1000.0f / 60.0f) < 1e-3f, "fire lift %f", dz);
    }
    {   // (s322 updraft2) the column gate: TotK's wind at Link along the column's up axis >= min m/s
        float up[3] = {0, 1, 0}, side[3] = {0, 0, -1};
        float on[3] = {0.3f, 4.6f, -0.2f}, off[3] = {0, 0, 0}, weak[3] = {0, 0.9f, 0}, down[3] = {0, -8, 0}, gust[3] = {0, 0.5f, -12};
        float env[3] = {-0.46f, 0, 5.03f};   // (MEASURED s322 updraft2 a1: Rito's own wind at Link, no column)
        CHECK(tud_gate_on(on, up, 1.0f) && !tud_gate_on(off, up, 1.0f) && !tud_gate_on(weak, up, 1.0f) && !tud_gate_on(down, up, 1.0f), "gate up");
        CHECK(!tud_gate_on(env, up, 1.0f), "the place's own horizontal wind never opens an upright column");
        CHECK(tud_gate_on(gust, side, 1.0f) && !tud_gate_on(on, side, 1.0f), "gate side column");
        CHECK(tud_gate_on(off, up, 0.0f), "min 0 = a zero wind passes");
        // the gust above the place's slow wind (Tulin): MEASURED c1 weather wind 2-5 m/s, jitter ~1.5 m/s each 0.25 s
        float base[3], g[3];
        bool bok = false;
        float w0[3] = {3.0f, 0, -4.0f};
        CHECK(tud_gust(w0, base, &bok, 0.25f, 3.0f, g) < 1e-6f && bok, "first read = base");
        float worst = 0;
        for (int k = 0; k < 400; k++) {   // 100 s of weather wind turning + jitter: never a gust of 8 m/s
            float a = k * 0.01f, wj[3] = {5 * sinf(a) + rnd(-1.5f, 1.5f), 0, -5 * cosf(a) + rnd(-1.5f, 1.5f)};
            float m = tud_gust(wj, base, &bok, 0.25f, 3.0f, g);
            if (m > worst) worst = m;
        }
        CHECK(worst < 8.0f, "weather wind read as a gust %.2f", worst);
        float wg[3] = {base[0] + 20, base[1], base[2] - 15};   // a 25 m/s gust on top
        CHECK(fabsf(tud_gust(wg, base, &bok, 0.25f, 3.0f, g) - 25) < 1e-3f && fabsf(g[0] - 20) < 1e-3f && fabsf(g[2] + 15) < 1e-3f, "gust %f %f %f", g[0], g[1], g[2]);
        float mv[2] = {0, 0}, dz = 0;   // (LoK's lift rule on a wind vector: 50 % of 12 m/s along -z = 10 cm a KH frame)
        tud_apply(gust, 50, 1, mv, &dz);
        CHECK(fabsf(mv[1] + 10.0f) < 1e-3f && fabsf(mv[0]) < 1e-6f && fabsf(dz - 0.5f * 50.0f / 60.0f) < 1e-3f, "wind lift %f %f %f", mv[0], mv[1], dz);
    }

    // 4. the real table (updrafts.py's output), when given: both parsers, every row in its own column
    if (argc > 1) {
        char *txt = slurp(argv[1]);
        CHECK(txt != NULL, "no table %s", argv[1]);
        if (txt) {
            const char *w1, *w2;
            int a = updraft_parse(txt, lt, UPDRAFT_MAX, &w1), b = tud_parse(txt, tt, TUD_MAX, &w2);
            CHECK(a == b && a >= 40, "real table: LoK %d (%s) Tears %d (%s)", a, w1, b, w2);
            int self = 0, w15 = 0, w30 = 0;
            for (int i = 0; i < b; i++) {
                float c[3], push[3];   // (center = pos + up * half.y)
                for (int k = 0; k < 3; k++) c[k] = tt[i].pos[k] + tt[i].r[k * 3 + 1] * tt[i].half[1];
                int f = tud_find(tt, b, c, push);
                self += f >= 0;
                w15 += tt[i].push == 15, w30 += tt[i].push == 30;
            }
            CHECK(self == b, "real table: %d of %d centres in a column", self, b);
            printf("real table %s: %d columns (WindSpeed 30: %d, 15: %d)\n", argv[1], b, w30, w15);
            free(txt);
        }
    }
    printf("updraft_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
