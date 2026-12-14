// Host test of sora_totk_netbossbrain_core.h (s334 tbossbrain): the co-op boss keeps fighting behind the owner's menu.
// The gate, the brain's own clock, the blow floor (LoK sora_nopause.h:37-38), the 16-place pay queue (review334n 2) and the
// body top's drop / flush rule (review334n 1), plus a model of the B1 round (a kill behind the camp pays after the close,
// once) and of the reload cases (Game Over / a load first: dropped, never paid). No game, no socket.
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "sora_totk_netbossbrain_core.h"

static int g_pass, g_fail;
#define CHECK(c, ...) do { if (c) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static HlbGateIn gate(void) {
    HlbGateIn g = {.key = true, .on = true, .net_on = true, .body_off = true, .world = true, .loading = false};
    return g;
}
static HlbPay pay(int i) {
    HlbPay p = {.kind = 5, .i = i, .lv = 30, .hp_max = 900, .hp_pct = 100, .exp = 0, .boss = true, .at_ms = 1000u + (uint64_t)i};
    snprintf(p.kname, sizeof p.kname, "kill%d", i);
    return p;
}
static HlbTopIn top(int n) {
    HlbTopIn in = {.queued = n, .world = true, .loading = false, .gameover = false, .camp = false};
    return in;
}

// the B1 round's shape: 30 updates/s; the owner's body is off (KH2 camp, netnopause) from menu_a to menu_b s, the camp still
// "closing" for close_n updates after it; a friend's kill lands at kill_s; key = TOTK_SORA_NETBOSS_MENUHITS. go_s >= 0 = TotK's
// Game Over screen comes at go_s (and stays 3 s, then a reload with a world). Returns the pays; *pay_u = the update it paid at.
static int sim_b1(bool key, int menu_a, int menu_b, int close_n, int kill_s, int go_s, int *pay_u, unsigned *dropped) {
    HlbPayQ r;
    memset(&r, 0, sizeof r);
    int paid = 0;
    *pay_u = -1;
    for (int u = 0; u < 110 * 30; u++) {
        bool body_off = key && u >= menu_a * 30 && u < menu_b * 30;   // (key 0: the menu pauses as single player: no kill path here)
        bool camp = u >= menu_a * 30 && u < menu_b * 30 + close_n;
        bool go = go_s >= 0 && u >= go_s * 30 && u < (go_s + 3) * 30;
        if (!body_off) {   // the body: hlb_body_top first
            HlbTopIn in = {.queued = r.n, .world = true, .loading = false, .gameover = go, .camp = camp};
            int t = hlb_top_rule(&in);
            if (t == HLB_TOP_DROP) hlb_payq_drop(&r);
            HlbPay q;
            if (t == HLB_TOP_FLUSH) while (hlb_payq_pop(&r, &q)) paid++, *pay_u = u;
        }
        if (u == kill_s * 30) {   // hl_pay: the owner half waits only with the key and the body off
            HlbPay p = pay(0);
            if (hlb_pay_waits(key, body_off)) hlb_payq_push(&r, &p);
            else paid++, *pay_u = u;
        }
    }
    *dropped = r.dropped;
    return paid;
}

int main(void) {
    // ---- the gate
    HlbGateIn g = gate();
    CHECK(hlb_behind_on(&g), "all set: the brain runs behind the menu");
    g = gate(), g.key = false;      CHECK(!hlb_behind_on(&g), "key 0: never");
    g = gate(), g.on = false;       CHECK(!hlb_behind_on(&g), "no co-op bosses / Heartless: never");
    g = gate(), g.net_on = false;   CHECK(!hlb_behind_on(&g), "net off: never");
    g = gate(), g.body_off = false; CHECK(!hlb_behind_on(&g), "the body ran: its own heartless_late");
    g = gate(), g.world = false;    CHECK(!hlb_behind_on(&g), "no world: never");
    g = gate(), g.loading = true;   CHECK(hlb_behind_on(&g), "a load: heartless_late runs its own load rule (it removes them)");

    // ---- the brain's own clock
    double last = -1;
    CHECK(hlb_kh(10.0, &last, 60.0f) == 0.0f && last == 10.0, "a new stretch: dt 0");
    float k = hlb_kh(10.0 + 1.0 / 60.0, &last, 60.0f);
    CHECK(k > 0.99f && k < 1.01f, "one 60 fps frame = kh 1 (got %.3f)", k);
    CHECK(hlb_kh(10.5, &last, 60.0f) == 0.0f, "a jump > 0.25 s (a hitch): dt 0, as the body");
    CHECK(hlb_kh(10.4, &last, 60.0f) == 0.0f && last == 10.4, "time going back: dt 0");

    // ---- the floor (LoK: never the last quarter heart behind a menu)
    CHECK(hlb_floor_life(12, 4) == 8, "a blow that fits: life - dmg");
    CHECK(hlb_floor_life(5, 10) == 1, "a killing blow: life 1");
    CHECK(hlb_floor_life(2, 1) == 1, "to exactly 1");
    CHECK(hlb_floor_life(1, 4) == 1, "at life 1: nothing (== life)");
    CHECK(hlb_floor_life(0, 4) == 0, "life 0 (already down): nothing");
    CHECK(hlb_floor_life(6, 0) == 6 && hlb_floor_life(6, -3) == 6, "no damage: nothing");
    for (int life = 1; life <= 80; life++)
        for (int d = 0; d <= 100; d += 3) { int n = hlb_floor_life(life, d); CHECK(n >= 1 && n <= life, "floor %d - %d = %d", life, d, n); }

    // ---- the pay waits only with the key and the body off
    CHECK(hlb_pay_waits(true, true), "key 1 + body off: waits");
    CHECK(!hlb_pay_waits(false, true) && !hlb_pay_waits(true, false) && !hlb_pay_waits(false, false), "else: paid at once, as before");

    // ---- the ring (16; review334n 2)
    HlbPayQ r;
    memset(&r, 0, sizeof r);
    for (int i = 0; i < HLB_PAYQ_N; i++) { HlbPay p = pay(i); CHECK(hlb_payq_push(&r, &p), "place %d", i); }
    HlbPay p17 = pay(99);
    CHECK(HLB_PAYQ_N == 16, "16 places (got %d)", HLB_PAYQ_N);
    CHECK(!hlb_payq_push(&r, &p17) && r.full_drops == 1 && r.n == 16, "the 17th: the NEWEST dropped, counted");
    HlbPay q;
    int order_ok = 1, n = 0;
    while (hlb_payq_pop(&r, &q)) order_ok &= q.i == n && !strcmp(q.kname, pay(n).kname), n++;
    CHECK(order_ok && n == 16 && r.paid == 16, "flushed in kill order, the queued values (place, name) kept (n %d)", n);
    { HlbPay a = pay(1), b = pay(2); hlb_payq_push(&r, &a), hlb_payq_push(&r, &b); }
    CHECK(hlb_payq_drop(&r) == 2 && r.n == 0 && r.dropped == 2 && !hlb_payq_pop(&r, &q), "drop: all gone, counted, nothing to pay");

    // ---- the body top (review334n 1)
    HlbTopIn in = top(0);
    in.gameover = true, in.world = false, in.camp = true;
    CHECK(hlb_top_rule(&in) == HLB_TOP_NONE, "nothing waiting: nothing (whatever the state)");
    in = top(1), in.gameover = true;   CHECK(hlb_top_rule(&in) == HLB_TOP_DROP, "Game Over with nothing out (the boss gone after its kill): DROP");
    in = top(1), in.loading = true;    CHECK(hlb_top_rule(&in) == HLB_TOP_DROP, "a loading flag WITH a world: DROP");
    in = top(1), in.world = false;     CHECK(hlb_top_rule(&in) == HLB_TOP_DROP, "no world: DROP");
    in = top(1), in.loading = true, in.camp = true; CHECK(hlb_top_rule(&in) == HLB_TOP_DROP, "a load with the camp still up: DROP first");
    in = top(1), in.camp = true;       CHECK(hlb_top_rule(&in) == HLB_TOP_WAIT, "the camp still closing: WAIT");
    in = top(3);                       CHECK(hlb_top_rule(&in) == HLB_TOP_FLUSH, "camp closed, world, no load: FLUSH");
    CHECK(!strcmp(hlb_top_why(&(HlbTopIn){.queued = 1, .world = true, .gameover = true}), "Game Over"), "the drop line says why");

    // ---- the B1 round (a 32 s KH2 camp from 30 s, closing 5 updates; the friend kills at 40 s)
    int pu;
    unsigned dr;
    int paid = sim_b1(true, 30, 62, 5, 40, -1, &pu, &dr);
    CHECK(paid == 1 && pu == 62 * 30 + 5 && dr == 0, "key 1: paid ONCE, at the first body tick with the camp closed (paid %d at update %d)", paid, pu);
    paid = sim_b1(true, 30, 62, 0, 20, -1, &pu, &dr);
    CHECK(paid == 1 && pu == 20 * 30, "key 1, a kill before the menu: paid at once, as before");
    paid = sim_b1(false, 30, 62, 5, 40, -1, &pu, &dr);
    CHECK(paid == 1 && pu == 40 * 30, "key 0: paid at once, as before (paid %d at %d)", paid, pu);
    // Game Over after the menu closed but before... the camp was still closing: the screen comes first = dropped
    paid = sim_b1(true, 30, 62, 300, 40, 63, &pu, &dr);
    CHECK(paid == 0 && dr == 1, "key 1: Game Over before the pay (the camp still closing): DROPPED, never paid after the reload (paid %d dropped %u)", paid, dr);
    // flush with the key off afterwards: the rule has no key / net / boss input at all (a friend may leave while it waits)
    memset(&r, 0, sizeof r);
    { HlbPay a = pay(3); hlb_payq_push(&r, &a); }
    in = top(r.n);
    CHECK(hlb_top_rule(&in) == HLB_TOP_FLUSH && hlb_payq_pop(&r, &q) && q.i == 3, "flush after the key / net went off: still paid (queue not empty is the only gate)");

    printf("== netbossbrain_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
