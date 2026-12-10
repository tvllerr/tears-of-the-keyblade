// Host test of tools/sora/driver/sora_totk_netnoauto.h (s334 tnoauto: LoK's roomnoauto for Tears) with LoK's pure core
// (sw-a41 runtime/sora_net_noauto.h without its glue) against a FAKE exe: the scene manager chain to the AutoPlacementMgr
// (component 15, its vtable), its flags byte, the room (key, log, net, peers) and the enemy list. No game.
// Build + run: sh tools/sora/driver/netnoauto_test.sh [out dir]
#include <stdio.h>
#include <string.h>

static char g_last_log[600];
static int g_logs;
#define LOG(...) (snprintf(g_last_log, sizeof g_last_log, __VA_ARGS__), g_logs++, printf("   log: %s\n", g_last_log))
#define TNA_HOST 1
#include "sora_totk_netnoauto.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ---- the fake exe: scene mgr -> scene -> components; the mgr at index `idx` (or none), its flags byte
#define F_MGR 0x2000000ull
#define F_SC 0x2100000ull
#define F_COMPS 0x2200000ull
#define F_APM 0x3000000ull
#define F_OTHER 0x3100000ull
static struct {
    bool scene, busy, readable;
    int n, idx;
    uint64_t vt;
    uint8_t flags;
    uint64_t work, apm;
    bool wq_ok;
    int wqs;
    int8_t step;
    int reads, ors, ands;
    bool key, log, net;
    int peers;
    int list_n, list_base;
} F;
static int f_rd(uint64_t a, void *out, uint32_t n) {
    F.reads++;
    uint64_t v = 0;
    if (a == TNA_SCENE_MGR && n == 8) v = F.scene ? F_MGR : 0;
    else if (a == F_MGR + 0x468 && n == 4) v = F.busy ? 0x20 : 0;
    else if (a == F_MGR + 0x1e8 && n == 8) v = F_SC;
    else if (a == F_SC + 0x50 && n == 4) v = (uint32_t)F.n;
    else if (a == F_SC + 0x58 && n == 8) v = F_COMPS;
    else if (a >= F_COMPS && a < F_COMPS + 8ull * 256 && n == 8) v = (int)((a - F_COMPS) / 8) == F.idx ? F.apm : F_OTHER;
    else if (a == F.apm && n == 8) v = F.vt;
    else if (a == F_OTHER && n == 8) v = 0x7001234560ull;
    else if (a == F.apm + TNA_FLAGS && n == 1) {
        if (!F.readable) return 0;
        v = F.flags;
    } else if (a == F.apm + 0x38 && n == 8) v = F.work;   // (the mgr's current placement work)
    else if (a == 0x4000000ull + 0xb && n == 1) v = (uint8_t)F.step;   // (its step byte)
    else return 0;
    memcpy(out, &v, n);
    return 1;
}
static int f_or(uint64_t a, uint8_t m) {
    if (a != F.apm + TNA_FLAGS || !F.readable) return 0;
    F.ors++, F.flags |= m;
    return 1;
}
static int f_and(uint64_t a, uint8_t m) {
    if (a != F.apm + TNA_FLAGS || !F.readable) return 0;
    F.ands++, F.flags &= m;
    return 1;
}
static int f_enemies(uint64_t *actor, uint32_t *id, int max) {
    int n = F.list_n < max ? F.list_n : max;
    for (int i = 0; i < n; i++) actor[i] = 0x5000000ull + 0x1000ull * (uint64_t)(i + F.list_base), id[i] = 7;
    return n;
}
static int f_wq(uint64_t a) { F.wqs++; return a == F.apm + TNA_FLAGS && F.wq_ok; }
static bool f_key(void) { return F.key; }
static bool f_log(void) { return F.log; }
static bool f_net(void) { return F.net; }
static int f_peers(void) { return F.peers; }

static void reset(int on) {
    memset(&TNA, 0, sizeof TNA);
    TNA.on = on;
    TNA.io.rd = f_rd, TNA.io.flag_or = f_or, TNA.io.flag_and = f_and, TNA.io.enemies = f_enemies;
    TNA.io.wq = f_wq, TNA.io.key = f_key, TNA.io.log = f_log, TNA.io.net_on = f_net, TNA.io.peers = f_peers;
    memset(&F, 0, sizeof F);
    F.apm = F_APM, F.wq_ok = true, F.scene = true, F.readable = true, F.n = 55, F.idx = TNA_COMP, F.vt = TNA_VT_APM, F.key = true, F.log = true, F.net = true;
}
static const float LINK[3] = {0, 0, 0};
static uint64_t g_now = 1000;
static void frame(bool driven) { tna_frame(driven, driven ? LINK : NULL, g_now), g_now += 33; }
#define LOGGED(s) (strstr(g_last_log, s) != NULL)

int main(void) {
    printf("netnoauto_test (s334 tnoauto)\n");
    // 1. the switch off (TOTK_SORA_NET_NOAUTO 0, the default): nothing read, written or logged, whatever the room
    reset(0);
    F.peers = 1;
    g_logs = 0;
    for (int i = 0; i < 20; i++) frame(true);
    tna_unload();
    CHECK(F.reads == 0 && F.ors == 0 && F.ands == 0 && g_logs == 0, "key 0: reads %d ors %d ands %d logs %d", F.reads, F.ors, F.ands, g_logs);
    CHECK(TNA_DEFAULT == 0, "compiled default must be 0 until the lab PASS");

    // 2. on, but no friend / net off / roomnoauto 0: no read, no write (LoK: key + session first)
    reset(1);
    F.peers = 0, F.log = false;   // (noautolog's count line reads in every state, as LoK's: off here)
    for (int i = 0; i < 5; i++) frame(true);
    CHECK(F.reads == 0 && F.ors == 0, "no peer: reads %d ors %d", F.reads, F.ors);
    F.peers = 1, F.net = false;
    for (int i = 0; i < 5; i++) frame(true);
    CHECK(F.reads == 0 && F.ors == 0, "net off: reads %d ors %d", F.reads, F.ors);
    F.net = true, F.key = false;
    for (int i = 0; i < 5; i++) frame(true);
    CHECK(F.reads == 0 && F.ors == 0, "roomnoauto 0: reads %d ors %d", F.reads, F.ors);

    // 3. a friend joins: the first driven update finds the mgr, sets bit 3 (ours), logs the start
    F.key = true, F.log = true;
    g_logs = 0;
    frame(true);
    CHECK(F.flags == 0x08 && F.ors == 1 && TNA.ours, "hold: flags %02x ors %d ours %d", F.flags, F.ors, TNA.ours);
    CHECK(TNA.s.last == NA_HOLD && TNA.st.starts == 1, "state %d starts %u", TNA.s.last, TNA.st.starts);
    // held: no more writes while the bit stays set
    for (int i = 0; i < 10; i++) frame(true);
    CHECK(F.ors == 1 && TNA.st.held == 11, "held: ors %d held %u", F.ors, TNA.st.held);
    // not driven (a load / Sora off): no store, idle
    F.flags = 0;   // (cleared meanwhile: the game's Enable node)
    for (int i = 0; i < 4; i++) frame(false);
    CHECK(F.ors == 1 && TNA.st.idle == 4 && F.flags == 0, "idle: ors %d idle %u", F.ors, TNA.st.idle);
    // the next driven update sets it again (LoK stores every frame)
    frame(true);
    CHECK(F.flags == 0x08 && F.ors == 2 && TNA.st.retaken == 1, "retaken: flags %02x ors %d retaken %u", F.flags, F.ors, TNA.st.retaken);
    // 4. the friend leaves: stop + bit 3 cleared (ours), bit 0 and others untouched
    F.flags |= 0x01;
    F.peers = 0;
    frame(true);
    CHECK(F.flags == 0x01 && F.ands == 1 && !TNA.ours && TNA.st.stops == 1 && TNA.st.cleared == 1, "stop: flags %02x ands %d ours %d",
          F.flags, F.ands, TNA.ours);
    int r = F.reads;
    for (int i = 0; i < 5; i++) frame(true);
    CHECK(F.reads == r && F.flags == 0x01, "after the stop: no reads (%d), flags %02x", F.reads - r, F.flags);

    // 5. the game's own bit 3 (a quest) before the hold: left alone during it and after it
    reset(1);
    F.flags = 0x08, F.peers = 1;
    for (int i = 0; i < 5; i++) frame(true);
    CHECK(F.ors == 0 && !TNA.ours && TNA.st.game_bit == 5, "game's bit: ors %d ours %d game %u", F.ors, TNA.ours, TNA.st.game_bit);
    F.peers = 0;
    frame(true);
    CHECK(F.flags == 0x08 && F.ands == 0, "game's bit kept after the stop: flags %02x ands %d", F.flags, F.ands);
    // ... the game clears its own during a hold: ours from then on, cleared at the stop
    F.peers = 1;
    frame(true);
    F.flags = 0;
    frame(true);
    CHECK(F.flags == 0x08 && TNA.ours && F.ors == 1, "taken over: flags %02x ours %d", F.flags, TNA.ours);
    F.peers = 0;
    frame(true);
    CHECK(F.flags == 0 && F.ands == 1, "taken-over bit cleared: flags %02x", F.flags);

    // 6. the mgr found at another index (the class decides), and none (busy / no scene / wrong vtable) = no write
    reset(1);
    F.peers = 1, F.idx = 7;
    frame(true);
    CHECK(TNA.comp == 7 && F.flags == 0x08, "index 7: comp %d flags %02x", TNA.comp, F.flags);
    reset(1);
    F.peers = 1, F.vt = 0x7001111110ull;
    frame(true);
    CHECK(F.ors == 0 && TNA.s.last == NA_MGR && TNA.st.miss == 1, "wrong vtable: ors %d state %d", F.ors, TNA.s.last);
    reset(1);
    F.peers = 1, F.busy = true;
    frame(true);
    CHECK(F.ors == 0 && TNA.s.last == NA_MGR, "busy: ors %d", F.ors);
    F.busy = false;
    frame(true);
    CHECK(F.flags == 0x08 && TNA.s.last == NA_HOLD, "back: flags %02x state %d", F.flags, TNA.s.last);

    // 7. a stop while the mgr cannot be read (a load at the friend's leave): owed, cleared at the next update that finds it
    F.peers = 0, F.readable = false;
    frame(true);
    CHECK(TNA.owed && TNA.ours && F.flags == 0x08, "owed: owed %d ours %d", TNA.owed, TNA.ours);
    frame(false);
    CHECK(TNA.owed && F.ands == 0, "owed, not driven: no write");
    F.readable = true;
    frame(true);
    CHECK(!TNA.owed && !TNA.ours && F.flags == 0 && F.ands == 1, "owed paid: flags %02x", F.flags);
    // owed, then the hold comes back before it was paid: ours kept, nothing cleared
    F.peers = 1;
    frame(true);
    F.peers = 0, F.readable = false;
    frame(true);
    F.readable = true, F.peers = 1;
    frame(true);
    CHECK(!TNA.owed && TNA.ours && F.flags == 0x08, "hold back while owed: owed %d ours %d flags %02x", TNA.owed, TNA.ours, F.flags);

    // 8. roomnoauto 0 during the hold = a stop (LoK "key off"), bit cleared
    F.key = false;
    frame(true);
    CHECK(F.flags == 0 && !TNA.ours && TNA.s.last == NA_KEY, "key off: flags %02x", F.flags);

    // 9. the unload clears ours (and only ours)
    reset(1);
    F.peers = 1;
    frame(true);
    tna_unload();
    CHECK(F.flags == 0 && !TNA.ours, "unload: flags %02x", F.flags);
    reset(1);
    F.peers = 1, F.flags = 0x08;
    frame(true);
    tna_unload();
    CHECK(F.flags == 0x08 && F.ands == 0, "unload, the game's bit: flags %02x ands %d", F.flags, F.ands);

    // 10. noautolog's count line every 10 s of driven frames: enemies loaded, new since the last line, the mgr's work; log 0 = no line
    reset(1);
    F.peers = 1, F.list_n = 3, F.work = 0;
    g_now = 50000;
    frame(true);
    CHECK(strstr(g_last_log, "Tears count: 3 enemies loaded, 0 new since the last line; the mgr's placement work step -99 still; HOLDING") != NULL, "count 1: %s", g_last_log);
    F.list_n = 5, F.work = 0x4000000ull, F.step = 1;
    g_now += NA_COUNT_MS;
    frame(true);
    CHECK(strstr(g_last_log, "Tears count: 5 enemies loaded, 2 new since the last line; the mgr's placement work step 1 moved") != NULL, "count 2: %s", g_last_log);
    F.list_base = 5, F.list_n = 2;
    g_now += NA_COUNT_MS;
    frame(true);
    CHECK(strstr(g_last_log, "2 enemies loaded, 2 new since the last line; the mgr's placement work step 1 still") != NULL, "count 3: %s", g_last_log);
    F.step = 5;
    g_now += NA_COUNT_MS;
    frame(true);
    CHECK(strstr(g_last_log, "0 new since the last line; the mgr's placement work step 5 moved") != NULL, "count 4: %s", g_last_log);
    reset(1);
    F.peers = 1, F.log = false;
    g_logs = 0;
    for (int i = 0; i < 400; i++) frame(true);
    CHECK(g_logs == 0, "log 0: %d lines", g_logs);

    // 11. the paused tick (not driven) never reads the mgr: only a stop's clear does
    reset(1);
    F.peers = 1;
    frame(true);
    r = F.reads;
    for (int i = 0; i < 10; i++) frame(false);
    CHECK(F.reads == r, "paused: %d reads", F.reads - r);
    F.peers = 0;
    frame(false);
    CHECK(F.flags == 0x08 && TNA.ours && TNA.owed && F.ands == 0, "a leave in the pause: owed, no write: flags %02x ours %d owed %d", F.flags, TNA.ours, TNA.owed);
    frame(false);
    CHECK(F.flags == 0x08 && F.ands == 0, "still owed after another paused tick");
    frame(true);
    CHECK(F.flags == 0 && !TNA.ours && !TNA.owed && F.ands == 1, "owed, paid at the next update: flags %02x", F.flags);

    // 12. N3: a new mgr address: the bit on the old object was ours, the new one carries the game's own bit 3: not ours, never cleared
    reset(1);
    F.peers = 1;
    frame(true);
    CHECK(TNA.ours && TNA.ours_at == F_APM, "n3: ours on the first mgr");
    F.apm = F_APM + 0x1000, F.flags = 0x08;   // (a load built a new mgr; the game set its own bit on it)
    frame(true);
    CHECK(!TNA.ours && F.flags == 0x08 && TNA.s.last == NA_HOLD, "n3: new mgr, the game's bit: ours %d flags %02x", TNA.ours, F.flags);
    F.peers = 0;
    frame(true);
    CHECK(F.flags == 0x08 && F.ands == 0, "n3: the stop leaves the game's bit: flags %02x ands %d", F.flags, F.ands);
    // n3 in the release: a stop whose mgr differs from the one we set (the hold stopped before a driven update saw the new one)
    reset(1);
    F.peers = 1;
    frame(true);
    F.apm = F_APM + 0x1000, F.flags = 0x08;
    F.peers = 0;
    frame(true);
    CHECK(F.flags == 0x08 && F.ands == 0 && !TNA.ours && !TNA.owed, "n3 release: flags %02x ands %d ours %d", F.flags, F.ands, TNA.ours);

    // 13. N4: the page check runs once per new mgr address before the first store; a failed check = no store
    reset(1);
    F.peers = 1, F.wq_ok = false;
    for (int i = 0; i < 5; i++) frame(true);
    CHECK(F.ors == 0 && F.flags == 0 && !TNA.ours && F.wqs == 1, "n4: not writable: ors %d wq calls %d", F.ors, F.wqs);
    reset(1);
    F.peers = 1;
    for (int i = 0; i < 5; i++) frame(true);
    CHECK(F.flags == 0x08 && F.wqs == 1, "n4: writable: one query for 5 stores: %d", F.wqs);
    F.apm = F_APM + 0x1000, F.flags = 0;
    for (int i = 0; i < 3; i++) frame(true);
    CHECK(F.wqs == 2, "n4: one more query for the new address: %d", F.wqs);

    // the pure decision
    bool game;
    CHECK(tna_store_decide(0x00, false, &game) == 1 && !game, "clear -> set");
    CHECK(tna_store_decide(0x08, false, &game) == 0 && game, "set, not ours -> the game's");
    CHECK(tna_store_decide(0x09, true, &game) == 0 && !game, "set, ours -> nothing");

    printf("netnoauto_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
