// Sora in TotK (Tears of the Keyblade), co-op STAGE 3 part 1 (s324 tcoop03, plan D:/SoraBotW/recon/s324/S324_HELPER_TCOOPPLAN.md
// rows H1 / H4 / H6): shared enemy HP, kills that stay dead, shared EXP. CO-OP driver only (SORA_TOTK_NET), net key TOTK_SORA_NET.
//
// Legend of Kairi's DLL side runs AS-IS (sw-a41 runtime/sora_net_edmg.h: the NET_EDMG packets, the repeat queue, the de-dupe;
// sora_net_kills.h: the kill list + catch-up; sora_sharexp.h: the noted rows). LoK's EXE side (Savage Wind linkpos.c: the capture
// ring at applyDamage, linkpos_edmg_take / _apply / _stats / _reset) has no TotK hook to copy, so this file is that exe side for
// Tears, in the driver, with LoK's own pure parts (linkpos_edmg.h: the pending map, the ride queue, edmg_remote_amount,
// edmg_apply_plan) and the same export names: sora_totk_netcore.h answers LoK's GetProcAddress("linkpos_edmg_*") with these.
//   enemy id (LoK actor_hid = BotW's map HashId at [[actor+0x7c8]+0x58]): TotK's placed-object instance Hash, u64, at
//     [[actor+0x370]+0x88]. VERIFIED static (s324 tcoop03): the AI query QueryGenericGetInstanceId (node vtable main+0x386e350,
//     calc main+0xfc1f5c) reads [[ [..] +0x370]+0x88]; 14 more game functions read [[[comp+0x18]+0x370]+0x88] (comp+0x18 = the
//     owning actor); main+0x1b2fa24 compares it with 11 constants and all 11 are Hashes of SignalFireWood actors in the romfs
//     Banc files. Folded to LoK's u32 wire id as lo ^ hi (0 -> 1): 0 collisions among the 8926 placed Enemy_ actors of TotK
//     1.4.3's Banc (458 among all 2,006,045 placed actors: never two enemies). No +0x370 object / Hash 0 = hid 0 = a spawned
//     enemy: local only, as LoK's hid 0.
//   capture (LoK dmg_apply_hook): once per driver update (after the update, sora_totk_net.h tnet_frame) the loaded enemies'
//     life (sora_totk_enemies, every distance); a drop since the last update = a capture {hid, dealt = drop - echo, before,
//     after, kill = after <= 0, f54, f40, name}. Tears' f54 = the TotK hit intensity of the last hit queued on it (1 Weak ..
//     4 Smash, LoK: BotW's reaction strength, "highest wins" keeps its sense), f40 = its element in LoK's numbers (1 fire, 2 ice,
//     3 electric) from the TotK AttackType (10 / 11 / 12): sora_totk_netfx.h's sora_totk_hit wrapper notes them; a drop with no
//     note of ours (Link's sword, a bomb, a fall) goes as intensity 1, no element (GUESS, LoK: DMG_F54_SMALL).
//   ride (LoK edmg_queue_remote + dmg_add_common's remote part): a friend's hit / kill queued here goes in at the next update
//     through the exe's hit queue (sora_totk_hit: TotK's own damage path, its reaction and its death), amount =
//     edmg_remote_amount(life now, ...) (a kill = at least its life), noted in the echo guard so the capture never sends it back.
//     A sleeping actor is woken first (sora_totk_wake, plan H7). Element -> AttackType 10 / 11 / 12, else 2 SmallWeapon.
//   apply (LoK linkpos_edmg_apply): the row of that hid seen in the last TE_SEEN frames -> edmg_apply_plan: queued / pending
//     (not loaded here: the pending map, applied when it shows up alive) / ignored (dead here).
//   kills (LoK sora.c sora_kills_loaded + sora_world_open): the loaded enemies with an id and life > 0; "open world" = Link in
//     the world, no load, and (s324 tcoop03b) the MainField scene with no shrine loaded (sora_totk_networld.h). The list is
//     cleared by a Blood Moon (s324 tcoop03b: NETK.moons_fn = sora_totk_networld.h's count), a save load (sora_totk_levels.h
//     TL_LOAD_HOOK) or `killsclear`.
//   shared EXP (LoK sora_levels.h sl_died_shared): an enemy whose life reached 0 here that Sora has no credit row for, with a
//     fresh sharexp row (a friend's kill within 50 m of him) pays the full kill (sora_totk_levels.h tl_gain: EXP, Drive, orbs).
// Frames = LoK's game frames: world seconds x 60 (Tears updates at 30 fps = 2 frames each). Differences from LoK, all because
// a Tears hit lands one update after it is queued and the capture sees it one update later again: TE_SEEN 6 frames (LoK 3),
// the echo guard and the f54 note keep TE_ECHO frames (LoK 2 / 1).
// Every line keeps LoK's text ("[linkpos] edmg cap / apply / reset", "[linkpos] enemy id", "[linkpos] damage ... (remote part)").
//   TOTK_SORA_NET_EDMGLOG=1 (start env) = LoK's SAVAGEWIND_LINK_EDMG_LOG: the [linkpos] lines (the DLL side's [net] edmg tx / rx
//   lines are LoK's live key edmglog: TOTK_SORA_NET_SET=edmglog=1, sora_totk_net.h).
#pragma once
#ifdef SORA_TOTK_NET
#include "linkpos_edmg.h"   // (LoK's pure exe-side parts, AS-IS through -I: pending map, ride queue, remote amount, plan)
#include "sora_totk_netedmg_core.h"   // (the Tears parts: id fold, f54 / f40 <-> TotK, the echo guard's window; host-tested)

#define TE_ROWS 128     // enemies known (LoK ENEMY_MAX's role)
#define TE_LIST 64      // enemies read per update (nearest first)
#define TE_SEEN 6       // frames a row counts as loaded here (LoK g_vel_frame_id - seen <= 3)
#define TE_FORGET 1800  // frames a row not seen is kept (30 s)
#define TE_RIDE_N 16    // ride queue (LoK DMG_QUEUE)
#define TE_CAP_N 32     // capture ring (LoK EDMG_Q)

typedef struct {
    uint64_t actor, hash, seen, hit_frame;
    uint32_t id, hid;
    int32_t life, max_life;
    int32_t f54, f40;   // the last hit of ours queued on it (sora_totk_netfx.h tnet_hit_g)
    bool used, life_ok;
    float pos[3];
    char name[48];
} TeRow;

static struct {
    bool on_said, world;
    int log;   // TOTK_SORA_NET_EDMGLOG
    double t_last;
    double frame_f;
    uint64_t frame;
    int (*rd)(uint64_t a, void *out, uint32_t n);   // the exe's sora_totk_mem_read (checked reads)
    int (*hit)(uint64_t, uint32_t, int, int, int, const float *, const float *);   // the exe's sora_totk_hit (the real one)
    int (*wake)(uint64_t, uint32_t);   // the exe's sora_totk_wake (s324; NULL in an older exe)
    TeRow r[TE_ROWS];
    NetExEdmg cap[TE_CAP_N];
    int ncap;
    EdmgEchoTab echo;
    EdmgPendTab pend;
    EdmgQEnt q[TE_RIDE_N];
    int nq;
    TeSxCap sx_cap[NET_MAX_PEERS];   // (s336 sxnear, J3 #3) shared EXP payouts left per friend's slot (te_sx_cap_take)
    struct { uint64_t cap, lost, local_only, applied, queued, pending, ignored, rides, ride_dead, echo_sub, pend_hit, queue_full, ride_expired,
             ids, noid, died, sx_paid, woke;
             uint64_t sx_far, sx_capped; } st;   // (s336 sxnear) a noted kill not paid: the enemy died far from us here / over the friend's cap
} TE;
// (s332 tfirefar, sora_totk_netfarkill.h with TOTK_SORA_NET_FARKILL=1; NULL = as before) a kill ride went into the exe's hit queue
static void (*g_te_kill_ride)(const TeRow *w, int f40, int intensity);
// (s333 tfirefar3, review 333A S3) farkill: true = a kill-only ride (killsync's re-send) waits, because a kill hit for this
// enemy (the friend's ride, an earlier re-send or farkill's force) may still be delivered by the exe. NULL = key off.
static bool (*g_te_kill_hold)(const TeRow *w);
// (s334 tcoopflip3) TEST ONLY (sora_totk_netfarkill.h, env TOTK_SORA_TEST_FKDROP=1 with farkill on; never a player key): true =
// this kill ride is not handed to the exe, as if the exe had dropped it stale, so farkill's force runs live. NULL = as before.
static bool (*g_te_kill_drop)(const TeRow *w);

static TeRow *te_row_by_actor(uint64_t actor, uint32_t id) {
    for (int i = 0; i < TE_ROWS; i++)
        if (TE.r[i].used && TE.r[i].actor == actor && TE.r[i].id == id) return &TE.r[i];
    return NULL;
}
// the row of hid seen most recently, within TE_SEEN frames; NULL = not loaded here
static TeRow *te_row_by_hid(uint32_t hid) {
    TeRow *best = NULL;
    for (int i = 0; i < TE_ROWS; i++) {
        TeRow *w = &TE.r[i];
        if (w->used && w->hid == hid && TE.frame - w->seen <= TE_SEEN && (!best || w->seen > best->seen)) best = w;
    }
    return best;
}

static uint32_t te_hid_read(uint64_t actor, uint64_t *full) {
    uint64_t p = 0, h = 0;
    *full = 0;
    if (!TE.rd || !TE.rd(actor + 0x370, &p, 8) || !p || !TE.rd(p + 0x88, &h, 8)) return 0;
    *full = h;
    return te_fold(h);
}

// ---- the "exe" exports (LoK linkpos.c names; looked up by LoK's DLL side through sora_totk_netcore.h tnet_exe_gpa)
static int te_edmg_take(NetExEdmg *out, int max, int size) {
    if (size != (int)sizeof(NetExEdmg) || !out || max <= 0) return -1;
    int n = TE.ncap < max ? TE.ncap : max;
    memcpy(out, TE.cap, sizeof *TE.cap * (size_t)n);
    memmove(TE.cap, TE.cap + n, sizeof *TE.cap * (size_t)(TE.ncap - n));
    TE.ncap -= n;
    return n;
}
// LoK edmg_queue_remote: 0 = the ride queue is full
static int te_queue_remote(uint64_t actor, uint32_t hid, int32_t dealt, int f54, int f40, int kill) {
    int i;
    for (i = 0; i < TE.nq && TE.q[i].actor != actor; i++) {}
    if (i == TE.nq) {
        if (TE.nq == TE_RIDE_N) return 0;
        memset(&TE.q[TE.nq], 0, sizeof TE.q[0]);
        TE.q[TE.nq].actor = actor, TE.q[TE.nq].f54 = EDMG_RIDE_F54_NONE, TE.nq++;
    }
    if (!TE.q[i].rn && !TE.q[i].rkill) TE.q[i].rframe = TE.frame;
    TE.q[i].rhid = hid;
    if (dealt > 0) TE.q[i].rn = TE.q[i].rn + dealt > EDMG_DMG_CAP ? EDMG_DMG_CAP : TE.q[i].rn + dealt;
    TE.q[i].rkill |= kill ? 1 : 0;
    edmg_f54_merge(&TE.q[i].f54, &TE.q[i].f40, f54, f40);
    return 1;
}
// LoK linkpos_edmg_apply: EDMG_QUEUED / EDMG_PENDING / EDMG_IGNORED, -1 = hid 0
static int te_edmg_apply(uint32_t hid, int dealt, int after, int f54, int f40, int kill) {
    (void)after;
    if (!hid) return -1;
    if (f54 < 1 || f54 > 4) f54 = 1;   // (Tears: the TotK intensity; LoK: f54 <= 0 || > 100 -> DMG_F54_SMALL)
    if (f40 < 0 || f40 > 5) f40 = 0;
    if (dealt < 0) dealt = 0;
    TeRow *w = te_row_by_hid(hid);
    int32_t life = w ? (w->life_ok ? (w->life < 0 ? 0 : w->life) : -1) : 0;
    int plan = edmg_apply_plan(w != NULL, life, 0, dealt, kill);
    if (plan == EDMG_QUEUED && !te_queue_remote(w->actor, hid, dealt, f54, f40, kill)) plan = EDMG_PENDING, TE.st.queue_full++;
    if (plan == EDMG_PENDING) edmg_pend_expire(&TE.pend, TE.frame), edmg_pend_add(&TE.pend, hid, dealt, f54, f40, kill, TE.frame);
    TE.st.applied++;
    if (plan == EDMG_QUEUED) TE.st.queued++;
    else if (plan == EDMG_PENDING) TE.st.pending++;
    else TE.st.ignored++;
    if (TE.log)
        LOG("[linkpos] edmg apply hid=%08x dealt=%d after=%d kill=%d f54=%d f40=%d -> %s (life %d state 0)", hid, dealt, after, kill, f54, f40,
            plan == EDMG_QUEUED ? "queued" : plan == EDMG_PENDING ? "pending (not loaded)" : "ignored (dead / deleting)", life);
    return plan;
}
static int te_edmg_reset(int *kills) {
    int n = TE.pend.n, k = 0;
    for (int i = 0; i < TE.pend.n; i++) k += TE.pend.e[i].kill;
    int q = TE.nq;
    TE.ncap = 0, TE.nq = 0;
    memset(&TE.echo, 0, sizeof TE.echo), memset(&TE.pend, 0, sizeof TE.pend);
    if (kills) *kills = k;
    LOG("[linkpos] edmg reset (save loaded): dropped %d pending (%d kills), %d queued", n, k, q);
    return n;
}
static int te_edmg_stats(uint64_t *out, int n) {
    if (!out || n <= 0) return -1;
    int pk = 0;
    for (int i = 0; i < TE.pend.n; i++) pk += TE.pend.e[i].kill;
    uint64_t v[] = {TE.st.applied, TE.st.queued, TE.st.pending, TE.st.ignored, TE.st.rides, TE.st.ride_dead, TE.st.echo_sub, TE.st.pend_hit,
                    TE.st.queue_full, TE.st.ride_expired, TE.st.cap, TE.st.lost, TE.st.local_only, (uint64_t)TE.pend.n, (uint64_t)pk,
                    TE.pend.evicted, TE.pend.expired};
    int k = (int)(sizeof v / sizeof *v);
    if (k > n) k = n;
    memcpy(out, v, sizeof *v * (size_t)k);
    return k;
}
static FARPROC tes_exe_fn(const char *n);   // (s324 tcoop03c: sora_totk_netesync.h, LoK's linkpos_esync_* names)
static FARPROC te_exe_fn(const char *n) {   // (sora_totk_netcore.h tnet_exe_gpa)
    FARPROC es = tes_exe_fn(n);
    if (es) return es;
    if (!strcmp(n, "linkpos_edmg_take")) return (FARPROC)(void *)te_edmg_take;
    if (!strcmp(n, "linkpos_edmg_apply")) return (FARPROC)(void *)te_edmg_apply;
    if (!strcmp(n, "linkpos_edmg_stats")) return (FARPROC)(void *)te_edmg_stats;
    if (!strcmp(n, "linkpos_edmg_reset")) return (FARPROC)(void *)te_edmg_reset;
    return NULL;   // (linkpos_dmg_queued: Tears' hits wait in the exe's own queue, unseen: LoK's edmgsend stays idle, logged once)
}

// ---- sora_totk_netfx.h tnet_hit_g: one of our hits was queued on actor (any thread the driver runs on)
static void te_note_hit(uint64_t actor, uint32_t id, int damage, int type, int intensity) {
    (void)damage;
    TeRow *w = te_row_by_actor(actor, id);
    if (!w) return;   // (not an enemy row: a world object / an animal outside the list)
    int f54 = te_intensity(intensity), f40 = te_elem_of_type(type);
    if (TE.frame - w->hit_frame > TE_ECHO || f54 > w->f54) w->f54 = f54, w->f40 = f40;   // (LoK edmg_arg_note: the highest of the window)
    w->hit_frame = TE.frame;
}

// ---- capture (LoK dmg_apply_hook)
static void te_died(TeRow *w);
static void te_capture(TeRow *w, int32_t before, int32_t after) {
    NetExEdmg e;
    memset(&e, 0, sizeof e);
    int32_t drop = before - after;
    e.actor = w->actor, e.frame = TE.frame, e.hid = w->hid, e.before = before, e.after = after, e.kill = after <= 0;
    e.f54 = TE.frame - w->hit_frame <= TE_ECHO && w->f54 ? w->f54 : 1, e.f40 = TE.frame - w->hit_frame <= TE_ECHO ? w->f40 : 0;
    snprintf(e.name, sizeof e.name, "%s", w->name);
    int32_t echo = te_echo_take(&TE.echo, w->actor, drop, TE.frame);   // (the part a friend's hit put in: never sent back)
    if (e.kill && e.hid && TE.pend.n) {   // (LoK s167 SF-2: it died here: a waiting remote kill is done)
        EdmgPend t;
        (void)edmg_pend_take(&TE.pend, e.hid, TE.frame, &t);
    }
    if (echo) TE.st.echo_sub++;
    e.dealt = drop - echo;
    if (e.dealt > 0 && e.hid) {   // (hid 0 = a spawned enemy: stays local)
        if (TE.ncap == TE_CAP_N) memmove(TE.cap, TE.cap + 1, sizeof *TE.cap * (TE_CAP_N - 1)), TE.ncap--, TE.st.lost++;
        TE.cap[TE.ncap++] = e;
        TE.st.cap++;
    } else if (e.dealt > 0) TE.st.local_only++;
    if (TE.log && (e.dealt > 0 || echo))
        LOG("[linkpos] edmg cap hid=%08x name=%s dealt=%d life=%d->%d kill=%d f54=%d f40=%d echo=%d%s #%llu", e.hid, w->name, e.dealt, before, after,
            e.kill, e.f54, e.f40, echo, e.dealt > 0 && !e.hid ? " (spawned: local only)" : "", (unsigned long long)TE.st.cap);
}

// ---- one update (sora_totk_net.h tnet_frame, game thread): the frame clock, the enemy list, captures, pending hits, rides
static void te_tick(bool world, double t) {
    TE.world = world;
    if (!world) return;
    double dt = t - TE.t_last;
    if (!(dt > 0 && dt < 1)) dt = 1.0 / 30;   // (first update / a load moved the clock: one update)
    TE.t_last = t, TE.frame_f += dt * 60, TE.frame = (uint64_t)TE.frame_f;
    SoraTotkEnemy L[TE_LIST];
    int n = sora_totk_enemies(L, TE_LIST, 0);
    for (int i = 0; i < n; i++) {
        const SoraTotkEnemy *e = &L[i];
        TeRow *w = te_row_by_actor(e->actor, e->id);
        bool fresh = !w;
        if (fresh) {
            int pick = -1;
            for (int k = 0; k < TE_ROWS && pick < 0; k++)
                if (!TE.r[k].used || TE.frame - TE.r[k].seen > TE_FORGET) pick = k;
            if (pick < 0) {   // (full: the row not seen longest goes)
                pick = 0;
                for (int k = 1; k < TE_ROWS; k++) if (TE.r[k].seen < TE.r[pick].seen) pick = k;
            }
            w = &TE.r[pick];
            memset(w, 0, sizeof *w);
            w->used = true, w->actor = e->actor, w->id = e->id;
            snprintf(w->name, sizeof w->name, "%s", e->name);
            w->hid = te_hid_read(e->actor, &w->hash);
            if (w->hid) TE.st.ids++;
            else TE.st.noid++;
            if (TE.log) LOG("[linkpos] enemy id name=%s hid=%08x (instance Hash %016llx) at %.2f %.2f %.2f", w->name, w->hid,
                            (unsigned long long)w->hash, e->pos[0], e->pos[1], e->pos[2]);
        }
        w->seen = TE.frame;
        memcpy(w->pos, e->pos, sizeof w->pos);
        if (e->max_life > w->max_life) w->max_life = e->max_life;
        if (e->life >= 0) {
            if (w->life_ok && e->life < w->life) te_capture(w, w->life, e->life);
            if (w->life_ok && w->life > 0 && e->life <= 0) te_died(w);
            w->life = e->life, w->life_ok = true;
        }
        EdmgPend pd;   // (LoK enemy_note: a hit / kill that came while it was not loaded here: queued now)
        if (w->hid && TE.pend.n && w->life_ok && w->life > 0 && edmg_pend_take(&TE.pend, w->hid, TE.frame, &pd)) {
            if (te_queue_remote(w->actor, w->hid, pd.dmg, pd.f54, pd.f40, pd.kill)) {
                TE.st.pend_hit++;
                if (TE.log) LOG("[linkpos] edmg pending applied hid=%08x name=%s dmg=%d kill=%d f54=%d", w->hid, w->name, pd.dmg, pd.kill, pd.f54);
            } else edmg_pend_add(&TE.pend, w->hid, pd.dmg, pd.f54, pd.f40, pd.kill, pd.first), TE.st.queue_full++;
        }
    }
    TE.st.ride_expired += (uint64_t)edmg_q_expire(TE.q, &TE.nq, &TE.pend, TE.frame);
    for (int i = 0; i < TE.nq; i++) {   // the rides (LoK dmg_add_common's remote part, at the actor's next addDamage)
        EdmgQEnt *q = &TE.q[i];
        if (q->rn <= 0 && !q->rkill) continue;
        TeRow *w = NULL;
        for (int k = 0; k < TE_ROWS && !w; k++)
            if (TE.r[k].used && TE.r[k].actor == q->actor && TE.r[k].seen == TE.frame) w = &TE.r[k];
        if (!w) continue;   // (not in this update's list: waits; EDMG_RIDE_TTL sends it back to pending)
        int32_t amt = edmg_remote_amount(w->life_ok ? w->life : 0, q->rn, q->rkill);
        if (amt <= 0) { TE.st.ride_dead++, q->rn = 0, q->rkill = 0; continue; }
        // (s333 tfirefar3) LoK has one kill in flight per enemy by construction (one queue entry per actor, the kill OR'd in,
        // consumed in the same addDamage call farkill forces); Tears' exe queue holds a hit up to 30 updates, so a re-sent
        // kill waits here while the last one may still land (it stays queued: EDMG_RIDE_TTL then pending, as a refused hit)
        if (q->rn <= 0 && q->rkill && g_te_kill_hold && g_te_kill_hold(w)) continue;
        if (TE.wake && TE.wake(w->actor, w->id) == 1) TE.st.woke++;   // (plan H7: a sleeping actor never runs its Life update)
        int type = te_type_of_elem(q->f40), in = te_intensity(edmg_ride_f54(q->f54));
        if (q->rkill && g_te_kill_drop && g_te_kill_drop(w)) {   // (s334 TEST ONLY: "dropped stale"; farkill still watches it)
            if (g_te_kill_ride) g_te_kill_ride(w, q->f40, in);
            q->rn = 0, q->rkill = 0;
            continue;
        }
        if (!TE.hit || !TE.hit(w->actor, w->id, amt, type, in, w->pos, NULL)) continue;   // (refused / queue full: next update)
        te_echo_add(&TE.echo, w->actor, amt, TE.frame);
        TE.st.rides++;
        LOG("[linkpos] damage %d f54 %#x f40 %d applied to %llx (remote part) (life %d before; %s, TotK type %d intensity %d)", amt, q->f54, q->f40,
            (unsigned long long)w->actor, w->life, w->name, type, in);
        if (q->rkill && g_te_kill_ride) g_te_kill_ride(w, q->f40, in);   // (s332 tfirefar: farkill watches it; NULL = key off)
        q->rn = 0, q->rkill = 0;
    }
    (void)edmg_q_expire(TE.q, &TE.nq, NULL, TE.frame);   // (the empty entries go)
}

// ---- kill sync (LoK sora.c sora_kills_loaded / sora_world_open)
static int te_kills_loaded(uint32_t *hids, int max) {
    int n = 0;
    for (int i = 0; i < TE_ROWS && n < max; i++) {
        const TeRow *w = &TE.r[i];
        if (w->used && w->hid && TE.frame - w->seen <= TE_SEEN && w->life_ok && w->life > 0 && ks_name_ok(w->name)) hids[n++] = w->hid;
    }
    return n;
}
// (s324 tcoop03b) Link in the world AND LoK's sora_world_open: the scene check (sora_totk_networld.h: -1 = not known = not open)
static int te_world_open(void) { return TE.world ? tw_world_open() : 0; }

// ---- shared EXP (LoK sora_levels.h sl_died_shared): an enemy died here; Sora's own credit rows pay their own way
static void te_died(TeRow *w) {
    TE.st.died++;
    if (TE.log) LOG("[linkpos] enemy died hid=%08x name=%s (life 0 here)", w->hid, w->name);
    if (!g_sharexp || !TL.on || !w->hid) return;
    if (tl_find(w->actor, w->id) >= 0) return;   // (Sora hit it: her kill credit pays, or her window ran out = no EXP, as LoK)
    SxRow row;
    if (!sx_take(w->hid, GetTickCount64(), &row)) return;
    // (s336 sxnear, security review J3 #3) LoK noted it by the killer's own reported feet; here: the enemy where THIS game has
    // it (this update's place) to our own player, then the friend's cap. Not paid = it only dies (no EXP, orbs, Drive).
    float sd = -1;
    if (!te_sx_near(g_tnet_body, w->pos, (float)g_sharexp_r, &sd)) {
        TE.st.sx_far++;
        if (g_sharexp_log) LOG("[sora] shared EXP: peer %d's kill hid=%08x not paid (it died %.0f m from you here: over sharexpr %d + %.0f m)", row.peer + 1, w->hid, sd, g_sharexp_r, TE_SX_REACH_M);
        return;
    }
    if (row.peer >= NET_MAX_PEERS || !te_sx_cap_take(&TE.sx_cap[row.peer], GetTickCount64())) {
        TE.st.sx_capped++;
        if (g_sharexp_log) LOG("[sora] shared EXP: peer %d's kill hid=%08x not paid (over %d at once + %d a second from one friend)", row.peer + 1, w->hid, TE_SX_BURST, TE_SX_PER_S);
        return;
    }
    SoraTotkEnemy e;
    memset(&e, 0, sizeof e);
    e.actor = w->actor, e.id = w->id, e.life = 1, e.max_life = w->max_life;
    snprintf(e.name, sizeof e.name, "%s", w->name);
    const SlCredit *c = sl_credit(&e);
    tl_on_hit_kh(&e, c->kh_level, c->max_life, 1, sora_totk_world_s(), c);   // (its credit row, alive: no pay here)
    int i = tl_find(w->actor, w->id);
    if (i < 0) return;
    TL.c[i].paid = true;
    char how[80];
    snprintf(how, sizeof how, "shared: peer %d killed it %.0f m from you", row.peer + 1, row.dist);
    SX.paid++, TE.st.sx_paid++;
    LOG("[sora] shared EXP: %llx %s hid=%08x (peer %d's kill, %.0f m)", (unsigned long long)w->actor, w->name, w->hid, row.peer + 1, row.dist);
    if (g_tl_kill_hook) g_tl_kill_hook(w->actor, w->id, TL.c[i].name);   // (orbs, as tl_on_hit_kh's kill)
    tl_gain(TL.c[i].kh, TL.c[i].name, w->id, TL.c[i].max_life, how);
}

// ---- a save was loaded (sora_totk_levels.h tl_load_slot, TL_LOAD_HOOK): LoK sora_levels.h's order
static void te_on_load(const char *slot) {
    if (!NET.inited) return;
    int s = 0;
    for (const char *p = slot; p && *p; p++)
        if (*p >= '0' && *p <= '9') s = s * 10 + (*p - '0');
    te_edmg_reset(NULL);
    net_kills_on_load(s);   // (s196 killsync, after the exe reset: our kill list goes too, then the peers are asked again)
    net_loot_on_load();
}

static void te_init(void) {
    HMODULE x = GetModuleHandleA(NULL);
    TE.rd = (int (*)(uint64_t, void *, uint32_t))(void *)GetProcAddress(x, "sora_totk_mem_read");
    TE.hit = tnet_hit_real();   // (the exe's own: GetProcAddress here would hand back netfx.h's wrapper)
    TE.wake = (int (*)(uint64_t, uint32_t))(void *)GetProcAddress(x, "sora_totk_wake");
    const char *e = sora_totk_cfg("TOTK_SORA_NET_EDMGLOG");
    TE.log = e && *e && *e != '0';
    g_tnet_exe_fn = te_exe_fn;   // (sora_totk_netcore.h: LoK's GetProcAddress("linkpos_edmg_*") gets these)
    net_kills_bind();
    NETK.loaded = te_kills_loaded, NETK.open_fn = te_world_open;   // (LoK sora.c's hooks)
    NETK.moons_fn = tw_bloodmoon_count;   // (s324 tcoop03b: LoK sora_world_bloodmoon_count, sora_totk_networld.h)
    LOG("[tnet] stage 3: shared enemy HP + kill sync + shared EXP: enemy id = TotK's instance Hash [[actor+0x370]+0x88] (%s), hits in through "
        "%s%s; edmg log %d", TE.rd ? "sora_totk_mem_read" : "NO sora_totk_mem_read: no ids, nothing shared",
        TE.hit ? "sora_totk_hit (the game's damage path)" : "NOTHING (no sora_totk_hit in this exe)", TE.wake ? ", sora_totk_wake" : "", TE.log);
}
#endif
