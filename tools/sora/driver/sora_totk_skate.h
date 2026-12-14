// Sora in TotK (Tears of the Keyblade), s337 tskate: KH2's skateboard (F_TT010) in front of the first shrines, ported from Legend
// of Kairi (Sora in BotW, D:/SoraBotW/src/sw-a41): runtime/sora_skate.h (s110 / s118 skate) + its sora.c hunks (skt_ride before
// the presses, the ollie's own height, skt_move after the ACTION physics, the rider actor in place of the body, no climb try while
// riding). Same names, same numbers, same GUESSes; the pure rules are sora_totk_skate_core.h (host test skate_test.c). Included
// once by sora_totk.c after sora_totk_ghost.h (it reads the servo's MV / MX, the layout's MG_* buttons, savept's SV_DOOR, ghost's
// water, Mickey's MK.body, the forms' fm_in_form, levels' sidecar hooks). Game thread only.
//
// What it does (LoK): boards lie in front of the first shrines; only the nearest is drawn / rideable. Triangle within SKC_REACH of
// it on the ground = get on: the KH2 rider actor (P_EX100 body + the board's bones, KH2's skate motions; one actor, so rider and
// board never drift apart) is drawn in place of Sora's body; the stick steers / pushes / coasts / brakes (the board's velocity goes
// to the servo in place of the walk); Cross = an ollie (its own height); Square in the air = a flip trick (4, in turn, each with
// its KH2 sound); Triangle on the ground = get off (a short slide), the board stays where you got off. Link's own states (climb,
// swim, glide, a hit, an event, a load, death, Mickey, a Drive Form, a warp) get you off by themselves; a climb / swim / glide
// get-off puts the board "in the pocket": back at your feet after 0.5 s on dry ground (LoK skpocket 1).
// Data (LoK's bake, KH2 only: sorabuild step "skate", tools_s110s/skatebake): <forms>/skate_board_{model,pose}.bin and
// skate_sora_{model,pose}.bin (Tears has no Roxas: no skate_rox), the motion table sora_params_skate.h (LoK's, generated). The
// sounds: se334 of F_TT010.a.us in the sfx pack (sorabuild sfx_skate, "skatese_v1"); none = a silent board (logged).
//
// Tears differences (the base game, not new behaviour):
//   - the spots: LoK's five Great Plateau spots do not exist in TotK; Tears = the same rule (door + front x 8 + side x 3, y + 1,
//     yaw = rot + 90 deg, LoK S118) on the 4 Great Sky Island shrine doors of sora_totk_savept.h SV_DOOR (positions VERIFIED
//     there, the facing a GUESS). The ground under each spot is GUESS until walked: LoK's floor ray stands the board on it.
//     LoK's fifth board (the Shrine of Resurrection's exit, the user's own spot) has no TotK twin: a question for the user.
//   - the sidecar: LoK writes skate.txt next to the BotW save at every get-off; Tears keeps the same "B<n> ..." text as a
//     member of the levels sidecar (<profile>/sora_kh2/<slot>.json, written with it). LoK's default skloadhome 1 = every
//     save load puts the boards back at their spots anyway, so this only matters with TOTK_SORA_SKATE_LOADHOME=0.
//   - Link's own states come from Tears' servo (sora_totk_move.h): an update the servo hands the body back to TotK = LoK's
//     "st != LINK_GROUND / LINK_AIR" get-off (the hand-back's reason says which: a hurt reaction = LoK's "hit").
//   - Triangle is blocked from TotK while the board is in reach or ridden (LoK skt_eat_x: BotW's X stripped by the exe).
// Not ported: co-op netskate (a friend's board, LoK NF_SKATE): co-op stage, later. Roxas' rider (no Roxas in Tears).
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_; read once at the first update). LoK's live keys:
//   TOTK_SORA_SKATE=1              the boards (default SKATE_DEFAULT 0 = one "off" line, nothing else; LoK "skate", LoK default 1)
//   TOTK_SORA_SKATE_LOG=1          speed / heading / motion lines while riding + the floor ray      (LoK skatelog)
//   TOTK_SORA_SKATE_SND=0          a silent board                                                    (LoK skatesnd)
//   TOTK_SORA_SKATE_LOADHOME=0     keep the boards where they were left, per save                    (LoK skloadhome, default 1)
//   TOTK_SORA_SKATE_POCKET=0       a climb / swim / glide get-off leaves the board where it was      (LoK skpocket, default 1)
//   TOTK_SORA_SKATE_FLIP=1         the two lean motions swapped                                      (LoK skflip)
//   TOTK_SORA_SKATE_JUMP=<cm>      the ollie's height (120)                                          (LoK skjump)
//   TOTK_SORA_SKATE_MAX / _ACC / _BRAKE / _FRIC / _TURN / _R   x10 / x100 / x100 / x10000 / x1000 / x10 as LoK's skmax / skacc /
//                                  skbrake / skfric / skturn / skr (24 cm/frame, 0.35, 0.9, 0.008, 0.07 rad/frame, 2.2 m)
//   TOTK_SORA_SKATE_HERE=1         TEST AID (LoK live "skatehere"): at the first free ground update the nearest board is put at
//                                  Link's feet, facing as he does (for a lab on any save; never for players)
//   TOTK_SORA_SKATE_NEAR=1         TEST AID (LoK live "skatenear"): all boards logged at the first world update
#pragma once
#include "sora_totk_skate_core.h"

#ifndef SKATE_DEFAULT
#define SKATE_DEFAULT 1   // (s337: ON after lab s1c / s3a PASS = summon, 97 m ride, ollie + trick, Triangle off, key-0 control; LoK ships 1)
#endif
int sora_sfx_id(const char *name);   // (sora_totk_sfx.c = LoK's sora_sfx.c)
int sora_sfx_play(int id, float gain);
int sora_sfx_play_pan(int id, float gain, float pan, bool loop);
bool sora_sfx_playing(int h);
void sora_sfx_stop(int h);
int sora_sfx_event(const char *name, float gain);
bool sora_sfx_ready(void);

#define SKB_N SV_NSKY
#define SKB_NAME_OF(i) SV_NAME[i]   // (savept's door names: Ukouh, Gutanbac, In-isa, Nachoyah)
enum { SKT_BOARD, SKT_SORA, SKT_NW };
static struct {
    int on;                      // TOTK_SORA_SKATE: 0 off, 1 on
    bool init, riding, rider_on, failed, drawn, snapped, reach, was_near, have_last, tick_ok, safe_ok, here_req, near_req;
    int act[SKT_NW];             // the draw actors (> 0 once loaded): the parked board, Sora's rider
    ULONGLONG try_at[SKT_NW];    // (LoK: 600 presents between tries = 10 s)
    float pos[3], yaw;           // the live (nearest) board; yaw as a face: model +z (its nose) = world (sin yaw, cos yaw)
    SkcRide r;                   // riding: heading, speed, turn, velocity (cm per KH frame)
    SkcAnim an;                  // the rider's KH2 motion
    float carry[2];              // the get-off slide (cm per KH frame, decays)
    int carry_n;
    int roll_voice, snd_state, snd[11];
    float last_p[3], prev_p[3];  // Link's feet this tick / when the ride hook last ran (the stall test)
    float safe[3];               // riding: the last dry ground spot under him (an automatic get-off leaves the board there)
    int logn;
    ULONGLONG cd_until;          // no get-on before (ms)
    unsigned snap_n, upd;        // updates since the last floor ray / world updates seen
    unsigned rides, offs, ollies, tricks, pockets;
    char forms[600];
    void (*pose)(int, int, float, const float *, float, float);
    void (*off)(int);
    void (*shadow)(int, float, float);
    int (*load)(const char *, const char *);
    int (*cap)(void);
    int (*body)(void);
} SKATE = {.on = SKATE_DEFAULT, .roll_voice = -1, .snd_state = -1};
static SkcNum g_skn = {SKC_MAX, SKC_ACC, SKC_BRAKE, SKC_FRIC, SKC_TURN, 0};
static float g_skt_reach = SKC_REACH, g_skt_jump = SKC_JUMP;
static int g_skt_flip, g_skt_log, g_skt_snd = 1, g_skt_loadhome = 1, g_skt_pocket = 1;
static struct { bool on; ULONGLONG since; } SKP;   // (LoK s110 pocket)

// ---- the boards (LoK s118): BRD[] = every board's place, SKATE.pos / yaw / snapped = the live copy of board SKB_CUR (the nearest)
static float SKB_HOME[SKB_N][4];
static struct { float pos[3], yaw; bool snapped; } BRD[SKB_N];
static bool BRD_ok;
static int SKB_CUR;
static void skt_brd_fill(void) {
    if (BRD_ok) return;
    BRD_ok = true;
    for (int i = 0; i < SKB_N; i++) {
        float door[4] = {SV_DOOR[i][0], SV_DOOR[i][1], SV_DOOR[i][2], SV_DOOR[i][3]};
        skc_spot(door, SKB_HOME[i]);
        memcpy(BRD[i].pos, SKB_HOME[i], sizeof BRD[0].pos), BRD[i].yaw = SKB_HOME[i][3], BRD[i].snapped = false;
    }
}
static void skt_store(void) { skt_brd_fill(); memcpy(BRD[SKB_CUR].pos, SKATE.pos, sizeof BRD[0].pos), BRD[SKB_CUR].yaw = SKATE.yaw, BRD[SKB_CUR].snapped = SKATE.snapped; }
static void skt_use(int i) {
    skt_store();
    SKB_CUR = i;
    memcpy(SKATE.pos, BRD[i].pos, sizeof SKATE.pos), SKATE.yaw = BRD[i].yaw, SKATE.snapped = BRD[i].snapped;
}
static void skt_home_one(int i) {
    memcpy(BRD[i].pos, SKB_HOME[i], sizeof BRD[0].pos), BRD[i].yaw = SKB_HOME[i][3], BRD[i].snapped = false;
    if (i == SKB_CUR) memcpy(SKATE.pos, BRD[i].pos, sizeof SKATE.pos), SKATE.yaw = BRD[i].yaw, SKATE.snapped = false;
}
static void skt_home(void) { skt_brd_fill(); for (int i = 0; i < SKB_N; i++) skt_home_one(i); }
static const float *skt_bpos(int i) { return i == SKB_CUR ? SKATE.pos : BRD[i].pos; }
static int skt_nearest(const float p[3], float *dist) {
    const float *pos[SKB_N];
    for (int i = 0; i < SKB_N; i++) pos[i] = skt_bpos(i);
    return skc_nearest(pos, SKB_N, SKB_CUR, p, SKB_HYST, dist);
}

// ---- the draw actors (LoK skt_actor): loaded on demand (the parked board within 300 m, the rider within 60 m)
static bool skt_actor(int w) {
    if (SKATE.act[w] > 0) return true;
    ULONGLONG now = GetTickCount64();
    if (!SKATE.load || !SKATE.pose || !SKATE.off || !SKATE.body || !SKATE.cap || SKATE.cap() < SKC_NEED_ACTORS || (SKATE.try_at[w] && now - SKATE.try_at[w] < 10000)) {
        if (!SKATE.failed && (!SKATE.cap || SKATE.cap() < SKC_NEED_ACTORS))
            SKATE.failed = true, LOG("[skate] no board: this exe has %d draw actors, the board needs %d", SKATE.cap ? SKATE.cap() : 0, SKC_NEED_ACTORS);
        return false;
    }
    char mp[700], pp[700];
    const char *k = w == SKT_BOARD ? "board" : "sora";
    snprintf(mp, sizeof mp, "%s/skate_%s_model.bin", SKATE.forms, k), snprintf(pp, sizeof pp, "%s/skate_%s_pose.bin", SKATE.forms, k);
    SKATE.try_at[w] = now ? now : 1;
    int id = SKATE.load(mp, pp);   // (the exe dedupes by path: a hot reload gets the same actor back)
    if (id > 0) {
        SKATE.act[w] = id;
        if (SKATE.shadow) SKATE.shadow(id, SKATE.pos[1], w == SKT_BOARD ? 0.0f : 0.55f);   // (the parked board: no blob; the rider: LoK blob_str(0.55))
        LOG("[skate] %s draw actor %d", w == SKT_BOARD ? "board" : "Sora rider", id);
    } else
        LOG("[skate] %s NOT loaded (%s: LoK's skate bake installed?): no riding with it, nothing else changes", w == SKT_BOARD ? "board" : "Sora rider", mp);
    return id > 0;
}

// ---- the board's sounds (LoK skt_snd: se334 of F_TT010.a.us, sfxskate.py): ready only when the pack has them
static int skt_snd(int i) {
    if (SKATE.snd_state < 0) {
        SKATE.snd_state = g_skt_snd && sora_sfx_ready() && sora_sfx_id("skatese_v1") >= 0 ? 1 : 0;
        if (SKATE.snd_state)
            for (int k = 0; k < 11; k++) {
                char key[48];
                snprintf(key, sizeof key, "se/se334.win32.scd#%d", 15 + k);
                SKATE.snd[k] = sora_sfx_id(key);
            }
        LOG("[skate] board sounds %s", SKATE.snd_state ? "in the pack" : "not in the pack (sfxskate.py not installed) or off: the board is silent");
    }
    return SKATE.snd_state && i >= 0 && i < 11 ? SKATE.snd[i] : -1;
}
// (LoK s172) the ollie / landing / trick sounds go to the friends too, at his feet there (net_note_sfx NULL); the roll loop stays local.
// Tears: sora_totk_sfx.c's co-op hook (co-op driver only; NULL with the net off)
#ifdef SORA_TOTK_NET
extern void (*g_tnet_sfx_note)(int id, float gain, const float *pos, const char *name);
#endif
static void skt_play(int i, float gain) {
    int id = skt_snd(i);
    if (id < 0) return;
    sora_sfx_play(id, gain);
#ifdef SORA_TOTK_NET
    if (g_tnet_sfx_note) g_tnet_sfx_note(id, gain, NULL, NULL);
#endif
}
static void skt_roll_loop(bool on) {
    if (on && (SKATE.roll_voice < 0 || !sora_sfx_playing(SKATE.roll_voice))) {
        int id = skt_snd(SKS_ROLL);
        SKATE.roll_voice = id >= 0 ? sora_sfx_play_pan(id, 0.55f, 0.0f, true) : -1;
    } else if (!on && SKATE.roll_voice >= 0) sora_sfx_stop(SKATE.roll_voice), SKATE.roll_voice = -1;
}
static void skt_quiet(void) { if (SKATE.roll_voice >= 0) skt_roll_loop(false); }   // (LoK s110 review: no roll loop under a menu / a load)

static bool skt_dry(void) {   // (LoK link_water_depth() <= 0.02: Link's Cct water depth, sora_totk_ghost.h; unread = dry)
    float d = 0, s = 0;
    if (WGH.rd) ghost_water(&d, &s);
    return d <= GH_WET_DEPTH;
}
static bool skt_air(void) { return MV.act != MV_IDLE || MV.air_frames > 0; }   // (LoK ACT_AIR(S.act) || S.air_frames)

// LoK skt_dismount. here_ok false (water, the air, a load / warp, death): the board goes back to the last dry ground spot of the ride
static void skt_dismount(const char *why, bool slide, bool here_ok) {
    if (!SKATE.riding) return;
    if (g_skt_pocket && (!strcmp(why, "Link's own state") || !strcmp(why, "glide")))
        SKP.on = true, SKP.since = 0, SKATE.pockets++, LOG("[skate] %s: the board goes in the pocket (back at your feet on dry ground)", why);
    if (!here_ok && SKATE.safe_ok) memcpy(SKATE.pos, SKATE.safe, sizeof SKATE.pos);
    SKATE.riding = SKATE.rider_on = false;
    skt_roll_loop(false);
    if (SKATE.off && SKATE.act[SKT_SORA] > 0) SKATE.off(SKATE.act[SKT_SORA]);
    SKATE.yaw = SKATE.r.heading;   // (the board keeps the way it rolled; the rider's face = the heading while riding)
    S.face = MV.face = SKATE.r.heading;
    float vl = hypotf(SKATE.r.v[0], SKATE.r.v[1]);
    SKATE.carry_n = slide && vl > 2.0f && MV.act == MV_IDLE ? 18 : 0;
    SKATE.carry[0] = SKATE.r.v[0] * 0.8f, SKATE.carry[1] = SKATE.r.v[1] * 0.8f;
    SKATE.r.speed = 0, SKATE.r.v[0] = SKATE.r.v[1] = 0;
    SKATE.cd_until = GetTickCount64() + 750;
    SKATE.snapped = here_ok && MV.act == MV_IDLE;   // (else the floor ray finds the ground again)
    SKATE.safe_ok = false;
    SKATE.offs++;
    // (LoK skt_save_now writes the sidecar now; Tears: with the levels sidecar's next write)
    LOG("[skate] OFF the board (%s): the %s board stays at %.2f %.2f %.2f (rides %u, ollies %u, tricks %u)", why, SKB_NAME_OF(SKB_CUR), SKATE.pos[0], SKATE.pos[1], SKATE.pos[2],
        SKATE.rides, SKATE.ollies, SKATE.tricks);
}

// ---- the sidecar (levels' tl_extra_add): "skate":"B<n> x y z yaw ..." (LoK skt_slot_saved / skt_slot_load)
static void skt_sc_out(FILE *f) {
    if (!SKATE.on) return;
    skt_store();
    float bd[SKB_N][4];
    for (int i = 0; i < SKB_N; i++) memcpy(bd[i], BRD[i].pos, sizeof BRD[0].pos), bd[i][3] = BRD[i].yaw;
    char b[400];
    int n = skc_fmt(b, sizeof b, (const float (*)[4])bd, SKB_N);
    if (n <= 0) return;
    if (b[n - 1] == '\n') b[n - 1] = 0;
    fprintf(f, ",\"skate\":\"%s\"", b);
}
static void skt_sc_in(const char *json, int found, const char *why) {
    (void)why;
    if (!SKATE.on) return;
    skt_brd_fill();
    const char *k = found && !g_skt_loadhome ? strstr(json, "\"skate\":\"") : NULL;
    float bd[SKB_N][4];
    int nread = k ? skc_parse(k + 9, bd, SKB_N) : 0;
    skt_home();
    for (int i = 0; i < nread; i++) memcpy(BRD[i].pos, bd[i], sizeof BRD[0].pos), BRD[i].yaw = bd[i][3], BRD[i].snapped = true;
    float d;   // (BRD[] was just rewritten: the live copy = the board nearest to Link)
    SKB_CUR = 0;
    memcpy(SKATE.pos, BRD[0].pos, sizeof SKATE.pos), SKATE.yaw = BRD[0].yaw, SKATE.snapped = BRD[0].snapped;
    int nb = SKATE.tick_ok ? skt_nearest(SKATE.last_p, &d) : 0;
    if (nb != 0) skt_use(nb);
    if (SKATE.drawn && SKATE.off && SKATE.act[SKT_BOARD] > 0) SKATE.off(SKATE.act[SKT_BOARD]);
    SKATE.drawn = false;
    if (nread) LOG("[skate] save loaded: %d board(s) from its sidecar, the rest at their shrines; nearest = %s (%.1f %.1f %.1f)", nread, SKB_NAME_OF(SKB_CUR), SKATE.pos[0], SKATE.pos[1], SKATE.pos[2]);
    else LOG("[skate] save loaded: %s, boards at the 4 Great Sky Island shrines; nearest = %s", g_skt_loadhome ? "boards back at their spawns (LOADHOME 1)" : "no board in its sidecar", SKB_NAME_OF(SKB_CUR));
    if (SKATE.riding) {   // (LoK s110 review: a load read while riding: the rider actor must not stay drawn at its last pose)
        skt_roll_loop(false);
        if (SKATE.off && SKATE.act[SKT_SORA] > 0) SKATE.off(SKATE.act[SKT_SORA]);
    }
    SKATE.riding = SKATE.rider_on = false, SKATE.carry_n = 0, SKATE.r.speed = 0, SKATE.safe_ok = false;
}

// ---- the servo hooks (sora_totk_move.h; NULL / not riding = exactly as before)
// LoK sora.c "if (SKATE.riding) skt_ride(...); speed = 0": the board steers + pushes; true = riding (the walk sees no stick)
static bool skt_ride_hook(const float dir[2], float sspeed, float kh, const float p[3], bool glide, float *face) {
    if (!SKATE.riding) return false;
    if (glide) { skt_dismount("glide", false, false); return false; }   // (LoK: S.act == ACT_GLIDE)
    bool air = skt_air();
    float vl = hypotf(SKATE.r.v[0], SKATE.r.v[1]);
    float actual = SKATE.have_last ? hypotf(p[0] - SKATE.prev_p[0], p[2] - SKATE.prev_p[2]) / (KH_SCALE * kh) : vl;   // (cm per KH frame)
    SKATE.have_last = true;
    memcpy(SKATE.prev_p, p, sizeof SKATE.prev_p);
    g_skn.run = mv_body()->run;   // (LoK F_RUN: the stick's full push)
    skc_ride(&SKATE.r, &g_skn, dir, sspeed, kh, air, actual);
    *face = SKATE.r.heading;   // (the rider's model faces +z = the board's nose: the KH2 skate motions are made that way)
    if (g_skt_log && ++SKATE.logn % 20 == 0)
        LOG("[skate] speed %.2f heading %.0f deg%s actual %.2f motion %d clock %.0f at %.2f %.2f %.2f", SKATE.r.speed, SKATE.r.heading * 180 / PI, air ? " (air)" : "", actual,
            SKATE.an.rs, SKATE.an.rc, p[0], p[1], p[2]);
    return true;
}
static float skt_jump_hook(void) {   // LoK arc(SKATE.riding ? g_skt_jump : F_JUMP_H): the ollie's own height; < 0 = not riding
    if (!SKATE.riding) return -1;
    SKATE.ollies++;
    LOG("[skate] ollie (%.0f cm) at speed %.2f", g_skt_jump, SKATE.r.speed);
    return g_skt_jump;
}
// LoK skt_move: the board's velocity while riding / the get-off slide after (idle_free = MV_IDLE and no swing / roll / guard)
static bool skt_move_hook(float move[2], float kh, bool idle_free) {
    if (SKATE.riding) {
        move[0] = SKATE.r.v[0] * kh, move[1] = SKATE.r.v[1] * kh;
        return true;
    }
    if (SKATE.carry_n > 0 && idle_free) {
        SKATE.carry_n--;
        move[0] += SKATE.carry[0] * kh, move[1] += SKATE.carry[1] * kh;
        float k = powf(0.88f, kh);
        SKATE.carry[0] *= k, SKATE.carry[1] *= k;
        return true;
    }
    SKATE.carry_n = 0;
    return false;
}
static bool skt_skating(void) { return SKATE.riding; }

// ---- the presses (LoK skt_input), in the pad latch (combo.h g_pad_filter): Triangle gets on / off; the board eats the swing /
// roll / Triangle / L presses (Square in the air = a trick) and Cross in the air (no Aerial Dodge / glide off the board)
static void (*g_skt_prev_filter)(void);
static void skt_pad_filter(void) {
    if (SKATE.on && g_pad_ok) {
        uint64_t *press = &g_pad.pressed, *held = &g_pad.held;
        if (SKATE.riding) {
            if ((*press & MG_X) && !skt_air() && MV.takeoff <= 0 && !A.special) skt_dismount("Triangle", true, true);
            if (SKATE.riding && (*press & MG_Y) && skt_air()) SKATE.an.trick_req = true;
            *press &= ~(uint64_t)(MG_A | MG_Y | MG_X | MG_L), *held &= ~(uint64_t)(MG_X | MG_L);
            if (skt_air()) *press &= ~(uint64_t)MG_B;
        } else if (SKATE.reach) {
            if (*press & MG_X) {
                SKATE.safe_ok = true, memcpy(SKATE.safe, SKATE.pos, sizeof SKATE.safe);   // (the parked spot: dry ground next to him)
                SKATE.riding = SKATE.rider_on = true, SKATE.r.heading = MV.face, SKATE.r.speed = 0, SKATE.r.turn = 0, SKATE.r.v[0] = SKATE.r.v[1] = 0, SKATE.r.stall = 0;
                SKATE.have_last = false, SKATE.carry_n = 0;
                skc_start(&SKATE.an);
                if (SKATE.off && SKATE.act[SKT_BOARD] > 0) SKATE.off(SKATE.act[SKT_BOARD]);   // (the parked board = the rider actor's own board bones now)
                SKATE.drawn = false, SKATE.rides++;
                LOG("[skate] ON the board at %.2f %.2f %.2f (Sora rider, heading %.0f deg)", SKATE.pos[0], SKATE.pos[1], SKATE.pos[2], SKATE.r.heading * 180 / PI);
            }
            *press &= ~(uint64_t)MG_X, *held &= ~(uint64_t)MG_X;
        }
    }
    if (g_skt_prev_filter) g_skt_prev_filter();
}
// LoK skt_eat_x: Triangle is the board's while it is in reach or ridden (TotK's own Triangle = talk / pick up stays off)
static uint64_t (*g_skt_prev_block)(void);
static uint64_t skt_block_extra(void) { return (g_skt_prev_block ? g_skt_prev_block() : 0) | (SKATE.on && (SKATE.riding || SKATE.reach) ? MG_X : 0); }

static int skt_cfg_i(const char *k, int def) { const char *e = sora_totk_cfg(k); return e && *e ? atoi(e) : def; }
// (LoK SKT; Tears: SKATE, skydive owns SKT) (sora_totk.c init list, before heartless_init: the command lock's filter stays the outermost)
static void skate_init(void) {
    if (SKATE.init) return;
    SKATE.init = true;
    SKATE.on = skt_cfg_i("TOTK_SORA_SKATE", SKATE_DEFAULT) != 0;
    if (!SKATE.on) { LOG("[skate] off (TOTK_SORA_SKATE=1 = KH2's skateboards at the Great Sky Island shrines, LoK's)"); return; }
    skt_brd_fill();
    // (LoK: SKT starts at board 0's spot, .pos = SKT_HOME_*; s337 lab s1a: without it the first skt_store before the save's
    // load hook wrote 0 0 0 into board 0)
    SKB_CUR = 0, memcpy(SKATE.pos, BRD[0].pos, sizeof SKATE.pos), SKATE.yaw = BRD[0].yaw, SKATE.snapped = false;
    g_skt_log = skt_cfg_i("TOTK_SORA_SKATE_LOG", 0), g_skt_snd = skt_cfg_i("TOTK_SORA_SKATE_SND", 1) != 0;
    g_skt_loadhome = skt_cfg_i("TOTK_SORA_SKATE_LOADHOME", 1) != 0, g_skt_pocket = skt_cfg_i("TOTK_SORA_SKATE_POCKET", 1) != 0;
    g_skt_flip = skt_cfg_i("TOTK_SORA_SKATE_FLIP", 0) != 0;
    int v;
    if ((v = skt_cfg_i("TOTK_SORA_SKATE_JUMP", -1)) >= 0) g_skt_jump = v < 20 ? 20.0f : v > 600 ? 600.0f : (float)v;
    if ((v = skt_cfg_i("TOTK_SORA_SKATE_MAX", -1)) >= 0) g_skn.max = v < 20 ? 2.0f : v > 600 ? 60.0f : (float)v / 10.0f;
    if ((v = skt_cfg_i("TOTK_SORA_SKATE_ACC", -1)) >= 0) g_skn.acc = v < 1 ? 0.01f : (float)v / 100.0f;
    if ((v = skt_cfg_i("TOTK_SORA_SKATE_BRAKE", -1)) >= 0) g_skn.brake = v < 1 ? 0.01f : (float)v / 100.0f;
    if ((v = skt_cfg_i("TOTK_SORA_SKATE_FRIC", -1)) >= 0) g_skn.fric = v > 500 ? 0.05f : (float)v / 10000.0f;
    if ((v = skt_cfg_i("TOTK_SORA_SKATE_TURN", -1)) >= 0) g_skn.turn = v < 5 ? 0.005f : (float)v / 1000.0f;
    if ((v = skt_cfg_i("TOTK_SORA_SKATE_R", -1)) >= 0) g_skt_reach = v < 5 ? 0.5f : (float)v / 10.0f;
    SKATE.here_req = skt_cfg_i("TOTK_SORA_SKATE_HERE", 0) != 0, SKATE.near_req = skt_cfg_i("TOTK_SORA_SKATE_NEAR", 0) != 0;
    const char *e = sora_totk_cfg("TOTK_SORA_FORMS_DIR");   // (as Mickey / the forms)
    snprintf(SKATE.forms, sizeof SKATE.forms, "%s", e && *e ? e : FM_FORMS_DEF);   // (the launcher sets the key for players; FM_FORMS_DEF = the dev bake)
    {   // (s337, Tears only: LoK's installer always bakes them) an install whose bake has no "skate" step yet (an older work folder):
        // one line, then off exactly as key 0 (no hooks, no board, no retries every 10 s)
        static const char *const F[4] = {"board_model", "board_pose", "sora_model", "sora_pose"};
        for (int i = 0; i < 4; i++) {
            char fp[700];
            snprintf(fp, sizeof fp, "%s/skate_%s.bin", SKATE.forms, F[i]);
            DWORD at = GetFileAttributesA(fp);
            if (at == INVALID_FILE_ATTRIBUTES || (at & FILE_ATTRIBUTE_DIRECTORY)) {
                SKATE.on = false;
                LOG("[skate] off: %s is not there (this install's KH2 bake has no skateboard yet: Install again to bake it)", fp);
                return;
            }
        }
    }
    HMODULE exe = GetModuleHandleA(NULL);
    SKATE.load = (int (*)(const char *, const char *))(void *)GetProcAddress(exe, "sora_draw_actor_load");
    SKATE.pose = (void (*)(int, int, float, const float *, float, float))(void *)GetProcAddress(exe, "sora_draw_actor_pose");
    SKATE.off = (void (*)(int))(void *)GetProcAddress(exe, "sora_draw_actor_off");
    SKATE.shadow = (void (*)(int, float, float))(void *)GetProcAddress(exe, "sora_draw_actor_shadow");
    SKATE.cap = (int (*)(void))(void *)GetProcAddress(exe, "sora_draw_actor_capacity");
    SKATE.body = (int (*)(void))(void *)GetProcAddress(exe, "sora_draw_body");
    g_skt_prev_filter = g_pad_filter, g_pad_filter = skt_pad_filter;
    g_skt_prev_block = g_combo_block_extra, g_combo_block_extra = skt_block_extra;
    g_mv_skate_ride = skt_ride_hook, g_mv_skate_jump = skt_jump_hook, g_mv_skate_move = skt_move_hook, g_mv_skating = skt_skating;
    g_sm_skating = skt_skating;   // (LoK: the summon refused / ended / greyed on the board)
    tl_extra_add("skate", skt_sc_out, skt_sc_in);
    LOG("[skate] on: %d boards (Ukouh, Gutanbac, In-isa, Nachoyah: LoK's spot rule on the Great Sky Island doors), first at %.1f %.1f %.1f; "
        "forms %s; draw functions %s, exe actor table %d (needs %d); servo %s; max %.1f acc %.2f brake %.2f fric %.4f turn %.3f reach %.1f ollie %.0f cm%s%s",
        SKB_N, BRD[0].pos[0], BRD[0].pos[1], BRD[0].pos[2], SKATE.forms, SKATE.load && SKATE.pose && SKATE.off && SKATE.body ? "found" : "MISSING (the board stays off)",
        SKATE.cap ? SKATE.cap() : 0, SKC_NEED_ACTORS, g_move_on ? "on" : "OFF (TOTK_SORA_MOVE=0: no riding)", g_skn.max, g_skn.acc, g_skn.brake, g_skn.fric, g_skn.turn,
        g_skt_reach, g_skt_jump, SKATE.here_req ? ", TEST AID HERE" : "", g_skt_loadhome ? "" : ", LOADHOME 0");
}

// per update, before move_tick (LoK skt_tick: auto get-off, the board's place, the parked board's draw, the reach).
// grounded = Link on the ground in free play (the verb's ground phase, swing_ok, Cct ground mode)
static void skate_tick(const float p[3], unsigned wf, bool grounded, bool dead) {
    if (!SKATE.on) return;
    SKATE.upd++;
    bool jumped = SKATE.tick_ok && hypotf(p[0] - SKATE.last_p[0], p[2] - SKATE.last_p[2]) + fabsf(p[1] - SKATE.last_p[1]) > 40.0f;   // (a warp / goto)
    bool block = dead || (wf & 2);
    if (SKATE.riding) {
        const char *why = block ? "dead / loading" : jumped ? "a warp" : (wf & 1) ? "an event" : MK.body ? "Mickey" : fm_in_form() ? "a Drive Form" : NULL;
        if (why) skt_dismount(why, false, false);
    }
    memcpy(SKATE.last_p, p, sizeof SKATE.last_p), SKATE.tick_ok = true;
    if (SKATE.near_req) {   // (TEST AID, LoK "skatenear")
        SKATE.near_req = false, skt_store();
        for (int k = 0; k < SKB_N; k++)
            LOG("[skate] board %d %-9s %.1f %.1f %.1f yaw %.3f  %.0f m from you%s", k, SKB_NAME_OF(k), BRD[k].pos[0], BRD[k].pos[1], BRD[k].pos[2], BRD[k].yaw,
                hypotf(p[0] - BRD[k].pos[0], p[2] - BRD[k].pos[2]), k == SKB_CUR ? "  <- drawn / rideable" : "");
    }
    bool can = !block;
    bool free = grounded && g_move_on && MV.drove && MV.act == MV_IDLE && MV.takeoff <= 0 && !MV.air_frames && !A.special && !roll_owns() && !guard_owns() &&
                !(wf & 1) && !MK.body && !fm_in_form();
    if (SKATE.here_req && free && !SKATE.riding) {   // (TEST AID, LoK "skatehere": the board at Link's feet, facing as he does)
        SKATE.here_req = false, SKP.on = false;
        int nb = skt_nearest(p, NULL);
        if (nb != SKB_CUR) skt_use(nb);
        memcpy(SKATE.pos, p, sizeof SKATE.pos), SKATE.yaw = MV.face, SKATE.snapped = false;
        LOG("[skate] TEST AID HERE: the %s board put at %.2f %.2f %.2f (yaw %.0f deg)", SKB_NAME_OF(SKB_CUR), p[0], p[1], p[2], MV.face * 180 / PI);
    }
    bool dry = skt_dry();
    if (SKATE.riding) {
        float fp[3];
        if (sora_totk_link_pos(fp)) memcpy(SKATE.pos, fp, sizeof SKATE.pos);
        SKATE.snapped = true;   // (the board under his feet; where it stays when he gets off)
        if (grounded && MV.act == MV_IDLE && !MV.air_frames && dry) memcpy(SKATE.safe, SKATE.pos, sizeof SKATE.safe), SKATE.safe_ok = true;
    }
    if (SKP.on && !SKATE.riding) {   // (LoK s110 pocket) back at his feet after 0.5 s standing on dry ground (no event / load / death)
        bool ground = can && grounded && MV.act == MV_IDLE && !MV.air_frames && dry && !(wf & 1);
        ULONGLONG now = GetTickCount64();
        if (!ground) SKP.since = 0;
        else if (!SKP.since) SKP.since = now;
        else if (now - SKP.since >= 500) {
            float f[2] = {sinf(MV.face), cosf(MV.face)};
            SKATE.pos[0] = p[0] + f[0] * 1.2f, SKATE.pos[1] = p[1], SKATE.pos[2] = p[2] + f[1] * 1.2f, SKATE.yaw = MV.face + PI / 2, SKATE.snapped = false;
            SKP.on = false, SKATE.cd_until = now + 300;
            LOG("[skate] the board is back from the pocket at %.2f %.2f %.2f (in front of you)", SKATE.pos[0], SKATE.pos[1], SKATE.pos[2]);
        }
    }
    if (!SKATE.riding && !SKP.on) {   // (LoK s118) the nearest board (by SKB_HYST) is the drawn / rideable one
        float nd, od = hypotf(p[0] - SKATE.pos[0], p[2] - SKATE.pos[2]);
        int nb = skt_nearest(p, &nd);
        if (nb != SKB_CUR) {
            int from = SKB_CUR;
            if (SKATE.drawn && SKATE.act[SKT_BOARD] > 0) SKATE.off(SKATE.act[SKT_BOARD]);
            SKATE.drawn = false, skt_use(nb);
            LOG("[skate] nearest board now %s (%.0f m away, %.1f %.1f %.1f); was %s (%.0f m away)", SKB_NAME_OF(nb), nd, SKATE.pos[0], SKATE.pos[1], SKATE.pos[2], SKB_NAME_OF(from), od);
        }
    }
    float dx = p[0] - SKATE.pos[0], dz = p[2] - SKATE.pos[2], d = hypotf(dx, dz);
    // (s337 review337c A3, Tears only: three world layers) the Sky Island boards are not drawn / rayed / preloaded from the surface or
    // the Depths below them: within 300 m in height too (LoK's BotW has one layer: flat distance only)
    bool same_layer = fabsf(p[1] - SKATE.pos[1]) < 300.0f;
    // within 300 m: load / draw the parked board; within 150 m: stand it on the floor (a ray down from just above; LoK every 20 /
    // 120 presents = Tears every 10 / 60 updates at TotK's 30)
    int bo = SKATE.act[SKT_BOARD];
    if (d > 300.0f || !same_layer || !can || SKATE.riding || SKP.on || !skt_actor(SKT_BOARD)) {
        if (SKATE.drawn && bo > 0) SKATE.off(bo);
        SKATE.drawn = false;
    } else {
        bo = SKATE.act[SKT_BOARD];
        if (d < 150.0f && MX.ray && ++SKATE.snap_n >= (SKATE.snapped ? 60u : 10u)) {
            SKATE.snap_n = 0;
            // (s337 review337c A4, Tears: Nachoyah's door is in a cave: LoK's first ray from 30 m above found the cave's ROOF 21 m up)
            // an unsnapped board tries 3 m above first (the home y = its door's floor), then LoK's 30 m
            float a[3] = {SKATE.pos[0], SKATE.pos[1] + 3.0f, SKATE.pos[2]};
            float b[3] = {SKATE.pos[0], SKATE.pos[1] - (SKATE.snapped ? 8.0f : 60.0f), SKATE.pos[2]}, h[3] = {0}, n[3] = {0};
            bool hit = MX.ray(a, b, h, n) == 1 && fabsf(h[1] - SKATE.pos[1]) < 40.0f && n[1] > 0.5f;
            if (!hit && !SKATE.snapped) {
                a[1] = SKATE.pos[1] + 30.0f;
                hit = MX.ray(a, b, h, n) == 1 && fabsf(h[1] - SKATE.pos[1]) < 40.0f && n[1] > 0.5f;
            }
            if (hit) {
                if (g_skt_log && fabsf(h[1] - SKATE.pos[1]) > 0.05f) LOG("[skate] floor ray: board y %.2f -> %.2f", SKATE.pos[1], h[1]);
                SKATE.pos[1] = h[1], SKATE.snapped = true;
            }
        }
        SKATE.pose(bo, 0, 0.0f, SKATE.pos, SKATE.yaw, KH_SCALE);
        SKATE.drawn = true;
    }
    // near the board: load the rider (a 15 MB pose file: before the Triangle press, not at it)
    if (can && !SKATE.riding && d < 60.0f && same_layer) skt_actor(SKT_SORA);
    SKATE.reach = can && !SKATE.riding && !SKP.on && SKATE.act[SKT_BOARD] > 0 && SKATE.act[SKT_SORA] > 0 && free && GetTickCount64() >= SKATE.cd_until &&
                d <= g_skt_reach && fabsf(p[1] - SKATE.pos[1]) < 1.8f;
    if (SKATE.reach && !SKATE.was_near) sora_sfx_event("cursor", 0.8f), LOG("[skate] the board is in reach (%.1f m): Triangle = ride", d);
    SKATE.was_near = SKATE.reach;
}
// after move_tick: the servo handed the body back to TotK this update (LoK: st != LINK_GROUND / LINK_AIR, or SP_DAMAGE = "hit")
static void skate_post(const float p[3], bool grounded) {
    if (!SKATE.riding || MV.drive || MV.drove) return;   // (driven, or one hitch update that keeps the body: still riding)
    const char *w = MV.off_why ? MV.off_why : "-";
    bool hurt = !strcmp(w, "hurt reaction") || !strcmp(w, "Link hurt");
    bool gone = !strcmp(w, "event") || !strcmp(w, "loading") || !strcmp(w, "Sora not drawn") || !strcmp(w, "no free play") || !strcmp(w, "no time");
    if (g_skt_log) LOG("[skate] the servo let go (%s) at %.2f %.2f %.2f", w, p[0], p[1], p[2]);
    if (hurt) skt_dismount("hit", false, grounded && skt_dry());
    else skt_dismount(gone ? "dead / loading" : "Link's own state", false, false);
}
// no world (a load, the title): off the board, the board's draw off (LoK: block = dead / loading)
static void skate_rest(void) {
    if (!SKATE.on) return;
    skt_dismount("dead / loading", false, false);
    skt_quiet();
    if (SKATE.drawn && SKATE.off && SKATE.act[SKT_BOARD] > 0) SKATE.off(SKATE.act[SKT_BOARD]);
    SKATE.drawn = false, SKATE.reach = SKATE.was_near = false, SKATE.tick_ok = false;
}

// riding: the KH2 skate motion for what the board does, the rider actor (rider + board) at Link's feet in place of the body.
// true = drawn (the caller skips the body's own draw this update; LoK "if (SKATE.rider_on) skt_rider_draw" before the summon call)
static bool skate_draw(float kh, const float p[3]) {
    if (!SKATE.on || !SKATE.rider_on) return false;
    int ra = SKATE.act[SKT_SORA];
    if (ra <= 0 || !SKATE.pose) return false;
    bool air = MV.act != MV_IDLE || MV.takeoff > 0;   // (LoK ACT_AIR(S.act) || S.takeoff > 0: the pop starts at the press)
    int snd = skc_pick(&SKATE.an, air, SKATE.r.speed, SKATE.r.turn, kh, g_skt_flip != 0);
    if (snd >= SKS_TRICK0) SKATE.tricks++;
    if (snd >= 0) skt_play(snd, 0.9f);
    skt_roll_loop(!air && SKATE.r.speed > 2.0f);
    if (SKATE.body && SKATE.off) SKATE.off(SKATE.body());   // (the normal body: not drawn while the rider is; as sm_call_draw)
    if (g_fm_body > 0 && SKATE.off && (!SKATE.body || g_fm_body != SKATE.body())) SKATE.off(g_fm_body);
    if (SKATE.shadow) SKATE.shadow(ra, MV.ground_z / 100.0f, 0.55f);
    SKATE.pose(ra, SKATE.an.rs, SKATE.an.rc, p, MV.face, KH_SCALE);
    return true;
}
static void skate_unload(void) {
    skt_roll_loop(false);
    if (SKATE.off) for (int w = 0; w < SKT_NW; w++) if (SKATE.act[w] > 0) SKATE.off(SKATE.act[w]);
    if (SKATE.on) LOG("[skate] unload: rides %u, get-offs %u, ollies %u, tricks %u, pockets %u", SKATE.rides, SKATE.offs, SKATE.ollies, SKATE.tricks, SKATE.pockets);
}
