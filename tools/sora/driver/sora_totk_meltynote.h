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
} TMN = {.hurt_prev = -1};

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
static NetPilot g_tmn_np = {.io = {tmn_np_on, sora_melty_addon_take_pilot, sora_melty_addon_report_pilot, sora_melty_addon_steer_target,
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
    return o;
}
