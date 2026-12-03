// Host test of tools/sora/driver/sora_totk_ghost.h's pure part (LoK's water ghost rules), no game.
// Build + run: sh tools/sora/driver/ghost_test.sh
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#define SORA_GHOST_HOST
#include "sora_totk_ghost.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
    // ---- Sora: LoK sora.c wet = swim_at || link_water_depth() > 0.02; ghost = g_swim_ghost / 100
    CHECK(gh_sora_alpha(35, false, 0) == 0, "dry: no ghost");
    CHECK(gh_sora_alpha(35, false, 0.02f) == 0, "0.02 m is not wading (LoK > 0.02)");
    CHECK(fabsf(gh_sora_alpha(35, false, 0.024f) - 0.35f) < 1e-6f, "wading 0.024 m (wp1 14.83 s): 0.35");
    CHECK(fabsf(gh_sora_alpha(35, false, 1.261f) - 0.35f) < 1e-6f, "wading 1.26 m (wp1 16.43 s): 0.35");
    CHECK(fabsf(gh_sora_alpha(35, true, 0) - 0.35f) < 1e-6f, "swimming with no depth read: 0.35 (LoK swim latch)");
    CHECK(gh_sora_alpha(0, true, 1) == 0 && gh_sora_alpha(0, false, 1) == 0, "key 0 = off");
    CHECK(gh_sora_alpha(-5, true, 1) == 0, "negative key = off");
    CHECK(gh_sora_alpha(250, true, 1) == 1.0f, "key over 100 = alpha 1");
    CHECK(gh_sora_alpha(35, false, NAN) == 0, "NaN depth = dry");
    CHECK(GHOST_DEFAULT == 0 || GHOST_DEFAULT == 35, "default: off or LoK's 35");
    // ---- the party: LoK s87c link_water_surface + the feet test
    CHECK(gh_surface(0, 0) == -10000.0f, "Link dry: no surface");
    CHECK(gh_surface(0.02f, 30.409f) == -10000.0f, "Link at 0.02 m: no surface (LoK)");
    CHECK(gh_surface(0.5f, 30.409f) == 30.409f, "Link wading: his surface");
    CHECK(gh_surface(0.5f, NAN) == -10000.0f, "NaN surface: none");
    float sy = 30.409f;
    CHECK(gh_party_wet(true, 29.9f, sy), "member 0.51 m under the surface: wet");
    CHECK(!gh_party_wet(true, 30.39f, sy), "member 0.019 m under: not wet (LoK > 0.02)");
    CHECK(!gh_party_wet(true, 30.6f, sy), "member above the surface: dry");
    CHECK(!gh_party_wet(true, sy - 3.01f, sy), "more than 3 m under (ground below a bank): no ghost");
    CHECK(gh_party_wet(true, sy - 2.9f, sy), "2.9 m under: wet");
    CHECK(!gh_party_wet(false, 29.9f, sy), "pwet 0: never");
    CHECK(!gh_party_wet(true, 29.9f, -10000.0f), "Link dry (-10000): never");
    CHECK(GH_CCT_DEPTH == 0x398 && GH_CCT_SURF == 0x364, "the Cct offsets measured in s321 wp1");
    printf("ghost_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
