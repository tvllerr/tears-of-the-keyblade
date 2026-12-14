// Sora in TotK (Tears of the Keyblade), s337 tgear: co-op, the game weapon a FRIEND holds is drawn on his Sora (Duet D5 feature 5
// part B; LoK sora_net_gear.h + sora_net_gear_draw.h, user s289 "so the other sora in multiplayer can see sora holding the breath of
// the wild weapons instead of them being invisible"). Co-op driver only (SORA_TOTK_NET); included by sora_totk_net.h BEFORE
// sora_totk_netav.h (av_slot_tick calls tng_pose). Uses sora_totk_gear.h (GS / GH / gr_wpn / gr_hand_off) and LoK's vendored
// NET_GEAR glue (net_gear_local / net_gear_hand, compiled in through sora_net.h: it already sends "nothing" lists today).
//   B2 ours    tng_local (sora_totk.c, right after gear_hand: LoK sora.c calls net_gear_local right after wpn_tick): the weapon
//              Sora swings (GS.wpn.actor while gr_wpn_active) and whether it is in his hand now (GH.hand = LoK g_wpn_hand).
//   B3 theirs  per friend slot k: ONE TotK weapon actor of that name, made by name (exe sora_totk_actor_create, as the AI node
//              ExecuteGenericRequestCreateActor; s336 probe VERIFIED), its MODEL moved every update onto his grip bone (228)
//              as the local Sora's own weapon sits (gr_hand_off + runtime/sora_attach.h sora_attach_mtx on the grip in the world:
//              tng_grip_world) through the exe's attach bridge (sora_totk_attach_world, slot 12 + k). His Keyblade is hidden
//              while it is shown (LoK: NF_WEAPON && !gear). Deleted (sora_totk_actor_delete) when he sheathes / changes weapon /
//              leaves / is hidden or far / a load (Blood Moon, fast travel, a shrine) / our net goes off.
//   body       a created weapon is a real TotK actor with a physics body that Link CAN pick up when it is in reach (s337 B1
//              MEASURED: held 0.7 m in front of Link, one A press took it into the pouch, TotK's "Tree Branch" window). So its
//              body is held TNG_HOLD_UP above the higher of his feet and Link's by a velocity servo (sora_totk_body_vel =
//              RigidBody::setLinearVelocity every update; B1 MEASURED: it holds within ~0.1 m), deleted at once if Link still
//              comes within TNG_GUARD_M of it, and deleted if it ends up TNG_FAR_M from its point. Only its MODEL is drawn on his
//              hand: the hook writes the model's matrix (B1 MEASURED: drawn where written while the body was 6 m away).
//   fused      a fused weapon is two actors in TotK (sora_totk_gear.h header): only the BASE weapon is made + drawn (no LoK answer).
// Key TOTK_SORA_NET_GEAR (ini sora_net_gear), default TNG_KEY_DEFAULT 0: 0 = net_gear_local never called (LoK's empty list as
// today), no actor made, no attach call: exactly as before. TOTK_SORA_NET_SET=netgearlog=1 = LoK's per-change lines; ours: "[tgear]".
// Test (single copy): TOTK_SORA_NET_SET=netloop=1 draws our own Sora as friend 1 beside us (LoK loopback), weapon included.
// TEST AID (labs only, never for players): TOTK_SORA_NET_GEAR_TEST=<world s>:k|w[,...] = at that world second Sora's Weapons slot
// goes to the Keyblade (k) / the TotK weapon (w), as the KH2 Equipment picker's own choice (sora_totk_gear.h gr_pick wpn_set 2 / 1).
#pragma once
#include "sora_totk_netgear_core.h"
#include "sora_attach.h"   // (runtime/: sora_attach_mtx, the pure model matrix the local Sora's weapon uses)

#ifndef TNG_KEY_DEFAULT
#define TNG_KEY_DEFAULT 0      // (s337 tgear: 0 until the two-copy lab passes; user pick: what passes ships ON)
#endif
#define TNG_POSE_BUF 512

static int g_tng_key = TNG_KEY_DEFAULT;
static struct {
    bool bound, exe_ok, said;
    int (*attach)(int, uint64_t, uint32_t, const float *, int);
    void (*detach)(int);
    int (*shown)(int);
    int (*create)(const char *, const float *, float);
    int (*poll)(uint64_t *);
    int (*cancel)(void);   // (sora_totk_actor_create_cancel; NULL = an older exe: the 10 s give-up only logs)
    int (*del)(uint64_t, uint32_t, int);
    int (*vel)(uint64_t, uint32_t, const float *);
    int (*rd)(uint64_t, void *, uint32_t);
    int (*nbones)(int);
    bool (*slot_pose)(int, int, float, float *);
    TngSlot s[TNG_FRIENDS];
    struct { unsigned posed; char want[TNG_NAME_MAX + 1]; float mtx[12], feet[3]; bool mtx_ok; } p[TNG_FRIENDS];   // av_slot_tick's record
    int asking;            // k + 1 while the exe's one create request is ours
    uint64_t ask_at;
    unsigned upd;          // tng_tick count (a record of this update = posed == upd)
    bool was_live;
    float pose[TNG_POSE_BUF * 12];
    struct { unsigned made, asked, ask_busy, ask_no, failed, deleted, del_no, lost, toofar, guard, quiet, quiet_skip, attach_no, vel_no, shown_upd, hidden_upd; } st;
} TNG;

static void tng_bind(void) {
    if (TNG.bound) return;
    TNG.bound = true;
    HMODULE x = GetModuleHandleA(NULL);
    TNG.attach = (int (*)(int, uint64_t, uint32_t, const float *, int))(void *)GetProcAddress(x, "sora_totk_attach_world");
    TNG.detach = (void (*)(int))(void *)GetProcAddress(x, "sora_totk_detach");
    TNG.shown = (int (*)(int))(void *)GetProcAddress(x, "sora_totk_attach_shown");
    TNG.create = (int (*)(const char *, const float *, float))(void *)GetProcAddress(x, "sora_totk_actor_create");
    TNG.poll = (int (*)(uint64_t *))(void *)GetProcAddress(x, "sora_totk_actor_create_poll");
    TNG.cancel = (int (*)(void))(void *)GetProcAddress(x, "sora_totk_actor_create_cancel");
    TNG.del = (int (*)(uint64_t, uint32_t, int))(void *)GetProcAddress(x, "sora_totk_actor_delete");
    TNG.vel = (int (*)(uint64_t, uint32_t, const float *))(void *)GetProcAddress(x, "sora_totk_body_vel");
    TNG.rd = (int (*)(uint64_t, void *, uint32_t))(void *)GetProcAddress(x, "sora_totk_mem_read");
    TNG.nbones = (int (*)(int))(void *)GetProcAddress(x, "sora_draw_actor_bone_count");
    TNG.slot_pose = (bool (*)(int, int, float, float *))(void *)GetProcAddress(x, "sora_draw_actor_slot_pose");
    TNG.exe_ok = TNG.attach && TNG.detach && TNG.shown && TNG.create && TNG.poll && TNG.del && TNG.vel && TNG.rd && TNG.nbones && TNG.slot_pose;
}

static struct { double t; char what; } g_tngt[4];
static int g_ntngt;
static void tng_test_tick(void) {   // (TEST AID)
    double t = g_ntngt ? sora_totk_world_s() : -1;
    for (int i = 0; i < g_ntngt; i++) {
        if (g_tngt[i].t < 0 || t < g_tngt[i].t) continue;
        g_tngt[i].t = -1;
        g_wpn_use = g_tngt[i].what == 'w';
        LOG("[tgear] TEST AID: world %.2f s: Sora's Weapons slot -> %s (as the KH2 picker)", t, g_wpn_use ? "the TotK weapon" : "the Keyblade");
    }
}

static void tng_init(void) {
    const char *e = sora_totk_cfg("TOTK_SORA_NET_GEAR_TEST");
    for (const char *p = e; p && *p && g_ntngt < 4;) {
        char *end;
        double t = strtod(p, &end);
        if (end == p || *end != ':' || (end[1] != 'k' && end[1] != 'w')) break;
        g_tngt[g_ntngt].t = t, g_tngt[g_ntngt].what = end[1], g_ntngt++;
        p = end[2] == ',' ? end + 3 : end + 2;
    }
    if (g_ntngt) LOG("[tgear] TEST AID: %d Weapons slot change(s) from world %.1f s", g_ntngt, g_tngt[0].t);
    e = sora_totk_cfg("TOTK_SORA_NET_GEAR");
    if (e && *e) g_tng_key = atoi(e) != 0;
    if (g_tng_key) tng_bind();
    LOG("[tgear] netgear %d (TOTK_SORA_NET_GEAR, default %d): %s%s", g_tng_key, TNG_KEY_DEFAULT,
        g_tng_key ? "our TotK weapon goes to the friends (LoK NET_GEAR), a friend's is made as a TotK actor and drawn in his Sora's hand"
                  : "off: nothing sent but LoK's empty list, no friend's weapon made (as before)",
        g_tng_key && !TNG.exe_ok ? "; this totk.exe lacks sora_totk_attach_world / the item calls: NOTHING made (NEEDS EXE RELINK)" : "");
}

// B2 (sora_totk.c after gear_hand, every world update): LoK sora.c net_gear_local(g_wpn_cur.def ? actor : NULL, g_wpn_hand)
static void tng_local(void) {
    if (g_ntngt) tng_test_tick();
    if (!g_tng_key) return;   // (key 0: never called = LoK's empty list, as before)
    bool use = gr_wpn_active() && !g_wpn_fake && GS.wpn.actor[0];
    net_gear_local(use ? GS.wpn.actor : NULL, use && GH.hand);
}

// (tloot) is <actor> one of our friends' weapons? (they are spawned Weapon_ actors near nobody's enemy: never loot)
static bool tgear_owns(uint64_t actor) {   // (sora_totk_netloot.h tlt_look skips these, review337c B6)
    for (int k = 0; actor && k < TNG_FRIENDS; k++)
        if (TNG.s[k].st == TNG_HAVE && TNG.s[k].actor == actor) return true;
    return false;
}
// (tloot) the exe's one create request is ours now: loot's tlt_unstick must leave it alone (review337c B1; we cancel our own after
// 10 s in tng_tick)
static bool tgear_asking(void) { return TNG.asking != 0; }

// (sora_totk_netav.h av_slot_tick, after his slot / clock are final, before his Keyblade is set) records what to draw for friend
// k this update and his grip in the world. True = our actor of his weapon was moved onto his hand lately: hide his Keyblade.
static bool tng_pose(int k, int body, int id, bool bonepose, int slot, float clock, const float feet[3], float yaw, uint64_t now) {
    if (!g_tng_key || k < 0 || k >= TNG_FRIENDS || !TNG.exe_ok) return false;
    const char *hand = net_gear_hand(k, now);
    const GrWpn *w = hand ? gr_wpn(hand) : NULL;
    const char *want = tng_want(true, body, hand, w && !gr_kb_only(w));
    TNG.p[k].posed = TNG.upd, TNG.p[k].mtx_ok = false;
    snprintf(TNG.p[k].want, sizeof TNG.p[k].want, "%s", want ? want : "");
    memcpy(TNG.p[k].feet, feet, sizeof TNG.p[k].feet);
    if (want && !bonepose) {   // (bone pose: no grip of the action pose; LoK ngd_pick draws no weapon that frame)
        int nb = TNG.nbones(id), grip = nb == 241 ? 229 : 228;   // (sora_draw_win.c GRIP_BONE_OF; Tears has no Roxas)
        float g[12], off[8];
        if (nb > grip && nb <= TNG_POSE_BUF && TNG.slot_pose(id, slot, clock, TNG.pose) && tng_grip_world(TNG.pose + grip * 12, feet, yaw, KH_SCALE, g)) {
            gr_hand_off(w, off);
            sora_attach_mtx(g, off, TNG.p[k].mtx);
            TNG.p[k].mtx_ok = true;
        }
    }
    return TNG.s[k].st == TNG_HAVE && TNG.p[k].mtx_ok && TNG.shown(TNG_SLOT0 + k);   // (a hidden frame: his Keyblade, as LoK)
}

static void tng_delete(int k, const char *why) {
    TngSlot *s = &TNG.s[k];
    if (s->st != TNG_HAVE) return;
    TNG.detach(TNG_SLOT0 + k);
    int r = TNG.del(s->actor, s->id, 0);
    if (r == 1) TNG.st.deleted++; else TNG.st.del_no++;
    LOG("[tgear] friend %d: %s deleted (%s): %s", k + 1, s->name, why, r == 1 ? "asked" : r == -2 ? "already gone" : "REFUSED by the exe");
    s->st = TNG_NONE, s->actor = 0, s->id = 0, s->retry_at = GetTickCount64() + TNG_RETRY_MS;
}

static void tng_stats(void) {
    if (!g_tng_key) return;
    char t[200] = "";
    for (int k = 0; k < TNG_FRIENDS; k++)
        if (TNG.s[k].st != TNG_NONE || TNG.p[k].want[0])
            snprintf(t + strlen(t), sizeof t - strlen(t), "; friend %d %s %s", k + 1, TNG.s[k].st == TNG_HAVE ? "HAS" : TNG.s[k].st == TNG_ASK ? "asked" : "wants",
                     TNG.s[k].st != TNG_NONE ? TNG.s[k].name : TNG.p[k].want);
    LOG("[tgear] stats: made %u, asked %u (busy %u, refused %u), failed %u, deleted %u (refused %u), LOST %u, far %u, Link-near %u (quiet %u), attach refused %u, "
        "vel refused %u, shown updates %u, hidden updates %u%s", TNG.st.made, TNG.st.asked, TNG.st.ask_busy, TNG.st.ask_no, TNG.st.failed, TNG.st.deleted,
        TNG.st.del_no, TNG.st.lost, TNG.st.toofar, TNG.st.guard, TNG.st.quiet, TNG.st.attach_no, TNG.st.vel_no, TNG.st.shown_upd, TNG.st.hidden_upd, t);
}

// (sora_totk_net.h tnet_frame, after avatar_tick: game thread, every update) live = the world runs (no load, Link there)
static void tng_tick(bool live, uint64_t now) {
    if (!g_tng_key || !TNG.exe_ok) return;
    if (TNG.was_live && !live) LOG("[tgear] a load / no world: every friend's weapon deleted (never kept over a load)");
    TNG.was_live = live;
    if (TNG.asking) {   // our one create request: made -> held for that friend, or deleted at once
        uint64_t a = 0;
        int ps = TNG.poll(&a), k = TNG.asking - 1;
        TngSlot *s = &TNG.s[k];
        if (ps == 3 || ps == 4 || ps == 0) {
            TNG.asking = 0;
            uint32_t id = 0;
            if (a && TNG.rd(a + 0x10, &id, 4) != 1) id = 0;   // ([actor + 0x10] = its pool unit id)
            const char *want = TNG.p[k].posed == TNG.upd && TNG.p[k].want[0] ? TNG.p[k].want : NULL;
            if (ps == 3 && a && id && tng_made_keep(s, want, live, now)) {
                s->st = TNG_HAVE, s->actor = a, s->id = id, s->fails = 0, TNG.st.made++;
                LOG("[tgear] friend %d: %s made (actor %llx id %u, %.2f s after the ask): drawn in his Sora's hand", k + 1, s->name,
                    (unsigned long long)a, id, (double)(now - TNG.ask_at) / 1000.0);
            } else if (ps == 3 && a && id) {
                int r = TNG.del(a, id, 0);
                TNG.st.deleted++;
                LOG("[tgear] friend %d: %s made but no longer wanted: deleted at once (%d)", k + 1, s->name, r);
                s->st = TNG_NONE, s->retry_at = now + TNG_RETRY_MS;
            } else {
                TNG.st.failed++;
                LOG("[tgear] friend %d: %s NOT made (poll %d, actor %llx id %u): tried again in %d s", k + 1, s->name, ps, (unsigned long long)a, id,
                    TNG_FAIL_MS / 1000);
                tng_failed(s, s->name, now);
            }
        } else if (now - TNG.ask_at > 10000 && !TNG.said) {   // (review337c B1: loot's unstick skips our ask now, so we free it)
            TNG.said = true;
            if (TNG.cancel) {
                TNG.cancel(), TNG.asking = 0, TNG.st.failed++;
                LOG("[tgear] friend %d: %s still not made after 10 s: the ask cancelled, tried again in %d s", k + 1, s->name, TNG_FAIL_MS / 1000);
                tng_failed(s, s->name, now);
            } else LOG("[tgear] friend %d: %s still not made after 10 s (no cancel export: the request stays ours until the game answers)", k + 1, s->name);
        }
    }
    for (int k = 0; k < TNG_FRIENDS; k++) {
        TngSlot *s = &TNG.s[k];
        const char *want = TNG.p[k].posed == TNG.upd && TNG.p[k].want[0] ? TNG.p[k].want : NULL;
        if (s->st == TNG_HAVE) {   // gone without our delete (picked up? its own fall? the game's far delete): forgotten, counted
            uint32_t id = 0;
            if (TNG.rd(s->actor + 0x10, &id, 4) != 1 || id != s->id) {
                TNG.st.lost++;
                LOG("[tgear] friend %d: %s actor %llx GONE without our delete (picked up / taken by the game?): forgotten", k + 1, s->name,
                    (unsigned long long)s->actor);
                TNG.detach(TNG_SLOT0 + k);
                tng_lost(s, now);
                if (s->lost == TNG_MAX_LOST) LOG("[tgear] friend %d: %s removed by the game %d times: given up for that name (his Keyblade)", k + 1, s->fail_name, s->lost);
            }
        }
        tng_seen(s, want, now);
        int d = tng_decide(s, want, live, !TNG.asking, now);
        if (d == TNG_DO_DELETE) tng_delete(k, !live ? "a load" : !want ? "sheathed / hidden / left" : "another weapon");
        else if (d == TNG_DO_CREATE && tng_quiet(s, TNG.p[k].feet, now)) TNG.st.quiet_skip++;
        else if (d == TNG_DO_CREATE) {
            float at[3];
            tng_hold_point(TNG.p[k].feet, live ? g_tnet_body : NULL, at);
            int r = TNG.create(want, at, 0);
            TNG.st.asked++;
            if (r == 1) {
                s->st = TNG_ASK, snprintf(s->name, sizeof s->name, "%s", want), TNG.asking = k + 1, TNG.ask_at = now, TNG.said = false, s->want_at = now;
                LOG("[tgear] friend %d holds %s: asked the game to make one at %.2f %.2f %.2f", k + 1, want, at[0], at[1], at[2]);
            } else if (r == -1) {
                TNG.st.ask_busy++, s->retry_at = now + 300;   // (the exe's one request is busy: tloot's, or no game thread now)
            } else {
                TNG.st.ask_no++;
                LOG("[tgear] friend %d: the game refused to make %s (%d)", k + 1, want, r);
                tng_failed(s, want, now);
            }
        } else if (d == TNG_DO_KEEP) {
            float body[3], v[3], h[3];
            bool rd = TNG.rd(s->actor + 0x2b4, body, sizeof body) == 1;   // ([actor + 0x2b4] = its place, sora_item.h)
            tng_hold_point(TNG.p[k].feet, g_tnet_body, h);
            if (rd && tng_link_near(body, g_tnet_body)) {
                TNG.st.guard++;
                tng_delete(k, "Link came within reach of its body");
                if (tng_bad(s, TNG.p[k].feet, now)) TNG.st.quiet++, LOG("[tgear] friend %d: deleted %d times in %d s here: no %s for %d s or until he moves %.0f m (his Keyblade)", k + 1, TNG_BAD_N, TNG_BAD_WIN_MS / 1000, s->name[0] ? s->name : "weapon", TNG_BAD_WAIT_MS / 1000, TNG_BAD_MOVE_M);
                continue;
            }
            if (rd && !tng_servo(body, h, v)) {
                TNG.st.toofar++;
                tng_delete(k, "its body is far from its hold point");
                if (tng_bad(s, TNG.p[k].feet, now)) TNG.st.quiet++, LOG("[tgear] friend %d: deleted %d times in %d s here: no weapon for %d s or until he moves %.0f m (his Keyblade)", k + 1, TNG_BAD_N, TNG_BAD_WIN_MS / 1000, TNG_BAD_WAIT_MS / 1000, TNG_BAD_MOVE_M);
                continue;
            }
            if (!rd || TNG.vel(s->actor, s->id, v) != 1) TNG.st.vel_no++;
            float hid[12];
            bool on = want && TNG.p[k].mtx_ok;   // (want = posed this update; else a short gap: hidden at his last feet)
            if (!on) tng_hidden_mtx(TNG.p[k].feet, hid), TNG.st.hidden_upd++;
            if (TNG.attach(TNG_SLOT0 + k, s->actor, s->id, on ? TNG.p[k].mtx : hid, 0) != 1) TNG.st.attach_no++;
            if (on && TNG.shown(TNG_SLOT0 + k)) TNG.st.shown_upd++;
        }
    }
    TNG.upd++;
    static uint64_t next_stats;
    if (now >= next_stats) {
        if (next_stats) tng_stats();
        next_stats = now + 10000;
    }
}

static void tng_unload(void) {   // (our net off / the DLL going: nothing of ours stays in the world)
    if (!g_tng_key || !TNG.exe_ok) return;
    if (TNG.asking && TNG.cancel) TNG.cancel(), LOG("[tgear] unload: our pending ask cancelled");   // (review337c B7: else made with no owner)
    TNG.asking = 0;
    for (int k = 0; k < TNG_FRIENDS; k++) tng_delete(k, "the net is going off");
}

