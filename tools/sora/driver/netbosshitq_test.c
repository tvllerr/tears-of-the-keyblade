// Host test of sora_totk_netbosshitq_core.h (s334 tbosshitq): when the owner's waiting friend hits land on the net step.
// Part 1 = the rule's truth table; part 2 = the s334 tnopause3 f3s4 shape (B owns the boss, its KH2 camp is up 32 s with
// netnopause, A hits ~1 a second): a model of the owner's queue (NB_HITQ 8, sora_totk_netboss.h nb_take drops the 9th) with
// key 0 has to lose hits as the lab did, key 1 none. No game, no socket.
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "sora_totk_netbosshitq_core.h"

static int g_pass, g_fail;
#define CHECK(c, ...) do { if (c) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

#define HITQ 8   // = sora_totk_netboss.h NB_HITQ

static TnbqIn base(void) {
    TnbqIn in = {.key = true, .on = true, .net_on = true, .paused = false, .body_off = true, .owner = true, .used = true, .nhq = 3};
    return in;
}

// one owner over `secs` s at 30 updates/s; its body is off (world behind our menu) from menu_a to menu_b s; a friend's hit comes
// every `every` updates. Returns the hits dropped (queue full); *left = still waiting at the end, *applied = landed.
static int sim(bool key, int secs, int menu_a, int menu_b, int every, int *applied, int *left) {
    int nhq = 0, drop = 0, ok = 0;
    for (int u = 0; u < secs * 30; u++) {
        bool body_off = u >= menu_a * 30 && u < menu_b * 30;
        // the update: the body (heartless_late -> nb_tick_hook -> nb_apply_hits) only when it runs
        if (!body_off) ok += nhq, nhq = 0;
        // the net step after it (tnet_frame -> nb_frame): packets in (nb_drain -> nb_take), then nbq_frame
        if (u % every == 0) { if (nhq >= HITQ) drop++; else nhq++; }
        TnbqIn in = {.key = key, .on = true, .net_on = true, .paused = false, .body_off = body_off, .owner = true, .used = true, .nhq = nhq};
        if (tnbq_drain_now(&in)) ok += nhq, nhq = 0;
    }
    *applied = ok, *left = nhq;
    return drop;
}

int main(void) {
    // 1. the rule
    TnbqIn in = base();
    CHECK(tnbq_drain_now(&in), "all set: drain");
    in = base(), in.key = false;     CHECK(!tnbq_drain_now(&in), "key 0: never");
    in = base(), in.on = false;      CHECK(!tnbq_drain_now(&in), "netboss + nethl off: never");
    in = base(), in.net_on = false;  CHECK(!tnbq_drain_now(&in), "net off: never");
    in = base(), in.paused = true;   CHECK(!tnbq_drain_now(&in), "TotK paused (the world stops, LoK's enemies too): never");
    in = base(), in.body_off = false; CHECK(!tnbq_drain_now(&in), "the body ran: its own tick applies them");
    in = base(), in.owner = false;   CHECK(!tnbq_drain_now(&in), "a puppet: never (its hits go to the owner)");
    in = base(), in.used = false;    CHECK(!tnbq_drain_now(&in), "no live object: never");
    in = base(), in.nhq = 0;         CHECK(!tnbq_drain_now(&in), "nothing waiting: nothing to do");
    in = base(), in.loading = true;  CHECK(!tnbq_drain_now(&in), "a load (s334 tbossbrain, review334m B3): never: the load removes the Heartless");
    CHECK(TNB_MENUHITS_DEFAULT == 1, "compiled default ON since the s336 after-merge lab (r1 PASS) (got %d)", TNB_MENUHITS_DEFAULT);
    // every combination: true only for the one row
    int trues = 0;
    for (int m = 0; m < 256; m++) {
        TnbqIn t = {.key = m & 1, .on = m & 2, .net_on = m & 4, .paused = !(m & 8), .body_off = m & 16, .owner = m & 32, .used = m & 64, .nhq = (m & 128) ? 2 : 0};
        trues += tnbq_drain_now(&t);
    }
    CHECK(trues == 1, "exactly one of 256 combinations drains (got %d)", trues);

    // 2. the f3s4 shape: 110 s, camp 30..62 s, a hit a second (30 updates)
    int ap0, lf0, ap1, lf1;
    int d0 = sim(false, 110, 30, 62, 30, &ap0, &lf0);
    int d1 = sim(true, 110, 30, 62, 30, &ap1, &lf1);
    printf("key 0: dropped %d, applied %d, left %d | key 1: dropped %d, applied %d, left %d\n", d0, ap0, lf0, d1, ap1, lf1);
    CHECK(d0 >= 20, "key 0 reproduces the lab's loss (a 32 s menu, 8 slots): dropped %d", d0);
    CHECK(d1 == 0, "key 1: no hit lost behind the menu (dropped %d)", d1);
    CHECK(ap1 + lf1 == 110 && lf1 <= 1, "key 1: every hit landed (applied %d + left %d of 110)", ap1, lf1);
    CHECK(ap0 + lf0 + d0 == 110, "key 0 model adds up (%d + %d + %d)", ap0, lf0, d0);
    // no menu: both keys the same
    int a, l, b2, l2;
    CHECK(sim(false, 60, 0, 0, 5, &a, &l) == 0 && sim(true, 60, 0, 0, 5, &b2, &l2) == 0 && a == b2 && l == l2, "no menu: key 0 = key 1");
    // a short menu (< 8 hits): key 0 loses nothing either
    CHECK(sim(false, 30, 10, 15, 30, &a, &l) == 0, "a 5 s menu: 5 hits fit the queue with key 0");

    printf("== netbosshitq_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
