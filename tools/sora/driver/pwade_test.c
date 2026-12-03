// Host test of tools/sora/driver/sora_totk_pwade.h (s322 lokgaps item 1: Donald + Goofy wade as in LoK), no game.
// Build + run: sh tools/sora/driver/pwade_test.sh [out dir]
// A made-up world shaped like the s322 measurements (sora_totk_pwade.h): a ground plane (material 1) at y = 0 inside
// x -50..50, a water VOLUME (material PW_WATER_MAT) from y = -inf up to WY over the whole map; the exe's layer (-1 = 0x26)
// hits the water's top whenever the ray is in or crosses the volume (TotK: a cast starting under the surface still reports
// the surface), the dry layer ignores water. Sideways: a wall (material 7) at x = 10 on every layer.
// Checks: a floor cast over the pond = the bed through the dry layer (wet 1); dry ground = the first cast's hit, ONE call;
// deep water (no ground in reach) = no hit (LoK's miss); a wall = untouched; a dry layer that still answers water = no hit;
// another layer argument than PW_DRY_LAYER reaches the fake ray unchanged; a failed first cast (-1, no exe ray) = no hit.
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "sora_totk_pwade.h"

static int g_fail, g_n, g_calls, g_last_layer;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static float WY = 1.0f;
static bool no_ground, dry_sees_water, ray_err;
static int fake_ray(const float a[3], const float b[3], float h[3], float n[3], uint32_t *mat, int layer) {
    g_calls++, g_last_layer = layer;
    if (ray_err) return -1;
    bool water_layer = layer == PW_LAYER_FIRST || (dry_sees_water && layer == PW_DRY_LAYER);
    if (a[1] == b[1]) {   // sideways: a wall at x = 10
        if ((a[0] < 10 && b[0] >= 10) || (a[0] > 10 && b[0] <= 10)) {
            float t = (10 - a[0]) / (b[0] - a[0]);
            h[0] = 10, h[1] = a[1], h[2] = a[2] + t * (b[2] - a[2]), n[0] = a[0] < 10 ? -1 : 1, n[1] = n[2] = 0, *mat = 7;
            return 1;
        }
        return 0;
    }
    if (b[1] >= a[1]) return 0;
    if (water_layer && b[1] <= WY) {   // in or through the volume: its top
        h[0] = a[0], h[1] = WY, h[2] = a[2], n[0] = n[2] = 0, n[1] = 1, *mat = PW_WATER_MAT;
        return 1;
    }
    if (!no_ground && a[0] > -50 && a[0] < 50 && a[1] > 0 && b[1] <= 0) {
        h[0] = a[0], h[1] = 0, h[2] = a[2], n[0] = n[2] = 0, n[1] = 1, *mat = 1;
        return 1;
    }
    return 0;
}

int main(void) {
    float h[3], n[3];
    uint32_t m;
    int wet;
    // 1. the pond: the plain ray stops on the water (the s321 behaviour); pw_cast = the bed at 0 (LoK's wading)
    {
        float a[3] = {5, 3, 5}, b[3] = {5, -4, 5};
        uint32_t m0 = 0;
        CHECK(fake_ray(a, b, h, n, &m0, PW_LAYER_FIRST) == 1 && h[1] == WY && m0 == PW_WATER_MAT, "the plain ray stops on the water (y %.2f)", h[1]);
        g_calls = 0;
        int r = pw_cast(fake_ray, PW_WATER_MAT, PW_DRY_LAYER, a, b, h, n, &m, &wet);
        CHECK(r == 1 && h[1] == 0 && m == 1 && wet == 1 && g_calls == 2 && g_last_layer == PW_DRY_LAYER, "pond: r %d y %.2f mat %u wet %d calls %d layer %#x",
              r, h[1], m, wet, g_calls, g_last_layer);
    }
    // 2. dry ground (the water below the ground: WY < 0) = the first cast's hit, one call, wet 0
    {
        WY = -1;
        float a[3] = {5, 3, 5}, b[3] = {5, -0.5f, 5};
        g_calls = 0;
        int r = pw_cast(fake_ray, PW_WATER_MAT, PW_DRY_LAYER, a, b, h, n, &m, &wet);
        CHECK(r == 1 && h[1] == 0 && m == 1 && wet == 0 && g_calls == 1, "dry: r %d y %.2f mat %u wet %d calls %d", r, h[1], m, wet, g_calls);
        WY = 1;
    }
    // 3. deep water: no ground in reach -> no hit (LoK's ray over deep water: a miss; the core keeps the trail / last floor)
    {
        no_ground = true;
        float a[3] = {5, 3, 5}, b[3] = {5, -4, 5};
        int r = pw_cast(fake_ray, PW_WATER_MAT, PW_DRY_LAYER, a, b, h, n, &m, &wet);
        CHECK(r == 0 && wet == 1, "deep: r %d wet %d", r, wet);
        no_ground = false;
    }
    // 4. the bed out of the ray's reach (it ends under the surface, above the bed) = no hit
    {
        float a[3] = {5, 3, 5}, b[3] = {5, 0.5f, 5};
        int r = pw_cast(fake_ray, PW_WATER_MAT, PW_DRY_LAYER, a, b, h, n, &m, &wet);
        CHECK(r == 0 && wet == 1, "bed past the end: r %d", r);
    }
    // 5. sideways (party_spawn_spot's wall ray): a wall = the same hit, one call; open air = none
    {
        float a[3] = {0, 0.5f, 0}, b[3] = {20, 0.5f, 0};
        g_calls = 0;
        int r = pw_cast(fake_ray, PW_WATER_MAT, PW_DRY_LAYER, a, b, h, n, &m, &wet);
        CHECK(r == 1 && h[0] == 10 && m == 7 && wet == 0 && g_calls == 1, "wall: r %d x %.2f mat %u wet %d", r, h[0], m, wet);
        float c[3] = {0, 0.5f, 0}, d[3] = {5, 0.5f, 0};
        CHECK(pw_cast(fake_ray, PW_WATER_MAT, PW_DRY_LAYER, c, d, h, n, &m, &wet) == 0, "air");
    }
    // 6. a dry layer that still answers water = no hit (never stand on water through the second cast)
    {
        dry_sees_water = true;
        float a[3] = {5, 3, 5}, b[3] = {5, -4, 5};
        CHECK(pw_cast(fake_ray, PW_WATER_MAT, PW_DRY_LAYER, a, b, h, n, &m, &wet) == 0 && wet == 1, "dry layer sees water");
        dry_sees_water = false;
    }
    // 7. no exe ray (-1) = no hit, no second call
    {
        ray_err = true, g_calls = 0;
        float a[3] = {5, 3, 5}, b[3] = {5, -4, 5};
        CHECK(pw_cast(fake_ray, PW_WATER_MAT, PW_DRY_LAYER, a, b, h, n, &m, &wet) == 0 && g_calls == 1 && wet == 0, "ray error");
        ray_err = false;
    }
    // 8. another water material number = not water (only TotK's 0x26 is)
    {
        float a[3] = {5, 3, 5}, b[3] = {5, -4, 5};
        int r = pw_cast(fake_ray, PW_WATER_MAT + 1, PW_DRY_LAYER, a, b, h, n, &m, &wet);
        CHECK(r == 1 && h[1] == WY && wet == 0, "other material: r %d y %.2f", r, h[1]);
    }
    CHECK(PW_WATER_MAT == 0x26u && PW_DRY_LAYER == 0x25 && PW_LAYER_FIRST < 0, "the measured numbers");
    printf("pwade_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
