// Sora in TotK (Tears of the Keyblade), s336 tobjs (Duet D5 feature 5 part A, steps A1-A6): shared broken world objects. A
// crate / pot / ore / sign, a standing tree or a placed log a friend breaks is broken in your world too. CO-OP driver only
// (SORA_TOTK_NET), net key TOTK_SORA_NET. Report D:/SoraBotW/recon/s336/S336_HELPER_TOBJS.md.
//
// Legend of Kairi's DLL side (sw-a41 runtime/sora_net_objs.h "netobjs ... breaks", vendored unedited) runs AS-IS for everything
// that is not a BotW read: the room's broken list (NOB.world, LoK's NoWorld: 2048 entries), the NET_OBJEV wire (op BREAK / TOLD,
// kind 1 breakable / 2 tree, u32 id, place, a tree's fall), its receive (net_objs_recv: a friend's BREAK / TOLD goes on the list),
// its re-tells (A6: LoK's late-joiner catch-up no_told_catchup on the reliable path, else nw_rotate's one entry every 1.5 s),
// the room's end (the list forgotten), and LoK's live keys netobjs (LoK default 1) / netobjslog through TOTK_SORA_NET_SET.
// What it cannot do in Tears is read BotW (its exe lists linkpos_breakables / _trees / _trunks, BotW's HashId at actor +0x7c8,
// its proc-unit liveness): those binds find nothing here, so its own scan sees no object and applies nothing. This file is
// that BotW part for Tears, LoK's no_breaks_scan / no_near_see / no_apply with TotK's calls:
//   the objects  the exe's sora_totk_objects (Life actors within TOB_RADIUS 40 m of Link, nearest first) matched by name to the
//                installer's world-object table (sora_totk_world.h WO.t: 'b' breakables, 't' standing trees, 'k' placed trunks)
//   the id       TotK's placement Hash [[actor+0x370]+0x88] (u64; sora_totk_netedmg.h te_hid_read's read, VERIFIED static there:
//                the same field the game's own SignalFireWood code compares with Banc Hashes) folded to LoK's u32 (tob_fold =
//                te_fold). Hash 0 / all-ones = a spawned object (a felled tree's trunk: all-ones, s336 lab r1): local only (LoK: HashId 0 / 0xFFFFFFFF).
//   A3 our break one watched (listed by an earlier scan) that went (sora_totk_enemy_life refuses its (actor, id): deleted or
//                dying) with our Link within 15 m of it and moved < 10 m since it was listed (LoK no_broke); a tree also needs
//                a fresh trunk (first seen < 4 s ago) at its foot (tob_trunk_at_foot, GUESS geometry: TotK's trunk stands at
//                the log's middle), judged up to 1.5 s after it went (TOB_TREE_WAIT_MS). New on the list = told once
//                (LoK no_tell NOE_BREAK, the reliable path) with the trunk's fall.
//   A4 his break on the list (LoK net_objs_recv put it there) and one of ours with that id within 5 m of his place, standing:
//                broken here with TotK's own damage path (the queued hit sora_totk_hit2, the object woken first: sora_totk_world.h
//                wo_hit2), at once when listed, again every 1 s while it still stands (LoK NO_ENFORCE_MS), or when it loads /
//                comes within 40 m later. A breakable = its whole life as one SmallWeapon / LargeWeapon hit (the type whose
//                TotK rate carries it, wo_brk_hit_dmg; TOTK_SORA_BRK_HIT2=0 or no rate: LoK's life write, sora_totk_damage);
//                LoK: linkpos_break_hit = life to 0, BotW breaks it with its drops and effects.
//   A5 trees + trunks (and signs: TotK's rule NullifyDamageOutsideSettings) through TotK's cut damage: one queued hit of
//                their whole life with the DamageAttributes of a sword cut (Sharp | Sweep | TreeCut, as sora_totk_world.h's blade);
//                a tree from his fall direction (LoK linkpos_tree_hit dx dz; none sent = away from our Link), so TotK fells it
//                the same way (GUESS: the hit's direction sets TotK's fall, as Sora's own blade's "fall away from Sora").
//   A6 the late joiner's re-tell is LoK's own (above). A Blood Moon: nothing, as LoK's netobjs (its list is kept for the room's
//                life; LoK clears it only when the room ends). FINDING (s336, not fixed: Tears = LoK): an object the Blood Moon
//                brings back is on the list still and is broken again here when it comes near (LoK BotW the same).
// Not ported (no Tears twin yet): LoK's moves (objects pushed / carried the same in every world), the "it broke while we
// followed his" rule (with the moves), the loot hush: an object broken here for a friend drops its own items here, so each break
// gives every player the drops (no shared loot in Tears yet; accepted at key 0, s336 brief). Explosive barrels and hit switches
// are not shared (LoK's breakables list has neither).
// Keys:
//   TOTK_SORA_NET_OBJS=0|1 (start-time; default TOB_DEFAULT 1 since the s336 lab PASS, sora_totk_netobjs_core.h): 0 = this file does nothing (no list
//     call, no read, nothing told, nothing filtered): exactly the driver before. LoK's netobjs 0 (TOTK_SORA_NET_SET) stops it too.
//   LoK's netobjslog 1 (TOTK_SORA_NET_SET=netobjslog=1): LoK's lines per break here / his applied / wrong place / list full, + one
//     on the room's end. TOTK_SORA_NETLOG=1: a "[tnet] 1 s objs" totals line every second.
// Host test: netobjs_test.c (the pure part).
#pragma once
#ifdef SORA_TOTK_NET
#include "sora_totk_netobjs_core.h"

static struct {
    int on;                  // TOTK_SORA_NET_OBJS
    bool said_ready, room;
    uint64_t scan_at;
    TobWatchList L;
    struct { unsigned scans, told, full, applied, refused; } st;
} TOB;

// TotK's placement Hash of an actor (te_hid_read's read through the exe's checked reader), 0 = none
static uint64_t tob_hash_read(uint64_t actor) {
    uint64_t p = 0, h = 0;
    if (!WO.mem || WO.mem(actor + 0x370, &p, 8) != 1 || !p || WO.mem(p + 0x88, &h, 8) != 1) return 0;
    return h;
}

// A4 / A5: break our copy of one on the room's list (LoK no_apply)
static void tob_apply(TobWatch *e, const SoraTotkEnemy *o, const WoRow *r, const NwEnt *w, const float L[3], const char *why) {
    int32_t life = o->life > 0 ? o->life : 1;
    float dir[3], p[3] = {o->pos[0], o->pos[1] + 0.5f, o->pos[2]};
    int res, dmg, ty = WO_TYPE_SMALL;
    const char *how;
    if (r->kind == 't') {   // (LoK linkpos_tree_hit with his fall; (0, 0) = away from our Sora)
        float dx = w->dir[0] / 127.f, dz = w->dir[1] / 127.f;
        if (!w->dir[0] && !w->dir[1]) dx = o->pos[0] - L[0], dz = o->pos[2] - L[2];
        float l = sqrtf(dx * dx + dz * dz);
        if (l < 1e-3f) dx = 0, dz = 1, l = 1;
        dir[0] = dx / l, dir[1] = 0, dir[2] = dz / l;
        p[0] = o->pos[0] - dir[0] * WO.tree_r, p[1] = o->pos[1] + 1.0f, p[2] = o->pos[2] - dir[2] * WO.tree_r;   // (wo_blade's spot)
        dmg = wo_whole_dmg(life, r->rate[WR_SMALL]);
        res = wo_hit2(o->actor, o->id, dmg, WO_TYPE_SMALL, 1, WO_ATTR_CUT, 0, p, dir) == 1 ? 0 : -1;
        how = "a cut through TotK's damage path, his fall";
    } else if (r->kind == 'k' || r->nullify) {
        wo_dir(L, o->pos, 0, dir);
        dmg = wo_whole_dmg(life, r->rate[WR_SMALL]);
        res = wo_hit2(o->actor, o->id, dmg, WO_TYPE_SMALL, 1, WO_ATTR_CUT, 0, p, dir) == 1 ? 0 : -1;
        how = "a cut through TotK's damage path";
    } else {
        wo_dir(L, o->pos, 0, dir);
        dmg = WO.brk_hit2 ? wo_brk_hit_dmg(r->rate[WR_SMALL], r->rate[WR_LARGE], true, life, &ty) : 0;
        if (dmg > 0 && wo_hit2(o->actor, o->id, dmg, ty, 1, 0, 0, p, dir) == 1) res = 0, how = "its whole life through TotK's damage path";
        else {
            wo_wake_if(o->actor, o->id);
            res = sora_totk_damage(o->actor, o->id, life), dmg = life, how = "a life write";
        }
    }
    NOB.st.applied++, TOB.st.applied++;
    if (res < 0) TOB.st.refused++;
    if (g_net_objs_log)
        LOG("[net] objs: %s %#x broken here too (%s): life %d -> %d (%s, %d damage)%s", o->name, e->h, why, life, res < 0 ? life : 0, how,
            dmg, res < 0 ? " (REFUSED by the exe)" : "");
}

// A3 + A4: one look at the objects near our Link (LoK no_breaks_scan)
static void tob_scan(const float L[3], uint64_t now) {
    static SoraTotkEnemy l[TOB_LIST_N];
    struct { float pos[3], ax[3]; bool axok; } fresh[16];
    int nf = 0, n = WO.objects(l, TOB_LIST_N, TOB_RADIUS);
    double t = sora_totk_world_s();
    TOB.st.scans++;
    for (int i = 0; i < TOB.L.n; i++) TOB.L.w[i].seen_now = false;
    for (int i = 0; i < n; i++) {
        const WoRow *r = wo_find(WO.t, WO.n, l[i].name);
        if (!r || !tob_wire_kind(r->kind)) continue;
        if (r->kind == 'k' && nf < 16) {   // (LoK linkpos_trunks: a trunk's age = since this driver first listed it)
            double age = wo_trunk_age(&l[i], t);
            if (age >= 0 && age * 1000.0 < NO_TRUNK_FRESH) {
                memcpy(fresh[nf].pos, l[i].pos, sizeof fresh[nf].pos);
                fresh[nf].axok = wo_trunk_axis(&l[i], fresh[nf].ax) != 0;
                nf++;
            }
        }
        TobWatch *e = tob_see(&TOB.L, l[i].actor, l[i].id, tob_hash_read(l[i].actor), r->kind, l[i].pos, l[i].life, l[i].name, L, now);
        if (!e) { TOB.st.full++; continue; }
        if (!e->h) continue;   // (spawned: local only)
        if (l[i].life <= 0) continue;   // (already broken / breaking here)
        bool again = e->enforce_ms != 0;
        int wi = tob_due(e, &NOB.world, now);
        if (wi == -2) {
            NOB.st.wrong_pos++;
            if (g_net_objs_log) LOG("[net] objs: %s %#x is %.1f m from where his stood: not it, left alone", e->name, e->h,
                                    tob_d3(e->pos, NOB.world.e[nw_find(&NOB.world, e->h)].pos));
        } else if (wi >= 0) {
            if (again) NOB.st.enforced++;
            tob_apply(e, &l[i], r, &NOB.world.e[wi], L, again ? "again: it still stands" : "on the room's list, near now");
        }
    }
    for (int i = 0; i < TOB.L.n; i++) {   // (the watched ones not listed now: gone = a break here? LoK's rule)
        TobWatch *e = &TOB.L.w[i];
        if (e->seen_now) continue;
        if (tob_seen_again(&TOB.L, e)) {   // (the same object as a new actor: forget the old one, no break)
            TOB.L.w[i--] = TOB.L.w[--TOB.L.n];
            continue;
        }
        bool alive = sora_totk_enemy_life(e->actor, e->id, NULL, NULL) == 1;
        if (alive && now - e->seen_ms <= TOB_FORGET_MS) continue;   // (not listed now: out of 40 m / the list's 128; watched a while)
        if (!alive && e->h) {
            bool trunk = false;
            float fall[2] = {0, 0};
            for (int j = 0; j < nf && e->kind == 't' && !trunk; j++) trunk = tob_trunk_at_foot(e->pos, fresh[j].pos, fresh[j].ax, fresh[j].axok, fall);
            if (!tob_judge_now(e, trunk, now)) continue;   // (a tree: its trunk may show up a scan later)
            float dl = tob_d3(L, e->pos), tv = tob_d3(L, e->link_at);
            if (no_broke(NET.loading, e->kind == 't', dl, tv, trunk)) {
                NwEnt w = {.h = e->h, .kind = (uint8_t)tob_wire_kind(e->kind), .pos = {e->pos[0], e->pos[1], e->pos[2]}};
                no_dir_enc(fall[0], fall[1], w.dir);
                int added = nw_add(&NOB.world, &w, now);
                if (added == 1) {
                    NOB.st.broke_here++, TOB.st.told++;
                    no_tell(NOE_BREAK, &w);
                }
                if (g_net_objs_log && added == 1)
                    LOG("[net] objs: %s %#x (Hash %016llx) broke here (%.1f m from Link%s): told the room", e->name, e->h,
                        (unsigned long long)e->full, dl, e->kind == 't' ? ", its trunk at its foot" : "");
                else if (g_net_objs_log && added < 0) LOG("[net] objs: %s %#x broke here: the room's list is FULL (%d)", e->name, e->h, NW_MAX);
            } else if (g_net_objs_log)
                LOG("[net] objs: %s %#x went, not a break here (%.1f m from Link, Link went %.1f m%s)", e->name, e->h, dl, tv,
                    e->kind == 't' && !trunk ? ", no fresh trunk at its foot" : "");
        }
        TOB.L.w[i--] = TOB.L.w[--TOB.L.n];
    }
}

// every update AND paused tick: the room's end (LoK net_objs_frame forgot its list: our watched objects with it), and a load
// (LoK: NOB.nnr = 0, "a load replaces BotW's actors"; review336n O1a: a save load / Continue beside crates must tell nothing).
// It runs in the paused tick too: a load may have no player update. Key 0 = returns first.
static void tob_light(uint64_t now) {
    static bool was_loading;
    (void)now;
    if (!TOB.on) return;
    if (TOB.room && !NOB.room) {
        TOB.L.n = 0;
        if (g_net_objs_log) LOG("[net] objs: the room ended: watched objects forgotten");
    }
    TOB.room = NOB.room;
    bool loading = NET.loading || (sora_totk_world_flags() & 2);
    if (loading && TOB.L.n) TOB.L.n = 0;
    if (loading && !was_loading && g_net_objs_log && NOB.room) LOG("[net] objs: a load: watched objects forgotten");
    was_loading = loading;
}

// after net_frame in every driven update (sora_totk_net.h tnet_frame); world = Link in the world, no load fade
static void tob_frame(bool world, const float p[3], uint64_t now) {
    if (!TOB.on) return;
    tob_light(now);
    bool ok = WO.ready && WO.objects && WO.hit2 && WO.mem;
    if (!TOB.said_ready && world) {   // (s336 lab: judged once Link is in the world; the table loads after the first tick)
        TOB.said_ready = true;
        if (!ok) LOG("[net] objs: Tears' scan OFF: %s", !WO.ready ? "no world-object table / an exe before s323 worldobj (sora_totk_world.h)"
                                                           : "this totk.exe has no sora_totk_mem_read");
    }
    if (!ok || !g_net_objs || !NOB.room || !world || !g_tnet_drove || NET.loading || !p || now < TOB.scan_at) return;   // (g_tnet_drove: LoK's net_frame clears NET.driven)
    TOB.scan_at = now + TOB_SCAN_MS;
    tob_scan(p, now);
}

static void tob_stats_txt(char *out, int n) {
    snprintf(out, (size_t)n, "objs (TOTK_SORA_NET_OBJS %d, netobjs %d): watched %d, room list %d, told %u (LoK broke_here %u), applied %u "
             "(refused %u, again %u, wrong place %u), friends' breaks in %u, list full %u",
             TOB.on, g_net_objs, TOB.L.n, NOB.world.n, TOB.st.told, NOB.st.broke_here, TOB.st.applied, TOB.st.refused, NOB.st.enforced,
             NOB.st.wrong_pos, NOB.st.rx_ev, TOB.st.full);
}

static void tob_init(void) {   // (sora_totk_net.h tnet_frame's first call)
    TOB.on = tob_on_from(sora_totk_cfg("TOTK_SORA_NET_OBJS"));
    LOG("[tnet] objs %s (TOTK_SORA_NET_OBJS, default %d)", TOB.on
        ? "on: a crate / pot / ore / sign, tree or placed log broken near Link goes to the friends (LoK NET_OBJEV), theirs break here "
          "through TotK's damage path (now, or when it comes within 40 m); the list lasts the room (LoK: a Blood Moon does not clear it); drops are NOT shared "
          "(each player gets them)"
        : "off: nothing read, told or broken here (as before)", TOB_DEFAULT);
}
#endif
