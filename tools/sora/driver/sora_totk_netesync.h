// Sora in TotK (Tears of the Keyblade), co-op stage 3c groundwork (s324 helper tcoop03c, report
// D:/SoraBotW/recon/s324/S324_HELPER_TCOOP03C.md): the "exe side" of Legend of Kairi's enemy sync (sw-a41 runtime/
// linkpos_esync_block.inc: linkpos_esync_enum / _read / _puppet / _brain / _events / _sensor) for LoK's DLL side
// runtime/sora_net_esync.h, which runs AS-IS (owner election, samples, interpolation, hand-overs, packets). Co-op driver only
// (SORA_TOTK_NET); LoK's key `esync`: default ON in this build since s325 (TES_ESYNC_DEFAULT; TOTK_SORA_NET_SET=esync=0 = off;
// LoK's own default stays 0), and the exe's patch set soraai
// (TOTK_SORA_AI, runtime/sora_esync_win.c; s325 tcoop06: on by default in a co-op start, TOTK_SORA_NET=1, runtime/patches.c;
// TOTK_SORA_AI=0 = off) must be on: without it the six names are not answered and LoK logs "this exe has no linkpos_esync_*
// exports: enemy sync is OFF".
//   enum    the TE rows (sora_totk_netedmg.h) seen this update with an id and life > 0 (LoK: placed enemies loaded here)
//   read    position [actor+0x2b4], yaw from the rotation's forward column (+0x2c8 / +0x2e0), the AI component's brain-verb
//           layers 0 / 1 ([[actor+0x228]+0x158]+0x1f0 / +0x1f8) as anim_hash[0..1]: both verb words packed (+0x28 low, +0x4c
//           high: tes_pack) with a change counter that also counts a restart of the same verb (the layer's frames-in-verb
//           +0x60 going down: tes_restarted), flags 2 = dead.
//   brain   sora_totk_ai_set(actor, id, TOTK_SORA_NET_AIMODE, default 3 = the whole AI component calc but its request bits:
//           root graph, graphs 6 / 7, brain-verb layers; s324 probe o3: verbs frozen, the animation keeps playing; 4 = the
//           brain-verb calc runs without its BSA sequence player, s324 tcoop03d p3), renewed every update while it is a
//           puppet (the exe gives the brain back after 90 updates without a renewal)
//   puppet  the move: the Cct lift (sora_totk_enemy_vel, s321 airhold: the body's own velocity share replaced by ours) with a
//           velocity servo to the owner's position: v = (target - pos) / TES_SERVO_S, at most TES_VMAX (TES_SNAP_VMAX past
//           LoK's ES_SNAP_M); once on the owner's spot (tes_rest) the velocity is the game's own again (an enemy whose Cct
//           velocity is replaced lands no attack: s324 tcoop03d p5). LoK's setMtx teleport has no TotK call yet (GAP).
//           (s324 tcoop03d) the facing: sora_totk_enemy_face(the owner's yaw), the Cct apply module turns the body to it
//           (p1: asked +90 deg, read 0.85 -> 2.42 rad, exact). The owner's animation: LoK starts the owner's AS by its
//           hash / restart counter; Tears starts the owner's VERB on the puppet's layer (sora_totk_ai_verb: the game's own
//           ExecuteActionVerb main+0x50ad74, inside the puppet's AI calc), when the packed verb or its counter changed (a
//           same-verb restart = "again"). p1 / p3 / p4: Notice, BasicAttack, Run, Wait, Observe each started their
//           animation on a brain-off Construct (bone motion 20-110 right after, the layer reads the verb back).
//   events / sensor  attack sensors: TotK's ride the verb. s324 tcoop03d p4: the owner's BasicAttack started on a brain-off
//           puppet (mode 3, not lifted) 2.2 m from Link hit him twice (life 12 -> 10 -> 8, reaction verb 0x98), as the
//           game's own attack does; so there is no separate sensor event to send (take_events: 0) and LoK's forced
//           "all sensors off" (hand-over, brain back on) is the brain's own (the counted stub). GUESS for other enemies
//           (Bokoblin weapons): checked on the Construct only.
//   guard   (s336 esguard, security review J3 #1) a puppet closer than TES_GUARD_IN_M to OUR player (this game's own two
//           positions: the TE row's and g_tnet_body) is no puppet here: its own brain runs, nothing of its owner's is applied
//           (tes_guard, sora_totk_netesync_core.h). TOTK_SORA_NET_ESGUARD=0 = off.
#pragma once
#include "sora_totk_netesync_core.h"   // (tes_servo / tes_yaw / tes_pack / tes_verb_due / tes_rest / tes_guard: host-tested by tnet_test.c)

typedef struct {
    uint64_t actor;
    uint32_t id, hid;
    uint32_t verb[2];        // owner side: the layers' packed verbs (tes_pack) as last read
    uint8_t chg[2];          //   their change / restart counters
    float vt[2];             //   the layers' frames-in-verb (+0x60) as last read (tes_restarted)
    uint32_t ahash[2];       // (s324 tcoop03d) puppet side: the packed verb last started here (0xffffffff = none yet)
    uint8_t achg[2];         //   and the owner's counter it was started for
    uint32_t vwant[2];       // (s325 tcoop03e) the packed verb asked and not yet read back on the puppet's layer (0 = none)
    uint8_t vwait[2], vtries[2];   //   tes_verb_check's counters
    unsigned verbs, faced;   //   verbs started / facing calls taken
    bool rest;               //   standing on the owner's spot: the velocity is the game's own (tes_rest)
    bool used, off;          // off = we told the exe its brain is off (and it said yes)
    bool guard;              // (s336 esguard) next to our own player: its own brain runs here (tes_guard); never with off
    unsigned applied;        // puppet frames applied
    float err;               // last distance to the target
    float at[3], tgt[3];     // last own position / target (the 1 s line)
    unsigned short miss;     // (s336 esleak) looks in a row with its enemy away / dead (tes_row_free_due)
} TesRow;

static struct {
    int (*ai_set)(uint64_t, uint32_t, int);
    int (*ai_stats)(uint32_t *);
    int (*vel)(uint64_t, uint32_t, int, float, float, float);
    int (*verb)(uint64_t, uint32_t, int, uint32_t, uint32_t, int);   // (s324 tcoop03d) sora_totk_ai_verb, NULL = older exe
    int (*verb_stats)(uint32_t *);
    int (*face)(uint64_t, uint32_t, float);                          //   sora_totk_enemy_face, NULL = older exe
    int mode, sites;
    bool anim_on, face_on;   //   TOTK_SORA_NET_ESANIM / _ESFACE (default 1; 0 = the tcoop03c puppet: no verb, no facing)
    bool check_on;           //   (s325 tcoop03e) TOTK_SORA_NET_ESVCHECK (default 1; 0 = no readback: the s324 puppet)
    int (*objects)(SoraTotkEnemy *, int, float);   //   (s325 tcoop03e) sora_totk_objects, for TOTK_SORA_NET_ESWPNLOG=1 only
    bool wpn_log;            //   TOTK_SORA_NET_ESWPNLOG (default 0): the "Weapon_" actors within 3 m of each puppet, in the 1 s line
    int (*noreact)(int, uint32_t *);   //   (s325 tcoop03f) sora_totk_ai_noreact, NULL = older exe / key off
    bool noreact_on;         //   TOTK_SORA_NET_ESNOREACT (default 0): a puppet plays no hit reaction of its own (LoK brain off)
    int (*noelem)(int, uint32_t *);   //   (s327 flinchclass) sora_totk_ai_noelem, NULL = older exe / key off
    bool guard_on;           //   (s336 esguard) TOTK_SORA_NET_ESGUARD (default 1): a puppet next to our own player keeps its own brain
    bool inited, said_off;
    bool said_full;          // (s336 esleak) the "no free row" line was written (again after a row is freed)
    TesRow r[48];
    struct { uint32_t enums, reads, read_fail, brain_off, brain_on, brain_refused, pup, pup_notoff, pup_nolift, pup_snap, sensor, renew;
             uint32_t verb, verb_again, verb_refused, face, face_refused, rest;
             uint32_t vc_ok, vc_retry, vc_lost;         // (s325 tcoop03e) asked verbs read back on the puppet / asked again / given up
             uint32_t guard, guard_refused, pup_guard;
             uint32_t freed, full; } st;                // (s336 esleak) rows freed / a new enemy refused: all 48 in use   // (s336 esguard) holds started / brain-off asks refused / puppet frames skipped
} TES;

static TesRow *tes_row(uint32_t hid, bool make) {
    TesRow *f = NULL;
    for (int i = 0; i < 48; i++) {
        if (TES.r[i].used && TES.r[i].hid == hid) return &TES.r[i];
        if (!TES.r[i].used && !f) f = &TES.r[i];
    }
    if (!make) return NULL;
    if (!f) {   // (s336 esleak: was silent)
        TES.st.full++;
        if (!TES.said_full && (TES.said_full = true)) LOG("[esync] all 48 rows in use: hid=%08x is not synced here until a row frees (an enemy that unloads or dies)", hid);
        return NULL;
    }
    memset(f, 0, sizeof *f);
    f->used = true, f->hid = hid;
    return f;
}
// a brain-verb layer's two verb words, packed (tes_pack; 0 = no layer), + its frames-in-verb (+0x60, NaN unknown)
static uint32_t tes_verb(uint64_t actor, int layer, float *t) {
    uint64_t c = 0, ai = 0, h = 0;
    uint32_t v28 = 0, v4c = 0;
    *t = NAN;
    if (!TE.rd || !TE.rd(actor + 0x228, &c, 8) || !c || !TE.rd(c + 0x158, &ai, 8) || !ai || !TE.rd(ai + 0x1f0 + 8u * (unsigned)layer, &h, 8) || !h ||
        !TE.rd(h + 0x28, &v28, 4) || !TE.rd(h + 0x4c, &v4c, 4))
        return 0;
    if (!TE.rd(h + 0x60, t, 4)) *t = NAN;
    return tes_pack(v28, v4c);
}
// (s336 esguard, J3 #1) w = hid's loaded row. 1 = it is next to our own player (tes_guard: this game's own positions, our
// player alive and not DOWNED): its own brain runs here (given back if it was off) and nothing of its owner's is applied.
// Asked before its brain goes off (tes_brain) and every update while it is off (tes_tick); it is a puppet again at LoK's
// next brain(0) re-tell (ES_BRAIN_REFRESH_MS) after it left the circle.
static int tes_guard_hold(TesRow *r, const TeRow *w) {
    bool was = r->guard;
    r->guard = tes_guard(was, w->pos, g_tnet_body, TES.guard_on && !NET.dead && !NET.downed) != 0;
    if (!r->guard) return 0;
    if (r->off) TES.ai_set(w->actor, w->id, 0), TES.vel(w->actor, w->id, 0, 0, 0, 0), r->off = false;
    if (was) return 1;
    TES.st.guard++;
    if (g_net_esynclog) LOG("[esync] hid=%08x %s is next to you (closer than %.0f m): its own brain runs here until it is %.0f m away", r->hid, w->name, TES_GUARD_IN_M, TES_GUARD_OUT_M);
    return 1;
}

// ---- the six (LoK linkpos_esync_* names)
static int tes_enum(uint32_t *hids, int max) {
    int n = 0;
    TES.st.enums++;
    for (int i = 0; i < TE_ROWS && n < max; i++) {
        const TeRow *w = &TE.r[i];
        if (w->used && w->hid && TE.frame - w->seen <= TE_SEEN && w->life_ok && w->life > 0) hids[n++] = w->hid;
    }
    return n;
}
static int tes_read(uint32_t hid, EsState *out) {
    TeRow *w = te_row_by_hid(hid);
    float pos[3], rot[9];
    TES.st.reads++;
    if (!w || !TE.rd || !TE.rd(w->actor + 0x2b4, pos, 12) || !TE.rd(w->actor + 0x2c0, rot, 36) || !(pos[0] == pos[0])) { TES.st.read_fail++; return 0; }
    memset(out, 0, sizeof *out);
    out->hid = hid;
    memcpy(out->pos, pos, sizeof pos);
    out->yaw = tes_yaw(rot);
    TesRow *r = tes_row(hid, true);
    for (int l = 0; l < 2; l++) {   // (s324 tcoop03d: both verb words + a restart of the same verb)
        float t;
        uint32_t v = tes_verb(w->actor, l, &t);
        if (r && (v != r->verb[l] || (v && tes_restarted(r->vt[l], t)))) r->verb[l] = v, r->chg[l]++;
        if (r) r->vt[l] = t;
        out->anim_hash[l] = v;
        out->anim_chg[l] = r ? r->chg[l] : 0;
    }
    out->flags = w->life_ok && w->life <= 0 ? 2 : 0;
    // (s326 handover, LoK ownhyst ATTACK) the owner's enemy is mid-attack = NESF_SENSOR, as LoK's exe sends its attack sensor;
    // only with ownhyst on (off = the flags as before). Nothing on the puppet side reads bit 0 (tes_puppet; LoK's exe: info).
    if (g_net_ownhyst && (tes_attack_packed(out->anim_hash[0]) || tes_attack_packed(out->anim_hash[1]))) out->flags |= NESF_SENSOR;
    return 1;
}
static void tes_brain(uint32_t hid, int on) {
    TeRow *w = te_row_by_hid(hid);
    TesRow *r = tes_row(hid, !on);
    if (!r) return;
    if (on) {
        if (r->off && w) TES.ai_set(w->actor, w->id, 0), TES.vel(w->actor, w->id, 0, 0, 0, 0);
        else if (r->off) TES.ai_set(r->actor, r->id, 0);
        if (r->off && g_net_esynclog) LOG("[esync] hid=%08x brain back on here", hid);
        if (r->off) TES.st.brain_on++;
        r->off = r->guard = false;
        return;
    }
    if (!w) { TES.st.brain_refused++; return; }   // (not loaded: LoK tells brain(0) again when it is)
    if (tes_guard_hold(r, w)) { TES.st.guard_refused++; return; }   // (s336 esguard: next to our player; LoK tells brain(0) again)
    int k = TES.ai_set(w->actor, w->id, TES.mode);
    bool was = r->off && r->actor == w->actor;
    if (!was) r->ahash[0] = r->ahash[1] = 0xffffffffu;   // (s324 tcoop03d: a new puppet starts the owner's verbs at once)
    r->actor = w->actor, r->id = w->id, r->off = k == 1;
    if (k == 1 && was) { TES.st.renew++; return; }   // (LoK's ES_BRAIN_REFRESH_MS re-tell: no line)
    if (k == 1) TES.st.brain_off++;
    else TES.st.brain_refused++;
    if (g_net_esynclog) LOG("[esync] hid=%08x %s brain OFF here (mode %d): %s", hid, w->name, TES.mode, k == 1 ? "ok" : k == 0 ? "not live" : "refused (sites off / table full)");
}
static void tes_puppet(uint32_t hid, const EsState *t, int snap) {
    TesRow *r = tes_row(hid, false);
    TeRow *w = te_row_by_hid(hid);
    if (r && r->guard) { TES.st.pup_guard++; return; }   // (s336 esguard: next to our player, its own brain runs: counted apart)
    if (!r || !r->off || !w || w->actor != r->actor) { TES.st.pup_notoff++; return; }   // (never move an enemy whose brain runs)
    float pos[3], v[3];
    if (!TE.rd(w->actor + 0x2b4, pos, 12)) return;
    float err = tes_servo(pos, t->pos, snap, v);
    if (err < 0) return;
    r->err = err;
    memcpy(r->at, pos, sizeof pos), memcpy(r->tgt, t->pos, sizeof r->tgt);
    if (snap) TES.st.pup_snap++;
    r->rest = TES.face && tes_rest(r->rest, err, snap);   // (s324 tcoop03d: on 2 = only an exe that has the facing knows it)
    if (r->rest) TES.st.rest++;
    if (TES.vel(w->actor, w->id, r->rest ? 2 : 1, v[0], v[1], v[2]) != 1) { TES.st.pup_nolift++; return; }
    TES.st.pup++, r->applied++;
    // (s324 tcoop03d) the owner's facing: the Cct apply module turns the lifted body to it (LoK's setMtx yaw)
    if (TES.face_on && TES.face) {
        if (TES.face(w->actor, w->id, t->yaw) == 1) TES.st.face++, r->faced++;
        else TES.st.face_refused++;
    }
    // (s324 tcoop03d) the owner's action verb per layer (LoK: start the owner's AS when its hash or restart counter
    // changed): ExecuteActionVerb inside the puppet's own AI calc (sora_totk_ai_verb)
    for (int l = 0; TES.anim_on && TES.verb && l < 2; l++) {
        // (s325 tcoop03e) the verb asked earlier: on the puppet's layer now? (LoK: applied only once started; see
        // tes_verb_check: the exe refuses a verb on a layer that already ran one this frame)
        if (TES.check_on && r->vwant[l]) {
            float tt;
            uint32_t now = tes_verb(w->actor, l, &tt), want = r->vwant[l];
            int vc = tes_verb_check(want, now, t->anim_hash[l], &r->vwait[l], &r->vtries[l]);
            if (vc == TES_VC_OK) TES.st.vc_ok++, r->vwant[l] = 0;
            else if (vc == TES_VC_LOST) {
                TES.st.vc_lost++, r->vwant[l] = 0;
                if (g_net_esynclog) LOG("[esync] hid=%08x %s layer %d: the owner's verb 0x%x did not start here (the layer shows 0x%x; %s)", hid, w->name, l, tes_eff(want),
                                        tes_eff(now), t->anim_hash[l] != want ? "the owner moved on" : "given up");
            } else if (vc == TES_VC_RETRY) {
                uint32_t a, b;
                tes_unpack(want, &a, &b);
                int k = TES.verb(w->actor, w->id, l, a, b, 0);
                TES.st.vc_retry++;
                if (g_net_esynclog) LOG("[esync] hid=%08x %s layer %d: the owner's verb 0x%x not started here yet (the layer shows 0x%x): asked again (%d of %d) -> %d", hid,
                                        w->name, l, tes_eff(want), tes_eff(now), r->vtries[l], TES_VERB_TRIES, k);
                if (k != 1) r->vwant[l] = 0;
            }
        }
        int again = 0;
        if (!tes_verb_due(r->ahash[l], r->achg[l], t->anim_hash[l], t->anim_chg[l], &again)) continue;
        uint32_t a, b;
        tes_unpack(t->anim_hash[l], &a, &b);
        int k = TES.verb(w->actor, w->id, l, a, b, again);
        if (k != 1) { TES.st.verb_refused++; continue; }
        if (g_net_esynclog) LOG("[esync] hid=%08x %s layer %d: the owner's verb %s0x%x started here", hid, w->name, l, again ? "again " : "", a != TES_VERB_NONE ? a : b);
        r->ahash[l] = t->anim_hash[l], r->achg[l] = t->anim_chg[l], r->verbs++;
        r->vwant[l] = again ? 0 : t->anim_hash[l], r->vwait[l] = r->vtries[l] = 0;   // (s325 tcoop03e: read it back)
        TES.st.verb++, TES.st.verb_again += (uint32_t)again;
    }
}
// (s326 handover) LoK netsmooth's no_extrap hook: flyers / hoppers / rollers by name (tes_no_extrap_name, GUESS list)
static int tes_no_extrap(uint32_t hid) {
    TeRow *w = te_row_by_hid(hid);
    return w && tes_no_extrap_name(w->name);
}
static int tes_events(EsEvent *out, int max) { (void)out, (void)max; return 0; }
static void tes_sensor(uint32_t hid, int on, uint32_t name, const uint32_t params[4]) { (void)hid, (void)on, (void)name, (void)params; TES.st.sensor++; }

static FARPROC tes_exe_fn(const char *n) {   // (sora_totk_netedmg.h te_exe_fn asks here first)
    if (strncmp(n, "linkpos_esync_", 14)) return NULL;
    if (!TES.sites) {
        if (!TES.said_off) TES.said_off = true, LOG("[esync] Tears: no brain-off sites (the soraai set on: TOTK_SORA_NET=1 or TOTK_SORA_AI=1 at start, and a totk.exe with sora_totk_ai_set): no enemy sync exports");
        return NULL;
    }
    n += 14;
    if (!strcmp(n, "enum")) return (FARPROC)(void *)tes_enum;
    if (!strcmp(n, "read")) return (FARPROC)(void *)tes_read;
    if (!strcmp(n, "puppet")) return (FARPROC)(void *)tes_puppet;
    if (!strcmp(n, "brain")) return (FARPROC)(void *)tes_brain;
    if (!strcmp(n, "events")) return (FARPROC)(void *)tes_events;
    if (!strcmp(n, "sensor")) return (FARPROC)(void *)tes_sensor;
    return NULL;
}

static void tes_init(void) {
    HMODULE x = GetModuleHandleA(NULL);
    TES.ai_set = (int (*)(uint64_t, uint32_t, int))(void *)GetProcAddress(x, "sora_totk_ai_set");
    TES.ai_stats = (int (*)(uint32_t *))(void *)GetProcAddress(x, "sora_totk_ai_stats");
    TES.vel = (int (*)(uint64_t, uint32_t, int, float, float, float))(void *)GetProcAddress(x, "sora_totk_enemy_vel");
    TES.verb = (int (*)(uint64_t, uint32_t, int, uint32_t, uint32_t, int))(void *)GetProcAddress(x, "sora_totk_ai_verb");
    TES.verb_stats = (int (*)(uint32_t *))(void *)GetProcAddress(x, "sora_totk_ai_verb_stats");
    TES.face = (int (*)(uint64_t, uint32_t, float))(void *)GetProcAddress(x, "sora_totk_enemy_face");
    const char *ea = sora_totk_cfg("TOTK_SORA_NET_ESANIM"), *ef = sora_totk_cfg("TOTK_SORA_NET_ESFACE");
    TES.anim_on = !(ea && *ea == '0'), TES.face_on = !(ef && *ef == '0');
    // (s325 main session) esync ON by default in the Tears co-op build (LoK's own default stays 0); the start keys
    // (TOTK_SORA_NET_SET, read right after this in tnet_set_keys) still win: esync=0 = off
    g_net_esync = TES_ESYNC_DEFAULT;
    NETES.c.no_extrap = tes_no_extrap;   // (s326 handover: read only with LoK's `netsmooth` on)
    LOG("[tnet] stage 3c: esync compiled default %s in the Tears co-op build (TOTK_SORA_NET_SET=esync=0 = off); this start: %s", TES_ESYNC_DEFAULT ? "ON" : "off",
        tes_esync_start(sora_totk_cfg("TOTK_SORA_NET_SET")) ? "on" : "off");
    const char *ec = sora_totk_cfg("TOTK_SORA_NET_ESVCHECK");
    TES.check_on = !(ec && *ec == '0');
    const char *ew = sora_totk_cfg("TOTK_SORA_NET_ESWPNLOG");
    TES.wpn_log = ew && *ew == '1';
    if (TES.wpn_log) TES.objects = (int (*)(SoraTotkEnemy *, int, float))(void *)GetProcAddress(x, "sora_totk_objects");
    // (s325 tcoop03f) TOTK_SORA_NET_ESNOREACT=1: a puppet takes the shared hit's HP (EDMG) without its own hit reaction, as a
    // LoK puppet (brain off: BotW's reactions are its AI's); the owner's reaction reaches it as the owner's verb. Off = no call.
    const char *en = sora_totk_cfg("TOTK_SORA_NET_ESNOREACT");
    TES.noreact_on = en && *en ? *en == '1' : TES_NOREACT_DEFAULT;   // (the start key wins: 0 = off, 1 = on)
    if (TES.noreact_on) {
        TES.noreact = (int (*)(int, uint32_t *))(void *)GetProcAddress(x, "sora_totk_ai_noreact");
        int k = TES.noreact ? TES.noreact(1, NULL) : -1;
        LOG("[tnet] stage 3c: no own hit reaction on a puppet (TOTK_SORA_NET_ESNOREACT, compiled default %d): %s", TES_NOREACT_DEFAULT, k == 1 ? "on (sora_totk_ai_noreact)"
            : k == 0 ? "OFF: the soraai sites are off (TOTK_SORA_AI=0 at start)" : "OFF: this totk.exe has no sora_totk_ai_noreact");
        if (k != 1) TES.noreact = NULL;
    }
    // (s327 flinchclass) TOTK_SORA_NET_ESNOELEM=1: the same for the elemental reactions 0xa7..0xa9 (LoK: a puppet's brain is
    // off, and mgelem asks no element reaction on a puppet: sora_totk_magicelem.h reads the same key). Off = no call.
    const char *el = sora_totk_cfg("TOTK_SORA_NET_ESNOELEM");
    if (el && *el ? *el == '1' : TES_NOELEM_DEFAULT) {
        TES.noelem = (int (*)(int, uint32_t *))(void *)GetProcAddress(x, "sora_totk_ai_noelem");
        int k = TES.noelem ? TES.noelem(1, NULL) : -1;
        LOG("[tnet] stage 3c: no own elemental reaction on a puppet (TOTK_SORA_NET_ESNOELEM, compiled default %d): %s", TES_NOELEM_DEFAULT, k == 1 ? "on (sora_totk_ai_noelem)"
            : k == 0 ? "OFF: the soraai sites are off (TOTK_SORA_AI=0 at start)" : "OFF: this totk.exe has no sora_totk_ai_noelem");
        if (k != 1) TES.noelem = NULL;
    }
    // (s336 esguard, J3 #1) TOTK_SORA_NET_ESGUARD: a puppet next to our own player keeps its own brain (tes_guard). 0 = off.
    const char *eg = sora_totk_cfg("TOTK_SORA_NET_ESGUARD");
    TES.guard_on = eg && *eg ? *eg == '1' : TES_GUARD_DEFAULT;   // (the start key wins: 0 = off, 1 = on)
    LOG("[tnet] stage 3c: a puppet closer than %.0f m to you keeps its own brain, until %.0f m (TOTK_SORA_NET_ESGUARD, compiled default %d): %s", TES_GUARD_IN_M,
        TES_GUARD_OUT_M, TES_GUARD_DEFAULT, TES.guard_on ? "on" : "off");
    const char *e = sora_totk_cfg("TOTK_SORA_NET_AIMODE");
    TES.mode = e && *e ? atoi(e) : 3;
    if (TES.mode < 1 || TES.mode > 4) TES.mode = 3;
    uint32_t st[7];
    TES.sites = TES.ai_set && TES.ai_stats && TES.vel && TES.ai_stats(st) == 1 && TE.rd;
    TES.inited = true;
    LOG("[tnet] stage 3c: enemy sync exe side %s (brain off = sora_totk_ai_set mode %d, move = the Cct lift sora_totk_enemy_vel; "
        "the owner's verb %s%s, facing %s; teleport: not yet); LoK's key esync decides",
        TES.sites ? "READY" : !TES.ai_set ? "OFF: this totk.exe has no sora_totk_ai_set" : "OFF: the soraai sites are off (TOTK_SORA_AI=0 at start, or a totk.exe before s325 tcoop06: start it with TOTK_SORA_AI=1)", TES.mode,
        !TES.anim_on ? "off (TOTK_SORA_NET_ESANIM=0)" : TES.verb ? "on (sora_totk_ai_verb)" : "OFF (this totk.exe has no sora_totk_ai_verb)",
        TES.anim_on && TES.verb ? (TES.check_on ? " + read back" : " (no read back: TOTK_SORA_NET_ESVCHECK=0)") : "",
        !TES.face_on ? "off (TOTK_SORA_NET_ESFACE=0)" : TES.face ? "on (sora_totk_enemy_face)" : "OFF (this totk.exe has no sora_totk_enemy_face)");
}
// every world update after te_tick: renew the brain-off of the puppets still loaded (the exe lapses them after 90 updates)
// (s336 esleak) free the rows of enemies that left (tes_row_free_due); every update with the world up, before the brain renewal
static void tes_sweep(void) {
    for (int i = 0; i < 48; i++) {
        TesRow *r = &TES.r[i];
        if (!r->used) continue;
        TeRow *w = te_row_by_hid(r->hid);
        int here = w != NULL, dead = w && w->life_ok && w->life <= 0;
        if (!tes_row_free_due(here, dead, r->off, &r->miss)) continue;
        if (g_net_esynclog) LOG("[esync] hid=%08x row freed (%s for %d looks%s)", r->hid, here ? "dead here" : "not loaded here", TES_FREE_MISS, r->off ? ", was a puppet" : "");
        memset(r, 0, sizeof *r);
        TES.st.freed++, TES.said_full = false;
    }
}
static void tes_tick(void) {
    tes_sweep();   // (s336 esleak)
    if (!TES.sites) return;
    for (int i = 0; i < 48; i++) {
        TesRow *r = &TES.r[i];
        if (!r->used || !r->off) continue;
        TeRow *w = te_row_by_hid(r->hid);
        if (!w || w->actor != r->actor) continue;   // (not loaded: it lapses in the exe; LoK tells brain(0) again on reload)
        if (w->life_ok && w->life <= 0) {   // (LoK esx_resolve: a dying enemy's own brain runs its death)
            TES.ai_set(w->actor, w->id, 0), TES.vel(w->actor, w->id, 0, 0, 0, 0), r->off = false;
            if (g_net_esynclog) LOG("[esync] hid=%08x %s died here: its brain is back on for its death", r->hid, w->name);
            continue;
        }
        if (tes_guard_hold(r, w)) continue;   // (s336 esguard: it came next to our player as a puppet: its brain is back on)
        if (TES.ai_set(w->actor, w->id, TES.mode) == 1) TES.st.renew++;
    }
}
static void tes_stats_line(void) {
    uint32_t a[7] = {0};
    if (TES.ai_stats) TES.ai_stats(a);
    int off = 0, used = 0;
    float err = 0;
    const TesRow *m = NULL;
    for (int i = 0; i < 48; i++) used += TES.r[i].used;   // (s336 esleak)
    for (int i = 0; i < 48; i++)
        if (TES.r[i].used && TES.r[i].off) {
            off++, err = fmaxf(err, TES.r[i].err);
            if (TES.r[i].applied && (!m || TES.r[i].err >= m->err)) m = &TES.r[i];
        }
    static unsigned m_last;   // (a puppet that did not move since the last line: no new line)
    if (m && g_net_esynclog && m->applied != m_last && (m_last = m->applied, true))
        LOG("[esync] puppet hid=%08x here %.2f %.2f %.2f, owner's %.2f %.2f %.2f (gap %.2f m, %u moves)", m->hid, m->at[0], m->at[1], m->at[2], m->tgt[0],
            m->tgt[1], m->tgt[2], m->err, m->applied);
    // (s325 tcoop03e, TOTK_SORA_NET_ESWPNLOG=1, a lab log) the weapons by each synced enemy (owner or puppet): held (moves
    // with it, < 3 m) or, for 10 s after it left the list (died), dropped (< 8 m of where it was last seen)
    if (TES.wpn_log && TES.objects && g_net_esynclog) {
        static SoraTotkEnemy ob[64];
        static float at[48][3];
        static char nm[48][40];
        static uint8_t gone_s[48];   // 0 = never seen; 1 = seen and listed; 2.. = seconds since it left the list (+1)
        int no = TES.objects(ob, 64, 150.0f);
        for (int i = 0; i < 48; i++) {
            const TesRow *r = &TES.r[i];
            if (!r->used) { gone_s[i] = 0; continue; }
            TeRow *w = te_row_by_hid(r->hid);
            float pp[3];
            bool live = w && w->actor && TE.rd(w->actor + 0x2b4, pp, 12) && w->life_ok && w->life > 0;
            if (live) memcpy(at[i], pp, sizeof pp), snprintf(nm[i], sizeof nm[i], "%s", w->name), gone_s[i] = 1;
            else if (!gone_s[i] || gone_s[i] > 11) continue;
            else memcpy(pp, at[i], sizeof pp), gone_s[i]++;
            for (int j = 0; j < no; j++) {
                if (strncmp(ob[j].name, "Weapon_", 7)) continue;
                float dx = ob[j].pos[0] - pp[0], dy = ob[j].pos[1] - pp[1], dz = ob[j].pos[2] - pp[2], dd = sqrtf(dx * dx + dy * dy + dz * dz);
                if (dd < (live ? 3.0f : 8.0f))
                    LOG("[esync] hid=%08x %s %s at %.2f %.2f %.2f: %s id %u at %.2f %.2f %.2f (%.2f m, life %d, state %d)", r->hid, nm[i],
                        !live ? "died / left, last seen" : r->off ? "puppet" : "here", pp[0], pp[1], pp[2], ob[j].name, ob[j].id, ob[j].pos[0], ob[j].pos[1], ob[j].pos[2], dd,
                        ob[j].life, ob[j].state);
            }
        }
    }
    uint32_t vs[4] = {0}, nr[3] = {0}, ne[3] = {0}, gd[3] = {TES.st.guard, TES.st.guard_refused, TES.st.pup_guard};   // (s336 esguard)
    if (TES.verb_stats) TES.verb_stats(vs);
    if (TES.noreact) TES.noreact(-1, nr);   // (s325 tcoop03f, TOTK_SORA_NET_ESNOREACT=1 only)
    if (TES.noelem) TES.noelem(-1, ne);     // (s327 flinchclass, TOTK_SORA_NET_ESNOELEM=1 only)
    LOG("[tnet] 1 s stage 3c: esync %s; puppets %d (brain off %u, on %u, refused %u, renewed %u), puppet moves %u (snap %u, not off %u, no lift %u), "
        "max gap %.2f m; reads %u (failed %u); exe: root skips %u, graph caps %u, verb-layer skips %u, lapsed %u, puppets %u; sensor calls %u; "
        "owner's verbs started %u (again %u, refused %u; exe ran %u, started %u, not %u; read back %u, asked again %u, gave up %u), facing %u (refused %u), at rest %u%s%s",
        g_net_esync ? (NETES.active ? "on" : "on (idle)") : "off", off, TES.st.brain_off, TES.st.brain_on, TES.st.brain_refused, TES.st.renew,
        TES.st.pup, TES.st.pup_snap, TES.st.pup_notoff, TES.st.pup_nolift, err, TES.st.reads, TES.st.read_fail, a[1], a[2], a[3], a[4], a[6], TES.st.sensor,
        TES.st.verb, TES.st.verb_again, TES.st.verb_refused, vs[0], vs[1], vs[2], TES.st.vc_ok, TES.st.vc_retry, TES.st.vc_lost, TES.st.face, TES.st.face_refused, TES.st.rest, tes_noreact_txt(TES.noreact != NULL, nr),
        tes_noelem_txt(TES.noelem != NULL, ne));
    // (s336 lab j8r1: the guard part at the end of the line above was cut by LOG's 512-byte line: its own line now)
    const char *gt = tes_guard_txt(TES.guard_on, gd);
    if (*gt) LOG("[tnet] 1 s stage 3c guard: %s", gt + 2);
    // (s336 esleak) the row table's counts, on their own line too (only once a row was freed or refused)
    const char *rt = tes_rows_txt(used, TES.st.freed, TES.st.full);
    if (*rt) LOG("[tnet] 1 s stage 3c rows: %s", rt + 2);
}
