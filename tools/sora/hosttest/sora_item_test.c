// Host test of runtime/sora_item.h's pure part (s336 tlootprobe): the CreateArg main+0x599670 takes, filled as the AI node
// ExecuteGenericRequestCreateActor fills it (enter main+0x231fa58), and the instance Hash fold (te_fold's).
// Build + run: sh tools/sora/hosttest/test_item.sh
#include <stdio.h>
#include "../../../runtime/sora_item.h"

static int g_fail, g_n;
#define CHECK(c) do { g_n++; if (!(c)) g_fail++, printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } while (0)

static float f_at(const uint8_t *a, int o) { float f; memcpy(&f, a + o, 4); return f; }

int main(void) {
    uint8_t a[SORA_ITEM_ARG_SIZE + 8];
    memset(a, 0xcc, sizeof a);
    const float pos[3] = {1.5f, -2.25f, 300.0f};
    sora_item_arg_fill(a, pos, 1.0f, 0.0f, 0x1122334455667788ull);
    CHECK(SORA_ITEM_ARG_SIZE == 0x98);
    CHECK(f_at(a, 0) == 1.5f && f_at(a, 4) == -2.25f && f_at(a, 8) == 300.0f);
    static const float id[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};   // (the node's default rot, main+0x2d02770)
    for (int i = 0; i < 9; i++) CHECK(f_at(a, 0x0c + 4 * i) == id[i]);
    for (int i = 0; i < 3; i++) CHECK(f_at(a, 0x30 + 4 * i) == 1.0f);   // (main+0x2d02848)
    uint64_t inst;
    memcpy(&inst, a + 0x40, 8);
    CHECK(inst == 0x1122334455667788ull);
    CHECK(a[0x90] == 3);
    for (int o = 0x48; o < 0x90; o++) CHECK(a[o] == 0);
    for (int o = 0x91; o < SORA_ITEM_ARG_SIZE; o++) CHECK(a[o] == 0);
    CHECK(a[SORA_ITEM_ARG_SIZE] == 0xcc);   // nothing written past the arg
    sora_item_arg_fill(a, pos, 0.0f, 1.0f, 0);   // yaw 90 deg: c 0, s 1 (row-major about Y, GUESS sense)
    CHECK(f_at(a, 0x0c) == 0.0f && f_at(a, 0x14) == 1.0f && f_at(a, 0x24) == -1.0f && f_at(a, 0x2c) == 0.0f);
    // fold == the co-op driver's te_fold (tools/sora/driver/sora_totk_netedmg_core.h; its header needs LoK's linkpos_edmg.h,
    // so its formula is written out here: (u32)(h ^ h >> 32), 0 -> 1, h 0 -> 0)
    static const uint64_t hs[] = {0, 1, 0xffff3c96f8e01825ull, 0x0000000100000001ull, 0x8000000000000000ull, 0x123456789abcdef0ull};
    for (unsigned i = 0; i < sizeof hs / sizeof *hs; i++) { uint32_t f = (uint32_t)(hs[i] ^ (hs[i] >> 32)); CHECK(sora_item_fold(hs[i]) == (hs[i] ? (f ? f : 1u) : 0u)); }
    CHECK(sora_item_fold(0) == 0 && sora_item_fold(0x0000000100000001ull) == 1);
    // (review337b F4) the exe lists loot names only (LoK lt_is_loot's prefixes)
    CHECK(sora_item_loot_name("Item_Enemy_130") && sora_item_loot_name("Weapon_Sword_167") && sora_item_loot_name("PutRupee"));
    CHECK(!sora_item_loot_name("Obj_TreeSkyBroadleaf_A_L") && !sora_item_loot_name("Enemy_Zonau_Robot_Junior_Beginning"));
    CHECK(!sora_item_loot_name("Player") && !sora_item_loot_name("Npc_King") && !sora_item_loot_name("Item") && !sora_item_loot_name(NULL));
    CHECK(!sora_item_loot_name("Ite") && !sora_item_loot_name("Pu") && !sora_item_loot_name(""));
    printf("sora_item_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
