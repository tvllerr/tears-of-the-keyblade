// Sora in TotK (Tears of the Keyblade), co-op stage 4 row M1 (s325 helper tcoop06, report
// D:/SoraBotW/recon/s325/S325_HELPER_TCOOP06.md): Legend of Kairi's KH2 pause menu Debug page "Co-op Tests" STATUS rows, the
// game half. By copy of sw-a41 runtime/sora_dbgcoop.h (s293 dbgcoop), same names; the rows, their texts and the pure rules are
// LoK's own sora_dbgcoop_core.h (through the page, sora_camp_page.h). Co-op driver only (SORA_TOTK_NET, included by
// sora_totk_net.h after LoK's net core), and only when the menu has the rows (SORA_COOPDBG: build_driver.sh drops
// -DSORA_NO_COOPDBG in the co-op build when LoK's tree has the s325 CP_DB_COOP_ROW hook).
//   Room          LoK dbc_room_: UDP / Melty / Parked / Off
//   Friends       LoK dbc_fmask_: the live friend slots (the page shows the count)
//   Ping          LoK dbc_ping_: a guest's best room-time round trip to the leader (the leader asks nobody: "--")
//   Packet loss   LoK dbc_loss_step over 5 s windows of each friend's SNAP seq (the worst friend)
//   Same release  LoK dbc_release_: every live friend's HELLO release string = ours
//   Encrypted     LoK dbc_crypt_: our traffic with every live friend sealed both ways
// What Tears leaves out (no Tears answer, so the rows stay hidden: sora_totk_camp.h shows the status rows only): LoK's
// toggles (magslamfree / magslamguard / netmagbrk / nethorsemane / netkeepalive / netlootcatch / netbodyeps / netmagfx: BotW
// Magnesis, horse, lift and title keys), the three BotW lab spots and Blood Moon now. (s328 twarp: Warp to Friend IS shown
// while the warp key is on, TOTK_SORA_NET_WARP, default 1 since s334.) A set call for one of them is refused with a line (never reached through the page).
// (s327 hpscale2) Shown too: LoK's "Enemy HP scaling" list row (key hpscale, Off / 50% / 100%): Tears has LoK's enemy HP
// scaling (sora_totk_nethps.h), so the row reads g_hpscale and sets it through LoK's own net_live_set, as LoK's page does.
// Hooks: tnd_init (sora_totk_net.h tnet_frame's first run) sets the camp's g_tc_dbc_vals / _set / _tick; tnd_world_tick (every
// tnet_frame) = LoK dbc_world_tick's loss windows (its queued actions: none here). SESSION ONLY, as LoK: nothing is saved.
#pragma once
#if SORA_COOPDBG && !defined(SORA_TOTK_NO_CAMP)
_Static_assert(NET_MAX_PEERS <= DBC_FRIENDS, "the page names every net slot");

static struct {
    DbcLoss loss[NET_MAX_PEERS];
    int loss_now;   // the worst friend's loss, permille (-1 = not known)
    int tick;
    bool inited;
    int act_slot;   // (s328 twarp) Warp to Friend queued for this slot (-1 = none): LoK DBC.act / act_slot, the one action Tears has
    int test_slot;  // (s334 tcoopflip4) TEST AID TOTK_SORA_TEST_DBCWARP: the row's set for this friend slot (1-based, 0 = none / done)
    float test_secs;
} DBC = {.loss_now = -1, .act_slot = -1};

// LoK dbc_hook_encrypted: 1 = our traffic with friend slot k is sealed both ways (his UDP entry NU.p[e] at NET.slot[k]'s ip /
// port has our key and his), 0 = a key missing, -1 = not known (Melty room, no UDP room)
static int dbc_hook_encrypted(int k) {
#ifndef SORA_NO_UDPNET
    const NetPeerSlot *sl = k >= 0 && k < NET_MAX_PEERS ? &NET.slot[k] : NULL;
    if (!sl || NET.melty || !NET.on || !sl->ip) return -1;
    for (int e = 0; e < NUDP_HS; e++)
        if (NU.p[e].used && NU.p[e].ip == sl->ip && NU.p[e].port == sl->port) return NU.p[e].tx_ok && NU.p[e].rx_ok;
    return 0;
#else
    (void)k;
    return -1;
#endif
}

static int dbc_fmask_(void) {
    int m = 0;
    for (int k = 0; k < NET_MAX_PEERS; k++)
        if (NET.slot[k].used && NET.slot[k].p.st == PEER_LIVE) m |= 1 << k;
    return m;
}
static int dbc_room_(void) {
    if (NET.melty) return DBC_ROOM_MELTY;
    if (NET.on) return DBC_ROOM_UDP;
    return NET.parked ? DBC_ROOM_PARKED : DBC_ROOM_OFF;
}
static int dbc_ping_(void) {
#ifndef SORA_NO_UDPNET
    if (!NET.melty && NET.on && nudp_room() && NU.leader_known && nudp_leader() != NET.me && NU.time.n > 0) {
        double best = -1;
        for (int i = 0; i < NU.time.n && i < NRT_SAMPLES; i++)
            if (NU.time.s[i].rtt >= 0 && (best < 0 || NU.time.s[i].rtt < best)) best = NU.time.s[i].rtt;
        if (best >= 0) return (int)(best + 0.5);
    }
#endif
    if (NET.melty) return sora_melty_connected() ? sora_melty_rtt_ms() : -1;
    return -1;
}
static int dbc_release_(void) {
#ifndef SORA_NO_UDPNET
    if (NET.melty || !NET.on) return -1;
    const char *mine = nudp_release();
    int v[NET_MAX_PEERS], n = 0;
    for (int k = 0; k < NET_MAX_PEERS; k++) {
        const NetPeerSlot *sl = &NET.slot[k];
        if (!sl->used || sl->p.st != PEER_LIVE || !sl->ip) continue;
        int got = -1;
        for (int e = 0; e < NUDP_HS && got < 0; e++)
            if (NU.p[e].used && NU.p[e].ip == sl->ip && NU.p[e].port == sl->port && NU.p[e].rel[0]) got = mine && !strcmp(NU.p[e].rel, mine);
        v[n++] = got;
    }
    return dbc_all_of(v, n);
#else
    return -1;
#endif
}
static int dbc_crypt_(void) {
    int v[NET_MAX_PEERS], n = 0;
    for (int k = 0; k < NET_MAX_PEERS; k++)
        if (NET.slot[k].used && NET.slot[k].p.st == PEER_LIVE) v[n++] = dbc_hook_encrypted(k);
    if (!n) return -1;
    for (int i = 0; i < n; i++) if (v[i] < 0) return -1;
    return dbc_all_of(v, n);
}
static int dbc_status_(int id) {
    switch (id) {
    case DBC_S_ROOM: return dbc_room_();
    case DBC_S_FRIENDS: return dbc_fmask_();
    case DBC_S_PING: return dbc_ping_();
    case DBC_S_LOSS: return DBC.loss_now;
    case DBC_S_RELEASE: return dbc_release_();
    case DBC_S_CRYPT: return dbc_crypt_();
    }
    return -1;
}

// (s327 hpscale2) LoK dbc_key_get_ for the keys Tears has an answer for: hpscale (LoK's enemy HP scaling, sora_net_hpscale.h
// through sora_totk_nethps.h; its start value = TOTK_SORA_HPSCALE / totk.ini SORA_HPSCALE / TOTK_SORA_NET_SET=hpscale=). The
// rest -1 = "--" (hidden anyway). A LoK tree without s326 hpscale has no g_hpscale: -1.
static int tnd_key_get_(const char *key) {
#ifdef HPS_PCT_MAX
    if (key && !strcmp(key, "hpscale")) return g_hpscale;
#else
    (void)key;
#endif
    return -1;
}

static void dbc_names_(CpVals *v) {
    memset(v->db_fname, 0, sizeof v->db_fname);
    for (int k = 0; k < NET_MAX_PEERS; k++)
        if (NET.slot[k].used && NET.slot[k].p.st == PEER_LIVE)
            snprintf(v->db_fname[k], sizeof v->db_fname[k], "%s", NET.slot[k].p.name[0] ? NET.slot[k].p.name : "Friend");
}

// LoK dbc_menu_vals: the status rows read now; the hidden rows (toggles / warp / actions) "--" / None / Go
static void dbc_menu_vals(CpVals *v) {
    int fm = dbc_fmask_();
    for (int i = 0; i < DBC_N; i++) {
        const DbcRow *r = &DBC_ROWS[i];
        int *o = &v->db_v[CP_DB_BASE_ROWS + i];
        if (r->kind == DBC_K_STATUS) *o = dbc_status_(r->id);
        else if (r->kind == DBC_K_TOGGLE || r->kind == DBC_K_LIST) *o = tnd_key_get_(r->key);   // (LoK dbc_key_get_: -1 = "--")
        else if (r->kind == DBC_K_FRIEND) *o = dbc_friend_step(DBC.act_slot >= 0 ? DBC.act_slot : *o, fm, 0);   // (s330 T5: LoK's queued slot; Tears' one action row)
        else *o = 0;
    }
    dbc_names_(v);
}

// LoK dbc_menu_tick: every 30th tick of an open Debug page, the status rows read again quietly (shown at the next redraw)
static void dbc_menu_tick(CampPage *pg, CpVals *v) {
    if (pg->page != 5 || ++DBC.tick % 30) return;
    dbc_menu_vals(v);
    for (int i = 0; i < DBC_N; i++)
        if (DBC_ROWS[i].kind == DBC_K_STATUS) pg->db_v[CP_DB_BASE_ROWS + i] = v->db_v[CP_DB_BASE_ROWS + i];
    memcpy(pg->db_fname, v->db_fname, sizeof pg->db_fname);
}

// LoK dbc_menu_set: i = DBC_ROWS index. A status row: A = read again (returns val). Anything else: not in Tears (hidden rows)
static int dbc_menu_set(int i, int val, const char *why) {
    if (i < 0 || i >= DBC_N) return -1;
    const DbcRow *r = &DBC_ROWS[i];
    if (r->kind == DBC_K_STATUS) {
        LOG("[dbgcoop] %s: %s read again", why, r->name);
        if (g_tnet_log) {   // (Tears lab line, TOTK_SORA_NETLOG=1: what the six rows show now; LoK has no such line)
            char ln[200] = "", b[16];
            int n = 0;
            for (int k = 0; k < DBC_N && n < (int)sizeof ln - 40; k++)
                if (DBC_ROWS[k].kind == DBC_K_STATUS) {
                    dbc_value_txt(b, (int)sizeof b, k, dbc_status_(DBC_ROWS[k].id), NULL);
                    n += snprintf(ln + n, sizeof ln - (size_t)n, "%s%s %s", n ? ", " : "", DBC_ROWS[k].name, b);
                }
            LOG("[dbgcoop] status: %s", ln);
        }
        return val;
    }
    if (r->kind == DBC_K_LIST && tnd_key_get_(r->key) >= 0) {   // (s327 hpscale2: LoK dbc_menu_set's key branch, Tears' keys only)
        bool ok = net_live_set(r->key, val);
        int got = tnd_key_get_(r->key);
        LOG("[dbgcoop] %s: \"%s\" = set %s %d -> %d%s (this session only)", why, r->name, r->key, val, got, ok ? "" : " (no handler in this build)");
        return got;
    }
    if (r->kind == DBC_K_FRIEND && g_twp_on) {   // (s328 twarp: LoK dbc_menu_set's Warp to Friend branch)
        if (val < 0 || val >= NET_MAX_PEERS || !((dbc_fmask_() >> val) & 1)) {
            LOG("[dbgcoop] %s: Warp to Friend %d refused (nobody live in that slot)", why, val + 1);
            return -1;
        }
        DBC.act_slot = val;
        LOG("[dbgcoop] %s: Warp to Friend \"%s\" (slot %d) queued: it runs once the menu is closed", why, NET.slot[val].p.name, val + 1);
        return val;
    }
    LOG("[dbgcoop] %s: \"%s\" refused (not in Tears of the Keyblade: the page shows the status rows only)", why, r->name);
    return r->kind == DBC_K_FRIEND ? -1 : r->kind == DBC_K_ACTION ? 0 : -1;
}

// LoK dbc_world_tick's first half (every tnet_frame): each live friend's 5 s packet loss window, the worst one shown
static void tnd_world_tick(uint64_t now) {
    int worst = -1;
    for (int k = 0; k < NET_MAX_PEERS; k++) {
        const NetPeerSlot *sl = &NET.slot[k];
        if (!sl->used || sl->p.st != PEER_LIVE) { DBC.loss[k].have = false; continue; }
        int l = dbc_loss_step(&DBC.loss[k], sl->joined_ms, sl->p.last_seq, sl->st.snap - sl->st.stale, now, DBC_LOSS_WIN_MS);
        if (l > worst) worst = l;
    }
    DBC.loss_now = worst;
    // (s334 tcoopflip4) TEST ONLY, never a player key: TOTK_SORA_TEST_DBCWARP=<slot>[@<s>] = once, after <s> s of world updates
    // (TWP.world_s) with that friend live, the Warp to Friend row's own set (dbc_menu_set, as the page's A press), so the lab runs
    // the row's queue + the dispatch below (everything after the button; the page's buttons need OS input). Unset = never called.
    if (DBC.test_slot && g_tnet_drove && TWP.world_s >= DBC.test_secs && DBC.act_slot < 0 && TWP.run.st == WR_IDLE && !TWP.want) {
        int k = DBC.test_slot - 1;
        if (net_warp_slot_ok(k) && NET.slot[k].used && NET.slot[k].p.st == PEER_LIVE) {   // (review334i W4: k in range first)
            DBC.test_slot = 0;
            int i = 0;
            while (i < DBC_N && DBC_ROWS[i].kind != DBC_K_FRIEND) i++;
            int r = dbc_menu_set(i, k, "TEST AID TOTK_SORA_TEST_DBCWARP");
            LOG("[dbgcoop] TEST AID TOTK_SORA_TEST_DBCWARP: the Warp to Friend row set to friend %d -> %d (%s)", k + 1, r, r == k ? "queued" : "refused");
        }
    }
    // (s328 twarp) LoK dbc_world_tick's second half for its one Tears action: a queued Warp to Friend once the menu is closed,
    // in the world (no load), when no warp runs. Tears has no goto (LoK's near route): always TotK's fast travel, as LoK's far one
    if (DBC.act_slot < 0 || TC.page.state != CP_CLOSED || !g_tnet_drove || NET.loading || TWP.run.st != WR_IDLE || TWP.want) return;
    int k = DBC.act_slot;
    DBC.act_slot = -1;
    const NetPeerSlot *sl = &NET.slot[k];
    if (!sl->used || sl->p.st != PEER_LIVE) { LOG("[dbgcoop] Warp to Friend %d: gone (no live friend there now)", k + 1); return; }
    LOG("[dbgcoop] Warp to Friend \"%s\": warpfriend %d (TotK's fast travel to the spot he reports)", sl->p.name, k + 1);
    if (!twp_ask(k)) LOG("[dbgcoop] Warp to Friend %d refused (warp off / busy / no friend in that slot)", k + 1);
}

static void tnd_init(void) {
    if (DBC.inited) return;
    DBC.inited = true;
    g_tc_dbc_vals = dbc_menu_vals, g_tc_dbc_set = dbc_menu_set, g_tc_dbc_tick = dbc_menu_tick;
    int n = 0;
    for (int i = 0; i < DBC_N; i++) n += DBC_ROWS[i].kind == DBC_K_STATUS;
    LOG("[tnet] M1: the Debug page's Co-op Tests rows (LoK s293 dbgcoop): %d status rows (Room, Friends, Ping, Packet loss, Same release, "
        "Encrypted); R1 on the Debug page = to them, L1 = back to the top; LoK's toggles / warps hidden (no Tears answer)", n);
    g_tc_dbc_warp = twp_row_on(g_twp_on, TWP.warp_to != NULL);   // (s328 twarp: LoK's Warp to Friend row with the warp key; review334i W3: hidden on an old exe, twp_init ran first)
    if (g_tc_dbc_warp) LOG("[tnet] M1: + LoK's \"Warp to Friend\" row (TOTK_SORA_NET_WARP, default %d: L/R who, A, close the menu)", TWP_DEFAULT);
    if (g_tc_dbc_warp && twp_parse_test(sora_totk_cfg("TOTK_SORA_TEST_DBCWARP"), &DBC.test_slot, &DBC.test_secs))
        LOG("[dbgcoop] TEST AID TOTK_SORA_TEST_DBCWARP: the Warp to Friend row set to friend %d after %.0f s of world updates (test only)", DBC.test_slot, DBC.test_secs);
    for (int i = 0; i < DBC_N; i++)   // (s327 hpscale2) + LoK's Enemy HP scaling row, when LoK's tree has it and hpscale is built
        if (DBC_ROWS[i].kind == DBC_K_LIST && DBC_ROWS[i].key && !strcmp(DBC_ROWS[i].key, "hpscale") && tnd_key_get_("hpscale") >= 0)
            LOG("[tnet] M1: + the \"%s\" row after them (LoK key hpscale: Off / 50%% / 100%%, this session only)", DBC_ROWS[i].name);
}
#else
static void tnd_init(void) {
#ifndef SORA_TOTK_NO_CAMP
    LOG("[tnet] M1: no Co-op Tests rows in this driver (built with -DSORA_NO_COOPDBG: LoK's tree has no s325 CP_DB_COOP_ROW hook)");
#endif
}
static void tnd_world_tick(uint64_t now) { (void)now; }
#endif
