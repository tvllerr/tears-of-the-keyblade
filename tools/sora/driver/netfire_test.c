// Host test of tools/sora/driver/sora_totk_netfire_core.h + sora_totk_netfarkill_core.h (s332 tfirefar: co-op fire sync + far
// kills, the pure parts) with LoK's own farkill core (sw-a41 runtime/linkpos_farkill.h) fed Tears' signals. No game, no net.
// Build + run: sh tools/sora/driver/netfire_test.sh
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "linkpos_farkill.h"
#include "sora_totk_netfarkill_core.h"
#include "sora_totk_netfire_core.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// (s333 tfirefar3, review 333A S3 + N1) one enemy whose kill hits NEVER land (the worst case: each is dropped after 30 updates),
// at ups player updates a second, for secs seconds. Per update, in tnet_frame's order: te_tick (killsync's re-send, held by
// tfk_hold when hold is on), then tfk_tick (the force: tfk_wait + FK_TRIES; LoK's own frame waits are shorter, left out).
// Killsync applies a listed kill every 3 s (KS_REAPPLY_MS) after its last apply, starting 3 s after the kill. Out: the updates
// at which a kill hit went to the exe's queue (h[], *nh) and how many of them were forces (*nf).
static void ks_sim(int ups, int secs, bool hold, bool killsync, uint32_t *h, int *nh, int *nf) {
    TfkCands c;
    memset(&c, 0, sizeof c);
    const uint64_t A = 0x7000;
    const uint32_t ID = 3, HID = 0x99;
    int tries = 0, n = 0, f = 0;
    bool pend = false;
    uint32_t next_apply = (uint32_t)(3 * ups);
    for (uint32_t u = 0; u <= (uint32_t)(secs * ups); u++) {
        uint64_t frame = 1000 + (uint64_t)u * 60u / (uint64_t)ups;
        if (u == 0) { tfk_cand_note(&c, A, ID, HID, 4, 0, frame, u), h[n++] = u; continue; }   // (the friend's kill ride)
        tfk_cand_expire(&c, frame, u);
        if (killsync && u >= next_apply) pend = true, next_apply = u + (uint32_t)(3 * ups);
        if (pend && (!hold || tfk_hold(&c, A, ID, HID, u) < 0)) {   // (te_tick: the re-send rides, the ride hook re-notes it)
            pend = false, h[n++] = u;
            tfk_cand_note(&c, A, ID, HID, 4, 0, frame, u);
        }
        const TfkCand *k = tfk_cand_find(&c, A, HID);   // (tfk_tick)
        if (k && tries < FK_TRIES && !tfk_wait(k->hit_upd, u)) {
            tries++, f++, h[n++] = u;
            c.c[k - c.c].hit_upd = u;   // (tfk_force)
        }
    }
    *nh = n, *nf = f;
}
// the least gap between two kill hits in h[] (a gap <= 30 = the exe could hold both at once)
static uint32_t ks_min_gap(const uint32_t *h, int n) {
    uint32_t m = 0xffffffffu;
    for (int i = 1; i < n; i++) if (h[i] - h[i - 1] < m) m = h[i] - h[i - 1];
    return m;
}

int main(void) {
    // ---- (s334 tcoopflip3) the start-time keys' compiled defaults; "0" = the driver before
    CHECK(TNF_DEFAULT == 1, "TOTK_SORA_NET_FIRE default 1 (s334 flip)");
    CHECK(tnf_on_from(NULL) == 1 && tnf_on_from("") == 1, "fire: unset / empty = on (the default)");
    CHECK(tnf_on_from("0") == 0 && tnf_on_from("1") == 1, "fire: 0 = off (the driver before), 1 = on");
    CHECK(TFK_DEFAULT == 1, "TOTK_SORA_NET_FARKILL default 1 (s334 flip after lab fk1)");
    CHECK(tfk_on_from(NULL) == TFK_DEFAULT && tfk_on_from("") == TFK_DEFAULT, "farkill: unset / empty = the default");
    CHECK(tfk_on_from("0") == 0 && tfk_on_from("1") == 1, "farkill: 0 = off (the driver before), 1 = on");

    // ---- fire: LoK fire_world_remote's clamps + answers, the kinds a friend's wave touches
    CHECK(tnf_clamp(0.01f) == 0.05f && tnf_clamp(20.0f) == 10.0f && tnf_clamp(2.0f) == 2.0f, "clamp to [0.05, 10]");
    CHECK(tnf_clamp(NAN) == 0.05f && tnf_clamp(-3.0f) == 0.05f, "NaN / negative = the low end");
    CHECK(tnf_gate(true, true, false, true) == 0, "in the world + table = go");
    CHECK(tnf_gate(false, true, false, true) == -1, "TOTK_SORA_BRK=0 here = LoK fireworld 0 = -1");
    CHECK(tnf_gate(true, false, false, true) == -1, "not driven (menu / paused / title) = -1");
    CHECK(tnf_gate(true, true, true, true) == -1, "loading = -1");
    CHECK(tnf_gate(true, true, false, false) == -2, "no world-object table = -2 (no fire functions)");
    CHECK(tnf_gate(true, false, false, false) == -1, "no world wins over no table (LoK's order)");
    CHECK(tnf_kind_ok('b') && !tnf_kind_ok('x') && !tnf_kind_ok('t') && !tnf_kind_ok('k') && !tnf_kind_ok('s'), "breakables only");

    // ---- farkill candidates
    TfkCands c;
    memset(&c, 0, sizeof c);
    CHECK(!tfk_cand_note(&c, 0, 1, 5, 1, 0, 100, 1) && !tfk_cand_note(&c, 0x10, 1, 0, 1, 0, 100, 1) && c.n == 0, "actor 0 / hid 0 = none (spawned: local only)");
    CHECK(tfk_cand_note(&c, 0x10, 7, 0xabc, 4, 1, 100, 50) && c.n == 1, "a kill ride = a candidate");
    c.c[0].stamp_ok = true, c.c[0].stamp = 9;
    CHECK(tfk_cand_note(&c, 0x10, 7, 0xabc, 2, 0, 150, 75) && c.n == 1 && c.c[0].ride == 150 && c.c[0].intensity == 2 && c.c[0].hit_upd == 75,
          "the same enemy again (a killsync re-send) = refreshed, its hit_upd too");
    CHECK(c.c[0].stamp_ok && c.c[0].stamp == 9, "a refresh keeps the reads");
    CHECK(tfk_cand_find(&c, 0x10, 0xabc) && !tfk_cand_find(&c, 0x10, 0xabd), "find by actor + hid");
    CHECK(tfk_cand_expire(&c, 150 + TFK_CAND_TTL, 1000) == 0 && c.n == 1, "kept TFK_CAND_TTL frames");
    CHECK(tfk_cand_expire(&c, 151 + TFK_CAND_TTL, 75 + TFK_WAIT_UPD) == 0 && c.n == 1, "past the TTL but its last kill hit may still land: kept");
    CHECK(tfk_cand_expire(&c, 151 + TFK_CAND_TTL, 75 + TFK_WAIT_UPD + 1) == 1 && c.n == 0, "then it goes");
    for (int i = 0; i < TFK_CAND_MAX; i++) tfk_cand_note(&c, 0x100 + (uint64_t)i, 1, 1 + (uint32_t)i, 1, 0, 1000 + (uint64_t)i, 1);
    CHECK(c.n == TFK_CAND_MAX && c.full == 0, "full table");
    CHECK(tfk_cand_note(&c, 0x999, 1, 77, 1, 0, 2000, 1) && c.n == TFK_CAND_MAX && c.full == 1, "full: the oldest goes");
    CHECK(!tfk_cand_find(&c, 0x100, 1) && tfk_cand_find(&c, 0x999, 77) && tfk_cand_find(&c, 0x101, 2), "the oldest (0x100) was the one dropped");

    // ---- farkill signals
    CHECK(tfk_state_ok(4) && tfk_state_ok(5), "calc + asleep (woken by the force) count as awake");
    CHECK(!tfk_state_ok(3) && !tfk_state_ok(6) && !tfk_state_ok(7) && !tfk_state_ok(11) && !tfk_state_ok(0), "made / paused / going away do not");
    CHECK(!tfk_calc_ran(0, 5, false), "first read: no note");
    CHECK(tfk_calc_ran(5, 6, true) && !tfk_calc_ran(6, 6, true), "a moved stamp = it calcs");
    CHECK(!tfk_ask_live(0, 10) && tfk_ask_live(10, 10 + TFK_ASK_FRESH) && !tfk_ask_live(10, 11 + TFK_ASK_FRESH), "an ask holds TFK_ASK_FRESH frames");
    CHECK(!tfk_ask_live(50, 10), "an ask from the future (a load reset the clock) = not live");
    CHECK(tfk_wait(100, 100 + TFK_WAIT_UPD) && !tfk_wait(100, 100 + TFK_WAIT_UPD + 1), "TFK_WAIT_UPD updates after the last kill hit");
    CHECK(TFK_WAIT_UPD > TFK_HIT_KEEP_UPD && TFK_HIT_KEEP_UPD == 30, "longer than the exe's KEEP_UPDATES 30 (sora_hit_win.c)");
    CHECK(tfk_wait(0xfffffff0u, 0x10u) && !tfk_wait(0xfffffff0u, 0x11u), "the update counter's wrap");
    // (s333 S2) the low-fps step pattern: world frames (60 a second) against player updates at 60 / 30 / 20 / 15 / 10 fps.
    // The exe still holds a hit queued at update U through update U + 30; a force at any of those updates = a 2nd kill hit
    // queued while the 1st may land. The old 70-frame rule did that below ~26 fps; the update rule never does.
    static const int fps[] = {60, 30, 20, 15, 10};
    for (int k = 0; k < 5; k++) {
        int fpu = 60 / fps[k];   // world frames per player update
        uint64_t f0 = 5000;
        uint32_t u0 = 900;
        int first_new = -1, first_old = -1;
        for (int n = 0; n <= 80; n++) {   // n = updates since the kill hit went in
            uint64_t f = f0 + (uint64_t)n * (uint64_t)fpu;
            if (first_new < 0 && !tfk_wait(u0, u0 + (uint32_t)n)) first_new = n;
            if (first_old < 0 && f - f0 >= 70) first_old = n;   // (s332's rule: 70 world frames)
        }
        CHECK(first_new == TFK_WAIT_UPD + 1, "%d fps: the first force comes %d updates after the hit (want %d)", fps[k], first_new, TFK_WAIT_UPD + 1);
        CHECK(first_new > TFK_HIT_KEEP_UPD, "%d fps: never while the exe may still deliver the first hit", fps[k]);
        if (fps[k] <= 20) CHECK(first_old <= TFK_HIT_KEEP_UPD, "%d fps: the old frame rule forced at update %d (the S2 bug the test guards)", fps[k], first_old);
    }

    // ---- LoK's rule with Tears' signals (the glue's order: notes, then Tears' wait, then fk_decide / fk_decide2)
    FkTab t;
    memset(&t, 0, sizeof t);
    uint64_t a[1] = {0x5000};
    uint32_t h[1] = {0x42};
    CHECK(fk_sync(&t, a, h, 1, 1000) == 1 && t.n == 1, "a candidate starts a watch");
    FkWatch *w = &t.w[0];
    fk_note_ai(&t, 0x5000, 1100);   // (its stamp moved this update)
    CHECK(fk_decide(w, 1100, 1, 1, 30) == FK_GO, "LoK alone would force at 100 frames");
    CHECK(tfk_wait(700, 700 + 20), "Tears waits 20 updates after the ride (the first hit may still land)");
    CHECK(fk_decide(w, 1100, 1, 1, 0) == FK_DEAD, "life 0 = the ride landed");
    CHECK(fk_decide(w, 1100, 1, tfk_state_ok(7), 30) == FK_NOT_AWAKE, "going away = never called into");
    CHECK(fk_decide(w, 1200, 1, 1, 30) == FK_AI_OFF, "its stamp did not move lately = it does not calc here");
    CHECK(fk_decide2(w, 1200, 1, 1, 30, 1, 35.0f) == FK_GO_FAR, "farkillpup: not calced, 35 m, no damage = the puppet force");
    CHECK(fk_decide2(w, 1200, 1, 1, 30, 1, 10.0f) == FK_AI_OFF, "nearer than FK_FAR_MIN_M: never");
    fk_note_dmg(&t, 0x5000, 0, 1190);   // (its life dropped: some damage call came; never a2 == 2)
    CHECK(fk_decide2(w, 1200, 1, 1, 30, 1, 35.0f) == FK_AI_OFF, "a damage call came lately: its calc runs, no puppet force");
    CHECK(!w->dmg2, "Tears never notes a2 == 2 (no FK_HAS_CALL)");
    fk_note_ai(&t, 0x5000, 1300);
    fk_tried(w, 1300);   // (the force: hit_upd = this update's, 800)
    CHECK(tfk_wait(800, 800 + TFK_WAIT_UPD), "Tears' retry wait = the force's own hit, in updates");
    fk_note_ai(&t, 0x5000, 1370);
    CHECK(!tfk_wait(800, 800 + TFK_WAIT_UPD + 1) && fk_decide(w, 1370, 1, 1, 30) == FK_GO, "try 2 once that hit landed or dropped");
    w->tries = FK_TRIES;
    CHECK(fk_decide(w, 1370, 1, 1, 30) == FK_GAVE_UP, "out of tries");
    w->said |= TFK_SAID_FORCED;
    CHECK(!(w->said & (1u << FK_GAVE_UP)) && (TFK_SAID_FORCED >> FK_N) != 0, "the forced bit is above LoK's reason bits");
    CHECK(fk_sync(&t, a, h, 0, 1370 + FK_GRACE + 1) == 0 && t.n == 0, "candidate gone past the grace = the watch ends");

    // ---- (s333 tfirefar3, review 333A S3) the hold: a re-sent kill waits while the last kill hit may still land
    {
        TfkCands c;
        memset(&c, 0, sizeof c);
        tfk_cand_note(&c, 0x10, 7, 0xabc, 4, 0, 100, 500);
        CHECK(tfk_hold(&c, 0x10, 7, 0xabc, 500 + TFK_WAIT_UPD) == 0 && tfk_hold(&c, 0x10, 7, 0xabc, 500 + TFK_WAIT_UPD + 1) < 0,
              "hold while the last kill hit is <= 32 updates old");
        CHECK(tfk_hold(&c, 0x11, 7, 0xabc, 501) < 0 && tfk_hold(&c, 0x10, 8, 0xabc, 501) < 0 && tfk_hold(&c, 0x10, 7, 0xabd, 501) < 0,
              "another actor / pool id / hid = not a candidate: rides as before");
        c.c[0].hit_upd = 0xfffffff0u;
        CHECK(tfk_hold(&c, 0x10, 7, 0xabc, 0x10) == 0 && tfk_hold(&c, 0x10, 7, 0xabc, 0x11) < 0, "across the counter wrap");
    }
    {
        uint32_t h[64];
        int nh, nf;
        ks_sim(30, 6, false, true, h, &nh, &nf);   // (review 333A S3's sequence, the hold off = s333 tfirefar2)
        CHECK(nh >= 4 && h[1] == 33 && h[2] == 66 && h[3] == 90, "no hold, 30 ups: ride 0, forces 33 + 66, re-send 90 (%u %u %u)", h[1], h[2], h[3]);
        CHECK(ks_min_gap(h, nh) <= TFK_HIT_KEEP_UPD, "no hold: the re-send lands on force 2's live hit (gap %u): the S3 bug", ks_min_gap(h, nh));
        ks_sim(30, 6, true, true, h, &nh, &nf);
        CHECK(nh >= 4 && h[1] == 33 && h[2] == 66 && h[3] == 99, "hold, 30 ups: the re-send waits from 90 to 99 (force 2 + 33): %u", h[3]);
        static const int ups[] = {60, 30, 20, 15, 12, 11, 10, 6, 3};
        for (int i = 0; i < 9; i++) {
            ks_sim(ups[i], 20, true, true, h, &nh, &nf);
            CHECK(ks_min_gap(h, nh) > TFK_HIT_KEEP_UPD, "hold, %d ups: never two kill hits the exe could hold at once (least gap %u)", ups[i], ks_min_gap(h, nh));
            CHECK(nh >= 2, "%d ups: kill hits keep going in (%d)", ups[i], nh);
            if (ups[i] <= 11) CHECK(nf == 0, "%d ups (3 s <= 33 updates): the re-sends take every slot, no force (%d): the same wake + hit", ups[i], nf);
            else CHECK(nf >= 1, "%d ups: the force runs between re-sends (%d)", ups[i], nf);
        }
        // N1 without killsync: the candidate lives TFK_CAND_TTL 300 frames = 5 s; the first force needs 33 updates
        ks_sim(7, 10, true, false, h, &nh, &nf);
        CHECK(nf == 1 && h[1] == 33 && nh == 2, "killsync off, 7 ups: the force comes at 33 (5 s = 35 updates); the TTL then ends further tries");
        ks_sim(6, 10, true, false, h, &nh, &nf);
        CHECK(nf == 0 && nh == 1, "killsync off, 6 ups: the candidate ends (30 updates) before 33: no force, the ride stands alone");
    }

    printf("%s: %d checks, %d failed\n", g_fail ? "FAIL" : "PASS", g_n, g_fail);
    return g_fail ? 1 : 0;
}
