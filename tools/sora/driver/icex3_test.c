// Host test of runtime/sora_icex3_core.h (s324 t013c icex3: the exe's ice break for Sora's hits with TotK's own frozen-hit
// bonus, Legend of Kairi's BotW ice break). Build + run: sh tools/sora/driver/icex3_test.sh
#include <stdio.h>
#include "sora_icex3_core.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// a frozen unit whose forbid window ran out, frozen by no known source (Sora's Blizzard through the chemistry: src 0)
static IxUnit frozen(void) { IxUnit u = {0x8000u, 0, 8u, 10.0f, 0.0f, 0, 0}; return u; }

int main(void) {
    const uint32_t SMALL = 1u << 2, LARGE = 1u << 3, THRUST = 1u << 4, ARROW = 1u << 6, BOMB = 1u << 7, BEAM = 1u << 14,
                   SPIKE = 1u << 18, FIRE = 1u << 10, ICE = 1u << 11, ELEC = 1u << 12, DUR = 1u << 13, WATER = 1u << 20;
    IxUnit u = frozen();
    CHECK(ix_breaks(&u, SMALL, 0) && ix_breaks(&u, LARGE, 0) && ix_breaks(&u, THRUST, 0), "a blade hit breaks the ice (TotK's 0x443fe kinds)");
    CHECK(ix_breaks(&u, ARROW, 0) && ix_breaks(&u, BOMB, 0) && ix_breaks(&u, BEAM, 0) && ix_breaks(&u, SPIKE, 0), "arrow / bomb / beam / spike kinds break it too");
    CHECK(!ix_breaks(&u, FIRE, 0) && !ix_breaks(&u, ICE, 0) && !ix_breaks(&u, ELEC, 0) && !ix_breaks(&u, DUR, 0) && !ix_breaks(&u, WATER, 0),
          "Fire / Ice (Blizzard) / Electric / Durability / Water hits do not (not in TotK's mask)");
    CHECK(ix_breaks(&u, ICE | SMALL, 0), "a batch with one breaking kind breaks it");
    CHECK(!ix_breaks(&u, 0, 0), "no kinds = nothing");

    IxUnit v = u; v.st2c = 0;
    CHECK(!ix_breaks(&v, SMALL, 0), "not frozen (state bit 3 clear) = nothing");
    v = u; v.st2c = 8u | 2u;
    CHECK(ix_breaks(&v, SMALL, 0), "frozen with other state bits = breaks");
    v = u; v.ev28 = 1;
    CHECK(!ix_breaks(&v, SMALL, 0), "froze this update (event bit 0) = TotK does not break it this update either");
    v = u; v.ev28 = 2;
    CHECK(!ix_breaks(&v, SMALL, 0), "TotK's own FrozenBreak this update = not marked again (no double bonus)");
    v = u; v.f24 |= 0x20u;
    CHECK(!ix_breaks(&v, SMALL, 0), "thaw already requested (+0x24 bit 5) = one bonus per ice");

    v = u; v.forbid = 10.0f; v.forbid_left = 4.0f;
    CHECK(!ix_breaks(&v, SMALL, 0), "ForbidFrozenBreak window still running = no break (TotK's 10 updates)");
    v.forbid_left = 0.0f;
    CHECK(ix_breaks(&v, SMALL, 0), "window over = breaks");
    v.forbid = 0.0f; v.forbid_left = 3.0f;
    CHECK(ix_breaks(&v, SMALL, 0), "no window at all (+0x74 <= 0) = breaks (TotK's or)");

    v = u; v.src3c = 77;
    CHECK(!ix_breaks(&v, SMALL, 77), "the hit from the actor that froze it (lc+0x248 == +0x3c) = no break");
    CHECK(ix_breaks(&v, SMALL, 78) && ix_breaks(&v, SMALL, 0), "another source = breaks");
    v.src44 = 1;
    CHECK(ix_breaks(&v, SMALL, 77), "+0x44 set = no source check (TotK's iVar6 = 0)");

    CHECK(ix_extra(3.0f, 1) == 2 && ix_extra(3.0f, 10) == 20 && ix_extra(3.0f, 0) == 0, "x3: 1 -> +2, 10 -> +20");
    CHECK(ix_extra(1.0f, 7) == 0, "rate 1 = no bonus");
    CHECK(ix_extra(2.5f, 3) == 4, "(int)(2.5 x 3) - 3 = 4 (TotK's fcvtzs truncation)");
    printf("icex3_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
