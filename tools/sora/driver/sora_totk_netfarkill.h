// Sora in TotK (Tears of the Keyblade), co-op far kills (s332 tfirefar; plan D:/SoraBotW/recon/s324/S324_HELPER_TCOOPPLAN.md rows
// H4 + H7, gap D:/SoraBotW/recon/s328/S328_HELPER_COOPGAP.md H4b). CO-OP driver only (SORA_TOTK_NET), net key TOTK_SORA_NET.
//
// Legend of Kairi's DLL side runs AS-IS (sw-a41 runtime/sora_net_farkill.h: live keys farkill / farkillpup, default 1 there, one
// ask every net tick, the `net diag` line). LoK's EXE side (Savage Wind linkpos_farkill_block.inc: linkpos_farkill_ask / _ask2 /
// _stats + farkill_frame, around the pure core linkpos_farkill.h) has no TotK hook to copy, so this file is that exe side for
// Tears, in the driver, with LoK's pure core AS-IS through -I and the same export names (sora_totk_netcore.h tnet_exe_gpa
// answers LoK's GetProcAddress("linkpos_farkill_*") with these, chained in front of sora_totk_netedmg.h te_exe_fn).
//
// LoK's case: a friend's kill queued for an enemy loaded here rides only BotW's per-frame addDamage call, which a far enemy
// does not get; farkill forces the call (+ the enemy's damage update) once the queue entry waited FK_WAIT frames while its AI
// runs, and (farkillpup) a far puppet the game does not calc at all gets the force + its own die.
// Tears' case: a friend's kill rides through the exe's hit queue (sora_totk_hit, sora_totk_netedmg.h te_tick: woken first with
// sora_totk_wake when asleep, and the exe's sorafull site gives it the full calc when its +0x3fc & 3 asks for the reduced
// one). The ride leaves no queue entry: a hit that is never delivered (its Life job did not run within KEEP_UPDATES = 30
// player updates: the exe drops it, "[sora-hit] dropped ... stale") is lost until killsync's next re-apply (3 s, list kills only).
// So, per kill ride (a candidate, TFK_CAND_TTL frames), LoK's watch and rule (fk_sync / fk_decide / fk_decide2) with Tears' signals:
//   "its AI runs"   (LoK: RootAi::calc hook) = its calc stamp +0x5b4 moved since the last update (the first of its 7 job functions
//                   writes it every frame it calcs; S324_HELPER_WAKE.md 1.1, VERIFIED static + live s324)
//   "awake"         (LoK: the wake guard, state +0x64 == 1) = TotK BaseProc state +0x24 is 4 (calc) or 5 (asleep: Tears wakes it)
//   "any damage call" (LoK anyd) = its life dropped since the last update; LoK's "a2 == 2 call came" has no Tears twin (our hit
//                   is in the exe's queue: it either lands = life 0 = FK_DEAD, or is dropped): never set, FK_HAS_CALL never
//   life            = the TE row's (sora_totk_enemies, this update)
//   the force       (FK_GO, and FK_GO_FAR with farkillpup) = sora_totk_wake when state 5, then the kill hit again through
//                   sora_totk_hit (edmg_remote_amount, the kill's element / intensity), noted in the echo guard as a ride is
//                   (the sorafull site marks it for the full calc by itself). Tears forces only once the enemy's last queued kill
//                   hit is more than TFK_WAIT_UPD = 32 player updates old (the exe drops a hit after 30 updates; s333: was 70
//                   world frames, too short below ~26 fps), first try and retries alike (LoK: FK_WAIT 20 / FK_RETRY 30 frames).
//   the hold        (s333, review 333A S3) the other way round: killsync's re-send of a listed kill (every 3 s, dealt 0) for a
//                   candidate whose last kill hit may still land waits in te_tick by the same gate (tfk_kill_hold), so at most
//                   one kill hit per enemy is ever in the exe's queue. LoK has that by construction (one queue entry per actor,
//                   the kill OR'd in, consumed in the same addDamage call its force makes); Tears' exe queue is asynchronous.
//                   A held re-send stays in te's ride queue (past EDMG_RIDE_TTL 120 frames it goes to pending and comes back:
//                   only below ~16 updates a second). A candidate is kept past TFK_CAND_TTL while its last hit may still land.
//   slow game       (review 333A N1) te_tick runs before tfk_tick, so when both may go in one update the re-send rides first
//                   and the force waits again. At 11 updates a second or fewer (3 s <= 33 updates) killsync's re-sends take
//                   every slot and the force never runs: nothing is lost, the re-send is the same wake + kill hit, one per 33
//                   updates. With killsync off, below ~6.6 updates a second a candidate (TFK_CAND_TTL 300 frames = 5 s) ends
//                   before update 33: no force (the friend's ride stands alone, as with the key off). Not playable speeds.
//   NOT ported: LoK's die stage (farkillpup: Actor vslot 54 once the list has it dead): TotK's die call is not known (GAP);
//   a FK_GO_FAR force is the same wake + hit, and its own calc plays the death once the hit lands.
// Keys (start-time, Tears has no live file; LoK's farkill / farkillpup live keys through TOTK_SORA_NET_SET):
//   TOTK_SORA_NET_FARKILL=0|1  (LoK's exe switch SAVAGEWIND_LINK_FARKILL; default TFK_DEFAULT, sora_totk_netfarkill_core.h): 0 = the linkpos_farkill_* names
//                              are not answered (LoK logs "this exe has no linkpos_farkill_ask" once: exactly the driver before)
// Log: LoK's "[linkpos] farkill ..." lines (level 2 = `TOTK_SORA_NET_SET=farkill=2`: a line per watch and reason).
// Host test: netfire_test.c (the pure part, sora_totk_netfarkill_core.h, + LoK's core with Tears' signals).
#pragma once
#ifdef SORA_TOTK_NET
#include "linkpos_farkill.h"            // (LoK's pure core AS-IS through -I: FkTab, fk_sync, fk_decide / fk_decide2, fk_tried, texts)
#include "sora_totk_netfarkill_core.h"  // (the Tears parts: candidates, waits, state / stamp signals; host-tested)

static struct {
    int on;                 // TOTK_SORA_NET_FARKILL
    uint64_t ask;           // TE.frame of the DLL's last ask (0 = none)
    int level, pupf;
    bool live_said, pup_said;
    FkTab t;
    TfkCands c;
    FARPROC (*prev)(const char *n);   // the chain behind us (te_exe_fn)
    uint64_t reads_bad;
    uint64_t held;          // (s333) kill-only rides held back by tfk_kill_hold
    uint64_t test_drops;    // (s334) TOTK_SORA_TEST_FKDROP: kill rides not handed to the exe (test only)
    bool test_force;        // (s334 tcoopflip4) TOTK_SORA_TEST_FKDROP=2: our forces' kill hits not handed to the exe either (test only)
} TFK;

static int tfk_ask(int level) {   // LoK linkpos_farkill_ask
    if (!TFK.on) return 0;
    TFK.level = level < 1 ? 1 : level > 2 ? 2 : level;
    TFK.pupf = 0;   // (LoK s300: the old call = the puppet kill off)
    TFK.ask = TE.frame ? TE.frame : 1;
    return 1;
}
static int tfk_ask2(int level, int flags) {   // LoK linkpos_farkill_ask2
    if (!TFK.on) return 0;
    TFK.level = level < 1 ? 1 : level > 2 ? 2 : level;
    TFK.pupf = flags & 1;
    TFK.ask = TE.frame ? TE.frame : 1;
    return 1;
}
static int tfk_stats(uint64_t *out, int n) {   // LoK linkpos_farkill_stats: the same 28-number layout (sora_net_farkill.h reads it)
    if (!out || n <= 0) return -1;
    uint64_t v[6 + 1 + FK_N + 5 + FKD_N];
    _Static_assert(7 + FK_N == 16 && 6 + 1 + FK_N + 5 + FKD_N == 28, "farkill stats layout: sora_net_farkill.h reads v[15..27] by number");
    FkTab *g = &TFK.t;
    v[0] = g->st.watched, v[1] = g->st.forced, v[2] = g->st.rode, v[3] = g->st.died, v[4] = g->st.gave_up, v[5] = g->st.full;
    v[6] = (uint64_t)g->n;
    for (int i = 0; i < FK_N; i++) v[7 + i] = g->st.why[i];
    uint64_t *dv = v + 7 + FK_N;
    dv[0] = g->st.die_add, dv[1] = g->st.die_call, dv[2] = g->st.die_refused, dv[3] = g->st.die_full, dv[4] = (uint64_t)g->nd;
    for (int i = 0; i < FKD_N; i++) dv[5 + i] = g->st.die_why[i];
    int k = (int)(sizeof v / sizeof *v);
    if (k > n) k = n;
    memcpy(out, v, sizeof *v * (size_t)k);
    return TFK.on ? k : -1;
}
static FARPROC tfk_exe_fn(const char *n) {   // (sora_totk_netcore.h tnet_exe_gpa, in front of te_exe_fn)
    if (TFK.on) {
        if (!strcmp(n, "linkpos_farkill_ask")) return (FARPROC)(void *)tfk_ask;
        if (!strcmp(n, "linkpos_farkill_ask2")) return (FARPROC)(void *)tfk_ask2;
        if (!strcmp(n, "linkpos_farkill_stats")) return (FARPROC)(void *)tfk_stats;
    }
    return TFK.prev ? TFK.prev(n) : NULL;
}

// sora_totk_netedmg.h te_tick: a kill ride went into the exe's hit queue (key off = this is never set)
static void tfk_kill_ride(const TeRow *w, int f40, int intensity) {
    if (tfk_ask_live(TFK.ask, TE.frame)) tfk_cand_note(&TFK.c, w->actor, w->id, w->hid, intensity, f40, TE.frame, sora_totk_updates());
}

// sora_totk_netedmg.h te_tick: may this kill-only ride (killsync's re-send) go to the exe now? (key off = never asked)
static bool tfk_kill_hold(const TeRow *w) {
    uint32_t upd = sora_totk_updates();
    int i = tfk_ask_live(TFK.ask, TE.frame) ? tfk_hold(&TFK.c, w->actor, w->id, w->hid, upd) : -1;
    if (i < 0) return false;
    TfkCand *c = &TFK.c.c[i];
    bool fresh = !c->held_said || c->held_for != c->hit_upd;
    c->held_said = true, c->held_for = c->hit_upd;
    if (fresh && (!TFK.held || TFK.level >= 2))   // (the first ever, then one line per held hit at level 2)
        LOG("[linkpos] farkill: hid=%08x %s: a re-sent kill waits: the last kill hit (%u updates ago) may still land (one in the exe's queue at a time)",
            w->hid, w->name, upd - c->hit_upd);
    TFK.held++;
    return true;
}

static bool tfk_rd32(uint64_t a, uint32_t *v) { return TE.rd && TE.rd(a, v, 4) == 1; }

// the force (FK_GO / FK_GO_FAR): -> 1 = the kill hit is in the exe's queue, 0 = refused (why in *why)
static int tfk_force(const TeRow *w, TfkCand *c, uint32_t state, const char **why) {
    *why = "-";
    if (!TE.hit) return *why = "no sora_totk_hit in this exe", 0;
    int32_t amt = edmg_remote_amount(w->life_ok ? w->life : 0, 0, 1);
    if (amt <= 0) return *why = "dead already", 0;
    int wk = state == 5 && TE.wake ? TE.wake(w->actor, w->id) : 0;   // (asleep: out of every calc list; s324 VERIFIED)
    if (wk == 1) TE.st.woke++;
    if (TFK.test_force) {   // (s334 tcoopflip4 TEST ONLY, FKDROP=2: as if the exe queued this hit and dropped it stale; the next try and
                            // tfk_kill_hold wait for it exactly as for a real one, so the lab can see the hold live at 30 fps)
        TFK.test_drops++;
        LOG("[linkpos] farkill TEST: hid=%08x %s: force hit NOT handed to the exe (TOTK_SORA_TEST_FKDROP=2: as if dropped stale; test only)", w->hid, w->name);
        c->hit_upd = sora_totk_updates();
        return *why = "TEST: the kill hit was not handed to the exe (FKDROP=2)", 0;
    }
    if (!TE.hit(w->actor, w->id, amt, te_type_of_elem(c->f40), c->intensity, w->pos, NULL))
        return *why = "the exe's hit queue refused it (full / not live)", 0;
    te_echo_add(&TE.echo, w->actor, amt, TE.frame);   // (as a ride: the capture never sends it back)
    c->hit_upd = sora_totk_updates();                 // (s333: the next try waits for THIS hit to land or drop)
    return 1;
}

// one update (sora_totk_net.h tnet_frame, after te_tick; game thread)
static void tfk_tick(bool world) {
    if (!TFK.on) return;
    bool live = world && tfk_ask_live(TFK.ask, TE.frame);
    if (live != TFK.live_said) {
        TFK.live_said = live;
        LOG("[linkpos] farkill: %s", live ? "the DLL asks (set farkill): watching queued remote kills" : "the DLL stopped asking: no watches (as before)");
    }
    if (!live) { TFK.t.n = 0, TFK.t.nd = 0, TFK.c.n = 0; return; }
    int pup = TFK.pupf;
    if ((pup != 0) != TFK.pup_said) {
        TFK.pup_said = pup != 0;
        LOG("[linkpos] farkill: puppet kill %s", pup ? "on (set farkillpup 1): an enemy the game does not calc here is forced too (Tears: wake + the hit again; no die call: GAP)"
                                                    : "off (as before)");
    }
    uint64_t now = TE.frame, ca[FK_MAX];
    uint32_t upd = sora_totk_updates();
    uint32_t ch[FK_MAX];
    int nc = 0;
    tfk_cand_expire(&TFK.c, now, upd);
    for (int i = 0; i < TFK.c.n && nc < FK_MAX; i++) {   // (only an enemy in this update's list with the same id + hid: never a freed one)
        TfkCand *c = &TFK.c.c[i];
        TeRow *w = te_row_by_actor(c->actor, c->id);
        if (!w || w->hid != c->hid || w->seen != now) continue;
        ca[nc] = c->actor, ch[nc++] = c->hid;
    }
    fk_sync(&TFK.t, ca, ch, nc, now);
    for (int i = 0; i < TFK.t.n; i++) {
        FkWatch *fw = &TFK.t.w[i];
        if (fw->last_cand != now) continue;   // (in its grace frames: nothing to do)
        TfkCand *c = NULL;
        for (int k = 0; k < TFK.c.n && !c; k++) if (TFK.c.c[k].actor == fw->actor && TFK.c.c[k].hid == fw->hid) c = &TFK.c.c[k];
        TeRow *w = c ? te_row_by_actor(c->actor, c->id) : NULL;
        if (!c || !w) continue;
        // Tears' signals for LoK's notes (the top of this file)
        uint32_t st = 0, stamp = 0;
        bool st_ok = tfk_rd32(fw->actor + 0x24, &st), sp_ok = tfk_rd32(fw->actor + 0x5b4, &stamp);
        if (!st_ok || !sp_ok) TFK.reads_bad++;
        if (sp_ok && tfk_calc_ran(c->stamp, stamp, c->stamp_ok)) fk_note_ai(&TFK.t, fw->actor, now);
        c->stamp = stamp, c->stamp_ok = sp_ok;
        int32_t life = w->life_ok ? w->life : 0;
        if (c->life_ok && life < c->life) fk_note_dmg(&TFK.t, fw->actor, 0, now);   // (a drop: some damage call came; never a2 == 2)
        c->life = life, c->life_ok = w->life_ok;
        if (life <= 0 && (fw->said & TFK_SAID_FORCED)) fw->said &= (uint16_t)~TFK_SAID_FORCED, TFK.t.st.died++;   // (our force landed)
        int awake = st_ok && tfk_state_ok(st);
        float dx = w->pos[0] - g_tnet_body[0], dy = w->pos[1] - g_tnet_body[1], dz = w->pos[2] - g_tnet_body[2];
        float dist = sqrtf(dx * dx + dy * dy + dz * dz);
        int d;
        if (life > 0 && awake && tfk_wait(c->hit_upd, upd)) d = FK_WAITING;   // (Tears' wait first: its last kill hit may still land)
        else d = pup ? fk_decide2(fw, now, TE.rd != NULL, awake, life, 1, dist) : fk_decide(fw, now, TE.rd != NULL, awake, life);
        if (d == FK_WAITING) continue;
        bool first = !(fw->said & (1u << d));
        if (first) fw->said |= (uint16_t)(1u << d), TFK.t.st.why[d]++;
        if (d == FK_GAVE_UP && first) TFK.t.st.gave_up++;
        if (first && TFK.level >= 2)   // (one line per watch and reason: which gate the lab sees)
            LOG("[linkpos] farkill: hid=%08x %s %.1f m: kill ride %llu frames ago (last kill hit %u updates ago), calc stamp +0x5b4 %s (%u), AI %s, any damage call %s, state %u%s, "
                "life %d -> %s", fw->hid, w->name, dist, (unsigned long long)(now - c->ride), upd - c->hit_upd, sp_ok ? "read" : "NOT read", stamp,
                fw->ai ? (now - fw->ai <= FK_AI_FRESH ? "runs" : "stopped") : "never seen", fw->anyd ? "seen" : "none", st,
                awake ? (st == 5 ? " (asleep: woken by the force)" : " (calc)") : " (not awake: being made / paused / going away)", life, fk_why_txt(d));
        if (d != FK_GO && d != FK_GO_FAR) continue;
        fk_tried(fw, now);   // (LoK's FK_RETRY frames; Tears' retry wait = tfk_wait on the force's own hit_upd)
        const char *why;
        int r = tfk_force(w, c, st, &why);
        TFK.t.st.forced++;
        if (r > 0) TFK.t.st.rode++, fw->said |= TFK_SAID_FORCED;
        if (TFK.level >= 2 || d == FK_GO_FAR)
            LOG("[linkpos] farkill%s: hid=%08x %s %.1f m: try %d: %s (life %d, state %u%s)", d == FK_GO_FAR ? " pup" : "", fw->hid, w->name, dist,
                fw->tries, r > 0 ? "the kill hit is in the exe's queue again (sora_totk_hit; its own calc plays the death once it lands)" : why,
                life, st, st == 5 ? ", woken first" : "");
    }
}

// (s334 tcoopflip3) TEST ONLY, never a player key / never in player notes or env files: TOTK_SORA_TEST_FKDROP=1 (with farkill on)
// = te_tick does not hand a kill ride (the friend's kill, killsync's re-sends) to the exe, as if the exe had dropped it stale
// ("[sora-hit] dropped ... stale"), but farkill still notes it (tfk_kill_ride). So the force (wake + the kill hit again) is the
// only way this enemy dies here: the two-copy lab's proof that tfk_force runs live (332E S3; in s332 r1-r3 every ride landed).
// (s334 tcoopflip4) TOTK_SORA_TEST_FKDROP=2 = the same + farkill's own force hits are not handed on either (tfk_force: hit_upd set,
// as for a hit that was queued and dropped stale). The enemy then never dies here; the tries come every TFK_WAIT_UPD updates, and
// killsync's 3 s re-send meets one of their waits at 30 fps: the lab's proof that tfk_kill_hold runs live (review 334C C1).
static bool tfk_test_drop(const TeRow *w) {
    TFK.test_drops++;
    LOG("[linkpos] farkill TEST: hid=%08x %s: kill ride #%llu NOT handed to the exe (TOTK_SORA_TEST_FKDROP: as if dropped stale; test only)",
        w->hid, w->name, (unsigned long long)TFK.test_drops);
    return true;
}

static void tfk_init(void) {   // (sora_totk_net.h tnet_frame's first call, after te_init: before the net turns on)
    memset(&TFK, 0, sizeof TFK);
    const char *e = sora_totk_cfg("TOTK_SORA_NET_FARKILL");
    TFK.on = tfk_on_from(e);
    if (!TFK.on) return;   // (off: no chain, no ride note: exactly the driver before)
    TFK.prev = g_tnet_exe_fn, g_tnet_exe_fn = tfk_exe_fn;
    g_te_kill_ride = tfk_kill_ride, g_te_kill_hold = tfk_kill_hold;
    const char *td = sora_totk_cfg("TOTK_SORA_TEST_FKDROP");
    if (td && *td && *td != '0') g_te_kill_drop = tfk_test_drop, LOG("[linkpos] farkill TEST aid on (TOTK_SORA_TEST_FKDROP): kill rides are not handed to the exe, only farkill's force (test only)");
    if (td && *td == '2') TFK.test_force = true, LOG("[linkpos] farkill TEST aid FKDROP=2: farkill's force hits are not handed to the exe either (the hold's lab; test only)");
    LOG("[linkpos] farkill on (TOTK_SORA_NET_FARKILL, default %d): a friend's kill whose hit did not land on an enemy here (life > 0 more than %d player updates after "
        "its last kill hit, its calc runs) is sent through the exe's hit queue again, woken first when asleep (sora_totk_hit%s%s); needs shared HP "
        "and the DLL's `set farkill 1` (LoK's default)", TFK_DEFAULT, TFK_WAIT_UPD, TE.hit ? "" : ": NONE in this exe", TE.wake ? " + sora_totk_wake" : ", no sora_totk_wake");
}
#endif
