// Sora in TotK (Tears of the Keyblade), co-op plan row J3 (s328 helper twarp, report D:/SoraBotW/recon/s328/S328_HELPER_TWARP.md):
// Legend of Kairi's "warp to a friend with the game's OWN fast travel" (sw-a41 runtime/sora_warp.h, the game side; its net side
// sora_net_warp.h and pure parts sora_warp_core.h are LoK's own, in through sora_net.h). Same names where the job is the same:
//   warper  ask friend slot k where he is (LoK net_warp_ask: NET_WARP ASK, resent, 2.5 s), his SPOT -> the spot (his feet on the
//           ground, else his last spot on the ground) -> the gate -> TotK's own fast travel to that spot (the exe's
//           sora_totk_warp_to = the map's Travel call main+0x1fd1470: the blue dissolve, a load, the arrival event) -> once the
//           warp-out event runs, "I warped to you" (NET_WARP NOTE).
//   friend  an ASK -> his flags (MainField?, loading, dead, on the ground) + feet + facing + safe spot; a NOTE -> "<name> warped
//           to you" on the note line (sora_totk_netnote.h, LoK warp_note_show).
// What Tears does NOT need from LoK: the Travel Medallion slot borrow / read-back / restore / hot-reload env (TotK's spot warp
// takes the spot as an argument, nothing of the player's is changed), warpslot / warpset / warp restore / warpicon (all about the
// slot), the map probe. What differs (sora_totk_netwarp_core.h): the TotK range, the safe spot, the gate (+ the paraglider rule).
// The run (LoK sora_warp_core.h WarpRun / wr_step) is LoK's, read as: "event" = TotK's event flag (sora_totk_world_flags bit 0)
// for both LoK's event bit and Link's state 0x1; WRA_RESTORE = the run is over (nothing to restore), with LoK's reason.
// Keys (sora_totk_cfg, read once at tnet_frame's first run):
//   TOTK_SORA_NET_WARP=0|1   (default TWP_DEFAULT 1 since s334, LoK's default; sora_totk_netwarp_core.h) 1 = answer friends' asks,
//                            show their notes, allow our warps (test aids + the Debug page's "Warp to Friend" row). 0 = no hooks: a friend's ASK gets LoK's no-hook answer
//                            (flags 0 = "not on MainField": he refuses), no note, no row = exactly the driver before s328.
//   TOTK_SORA_TEST_WARPBAN=1                (s334) TEST AID: the gate sees TotK's travel ban on (proves the refusal line)
//   TOTK_SORA_NET_SET=warplog=1,warpnet=0   LoK's live keys warplog (every step / packet) / warpnet (no answers, no notes)
//   TOTK_SORA_WARP_TEST=<slot>[@<s>]        TEST AID (LoK live "warpfriend <slot>"): once, after <s> s of world updates
//                                           (default 20) with that friend live, warp to him
//   TOTK_SORA_WARP_TO=<x>,<y>,<z>[,<deg>][@<s>]   TEST AID (LoK live "warpto"): once, TotK's fast travel to that spot
//   TOTK_SORA_TEST_DBCWARP=<slot>[@<s>]     TEST AID (s334, sora_totk_netdbg.h tnd_world_tick): once, the Co-op Tests row's own set
//                                           (dbc_menu_set: Warp to Friend = that slot), then its queue as after the button press
// Co-op driver only (SORA_TOTK_NET, included by sora_totk_net.h after sora_totk_netnote.h, before sora_totk_netdbg.h). Game thread.
#pragma once
#include "sora_totk_netwarp_core.h"   // (TWP_DEFAULT + twp_on_from: s334 tcoopflip4, default 1)

#define TWP_RETRY_UPDATES 30   // a "not the game thread" answer (-1): asked again next update, this many times

static int g_twp_on = TWP_DEFAULT;

static struct {
    bool inited, bound;
    int (*warp_to)(const float pos[3], float yaw);
    int (*ready)(void);
    int (*gdt_u32)(int kind, uint32_t hash, uint32_t *v);
    twb_rd_fn rd;      // (s334 twarpban) sora_totk_mem_read: TotK's own travel ban (twb_read); missing = not read = allowed
    bool ban_test;     // TEST AID TOTK_SORA_TEST_WARPBAN=1: the gate sees a ban
    // a warp to start (from the test aid / the Debug row / a friend's SPOT)
    bool want;
    uint64_t want_at;  // (s330 review T2) when it was wanted: twp_tick drops it after WA_TIMEOUT_MS (LoK fires or drops at once)
    int tries;
    float pos[3], deg;
    int k;             // the friend's slot (-1 = warpto)
    uint32_t nonce;    // his ask's nonce (the NOTE carries it)
    const char *what;
    // the run
    WarpRun run;
    bool note_pend;
    float to[3];       // where the run warps to (the arrival distance line)
    uint32_t nwarps;
    // the friend side: our last spot on the ground
    float safe[3], safe_deg;
    bool have_safe;
    // test aids
    int test_slot;     // TOTK_SORA_WARP_TEST (0 = none / done)
    float test_secs, to_secs, to_deg, to_pos[3];
    bool to_on;
    float world_s;     // seconds of world updates (the test aids' clock)
    uint64_t world_last, diag_next;
} TWP = {.k = -1};

static void twp_note_show(const char *who) {
    char b[112];
    snprintf(b, sizeof b, "%.15s warped to you", who && who[0] ? who : "A friend");
    tnn_show(b, "[warp]");
}

// ---- the friend's side: what we tell an ASK (LoK warp_spot_fill) ----
static bool twp_ground(void) {
    bool air = S.ph == PH_JUMP || S.ph == PH_FALL || S.ph == PH_GLIDE;
    return g_tnet_drove && !NET.loading && !NET.dead && !air && MI.cls == MC_NONE;   // (s331: g_tnet_drove, LoK clears NET.driven inside net_frame; MI: climb / swim / ride / ... = Link's pose)
}
static bool twp_spot_fill(NetWarpMsg *m) {
    m->flags = 0;
    if (!strcmp(NET.area, "MainField")) m->flags |= NWF_MAINFIELD;
    if (NET.loading) m->flags |= NWF_LOADING;
    if (NET.dead) m->flags |= NWF_DEAD;
    if (twp_ground()) {
        m->flags |= NWF_GROUND;
        memcpy(m->live, g_tnet_body, 12);
        m->live_deg = S.face * 57.2957795f;
    }
    // (review334i W1, main s334: LoK parity) the real load only (SORA_WORLD_LOADING, LoK g_loading), not NET.loading (= also any
    // non-world update): a friend sitting in a paused menu still answers with his safe spot, as in LoK
    if (twp_save_give(TWP.have_safe, (sora_totk_world_flags() & SORA_WORLD_LOADING) != 0)) m->flags |= NWF_SAVE, memcpy(m->save, TWP.safe, 12), m->save_deg = TWP.safe_deg;
    return true;
}
// ---- the warper's side: his answer (LoK warp_on_spot) ----
static void twp_on_spot(int k, const NetWarpMsg *m) {
    const char *name = k >= 0 && k < NET_MAX_PEERS ? NET.slot[k].p.name : "?";
    if (!m) { LOG("[warp] warpfriend %d refused: \"%s\" did not answer in %d ms (an older build / TOTK_SORA_NET_WARP=0 there, or gone)", k + 1, name, WA_TIMEOUT_MS); return; }
    float pos[3], deg = 0;
    int how = twp_choose(m->flags, m->live, m->live_deg, m->save, m->save_deg, pos, &deg);
    if (how == TWP_NONE) {
        LOG("[warp] warpfriend %d refused: \"%s\" %s (flags %#x)", k + 1, name,
            !(m->flags & NWF_MAINFIELD) ? "is not on MainField (a shrine / cave / not known, or warp off there)" : "has no usable spot (not on the ground, no safe spot)", m->flags);
        return;
    }
    LOG("[warp] warpfriend %d \"%s\": %s %.2f %.2f %.2f (%.1f deg)", k + 1, name, TWP_NAME[how], pos[0], pos[1], pos[2], deg);
    memcpy(TWP.pos, pos, 12), TWP.deg = deg, TWP.k = k, TWP.nonce = m->nonce, TWP.what = how == TWP_LIVE ? "warpfriend (his feet)" : "warpfriend (his safe spot)";
    TWP.want = true, TWP.want_at = GetTickCount64(), TWP.tries = 0;   // (twp_tick, this update: the receive runs inside net_frame, before it)
}
static void twp_on_note(int k) { twp_note_show(k >= 0 && k < NET_MAX_PEERS ? NET.slot[k].p.name : ""); }

// ---- start (LoK warp_fire) ----
static void twp_fire(void) {
    const char *what = TWP.what ? TWP.what : "warp";
    if (TWP.run.st != WR_IDLE) { TWP.want = false; LOG("[warp] %s refused: a warp is still running (%s)", what, WR_NAME[TWP.run.st]); return; }
    unsigned wf = sora_totk_world_flags();
    TwgIn g = {.export_ok = TWP.warp_to != NULL, .event = (wf & 1) != 0, .loading = (wf & 2) != 0, .screen = (wf & 4) != 0};
    g.ready = TWP.ready && TWP.ready() == 1;
    int32_t life = -1, mx = -1;
    g.life_ok = sora_totk_link_life(&life, &mx) == 1, g.life = life;
    uint32_t v = 0;
    g.para_ok = TWP.gdt_u32 && TWP.gdt_u32(0, 0x3ab92852u /* IsGet.Parasail */, &v) == 1, g.para = v != 0;
    // (s334 twarpban) TotK's own "You can't travel from here" (main+0x215e54c's GameSafetyMgr bit), LoK's WG_PROHIBITED
    uint16_t bf = 0;
    uint32_t bid = 0;
    int br = twb_read(TWP.rd, 0x7000000000ull /* MOD_MAIN_BASE */, &g.ban, &bf, &bid);
    if (TWP.ban_test) g.ban = true;
    if (g_warp_log)
        LOG("[warp] %s: TotK's travel ban %s (GameSafetyMgr flags %04x id %08x)%s", what, br == TWB_READ ? (g.ban ? "ON" : "off") : "not read (no GameSafetyMgr: allowed, as the map)",
            bf, bid, TWP.ban_test ? " + TEST AID TOTK_SORA_TEST_WARPBAN=1" : "");
    int why = twg_gate(&g);
    if (why != TWG_OK) { TWP.want = false; LOG("[warp] %s refused: %s", what, TWG_WHY[why]); return; }
    float yaw = twp_rad(TWP.deg);
    int r = TWP.warp_to(TWP.pos, yaw);
    if (r == -1 && ++TWP.tries < TWP_RETRY_UPDATES) return;   // (not the game thread this update: again next update)
    TWP.want = false;
    if (r != 1 && r != 2) {
        LOG("[warp] %s refused: TotK's fast travel %s (sora_totk_warp_to %d)", what,
            r == 0 ? "was asked, the EventMgr REFUSED it" : r == -2 ? "is not there now (WarpMgr / EventMgr)" : r == -1 ? "was refused: not the game thread, or too little guest stack (see the [sora-warp] line)" : "refused the numbers", r);
        return;
    }
    TWP.nwarps++;
    memcpy(TWP.to, TWP.pos, 12);
    wr_begin(&TWP.run, GetTickCount64());
    TWP.note_pend = TWP.k >= 0;
    LOG("[warp] %s: TotK's fast travel asked to %.2f %.2f %.2f (%.1f deg = %.3f rad): %s", what, TWP.pos[0], TWP.pos[1], TWP.pos[2], TWP.deg, yaw,
        r == 1 ? "the EventMgr took it" : "asked (its accept bit was already set)");
}

// ---- once a tnet_frame (LoK warp_tick; world = a driven world update) ----
static void twp_tick(uint64_t now, bool world, unsigned wf) {
    if (!g_twp_on) return;
    if (world) TWP.world_s += tnn_dt(TWP.world_last, now) / 1000.0f, TWP.world_last = now;   // (the test aids' clock: a pause counts 0.1 s)
    // the friend side's safe spot (review334i W1: MainField only, forgotten in a load; every frame, so a load is seen)
    twp_safe_step(world && twp_ground(), !strcmp(NET.area, "MainField") && !(wf & 2), g_tnet_body, S.face * 57.2957795f, TWP.safe, &TWP.safe_deg, &TWP.have_safe);
    net_warp_ask_tick(now);
    if (g_warp_log && TWP.test_slot && now >= TWP.diag_next) {   // (warplog: the test aid's wait, every 5 s)
        int k = TWP.test_slot - 1;
        TWP.diag_next = now + 5000;
        LOG("[warp] test aid wait: world %.1f / %.0f s (update %d), slot %d used %d st %d ok %d, run %s, want %d", TWP.world_s, TWP.test_secs, world, k + 1,
            NET.slot[k].used, NET.slot[k].p.st, net_warp_slot_ok(k), WR_NAME[TWP.run.st], TWP.want);
    }
    // test aids (once each)
    if (TWP.test_slot && world && TWP.world_s >= TWP.test_secs && TWP.run.st == WR_IDLE && !TWP.want) {
        int k = TWP.test_slot - 1;
        if (net_warp_slot_ok(k) && NET.slot[k].p.st == PEER_LIVE) {
            TWP.test_slot = 0;
            bool ok = net_warp_ask(k, now);
            LOG("[warp] TEST AID TOTK_SORA_WARP_TEST: warpfriend %d: %s \"%s\" where he is", k + 1, ok ? "asking" : "could NOT ask", NET.slot[k].p.name);
        }
    }
    if (TWP.to_on && world && TWP.world_s >= TWP.to_secs && TWP.run.st == WR_IDLE && !TWP.want) {
        TWP.to_on = false;
        memcpy(TWP.pos, TWP.to_pos, 12), TWP.deg = TWP.to_deg, TWP.k = -1, TWP.nonce = 0, TWP.what = "warpto", TWP.want = true, TWP.want_at = now, TWP.tries = 0;
        LOG("[warp] TEST AID TOTK_SORA_WARP_TO: warpto %.2f %.2f %.2f (%.1f deg)", TWP.pos[0], TWP.pos[1], TWP.pos[2], TWP.deg);
    }
    // (s330 review T2) LoK warp_fire fires or drops a wanted warp in the same frame (sora_warp.h:334-336); Tears waits for a
    // world update, so a SPOT taken just before a menu / cutscene / load must not fire minutes later at an old spot
    if (TWP.want && now > TWP.want_at && now - TWP.want_at > WA_TIMEOUT_MS) {   // (s330 recheck R1: now is read before net_frame, want_at after)
        TWP.want = false;
        LOG("[warp] %s refused: the answer is too old (%llu ms > %d ms: the world was paused)", TWP.what ? TWP.what : "warp",
            (unsigned long long)(now - TWP.want_at), WA_TIMEOUT_MS);
    }
    if (TWP.want && world) twp_fire();
    if (TWP.run.st == WR_IDLE) return;
    // (not driven, no load: Sora hidden in the warp-out event: the run still steps on TotK's flags, LoK warp_tick every frame)
    WrIn in = {.now = now, .loading = (wf & 2) != 0, .event = (wf & 1) != 0, .sw1 = (wf & 1) != 0, .title = false};
    int was = TWP.run.st;
    bool seen = TWP.run.ev_seen;
    const char *why = "";
    int a = wr_step(&TWP.run, &in, &why);
    if (g_warp_log && TWP.run.st != was)
        LOG("[warp] run: %s -> %s after %llu ms (event %d, loading %d)", WR_NAME[was], WR_NAME[TWP.run.st], (unsigned long long)(now - TWP.run.t0), in.event, in.loading);
    if (!seen && TWP.run.ev_seen) {
        LOG("[warp] the game took it: warp-out event after %llu ms", (unsigned long long)(now - TWP.run.t0));
        if (TWP.note_pend && TWP.k >= 0) net_warp_note(TWP.k, TWP.nonce);   // (LoK s271 review L3: the friend's note only now)
        TWP.note_pend = false;
    }
    if (a == WRA_RESTORE || a == WRA_DROP) {
        float p[3] = {0, 0, 0};   // (s330 review T3: read in the line below even when Link is not readable)
        bool have = sora_totk_link_pos(p);
        float dx = p[0] - TWP.to[0], dy = p[1] - TWP.to[1], dz = p[2] - TWP.to[2];
        LOG("[warp] run over after %.1f s: %s; Link at %.2f %.2f %.2f = %.1f m from the spot (%.1f m up / down)%s", (now - TWP.run.t0) / 1000.0, why,
            p[0], p[1], p[2], have ? sqrtf(dx * dx + dy * dy + dz * dz) : -1.0f, have ? dy : 0.0f, have ? "" : " (Link not readable)");
        wr_end(&TWP.run), TWP.note_pend = false;
    }
}

// the paused tick (tnet_present: no player update, e.g. TotK's load between the warp-out and the arrival): the run sees the load
static void twp_present(uint64_t now) {
    if (g_twp_on && (sora_totk_world_flags() & SORA_WORLD_LOADING)) TWP.have_safe = false;   // (s334 tfollow334, review334j L1: a load forgets the spot here too, no player update needed)
    if (!g_twp_on || TWP.run.st == WR_IDLE) return;
    unsigned wf = sora_totk_world_flags();
    if (!(wf & 2)) return;   // (only a load counts here: a menu pause leaves the run as it is)
    WrIn in = {.now = now, .loading = true, .event = (wf & 1) != 0, .sw1 = (wf & 1) != 0, .title = false};
    int was = TWP.run.st;
    const char *why = "";
    wr_step(&TWP.run, &in, &why);   // (a load never ends a run: LoK's "never RESTORE while loading")
    if (g_warp_log && TWP.run.st != was) LOG("[warp] run: %s -> %s after %llu ms (paused tick, loading)", WR_NAME[was], WR_NAME[TWP.run.st], (unsigned long long)(now - TWP.run.t0));
}

// TOTK_SORA_NET_SET's LoK keys warplog / warpnet (LoK warp_live_key's two that Tears has)
static bool twp_live_key(const char *key, int v) {
    if (!strcmp(key, "warplog")) g_warp_log = v != 0, LOG("[warp] warplog %d", g_warp_log);
    else if (!strcmp(key, "warpnet")) g_warp_net = v != 0, LOG("[warp] warpnet %d (%s)", g_warp_net, g_warp_net ? "a friend's ask is answered, his note shown" : "no answers, no notes");
    else return false;
    return true;
}

// tnet_frame's first run
static void twp_init(void) {
    if (TWP.inited) return;
    TWP.inited = true;
    const char *e = sora_totk_cfg("TOTK_SORA_NET_WARP");
    g_twp_on = twp_on_from(e);
    if (!g_twp_on) {
        LOG("[warp] warp to a friend: off (TOTK_SORA_NET_WARP=0; default %d): a friend's ask gets \"not on MainField\"", TWP_DEFAULT);
        return;
    }
    HMODULE x = GetModuleHandleA(NULL);
    TWP.warp_to = (int (*)(const float *, float))(void *)GetProcAddress(x, "sora_totk_warp_to");
    TWP.ready = (int (*)(void))(void *)GetProcAddress(x, "sora_totk_warp_ready");
    TWP.gdt_u32 = (int (*)(int, uint32_t, uint32_t *))(void *)GetProcAddress(x, "sora_totk_gdt_u32");
    NETW.hk.spot_fill = twp_spot_fill, NETW.hk.on_spot = twp_on_spot, NETW.hk.on_note = twp_on_note;
    LOG("[warp] warp to a friend: ON (TOTK_SORA_NET_WARP, default %d): answers + notes; our warps %s", TWP_DEFAULT, TWP.warp_to ? "through TotK's fast travel (sora_totk_warp_to)"
                                                                                                        : "OFF: this totk.exe has no sora_totk_warp_to (NEEDS EXE RELINK)");
    TWP.rd = (twb_rd_fn)(void *)GetProcAddress(x, "sora_totk_mem_read");
    TWP.ban_test = twb_test_on(sora_totk_cfg("TOTK_SORA_TEST_WARPBAN"));
    LOG("[warp] TotK's travel ban (the map's \"You can't travel from here\", main+0x215e54c): %s%s",
        TWP.rd ? "read before each warp (sora_totk_mem_read)" : "NOT read (this totk.exe has no sora_totk_mem_read)",
        TWP.ban_test ? "; TEST AID TOTK_SORA_TEST_WARPBAN=1: every warp sees a ban" : "");
    if (twp_parse_test(sora_totk_cfg("TOTK_SORA_WARP_TEST"), &TWP.test_slot, &TWP.test_secs))
        LOG("[warp] TEST AID TOTK_SORA_WARP_TEST: warpfriend %d after %.0f s of world updates", TWP.test_slot, TWP.test_secs);
    if ((TWP.to_on = twp_parse_to(sora_totk_cfg("TOTK_SORA_WARP_TO"), TWP.to_pos, &TWP.to_deg, &TWP.to_secs)))
        LOG("[warp] TEST AID TOTK_SORA_WARP_TO: warpto %.2f %.2f %.2f after %.0f s of world updates", TWP.to_pos[0], TWP.to_pos[1], TWP.to_pos[2], TWP.to_secs);
}
static void twp_unload(void) { NETW.hk.spot_fill = NULL, NETW.hk.on_spot = NULL, NETW.hk.on_note = NULL; }
// (the Debug page's Warp to Friend row, sora_totk_netdbg.h) ask slot k now: false = no such friend
static bool twp_ask(int k) {
    if (!g_twp_on || TWP.run.st != WR_IDLE || TWP.want) return false;
    return net_warp_ask(k, GetTickCount64());
}
