// Host test of tools/sora/driver/sora_totk_world.h (s323 worldobj: LoK's breakables / trees / barrels / switches on TotK's
// world objects), the pure part only (WO_HOST), no game:
//  1. the "TKWO 1" row parser + the sorted lookup (names cut at 47), on MADE-UP rows (no game data);
//  2. LoK brk_strike's rate pick (swing / finisher / Blizzard / Fire burn words / Thunder lightning rule) and its
//     hits-to-break n = ceil(max x min(1, rate x k));
//  3. LoK world_blade's tree damage and the spell cylinder;
//  4. (optional, arg 1) a REAL table (worldobj.py's output): it parses, it is sorted, and LoK's numbers on its rows.
// Build + run: sh tools/sora/driver/world_test.sh [out dir] [totk_worldobj.txt]
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define WO_HOST 1
#include "sora_totk_world.h"

static int fails, runs;
#define CHECK(c) do { runs++; if (!(c)) { fails++; printf("  FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

static WoRow mk(const char *line) {
    WoRow r;
    int ok = wo_parse_line(line, &r);
    if (!ok) printf("  (not parsed: %s)\n", line);
    CHECK(ok);
    return r;
}

int main(int argc, char **argv) {
    // 1. parser + lookup (made-up names and numbers)
    WoRow t[4];
    t[0] = mk("O\tAaaBox_01\tb\t40\t500\t100000\t0\t1000\t1000\t100000\t100000\twood\t0\n");
    t[1] = mk("O\tBbbPot\tb\t1\t1000\t100000\t1000\t1000\t1000\t100000\t100000\tceramic\t0\n");
    t[2] = mk("O\tCccTree_With_A_Very_Long_Name_That_Goes_Past_Fortyseven\tt\t40\t1000\t1000\t0\t1000\t1000\t-1\t1000\tStandingTree\t1\n");
    t[3] = mk("O\tDddSwitchHit\ts\t0\t-1\t-1\t-1\t-1\t-1\t-1\t-1\tstone\t0\n");
    CHECK(t[0].kind == 'b' && t[0].life == 40 && t[0].rate[WR_SMALL] == 500 && t[0].rate[WR_LARGE] == 100000 && !strcmp(t[0].mat, "wood"));
    CHECK(t[2].nullify == 1 && t[2].rate[WR_LTN] == -1 && strlen(t[2].name) == 47);
    CHECK(t[3].kind == 's' && t[3].life == 0);
    WoRow bad;
    CHECK(!wo_parse_line("E\tEnemy_X\t1\n", &bad));
    CHECK(!wo_parse_line("O\tX\tq\t1\t1\t1\t1\t1\t1\t1\t1\tm\t0\n", &bad));   // (unknown kind)
    CHECK(!wo_parse_line("O\tX\tb\t1\t1\t1\n", &bad));                       // (short row)
    CHECK(wo_find(t, 4, "BbbPot") == &t[1]);
    CHECK(wo_find(t, 4, "AaaBox_01") == &t[0] && wo_find(t, 4, "DddSwitchHit") == &t[3]);
    CHECK(wo_find(t, 4, "CccTree_With_A_Very_Long_Name_That_Goes_Past_Fo") == &t[2]);   // (the exe's names are cut at 47)
    CHECK(!wo_find(t, 4, "Bbb") && !wo_find(t, 4, "Zzz") && !wo_find(t, 4, ""));
    // 2. LoK brk_strike (crate: Small 0.5 / Large 100 / Arrow 0; pot: Small 1 / Large 100 / Arrow 1)
    CHECK(wo_rate(&t[0], WOH_SWING, 1) == 0.5f && wo_rate(&t[0], WOH_FINISH, 1) == 100.0f && wo_rate(&t[0], WOH_ICE, 1) == 0.0f);
    CHECK(wo_brk_n(40, 0.5f, 100) == 20);    // (two swings break a crate, as LoK on BotW's boxes)
    CHECK(wo_brk_n(40, 100.0f, 100) == 40);  // (a finisher: at once)
    CHECK(wo_brk_n(40, 0.0f, 100) == -1);    // (Blizzard on a crate: Arrow 0 = no effect)
    CHECK(wo_brk_n(40, 0.5f, 50) == 10 && wo_brk_n(1, 0.01f, 100) == 1 && wo_brk_n(40, 1.5f, 100) == 40);
    CHECK(wo_rate(&t[1], WOH_ICE, 1) == 1.0f);
    // Fire = LoK's burn words (Kibako, Barrel, Wood, Board, Fence, Ivy, Balloon, Nest, Logs, FlyShield), not TotK's Fire rate
    WoRow k = t[1];
    strcpy(k.name, "Kibako_Contain_01");
    CHECK(wo_rate(&k, WOH_FIRE, 1) == 100.0f && wo_rate(&t[1], WOH_FIRE, 1) == 0.0f);
    CHECK(wo_burns("DgnObj_Small_BoxWood_A_02") && wo_burns("Obj_Plant_IvyBurn_A_01") && !wo_burns("Pot") && !wo_burns("Obj_Mineral_A_01"));
    // Thunder = LoK's lightning rule: TotK's Lightning rate > 0; brkltn 0 = nothing; no rate (-1) = nothing
    CHECK(wo_rate(&t[0], WOH_THUNDER, 1) == 100.0f && wo_rate(&t[0], WOH_THUNDER, 0) == 0.0f && wo_rate(&t[2], WOH_THUNDER, 1) == 0.0f);
    CHECK(wo_rate(&t[3], WOH_SWING, 1) == 0.0f && wo_rate(&t[3], WOH_FINISH, 1) == 0.0f);   // (-1 rates count as 0)
    // 3. trees: LoK world_blade (Str 5 x power 100 = 5 of 40 = 8 hits; finisher x 200 %)
    CHECK(wo_tree_dmg(5, 100, 100, 200, false) == 5 && wo_tree_dmg(5, 100, 100, 200, true) == 10);
    CHECK(wo_tree_dmg(5, 33, 100, 200, false) == 2 && wo_tree_dmg(1, 10, 100, 200, false) == 1);
    float c[3] = {0, 0, 0}, in[3] = {0.5f, 0.9f, 0}, out_r[3] = {1.1f, 0, 0}, out_y[3] = {0, 2.1f, 0};
    CHECK(wo_in_cyl(in, c, 1.0f, 1.0f, 1.0f) && !wo_in_cyl(out_r, c, 1.0f, 1.0f, 1.0f) && !wo_in_cyl(out_y, c, 1.0f, 1.0f, 2.0f));
    CHECK(WO_ATTR_CUT == 0x580000ull);
    // (s324 worldobj2) a barrel's whole life through TotK's rate: 20 life at SmallWeapon 0.25 = 80; rate 1.0 / none / 0 = life
    CHECK(wo_whole_dmg(20, 250) == 80 && wo_whole_dmg(20, 1000) == 20 && wo_whole_dmg(20, -1) == 20 && wo_whole_dmg(20, 0) == 20);
    CHECK(wo_whole_dmg(7, 300) == 24 && wo_whole_dmg(20, 100000) == 20);
    // 4. a real table
    if (argc > 1) {
        FILE *f = fopen(argv[1], "rb");
        CHECK(f != NULL);
        if (f) {
            char line[512];
            static WoRow rows[4096];
            int n = 0, bad_n = 0, cnt[5] = {0};
            CHECK(fgets(line, sizeof line, f) && !strncmp(line, "# TKWO 1", 8));
            while (fgets(line, sizeof line, f) && n < 4096) {
                if (line[0] == '#') continue;
                if (wo_parse_line(line, &rows[n])) cnt[strchr("btkxs", rows[n].kind) - "btkxs"]++, n++;
                else bad_n++;
            }
            fclose(f);
            CHECK(bad_n == 0 && n > 200);
            int sorted = 1;
            for (int i = 1; i < n; i++) sorted &= wo_cmp(rows[i - 1].name, rows[i].name) < 0;
            CHECK(sorted);
            const WoRow *kb = wo_find(rows, n, "Kibako_Contain_01"), *pot = wo_find(rows, n, "Pot"), *bb = wo_find(rows, n, "BarrelBomb");
            CHECK(kb && kb->kind == 'b' && pot && pot->kind == 'b' && bb && bb->kind == 'x');
            CHECK(!wo_find(rows, n, "AsbObj_WoodSquare_A_M_01"));   // (Ultrahand parts: no LoK answer, left out)
            if (kb) printf("  real: crate %s life %d: swing %d, finisher %d, Blizzard %d, Fire %d, Thunder %d hits of life\n", kb->name,
                           kb->life, wo_brk_n(kb->life, wo_rate(kb, WOH_SWING, 1), 100), wo_brk_n(kb->life, wo_rate(kb, WOH_FINISH, 1), 100),
                           wo_brk_n(kb->life, wo_rate(kb, WOH_ICE, 1), 100), wo_brk_n(kb->life, wo_rate(kb, WOH_FIRE, 1), 100),
                           wo_brk_n(kb->life, wo_rate(kb, WOH_THUNDER, 1), 100));
            printf("  real table %s: %d rows (%d b, %d t, %d k, %d x, %d s)\n", argv[1], n, cnt[0], cnt[1], cnt[2], cnt[3], cnt[4]);
        }
    }
    printf("world_test: %d / %d checks passed\n", runs - fails, runs);
    return fails != 0;
}
