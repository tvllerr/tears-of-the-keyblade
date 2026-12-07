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
    // ---- (s323 NODMG) the lc +0x1780 start-damage gates: freeze bit 15, shock bit 10 (main+0x327968)
    CHECK(me_gate_bit(ME_ICE) == 0x8000u && me_gate_bit(ME_ELECTRIC) == 0x400u && me_gate_bit(0) == 0, "gates: freeze 0x8000, shock 0x400");
    // nothing cleared = never a put-back, whatever happens
    me_req_start(&r, ME_ICE, 15);
    CHECK(r.gate == 0 && r.hold == 0, "start: no gate pending");
    a = me_req_step(&r, 14, 0);
    CHECK(a == MEA_SET && me_gate_step(&r, a) == 0, "set without a cleared gate: nothing");
    a = me_req_step(&r, 14, 0);
    CHECK(a == MEA_TAKEN && me_gate_step(&r, a) == 0 && r.hold == 0, "taken without a gate: nothing");
    // gate cleared at the set: back ME_NODMG_HOLD updates after the take, exactly once
    me_req_start(&r, ME_ELECTRIC, 15);
    a = me_req_step(&r, 14, 0);
    CHECK(a == MEA_SET, "set");
    r.gate = me_gate_bit(ME_ELECTRIC);   // (the driver cleared it)
    CHECK(me_gate_step(&r, a) == 0, "not back at the set");
    a = me_req_step(&r, 14, 2);
    CHECK(a == MEA_NONE && me_gate_step(&r, a) == 0, "not back while the request waits");
    a = me_req_step(&r, 14, 0);
    CHECK(a == MEA_TAKEN && me_gate_step(&r, a) == 0 && r.hold == ME_NODMG_HOLD, "taken: hold starts");
    n = 0;
    int back = 0;
    while (!back && n < 50) back = me_gate_step(&r, me_req_step(&r, 4, 0)), n++;
    CHECK(back && n == ME_NODMG_HOLD, "back %d updates after the take (got %d)", ME_NODMG_HOLD, n);
    r.gate = 0;   // (the driver's me_gate_back)
    CHECK(me_gate_step(&r, me_req_step(&r, 4, 0)) == 0, "once only");
    // a request the game never takes: the gate goes back at once with the clear
    me_req_start(&r, ME_ICE, 10);
    a = me_req_step(&r, 8, 0);
    r.gate = me_gate_bit(ME_ICE);
    int got = 0;
    for (n = 0; n < 20 && !got; n++) got = me_gate_step(&r, a = me_req_step(&r, 8, 4));
    CHECK(got && a == MEA_CLEAR, "never taken: back with the clear (action %d)", a);
    // a new start drops nothing silently: me_req_start resets the pending gate (the driver puts it back first)
    r.gate = 0x8000u, r.hold = 2;
    me_req_start(&r, ME_ICE, 10);
    CHECK(r.gate == 0 && r.hold == 0, "start resets the gate fields");
    // ---- (s323 NODMG ice) a freeze through the chemistry: pending there = still our request; consumed = taken
    CHECK(me_chem_req(1, ME_REQ_FREEZE) == ME_REQ_FREEZE && me_chem_req(3, ME_REQ_FREEZE) == ME_REQ_FREEZE, "pending = set");
    CHECK(me_chem_req(0, ME_REQ_FREEZE) == 0, "consumed = taken");
    me_req_start(&r, ME_ICE, 15);
    CHECK(me_req_step(&r, 5, me_chem_req(0, ME_REQ_FREEZE)) == MEA_SET, "chem: landed -> set");
    CHECK(me_req_step(&r, 5, me_chem_req(1, ME_REQ_FREEZE)) == MEA_NONE, "chem: still pending -> wait");
    CHECK(me_req_step(&r, 5, me_chem_req(0, ME_REQ_FREEZE)) == MEA_TAKEN, "chem: consumed -> taken");
    me_req_start(&r, ME_ICE, 15);
    me_req_step(&r, 5, 0);
    a = MEA_NONE, n = 0;
    while (a == MEA_NONE && n < 50) a = me_req_step(&r, 5, me_chem_req(1, ME_REQ_FREEZE)), n++;
    CHECK(a == MEA_CLEAR && n == ME_TAKE_WAIT, "chem: never consumed -> clear after %d (got %d)", ME_TAKE_WAIT, n);
    // ---- (s323 NODMG ice) Sora's next landed hit thaws our ice once TotK's ForbidFrozenBreak timer is out
    CHECK(me_icebreak(1, 14, 13, 0.0f) == 1, "landed after the forbid window: break");
    CHECK(me_icebreak(1, 14, 13, 3.0f) == 0, "inside ForbidFrozenBreak: no break");
    CHECK(me_icebreak(1, 14, 14, 0.0f) == 0, "no life loss: no break");
    CHECK(me_icebreak(0, 14, 13, 0.0f) == 0, "not our ice: TotK's own");
    CHECK(me_icebreak(1, 14, -1, 0.0f) == 0, "life unreadable: nothing");
    printf("magicelem_test: %d / %d passed\n", g_n - g_fail, g_n);
    return g_fail != 0;
}
