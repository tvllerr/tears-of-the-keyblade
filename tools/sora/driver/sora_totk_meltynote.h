// Sora in TotK (Tears of the Keyblade), s341 tmeltynet round 2: Legend of Kairi's Melty lab notes "as they happen" and
// Melty's autopilot (LoK s209 step 2), Tears' side. ONLY in the Melty multiplayer driver (build_driver.sh SORA_TOTK_MELTY=1:
// sora_totk_net.h includes it under SORA_MELTY; tmelty_test.c under SORA_MELTY_FAKE). Every note goes out only in a Melty
// room (NET.melty); the GitHub drivers never have this file. LoK exact, each from its LoK place (sw-a41 8452041e):
//   ACT     attack: each swing starts one (detail m<motion id>, nact_detail), the swing before it in a combo ends first, the
//           last ends where the swing stops (LoK sora.c note_act_attack / note_act_tick); jump: a start, "m3", or "m201" for
//           the High Jump (LoK sora.c :9411, s288 hjanim). Tears: the swing start = sora_totk_combo.h's g_combo_act_hook (its
//           A.special = SP_ATTACK, LoK play() + S.special = SP_ATTACK), the end = A.special no longer SP_ATTACK; the jump
//           = Link's phase turning into PH_JUMP while Sora drives (sora_totk.c's own jump start, gw_jump_motion: 201 = High
//           Jump, as LoK's set_motion(hj ? MOT_HIGH_JUMP : MOT_JUMP)).
//   HURT    a drop of Link's raw life between frames, from 0 = an enemy or the world, "quarter hearts" (LoK note_hurt +
//           sora_net_note.h nnote_hurt_step). Not counted: a load, Link dead, Mickey's rescue (MK.active / MK.choosing /
//           Mickey's body: LoK MK.active || MK.choosing || IN_MICKEY), Melty off. Before Second Chance's clamp, as LoK.
//   BEAT    death: Link's life 0; revive: his life back with Link on the ground for TMN_DEAD_HOLD frames (LoK sora.c :8255,
//           DEAD_HOLD 60 presents). level (sora_net.h net_set_area) and kill (sora_net_kills.h net_kills_own, from LoK's
//           enemy-damage pump that Tears binds) are LoK's net core's own: unchanged, already in this driver.
//   PLAYED  a remote player's SNAP slot turned into an attack / the jump by HIS body's table (as his ACT judged it), not on
//           the frame he (re)appears, never for a bone / skate pose: played when this copy has that motion for the body
//           drawn, else refused "no motion m<id> here" (LoK sora_net_avatar.h av_note_played; the table: sora_totk_netav.h).
//   FRAME   flags (LoK sora.c note_flags + its g_note_fl places): MENU + PAUSED = the KH2 camp, MENU = the title, PAUSED =
//           the game's own pause (the paused tick), LOADING = a load / no world, DEAD, FOCUSED = the foreground window is
//           ours. LoK sets NO CUTSCENE / COMBAT / AIR flag (grep sw-a41: only their #defines), so neither does Tears.
//           on screen = a 1 m ball at his chest inside the camera's view (LoK av_note_drawn, nnote_on_screen), the view built
//           from TotK's look-at camera (sora_totk_camera: eye, target, fovy; near / far / aspect are GUESSES, TotK's own
//           projection is not read: 0.1 m / 1000 m / 16:9, sora_totk_target.h's 16:9).
//   PILOT   LoK sora_net_pilot.h's NetPilot, unchanged, bound to Tears (LoK sora.c np_* / pilot_*): goto = the kit's heading
//           as the left stick on the camera (np_stick_for; MEASURED in Tears by the seek aid: stick x = -sin(rel), y =
//           cos(rel), the same convention), given to the game through the exe's test pad (sora_input.h
//           sora_totk_test_stick / _press: merged as the player's pad, no OS input, no focus); a jump = one X press (TotK's
//           jump); attack presses = one Y each TMN_ATK_GAP_MS (LoK atk_cmd_queue / atk_cmd_press: ATK_CMD_GAP_MS 300,
//           ATK_CMD_MAX 20, dropped after ATK_CMD_EXPIRE_MS 15 s unfired). face: LoK sets S.face (Sora IS the body it
//           drives); Link is TotK's, so Tears turns him with a light stick push (0.3, the seek aid's nudge) until he faces
//           within TMN_FACE_OK of the heading, at most TMN_FACE_UPDATES updates (GUESS). took_first: LoK's Melty test mode
//           self-drive stands down; Tears has no such self-drive (one log line).
//   DIE / PAUSE / RESPAWN (s346 tdie, user s346 "Full respawn"; Melty's standard item 23 respawn-near + "the bar's scene in the
//           suite"). LoK's NetPilot answers die and every act but attack / jump "failed" (np_start's default; LoK never did die);
//           Tears takes those two kinds BEFORE NetPilot sees them (tmn_np_take, LoK's sora_net_pilot.h unchanged) and keeps
//           its bookkeeping (np_start's: the running command ends idle, cmds, number, took_first):
//           act pause = one + press through the exe's test pad (+ opens the KH2 camp, sora_totk_camp.h CP_BTN_PLUS; FRAME
//             then says MENU + PAUSED): moving, arrived at the press. (review347 M2) The press goes on a driven update, or at
//             once while the camp is open (a second pause closes it); failed when unpressed for 15 s or autopilot off; a newer
//             command ends it idle (no press left armed). A goto not driven for 15 s (behind the camp) = failed. Any other act
//             stays failed (NetPilot's).
//           die = Link's life 0 through the exe's sora_totk_link_set_life(0) (VERIFIED s319, Mickey's mkc_kill_link: TotK's
//             own death + its Game Over screen, s321), on the next world update Link is in control; moving, then arrived
//             once his life reads 0 (the BEAT death note fires from tmn_life), failed when it was refused or no death came
//             within TMN_DIE_WAIT_MS. Nothing writes his life back, ever (Melty: "HP 0 is the game's own death").
//           TotK's Game Over waits for Continue (s321: "waits for a press with life 0"; there is no engine call known for
//             it): after a death the autopilot drove (or any death while autopilot is on: Melty's lab copies have no pad),
//             one A press on the screen's Continue after TMN_GO_PRESS_MS, again each TMN_GO_PRESS_GAP_MS while it stays up
//             (at most TMN_GO_PRESS_MAX), each one LOGGED as the fallback press. A player's own death: he presses it.
//           the respawn (any death in the Melty room this session, TOTK_SORA_MELTY_RESPAWN, default 1 in the Melty driver):
//             nothing is written or moved while Link is dead, the Game Over screen is up or TotK loads; once TotK's own
//             reload is over (in the world, no load, life > 0, no Game Over screen = "the death's end") and Link stayed so
//             TMN_RESPAWN_SETTLE_MS, he is placed beside his party leader: the friend drawn here (maxPlayers 2: the one
//             friend; with more, the nearest drawn one, GUESS for "the friend it joined": the C glue has no join-friend
//             call). Already within TMN_RESPAWN_BESIDE_M of him = no move; else the co-op driver's own "warp to a friend"
//             (sora_totk_netwarp.h twp_ask: his spot, then TotK's own fast travel, sora_totk_warp_to; Tears has no other
//             way to move Link). Every step logs distance + time from the death's end.
//           (review347) M1: only a death TotK really ran counts: its Game Over screen or a load / no world seen before the
//             life comes back (Heartless' kill watch / Mickey's choice write life back without one: no placement). M3: "in
//             control" = free play (no event / load / screen) for the die's write and the death's end; the warp counts as
//             started only when TotK's fast travel count moved (TMX.warps), else asked again (at most 3 asks, within 10 s of
//             the death's end), and only a load after that start counts. L1-L5: a pending die fails when autopilot is off or
//             it is 5 s old (also in the paused tick), a newer command ends a written die, the Game Over presses restart per
//             death (and say when they run out), the state is dropped out of the room.
#pragma once
#include "sora_net_pilot.h"   // (LoK's, MIT, pure: NetPilot + np_tick / np_stick / np_take_jump)
#include "sora_net_act.h"     // (LoK's: nact_kind / nact_detail, the ACT / PLAYED texts; also netav's)

#define TMN_DEAD_HOLD 60        // = LoK sora.c DEAD_HOLD
#define TMN_ATK_MAX 20          // = LoK sora.c ATK_CMD_MAX
#define TMN_ATK_GAP_MS 300      // = LoK sora.c ATK_CMD_GAP_MS
#define TMN_ATK_EXPIRE_MS 15000 // = LoK sora.c ATK_CMD_EXPIRE_MS
#define TMN_FACE_PUSH 0.3f      // the seek aid's turning nudge (sora_totk_seek.h)
#define TMN_FACE_OK 0.26f       // (rad, 15 deg) faced (GUESS)
#define TMN_FACE_UPDATES 90     // (~1.5 s at 60) give up turning (GUESS)
#define TMN_BTN_JUMP (1ull << 2)    // X: TotK's jump (sora_input.h bits: A 0, B 1, X 2, Y 3)
#define TMN_BTN_ATTACK (1ull << 3)  // Y: Sora's attack (the seek aid's TOTK_SORA_TEST_SEEK_BTN default)
#define TMN_BTN_A (1ull << 0)       // (s346) A: the Game Over screen's Continue (sora_input.h bit 0)
#define TMN_BTN_PLUS (1ull << 10)   // (s346) +: the KH2 camp (sora_input.h Plus 10 = sora_camp_page.h CP_BTN_PLUS)
#define TMN_DIE_WAIT_MS 5000        // (s346) die: no world update to write in / no life 0 within this = failed (GUESS)
#define TMN_GO_PRESS_MS 3000        // (s346) Game Over screen up this long before the Continue press (GUESS: its menu follows the logo)
#define TMN_GO_PRESS_GAP_MS 3000    // (s346) again while the screen stays up (GUESS)
#define TMN_GO_PRESS_MAX 5
#define TMN_RESPAWN_SETTLE_MS 1000  // (s346) back in control this long before the placement (GUESS: TotK's arrival settles)
#define TMN_RESPAWN_BESIDE_M 4.0f   // (s346) this close to the leader = beside, no move (GUESS: recipe spawn.spacing 1.5 + slack)
#define TMN_RESPAWN_GIVEUP_MS 60000 // (s346) Melty's death-respawn check: beside the leader within 60 s of the death's end
#define TMN_WARP_START_MS 4000      // (review347 M3) an ask whose fast travel has not started by then = refused (the ask times out at 2.5 s)
#define TMN_WARP_ASKS 3             // (review347 M3) the first ask + 2 more ...
#define TMN_WARP_WINDOW_MS 10000    //   ... only within this after the death's end (a player is never moved late)
#define TMN_CAM_NEAR 0.1f
#define TMN_CAM_FAR 1000.0f
#define TMN_CAM_ASPECT (16.0f / 9.0f)

static struct {
    bool act_open;              // LoK g_act_open
    int hurt_prev;              // LoK note_hurt's prev (-1 = none)
    bool dead;                  // LoK sora.c's dead (BEAT death / revive)
    uint64_t up_at;             // LoK's up_at: the frame he stood again (0 = not yet)
    bool jumping;               // the last update was a driven jump (ACT jump on the edge)
    int act_slot[NET_MAX_PEERS];// LoK AVS[k].act_slot
    int atk_n, atk_left;        // LoK g_atk_cmd_n / g_atk_cmd_left
    uint64_t atk_t0, atk_next;  // LoK g_atk_cmd_t0 / g_atk_cmd_next
    unsigned atk_dropped;       // LoK g_atk_cmd_dropped
    float face_yaw;             // a face command's heading
    int face_left;              // updates left to turn Link (0 = none)
    uint64_t now;               // this update's ms (tmn_pilot; the press queue's clock, LoK's GetTickCount64)
    bool cam_ok;                // this frame's camera (on screen)
    float view[12], proj[4];
    // (s346 tdie) die / act pause / the respawn
    int plus_num;               // act pause: the command whose one + press is still to go (0 = none)
    uint64_t plus_at;           //   when it was taken (review347 M2: dropped after TMN_ATK_EXPIRE_MS unpressed)
    uint64_t last_driven;       // (review347 M2) the last driven update (a goto not driven for TMN_ATK_EXPIRE_MS = failed)
    int nd_num;                 //   the command it counts for
    int die_want;               // die: the command waiting for a world update to write life 0 in (0 = none)
    uint64_t die_asked;         //   when it was taken
    int die_num;                // die: written, waiting for the death (0 = none)
    uint64_t die_at;            //   when life 0 was written
    bool die_driven;            // this death came from the autopilot's die (the Continue press is ours)
    int last_life;              // (review347 L3) Link's life at the last world update (-1 = not read)
    int rs;                     // TMN_RS_*
    uint64_t rs_dead_at, rs_end;   // the death, the death's end (TotK's reload over)
    bool rs_ran;                // (review347 M1) TotK's death really ran: its Game Over screen, or a load / no world, was seen
    bool rs_alive;              // (review347 L4) back in control once since the death (a life 0 after it = a new death)
    int rs_slot, rs_asks;       // TMN_RS_WARP: the friend asked for, asks so far
    unsigned rs_warps0;         //   TMX.warps() at the ask (review347 M3: the warp started = it moved)
    uint64_t rs_ask_at;         //   the last ask
    bool rs_started, rs_loaded; //   TotK's fast travel started (TMX.warps moved) / its load seen after that
    uint64_t go_seen, go_next;  // the Game Over screen first seen / the next Continue press
    int go_presses;
    bool go_out_said;           // (review347 L4) "no presses left" said once
    uint64_t extra_press;       // the Continue press for this update (any update, driven or not)
    int respawn_key;            // TOTK_SORA_MELTY_RESPAWN: 0 = not read yet, 1 = off, 2 = on
    unsigned deaths, placed, warps;   // (diag)
} TMN = {.hurt_prev = -1};
enum { TMN_RS_NONE, TMN_RS_DEAD, TMN_RS_WARP };

// ---- ACT (LoK note_act_attack / note_act_tick / the jump's ACT)
static void tmn_attack(int motion) {
    if (!NET.melty) return;
    if (TMN.act_open) sora_melty_addon_act("attack", SORA_MELTY_ACT_END, "");
    char d[24];
    nact_detail(d, (int)sizeof d, motion);
    sora_melty_addon_act("attack", SORA_MELTY_ACT_START, d);
    TMN.act_open = true;
}
static void tmn_act_tick(bool swinging) {
    if (TMN.act_open && (!swinging || !NET.melty)) {
        if (NET.melty) sora_melty_addon_act("attack", SORA_MELTY_ACT_END, "");
        TMN.act_open = false;
    }
}
// jumping = Sora drives and Link's phase is the jump this update; high = the High Jump's motion (201)
static void tmn_jump_tick(bool jumping, bool high) {
    if (jumping && !TMN.jumping && NET.melty) {
        char d[24];
        nact_detail(d, (int)sizeof d, high ? NACT_MOT_HIGH_JUMP : NACT_MOT_JUMP);
        sora_melty_addon_act("jump", SORA_MELTY_ACT_START, d);
    }
    TMN.jumping = jumping;
}

// ---- HURT (LoK note_hurt): life = Link's raw life (quarter hearts), skip = a load / dead / Mickey's rescue
static void tmn_hurt(int life, bool skip) {
    int drop = nnote_hurt_step(&TMN.hurt_prev, life, !NET.melty || skip);
    if (drop > 0) sora_melty_addon_hurt(0, (float)drop, "quarter hearts");
}

// ---- BEAT death / revive (LoK sora.c's dead block); life < 0 = not read (no change); frame counts from 1
static void tmn_life(int life, bool ground, uint64_t frame) {
    if (life < 0) return;
    if (life == 0 && !TMN.dead) {
        TMN.dead = true, TMN.up_at = 0;
        if (NET.melty) sora_melty_addon_beat("death", 0, "");
    } else if (TMN.dead && life > 0 && ground) {
        if (!TMN.up_at) TMN.up_at = frame;
        if (frame - TMN.up_at >= TMN_DEAD_HOLD) {
            TMN.dead = false;
            if (NET.melty) sora_melty_addon_beat("revive", 0, "");
        }
    } else if (TMN.dead) TMN.up_at = 0;
}

// ---- PLAYED (LoK av_note_played): k = his slot, room_peer = his room peer id (< 0: not a room peer), t / n = HIS body's
// attack table, has_mot = this copy has the slot's motion for the body drawn; -> NACT_* sent (0 none)
static int tmn_played(int k, int room_peer, const KhPtya *t, int n, int slot, bool other_pose, bool fresh, bool has_mot) {
    if (k < 0 || k >= NET_MAX_PEERS) return 0;
    int was = TMN.act_slot[k];
    TMN.act_slot[k] = other_pose ? -1 : slot;
    if (!NET.melty || room_peer < 0 || fresh || other_pose || slot == was) return 0;
    int motion, kind = nact_kind(slot, t, n, &motion);
    if (kind == NACT_NONE) return 0;
    char what[48];
    nact_detail(what, (int)sizeof what, motion);
    if (has_mot) sora_melty_addon_played(room_peer, nact_name(kind), SORA_MELTY_PLAYED, what);
    else {
        char why[64];
        snprintf(why, sizeof why, "no motion %s here", what);
        sora_melty_addon_played(room_peer, nact_name(kind), SORA_MELTY_PLAYED_REFUSED, why);
    }
    return kind;
}

// ---- FRAME flags (LoK note_flags): camp = the KH2 camp menu up, title = the title screen, paused = the paused tick
static int tmn_flags(bool camp, bool title, bool paused, bool loading, bool dead) {
    int fl = (camp ? SORA_MELTY_FRAME_MENU | SORA_MELTY_FRAME_PAUSED : 0) | (title ? SORA_MELTY_FRAME_MENU : 0) |
             (paused ? SORA_MELTY_FRAME_PAUSED : 0) | (loading ? SORA_MELTY_FRAME_LOADING : 0) | (dead ? SORA_MELTY_FRAME_DEAD : 0);
    DWORD pid = 0;
    HWND fg = GetForegroundWindow();
    if (fg && GetWindowThreadProcessId(fg, &pid) && pid == GetCurrentProcessId()) fl |= SORA_MELTY_FRAME_FOCUSED;
    return fl;
}
// the camera's view (LoK linkpos_camera_view rows right / up / back + translation; linkpos_camera_proj near, far, fovy,
// aspect) from a look-at pose; false = no usable pose
static bool tmn_cam(const double eye[3], const double tg[3], float fovy, float v[12], float pr[4]) {
    double b[3] = {eye[0] - tg[0], eye[1] - tg[1], eye[2] - tg[2]};
    double bl = sqrt(b[0] * b[0] + b[1] * b[1] + b[2] * b[2]);
    if (!(bl > 1e-6) || !isfinite(bl) || !(fovy > 0 && fovy < 3.1f)) return false;
    b[0] /= bl, b[1] /= bl, b[2] /= bl;
    double r[3] = {b[2], 0, -b[0]};   // up (0, 1, 0) x back
    double rl = sqrt(r[0] * r[0] + r[2] * r[2]);
    if (!(rl > 1e-6)) return false;   // (straight up / down: no heading)
    r[0] /= rl, r[2] /= rl;
    double u[3] = {b[1] * r[2] - b[2] * r[1], b[2] * r[0] - b[0] * r[2], b[0] * r[1] - b[1] * r[0]};   // back x right
    const double *rows[3] = {r, u, b};
    for (int i = 0; i < 3; i++) {
        v[i * 4 + 0] = (float)rows[i][0], v[i * 4 + 1] = (float)rows[i][1], v[i * 4 + 2] = (float)rows[i][2];
        v[i * 4 + 3] = (float)-(rows[i][0] * eye[0] + rows[i][1] * eye[1] + rows[i][2] * eye[2]);
    }
    pr[0] = TMN_CAM_NEAR, pr[1] = TMN_CAM_FAR, pr[2] = fovy, pr[3] = TMN_CAM_ASPECT;
    return true;
}
// one remote drawn this frame: on screen (LoK av_note_drawn's camera part); feet in metres
static bool tmn_on_screen(const float feet[3]) {
    float c[3] = {feet[0], feet[1] + NNOTE_CHEST_M, feet[2]};
    return TMN.cam_ok && nnote_on_screen(TMN.view, TMN.proj, c, NNOTE_BALL_M);
}

// ---- autopilot (LoK sora.c np_* + atk_cmd_*), bound to Tears
static void tmn_atk_queue(int n) {   // (LoK atk_cmd_queue)
    n = n < 1 ? 1 : n > TMN_ATK_MAX ? TMN_ATK_MAX : n;
    TMN.atk_n = TMN.atk_left = n, TMN.atk_t0 = TMN.now, TMN.atk_next = 0;
    LOG("[tnet] melty autopilot: attack %d queued", n);
}
// the attack button on the updates a queued press fires (LoK atk_cmd_press; fresh = not driving this update)
static uint64_t tmn_atk_press(bool fresh, uint64_t now) {
    if (!TMN.atk_left) return 0;
    if (TMN.atk_left == TMN.atk_n && now - TMN.atk_t0 > TMN_ATK_EXPIRE_MS) {
        LOG("[tnet] melty autopilot: attack command dropped (no driven frame for %d s)", TMN_ATK_EXPIRE_MS / 1000);
        TMN.atk_left = 0, TMN.atk_dropped++;
        return 0;
    }
    if (fresh || now < TMN.atk_next) return 0;
    if (TMN.atk_left == TMN.atk_n) LOG("[tnet] melty autopilot: attack command: %d press(es)", TMN.atk_n);
    TMN.atk_left--, TMN.atk_next = now + TMN_ATK_GAP_MS;
    return TMN_BTN_ATTACK;
}
static bool tmn_np_on(void) { return NET.melty && sora_melty_addon_pilot_on(); }
static void tmn_np_face(float yaw) { TMN.face_yaw = yaw, TMN.face_left = TMN_FACE_UPDATES; }
static bool tmn_np_peer_feet(int peer, float out[3]) {   // (LoK np_peer_feet, verbatim)
    uint64_t now = GetTickCount64();
    for (int k = 0; k < NET_MAX_PEERS; k++) {
        NetPeerSlot *sl = &NET.slot[k];
        if (!sl->used || !nmelty_is(sl->ip, sl->port) || nmelty_peer(sl->ip) != peer || sl->hidden) continue;
        PeerPose q = peer_sample(&sl->p, now);
        if (!q.valid) return false;
        memcpy(out, q.feet, sizeof q.feet);
        return true;
    }
    return false;
}
static void tmn_np_attack(int n) {
    if (n <= 0) TMN.atk_left = 0;
    else tmn_atk_queue(n);
}
static int tmn_np_attack_left(void) { return TMN.atk_left; }
static unsigned tmn_np_attack_dropped(void) { return TMN.atk_dropped; }
static void tmn_np_took_first(void) { LOG("[tnet] melty autopilot: took its first command (Tears has no Melty test-mode self-drive to stand down)"); }

// ---- (s346 tdie) die + act pause, taken before NetPilot sees them (LoK's sora_net_pilot.h unchanged)
static NetPilot g_tmn_np;   // (defined below with its NpIo)
// np_tick + np_start's bookkeeping for a command Tears answers itself: the first command owns the stick, the one running ends
// (idle), counted, its number
static void tmn_np_begin(NetPilot *p, const sora_melty_pilot *c) {
    if (!p->owns) {
        p->owns = true;
        if (p->io.took_first) p->io.took_first();
    }
    if (p->mode != NP_NONE) {
        if (p->mode == NP_PRESS) p->io.attack(0);
        p->io.report(p->number, SORA_MELTY_PILOT_IDLE, 0);
        np_let_go(p);
    }
    p->cmds++;
    p->number = c->number, p->jump = false;
}
// NpIo.take: every command but die / act pause goes to NetPilot as before (its answers unchanged: act <other> = failed)
static int tmn_np_take(sora_melty_pilot *out) {
    for (int i = 0; i < 8; i++) {
        if (!sora_melty_addon_take_pilot(out)) return 0;
        // a new command ends the ones of ours still running, as np_start ends NetPilot's (idle, or arrived when it is done)
        if (TMN.die_want) {
            sora_melty_addon_report_pilot(TMN.die_want, SORA_MELTY_PILOT_IDLE, 0);
            LOG("[tnet] melty autopilot: die (command %d) ended by command %d before its write: nothing written", TMN.die_want, out->number);
            TMN.die_want = 0;
        }
        if (TMN.die_num) {   // (review347 L3: written, its death not read yet)
            bool dead = TMN.last_life == 0;
            sora_melty_addon_report_pilot(TMN.die_num, dead ? SORA_MELTY_PILOT_ARRIVED : SORA_MELTY_PILOT_IDLE, 0);
            LOG("[tnet] melty autopilot: die (command %d) ended by command %d: %s", TMN.die_num, out->number,
                dead ? "arrived (life 0)" : "idle (life 0 written, the death not read yet; nothing written back)");
            TMN.die_num = 0;
        }
        if (TMN.plus_num) {   // (review347 M2: an unpressed + never stays armed behind a newer command)
            sora_melty_addon_report_pilot(TMN.plus_num, SORA_MELTY_PILOT_IDLE, 0);
            LOG("[tnet] melty autopilot: act pause (command %d) ended by command %d before its press: no press", TMN.plus_num, out->number);
            TMN.plus_num = 0;
        }
        bool pause = out->kind == SORA_MELTY_PILOT_ACT && !strcmp(out->action, "pause");
        if (out->kind != SORA_MELTY_PILOT_DIE && !pause) return 1;
        tmn_np_begin(&g_tmn_np, out);
        if (pause) {
            TMN.plus_num = out->number, TMN.plus_at = TMN.now;
            sora_melty_addon_report_pilot(out->number, SORA_MELTY_PILOT_MOVING, 0);
            LOG("[tnet] melty autopilot: act pause (command %d): one + press (the KH2 camp, TotK's pause button) on the next driven update, "
                "or now while the camp is open (it closes it)", out->number);
        } else {
            TMN.die_want = out->number, TMN.die_asked = TMN.now;
            sora_melty_addon_report_pilot(out->number, SORA_MELTY_PILOT_MOVING, 0);
            LOG("[tnet] melty autopilot: die (command %d): Link's life 0 (sora_totk_link_set_life) on the next world update in control", out->number);
        }
    }
    return 0;
}

// ---- (s346 tdie) die's write, TotK's Game Over Continue (fallback press) and the respawn beside the leader
typedef struct {
    bool world;          // Link in the world (his position read)
    bool loading;        // TotK's load fade, or no world
    bool free;           // (review347 M3) free play: no event, no load, no menu / system screen (sora_totk_world_flags & 7 == 0)
    int life;            // Link's life, quarter hearts (-1 = not read)
    bool gameover;       // TotK's Game Over screen (GameOver_NN) is open
    float feet[3];       // Link's feet (metres), when world
} TmnLife;
static struct {   // the game's side (the glue binds the exe; tmelty_test.c binds fakes)
    int (*set_life)(int32_t life);                                   // sora_totk_link_set_life
    bool (*leader)(const float feet[3], int *slot, float out[3], const char **name);   // the party leader drawn here
    bool (*place)(int slot);                                         // ask the warp to that friend (twp_ask)
    unsigned (*warps)(void);                                         // (review347 M3) fast travels started so far (TWP.nwarps)
    bool (*menu_open)(void);                                         // (review347 M2) the KH2 camp is open (camp_busy)
} TMX;
// the respawn's key (TOTK_SORA_MELTY_RESPAWN, read once; the Melty driver only)
static bool tmn_respawn_on(void) {
    if (!TMN.respawn_key) {
        const char *e = sora_totk_cfg("TOTK_SORA_MELTY_RESPAWN");
        TMN.respawn_key = e && *e == '0' ? 1 : 2;
        LOG("[tnet] melty respawn: %s (TOTK_SORA_MELTY_RESPAWN, default 1): after TotK's own death and reload, Link beside his party leader",
            TMN.respawn_key == 2 ? "ON" : "OFF");
    }
    return TMN.respawn_key == 2;
}
static float tmn_dist(const float a[3], const float b[3]) {
    float dx = a[0] - b[0], dy = a[1] - b[1], dz = a[2] - b[2];
    return sqrtf(dx * dx + dy * dy + dz * dz);
}
// (review347 L1 / L2) die's answers that need no world update: autopilot off = failed, nothing written; too old = failed. Every
// tick (tmn_pilot: the world update and the paused tick), so a die taken behind a menu still gets its answer.
static void tmn_die_watch(uint64_t now) {
    if (TMN.die_want && (!tmn_np_on() || now - TMN.die_asked > TMN_DIE_WAIT_MS)) {
        sora_melty_addon_report_pilot(TMN.die_want, SORA_MELTY_PILOT_FAILED, 0), g_tmn_np.failed++;
        LOG("[tnet] melty autopilot: die (command %d) failed: %s; nothing written", TMN.die_want,
            !tmn_np_on() ? "autopilot off / out of the room" : "Link not in free play within 5 s");
        TMN.die_want = 0;
    }
    if (TMN.die_num && now - TMN.die_at > TMN_DIE_WAIT_MS) {
        sora_melty_addon_report_pilot(TMN.die_num, SORA_MELTY_PILOT_FAILED, 0), g_tmn_np.failed++;
        LOG("[tnet] melty autopilot: die (command %d) failed: no death %d s after the write (life %d); nothing written back", TMN.die_num,
            TMN_DIE_WAIT_MS / 1000, TMN.last_life);
        TMN.die_num = 0, TMN.die_driven = false;
    }
}
static void tmn_rs_reset(void) {
    TMN.rs = TMN_RS_NONE, TMN.die_driven = false, TMN.rs_end = 0, TMN.rs_ran = TMN.rs_alive = false;
    TMN.go_seen = TMN.go_next = 0, TMN.go_presses = 0, TMN.go_out_said = false;
}
// (review347 M3) ask the warp to friend k (one of at most TMN_WARP_ASKS): false = the ask was not sent
static bool tmn_warp_ask(int k, const char *name, float d, uint64_t now) {
    if (!TMX.place || !TMX.place(k)) {
        LOG("[tnet] melty respawn: %s is %.2f m away; the warp to a friend refused the ask (off / busy), ask %d", name, d, TMN.rs_asks + 1);
        return false;
    }
    TMN.rs_asks++, TMN.rs_slot = k, TMN.rs_ask_at = now, TMN.rs_warps0 = TMX.warps ? TMX.warps() : 0, TMN.rs_started = TMN.rs_loaded = false;
    LOG("[tnet] melty respawn: %s is %.2f m away: asked the warp to a friend (TotK's own fast travel to his spot), ask %d, %.1f s after the death's end",
        name, d, TMN.rs_asks, (now - TMN.rs_end) / 1000.0);
    return true;
}
// once a world update, before tmn_pilot (the die is written here: the game thread, Link in free play)
static void tmn_respawn_tick(const TmnLife *in, uint64_t now) {
    TMN.extra_press = 0;
    TMN.last_life = in->world ? in->life : -1;
    // control = free play with Link alive: the die's write and the death's end both need it (review347 M3: no event / screen)
    bool control = in->world && in->free && !in->loading && in->life > 0 && !in->gameover;
    tmn_die_watch(now);   // (review347 L1 / L2: autopilot off or too old first)
    if (TMN.die_want && control) {
        int n = TMN.die_want, r = TMX.set_life ? TMX.set_life(0) : -1;
        TMN.die_want = 0;
        if (r < 0) {
            sora_melty_addon_report_pilot(n, SORA_MELTY_PILOT_FAILED, 0), g_tmn_np.failed++;
            LOG("[tnet] melty autopilot: die (command %d) failed: sora_totk_link_set_life(0) refused (%d)", n, r);
        } else {
            TMN.die_num = n, TMN.die_at = now, TMN.die_driven = true;
            LOG("[tnet] melty autopilot: die (command %d): Link's life %d -> 0 (set %d): TotK's own death; nothing written back", n, in->life, r);
        }
    }
    if (TMN.die_num && in->world && in->life == 0) {
        sora_melty_addon_report_pilot(TMN.die_num, SORA_MELTY_PILOT_ARRIVED, 0);
        LOG("[tnet] melty autopilot: die (command %d) arrived: Link's life 0, %llu ms after the write", TMN.die_num, (unsigned long long)(now - TMN.die_at));
        TMN.die_num = 0;
    }
    if (!NET.melty) {   // (review347 L5: out of the room: no death of before is placed at the next join)
        if (TMN.rs != TMN_RS_NONE) LOG("[tnet] melty respawn: out of the Melty room: the respawn state is dropped");
        tmn_rs_reset();
        return;
    }
    // the death (TotK's own): from here nothing is written or moved until its reload is over
    bool dead_now = in->world && in->life == 0;
    if (dead_now && (TMN.rs != TMN_RS_DEAD || TMN.rs_alive)) {   // (review347 L4: life 0 again after the reload = a new death)
        if (TMN.rs == TMN_RS_WARP) LOG("[tnet] melty respawn: died again during the warp: that placement is over");
        bool driven = TMN.die_driven;
        tmn_rs_reset();
        TMN.die_driven = driven;
        TMN.rs = TMN_RS_DEAD, TMN.rs_dead_at = now, TMN.deaths++;
        LOG("[tnet] melty respawn: Link died (life 0%s, death %u); nothing written or moved until TotK's own reload is over",
            driven ? ", the autopilot's die" : "", TMN.deaths);
    }
    if (TMN.rs == TMN_RS_DEAD && in->gameover) {   // TotK's Game Over waits for Continue
        TMN.rs_ran = true;
        if (!TMN.go_seen) TMN.go_seen = now, LOG("[tnet] melty respawn: TotK's Game Over screen up %.1f s after the death", (now - TMN.rs_dead_at) / 1000.0);
        if ((TMN.die_driven || tmn_np_on()) && now - TMN.go_seen >= TMN_GO_PRESS_MS && now >= TMN.go_next) {
            if (TMN.go_presses < TMN_GO_PRESS_MAX) {
                TMN.extra_press |= TMN_BTN_A, TMN.go_presses++, TMN.go_next = now + TMN_GO_PRESS_GAP_MS;
                LOG("[tnet] melty respawn: FALLBACK PRESS A on the Game Over screen's Continue (%d of %d; no engine call known for it; %s)", TMN.go_presses,
                    TMN_GO_PRESS_MAX, TMN.die_driven ? "the autopilot's die" : "autopilot on: Melty's lab copy has no pad");
            } else if (!TMN.go_out_said) {
                TMN.go_out_said = true;
                LOG("[tnet] melty respawn: %d Continue presses and TotK's Game Over screen is still up: no more presses", TMN_GO_PRESS_MAX);
            }
        }
    }
    if (TMN.rs == TMN_RS_NONE) return;
    if (TMN.rs == TMN_RS_WARP && !TMN.rs_started && TMN.rs_asks && TMX.warps && TMX.warps() != TMN.rs_warps0) {   // (any update: its event starts at once)
        TMN.rs_started = true;
        LOG("[tnet] melty respawn: the warp started (TotK's fast travel), %.1f s after the death's end", (now - TMN.rs_end) / 1000.0);
    }
    if (!control) {   // (dead, Game Over, a load, an event / menu: wait)
        if (TMN.rs == TMN_RS_DEAD) {
            if (in->loading || !in->world) TMN.rs_ran = true;   // (review347 M1: TotK's reload)
            if (!TMN.rs_alive) TMN.rs_end = 0;
        }
        if (TMN.rs == TMN_RS_WARP && TMN.rs_started && (in->loading || !in->world)) TMN.rs_loaded = true;
        return;
    }
    if (TMN.rs == TMN_RS_DEAD) {
        if (!TMN.rs_end) {
            TMN.rs_end = now, TMN.rs_alive = true;
            if (!TMN.rs_ran) {   // (review347 M1: life back without TotK's Game Over or a reload: Heartless / Mickey / a fairy (GUESS))
                LOG("[tnet] melty respawn: life back (%d) %.1f s after the life 0 without TotK's Game Over or reload: not a death, no placement",
                    in->life, (now - TMN.rs_dead_at) / 1000.0);
                tmn_rs_reset();
                return;
            }
            LOG("[tnet] melty respawn: the death's end: TotK's own reload is over %.1f s after the death (life %d, Link at %.2f %.2f %.2f)",
                (now - TMN.rs_dead_at) / 1000.0, in->life, in->feet[0], in->feet[1], in->feet[2]);
        }
        if (now - TMN.rs_end < TMN_RESPAWN_SETTLE_MS) return;
        uint64_t end = TMN.rs_end;
        tmn_rs_reset();
        TMN.rs_end = end;
        if (!tmn_respawn_on()) return;
        int k = -1;
        float lf[3];
        const char *name = "?";
        if (!TMX.leader || !TMX.leader(in->feet, &k, lf, &name)) {
            LOG("[tnet] melty respawn: no friend drawn here: Link stays where TotK put him");
            return;
        }
        float d = tmn_dist(in->feet, lf);
        if (d <= TMN_RESPAWN_BESIDE_M) {
            TMN.placed++;
            LOG("[tnet] melty respawn: beside %s already: %.2f m (<= %.1f), %.1f s after the death's end: no move", name, d, TMN_RESPAWN_BESIDE_M,
                (now - TMN.rs_end) / 1000.0);
            return;
        }
        TMN.rs = TMN_RS_WARP, TMN.rs_asks = 0, TMN.rs_ask_at = 0, TMN.warps++;
        if (!tmn_warp_ask(k, name, d, now)) TMN.rs_ask_at = now;   // (a refused ask: tried again below, inside the window)
        return;
    }
    // TMN_RS_WARP: started = the fast travel count moved (review347 M3); a refused / unanswered ask is tried again inside the window
    int k = -1;
    float lf[3];
    const char *name = "?";
    bool have = TMX.leader && TMX.leader(in->feet, &k, lf, &name);
    float d = have ? tmn_dist(in->feet, lf) : -1;
    if (TMN.rs_started) {
        if (TMN.rs_loaded) {
            TMN.rs = TMN_RS_NONE, TMN.placed++;
            LOG("[tnet] melty respawn: after the warp: %s %.2f m away, %.1f s after the death's end", have ? name : "(no friend drawn)", d,
                (now - TMN.rs_end) / 1000.0);
        } else if (now - TMN.rs_end > TMN_RESPAWN_GIVEUP_MS) {
            TMN.rs = TMN_RS_NONE;
            LOG("[tnet] melty respawn: the warp started but no load came in %d s after the death's end: given up", TMN_RESPAWN_GIVEUP_MS / 1000);
        }
        return;
    }
    if (now - TMN.rs_ask_at < TMN_WARP_START_MS) return;   // (the ask's answer + the fire take up to 2.5 s)
    if (TMN.rs_asks < TMN_WARP_ASKS && now - TMN.rs_end <= TMN_WARP_WINDOW_MS && have && d > TMN_RESPAWN_BESIDE_M) {
        LOG("[tnet] melty respawn: the warp did not start (refused or unanswered: see the [warp] lines)");
        if (!tmn_warp_ask(k, name, d, now)) TMN.rs_ask_at = now;
        return;
    }
    TMN.rs = TMN_RS_NONE;
    if (have && d <= TMN_RESPAWN_BESIDE_M) LOG("[tnet] melty respawn: beside %s now: %.2f m, no warp needed", name, d);
    else LOG("[tnet] melty respawn: the warp never started (%d ask(s), see the [warp] lines): Link stays where TotK put him, %s %.2f m away",
             TMN.rs_asks, have ? name : "(no friend drawn)", d);
}
// (s346) the party leader drawn here: the nearest live Melty friend (maxPlayers 2 = the one friend; GUESS for more: Melty's
// "friend it joined" is not in the C glue, its fallback "nearest player" is used)
static bool tmn_leader_near(const float feet[3], int *slot, float out[3], const char **name) {
    uint64_t now = GetTickCount64();
    float best = -1;
    for (int k = 0; k < NET_MAX_PEERS; k++) {
        NetPeerSlot *sl = &NET.slot[k];
        if (!sl->used || !nmelty_is(sl->ip, sl->port) || sl->hidden) continue;
        PeerPose q = peer_sample(&sl->p, now);
        if (!q.valid) continue;
        float d = tmn_dist(feet, q.feet);
        if (best >= 0 && d >= best) continue;
        best = d, *slot = k, memcpy(out, q.feet, sizeof q.feet), *name = sl->p.name[0] ? sl->p.name : "a friend";
    }
    return best >= 0;
}

static NetPilot g_tmn_np = {.io = {tmn_np_on, tmn_np_take, sora_melty_addon_report_pilot, sora_melty_addon_steer_target,
                                   sora_melty_addon_steer_stop, sora_melty_addon_steer_update, tmn_np_face, tmn_np_peer_feet, tmn_np_attack,
                                   tmn_np_attack_left, tmn_np_attack_dropped, tmn_np_took_first}};

// what the autopilot gives the game this update: the left stick (stick = false: let go) and the presses
typedef struct { bool stick; float lx, ly; uint64_t press; } TmnPad;
static float tmn_wrap(float a) { return remainderf(a, 6.28318531f); }
// once an update (LoK pilot_frame + pilot_stick + pilot_press): driven = Sora drives (feet = Link's, metres), face = Link's
// heading now, cf = the camera's forward x, z (NULL: none), dt in seconds, now in ms. The stick only on a driven update (LoK
// pilot_stick runs in the driving tick only).
static TmnPad tmn_pilot(bool driven, float dt, const float feet[3], float face, const float cf[2], uint64_t now) {
    TmnPad o = {0};
    TMN.now = now;
    unsigned before = g_tmn_np.cmds;
    np_tick(&g_tmn_np, driven, dt, driven ? feet : NULL, cf);
    if (g_tmn_np.cmds != before)
        LOG("[tnet] melty autopilot: command %d taken (%u so far, %u failed)", g_tmn_np.number, g_tmn_np.cmds, g_tmn_np.failed);
    float st[2];
    if (driven && np_stick(&g_tmn_np, st)) o.stick = true, o.lx = st[0], o.ly = st[1], TMN.face_left = 0;   // (a goto: the stick is its)
    else if (TMN.face_left > 0 && !tmn_np_on()) TMN.face_left = 0;   // (review341m F4: autopilot off = np_tick let go: the face push too)
    else if (TMN.face_left > 0 && driven) {
        if (fabsf(tmn_wrap(TMN.face_yaw - face)) <= TMN_FACE_OK) TMN.face_left = 0;
        else {
            np_stick_for(TMN.face_yaw, cf, TMN_FACE_PUSH, st);
            o.stick = true, o.lx = st[0], o.ly = st[1], TMN.face_left--;
        }
    }
    if (np_take_jump(&g_tmn_np, !driven)) o.press |= TMN_BTN_JUMP;
    o.press |= tmn_atk_press(!driven, now);
    // (s346 act pause; review347 M2) the + press: on a driven update, or at once while the camp is open (a second pause closes it);
    // autopilot off = failed, nothing pressed (as np_tick lets go); unpressed for TMN_ATK_EXPIRE_MS = failed (the attack queue's rule)
    if (TMN.plus_num && (!tmn_np_on() || now - TMN.plus_at > TMN_ATK_EXPIRE_MS)) {
        sora_melty_addon_report_pilot(TMN.plus_num, SORA_MELTY_PILOT_FAILED, 0), g_tmn_np.failed++;
        LOG("[tnet] melty autopilot: act pause (command %d) failed: %s; no press", TMN.plus_num,
            !tmn_np_on() ? "autopilot off" : "no driven update and no camp open for 15 s");
        TMN.plus_num = 0;
    }
    bool menu = TMX.menu_open && TMX.menu_open();
    if (TMN.plus_num && (driven || menu)) {
        o.press |= TMN_BTN_PLUS;
        sora_melty_addon_report_pilot(TMN.plus_num, SORA_MELTY_PILOT_ARRIVED, 0);
        LOG("[tnet] melty autopilot: act pause (command %d): the + press (%s)", TMN.plus_num, menu ? "the camp is open: closes it" : "opens the camp");
        TMN.plus_num = 0;
    }
    // (review347 M2) a goto that is never driven (the world stopped behind a menu) gets a terminal answer, as an unfired attack does
    if (driven || g_tmn_np.number != TMN.nd_num) TMN.last_driven = now, TMN.nd_num = g_tmn_np.number;   // (counted from the later of its start / the last driven update)
    if (g_tmn_np.mode == NP_GOTO && !driven && now - TMN.last_driven > TMN_ATK_EXPIRE_MS) {
        sora_melty_addon_report_pilot(g_tmn_np.number, SORA_MELTY_PILOT_FAILED, 0), g_tmn_np.failed++;
        LOG("[tnet] melty autopilot: goto (command %d) failed: not driven for %d s (a menu / the camp / a load)", g_tmn_np.number, TMN_ATK_EXPIRE_MS / 1000);
        np_let_go(&g_tmn_np);
    }
    tmn_die_watch(now);   // (review347 L1 / L2: also in the paused tick)
    o.press |= TMN.extra_press, TMN.extra_press = 0;   // (s346: the Game Over Continue press, tmn_respawn_tick's)
    return o;
}
