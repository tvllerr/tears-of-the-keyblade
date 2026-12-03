// Host test of tools/sora/driver/sora_totk_dot.h (s321 zipfix: LoK malnoflinch's rule in Tears), no game.
// Build + run: sh tools/sora/driver/dot_test.sh
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sora_totk_dot.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
    CHECK(DOT_DEFAULT == 1, "default ON = LoK's malnoflinch default");
    // ---- an enemy's hit: TotK plays its reaction on the drop's update (fight logs: 151 / 152) -> KH2's flinch, as before
    CHECK(dot_kind(12, 10, 12, 12, true) == DOT_HIT, "drop 2 with a reaction verb = a hit");
    CHECK(dot_kind(12, 4, 12, 12, true) == DOT_HIT, "a big drop with a reaction = a hit");
    // ---- damage over time: no reaction verb (Wait / Walk / FeelCold ...) -> no flinch, the life is taken
    CHECK(dot_kind(12, 11, 12, 12, false) == DOT_TICK, "1 quarter heart, no reaction = damage over time");
    CHECK(dot_kind(10, 8, 12, 12, false) == DOT_TICK, "2 quarter hearts (LoK's malice tick), no reaction = damage over time");
    CHECK(dot_kind(2, 0, 12, 12, false) == DOT_TICK, "the last tick (to 0) too: TotK's own Game Over follows");
    // ---- a max-hearts drop (gloom): the clamp to the lower max is no hit, with or without a verb
    CHECK(dot_kind(12, 8, 8, 8, false) == DOT_MAXDROP, "max fell 12 -> 8 an update earlier, life clamps 12 -> 8");
    CHECK(dot_kind(12, 8, 8, 8, true) == DOT_MAXDROP, "the clamp with a reaction verb still is no hit");
    CHECK(dot_kind(12, 8, 12, 8, false) == DOT_MAXDROP, "max and life fall together (caller's gate skips this; still no hit)");
    CHECK(dot_kind(8, 6, 8, 8, true) == DOT_HIT, "after the clamp a real hit flinches again");
    CHECK(dot_kind(8, 6, 8, 8, false) == DOT_TICK, "after the clamp a tick is damage over time");
    CHECK(dot_kind(12, 7, 8, 8, true) == DOT_HIT, "below the new max = a real hit, not the clamp");
    // ---- not a drop
    CHECK(dot_kind(10, 12, 12, 12, false) == DOT_HIT && dot_kind(10, 10, 12, 12, false) == DOT_HIT, "a heal / no change: caller's job");
    // ---- the reaction set
    CHECK(dot_reaction_verb(152, true, false) && dot_reaction_verb(188, false, true) && dot_reaction_verb(279, false, false),
          "verb_hurt, the knockdown verbs and 279 Damage are reactions");
    CHECK(!dot_reaction_verb(40, false, false) && !dot_reaction_verb(231, false, false) && !dot_reaction_verb(1, false, false),
          "40 Wait, 231 FeelCold, 1 Walk are not");
    // ---- the test aid's schedule
    double at = 0, every = 0;
    int c = 0;
    CHECK(dot_test_parse("20", &at, &every, &c) && at == 20 && every == 0 && c == 1, "one tick at 20 s");
    CHECK(dot_test_parse("20,1.5,8", &at, &every, &c) && at == 20 && every == 1.5 && c == 8, "8 ticks every 1.5 s from 20 s");
    CHECK(dot_test_parse("20,0,8", &at, &every, &c) && c == 1, "no period = one tick");
    CHECK(!dot_test_parse("", &at, &every, &c) && !dot_test_parse(NULL, &at, &every, &c) && !dot_test_parse("-1", &at, &every, &c) &&
          !dot_test_parse("x", &at, &every, &c), "empty / negative / junk = off");
    printf("dot_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
