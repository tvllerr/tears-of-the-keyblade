// Host test of the pure part of tools/sora/driver/sora_totk_react.h (KH2's Reaction Command "Dodge" on a Lynel's charge,
// LoK sora_react.h), no game. Build + run: sh tools/sora/driver/react_test.sh [out dir]
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SORA_RC_HOST
#include "sora_totk_react.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int near(double a, double b, double e) { return fabs(a - b) <= e; }

int main(void) {
    CHECK(REACT_DEFAULT == 1, "TOTK_SORA_REACT default 1 after the s323 live PASS (LoK 1)");
    CHECK(RC_WIN_DODGE_MS == 800 && RC_COOL_MS == 5000 && RC_CLOSE_COOL_MS == 1500 && RC_CHARGE_SPEED == 6.0f && RC_DODGE_INV_KH == 40.0f,
          "LoK's numbers: window 800 ms, cooldown 5 s / 1.5 s, 6 m/s, 40 invulnerable KH frames");

    // ---- the Lynels: TotK 1.4.3 romfs Pack/Actor names (s323, the player's romfs index)
    const char *yes[] = {"Enemy_Lynel_Junior", "Enemy_Lynel_Middle", "Enemy_Lynel_Senior", "Enemy_Lynel_Dark", "Enemy_Lynel_Boss",
                         "Enemy_Lynel_Boss_Middle", "Enemy_Lynel_Boss_Senior", "Enemy_Lynel_Boss_Dark"};
    for (size_t i = 0; i < sizeof yes / sizeof *yes; i++) CHECK(rc_is_lynel(yes[i]), "%s is a Lynel", yes[i]);
    const char *no[] = {"FldObj_Figure_Enemy_Lynel_Junior", "Armor_Lynel_Boss", "LynelFlame", "Enemy_Moriblin_Junior", "Enemy_Zonau_Robot_Junior", "", NULL};
    for (size_t i = 0; i < sizeof no / sizeof *no; i++) CHECK(!rc_is_lynel(no[i]), "%s is not", no[i] ? no[i] : "(null)");

    // ---- the closing speed: the LYNEL's own motion toward Sora (LoK review 1)
    const float sora[3] = {0, 0, 0};
    RcSample w = {.actor = 1, .id = 7, .x = 0, .z = 10, .ms = 1000};
    CHECK(near(rc_closing(&w, 0, 9.2f, sora, 1100), 8.0, 1e-3), "0.8 m toward Sora in 100 ms = 8 m/s");
    CHECK(near(rc_closing(&w, 0, 10.4f, sora, 1100), -4.0, 1e-3), "moving away = negative");
    CHECK(fabs(rc_closing(&w, 0.8f, 10, sora, 1100)) < 1.0f, "sideways 8 m/s = under 1 m/s toward Sora (LoK: the unit vector at the new position)");
    const float sora2[3] = {0, 0, 1};   // (Sora ran 1 m at a standing Lynel: not a charge)
    CHECK(near(rc_closing(&w, 0, 10, sora2, 1100), 0, 1e-4), "Sora running at a standing Lynel = 0");
    CHECK(rc_closing(&w, 0, 5, sora, 1000) == 0, "no time between the samples = 0");
    CHECK(rc_is_charge(6.5f, 8) && !rc_is_charge(6.0f, 8) && !rc_is_charge(9, 2.9f) && !rc_is_charge(9, 14.0f) && rc_is_charge(9, 13.9f),
          "> 6 m/s at 3..14 m");

    // ---- the sample slots (LoK REACT.prev)
    RcSample prev[RC_NPREV];
    memset(prev, 0, sizeof prev);
    CHECK(rc_slot(prev, 5, 1, 10000) == 0, "the first free slot");
    prev[0] = (RcSample){5, 1, 0, 0, 10000};
    prev[3] = (RcSample){9, 2, 0, 0, 9000};
    CHECK(rc_slot(prev, 9, 2, 10050) == 3, "this actor's own slot");
    CHECK(rc_slot(prev, 9, 3, 10050) == 1, "another id = another actor");
    for (int j = 0; j < RC_NPREV; j++) prev[j] = (RcSample){(uint64_t)(100 + j), 1, 0, 0, 10000};
    CHECK(rc_slot(prev, 50, 1, 12000) == -1, "all 8 slots busy and fresh: none");
    prev[6].ms = 8000;
    CHECK(rc_slot(prev, 50, 1, 12000) == 6, "a slot older than 3 s is taken");

    // ---- the dodge's facing (LoK: toward the threat + 90 deg; no threat = the facing as it is)
    CHECK(near(rc_dodge_face(0, 10, sora, 1.0f), 3.14159265 / 2, 1e-5), "threat ahead on +z -> face +x (90 deg)");
    CHECK(near(rc_dodge_face(10, 0, sora, 1.0f), 3.14159265, 1e-5), "threat on +x -> 180 deg");
    CHECK(rc_dodge_face(NAN, NAN, sora, 1.25f) == 1.25f, "the test key: the facing as it is");
    CHECK(rc_dodge_face(0.05f, 0.05f, sora, 0.5f) == 0.5f, "a threat on top of Sora: the facing as it is");

    printf("%s: %d checks, %d failed\n", g_fail ? "FAIL" : "PASS", g_n, g_fail);
    return g_fail ? 1 : 0;
}
