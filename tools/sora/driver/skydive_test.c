// Host test of tools/sora/driver/sora_totk_skydive.h's pure part (s321 skydive: the user's hold-R1 dive), with
// sora_totk_movek.h's arc (KH2 base Sora: G 0.40816, FALL_MAX 16 cm a KH frame). Build + run: sh tools/sora/driver/skydive_test.sh
#include <stdio.h>
#include "sora_totk_movek.h"
#define SKYDIVE_HOST
#include "sora_totk_skydive.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
    const float G = 0.40816f, FM = 16;
    // ---- the want: key, R1, free, in the air
    CHECK(skd_want(true, true, false, true, false) && skd_want(true, true, false, false, true), "R1 held in a dive verb / a fall = dive");
    CHECK(!skd_want(false, true, false, true, true), "key 0: never (F4's Link's dive instead)");
    CHECK(!skd_want(true, false, false, true, true), "R1 up: Sora's fall");
    CHECK(!skd_want(true, true, true, true, true), "busy (throw chain / swing / hurt / guard / roll / menu): no dive");
    CHECK(!skd_want(true, true, false, false, false), "on the ground / rising in a jump: no dive (R1 = kbthrow's)");
    // ---- (s322) in the air for the dive: the servo's fall, or (TOTK_SORA_SKYDIVE_GLIDE) its KH2 glide / hover
    CHECK(skd_falling(true, true, false, true, false) && skd_falling(true, true, false, false, false), "servo fall = in the air (glide key on or off)");
    CHECK(skd_falling(true, false, true, true, false), "servo KH2 glide / hover + glide key = in the air (R1 ends the glide, dives)");
    CHECK(!skd_falling(true, false, true, false, true), "glide key 0 = s321: the glide is not a fall (B let go first)");
    CHECK(!skd_falling(true, false, false, true, true), "servo on the ground / rising: not in the air (Link's verb not read while the servo drives)");
    CHECK(skd_falling(false, false, true, true, true) && !skd_falling(false, true, true, true, false), "Link's body: his Fall verbs only");
    CHECK(skd_want(true, true, false, false, skd_falling(true, false, true, true, false)), "R1 held mid-glide, free = dive");
    CHECK(skd_verb(5) && skd_verb(19) && skd_verb(20) && !skd_verb(33) && !skd_verb(18) && !skd_verb(94), "dive verbs = 5 Glide (R dive), 19 AirDive, 20 GuideDive only");
    // ---- out of a dive: KH2's fall at FallMax from the first frame, from where he is
    float apex = mvk_apex(0, G), air, base, z = 150000;   // (1500 m up, cm)
    skd_fall_at_cap(G, FM, apex, z, &air, &base);
    float at = mvk_arc_at(base, 0, apex, G, air);
    CHECK(fabsf(at - z) < 0.5f, "the arc is at his height when the servo takes him (%.2f cm off)", at - z);
    float zz = z;
    int capped = 0;
    for (int i = 0; i < 60; i++) {   // 60 KH frames at 1 KH frame an update, move.h step 5: dz = arc(air) - z, capped at FallMax
        air += 1;
        float dz = mvk_arc_at(base, 0, apex, G, air) - zz;
        if (dz < -FM) dz = -FM;
        capped += fabsf(dz + FM) < 0.05f;
        zz += dz;
    }
    CHECK(capped == 60, "every frame at FallMax (%d of 60): no stop in mid-air, no speed-up from rest", capped);
    CHECK(fabsf((z - zz) - 60 * FM) < 1, "1 s down = 60 x FallMax = %.0f cm (%.0f)", 60 * FM, z - zz);
    skd_fall_at_cap(0, FM, 0, z, &air, &base);
    CHECK(air == 0 && base == z, "G 0 (no bake): no division");

    // ---- (s321 diveease) the ease out of a dive: 60 m/s -> FallMax over 0.5 s (cap in cm a KH frame)
    const float V0 = 60.0f * 100 / 60, EASE = 0.5f;   // (60 m/s = 100 cm a KH frame)
    CHECK(fabsf(skd_ease_cap(V0, FM, EASE, 0) - V0) < 1e-3f, "starts at the dive speed (%.2f)", skd_ease_cap(V0, FM, EASE, 0));
    {
        float prev = 1e9f, lo = 1e9f;
        int mono = 1;
        for (int i = 0; i <= 60; i++) {   // 0 .. 1 s in 1/60 s
            float c = skd_ease_cap(V0, FM, EASE, i / 60.0f);
            if (c > prev + 1e-4f) mono = 0;
            if (c < lo) lo = c;
            prev = c;
        }
        CHECK(mono, "the cap never rises again (monotonic)");
        CHECK(lo >= FM - 1e-4f, "never below FallMax (lowest %.3f)", lo);
    }
    CHECK(fabsf(skd_ease_cap(V0, FM, EASE, EASE) - FM) < 1e-4f && fabsf(skd_ease_cap(V0, FM, EASE, 2) - FM) < 1e-4f, "FallMax at the set time and after");
    CHECK(skd_ease_cap(V0, FM, EASE, EASE * 0.98f) - FM < 0.05f && skd_ease_cap(V0, FM, EASE, EASE * 0.98f) > FM, "settles into FallMax (no kink at the end)");
    CHECK(skd_ease_cap(V0, FM, EASE, 0.25f) < (V0 + FM) * 0.5f, "an ease-out: past half way down at half the time (%.2f)", skd_ease_cap(V0, FM, EASE, 0.25f));
    CHECK(skd_ease_cap(V0, FM, 0, 0) == FM && skd_ease_cap(V0, FM, -1, 0.1f) == FM, "EASE 0 = s321's instant snap to FallMax");
    CHECK(skd_ease_cap(FM * 0.5f, FM, EASE, 0) == FM, "a dive slower than FallMax: FallMax at once");
    CHECK(skd_ease_cap(V0, FM, EASE, -0.1f) == V0, "e < 0: the dive speed");
    // the servo's step: the arc started at V0 (skd_fall_at_cap with V0), cap at mid-step, 1 KH frame an update
    {
        float a, b, zz2 = z;
        skd_fall_at_cap(G, V0, apex, z, &a, &b);
        CHECK(fabsf(mvk_arc_at(b, 0, apex, G, a) - z) < 1.0f, "the dive-speed arc is at his height (%.2f cm off)", mvk_arc_at(b, 0, apex, G, a) - z);
        float a0 = a, first = 0, at_end = 0, after = 0;
        int binds = 0;
        for (int i = 0; i < 60; i++) {
            a += 1;
            float e = (a - 0.5f - a0) / 60.0f, cap = skd_ease_cap(V0, FM, EASE, e), dz = mvk_arc_at(b, 0, apex, G, a) - zz2;
            binds += dz < -cap;
            if (dz < -cap) dz = -cap;
            zz2 += dz;
            if (i == 0) first = -dz;
            if (i == 30) at_end = -dz;
            if (i == 59) after = -dz;
        }
        CHECK(binds == 60, "the cap binds every frame (%d of 60): the arc is never slower than the ease", binds);
        CHECK(first > V0 * 0.9f && at_end == FM && after == FM, "frame 1 %.1f cm (~dive), frame 31 %.1f, frame 60 %.1f (FallMax)", first, at_end, after);
    }
    printf("skydive_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
