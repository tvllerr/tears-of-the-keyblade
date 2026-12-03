// Host test of tools/sora/driver/sora_totk_seek.h's pure part (the TEST AID's steering + states), no game: a small
// kinematic world (Link at up to 5 m/s along the heading the stick gives under the camera, a bush disc that stops him,
// enemies that lose life to presses in reach).
// Build + run: sh tools/sora/driver/seek_test.sh
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static char g_log[1 << 16];
static size_t g_logn;
static int g_verbose;
static void tlog(const char *fmt, ...) {
    char b[600];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    if (g_verbose) printf("  | %s\n", b);
    size_t l = strlen(b);
    if (g_logn + l + 2 < sizeof g_log) memcpy(g_log + g_logn, b, l), g_logn += l, g_log[g_logn++] = '\n', g_log[g_logn] = 0;
}
#define SK_LOG(...) tlog(__VA_ARGS__)
#define SORA_SEEK_HOST
#include "sora_totk_seek.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int logged(const char *s) {
    int n = 0;
    for (const char *p = g_log; (p = strstr(p, s)); p++) n++;
    return n;
}

// ---- the fake world
typedef struct {
    float link[3], face, cam, hs;
    float true_xsign;          // the game's real stick x sign (-1 measured)
    bool cam_follows;          // the camera turns behind Link as he walks
    float bush[3], bush_r;     // a disc Link cannot enter (bush_r 0 = none)
    bool walled;               // Link cannot move at all
    bool busy;                 // the stick is not his (a swing lock / hurt): he stands, the seek is told
    float wall_z, wall_x0, wall_x1;   // a wall across z = wall_z for x in [x0, x1]: walking into it = climbing (wall_x1 > x0)
    bool climbing;
    int drops, bad_drops;
    int n;
    SkEnemy e[4];
    double t;
    bool ok;
    int presses, pushes_far;
    float min_d;               // closest Link got to enemy 0
} World;

static void w_init(World *w) {
    memset(w, 0, sizeof *w);
    w->true_xsign = -1, w->ok = true, w->cam = 0, w->min_d = 1e9f;
}
static SkEnemy *w_enemy(World *w, float x, float z, int life, const char *name) {
    SkEnemy *e = &w->e[w->n];
    memset(e, 0, sizeof *e);
    e->actor = 0x1000 + (uint64_t)w->n, e->id = 500 + (uint32_t)w->n, e->pos[0] = x, e->pos[2] = z, e->life = e->max_life = life;
    snprintf(e->name, sizeof e->name, "%s", name);
    w->n++;
    return e;
}
static void w_in(World *w, SkIn *in) {
    memset(in, 0, sizeof *in);
    in->t = w->t, in->ok = w->ok, in->busy = w->busy, in->climbing = w->climbing, in->hs = w->hs, in->face = w->face, in->cam_ok = true, in->cam = w->cam;
    memcpy(in->link, w->link, sizeof in->link);
    for (int i = 0; i < w->n; i++)
        if (w->e[i].actor) in->e[in->n++] = w->e[i];   // (actor 0 = gone from the world)
}
// one update of 1/30 s: apply the pad
static void w_step(World *w, const SkOut *o) {
    const float dt = 1.0f / 30;
    float px = w->link[0], pz = w->link[2];
    if (o->drop && !w->climbing) w->bad_drops++;                                         // (a B with no wall: a bug)
    if (o->drop && w->climbing) w->climbing = false, w->link[2] -= 0.4f, w->drops++;   // (B: off the wall, a step back)
    if (w->climbing) o = &(SkOut){0};   // (on the wall the stick climbs: no ground move)
    if (o->push && !w->walled && !w->busy) {
        float mag = sqrtf(o->lx * o->lx + o->ly * o->ly);
        if (mag > 1) mag = 1;
        float dir = sk_wrap(w->cam + atan2f(o->lx * w->true_xsign, o->ly));
        float nx = px + sinf(dir) * 5 * mag * dt, nz = pz + cosf(dir) * 5 * mag * dt;
        bool in_bush = w->bush_r > 0 && hypotf(nx - w->bush[0], nz - w->bush[2]) < w->bush_r;
        bool wall = w->wall_x1 > w->wall_x0 && pz < w->wall_z && nz >= w->wall_z && nx >= w->wall_x0 && nx <= w->wall_x1;
        if (wall) w->climbing = true;
        else if (!in_bush) w->link[0] = nx, w->link[2] = nz;
        w->face = dir;   // (he turns even when the bush stops him)
        if (w->cam_follows) w->cam += sk_wrap(dir - w->cam) * 0.02f;
    }
    w->hs = hypotf(w->link[0] - px, w->link[2] - pz) / dt;
    if (o->press) {
        w->presses++;
        for (int i = 0; i < w->n; i++) {   // (a swing hits what is within 2.2 m in front)
            SkEnemy *e = &w->e[i];
            if (!e->actor || e->life <= 0) continue;
            float d = sk_hdist(w->link, e->pos), fe = sk_wrap(sk_bearing(w->link, e->pos) - w->face);
            if (d <= 2.2f && fabsf(fe) < 70 * SK_DEG) e->life = e->life > 3 ? e->life - 3 : 0;
        }
    }
    if (w->n && w->e[0].actor) {
        float d = sk_hdist(w->link, w->e[0].pos);
        if (d < w->min_d) w->min_d = d;
    }
    w->t += dt;
}
// run up to secs; returns updates run. after_dead: an enemy at life 0 leaves the world this many updates later
static int w_run(World *w, Seek *s, float secs, int after_dead) {
    int dead_age[4] = {0};
    int k = 0;
    for (; k < (int)(secs * 30); k++) {
        SkIn in;
        SkOut o;
        w_in(w, &in);
        sk_step(s, &in, &o);
        w_step(w, &o);
        for (int i = 0; i < w->n; i++)
            if (w->e[i].actor && w->e[i].life <= 0 && ++dead_age[i] > after_dead) w->e[i].actor = 0;
    }
    return k;
}
static void reset_log(void) { g_logn = 0, g_log[0] = 0; }
static Seek seek_new(int swing, int max) {
    Seek s;
    sk_defaults(&s);
    s.on = 1, s.swing = swing, s.max = max;
    return s;
}

int main(int argc, char **argv) {
    g_verbose = argc > 1;
    (void)argv;
    // ---- the math
    float lx, ly;
    sk_stick(0.3f, 0.3f, -1, 1, &lx, &ly);
    CHECK(fabsf(lx) < 1e-5f && fabsf(ly - 1) < 1e-5f, "target straight along the camera: stick up (%.3f %.3f)", lx, ly);
    sk_stick(0.3f + SK_PI / 2, 0.3f, -1, 1, &lx, &ly);
    CHECK(fabsf(lx + 1) < 1e-5f && fabsf(ly) < 1e-5f, "+90 deg (left, MEASURED sign) = stick x -1 (%.3f %.3f)", lx, ly);
    // the s319 run8 measurement: stick -5700 32270 under camera 179.3 deg moved Link to about -171 deg
    float mdir = sk_wrap(179.3f * SK_DEG + atan2f(-5700.0f * -1, 32270.0f));
    CHECK(fabsf(sk_wrap(mdir - (-171.0f * SK_DEG))) < 1.5f * SK_DEG, "run8: the model gives %.1f deg for Link's -171", mdir / SK_DEG);
    sk_stick(-171.0f * SK_DEG, 179.3f * SK_DEG, -1, 1, &lx, &ly);
    CHECK(lx < 0 && ly > 0.95f, "and the stick for -171 under 179.3 is left + up (%.3f %.3f)", lx, ly);
    CHECK(fabsf(sk_wrap(3 * SK_PI) - SK_PI) < 1e-4f || fabsf(sk_wrap(3 * SK_PI) + SK_PI) < 1e-4f, "wrap 3 pi");
    CHECK(fabsf(sk_wrap(-0.5f - 2 * SK_PI) + 0.5f) < 1e-4f, "wrap -0.5 - 2 pi");
    Seek sk = seek_new(0, 1);
    CHECK(sk_skipped(&sk, "Enemy_Keese_Fire") && sk_skipped(&sk, "Enemy_Zonau_BlockMaster_Junior_Beginning"), "default skip list");
    CHECK(!sk_skipped(&sk, "Enemy_Zonau_Robot_Junior_Beginning"), "the Construct is not skipped");
    snprintf(sk.only, sizeof sk.only, "Bokoblin");
    CHECK(sk_skipped(&sk, "Enemy_Zonau_Robot_Junior_Beginning") && !sk_skipped(&sk, "Enemy_Bokoblin_Junior"), "NAME = only those");

    // ---- 1. straight walk, no swing: in range, then still (no push), the target kept
    {
        reset_log();
        World w;
        w_init(&w);
        w.cam = 0.4f;
        w_enemy(&w, 3, 20, 15, "Enemy_Zonau_Robot_Junior_Beginning");
        Seek s = seek_new(0, 1);
        w_run(&w, &s, 12, 9999);
        float d = sk_hdist(w.link, w.e[0].pos);
        CHECK(s.st == SK_NEAR && d <= 1.8f && d > 1.0f, "straight: in range and stopped (%s, %.2f m)", SK_ST[s.st], d);
        CHECK(logged("seek: starts") == 1 && logged("seek: target 1: Enemy_Zonau_Robot") == 1 && logged("seek: in range") == 1,
              "straight: start, target, in range logged once");
        CHECK(logged("blocked") == 0 && w.presses == 0, "straight: no side-step, no press without SWING");
        CHECK(logged("steer check ok") == 1, "straight: the steer check says ok once");
    }
    // ---- 2. a bush on the line (the tk_enemy_1201 case): side-steps around it and arrives
    {
        reset_log();
        World w;
        w_init(&w);
        w.bush[2] = 8, w.bush_r = 1.0f;
        w_enemy(&w, 0, 16, 15, "Enemy_Zonau_Robot_Junior_Beginning");
        Seek s = seek_new(0, 1);
        w_run(&w, &s, 20, 9999);
        float d = sk_hdist(w.link, w.e[0].pos);
        CHECK(s.st == SK_NEAR && d <= 1.8f, "bush: arrives (%s, %.2f m)", SK_ST[s.st], d);
        CHECK(logged("seek: blocked") >= 1 && logged("side-step +45") >= 1, "bush: blocked + side-step logged (%d)", logged("seek: blocked"));
        CHECK(logged("give up") == 0, "bush: no give up");
    }
    // ---- 3. the camera follows Link and the real x sign is the mirror: the steer check flips it, he still arrives
    {
        reset_log();
        World w;
        w_init(&w);
        w.true_xsign = 1, w.cam_follows = true, w.cam = 0;
        w_enemy(&w, 18, 10, 15, "Enemy_Zonau_Robot_Junior_Beginning");
        Seek s = seek_new(0, 1);
        w_run(&w, &s, 20, 9999);
        float d = sk_hdist(w.link, w.e[0].pos);
        CHECK(logged("stick x sign flipped to +1") == 1 && s.xsign == 1, "mirror: flipped once (xsign %+.0f)", s.xsign);
        CHECK(s.st == SK_NEAR && d <= 1.8f, "mirror: arrives after the flip (%s, %.2f m)", SK_ST[s.st], d);
    }
    // ---- 4. the right sign with a following camera: no flip
    {
        reset_log();
        World w;
        w_init(&w);
        w.cam_follows = true, w.cam = 2.5f;
        w_enemy(&w, -15, -12, 15, "Enemy_Zonau_Robot_Junior_Beginning");
        Seek s = seek_new(0, 1);
        w_run(&w, &s, 20, 9999);
        CHECK(logged("flipped") == 0 && s.st == SK_NEAR, "camera follows: no flip, arrives (%s)", SK_ST[s.st]);
    }
    // ---- 5. SWING: presses every 0.6 s in range until life 0, KILL, done (max 1), nothing after
    {
        reset_log();
        World w;
        w_init(&w);
        w_enemy(&w, 0, 10, 15, "Enemy_Zonau_Robot_Junior_Beginning");
        w_enemy(&w, 5, 30, 15, "Enemy_Bokoblin");
        Seek s = seek_new(1, 1);
        w_run(&w, &s, 20, 30);
        CHECK(logged("seek: KILL Enemy_Zonau_Robot") == 1 && s.kills == 1 && s.st == SK_DONE, "swing: one kill, done (%s, kills %d)",
              SK_ST[s.st], s.kills);
        CHECK(w.presses == 5, "swing: 15 life / 3 = 5 presses (%d)", w.presses);
        CHECK(logged("seek: done") == 1 && logged("target 2") == 0 && w.e[1].life == 15, "swing: max 1 = the second is left alone");
        CHECK(logged("seek: swinging at") == 1, "swing: one 'swinging' line");
    }
    // ---- 6. SWING max 2: both, the second after the first; a kill seen as the actor leaving after a hit counts too
    {
        reset_log();
        World w;
        w_init(&w);
        w_enemy(&w, 0, 10, 15, "Enemy_Zonau_Robot_Junior_Beginning");
        w_enemy(&w, 8, 22, 6, "Enemy_Bokoblin");
        Seek s = seek_new(1, 2);
        w_run(&w, &s, 40, 0);   // (life 0 -> gone at once: the list never shows life 0)
        CHECK(s.kills == 2 && s.st == SK_DONE && logged("left the world after a hit") == 2, "max 2: two kills (%d, %s)", s.kills, SK_ST[s.st]);
        CHECK(logged("target 2: Enemy_Bokoblin") == 1, "max 2: the Bokoblin second");
    }
    // ---- 7. walled in: give up after 20 s, no more pushes
    {
        reset_log();
        World w;
        w_init(&w);
        w.walled = true;
        w_enemy(&w, 0, 10, 15, "Enemy_Zonau_Robot_Junior_Beginning");
        Seek s = seek_new(1, 1);
        w_run(&w, &s, 25, 9999);
        CHECK(logged("give up on Enemy_Zonau_Robot_Junior_Beginning") == 1 && logged("not in range in time") == 1 && s.st == SK_DONE,
              "walled: gave up once (%s)", SK_ST[s.st]);
        CHECK(logged("seek: blocked") >= 6, "walled: side-steps tried (%d)", logged("seek: blocked"));
        CHECK(w.presses == 0, "walled: no press out of range");
    }
    // ---- 8. not free play: no push at all; then free play: starts 1 s later
    {
        reset_log();
        World w;
        w_init(&w);
        w.ok = false;
        w_enemy(&w, 0, 10, 15, "Enemy_Zonau_Robot_Junior_Beginning");
        Seek s = seek_new(1, 1);
        w_run(&w, &s, 3, 9999);
        CHECK(w.link[2] == 0 && logged("seek:") == 0, "not free play: Link stays, no line");
        w.ok = true;
        w_run(&w, &s, 0.9f, 9999);
        CHECK(w.link[2] == 0 && logged("seek: starts") == 0, "free play < 1 s: still waiting");
        w_run(&w, &s, 0.3f, 9999);
        CHECK(w.link[2] > 0 && logged("seek: starts") == 1, "after 1 s: starts and walks");
        // a menu mid-walk: paused, stick let go, then resumes on the same target
        w.ok = false;
        w_run(&w, &s, 0.5f, 9999);
        float z = w.link[2];
        w_run(&w, &s, 0.5f, 9999);
        CHECK(w.link[2] == z && logged("seek: paused") == 1, "menu: paused, Link stands");
        w.ok = true;
        w_run(&w, &s, 8, 9999);
        CHECK(logged("seek: resumes") == 1 && logged("target 2") == 0 && s.kills == 1, "menu over: resumes the same target, kills it");
    }
    // ---- 9. the target walks away after Link arrived: out of range, seeks again
    {
        reset_log();
        World w;
        w_init(&w);
        w_enemy(&w, 0, 8, 15, "Enemy_Zonau_Robot_Junior_Beginning");
        Seek s = seek_new(0, 1);
        w_run(&w, &s, 6, 9999);
        CHECK(s.st == SK_NEAR, "walk-away: first in range");
        w.e[0].pos[2] += 5;
        w_run(&w, &s, 4, 9999);
        CHECK(logged("out of range again") == 1 && s.st == SK_NEAR && logged("in range of") == 2, "walk-away: seeks again and arrives");
    }
    // ---- 10. skips: Keese / BlockMaster / too high / too far / dead are never picked
    {
        reset_log();
        World w;
        w_init(&w);
        w_enemy(&w, 0, 3, 1, "Enemy_Keese");
        w_enemy(&w, 0, 5, 200, "Enemy_Zonau_BlockMaster_Junior_Beginning");
        SkEnemy *hi = w_enemy(&w, 0, 6, 15, "Enemy_Zonau_Robot_Junior_Beginning");
        hi->pos[1] = 40;
        w_enemy(&w, 0, 150, 15, "Enemy_Bokoblin");
        Seek s = seek_new(0, 1);
        w_run(&w, &s, 3, 9999);
        CHECK(s.st == SK_PICK && logged("no enemy to seek") == 1 && logged("target") == 0 && w.link[2] == 0, "skips: nothing picked (%s)", SK_ST[s.st]);
    }
    // ---- 11. off: nothing at all
    {
        reset_log();
        World w;
        w_init(&w);
        w_enemy(&w, 0, 8, 15, "Enemy_Zonau_Robot_Junior_Beginning");
        Seek s;
        sk_defaults(&s);
        w_run(&w, &s, 5, 9999);
        CHECK(g_logn == 0 && w.link[2] == 0 && w.presses == 0, "off: no line, no push, no press");
    }
    // ---- 12. face nudge: in range but Link faces away -> a light push toward it, no walk-off
    {
        reset_log();
        World w;
        w_init(&w);
        w_enemy(&w, 0, 1.5f, 15, "Enemy_Zonau_Robot_Junior_Beginning");
        w.face = SK_PI;   // (back to it)
        Seek s = seek_new(1, 1);
        w_run(&w, &s, 6, 30);
        CHECK(s.kills == 1, "nudge: turns, swings, kills (kills %d, %s)", s.kills, SK_ST[s.st]);
    }
    // ---- 13. knocked out of range while busy (a hurt reaction, run sk2): no side-step, no press; then back in
    {
        reset_log();
        World w;
        w_init(&w);
        w_enemy(&w, 0, 6, 30, "Enemy_Zonau_Robot_Junior_Beginning");
        Seek s = seek_new(1, 1);
        w_run(&w, &s, 3.5f, 9999);
        CHECK(s.st == SK_NEAR, "knock: in range first (%s)", SK_ST[s.st]);
        int p0 = w.presses;
        w.link[2] -= 1.5f, w.busy = true;   // (knocked back 1.5 m, in his hurt verb for 1.2 s)
        w_run(&w, &s, 1.2f, 9999);
        CHECK(w.presses == p0 && logged("seek: blocked") == 0 && logged("out of range again") == 0, "knock: busy = no press, no block, stays");
        w.busy = false;
        w_run(&w, &s, 3, 9999);
        CHECK(logged("out of range again") == 1 && logged("seek: blocked") == 0 && s.st == SK_NEAR && w.presses > p0,
              "knock: then seeks back without a side-step and swings (%s, presses %d)", SK_ST[s.st], w.presses - p0);
    }
    // ---- 14. pushing while busy for long (a swing lock): never a side-step
    {
        reset_log();
        World w;
        w_init(&w);
        w_enemy(&w, 0, 20, 15, "Enemy_Zonau_Robot_Junior_Beginning");
        w.busy = true;
        Seek s = seek_new(0, 1);
        w_run(&w, &s, 8, 9999);
        CHECK(logged("seek: blocked") == 0 && s.st == SK_GO, "busy: no side-step while the stick is not his (%s)", SK_ST[s.st]);
    }
    // ---- 15. a wall Link climbs (s320 sk6, the Sky Island rock): B lets go, side-steps around it, arrives
    {
        reset_log();
        World w;
        w_init(&w);
        w.wall_z = 8, w.wall_x0 = -1.5f, w.wall_x1 = 1.5f;
        w_enemy(&w, 0, 20, 15, "Enemy_Zonau_Robot_Junior_Beginning");
        Seek s = seek_new(0, 1);
        w_run(&w, &s, 20, 9999);
        CHECK(s.st == SK_NEAR && w.drops >= 1 && w.bad_drops == 0, "wall: B off the wall (%d), arrives (%s)", w.drops, SK_ST[s.st]);
        CHECK(logged("climbing: B to let go") >= 1 && logged("give up") == 0, "wall: the block says climbing, no give up");
    }
    // ---- 16. the give-up clock restarts with progress: a long walk with a slow start is not given up at 20 s
    {
        reset_log();
        World w;
        w_init(&w);
        w_enemy(&w, 0, 110, 15, "Enemy_Zonau_Robot_Junior_Beginning");
        Seek s = seek_new(0, 1);
        s.radius = 150;
        w_run(&w, &s, 30, 9999);
        CHECK(s.st == SK_NEAR && logged("give up") == 0, "long walk (110 m, 22 s at 5 m/s): no give up while closing in (%s)", SK_ST[s.st]);
    }
    printf("seek_test: %d/%d passed\n", g_n - g_fail, g_n);
    return g_fail != 0;
}
