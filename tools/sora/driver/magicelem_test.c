// Host test of tools/sora/driver/sora_totk_magicelem.h's pure part (Legend of Kairi's mgelem: Blizzard freezes, Thunder
// shocks, after the hit has landed), no game. Build + run: sh tools/sora/driver/magicelem_test.sh
#include <stdint.h>
#include <stdio.h>
#define SORA_ME_HOST
#include "sora_totk_magicelem.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
    // ---- LoK mgelem_hit: Blizzard (1) ice, Thunder (2) electric, the rest none
    CHECK(me_elem_for(1) == ME_ICE && me_elem_for(2) == ME_ELECTRIC, "Blizzard ice, Thunder electric");
    CHECK(me_elem_for(0) == 0 && me_elem_for(3) == 0 && me_elem_for(4) == 0 && me_elem_for(-1) == 0, "Fire / Cure / others none");
    CHECK(me_req_bit(ME_ICE) == 4 && me_req_bit(ME_ELECTRIC) == 2 && me_req_bit(0) == 0, "unit +0x20 bits: freeze 4, shock 2");
    // ---- the kind carries the element above hitreact's tag + type (HR_TAG 0x1000, HR_TYPE bits 16..20)
    int kind = 0x1000 | (12 << 16) | 0x11;
    CHECK(ME_ELEM_OF(kind | ME_ELEM(ME_ICE)) == ME_ICE && ((kind | ME_ELEM(ME_ICE)) & ~ME_ELEM(0x1f)) == kind, "element in / out, kind kept");
    CHECK(ME_ELEM_OF(kind) == 0 && ME_ELEM_OF(0) == 0, "no element");
    // ---- the request: waits for the life drop (LoK: damage first), writes, sees it taken
    MeReq r;
    me_req_start(&r, ME_ICE, 15);
    CHECK(r.phase == MER_LAND, "starts waiting");
    CHECK(me_req_step(&r, 15, 0) == MEA_NONE && me_req_step(&r, 15, 0) == MEA_NONE, "not landed: nothing");
    CHECK(me_req_step(&r, 5, 0) == MEA_SET && r.phase == MER_SENT, "landed: set");
    CHECK(me_req_step(&r, 5, 4) == MEA_NONE, "still set: wait");
    CHECK(me_req_step(&r, 5, 0) == MEA_TAKEN && r.phase == MER_IDLE, "game took it");
    CHECK(me_req_step(&r, 0, 0) == MEA_NONE, "idle stays idle");
    // other bits on the unit do not count as ours
    me_req_start(&r, ME_ELECTRIC, 10);
    CHECK(me_req_step(&r, 9, 4) == MEA_SET, "shock set");
    CHECK(me_req_step(&r, 9, 4) == MEA_TAKEN, "a freeze bit is not the shock bit: taken");
    // never taken -> cleared after ME_TAKE_WAIT
    me_req_start(&r, ME_ICE, 10);
    CHECK(me_req_step(&r, 8, 0) == MEA_SET, "set");
    int a = MEA_NONE, n = 0;
    while (a == MEA_NONE && n < 100) a = me_req_step(&r, 8, 4), n++;
    CHECK(a == MEA_CLEAR && n == ME_TAKE_WAIT, "cleared after %d updates (got %d, action %d)", ME_TAKE_WAIT, n, a);
    // never landed -> no request after ME_LAND_WAIT
    me_req_start(&r, ME_ELECTRIC, 10);
    a = MEA_NONE, n = 0;
    while (a == MEA_NONE && n < 200) a = me_req_step(&r, 10, 0), n++;
    CHECK(a == MEA_NOLAND && n == ME_LAND_WAIT && r.phase == MER_IDLE, "no landing after %d (got %d)", ME_LAND_WAIT, n);
    // a killing hit still counts as landed (LoK sends the element after any damage)
    me_req_start(&r, ME_ICE, 5);
    CHECK(me_req_step(&r, 0, 0) == MEA_SET, "kill = landed");
    // no element = no request
    me_req_start(&r, 0, 5);
    CHECK(r.phase == MER_IDLE && me_req_step(&r, 0, 0) == MEA_NONE, "no element idle");
    printf("magicelem_test: %d / %d passed\n", g_n - g_fail, g_n);
    return g_fail != 0;
}
