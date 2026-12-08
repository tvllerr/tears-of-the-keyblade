// Host test of tools/sora/driver/sora_totk_kbland.h (s324 kbA300: LoK's "landing only on the ground" in Tears), no game.
// Build + run: sh tools/sora/driver/kbland_test.sh
#include <stdio.h>
#define KBL_HOST_TEST
#include "sora_totk_kbland.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
    CHECK(KBL_DEFAULT == 1, "default ON (s324 live PASS: a bug fix, LoK's rule)");
    // key off = the s323 rule exactly: the verb's own air phase alone
    CHECK(!kbl_blow_air(false, 1, false), "off: verb 34 (ground) with the Cct air step = up, as before");
    CHECK(kbl_blow_air(true, 0, false) && kbl_blow_air(true, 1, false), "off: an air verb = air, as before");
    CHECK(!kbl_blow_air(false, 0, false) && !kbl_blow_air(false, -1, false), "off: a ground verb on the ground = up");
    // key on: the body's own flag counts too (the s322 a7fin knockback: verb 34, Cct mode 1, 2.4 m up)
    CHECK(kbl_blow_air(false, 1, true), "on: verb 34 with the Cct air step = still flying, the blow loops");
    CHECK(!kbl_blow_air(false, 0, true), "on: the Cct ground step = up, the landing may start");
    CHECK(!kbl_blow_air(false, -1, true), "on: no bridge (mode -1) = the verb alone");
    CHECK(!kbl_blow_air(false, 2, true) && !kbl_blow_air(false, 9, true), "on: other / unread modes (2+, 9) = the verb alone");
    CHECK(kbl_blow_air(true, 0, true), "on: an air verb stays air");
    printf("kbland_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
