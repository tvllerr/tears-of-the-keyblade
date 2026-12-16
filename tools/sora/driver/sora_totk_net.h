// Sora in TotK (Tears of the Keyblade), co-op STAGES 0 + 1 (s324 tcoop01, plan D:/SoraBotW/recon/s324/S324_HELPER_TCOOPPLAN.md):
// Legend of Kairi's net core (Sora in BotW runtime/sora_net.h + everything it includes: UDP socket, reliable layer, Noise
// room key, room story / leader, peer table, SNAP, events, HELLO / BYE, pins) compiled into the CO-OP driver as it is,
// through -I (build_driver.sh, SORA_TOTK_NET=1). Only the glue is Tears':
//   B3  the settings: LoK's getenv("SAVAGEWIND_SORA_NET*") read through the exe's cfg (sora_totk_cfg) as TOTK_SORA_NET*
//       (tnet_env below); LoK's Melty / exe-only names = unset (no Melty room in Tears yet, stage 8).
//   B1  the sora.c parts sora_net.h calls, as LoK's host test runtime/test/net_glue_test.c stubs them: no remote party
//       (stage 2), no fire sync (stage 3), no "menus don't pause" (stage 4). Every exe call of LoK's net files goes through
//       GetProcAddress (linkpos_edmg_*, linkpos_esync_*, the SwApi, test_warp_hour ...): totk.exe has none of them, so
//       shared enemy HP, enemy sync, kills, loot, world flags, objects, horses and the room clock say once that the exe
//       lacks them and stay idle (stage 3+).
//   D2  net_fill: the SNAP from the driver's own state (S, FM, KBT, GU, MI ...), LoK sora.c net_fill's fields.
//   B2  the tick: tnet_frame after every driver update (sora_totk.c wraps sora_mod_frame), tnet_present from the paused
//       tick (sora_mod_present: TotK's pause stops the player update; without it a friend drops after LoK's 10 s quiet),
//       tnet_unload (BYE, port free) from sora_mod_unload.
//   D1  the friend's Sora: sora_totk_netav.h (LoK sora_net_avatar.h by copy, same names).
// (s324 tcoop02, STAGE 2, plan rows D2 / E1 / F1 / F2 / G1 / G2):
//   E1  every KH2 effect + world sound of ours goes to the friends as an event (sora_totk_netfx.h: LoK's fx_event_g / fx_move_g
//       / fx_kill_g / fx_fadeout_g wrappers; sora_totk_sfx.c: sfx_event_g / sfx_play_at_g) and theirs play here
//       (sora_totk_netav.h): so his magic, Drive Form entries, party Limits and summons' fx + sounds show on our screen
//   F1  his Drive Form / Mickey body + his outfit (net_fill body / outfit; netav loads the same bake pairs with the "/./" path)
//   F2  the bone block: the mimic's Link joints (climb / swim / ride / down / ...) in LoK's 24 joints (NET_BONE_LINK), drawn on
//       his body here with LoK's retarget (netav av_bone_draw)
//   G1  his Donald + Goofy (or the stand-ins he picked): the party block (LoK pcap, sora_net_pcap.h) + sora_totk_netparty.h;
//       LoK's party damage cut while a friend is connected (pmpdmg, x25 %) + LoK's "one party member per player" rule
//   his Keyblades' own ribbon look + the forms' own ribbons + 8 exe ribbons (friends 2 / 3 too), his sounds panned with
//   LoK's distance falloff (sora_totk_sfx.c g_tnet_sfx_listener).
//   TOTK_SORA_NET_PMPDMG=<pct>  (LoK "set pmpdmg", default 25) the party's damage x pct while a friend is connected (100 = off)
//   TOTK_SORA_NET_BONE=0        (LoK "set netbone 0") no bone block sent: a friend's climb / swim shows his idle / fall
// Build switch SORA_TOTK_NET (build_driver.sh: SORA_TOTK_NET=1, default OFF = this file is not compiled at all: the single
// player driver is byte-for-byte today's source). In the co-op driver net is still OFF until TOTK_SORA_NET=1.
//   TOTK_SORA_NET=1            on at start (LoK SAVAGEWIND_SORA_NET); unset / 0 = no socket, nothing sent
//   TOTK_SORA_NET_NAME=<s>     the name over your head on the friend's screen (default "Sora")
//   TOTK_SORA_NET_PORT=<n>     UDP port (Tears default 7792, GUESS pick: off LoK's 7790 so both games can run on one PC)
//   TOTK_SORA_NET_PEERS=ip[:port],...   the friends' addresses (pins)
//   TOTK_SORA_NET_KEY=<passphrase>      the room key, REQUIRED (LoK: no key = nobody joins), the same on every copy
//   TOTK_SORA_NET_RELEASE=<id> the release id in the HELLO (default "tears-dev": a Tears copy never joins a LoK room)
//   TOTK_SORA_NET_BIND=127.0.0.1        lab only: bind to this PC only (two copies on one PC, no firewall prompt)
//   TOTK_SORA_NETLOG=1         (log key, default 0) one "[tnet]" line a second + a line per friend swing seen
// (s341 tmeltynet, stage 8) MELTY driver (build_driver.sh SORA_TOTK_MELTY=1, -DSORA_MELTY): LoK's NET.melty path. Only when Melty
// started the game (TOTK_SORA_MELTY=1 in the environment, set by Melty's play.py, or MELTY_NET_DIR: LoK G1, sora_totk_netcore.h) the
// packets go through the Melty Net room (contract folder %LOCALAPPDATA%\TearsOfTheKeyblade or MELTY_NET_DIR; no UDP port, no room
// key, no peers); else the UDP path above, unchanged. LoK's lab notes (s209): FRAME + the puppet meter, and (round 2) ACT / PLAYED /
// HURT / BEAT + Melty's autopilot (sora_totk_meltynote.h). Every other build compiles none of it.
// No Heartless gate needed: Tears has no Heartless (user s324: Heartless stay out of co-op).
#pragma once
#ifdef SORA_TOTK_NET

#include "sora_totk_netcore.h"   // (stage 0: the env shim, the stubs, LoK's sora_net.h; host-tested by tnet_test.c; s324 tcoop02: already in through netfx.h)
#ifdef SORA_MELTY
#include "sora_totk_meltynote.h"   // (s341 tmeltynet round 2: LoK's ACT / PLAYED / HURT / BEAT notes + autopilot; host-tested by tmelty_test.c)
#endif

static int g_tnet_log;   // TOTK_SORA_NETLOG
// TOTK_SORA_NET_GHOSTFADE (default 1 since s324 tcoop03 = LoK): LoK fades a leaving friend with sora_draw_actor_ghost and
// draws his / his party member's water ghost. s324 tc1 / tc2 (LOW) died there (nvgpucomp64.dll+0x3c56354) the moment the
// friend left: the body-shader cause was fixed on sora-totk (2806c7f, GHOST_DEFAULT 35 back in 91cf550), and tcoop03's lab
// round r2 (LOW, that exe) faded the leaving friend over 10 presents with no crash. 0 = he vanishes when his fade starts
// and no water ghost on him / his member (the s324 stage-2 behaviour)
static int g_tnet_ghostfade;
static bool g_tnet_drove;   // this update drove the world (net_fill's state is this update's)
static float g_tnet_body[3];   // Link's feet at the last driven update (LoK g_body: the far cull's centre)
static int g_tnet_pupkb = TNET_PUPKB_DEFAULT;   // (s328 holdnet) TOTK_SORA_NET_PUPKB: LoK's puppet Keyblade rule (sora_totk_netcore.h tnet_weapon_flag)
static unsigned g_tnet_paused_ticks;   // paused ticks since the last world update (the stats line)
#ifdef SORA_MELTY
static int tnet_note_flags(bool paused);   // (s341 tmeltynet: Melty's FRAME flags, before tnet_present)
static void tnet_melty_notes(bool world, bool playing, int32_t life, const float p[3], uint64_t now);   // (s341 round 2: before tnet_frame)
#endif

// ---- D2: the SNAP (LoK sora.c net_fill: feet / player / seq / events are filled by sora_net.h)
static void net_fill(NetSnap *s) {
    bool form = FM.st == FM_FORM && g_fm_mots && FM.form >= 0 && FM.form < 6;
    s->body = (uint8_t)(MK.body ? 8 : form ? FM.form + 1 : 0);   // 0 Sora, 1..6 Valor..Anti, 8 Mickey (7 Roxas: not in Tears)
#ifndef SORA_TOTK_NO_KB
    s->kb_chain = (uint8_t)(kbt_on() ? kbt_alt1(KBT.kb[KB_MAIN]) : 0);   // (kb_alt values, as kbt_tick sends actor 0)
    s->kb_alt = (uint8_t)(kbt_on() ? kbt_alt1(kb_sub_id(KBT.kb, form ? FM.form : FORM_VALOR)) : 0);
#endif
    s->slot = (uint16_t)(S.mot ? S.mot->slot : 0);
    s->clock = S.clock, s->yaw = S.face;
    // LoK: a bone pose (ragdoll / Link puppet) with no bone block = the remote's idle / fall. Tears: the mimic (Link's own
    // pose while KH2 has no motion: climb, swim, ride ...) is that puppet; (s324 tcoop02) its joints go in the block below
    bool bone = MI.cls != MC_NONE;
    // (s337 tskate, LoK s172 net_fill) the skate rider: NF_SKATE carries his board slot / clock (netskate 0 = LoK's s170 rule: a bone
    // pose with no block = the remote's idle / fall)
    bool skate = SKATE.rider_on && g_net_skate && !bone;
    bool hid = kbg_hidden(S.mot ? S.mot->slot : 0, S.mot != NULL, HU.on, g_kbt_on && g_kbtg.drawn) && !bstance_on();
    bool air = S.ph == PH_JUMP || S.ph == PH_FALL || S.ph == PH_GLIDE;
    int32_t life = -1, mx = -1;
    bool life_ok = sora_totk_link_life(&life, &mx) == 1 && mx > 0;
    bool kb = !hid && !gear_hand_shown() && !pl_kb_hidden(), w = tnet_weapon_flag(kb, bone && !mimic_kb_kept(MI.cls, g_mimic_downkb, g_mimic_wpn_busy), g_tnet_pupkb);   // (s328 holdnet: LoK's !S.puppet; fix328e L2: a knockdown = LoK's ragdoll, not a puppet)
    static uint32_t pk_said;   // (netlog: one line per mimic class that took the Keyblade off the wire; reset when the mimic ends)
    if (!bone) pk_said = 0;
    else if (g_tnet_log && kb != w && pk_said != MI.cls + 1u)
        LOG("[tnet] pupkb: Keyblade off the wire while the mimic draws Link's pose (class %d), as LoK's puppet", MI.cls), pk_said = MI.cls + 1u;
    s->flags = net_flags(w, air, false, GU.on, NET.dead, false, bone || (SKATE.rider_on && !skate));   // (s337 tskate: LoK's rider-not-sent = bone)
    if (skate) s->flags |= NF_SKATE, s->slot = (uint16_t)SKATE.an.rs, s->clock = SKATE.an.rc, g_net_skate_sent++;   // (s337 tskate)
    if (NET.downed) s->flags |= NF_DOWNED;  // (s324 tcoop04, LoK s289 revive: DOWNED; revive 0 = never set)
    if (du_on_wire()) s->flags |= NF_DUEL;  // (s325 tcoop05a, LoK s272 duel: a third player draws the ring / skips us for "Duel")
    float hp = life_ok ? (float)life / (float)mx : 0, mp = g_mg_on && MP.mp_max > 0 ? MP.mp / MP.mp_max : 0;
    s->hp = (uint8_t)(hp <= 0 ? 0 : hp >= 1 ? 100 : hp * 100 + 0.5f);
    s->mp = (uint8_t)(mp <= 0 ? 0 : mp >= 1 ? 100 : mp * 100 + 0.5f);
    // (s324 tcoop02, LoK sora.c net_fill s170 bonedraw) the bone block: the mimic's joints of this update or the 2 before (net_fill
    // runs after the draw), already in this SNAP's model space (Tears' mimic_link_model = LoK's, KH cm, RotY(S.face) at the feet)
    s->bones.slot = 0;
    if (bone && g_net_bone && g_tbcap.ok && g_tnet_upd - g_tbcap.upd <= 2) {
        NetBones nb;
        bool ok = isfinite(g_tbcap.clock) && g_tbcap.clock >= 0;   // (LoK s170 review SF-2/3: a bad block is skipped, never clamped)
        for (int i = 0; i < NET_BONE_J && ok; i++)
            for (int c = 0; c < 3; c++) nb.j[i][c] = g_tbcap.j[i][c], ok = ok && isfinite(nb.j[i][c]) && fabsf(nb.j[i][c]) < 3270.0f;
        for (int r = 0; r < 2 && ok; r++) {
            const float *a = r ? g_tbcap.hl : g_tbcap.hu;
            float *o = r ? nb.hl : nb.hu;
            memcpy(o, a, 3 * sizeof(float));
            float L = sqrtf(o[0] * o[0] + o[1] * o[1] + o[2] * o[2]);
            ok = isfinite(L) && L > 1e-4f;
            if (ok) o[0] /= L, o[1] /= L, o[2] /= L;
        }
        if (ok) {
            nb.slot = g_tbcap.slot, nb.clock = g_tbcap.clock;
            s->bones = nb;
            s->flags |= NF_BONES;
            g_net_bone_sent++;
        } else g_net_bone_skip++;
    }
    s->npm = (uint8_t)pcap_fill(s->pm);   // (s324 tcoop02, LoK slice 3: Donald + Goofy as drawn this update)
    // (s324 tcoop02, LoK mp4) the outfit he wears on the shown body (Mickey has none); GUESS as LoK: a refused own outfit actor
    // still sends the WANTED one
    s->outfit = (uint8_t)(MK.body ? 0 : ofx_want());
}

// ---- (s324 tcoop02) the fx anchors, sender (LoK sora.c net_bodies_local / net_anchor_*): bodies 0 Sora (Link's feet now +
// S.face, as the SNAP carries), 1 Donald, 2 Goofy (pcap: this update's draw or the last)
static void net_bodies_local(NetBody b[3]) {
    memset(b, 0, 3 * sizeof *b);
    float p[3];
    if (!NET.loading && sora_totk_link_pos(p)) b[0].ok = true, memcpy(b[0].feet, p, sizeof p), b[0].yaw = S.face;
    for (int w = 0; w < NET_PARTY_N; w++) b[1 + w].ok = net_party_local_pose(w, b[1 + w].feet, &b[1 + w].yaw);
}
static float net_anchor_eps_u(void) { return KH_SCALE; }   // (1 cm)
static int net_anchor_event(const float pos[3], float yaw, float apos[3], float *ayaw) {
    NetBody b[3];
    net_bodies_local(b);
    int i = net_anchor_pick(b, 3, pos, NET_ANCHOR_CM * KH_SCALE);
    if (i < 0) return NANC_WORLD;
    net_anchor_enc(&b[i], pos, yaw, apos, ayaw);
    return NANC_SORA + i;
}
static int net_anchor_move(int anchor, const float pos[3], float yaw, float apos[3], float *ayaw) {
    if (anchor < NANC_SORA || anchor > NANC_GOOFY) return NANC_WORLD;
    NetBody b[3];
    net_bodies_local(b);
    const NetBody *a = &b[anchor - 1];
    float lim = NET_ANCHOR_CM * KH_SCALE, dx = pos[0] - a->feet[0], dy = pos[1] - a->feet[1], dz = pos[2] - a->feet[2];
    if (!a->ok || dx * dx + dy * dy + dz * dz > lim * lim) return NANC_WORLD;   // (LoK: world for the rest of its life)
    net_anchor_enc(a, pos, yaw, apos, ayaw);
    return anchor;
}

#include "sora_totk_netgear.h"  // (s337 tgear) D5 5B: a friend's TotK weapon made + drawn on his Sora (key TOTK_SORA_NET_GEAR, default 0; before netav: tng_pose)
#include "sora_totk_netav.h"   // D1: the friend's Sora (LoK sora_net_avatar.h by copy)
#include "sora_totk_netparty.h"   // (s324 tcoop02) G1: his Donald + Goofy (LoK sora_net_party.h by copy) + pmpdmg + one member per player
#include "sora_totk_networld.h"   // (s324 tcoop03b) H4: the Blood Moon count + the scene check (open world / shrine) for the kill list
#include "sora_totk_netclock.h"   // (s325 tcoop06) L1: the room clock (LoK sora_clock.h AS-IS, bound to the exe's sora_totk_clock_*)
#include "sora_totk_netedmg.h"    // (s324 tcoop03) H1 / H4 / H6: shared enemy HP, kill sync, shared EXP (LoK's exe side, Tears hooks)
#include "sora_totk_netfire.h"     // (s332 tfirefar) G3: fire sync (LoK sora_net_fire.h AS-IS; a friend's Fire wave -> Tears' world spell path; key TOTK_SORA_NET_FIRE, default 0)
#include "sora_totk_netobjs.h"     // (s336 tobjs) D5 5A: shared broken crates / trees (LoK sora_net_objs.h breaks: its list + wire AS-IS, Tears' scan + apply; key TOTK_SORA_NET_OBJS, default 1 since the s336 lab)
#include "sora_totk_netloot.h"     // (s337 tloot) D5 feature 1: shared loot (LoK sora_net_loot.h's list + wire + rules AS-IS, Tears' look: items, deaths, copies, removes, map take-outs; key TOTK_SORA_NET_LOOT, default 1 since the s337 lab)
#include "sora_totk_netfarkill.h"  // (s332 tfirefar) H4b: far kills (LoK linkpos_farkill_* exe side: wake + the kill hit again; key TOTK_SORA_NET_FARKILL, default 0)
#include "sora_totk_netesync.h"   // (s324 tcoop03c) H2 groundwork: LoK's enemy sync exe side (brain off + puppet move; key esync, default ON here since s325)
#include "sora_totk_nethps.h"     // (s326 hpscale) LoK's enemy HP scaling (sora_net_hpscale.h): its two game calls for Tears
#include "sora_totk_netrejoin.h"  // (s327 rejoin) the life of hurt enemies for a (re)joining / loading copy (LoK sora_net_rejoin.h, NEW): its two game calls
#include "sora_totk_netrevive.h"  // (s324 tcoop04) J1: the revive (LoK sora_revive.h: a KO with a live friend in the room = DOWNED)
#include "sora_totk_netnopause.h"  // (s332 tnopause) stage 4: menus don't pause (LoK sora_nopause.h; TotK's PauseMgr count, exe sora_totk_pause; key TOTK_SORA_NET_NOPAUSE, default 0)
#include "sora_totk_netnoauto.h"   // (s334 tnoauto) LoK roomnoauto: TotK's auto-placed enemies held off while a friend is connected (AutoPlacementMgr bit 3; key TOTK_SORA_NET_NOAUTO, default 0)
#include "sora_totk_netnote.h"    // (s328 twarp) C4: LoK's net note line on the HUD ("joined / left the room", room key, release; g_nudp_hud)
#include "sora_totk_netduel.h"    // (s325 tcoop05a) J2 slice (a): the duel's ask / accept / ring / countdown / end (LoK sora_duel.h)
#include "sora_totk_netwarp.h"    // (s328 twarp) J3: warp to a friend (LoK sora_warp.h; TotK's own fast travel, exe sora_totk_warp_to; key TOTK_SORA_NET_WARP, default 1 since s334)
#include "sora_totk_netdbg.h"     // (s325 tcoop06) M1: the Debug page's Co-op Tests status rows (LoK sora_dbgcoop.h by copy)
#include "sora_totk_netmm.h"      // (s332 tminimap) J4: friends on the minimap (LoK sora_net_minimap.h by copy; keys mmicons / mmhide ..., default 0)
#include "sora_totk_netboss.h"    // (s325 tcoopboss) co-op bosses, slice 1 Dark Thorn (NEW, no LoK answer; key TOTK_SORA_NETBOSS, default 0)

// (s324 tcoop03) TOTK_SORA_NET_SET=<key>=<v>[,<key>=<v>...]: LoK's live keys at start (Tears has no live file), each through LoK's
// own net_live_set / sx_live_set (lab: edmglog=1,killslog=1,sharexplog=1). Unknown keys are logged, nothing else happens.
static void tnet_set_keys(void) {
    const char *e = sora_totk_cfg("TOTK_SORA_NET_SET");
    if (!e || !*e) return;
    char buf[256];
    snprintf(buf, sizeof buf, "%s", e);
    for (char *tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) {
        char *eq = strchr(tok, '=');
        int v = eq ? atoi(eq + 1) : 1;
        if (eq) *eq = 0;
        if (!net_live_set(tok, v) && !sx_live_set(tok, v, LOG) && !rv_live_set(tok, v) && !du_live_key(tok, v) && !twp_live_key(tok, v) && !mm_live_key(tok, v)) LOG("[tnet] TOTK_SORA_NET_SET: %s is not a LoK net key: ignored", tok);
        else LOG("[tnet] TOTK_SORA_NET_SET: %s %d", tok, v);
    }
}

// ---- B2: the tick
static void tnet_stats_tick(uint64_t now) {
    static uint64_t next;
    static uint32_t sent0, recv0;
    if (!g_tnet_log || now < next) return;
    if (!next) { next = now + 1000, sent0 = NET.st.sent, recv0 = NET.st.recv; return; }
    next = now + 1000;
    char peers[400] = "";
    int n = 0, live = 0;
    for (int k = 0; k < NET_MAX_PEERS; k++) {
        NetPeerSlot *sl = &NET.slot[k];
        if (!sl->used) continue;
        live += sl->p.st == PEER_LIVE;
        n += snprintf(peers + n, sizeof peers - (size_t)n, "; slot %d \"%s\" %s, snaps %u, shown %d slot %d swings %u%s", k + 1, sl->p.name,
                      sl->p.st == PEER_LIVE ? "live" : sl->p.st == PEER_FADING ? "fading" : "none", sl->st.recv, AVS[k].shown,
                      AVS[k].last_slot, AVS[k].swings, AVS[k].is_far ? " (far)" : "");
        if (n >= (int)sizeof peers) break;
    }
    LOG("[tnet] 1 s: net %s, sent %u recv %u (this second), live peers %d, drove %d, paused ticks %u%s", NET.on ? "on" : "off",
        NET.st.sent - sent0, NET.st.recv - recv0, live, g_tnet_drove, g_tnet_paused_ticks, peers);
    {   // (s325 tcoop06) L1: the room clock (LoK ck_state: "9.50G" guest, "h" = held by us, "14.02L" leader, "-" off)
        char ck[160];
        tck_stats_txt(ck, (int)sizeof ck);
        LOG("[tnet] 1 s L1: %s", ck);
    }
    if (g_net_skate_sent || g_net_skate_drawn || g_net_skate_fb)   // (s337 tskate, LoK "net diag"'s skate line; none = no line, as before)
        LOG("[tnet] 1 s skate: sent %u, drawn %u, fallback %u (%s)", g_net_skate_sent, g_net_skate_drawn, g_net_skate_fb, g_net_skate ? "on" : "OFF (netskate 0)");
    // (s324 tcoop02) stage 2's totals: events (fx + sounds) sent / come in / played, his fx copies played / moved, bone blocks,
    // party members drawn this update, the fx anchors used
    NetPartyMember pm_now[NET_PARTY_N];
    LOG("[tnet] 1 s stage 2: events sent %u fresh %u played %u; his fx played %u (no export %u) moved %u; bone sent %u skip %u recv %u drawn %u "
        "fallback %u; party block %d; anchored events Sora %u Donald %u Goofy %u world %u; his ribbon samples %u (last look %d)",
        NET.st.ev_sent, NET.st.ev_fresh, NET.st.ev_played, AV.fx_played, AV.fx_skipped, AV.fx_moved, g_net_bone_sent, g_net_bone_skip,
        g_net_bone_recv, g_net_bone_drawn, g_net_bone_fb, pcap_fill(pm_now), NET.st.anc_ev[NANC_SORA], NET.st.anc_ev[NANC_DONALD],
        NET.st.anc_ev[NANC_GOOFY], NET.st.anc_ev[NANC_WORLD], AVRIB.puts, AVRIB.last_style);
    // (s324 tcoop03) stage 3's totals: enemies with an id, captures sent, a friend's hits applied here, rides, kills, shared EXP
    int ids = 0, rows = 0;
    for (int i = 0; i < TE_ROWS; i++)
        if (TE.r[i].used && TE.frame - TE.r[i].seen <= TE_SEEN) rows++, ids += TE.r[i].hid != 0;
    LOG("[tnet] 1 s stage 3: enemies loaded %d (with an id %d; ids read %llu, none %llu); captured %llu (local only %llu, echo %llu); "
        "edmg tx %u hits rx %u hits; applied %llu (queued %llu, pending %llu, ignored %llu), rides %llu (dead %llu, expired %llu, woke %llu); "
        "died here %llu; kills on the list %d (own %u, edmg %u, catch-up %u, applied %u); shared EXP noted %u paid %llu far %u (far here %llu, over the cap %llu)",
        rows, ids, (unsigned long long)TE.st.ids, (unsigned long long)TE.st.noid, (unsigned long long)TE.st.cap, (unsigned long long)TE.st.local_only,
        (unsigned long long)TE.st.echo_sub, NETED.st.tx_ent, NETED.st.rx_ent, (unsigned long long)TE.st.applied, (unsigned long long)TE.st.queued,
        (unsigned long long)TE.st.pending, (unsigned long long)TE.st.ignored, (unsigned long long)TE.st.rides, (unsigned long long)TE.st.ride_dead,
        (unsigned long long)TE.st.ride_expired, (unsigned long long)TE.st.woke, (unsigned long long)TE.st.died, NETK.L.n, NETK.st.own, NETK.st.edmg,
        NETK.st.catchup, NETK.st.applied, SX.noted, (unsigned long long)TE.st.sx_paid, SX.nfar, (unsigned long long)TE.st.sx_far,
        (unsigned long long)TE.st.sx_capped);   // (s336 sxnear: the last two)
    if ((g_net_esync && TES.sites) || TES.st.brain_off) tes_stats_line();   // (s324 tcoop03c: only once enemy sync is on)
    if (TOB.on) {   // (s336 tobjs: shared broken objects' totals; key 0 = no line)
        char ob[400];
        tob_stats_txt(ob, sizeof ob);
        LOG("[tnet] 1 s %s", ob);
    }
    if (TLT.on) {   // (s337 tloot: shared loot's totals; key 0 = no line)
        char lt[700];
        tlt_stats_txt(lt, sizeof lt);
        LOG("[tnet] 1 s %s", lt);
    }
    if (TNA.on) {   // (s334 tnoauto: LoK's "net diag" [noauto] numbers, every second with netlog; key 0 = no line)
        char na[300];
        tna_diag_txt(na, sizeof na);
        LOG("[tnet] 1 s %s", na);
    }
    sent0 = NET.st.sent, recv0 = NET.st.recv;
}

// after every driver update (sora_totk.c's sora_mod_frame wrapper)
static void tnet_frame(void) {
    static bool cfg;
    if (!cfg) {
        cfg = true;
        const char *e = sora_totk_cfg("TOTK_SORA_NETLOG");
        g_tnet_log = e && *e && *e != '0';
        e = sora_totk_cfg("TOTK_SORA_NET_GHOSTFADE");
        g_tnet_ghostfade = !(e && *e == '0');   // (s324 tcoop03: LoK's default; =0 = off)
        LOG("[tnet] co-op driver (SORA_TOTK_NET): Legend of Kairi's net core %s; TOTK_SORA_NET=%s; netlog %d", SORA_BOTW_COMMIT,
            tnet_env("SAVAGEWIND_SORA_NET") ? tnet_env("SAVAGEWIND_SORA_NET") : "(unset: off)", g_tnet_log);
        LOG("[tnet] a leaving friend: %s (TOTK_SORA_NET_GHOSTFADE %d)", g_tnet_ghostfade ? "LoK's ghost fade" : "vanishes when his fade starts", g_tnet_ghostfade);
        // (s324 tcoop02) stage 2's keys + hooks
        e = sora_totk_cfg("TOTK_SORA_NET_BONE");
        if (e && *e) g_net_bone = atoi(e) != 0;
        e = sora_totk_cfg("TOTK_SORA_NET_PUPKB");   // (s328 holdnet)
        if (e && *e) g_tnet_pupkb = *e != '0';
        LOG("[tnet] pupkb %d: %s (TOTK_SORA_NET_PUPKB, default %d)", g_tnet_pupkb, g_tnet_pupkb
            ? "LoK's puppet rule: no Keyblade on the wire while the mimic draws Link's pose (hold / climb / swim ...)" : "the KH2 motion's Keyblade rule only, as before", TNET_PUPKB_DEFAULT);
        e = sora_totk_cfg("TOTK_SORA_NET_PMPDMG");
        if (e && *e) g_party_mp_pct = atoi(e) < 1 ? 1 : atoi(e) > 100 ? 100 : atoi(e);
        g_tnet_sfx_note = tnet_sfx_note;   // (sora_totk_sfx.c: our world sounds -> the friends, LoK sfx_event_g / sfx_play_at_g)
        HMODULE x = GetModuleHandleA(NULL);
        AV.spawn_id = (int (*)(int, const float *, float, float))(void *)GetProcAddress(x, "sora_fx_spawn_id");
        LOG("[tnet] stage 2: fx / sound events sent (fx by id), a friend's fx %s; bone block %s; party damage x%d%% while a friend is connected (TOTK_SORA_NET_PMPDMG); "
            "one party member per player (LoK s267)", AV.spawn_id ? "played (sora_fx_spawn_id)" : "NOT played: this totk.exe has no sora_fx_spawn_id (NEEDS EXE RELINK)",
            g_net_bone ? "on" : "OFF (TOTK_SORA_NET_BONE=0)", g_party_mp_pct);
        tw_init();   // (s324 tcoop03b: the Blood Moon count + scene, before te_init binds them)
        tck_init();  // (s325 tcoop06: the room clock's hooks into LoK's binding, before its first ck_frame)
        te_init();   // (s324 tcoop03: stage 3's exe side, before the net turns on: LoK binds its exe calls then)
        tfk_init();  // (s332 tfirefar: farkill's exe side, after te_init: chained in front of its names; key 0 = nothing)
        tnf_init();  // (s332 tfirefar: fire sync; key 0 = nothing sent, the stub's answer)
        tob_init();  // (s336 tobjs: shared broken objects; key 0 = nothing read, told or broken)
        tlt_init();  // (s337 tloot: shared loot; key 0 = nothing read, sent, made or removed)
        tes_init();  // (s324 tcoop03c: the enemy sync exe side, before LoK's esync binds it)
        tnh_init();  // (s326 hpscale: the enemy list + life write for LoK's sora_net_hpscale.h)
        tnr_init();  // (s327 rejoin: the enemy list with max + life write for LoK's sora_net_rejoin.h)
        rv_init();   // (s324 tcoop04: the revive's chains (clamp mask, pad filter, block) + its test aids)
        du_init();   // (s325 tcoop05a: the duel's chains (the KO floor's clamp mask, the Triangle block) + its test aid)
        twp_init();  // (s328 twarp: the warp to a friend's hooks into LoK's NET_WARP; TOTK_SORA_NET_WARP=0 = none; before tnd_init: its row)
        tnd_init();  // (s325 tcoop06: the Co-op Tests rows' hooks into the camp)
        nb_init();   // (s325 tcoopboss: TOTK_SORA_NETBOSS; 0 = no hook set)
        tnn_init();  // (s328 twarp: LoK's net note line, g_nudp_hud + g_net_note_busy; TOTK_SORA_NET_NOTE=0 = the log only)
        tna_init();  // (s334 tnoauto: TOTK_SORA_NET_NOAUTO; 0 = nothing bound, read or written)
        tng_init();  // (s337 tgear: TOTK_SORA_NET_GEAR; 0 = nothing sent but LoK's empty list, nothing made)
        tnet_set_keys();
    }
    float p[3];
    double t = sora_totk_world_s();
    unsigned wf = sora_totk_world_flags();
    bool world = g_ready && sora_totk_link_pos(p) && t >= 0;
    int32_t life = -1, mx = -1;
    NET.dead = world && sora_totk_link_life(&life, &mx) == 1 && mx > 0 && life <= 0;
    NET.loading = !world || (wf & 2);
    NET.driven = g_tnet_drove = world && !(wf & 2) && g_sora_shown && !g_tnop_body_off;   // (s332 tnopause F3: the world runs behind a menu = LoK's np path, nothing of ours drawn)
    if (world) memcpy(g_tnet_body, p, sizeof g_tnet_body);
    if (!world || (wf & 2)) RV.load_flag = true;   // (s324 tcoop04: the revive's "a load ended", LoK g_load_end)
    tw_poll(!world || (wf & 2));   // (s324 tcoop03b: Blood Moon count + scene, LoK world_tick's place)
    tck_frame(world && !(wf & 2));   // (s325 tcoop06: the room clock's world test)
    net_set_area(tw_area());   // (s324 tcoop03b: LoK area_now: "MainField", a shrine's name, "" = not known; was "MainField" always)
    uint64_t now = GetTickCount64();
    g_av_local_ok = NET.driven && !NET.loading && !NET.dead;   // (LoK: the remote only in the playing world)
#ifdef SORA_MELTY
    tnet_melty_notes(world, world && !(wf & 2), life, p, now);   // (s341 tmeltynet round 2: LoK's HURT / BEAT / ACT notes + the autopilot)
#endif
    if (NET.on) te_tick(world && !(wf & 2), t);   // (s324 tcoop03: captures + rides before the net tick sends them)
    if (NET.on) tfk_tick(world && !(wf & 2));   // (s332 tfirefar: farkill's watches, after this update's rides; key 0 = returns at once)
    if (NET.on && world && !(wf & 2)) tes_tick();   // (s324 tcoop03c: the puppets' brain-off renewal)
    net_frame(g_tnet_drove ? p : NULL, now);
    tob_frame(world && !(wf & 2), world ? p : NULL, now);   // (s336 tobjs: LoK net_objs_frame's breaks part, after its receive + re-tells; key 0 = returns at once)
    tlt_frame(world && !(wf & 2), world ? p : NULL, now);   // (s337 tloot: LoK net_loot_tick's look, after its receive; key 0 = returns at once)
    tna_frame(world && !(wf & 2) && (g_tnet_drove || g_tnop_body_off), p, now);   // (s334 tnoauto: LoK net_frame's noauto place, after the joins / leaves; driven = LoK (NET.driven || np) && !NET.loading; key 0 = returns at once)
    nb_frame(now, false);   // (s325 tcoopboss: NET_BOSS in, ownership, 20 Hz STATE out; key 0 = only the queue emptied)
    avatar_tick(now);
    tng_tick(world && !(wf & 2), now);   // (s337 tgear: the friends' weapon actors after their poses; key 0 = returns at once)
    mm_tick(now, wf);   // (s332 tminimap: LoK's place, after avatar_tick; keys 0 = returns first)
    net_party_tick(now);   // (s324 tcoop02: his Donald + Goofy, after his Sora: LoK sora_mod_frame's order)
    tnd_world_tick(now);   // (s325 tcoop06: LoK dbc_world_tick's packet loss windows)
    if (world && !(wf & 2)) tnp_coop_tick(now);   // (s324 tcoop02: LoK dbm_coop_tick_, every unpaused world update)
    twp_tick(now, world && !(wf & 2) && g_tnet_drove, wf);   // (s328 twarp: LoK warp_tick's place, after net_frame; key 0 = nothing; s331: g_tnet_drove, LoK clears NET.driven inside net_frame)
    if (g_tnn_on || TNN.active || TNN.sent) tnn_draw(now);   // (s328 twarp: the net note line, LoK warp_note_tick's place: after net_frame, before du_frame)
    du_frame(now);   // (s325 tcoop05a: the duel's packets, ring, timers, text, LoK: after warp_tick; duel 0 / net off = nothing)
#ifdef SORA_MELTY
    net_note_frame(tnet_note_flags(false));   // (s341 tmeltynet: LoK sora_mod_frame's place, after the puppets are drawn: Melty's FRAME note)
#endif
    tnet_stats_tick(now);
    g_tnet_paused_ticks = 0;
}

#ifdef SORA_MELTY
// (s341 tmeltynet, LoK sora.c note_flags + its g_note_fl places, s209) FRAME's flags: MENU + PAUSED = the KH2 camp, MENU = the
// title, PAUSED = the paused tick (TotK's pause / a menu stops the player update), LOADING, DEAD, FOCUSED (sora_totk_meltynote.h
// tmn_flags). Round 1's AIR flag is gone: LoK sets none (nor CUTSCENE / COMBAT). Melty driver only.
static int tnet_note_flags(bool paused) { return tmn_flags(camp_busy(), g_tmn_title, paused, NET.loading, NET.dead); }
// (review347 M3) TotK's fast travels started so far (sora_totk_netwarp.h twp_fire counts each one the EventMgr took)
static unsigned tnet_melty_warps(void) { return TWP.nwarps; }
// (review347 M2) the KH2 camp is open: act pause's + goes out at once then (it closes the camp)
static bool tnet_melty_menu(void) { return camp_busy(); }

// the exe's test pad (sora_input.h sora_totk_test_stick / _press, looked up as the seek aid does: an older exe lacks them)
static void (*g_tmn_stick)(int32_t lx, int32_t ly, int reads);
static void (*g_tmn_press)(uint64_t mask, int reads);
static bool g_tmn_pad_looked, g_tmn_pushed;
static uint64_t g_tmn_frame, g_tmn_last_ms;
static void tnet_melty_pilot(bool driven, const float feet[3], const float cf[2], uint64_t now) {
    float dt = g_tmn_last_ms && now > g_tmn_last_ms ? (float)(now - g_tmn_last_ms) / 1000.0f : 0;
    g_tmn_last_ms = now;
    TMX.menu_open = tnet_melty_menu;   // (review347 M2: the paused tick may come first)
    TmnPad o = tmn_pilot(driven, dt, feet, S.face, cf, now);
    if (!g_tmn_pad_looked && (o.stick || o.press)) {
        HMODULE exe = GetModuleHandleW(NULL);
        g_tmn_stick = (void (*)(int32_t, int32_t, int))(void *)GetProcAddress(exe, "sora_totk_test_stick");
        g_tmn_press = (void (*)(uint64_t, int))(void *)GetProcAddress(exe, "sora_totk_test_press");
        g_tmn_pad_looked = true;
        LOG("[tnet] melty autopilot: the exe's test pad %s", g_tmn_stick && g_tmn_press ? "found" : "NOT found (an older exe): nothing driven");
    }
    if (o.stick && g_tmn_stick) g_tmn_stick((int32_t)lroundf(o.lx * 32767), (int32_t)lroundf(o.ly * 32767), 6), g_tmn_pushed = true;   // (the seek aid's SK_STICK_READS)
    else if (g_tmn_pushed && g_tmn_stick) g_tmn_stick(0, 0, 0), g_tmn_pushed = false;   // (let go: the player's stick again)
    if (o.press && g_tmn_press) g_tmn_press(o.press, 4);   // (a tap: the seek aid's SK_PRESS_READS)
}
// once a world update, before the friends are drawn (LoK: note_hurt + the dead block in the driving tick, note_act_tick +
// pilot_frame once a mod frame, the jump's ACT at its start)
static void tnet_melty_notes(bool world, bool playing, int32_t life, const float p[3], uint64_t now) {
    double eye[3], tg[3];
    float fov = 0, cf[2] = {0, 0};
    bool cam = NET.melty && sora_totk_camera(eye, tg, &fov);   // (LoK review 5: no camera read outside Melty's room)
    TMN.cam_ok = cam && tmn_cam(eye, tg, fov, TMN.view, TMN.proj);
    if (cam) cf[0] = (float)(tg[0] - eye[0]), cf[1] = (float)(tg[2] - eye[2]);
    tmn_hurt(world ? (int)life : -1, NET.loading || NET.dead || MK.active || MK.choosing || MK.body);
    if (playing) tmn_life((int)life, S.ph == PH_GROUND, ++g_tmn_frame);
    tmn_act_tick(A.special == SP_ATTACK);
    bool jump = g_tnet_drove && S.ph == PH_JUMP;
    tmn_jump_tick(jump, jump && gw_jump_motion() == MOT_HIGH_JUMP);
    // (s346 tdie) die's write, TotK's Game Over Continue, the respawn beside the leader (sora_totk_meltynote.h tmn_respawn_tick)
    if (!TMX.set_life) TMX.set_life = sora_totk_link_set_life, TMX.leader = tmn_leader_near, TMX.place = twp_ask, TMX.warps = tnet_melty_warps;
    unsigned wf = sora_totk_world_flags();
    // (review347 M3) free = no event / load / screen: sora_totk_gameover.h gameover_frame's test (wf & 7)
    TmnLife lf = {.world = world, .loading = !world || (wf & SORA_WORLD_LOADING), .free = world && !(wf & 7), .life = world ? (int)life : -1};
    if (world) memcpy(lf.feet, p, sizeof lf.feet);
    if (NET.melty && world && (life == 0 || TMN.rs == TMN_RS_DEAD) && (wf & SORA_WORLD_SCREEN)) {
        char scr[512];
        lf.gameover = sora_totk_screens(scr, sizeof scr) > 0 && go_screen_open(scr);
    }
    tmn_respawn_tick(&lf, now);
    tnet_melty_pilot(g_tnet_drove, p, cam ? cf : NULL, now);
}
#endif

// the paused tick (sora_mod_present: no player update for ~100 ms): the net keeps its HELLOs / SNAPs (NF_LOADING: the
// friends hide us, LoK's menu rule) and receives, so nobody drops after 10 s; the friends are hidden here meanwhile
static void tnet_present(void) {
    if (!NET.inited) return;   // (no world update ran yet: nothing to keep alive)
    uint64_t now = GetTickCount64();
    if (!g_tnet_paused_ticks++ && g_tnet_log) LOG("[tnet] paused: the net ticks from the present (keepalive), friends hidden");
    NET.driven = g_tnet_drove = false;
    g_av_local_ok = false;
    tw_poll((sora_totk_world_flags() & 2) != 0);   // (s324 tcoop03b: a Blood Moon cutscene may hold the player update)
    net_frame(NULL, now);
    tob_light(now);   // (s336 tobjs: the room's end also while paused; key 0 = returns at once)
    tlt_light(now);   // (s337 tloot: a menu / a load's end also while paused; key 0 = returns at once)
    tna_frame(false, NULL, now);   // (s334 tnoauto: paused = not driven, LoK net_sora_off: a friend leaving still stops the hold)
    twp_present(now);   // (s328 twarp: the warp's run sees TotK's load)
    nb_frame(now, true);   // (s325 tcoopboss: paused: packets in + our STATE on, so nobody's boss times out)
    avatar_tick(now);
    net_party_tick(now);   // (s324 tcoop02: hidden with his Sora: g_av_local_ok false)
#ifdef SORA_MELTY
    tmn_act_tick(A.special == SP_ATTACK);   // (LoK note_act_tick: every mod frame; the jump's edge is the world update's only: a pause mid-jump is no new jump)
    tnet_melty_pilot(false, NULL, NULL, now);   // (LoK pilot_frame(false): commands answered, nothing driven while paused)
    net_note_frame(tnet_note_flags(true));   // (s341 tmeltynet: a paused tick is a frame too, LoK's FRAME note every mod frame)
#endif
    tnet_stats_tick(now);
}

static void tnet_unload(void) {
    tng_unload();   // (s337 tgear: the friends' weapon actors deleted)
    tna_unload();   // (s334 tnoauto: bit 3 cleared when ours; LoK: BotW's own countdown runs the byte out)
    np_unload();   // (s332 tnopause: LoK sora_mod_unload's np_unload: a world let run behind a menu is stopped again)
    g_tnet_sfx_note = NULL;   // (s324 tcoop02: the next copy sets its own)
    nb_unload();   // (s325 tcoopboss: the heartless hooks back to NULL)
    twp_unload();   // (s328 twarp: LoK's NET_WARP hooks back to NULL)
    tnn_unload();   // (s328 twarp: our note off the notice slot, LoK's hooks back to NULL)
    net_party_off();
    avatar_off();
    net_set_on(false);   // (BYE + the port free for the new copy, LoK sora_mod_unload)
#ifdef SORA_MELTY
    net_melty_unload();   // (s341 tmeltynet, LoK sora_mod_unload s188 G9: out of the Melty room, its client ended; + LoK's ck_unload)
    if (g_tmn_pushed && g_tmn_stick) g_tmn_stick(0, 0, 0), g_tmn_pushed = false;   // (s341 round 2: the autopilot's stick let go)
#endif
    net_dns_unload();
}
#endif
