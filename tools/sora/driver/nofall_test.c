// Host test of runtime/sora_nofall_core.h (s322 nofall: the exe's drop of Link's fall damage, LoK "KH2 has no fall
// damage"). Build + run: sh tools/sora/driver/nofall_test.sh
#include <stdio.h>
#include "sora_nofall_core.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
    for (int k = 0; k < 32; k++) {   // (whatever bit the fall's record type is)
        uint32_t m = 1u << k, other = 1u << ((k + 7) & 31);
        CHECK(nf_decide(0, 0, 0, 0) == NF_NONE && nf_decide(0, 17, m, 0) == NF_NONE, "mask 0 (the key off / no driver) = nothing, as before");
        CHECK(nf_decide(0, 0, m, m) == NF_NONE && nf_decide(5, 0, 0, m) == NF_NONE, "no non-attack damage pending = nothing (an attack hit alone is TotK's)");
        CHECK(nf_decide(0, 16, m, m) == NF_DROP && nf_decide(0, 1, m, m) == NF_DROP && nf_decide(-1, 40, m, m) == NF_DROP, "fall damage alone = dropped (bit %d)", k);
        CHECK(nf_decide(2, 16, m, m) == NF_KEEP, "fall + an attack hit in the same update = TotK's (no partial drop)");
        CHECK(nf_decide(0, 16, m | other, m) == NF_KEEP, "fall + another type (fire / cold) = TotK's");
        CHECK(nf_decide(0, 16, other, m) == NF_KEEP, "another type alone = TotK's");
        CHECK(nf_decide(0, 16, 0, m) == NF_KEEP, "damage with no type bit = TotK's (not known to be a fall)");
        CHECK(nf_decide(0, 16, m, m | other) == NF_DROP, "a wider mask still drops the fall alone");
    }
    printf("nofall_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
