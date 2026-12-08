// Host test of tools/sora/driver/sora_totk_mickey.h's pure part (LoK sora_mickey.h rules ported to Tears), no game.
// Build + run: sh tools/sora/driver/mickey_test.sh
#include <stdio.h>
#define MK_HOST_TEST
#include "sora_totk_mickey.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
    // ---- the fights: the user's s320 Q4 list (LoK's + temple bosses + Gleeok, Frox, Flux Construct), s321 Q-A exclusions
    const char *yes[] = {"Enemy_Lynel_Junior", "Enemy_Lynel_Boss_Senior", "Enemy_Giant_Junior", "Enemy_Giant_Bone", "Enemy_Golem_Junior",
                         "Enemy_Golem_Fort_A", "Enemy_Sandworm", "Enemy_DungeonBoss_Rito", "Enemy_DungeonBoss_Gerudo", "Enemy_DungeonBoss_Zonau",
                         "Enemy_Drake_Fire", "Enemy_Drake_Mix", "Enemy_Mogurudo_Junior", "Enemy_Mogurudo_Baby_Junior",
                         "Enemy_Zonau_BlockMaster_Junior_Beginning", "Enemy_Zonau_BlockMaster_Senior"};
    for (size_t i = 0; i < sizeof yes / sizeof *yes; i++) CHECK(mk_boss_name(yes[i], false), "%s counts", yes[i]);
    const char *no[] = {"Enemy_Golem_Little", "Enemy_Golem_Little_Fire", "Enemy_Bokoblin_Boss_Junior", "Enemy_Kohga_GolemRider",
                        "Enemy_MiddleBoss_Goron", "Enemy_Zombie_Boss_Junior", "Enemy_Zonau_Robot_Junior", "Enemy_Keese",
                        "Enemy_Ganondorf", "Enemy_Dragon_Darkness", "Enemy_PhantomGanon", "Enemy_Giant"};
    for (size_t i = 0; i < sizeof no / sizeof *no; i++) CHECK(!mk_boss_name(no[i], false), "%s does not count", no[i]);
    CHECK(mk_boss_name("Enemy_Zonau_Robot_Junior", true) && mk_boss_name("Enemy_Keese", true), "Any Enemy: a Construct counts");
    CHECK(!mk_boss_name("Enemy_Ganondorf", true) && !mk_boss_name("Enemy_PhantomGanon_EventStarter", true) && !mk_boss_name("Enemy_Dragon_Darkness_WeakPoint", true),
          "never Ganondorf / the Demon Dragon / Phantom Ganon, even with Any Enemy");
    // ---- the chance: 100 / 80 / 64 / 50 then 50 (khwiki, LoK); a forced value wins, capped at 100
    CHECK(mk_chance_of(0, -1) == 100 && mk_chance_of(1, -1) == 80 && mk_chance_of(2, -1) == 64 && mk_chance_of(3, -1) == 50 && mk_chance_of(9, -1) == 50, "table");
    CHECK(mk_chance_of(2, 30) == 30 && mk_chance_of(0, 250) == 100 && mk_chance_of(0, 0) == 0, "forced");
    unsigned rng = 12345;
    int won = 0;
    for (int i = 0; i < 1000; i++) won += mk_roll(&rng, 64);
    CHECK(won > 580 && won < 700, "64%% roll gives %d of 1000", won);
    rng = 7;
    for (int i = 0; i < 100; i++) CHECK(mk_roll(&rng, 100) && !mk_roll(&rng, 0), "100 always, 0 never");
    // ---- a dropped hit's cost (LoK: dmg x 60 x 50 % / (max life x 100), at least 1)
    CHECK(mk_loss(4, 12, 60, 50) == 10, "a heart of 3 hearts at 50%%: 10 of 60");
    CHECK(mk_loss(1, 40, 60, 50) == 1, "tiny hit: at least 1");
    CHECK(mk_loss(4, 0, 60, 100) == 20, "no max life read: 12");
    // ---- the clamp mask (LoK mk_survive_mask, mkonce)
    CHECK(mk_mask_of(true, true, 0, false, false, false, false, true) == 4, "boss near: armed");
    CHECK(mk_mask_of(true, true, 0, false, false, false, false, false) == 0, "no boss: none");
    CHECK(mk_mask_of(true, true, 1, false, false, false, false, true) == 0, "mkonce: the fight's rescue used");
    CHECK(mk_mask_of(true, false, 1, false, false, false, false, true) == 4, "mkonce off: armed again");
    CHECK(mk_mask_of(true, true, 1, false, false, true, false, false) == 4, "a forced KO still arms");
    CHECK(mk_mask_of(true, true, 1, true, false, false, false, false) == 4 && mk_mask_of(true, true, 1, false, true, false, false, false) == 4, "active / choosing hold it");
    CHECK(mk_mask_of(true, false, 0, false, false, false, true, true) == 0, "doomed: off");
    CHECK(mk_mask_of(false, true, 0, true, true, true, false, true) == 0, "Mickey off: never");
    // ---- his ground combo A330 -> A331 -> A335 (LoK mk_ground_fix by d74)
    CHECK(mk_ground_want(0) == 181 && mk_ground_want(1) == 181 && mk_ground_want(2) == 182 && mk_ground_want(3) == 186 && mk_ground_want(4) == 181, "order");
    // ---- the gauge: bars, full, fractions kept
    int g = 0;
    float fr = 0;
    CHECK(mk_gauge_step(&g, &fr, 99.5f, 300) == 0 && g == 99, "99.5 -> 99, no bar");
    CHECK(mk_gauge_step(&g, &fr, 0.6f, 300) == 1 && g == 100, "the fraction carries: a bar");
    CHECK(mk_gauge_step(&g, &fr, 250, 300) == 2 && g == 300, "full, capped");
    CHECK(mk_gauge_step(&g, &fr, 5, 300) == 0 && g == 300, "full stays");
    g = 0, fr = 0;
    CHECK(mk_gauge_step(&g, &fr, -3, 300) == 0 && g == 0, "nothing for <= 0");
    // ---- the choice (LoK mc_input): nothing in the first 250 ms, up / down toggle, Circle answers, Cross = error
    int cur = 0;
    CHECK(mk_choice_press(&cur, false, false, true, false, 100) == -1 && cur == 0, "too early");
    CHECK(mk_choice_press(&cur, false, true, false, false, 300) == 0 && cur == 1, "down: It's all over");
    CHECK(mk_choice_press(&cur, false, false, true, false, 400) == 2, "confirm: 2");
    CHECK(mk_choice_press(&cur, true, false, false, false, 500) == 0 && cur == 0, "up: back to I won't give up");
    CHECK(mk_choice_press(&cur, false, false, true, false, 600) == 1, "confirm: 1");
    CHECK(mk_choice_press(&cur, false, false, false, true, 700) == 3 && cur == 0, "Cross: the error sound, no answer");
    // ---- (s324 mickey2) the puppet's end rule + pelvis scale (LoK s118 mkrig / mkysc / mkswim; the rig itself: mkpup_test.c)
    CHECK(mk_mimic_ends(true, false) && !mk_mimic_ends(true, true) && !mk_mimic_ends(false, false), "a mimic state ends Mickey only without his rig");
    CHECK(fabsf(mk_pup_ysc(40, 100, -1, 100, false) - 0.4f) < 1e-6f && fabsf(mk_pup_ysc(40, 100, -1, 100, true) - 1) < 1e-6f &&
          fabsf(mk_pup_ysc(40, 100, 30, 100, true) - 0.3f) < 1e-6f, "pelvis scale: auto / swim / mkysc");
    printf("mickey_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
