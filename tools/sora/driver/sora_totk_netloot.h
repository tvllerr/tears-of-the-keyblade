// Sora in TotK (Tears of the Keyblade), s337 tloot (Duet D5 feature 1, the glue step): shared co-op loot. An enemy's drops are
// the killer's: the other games remove their own drops of that death and get a copy of the killer's; picked up by anyone = gone
// for everyone; a map item (a placed mushroom, a weapon lying in the world) picked up here is taken out in every world and does
// not come back there (TotK's own no-respawn). CO-OP driver only (SORA_TOTK_NET), net key TOTK_SORA_NET.
// Report D:/SoraBotW/recon/s337/S337_HELPER_TLOOT.md; the calls: D:/SoraBotW/recon/s336/S336_HELPER_TLOOTPROBE.md.
//
// Legend of Kairi's DLL side (sw-a41 runtime/sora_net_loot.h, vendored unedited, compiled in through sora_net.h) runs AS-IS for
// everything that is not a BotW read: the room's list (NETL.L: gids, the owner byte, tombs, the 30 min age), the NET_LOOT wire
// (NLO_ADD / TAKE / MAP / STATE), its receive (net_loot_recv: a friend's items go on the list, his TAKE removes ours, his MAPTAKE
// goes on NETL.M; the UDP-room checks: his origin byte, "his Link was near it"), the NET_EDMG peek (who killed what), the kill
// list (NETK), the rules (lt_death_kind: our kill / a friend's / our old one; lt_remote_keeps: a friend whose game does not share
// leaves ours ours; lt_tie: the lower player id keeps its drops; lt_catch_rule; lt_drop_class: only monster parts, meat, rupees
// and what it held are an enemy's; lt_pick / lt_map_picked; lt_map_flag_check: his map item must be OUR actor's name), the join
// catch-up (lt_join_send: our items + the room leader's orphans + the map items, and the NLO_STATE ask) and the live keys
// (TOTK_SORA_NET_SET=netloot=0|1 (LoK default 1), netlootlog, netlootcatch). LoK's own look (net_loot_tick -> lt_scan) needs
// BotW's sw_api rows: in Tears it says "this exe has no sw_api: netloot does nothing" once and returns. This file is that look
// for Tears, LoK lt_scan / lt_deaths / lt_dynamic with TotK's calls (exe runtime/sora_item_win.c, s336 probe, VERIFIED live):
//   items     sora_totk_items (the loot-named actors near Link, nearest first: review337b F4 filters Item_ / Weapon_ /
//             PutRupee in the exe, so the 384 cap is loot only) filtered by LoK's lt_is_loot; the map id = the
//             placement Hash [[actor+0x370]+0x88] folded to LoK's u32 (tlt_fold; spawned = all-ones = none)
//   enemies   sora_totk_enemies (life 0 = died; te_hid_read's Hash fold = the kill list's id)
//   remove    sora_totk_actor_delete (main+0x63baa8, as the AI node OneShotGenericDeleteThisActor)
//   a copy    sora_totk_actor_create + _poll (main+0x599670, as ExecuteGenericRequestCreateActor; one request at a time in the
//             exe, so one copy is asked per look: LoK asks up to 8); upright at LoK's spot with its yaw (tlt_place)
//   map out   sora_totk_actor_no_respawn (main+0x195321c, TotK's own: placement bit + Bool64bitKey[Hash], so a reload does not
//             bring it back; s336 probe Z: GONE after a reload) + the delete. LoK sets BotW's revival flag + take_out here.
// What Tears cannot do yet (no read of what Link holds: LoK's player +0xb98 / +0xbb0 / +0xbc8 links and an item's +0x4d4):
//   * "fell near Link" (his thrown weapon, his pouch drop, what he held over his head, an ore / crate he broke): NOT shared here.
//     Tears' item list also holds Link's own equipped weapon / shield / bow actors (Hash none); LoK's rule would share them.
//   * an enemy's weapon: LoK reads its links. Tears leaves weapons out (review337b F2: the s337 guess lost the weapon for the
//     non-killer): a Weapon_ is never an enemy's drop here, never listed, never removed: each player keeps his own.
//   * (review337b F1, Tears-only guard) our duplicate of a friend's kill's drop is removed only once his drop of that enemy and
//     name is made here (tlt_copy_here); until then it is left unjudged, and it stays ours when the death watch ends: a slow,
//     paused or full killer's game, a lost packet or a failed copy = a duplicate at worst, never a loss.
//   * (review337b F3) a friend's map take never removes a Weapon_ at our Link (LoK's s295 "our equipped one" guard by place).
//   * (review337b F6) a create still pending after TLT_ASK_GIVEUP_MS, or at a load's end, is cancelled (sora_totk_actor_create_cancel).
//   * (review337b F7) TOTK_SORA_ITEM_CALLS=0 (or a call answering -4): we do not say we share; the look stops.
//   * a new item at Link's feet right after a menu is his (LoK's pouch rule): kept as LoK keeps it (never judged a drop), not shared.
//   * netobjs' loot hush (a friend's crate broken here drops its own items here: LoK removes them, his come): not hooked; each
//     player keeps his own crate drops, as before this file.
// Blood Moon: LoK's rule (user s337): a Blood Moon here forgets the session's taken map items (NETL.moons_fn = Tears' count).
// Keys:
//   TOTK_SORA_NET_LOOT=0|1 (start-time; ini sora_net_loot; default TLT_DEFAULT, sora_totk_netloot_core.h): 0 = this file does
//     nothing (no list read, nothing sent, made or removed; LoK's receive still files a friend's packets, as before). LoK's
//     netloot 0 (TOTK_SORA_NET_SET) stops it too. TOTK_SORA_ITEM_CALLS=0 = the exe's kill switch for the game calls.
//   LoK's netlootlog 1 (TOTK_SORA_NET_SET=netlootlog=1): a line per death / item / copy / pickup / map item.
//   TOTK_SORA_NETLOG=1: a "[tnet] 1 s loot" totals line every second.
//   TOTK_SORA_TEST_LOOTSEEK=1 (TEST AID, labs only; needs TOTK_SORA_TEST_SEEK=1 + _SWING=1 + _BTN=1): the seek's targets are the
//     copies of friends' items made here (nearest first), so a run walks Link to one and presses A = picks it up; TotK's "new
//     item" window (GetWindow) that pauses the world is closed with A from the paused tick (in-game inject, never OS input).
// Host test: netloot_test.c (the pure part + LoK's rules as Tears feeds them).
#pragma once
#ifdef SORA_TOTK_NET
#include "sora_totk_netloot_core.h"
#include "../../../runtime/sora_item.h"   // (SoraTotkItem; the exports are looked up by name: an older totk.exe lacks them)

static struct {
    int on;   // TOTK_SORA_NET_LOOT
    bool bound, exe_ok, said_ready, said_room, was_loading;
    int (*items)(SoraTotkItem *, int, const float *, float);
    int (*hash)(uint64_t, uint32_t, uint64_t *, uint32_t *);
    int (*del)(uint64_t, uint32_t, int);
    int (*create)(const char *, const float *, float);
    int (*poll)(uint64_t *);
    int (*norsp)(uint64_t, uint32_t);
    int (*cancel)(void);   // (review337b F6; an exe from before it lacks it: no cancel, the old wait)
    bool calls_off;        // (review337b F7: TOTK_SORA_ITEM_CALLS=0 / a call said -4: the look stopped, "not sharing" sent)
    uint64_t unstick_at;
    uint32_t ask_gid;   // the list entry our one create request is for (0 = none / its entry went: what it makes is removed)
    uint64_t ask_at;
    float ask_pos[3];   // where it was asked for, and its name: the made actor is never taken for a new item (LoK lt_pending)
    char ask_name[NET_LOOT_NAME_MAX + 1];
    bool asking, ask_said;
    uint64_t menu_at;   // (LoK NETL.menu_at: a menu / screen was open)
    SoraTotkItem it[TLT_ITEMS_N];
    SoraTotkEnemy en[TLT_ENEMIES_N];
    TltShadow sh;
    bool test_seek;   // (TOTK_SORA_TEST_LOOTSEEK)
    void (*inject_fn)(uint64_t, int);
    int (*screens_fn)(char *, int);
    unsigned get_presses;
    uint64_t get_first;
    uint64_t get_at;
    struct { unsigned looks, del_dup, del_take, del_fail, asked, ask_no, made, made_fail, orphans, kept_alive, map_out, map_norsp,
             map_fail, pouch, menus, dup_wait, cancels, map_weapon_kept; } st;
} TLT;

static bool tlt_alive(uint64_t actor, uint32_t id) { return actor && TLT.hash && TLT.hash(actor, id, NULL, NULL) >= 0; }
static bool tlt_pos(uint64_t actor, float out[3]) {   // ([actor + 0x2b4], sora_world.h's field, through the exe's checked reader)
    float p[3];
    if (!TE.rd || TE.rd(actor + 0x2b4, p, 12) != 1 || !isfinite(p[0]) || !isfinite(p[1]) || !isfinite(p[2])) return false;
    memcpy(out, p, 12);
    return true;
}
// (review337b F7) the exe's calls refused (TOTK_SORA_ITEM_CALLS=0): say once, tell the friends we do not share, stop the look
static void tlt_calls_off(const char *why) {
    if (TLT.calls_off) return;
    TLT.calls_off = true, TLT.exe_ok = false;
    LOG("[loot] Tears' look OFF: %s: nothing removed or made here; the friends are told we do not share (they keep their own)", why);
    if (lt_anyone()) lt_send_state(false, false);
}
static int tlt_del(uint64_t actor, uint32_t id) {
    int r = TLT.del ? TLT.del(actor, id, 0) : -4;
    if (r != 1) TLT.st.del_fail++;
    if (r == -4) tlt_calls_off("the exe refused a delete (TOTK_SORA_ITEM_CALLS=0)");
    return r;
}

static void tlt_bind(void) {
    if (TLT.bound) return;
    TLT.bound = true;
    HMODULE x = GetModuleHandleA(NULL);
    TLT.items = (int (*)(SoraTotkItem *, int, const float *, float))(void *)GetProcAddress(x, "sora_totk_items");
    TLT.hash = (int (*)(uint64_t, uint32_t, uint64_t *, uint32_t *))(void *)GetProcAddress(x, "sora_totk_actor_hash");
    TLT.del = (int (*)(uint64_t, uint32_t, int))(void *)GetProcAddress(x, "sora_totk_actor_delete");
    TLT.create = (int (*)(const char *, const float *, float))(void *)GetProcAddress(x, "sora_totk_actor_create");
    TLT.poll = (int (*)(uint64_t *))(void *)GetProcAddress(x, "sora_totk_actor_create_poll");
    TLT.norsp = (int (*)(uint64_t, uint32_t))(void *)GetProcAddress(x, "sora_totk_actor_no_respawn");
    TLT.cancel = (int (*)(void))(void *)GetProcAddress(x, "sora_totk_actor_create_cancel");
    TLT.exe_ok = TLT.items && TLT.hash && TLT.del && TLT.create && TLT.poll && TLT.norsp && TE.rd;
    const char *ic = sora_totk_cfg("TOTK_SORA_ITEM_CALLS");   // (the exe's kill switch, the same setting: cfg_get)
    if (TLT.exe_ok && ic && *ic == '0') TLT.calls_off = true, TLT.exe_ok = false,
        LOG("[loot] Tears' look OFF: TOTK_SORA_ITEM_CALLS=0 (the exe's calls are refused): we do not say we share; friends keep their own");
    NETL.moons_fn = tw_bloodmoon_count;   // (LoK sora_world_bloodmoon_count: its Blood Moon rule, user s337)
}

// LoK lt_kills_run: the actors a friend's TAKE removed (LoK's receive queued them: it never calls the game)
static void tlt_kills_run(void) {
    for (int i = 0; i < NETL.nkillq; i++)
        if (tlt_alive(NETL.killq[i].actor, NETL.killq[i].id) && tlt_del(NETL.killq[i].actor, NETL.killq[i].id) == 1) TLT.st.del_take++;
    NETL.nkillq = 0;
}

// LoK lt_read_items with sora_totk_items: the loot actors this look (LtItem: actor, id, map id, place; held unknown = false)
static void tlt_read_items(const float link[3]) {
    int n = TLT.items(TLT.it, TLT_ITEMS_N, link, LT_SEEN_R);
    NETL.nitem = 0;
    for (int i = 0; i < n && NETL.nitem < LT_ITEMS; i++) {
        const SoraTotkItem *s = &TLT.it[i];
        if (tgear_owns(s->actor)) continue;   // (s337 tgear, review337c B6: a friend's weapon of ours is never loot)
        if (!lt_is_loot(s->name)) continue;
        int l = net_loot_namelen(s->name);
        if (l > NET_LOOT_NAME_MAX || !net_area_chars(s->name, l)) continue;
        uint32_t hid = tlt_fold(s->hash);
        if (TLT.asking && !hid && !strcmp(s->name, TLT.ask_name) && lt_d2(s->pos, TLT.ask_pos) < 2.0f * 2.0f) continue;   // (LoK lt_pending:
                                                                                                                       //  our request's actor, not taken yet)
        float d2 = lt_d2(s->pos, link);
        if (hid ? d2 > (LT_MAP_R + 2) * (LT_MAP_R + 2) && lt_map_find(&NETL.M, hid) < 0 : d2 > LT_SEEN_R * LT_SEEN_R) continue;
        LtItem *it = &NETL.item[NETL.nitem++];
        memset(it, 0, sizeof *it);
        it->actor = s->actor, it->id = s->id, it->hid = hid, it->held = false;
        memcpy(it->pos, s->pos, 12);
        snprintf(it->name, sizeof it->name, "%s", s->name);
    }
}

// LoK lt_deaths with sora_totk_enemies (life 0 = died); what it held: not known in Tears (review337b F2: weapons left out)
static void tlt_deaths(uint64_t now) {
    int n = sora_totk_enemies(TLT.en, TLT_ENEMIES_N, LT_SEEN_R);
    if (n < 0) n = 0;
    for (int j = 0; j < NETL.nen; j++) {   // (gone from the list since the last look: where it was, for a few seconds)
        bool still = false;
        for (int i = 0; i < n && !still; i++) still = TLT.en[i].actor == NETL.en[j].actor;
        if (still) continue;
        memcpy(NETL.gone[NETL.ngone % LT_GONE_EN].pos, NETL.en[j].pos, sizeof NETL.en[j].pos);
        NETL.gone[NETL.ngone % LT_GONE_EN].at = now;
        NETL.ngone = lt_ring_next(NETL.ngone, LT_GONE_EN);
    }
    int nn = 0;
    for (int i = 0; i < n && nn < LT_ENEMIES; i++) {
        const SoraTotkEnemy *q = &TLT.en[i];
        int f = -1;
        for (int j = 0; j < NETL.nen && f < 0; j++)
            if (NETL.en[j].actor == q->actor) f = j;
        bool alive = q->life > 0 || q->life < 0;   // (-1 = no Life component: never "died")
        uint64_t full = 0;
        uint32_t hid = f >= 0 ? NETL.en[f].hid : te_hid_read(q->actor, &full);
        LtEnemy *x = &NETL.en2[nn++];
        x->actor = q->actor, x->hid = hid, x->alive = alive, x->held_id[0] = x->held_id[1] = 0;
        memcpy(x->pos, q->pos, sizeof x->pos);
        if (alive) continue;
        if (f >= 0 && !NETL.en[f].alive) {   // (dead in the last look already: its watch follows the body)
            lt_death_follow(NETL.death, LT_DEATHS, q->actor, q->pos, now);
            continue;
        }
        uint64_t peek = lt_peek_at(hid);
        int list = 0;
        bool kt_known = false;
        int64_t kt = 0;
        if (hid) {
            int ki = ks_find(&NETK.L, hid);
            if (ki >= 0) list = NETK.L.src[ki] == KSRC_OWN ? 1 : 2, kt_known = NETK.L.kt[ki] != KS_KT_OLD, kt = NETK.L.kt[ki];
        }
        if (f < 0 && (!NETL.en_base || (!list && !peek))) continue;   // (first seen dead, nobody's kill / our first look: not ours to judge)
        int kind = lt_death_kind_kw(net_kw_holds(hid), hid, lt_death_kind(hid, now, peek, list, kt_known, kt));
        if (kind == LTD_REMOTE) {
            int ks = peek && now - peek <= LT_REMOTE_KILL_MS ? lt_peek_slot(hid) : -1;
            if (lt_remote_keeps(ks >= 0, lt_shares(ks), lt_sharing() > 0)) {
                NETL.st.kept++;
                if (g_net_loot_log) LOG("[loot] died here: hid=%08x: %s's kill, but his game does not share loot (netloot 0 / an older build): our drops of it stay ours",
                                        hid, ks >= 0 ? lt_who(ks) : "a friend");
                continue;
            }
        }
        int d = lt_death_start(NETL.death, LT_DEATHS, q->pos, q->actor, hid, kind, now);
        if (kind == LTD_REMOTE && hid && !(peek && now - peek <= LT_REMOTE_KILL_MS)) {
            int ki = ks_find(&NETK.L, hid);
            NETL.death[d].catchup = ki >= 0 && NETK.L.src[ki] == KSRC_CATCH;
        }
        const float *was = f >= 0 ? NETL.en[f].pos : q->pos;
        for (int k = 0; k < NETL.nprev; k++) {
            const LtItem *p = &NETL.prev[k];
            if (!p->hid && lt_d2(p->pos, was) < LT_DEATH_R * LT_DEATH_R && !lt_death_is_held(&NETL.death[d], p->id)) lt_death_before(&NETL.death[d], p->id);
        }
        if (kind == LTD_HELD) NETL.st.kw_held++;
        else NETL.st.deaths[kind]++;
        if (g_net_loot_log)
            LOG("[loot] died here: %s hid=%08x at %.1f %.1f %.1f: %s (%d items lay near it, %d held by it)", q->name, hid, q->pos[0], q->pos[1], q->pos[2],
                LTD_TXT[kind], NETL.death[d].nbefore, NETL.death[d].nheld);
    }
    memcpy(NETL.en, NETL.en2, sizeof NETL.en[0] * (size_t)nn), NETL.nen = nn;
    NETL.en_base = true;
}

// LoK lt_mine (our item onto the list, sent), then the entry's actor id: LoK reads it with BotW's lt_watch_of (0 in Tears)
static void tlt_mine(const LtItem *it, uint8_t kind, uint32_t src, uint64_t now) {
    int n0 = NETL.L.n;
    lt_mine(it, kind, src, now);
    if (NETL.L.n != n0 + 1 || NETL.L.e[n0].actor != it->actor) return;
    NETL.L.e[n0].id = it->id, NETL.L.e[n0].unit = 0;
    tlt_sh_set(&TLT.sh, NETL.L.e[n0].w.gid, it->actor, it->id);
}

// LoK lt_dynamic's enemy-drop part (its "fell near Link" part is not ported: see the top)
static void tlt_dynamic(LtItem *it, const float link[3], bool menu, uint64_t now) {
    int s = lt_seen_find(NETL.seen, LT_SEEN, it->id);
    uint64_t first = s >= 0 ? NETL.seen[s].first : NETL.base ? now : 0;
    if (s < 0 && NETL.base && menu && lt_at_link(it->pos, link)) {   // (LoK's pouch rule: his; never an enemy's drop, not shared here)
        tlt_seen_pouch(NETL.seen, LT_SEEN, it->id, it->pos, first, now);   // (review337b F5: JUDGED, never a death watch's)
        TLT.st.pouch++;
        return;
    }
    if (s >= 0 && NETL.seen[s].st == LTS_JUDGED) return;
    int d = lt_death_match(NETL.death, LT_DEATHS, it->pos, it->id, first, now);
    if (s < 0 && d < 0 && g_net_loot_log && lt_drop_class(it->name, false)) {   // (s337 lab r1: an enemy's kind of item no death watch took: why)
        int k = -1;
        float kd = 1e9f;
        for (int i = 0; i < LT_DEATHS; i++)
            if (NETL.death[i].until > now && lt_d2(NETL.death[i].pos, it->pos) < kd) k = i, kd = lt_d2(NETL.death[i].pos, it->pos);
        if (k >= 0)
            LOG("[loot] %s id %u at %.1f %.1f %.1f first seen %llu ms after enemy hid=%08x's death began, %.1f m from its watch: not taken by it",
                it->name, it->id, it->pos[0], it->pos[1], it->pos[2], (unsigned long long)(first - NETL.death[k].start), NETL.death[k].hid, sqrtf(kd));
        else LOG("[loot] %s id %u at %.1f %.1f %.1f: no death watch running (left as it is)", it->name, it->id, it->pos[0], it->pos[1], it->pos[2]);
    }
    if (d >= 0) {
        LtDeath *dw = &NETL.death[d];
        bool cls = lt_drop_class(it->name, lt_death_is_held(dw, it->id));
        if (cls && dw->kind == LTD_HELD) {   // (s309 kwloot: killworld holds the verdict; asked again next look)
            NETL.st.kw_wait++;
            lt_kww_note(dw->hid, it);
            return;
        }
        if (cls && dw->kind == LTD_OWN && lt_has_src_below(&NETL.L, dw->hid, NET.me, now)) {
            dw->kind = LTD_REMOTE, NETL.st.ties_lost++;
            LOG("[loot] tie: a lower id already has drops of enemy hid=%08x: ours of it are removed", dw->hid);
        }
        if (!cls) {
            NETL.st.left++;
            if (g_net_loot_log) LOG("[loot] %s near enemy hid=%08x's death: not plainly its drop, left as it is (unshared)", it->name, dw->hid);
        } else if (dw->kind == LTD_OWN)
            tlt_mine(it, NLK_DROP, dw->hid, now);
        else if (dw->kind == LTD_REMOTE && lt_catch_rule(g_net_loot_catch, dw->catchup, lt_has_src(&NETL.L, dw->hid), dw->start, now) != LTC_REMOVE) {
            if (lt_catch_rule(g_net_loot_catch, dw->catchup, false, dw->start, now) == LTC_WAIT) { NETL.st.catch_wait++; return; }
            NETL.st.catch_kept++;
            if (g_net_loot_log) LOG("[loot] %s of enemy hid=%08x (a friend's kill from his kill list, made while we were away): ours, unshared", it->name, dw->hid);
        } else {
            if (dw->kind == LTD_REMOTE && !tlt_copy_here(&NETL.L, dw->hid, it->name, NET.me)) {   // (review337b F1: his copy not
                TLT.st.dup_wait++;                                                                  //  here yet: asked again next look)
                return;
            }
            int r = tlt_del(it->actor, it->id);
            NETL.st.dups++, TLT.st.del_dup += r == 1;
            if (g_net_loot_log) LOG("[loot] duplicate %s of enemy hid=%08x (%s) removed here (delete %d): the killer's game shares its own", it->name, dw->hid,
                                    dw->kind == LTD_REMOTE ? "a friend's kill" : "our old kill again", r);
        }
        if (s < 0) s = lt_seen_add(NETL.seen, LT_SEEN, it->id, it->pos, false, first, now);
        NETL.seen[s].st = LTS_JUDGED;
        return;
    }
    if (s < 0) lt_seen_add(NETL.seen, LT_SEEN, it->id, it->pos, false, first, now);   // (LTS_OLD: watched only by a death watch)
    else NETL.seen[s].last = now;
}

// a friend's taken map item, our actor of it here: taken out the TotK way (no respawn + delete), LoK lt_scan's take-out loop
static void tlt_map_out(LtItem *it, int mi, const float link[3], uint64_t now) {
    if (NETL.M.origin[mi] == NET.me) return;   // (our own pickup: the game's own rules)
    if (!strncmp(it->name, "Weapon_", 7) && lt_at_link(it->pos, link)) {   // (review337b F3, LoK s295: the same Hash at our Link =
        if (!TLT.st.map_weapon_kept++ || g_net_loot_log)                    //  our equipped one: never taken out for a friend)
            LOG("[loot] a friend's map item %s hid=%08x is at our Link (our gear): kept", it->name, it->hid);
        return;
    }
    int fc = lt_map_flag_check(&NETL.M, mi, it->name);   // (s293 mpsec5 F2: his name must be our actor's of that id)
    if (fc == -2 && (!NETL.st.flag_name_bad++ || g_net_loot_log))
        LOG("[loot] a friend's map item hid=%08x says \"%s\", our actor of that id is %s: refused (not taken out; counted)", it->hid, NETL.M.name[mi], it->name);
    if (fc < 0 || lt_out_lately(it->id, now)) return;
    int nr = TLT.norsp(it->actor, it->id);
    if (nr == -4) { tlt_calls_off("the exe refused a no-respawn (TOTK_SORA_ITEM_CALLS=0)"); return; }
    int r = tlt_del(it->actor, it->id);
    if (nr == 1) TLT.st.map_norsp++, NETL.st.flags_ok++;
    if (r == 1) TLT.st.map_out++, NETL.st.map_out++;
    else TLT.st.map_fail++;
    if (g_net_loot_log)
        LOG("[loot] map item %s hid=%08x id=%u here: a friend took it: no-respawn %d (TotK's main+0x195321c), delete %d", it->name, it->hid, it->id, nr, r);
}

// (review337b F6) give our pending create up: the exe releases the request; its entry is asked again later (LoK's tries)
static void tlt_cancel(const char *why) {
    if (!TLT.asking) return;
    int c = TLT.cancel ? TLT.cancel() : -9;
    if (c == -1) return;   // (not now: the game thread / stack; next look)
    int at = lt_find(&NETL.L, TLT.ask_gid);
    if (at >= 0) {
        tlt_ent_retry(&NETL.L.e[at], GetTickCount64());
    }
    TLT.st.cancels++;
    LOG("[loot] the copy asked for (gid %08x) is given up: %s (cancel %d)", TLT.ask_gid, why, c);
    TLT.asking = false, TLT.ask_gid = 0, TLT.ask_said = false;
}
// (review337b F6) the exe says "a request is pending" but we have none (a DLL hot reload mid-create): its result is removed
static void tlt_unstick(uint64_t now) {
    if (TLT.asking || tgear_asking() || !TLT.poll || now < TLT.unstick_at) return;   // (s337 tgear, review337c B1: gear's ask is gear's)
    TLT.unstick_at = now + 5000;
    uint64_t a = 0;
    int ps = TLT.poll(&a);
    uint32_t id = 0;
    if (ps == 3 && a && TE.rd && TE.rd(a + 0x10, &id, 4) == 1) TLT.st.orphans++, tlt_del(a, id);
    else if (ps == 1 && TLT.cancel) TLT.cancel(), TLT.st.cancels++;
    if (ps) LOG("[loot] a create nobody here asked for was pending in the exe (poll %d): %s", ps, ps == 3 ? "its actor removed" : ps == 1 ? "cancelled" : "cleared");
}

// our one create request (the exe keeps one): made -> on its entry; its entry gone meanwhile -> removed (LoK's orphans). Polled at
// the top of a look, before the items are read, so the made actor is on the list before it could look like a new item.
static void tlt_poll(void) {
    uint64_t now = GetTickCount64();
    if (TLT.asking) {
        uint64_t a = 0;
        int ps = TLT.poll(&a);
        if (ps == 3 || ps == 4 || ps == 0) {
            int at = lt_find(&NETL.L, TLT.ask_gid);
            LtEnt *e = at >= 0 ? &NETL.L.e[at] : NULL;
            uint32_t id = 0;
            if (a && (!TE.rd || TE.rd(a + 0x10, &id, 4) != 1)) id = 0;   // ([actor + 0x10] = its pool unit id, sora_world.h)
            if (ps == 3 && a && !e) {
                TLT.st.orphans++;
                tlt_del(a, id);
            } else if (ps == 3 && a && e) {
                e->actor = a, e->id = id, e->unit = 0, e->state = LTE_HERE, e->made_at = now;
                memcpy(e->here, e->w.pos, sizeof e->here);
                tlt_sh_set(&TLT.sh, e->w.gid, a, id);
                NETL.st.made++, TLT.st.made++;
                if (g_net_loot_log) LOG("[loot] made here: %s (gid %08x) at %.1f %.1f %.1f (actor id %u)", e->w.name, e->w.gid, e->w.pos[0], e->w.pos[1], e->w.pos[2], id);
            } else if (e) {
                TLT.st.made_fail++;
                tlt_ent_retry(e, now);
                if (e->state == LTE_GONE) NETL.st.make_fail++, LOG("[loot] %s (gid %08x): the game could not make it here (poll %d)", e->w.name, e->w.gid, ps);
            }
            TLT.asking = false, TLT.ask_gid = 0, TLT.ask_said = false;
        } else if (tlt_ask_due(TLT.ask_at, now, TLT.cancel != NULL, TLT.ask_said) == TLT_ASK_GIVEUP) {   // (review337b F6)
            tlt_cancel("not made in time");
        } else if (tlt_ask_due(TLT.ask_at, now, TLT.cancel != NULL, TLT.ask_said) == TLT_ASK_SAY) {
            TLT.ask_said = true;
            LOG("[loot] a copy asked for %llu ms ago is not made yet (gid %08x): still waiting (the exe keeps one request)",
                (unsigned long long)(now - TLT.ask_at), TLT.ask_gid);
        }
    }
}

// LoK lt_scan with Tears' calls
static void tlt_scan(const float link[3], uint64_t now, bool share) {
    NETL.st.scans++, TLT.st.looks++;
    float jx = link[0] - NETL.link_was[0], jz = link[2] - NETL.link_was[2];
    bool jumped = !NETL.have_link || jx * jx + jz * jz > LT_JUMP_R * LT_JUMP_R;
    memcpy(NETL.link_was, link, sizeof NETL.link_was), NETL.have_link = true;
    if (jumped) NETL.base = false, memset(NETL.seen, 0, sizeof NETL.seen), memset(NETL.mapw, 0, sizeof NETL.mapw), NETL.nprev = 0;
    if (!share) NETL.base = NETL.en_base = false, NETL.nen = 0;
    tlt_kills_run();
    tlt_poll();
    for (int i = 0; i < NETL.L.n; i++) {   // (LoK's on-load marked every entry "to make" (BotW's reads): the ones still here stay)
        LtEnt *e = &NETL.L.e[i];
        uint64_t a0 = 0;
        uint32_t i0 = 0;
        if (e->state == LTE_WAIT && tlt_sh_get(&TLT.sh, e->w.gid, &a0, &i0) && tlt_alive(a0, i0))
            e->actor = a0, e->id = i0, e->unit = 0, e->state = LTE_HERE, TLT.st.kept_alive++;
    }
    tlt_read_items(link);
    if (share) tlt_deaths(now);
    bool menu = TLT.menu_at && now - TLT.menu_at < LT_MENU_MS;
    for (int i = 0; i < NETL.nitem; i++) {
        LtItem *it = &NETL.item[i];
        if (lt_is_listed(it->actor, it->id)) continue;
        if (!it->hid) {
            if (share) tlt_dynamic(it, link, menu, now);
            continue;
        }
        int mi = lt_map_find(&NETL.M, it->hid);
        if (mi >= 0) {
            tlt_map_out(it, mi, link, now);
            continue;
        }
        if (!share || lt_d2(it->pos, link) > LT_MAP_R * LT_MAP_R) continue;
        int f = -1, fr = -1;
        for (int w = 0; w < LT_MAPW && f < 0; w++) {
            if (NETL.mapw[w].actor == it->actor && NETL.mapw[w].id == it->id) f = w;
            else if (fr < 0 && !NETL.mapw[w].actor) fr = w;
        }
        if (f < 0 && fr >= 0) {
            f = fr;
            NETL.mapw[f].actor = it->actor, NETL.mapw[f].hid = it->hid, NETL.mapw[f].id = it->id, NETL.mapw[f].unit = 0;
            snprintf(NETL.mapw[f].name, sizeof NETL.mapw[f].name, "%s", it->name);
        }
        if (f >= 0) memcpy(NETL.mapw[f].pos, it->pos, sizeof it->pos);
    }
    NETL.base = share;
    for (int w = 0; w < LT_MAPW; w++) {   // (the map items watched near Link: picked up here -> MAPTAKE)
        if (!NETL.mapw[w].actor) continue;
        bool alive = tlt_alive(NETL.mapw[w].actor, NETL.mapw[w].id);
        float d2 = lt_d2(NETL.mapw[w].pos, link);
        if (alive && d2 < (LT_MAP_R + 2) * (LT_MAP_R + 2)) continue;
        if (lt_map_picked(alive, false, d2, jumped)) {
            if (lt_map_add(&NETL.M, NETL.mapw[w].hid, NET.me, NETL.mapw[w].name) == 1) lt_q_map(NETL.mapw[w].hid, NETL.mapw[w].name);
            if (g_net_loot_log) LOG("[loot] map item %s hid=%08x picked up here: taken out in the others' worlds too", NETL.mapw[w].name, NETL.mapw[w].hid);
        }
        memset(&NETL.mapw[w], 0, sizeof NETL.mapw[w]);
    }
    // the list's actors here: ours and the copies we made; the ones to make (LoK lt_scan's list loop)
    for (int i = 0; i < NETL.L.n; i++) {
        LtEnt *e = &NETL.L.e[i];
        bool mine = lt_gid_origin(e->w.gid) == NET.me;
        float dl = lt_d2(e->here, link);
        if (e->state == LTE_GONE) {
            if (dl > LT_REMAKE_R * LT_REMAKE_R) e->state = LTE_WAIT, e->tries = 0, e->retry_at = 0, e->made_at = 0;
            continue;
        }
        if (e->state == LTE_ASKED) {   // (LoK's handle states: Tears' one request above; not ours any more = ask again)
            if (!TLT.asking || TLT.ask_gid != e->w.gid) e->state = LTE_WAIT;
            continue;
        }
        if (e->state == LTE_WAIT) {
            uint64_t a0 = 0;
            uint32_t i0 = 0;
            if (tlt_sh_get(&TLT.sh, e->w.gid, &a0, &i0) && tlt_alive(a0, i0)) {   // (LoK's on-load marked it: it is still here)
                e->actor = a0, e->id = i0, e->state = LTE_HERE, TLT.st.kept_alive++;
                continue;
            }
            if (TLT.asking || now < e->retry_at || dl > LT_MAKE_R * LT_MAKE_R) continue;
            float at[3];
            float yaw = tlt_place(&e->w, at);
            int r = TLT.create(e->w.name, at, yaw);
            TLT.st.asked++;
            if (r == 1) {
                e->state = LTE_ASKED, e->hix = -1;
                TLT.asking = true, TLT.ask_gid = e->w.gid, TLT.ask_at = now;
                memcpy(TLT.ask_pos, at, sizeof at);
                snprintf(TLT.ask_name, sizeof TLT.ask_name, "%s", e->w.name);
            } else if (r == -1) {
                e->retry_at = now + 300;   // (not now: the exe's guard; asked again soon)
                tlt_unstick(now);
            } else if (r == -4) {
                tlt_calls_off("the exe refused a create (TOTK_SORA_ITEM_CALLS=0)");
                return;
            } else {
                TLT.st.ask_no++;
                e->retry_at = now + 1000;
                if (r == -4 || ++e->tries >= LT_MAKE_TRIES)
                    e->state = LTE_GONE, NETL.st.make_fail++,
                    LOG("[loot] %s (gid %08x) could not be asked for (create %d%s): not made here", e->w.name, e->w.gid, r, r == -4 ? ": TOTK_SORA_ITEM_CALLS=0" : "");
            }
            continue;
        }
        bool alive = tlt_alive(e->actor, e->id);
        if (!alive && e->made_at && now - e->made_at < 1500 && e->tries < LT_MAKE_TRIES) {   // (lost as it was made: made again)
            e->tries++, e->state = LTE_WAIT, e->actor = 0, e->retry_at = now + 300, NETL.st.lost_made++;
            tlt_sh_del(&TLT.sh, e->w.gid);
            continue;
        }
        if (alive) {
            tlt_pos(e->actor, e->here);
            tlt_sh_set(&TLT.sh, e->w.gid, e->actor, e->id);
            continue;
        }
        int pk = lt_pick(false, false, lt_d2(e->here, link), jumped);
        tlt_sh_del(&TLT.sh, e->w.gid);
        if (pk == LTP_PICKED) {
            uint32_t gid = e->w.gid;
            if (g_net_loot_log) LOG("[loot] picked up here: %s (gid %08x, %s): gone for everyone", e->w.name, gid, mine ? "ours" : "a friend's");
            NETL.st.picked++;
            lt_q_take(gid);
            lt_take(&NETL.L, gid, NULL);
            i--;
        } else if (pk == LTP_GONE) {
            e->state = LTE_GONE, e->actor = 0, NETL.st.gone_here++;
            if (g_net_loot_log) LOG("[loot] gone here (%.0f m from Link: unloaded): %s (gid %08x) stays on the list for the others", sqrtf(dl), e->w.name, e->w.gid);
        }
    }
    tlt_sh_prune(&TLT.sh, &NETL.L);
    memcpy(NETL.prev, NETL.item, sizeof NETL.item[0] * (size_t)NETL.nitem), NETL.nprev = NETL.nitem;
}

// (TEST AID TOTK_SORA_TEST_LOOTSEEK) the seek's targets: the copies of friends' items made here (life 1 = never a "kill" by
// damage: the seek ends when it leaves the world = picked up)
static int tlt_seek_list(SoraTotkEnemy *l, int max, float radius) {
    float lk[3];
    int n = 0;
    if (!sora_totk_link_pos(lk)) return 0;
    for (int i = 0; i < NETL.L.n && n < max; i++) {
        const LtEnt *e = &NETL.L.e[i];
        if (e->state != LTE_HERE || !e->actor || lt_gid_origin(e->w.gid) == NET.me || !tlt_alive(e->actor, e->id)) continue;
        float d = sqrtf(lt_d2(e->here, lk));
        if (d > radius) continue;
        SoraTotkEnemy *o = &l[n++];
        memset(o, 0, sizeof *o);
        o->actor = e->actor, o->id = e->id, o->state = 4, o->dist = d, o->life = 1, o->max_life = 1;
        memcpy(o->pos, e->here, sizeof o->pos);
        snprintf(o->name, sizeof o->name, "%s", e->w.name);
    }
    return n;
}
// (TEST AID) TotK's "new item" window pauses the world: A once a second from the paused tick (up to 6), in-game inject only
// (s337 lab r1: after 2 A presses the world stayed held with GetWindow gone: s336 probe's recipe, A x3 then B x3, once a second
// while any screen but EnemyInfo_00 is open, for up to 12 s after the item window was first seen; the screens are logged)
static void tlt_test_getwindow(uint64_t now) {
    if (!TLT.test_seek || !TLT.inject_fn || !TLT.screens_fn || now < TLT.get_at + 1000 || TLT.get_presses >= 8) return;
    char scr[600];
    if (TLT.screens_fn(scr, sizeof scr) <= 0) return;
    bool gw = strstr(scr, "GetWindow") != NULL;
    if (gw && !TLT.get_first) TLT.get_first = now;
    if (!gw && (!TLT.get_first || now - TLT.get_first > 12000)) return;
    char rest[600];
    snprintf(rest, sizeof rest, "%s", scr);
    char *ei = strstr(rest, "EnemyInfo_00");
    if (ei) memset(ei, ' ', 12);
    bool other = false;
    for (char *c = rest; *c; c++) other |= *c != ' ';
    if (!gw && !other) return;
    uint64_t btn = TLT.get_presses < 3 ? 1 : 2;   // (A, then B)
    TLT.get_at = now, TLT.get_presses++;
    TLT.inject_fn(btn, 4);
    LOG("[loot] TEST AID: a screen holds the world after the item window (%s): %s pressed (in-game inject, %u)", scr, btn == 1 ? "A" : "B", TLT.get_presses);
}

// every update AND paused tick: a menu / screen (LoK's pause state -> NETL.menu_at), the load's end (LoK net_loot_tick's
// saw_loading -> net_loot_on_load). Key 0 = returns first.
static void tlt_light(uint64_t now) {
    if (!TLT.on) return;
    tlt_test_getwindow(now);
    unsigned wf = sora_totk_world_flags();
    if (wf & 4) TLT.menu_at = now ? now : 1;
    bool loading = NET.loading || (wf & 2);
    if (TLT.was_loading && !loading && g_net_loot) {
        net_loot_on_load();
        if (TLT.asking) tlt_cancel("a load ended while it was pending");   // (review337b F6)
    }
    TLT.was_loading = loading;
}

// after net_frame in every driven update (sora_totk_net.h tnet_frame): LoK net_loot_tick's work past its sw_api check
static void tlt_frame(bool world, const float p[3], uint64_t now) {
    if (!TLT.on) return;
    tlt_light(now);
    if (!g_net_loot) return;   // (LoK's live key: netloot 0 forgets its list itself)
    tlt_bind();
    if (!TLT.said_ready && world) {
        TLT.said_ready = true;
        LOG("[loot] Tears' look %s", TLT.exe_ok ? "ON: items + enemies + copies + removes + map take-outs through the exe's s337 calls"
                                     : TLT.calls_off ? "OFF: TOTK_SORA_ITEM_CALLS=0"
                                                     : "OFF: this totk.exe has no sora_totk_items / _actor_* exports (NEEDS EXE RELINK, s337 tloot)");
    }
    if (!TLT.exe_ok || !net_room_path()) {
        if (TLT.exe_ok && NET.on && !TLT.said_room) TLT.said_room = true, LOG("[loot] rooms only (a UDP room with a room key): nothing shared");
        return;
    }
    for (int k = 0; k < NET_MAX_PEERS; k++) {   // (someone new in a slot: our list goes out to him)
        uint64_t j = NET.slot[k].used ? NET.slot[k].joined_ms + 1 : 0;
        if (j != NETL.joined[k]) NETL.join_due = NETL.join_due || j, NETL.joined[k] = j;
    }
    if (NETL.moons_fn && now >= NETL.next_moon) {   // (LoK's Blood Moon rule: the session's taken map items come back by the game's rules)
        NETL.next_moon = now + 2000;
        int m = NETL.moons_fn();
        if (m >= 0) {
            if (NETL.moons_known && m > NETL.moons && NETL.M.n) LOG("[loot] Blood Moon here: %d taken map items forgotten", NETL.M.n), NETL.st.moon_clr++, memset(&NETL.M, 0, sizeof NETL.M);
            NETL.moons = m, NETL.moons_known = true;
        }
    }
    bool share = lt_anyone();
    if (share && NETL.join_due) NETL.join_due = false, lt_join_send();
    if (share && NETL.state_due) NETL.state_due = false, lt_send_state(true, false);
    {
        LtEnt old[8];
        int x = lt_expire(&NETL.L, now, old, 8);
        NETL.st.expired += (uint32_t)x;
    }
    bool work = share || NETL.L.n || NETL.M.n || NETL.nkillq || TLT.asking;
    bool menu = (sora_totk_world_flags() & 4) != 0;
    if (!work || !world || !p || !g_tnet_drove || NET.loading || now < NETL.next_scan) { lt_flush(); return; }
    if (menu) { NETL.st.paused++; TLT.st.menus++; lt_flush(); return; }
    NETL.next_scan = now + LT_SCAN_MS;
    LARGE_INTEGER t0, t1, fq;
    QueryPerformanceCounter(&t0);
    tlt_scan(p, now, share);
    QueryPerformanceCounter(&t1);
    QueryPerformanceFrequency(&fq);
    uint32_t us = fq.QuadPart > 0 ? (uint32_t)((t1.QuadPart - t0.QuadPart) * 1000000 / fq.QuadPart) : 0;
    NETL.cost_last = us, NETL.cost_max = us > NETL.cost_max ? us : NETL.cost_max, NETL.cost_sum += us, NETL.cost_n++;
    lt_flush();
}

static void tlt_stats_txt(char *out, int n) {
    snprintf(out, (size_t)n, "loot (TOTK_SORA_NET_LOOT %d, netloot %d): list %d, map %d, friends sharing %d; deaths own %u friend %u old %u kept %u; "
             "ours %u, dups removed %u (deletes %u), left %u; copies asked %u (no %u) made %u (failed %u, orphans %u, still here after a load %u); "
             "picked %u, takes in %u (hit %u, removed here %u), map out %u in %u (no-respawn %u, taken out %u, failed %u); pouch kept %u, dups waiting for his copy %u, creates given up %u, map weapons at Link kept %u, "
             "delete fails %u; looks %u (menu %u), a look %u us (max %u)",
             TLT.on, (int)g_net_loot, NETL.L.n, NETL.M.n, lt_sharing(), NETL.st.deaths[0], NETL.st.deaths[1], NETL.st.deaths[2], NETL.st.kept, NETL.st.ours,
             NETL.st.dups, TLT.st.del_dup, NETL.st.left, TLT.st.asked, TLT.st.ask_no, TLT.st.made, TLT.st.made_fail, TLT.st.orphans, TLT.st.kept_alive,
             NETL.st.picked, NETL.st.take_rx, NETL.st.take_hit, TLT.st.del_take, NETL.st.map_tx, NETL.st.map_rx, TLT.st.map_norsp, TLT.st.map_out,
             TLT.st.map_fail, TLT.st.pouch, TLT.st.dup_wait, TLT.st.cancels, TLT.st.map_weapon_kept, TLT.st.del_fail, TLT.st.looks, TLT.st.menus, NETL.cost_last, NETL.cost_max);
}

static void tlt_init(void) {   // (sora_totk_net.h tnet_frame's first call)
    TLT.on = tlt_on_from(sora_totk_cfg("TOTK_SORA_NET_LOOT"));
    LOG("[tnet] loot %s (TOTK_SORA_NET_LOOT, default %d)", TLT.on
        ? "on: LoK's shared loot with Tears' look: a kill's drops are the killer's (the others remove theirs and get a copy of his), "
          "picked up = gone for everyone, a map item picked up is taken out in every world (TotK's no-respawn); a Blood Moon forgets "
          "the taken map items (LoK); NOT shared: what falls near Link (Tears cannot read Link's hands yet) and crate drops. "
          "(LoK's own \"[loot] netloot 1: ... no sw_api\" line is its BotW look: this one replaces it)"
        : "off: nothing read, sent, made or removed here (as before)", TLT_DEFAULT);
    const char *e = sora_totk_cfg("TOTK_SORA_TEST_LOOTSEEK");
    if (TLT.on && e && *e == '1') {
        HMODULE x = GetModuleHandleA(NULL);
        TLT.inject_fn = (void (*)(uint64_t, int))(void *)GetProcAddress(x, "sora_totk_inject");
        TLT.screens_fn = (int (*)(char *, int))(void *)GetProcAddress(x, "sora_totk_screens");
        TLT.test_seek = true;
        g_sk_list = tlt_seek_list;
        LOG("[loot] TEST AID TOTK_SORA_TEST_LOOTSEEK=1: the seek walks to the copies of friends' items made here and presses its button; "
            "TotK's item window closed with A (%s)", TLT.inject_fn && TLT.screens_fn ? "inject + screens found" : "NO inject / screens: the window stays");
    }
}
#endif
