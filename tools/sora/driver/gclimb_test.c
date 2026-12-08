// Host test of tools/sora/driver/sora_totk_gclimb.h (s324 polish, gap audit F12: LoK's glideclimb 2), no game.
// Build + run: sh tools/sora/driver/gclimb_test.sh [out dir]
// The reference is Legend of Kairi's own rule, written here per present as sw-a41 runtime/sora.c has it (pad_tap :2486-2499,
// the watch :8695-8705, the try start :9051-9053) with CLIMB_TRY 24: the same presents get X / B, the same grab ends the try.
#include <stdbool.h>
#include <stdio.h>
#include "sora_totk_gclimb.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

#define CLIMB_TRY 24
// ---- LoK, per present (now), verbatim rules
static struct { int climb_air, glideclimb; long until, watch, cancel; bool dir; } L;
static void lok_start(long now, bool by_ray) {
    L.until = now + CLIMB_TRY, L.climb_air = 1, L.dir = by_ray;
    L.watch = L.glideclimb >= 2 && by_ray ? now + CLIMB_TRY + 60 : 0;
}
// the watch half (Link has the pad), then pad_tap's two lines; returns X / B bits as gcl_step
static int lok_present(long now, bool climb, bool para) {
    int out = 0;
    if (L.climb_air && now < L.until && climb) L.until = now;
    if (L.watch) {
        if (now >= L.watch || climb) L.watch = 0;
        else if (para && now >= L.until + 2) L.cancel = now + 4, L.watch = 0;
    }
    if (now >= L.until) L.climb_air = 0, L.dir = false;
    if (L.climb_air && now < L.until) {
        if (L.glideclimb >= 2 && L.dir && now + CLIMB_TRY - 8 >= L.until && now / 4 % 2 == 0) out |= GCL_X;
    }
    if (now < L.cancel) out |= GCL_B;
    return out;
}

// one case: a try at present p0 (by ray or not, mode), then per present: climb from present pc (-1 never), para from pp to pe
static void run_case(const char *name, int mode, bool by_ray, long p0, long pc, long pp, long pe) {
    GclState g = {0};
    L.climb_air = 0, L.glideclimb = mode, L.until = L.watch = L.cancel = 0, L.dir = false;
    double until = (p0 + CLIMB_TRY) / 60.0;
    gcl_start(&g, mode, by_ray, p0 / 60.0, until);
    lok_start(p0, by_ray);
    int xs = 0, bs = 0, diff = 0;
    for (long now = p0; now < p0 + 200; now++) {
        bool climb = pc >= 0 && now >= pc, para = now >= pp && now < pe;
        int a = gcl_step(&g, now / 60.0, climb, para, false) & (GCL_X | GCL_B), b = lok_present(now, climb, para);
        if (a != b && diff++ < 3) printf("  %s: present +%ld: Tears %d LoK %d\n", name, now - p0, a, b);
        xs += !!(a & GCL_X), bs += !!(a & GCL_B);
    }
    CHECK(!diff, "%s: every present as LoK (%d differ)", name, diff);
    printf("  %-44s X presents %2d, B presents %d\n", name, xs, bs);
}

int main(void) {
    // pulses: presents 8..23 of the try, every other 4 (8-11, 16-19 when the try starts on a multiple of 8)
    run_case("mode 2, wall ray, no grab, no paraglider", 2, true, 800, -1, -1, -1);
    run_case("mode 2, wall ray, start off the 4-grid", 2, true, 803, -1, -1, -1);
    run_case("mode 2, wall ray, grab at +10", 2, true, 800, 810, -1, -1);
    run_case("mode 2, wall ray, paraglider +9..+80 (close)", 2, true, 800, -1, 809, 880);
    run_case("mode 2, wall ray, paraglider then grab", 2, true, 800, 830, 809, 830);
    run_case("mode 2, stopped (no ray): no X, no watch", 2, false, 800, -1, 809, 880);
    run_case("mode 1 (today's Tears): nothing", 1, true, 800, -1, 809, 880);
    run_case("mode 0: nothing", 0, true, 800, -1, 809, 880);
    {   // the bits the caller logs: grab end, the close's start, the watch's time-out
        GclState g = {0};
        gcl_start(&g, 2, true, 10.0, 10.0 + 24 / 60.0);
        int o = gcl_step(&g, 10.0 + 10 / 60.0, true, false, false);
        CHECK((o & GCL_GRAB_END) && (o & GCL_WATCH_GRAB) && g.until == 10.0 + 10 / 60.0, "a grab mid-try: GRAB_END + WATCH_GRAB, the try ends now (%d)", o);
        gcl_start(&g, 2, true, 20.0, 20.0 + 24 / 60.0);
        o = gcl_step(&g, 20.0 + 26 / 60.0, false, true, false);
        CHECK((o & GCL_B_START) && (o & GCL_B) && !(o & GCL_X), "a paraglider 2 presents after the try: the close starts (%d)", o);
        gcl_start(&g, 2, true, 30.0, 30.0 + 24 / 60.0);
        o = gcl_step(&g, 30.0 + 90 / 60.0, false, false, false);
        CHECK((o & GCL_WATCH_TIME) && g.watch_until == 0, "the watch ends after CLIMB_TRY + 60 presents (%d)", o);
        gcl_start(&g, 2, true, 40.0, 40.0 + 24 / 60.0);
        o = gcl_step(&g, 40.0 + 8 / 60.0, false, false, true);
        CHECK(!(o & (GCL_X | GCL_B)), "a menu open: no presses (%d)", o);
    }
    printf("%s: %d checks, %d failed\n", g_fail ? "FAIL" : "PASS", g_n, g_fail);
    return g_fail != 0;
}
