// (s321 share4) PINNED pre-share copy of tools/sora/driver/sora_totk_kbthrow.h at sora-totk c43f0a9, the oracle of tools/sora/driver/
// limit_test.c (Tears' behaviour unchanged by sharing LoK's cores). Never edit; never include outside that test.
// Sora in TotK (Tears of the Keyblade), s320 kbthrow: Legend of Kairi's aimed Keyblade throw, ported EXACTLY from Sora in BotW
// (D:/SoraBotW/src/sw-a41 runtime/sora_kbthrow.h, the flight of runtime/sora_limit.h lm_frame / lm_hit, sora.c kt_slot_pose /
// kt_draw_pose / mot_var). User s260 / s261 (LoK): "with the Keyblade the same hold [Triangle + R1] = an aimed Keyblade throw like
// Strike Raid ... in base form using Limit Form's Strike Raid motion + flight". NOT vanilla KH2: the mod's own move (LoK default 1,
// verified by the user in s261). Included once by sora_totk.c after sora_totk_items.h. Game thread only.
//
// The move (LoK, unchanged): Triangle + R1 HELD on the ground, Sora free (no swing / cast / item / guard / roll / hurt) = Limit's
// motion 231, held on its last frame while R1 is held; Sora faces the target the lock block holds (g_tl: the lock-on or the auto
// target, alive and > 1 cm away), else the camera's forward. R1 let go = 10 MP paid, motion 232: the Keyblade flies at its frame
// trigger 9 (default frame 8), then 234 (the catch). Cross while aiming = put away, nothing paid. Refused (sfx "error") in MP
// Charge / at 0 MP. One throw per R1 press.
// Buttons through Tears' KH2 layout (sora_totk_layout.h; magic's MG_* names = LoK's BTN_*): Triangle = MG_X (Switch A with the
// layout on), Cross = MG_B (X), Circle = MG_A (Y), Square = MG_Y (B); R1 = Switch R (bit 7, the same with or without the layout).
// While it runs, Sora's own presses of Circle / Cross / Square / Triangle are eaten (LoK kt_tick_press), so no swing, jump, guard,
// roll or menu command starts under it.
// TotK's side (runtime/sora_input.h RULE: blocked for as long as Sora could use it, never as a reaction to a press): R is TotK's
// weapon throw; with TOTK_SORA_KBTHROW=1, R is Sora's (blocked from Link) whenever Sora's combo has Y (LoK sora.c:2480: "with
// the Keyblade out R1 is Sora's throw, never Link's"); Triangle (TotK's A: talk / pick up) is blocked while R is held or a throw
// runs (LoK sora.c:9395: Triangle with R1 held = the throw combo, no pick-up window).
// The poses: base Sora's bake has no Limit slots, so motions 231 - 234 come from Limit's motion bake (forms/limit_motion.bin:
// 924 K420 start, 928 K421 "Raid", 936 K423 the catch) and their poses from a Limit draw actor (forms/limit_model.bin +
// limit_pose.bin, the same 240 bones), drawn on Sora's body by sora_totk.c kt_draw_pose / kt_slot_pose (LoK sora.c's two).
// The flight (LoK sora_limit.h LmShot, kind RAID, base): from cast_tip, speed 30 KH cm a KH frame, homing 0.087266 rad a frame
// toward the target + 90 cm (the way back: no limit), hit radius 160 cm, dy -50..220 cm, each enemy once a leg; back at its
// target or after TOTK_SORA_KBTHROW_OUT (24) KH frames; caught within 60 cm of his chest (feet + 100 cm) or 60 frames after
// life 90; spins 0.6 rad a frame (GUESSES of LoK, kept). Damage: atkp 1866's Power (200, read from the installer's
// params/atkp.json by Id: no file = no throw, logged) x TOTK_SORA_KBTHROW_DMG (50) %, then KH2's formula (sora_totk_hits.h
// sl_hit) through the game's damage path (totk_flinch_damage, kind 0: GUESS for LoK's EnemyReaction 8). fx limit_raid_trail /
// hit_finish / limit_catch, sfx limit_raid_trail + the atkp row's hit sound. Drawn: the body's own Keyblade detached at the
// blade's place (the exe's sora_draw_actor_weapon_at, s320 kbthrow; an older exe: it stays in his hand, logged once).
// 3D aim (LoK s262 kbthrowaim 1): the blade leaves along the CAMERA's forward, up / down too; an auto target is kept only
// inside TOTK_SORA_KBTHROW_CONE (30) degrees of it; a lock target always.
// NOT here (LoK has them, Tears not yet): Drive Forms / Roxas / Mickey / a BotW weapon in hand (no such state in Tears yet:
// whoever adds forms must refuse the throw in one), the duel (du_throw), the Limit fx toggle, live keys (env at start).
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_), LoK's live keys as env:
//   TOTK_SORA_KBTHROW=1 (default 0 until proven in Tears; LoK kbthrow)   _MP=<MP> (10)   _DMG=<% of Power> (50)
//   _OUT=<KH frames out> (24)   _LOG=0 (1)   _AIM=0 (1: the camera's line, up / down too)   _CONE=<deg> (30)
//   TOTK_SORA_FORMS_DIR (the installer's sora-data\forms; dev default D:/SoraBotW/data/forms)
//   TOTK_SORA_PARAMS_DIR (the installer's sora-data\params; dev default D:/SoraBotW/data/params)
//   TOTK_SORA_KBTHROW_TEST=<n> (TEST AID, never for players): n throws by the test pad (R + Triangle held 0.5 s, R let go) when a
//   live enemy is within 12 m and Sora is free (R first, then R + Triangle); pass --env TOTK_INPUT=none.
// The gyro aim (LoK sora_kbgyro.h) is sora_totk_kbgyro.h, called from here.
// The pure part (above KT_HOST's #ifndef) is host-tested: tools/sora/driver/kbthrow_test.c.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ------------------------------------------------------------------ pure (host-tested)
enum { KT_OFF, KT_AIM, KT_THROW, KT_CATCH };
#define KT_HOLD_EPS 0.01f  // the aim holds 231 this far before its end (no frame trigger of its last frame fires again)
#define KT_SHOT_HITS 16

// LoK sora.c mot_frame_trigger: the first frame of frame trigger <id> in an mset's 8-byte rows (u16 frame, u8 id), else dflt
static float kt_frame_trigger(const uint8_t *ft, int nft, int id, float dflt) {
    for (int i = 0; ft && i < nft; i++) {
        uint16_t fr;
        memcpy(&fr, ft + i * 8, 2);
        if (ft[i * 8 + 2] == id) return fr;
    }
    return dflt;
}

// LoK kt_tick_press (s262): an auto target is kept only inside cone degrees of the aim (dir unit, y up); v = the target from
// Sora's chest (x, up, z), cm. cone 0 = any.
static bool kt_cone_keep(const float dir[3], const float v[3], int cone) {
    if (cone <= 0) return true;
    float vl = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    return !(vl > 1 && (v[0] * dir[0] + v[1] * dir[1] + v[2] * dir[2]) / vl < cosf((float)cone * 0.0174533f));
}

// LoK lm_frame (vector_homing re:0x3B7200): turn dir (unit) toward aim by at most lim rad (slerp); aim need not be unit
static void kt_home(float dir[3], const float aim_in[3], float lim) {
    float aim[3] = {aim_in[0], aim_in[1], aim_in[2]};
    float d = sqrtf(aim[0] * aim[0] + aim[1] * aim[1] + aim[2] * aim[2]);
    if (!(d > 1e-4f)) return;
    for (int c = 0; c < 3; c++) aim[c] /= d;
    float dot = dir[0] * aim[0] + dir[1] * aim[1] + dir[2] * aim[2];
    float ang = acosf(dot > 1 ? 1 : dot < -1 ? -1 : dot);
    if (ang <= lim) memcpy(dir, aim, 3 * sizeof(float));
    else if (ang > 1e-5f) {
        float u = lim / ang, sa = sinf(ang), a = sinf((1 - u) * ang) / sa, b = sinf(u * ang) / sa, l = 0;
        for (int c = 0; c < 3; c++) dir[c] = a * dir[c] + b * aim[c], l += dir[c] * dir[c];
        l = sqrtf(l);
        for (int c = 0; c < 3; c++) dir[c] /= l;
    }
}

// one flying Keyblade (LoK LmShot, kind RAID, base): KH cm / KH frames, world metres for positions
typedef struct {
    bool on, back;
    int atkp, power, pct, out, nhit, fx;
    float t, life, speed, turn, r, spin, pos[3], dir[3];
    uint64_t target, hit[KT_SHOT_HITS];
    uint32_t target_id;
} KtShot;

// LoK lm_frame, the part before the hits: t, the aim (back = his chest; else the target + 90 cm), the homing, the move.
// tpos = the target's feet (NULL: none / gone). Returns true when the blade is caught (o->on false).
static bool kt_fly(KtShot *o, float kh, const float feet[3], const float *tpos, float to_u) {
    o->t += kh;
    float aim[3];
    bool have = false;
    if (o->back) {  // (back to his chest; caught within 60 cm: GUESS)
        aim[0] = feet[0] - o->pos[0], aim[1] = feet[1] + 100 * to_u - o->pos[1], aim[2] = feet[2] - o->pos[2], have = true;
        float d = sqrtf(aim[0] * aim[0] + aim[1] * aim[1] + aim[2] * aim[2]);
        if (d < 60 * to_u || o->t > o->life + 60) { o->on = false; return true; }
    } else if (tpos)
        aim[0] = tpos[0] - o->pos[0], aim[1] = tpos[1] + 90 * to_u - o->pos[1], aim[2] = tpos[2] - o->pos[2], have = true;
    if (have) kt_home(o->dir, aim, o->back ? 9 : o->turn * kh);  // (the way back: no limit, GUESS)
    for (int c = 0; c < 3; c++) o->pos[c] += o->dir[c] * o->speed * kh * to_u;
    return false;
}

// LoK lm_frame's hit test: enemy feet e, the blade at p (horizontal radius r cm, dy -50..220 cm above the feet)
static bool kt_touch(const KtShot *o, const float e[3], float to_u) {
    float dx = e[0] - o->pos[0], dz = e[2] - o->pos[2], dy = o->pos[1] - e[1], r = o->r * to_u;
    return !(dx * dx + dz * dz > r * r || dy < -50 * to_u || dy > 220 * to_u);
}
// each enemy once a leg (nhit is cleared when the blade turns back): true = not hit before (now recorded)
static bool kt_first_hit(KtShot *o, uint64_t actor) {
    int k = 0;
    while (k < o->nhit && o->hit[k] != actor) k++;
    if (k < o->nhit) return false;
    if (o->nhit < KT_SHOT_HITS) o->hit[o->nhit++] = actor;
    return true;
}
// LoK lm_frame after the hits: no target reached = back after `out` frames (GUESS 24); the spin (GUESS, yaw only)
static void kt_after(KtShot *o, float kh) {
    if (!o->back && o->t >= (o->out > 0 ? o->out : 24)) o->back = true, o->nhit = 0;
    o->spin += 0.6f * kh;
}

// LoK lm_hit: power x pct, rounded
static int kt_power(int power, int pct) {
    int pw = (power * pct + 50) / 100;
    return pw < 1 ? 1 : pw;
}

// the installer's params/atkp.json ({"cols": [...], "rows": [[...], ...]}, tools/sora/kh2bake/params_bake.py): the first row
// whose Id is <id> -> its <col> value; -1 = no such row / column / bad text. (KH2's numbers are never compiled in.)
static int kt_col_index(const char *json, const char *name) {
    const char *c = strstr(json, "\"cols\"");
    if (!c || !(c = strchr(c, '['))) return -1;
    const char *end = strchr(c, ']');
    char key[40];
    snprintf(key, sizeof key, "\"%s\"", name);
    int idx = 0;
    for (const char *p = c + 1; p && p < end; idx++) {
        while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++;
        if (!strncmp(p, key, strlen(key))) return idx;
        p = strchr(p, ',');
        if (p) p++;
    }
    return -1;
}
static int kt_atkp_value(const char *json, int id, const char *col) {
    int ci = kt_col_index(json, "Id"), cv = kt_col_index(json, col);
    const char *p = json ? strstr(json, "\"rows\"") : NULL;
    if (ci < 0 || cv < 0 || !p || !(p = strchr(p, '['))) return -1;
    for (p++;;) {
        while (*p && *p != '[' && *p != ']') p++;
        if (*p != '[') return -1;
        p++;
        long v[64];
        int n = 0;
        while (*p && *p != ']' && n < 64) {
            char *e;
            v[n++] = strtol(p, &e, 10);
            if (e == p) return -1;
            p = e;
            while (*p == ' ' || *p == ',' || *p == '\n' || *p == '\r' || *p == '\t') p++;
        }
        if (*p != ']') return -1;
        p++;
        if (ci < n && cv < n && v[ci] == id) return (int)v[cv];
    }
}

#ifndef KT_HOST
// ------------------------------------------------------------------ game glue
#define SP_KBTHROW 5   // A.special: the throw plays (combo SP_NONE 0 / SP_ATTACK 1, magic SP_MAGIC 2, items SP_ITEM 3, form SP_DRIVE 4)
#define KT_R (1ull << 7)   // Switch R = LoK's R1 (BTN_THROW)
#define KT_LIMIT_SLOTS 128

__declspec(dllimport) int sora_draw_actor_load(const char *model_path, const char *pose_path);
int sora_sfx_hit(int atkp_row, float gain, const float pos[3]);   // (sora_totk_sfx.c = BotW's sora_sfx.c)

static int g_kt_on = 1, g_kt_mp = 10, g_kt_pct = 50, g_kt_out = 24, g_kt_log = 1, g_kt_aim3d = 1, g_kt_cone = 30;
static int g_kt_test = 0;   // TEST AID: throws left
static struct {
    int ph;
    bool rel, spawned, armed, locked;
    uint64_t target;
    uint32_t target_id;
    float dir[3];   // the aim, world axes (y up), unit
    float face;     // Sora's facing through the throw
    bool live;      // the free-play block runs this update (kbthrow_pre .. kbthrow_post)
    int verb;
} KT = {.armed = true};
static KtShot g_kt_shot;
static Mot g_kt_mots[KT_LIMIT_SLOTS];
static int g_kt_nmots;
static int g_kt_power = -1;   // atkp 1866's Power from params/atkp.json (-1: not read = no throw)
static struct {
    void (*weapon_at)(int, const float *, float, float);
    int (*body)(void);
    void (*test_press)(uint64_t, int);
    int (*fx_alive)(int);
    void (*fx_move)(int, const float *, float);
    void (*fx_kill)(int);
    int blade_body;   // the actor whose Keyblade flies (-1: none detached)
} KTX = {.blade_body = -1};
static unsigned g_kt_throws, g_kt_hits, g_kt_refused;
static uint64_t (*g_kt_prev_block)(void);
static void (*g_kt_prev_filter)(void);
static void kg_init(void);
static void kg_tick(bool aim);

// LoK mot_var for 231 - 234 while kbthrow is on: Limit's table, a slot only when the Limit draw actor has its poses
static const Mot *kt_mot(int id) {
    static const int var[] = {3, 2, 0, 1};
    if (g_kt_pose_actor <= 0) return NULL;
    for (int i = 0; i < 4; i++) {
        const Mot *m = mot_find(g_kt_mots, g_kt_nmots, id * 4 + var[i]);
        if (m && sora_draw_actor_slot_frames(g_kt_pose_actor, m->slot) > 0) return m;
    }
    return NULL;
}
// LoK play(id): a cut to the motion's start, the throw owns Sora (S.special = SP_LIMIT there)
static void kt_play(int id) {
    const Mot *m = kt_mot(id);
    if (!m) return;
    S.motion = id, S.clock = 0, S.mot = m, S.hold = false, g_gblend = -1;
    A.special = SP_KBTHROW, A.air = false, A.after = false, A.win_said = 0;
    sfx_motion(-1, 0);   // (frame-0 triggers, as a swing's)
}

// an enemy Sora killed in an earlier hit of this update or just before (sora_totk_hits.h kill_watch): the world API still
// reads its old life until the game takes the queued damage (flinch2: a frame later), so it counts as dead here
static bool kt_dead(const SoraTotkEnemy *e) {
    for (int i = 0; i < 8; i++)
        if (g_dead[i].actor == e->actor && g_dead[i].id == e->id) return true;
    return false;
}

static void kt_blade_hand(void) {   // LoK lm_blade_hand: the Keyblade back in Sora's hand (weapon_at pos NULL)
    if (KTX.weapon_at && KTX.blade_body >= 0) KTX.weapon_at(KTX.blade_body, NULL, 0, 0);
    KTX.blade_body = -1;
}
static void kt_shot_kill(void) {
    if (g_kt_shot.on && g_kt_shot.fx >= 0 && KTX.fx_kill) KTX.fx_kill(g_kt_shot.fx);
    g_kt_shot.on = false;
    kt_blade_hand();
}

static void kt_end(const char *why) {
    if (!KT.ph) return;
    LOG("[kbthrow] ended (%s) in phase %s, motion %d clock %.1f", why, KT.ph == KT_AIM ? "aim" : KT.ph == KT_THROW ? "throw" : "catch",
        S.motion, S.clock);
    KT.ph = KT_OFF;
}

static char *kt_read_file(const char *path, long max) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *b = n > 0 && n < max ? malloc((size_t)n + 1) : NULL;
    if (b && fread(b, 1, (size_t)n, f) != (size_t)n) free(b), b = NULL;
    fclose(f);
    if (b) b[n] = 0;
    return b;
}

static void kbthrow_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_KBTHROW")) && *e) g_kt_on = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_KBTHROW_MP")) && *e) g_kt_mp = atoi(e) < 0 ? 0 : atoi(e) > 100 ? 100 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_KBTHROW_DMG")) && *e) g_kt_pct = atoi(e) < 1 ? 1 : atoi(e) > 400 ? 400 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_KBTHROW_OUT")) && *e) g_kt_out = atoi(e) < 4 ? 4 : atoi(e) > 200 ? 200 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_KBTHROW_LOG")) && *e) g_kt_log = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_KBTHROW_AIM")) && *e) g_kt_aim3d = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_KBTHROW_CONE")) && *e) g_kt_cone = atoi(e) < 0 ? 0 : atoi(e) > 180 ? 180 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_KBTHROW_TEST")) && *e) g_kt_test = atoi(e) > 0 ? atoi(e) : 0;
    kg_init();
    if (!g_kt_on) { LOG("[kbthrow] off (TOTK_SORA_KBTHROW=1 = LoK's aimed Keyblade throw: Triangle + R held)"); return; }
    if (!g_combo_on) { LOG("[kbthrow] off: the combo is off"); g_kt_on = 0; return; }
    HMODULE exe = GetModuleHandleA(NULL);
    KTX.weapon_at = (void (*)(int, const float *, float, float))(void *)GetProcAddress(exe, "sora_draw_actor_weapon_at");
    KTX.body = (int (*)(void))(void *)GetProcAddress(exe, "sora_draw_body");
    KTX.fx_alive = (int (*)(int))(void *)GetProcAddress(exe, "sora_fx_alive");
    KTX.fx_move = (void (*)(int, const float *, float))(void *)GetProcAddress(exe, "sora_fx_move");
    KTX.fx_kill = (void (*)(int))(void *)GetProcAddress(exe, "sora_fx_kill");
    if (g_kt_test) KTX.test_press = (void (*)(uint64_t, int))(void *)GetProcAddress(exe, "sora_totk_test_press");
    if (KTX.weapon_at && KTX.body) KTX.weapon_at(KTX.body(), NULL, 0, 0);   // (LoK s263 review 6: a hot reload while it flew)
    // Limit's motions + poses (LoK FM.actor[FORM_LIMIT]; the installer's forms folder)
    const char *dir = sora_totk_cfg("TOTK_SORA_FORMS_DIR");
    if (!dir || !*dir) dir = "D:/SoraBotW/data/forms";
    char mp[600], pp[600], tp[600];
    snprintf(mp, sizeof mp, "%s/limit_model.bin", dir), snprintf(pp, sizeof pp, "%s/limit_pose.bin", dir);
    snprintf(tp, sizeof tp, "%s/limit_motion.bin", dir);
    g_kt_nmots = mot_file_load(tp, g_kt_mots, KT_LIMIT_SLOTS);
    g_kt_pose_actor = g_kt_nmots > 0 ? sora_draw_actor_load(mp, pp) : -1;
    // atkp 1866 (LoK kt_spawn: Strike Raid's row) from the installer's params
    const char *pd = sora_totk_cfg("TOTK_SORA_PARAMS_DIR");
    if (!pd || !*pd) pd = "D:/SoraBotW/data/params";
    char ap[600];
    snprintf(ap, sizeof ap, "%s/atkp.json", pd);
    char *js = kt_read_file(ap, 16L << 20);
    g_kt_power = js ? kt_atkp_value(js, 1866, "Power") : -1;
    free(js);
    const Mot *a = kt_mot(231), *b = kt_mot(232), *c = kt_mot(234);
    LOG("[kbthrow] ON: Triangle + R held = the aimed Keyblade throw (LoK); Limit actor %d (%s), motions 231 slot %d (%d frames), "
        "232 slot %d (%d frames, release frame %.0f), 234 slot %d; atkp 1866 Power %d (%s)%s; MP %d, damage %d%%, out %d, aim %s, cone %d; "
        "thrown Keyblade draw %s%s",
        g_kt_pose_actor, dir, a ? a->slot : -1, a ? a->frames : 0, b ? b->slot : -1, b ? b->frames : 0,
        b ? kt_frame_trigger(b->ft, b->nft, 9, 8) : -1, c ? c->slot : -1, g_kt_power, ap,
        g_kt_power < 0 ? " NOT READ: no throw (the installer's params/atkp.json)" : "", g_kt_mp, g_kt_pct, g_kt_out,
        g_kt_aim3d ? "3D (the camera's line)" : "level", g_kt_cone, KTX.weapon_at ? "found" : "NOT in this exe (it stays in his hand)",
        g_kt_test ? "; TEST AID throws on" : "");
}

// the buttons Sora holds from Link (sora_input.h RULE: before the press, for as long as he could use them)
static uint64_t kt_block_extra(void) {
    uint64_t m = g_kt_prev_block ? g_kt_prev_block() : 0;
    if (!g_kt_on || !KT.live) return m;
    bool could = KT.ph || swing_ok(KT.verb);   // (Y's rule, sora_totk_combo.h combo_tick "mine")
    if (could) m |= KT_R;                      // (LoK sora.c:2480: R1 is Sora's throw with the Keyblade out)
    if (KT.ph || (could && g_pad_ok && (g_pad.held & KT_R))) m |= MG_X;   // (LoK sora.c:9395: no pick-up / talk with R1 held)
    return m;
}

// the camera's forward (TotK's look-at pose, sora_host_win.c sora_totk_camera): unit, y up; false = not seen
static bool kt_cam_fwd(float f[3]) {
    double eye[3], tg[3];
    if (!sora_totk_camera(eye, tg, NULL)) return false;
    float d[3] = {(float)(tg[0] - eye[0]), (float)(tg[1] - eye[1]), (float)(tg[2] - eye[2])};
    float l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (!(l > 1e-4f)) return false;
    for (int c = 0; c < 3; c++) f[c] = d[c] / l;
    return true;
}

// LoK kt_tick_press (in the pad latch, pad_tick's filter: before the swing's / the menu's press checks): the start, the aim,
// the presses while it runs
static void kt_pad_filter(void) {
    if (g_kt_on && KT.live) {
        uint64_t held = g_pad_ok ? g_pad.held : 0, *press = &g_pad.pressed;
        if (!(held & KT_R)) KT.armed = true;   // (one throw per R1 press)
        if (!KT.ph && KT.armed && (held & KT_R) && (held & MG_X) && !fm_in_form()) {   // (LoK: never in a Drive Form, no line)
            bool ground = S.ph == PH_GROUND && !A.special && !S.hold && swing_ok(KT.verb) && !hurt_owns() && !guard_owns() && !roll_owns() &&
                          !GH.hand;   // (s321 gear2, LoK kbthrow_tick: no Keyblade throw with Link's weapon in his hand, g_wpn_cur.def)
            if (ground) {
                KT.armed = false;
                if (!kt_mot(231) || !kt_mot(232) || g_kt_pose_actor <= 0 || g_kt_power < 0) {
                    g_kt_refused++;
                    LOG("[kbthrow] refused: Limit's motions / draw actor / atkp missing (231 %s, 232 %s, 234 %s, Limit actor %d, atkp 1866 Power %d)",
                        kt_mot(231) ? "ok" : "MISSING", kt_mot(232) ? "ok" : "MISSING", kt_mot(234) ? "ok" : "MISSING", g_kt_pose_actor, g_kt_power);
                } else if (g_kt_mp > 0 && (mp_charging() || MP.mp <= 0)) {
                    g_kt_refused++;
                    sora_sfx_event("error", 1);
                    LOG("[kbthrow] refused: no MP (MP %.0f%s)", MP.mp, mp_charging() ? ", MP Charge" : "");
                } else {
                    KT.ph = KT_AIM, KT.rel = false, KT.spawned = false, KT.target = 0, KT.target_id = 0, KT.face = S.face;
                    kt_play(231);
                    A.swing++;   // (a new action: the target code takes its facing once, as for a swing)
                    LOG("[kbthrow] aim: Triangle + R held, motion 231 slot %d (%d frames), MP %.0f, world %.2f s", S.mot ? S.mot->slot : -1,
                        S.mot ? S.mot->frames : 0, MP.mp, sora_totk_world_s());
                }
            }
        }
        if (KT.ph == KT_AIM && (*press & MG_B)) {   // Cross = put away (nothing paid)
            A.special = SP_NONE, A.after = true;
            kt_end("Cross: put away");
            *press &= ~MG_B;
        } else if (KT.ph) {
            *press &= ~(MG_A | MG_B | MG_Y | MG_X | PAD_Y);   // (Sora's presses: no swing / jump / guard / roll / command under it)
            if (KT.ph == KT_AIM) {
                if (!(held & KT_R) && !KT.rel) {
                    KT.rel = true;
                    if (g_kt_log) LOG("[kbthrow] R let go at clock %.1f", S.clock);
                }
                const Target *t = g_tl.actor ? target_of(g_tg, g_ntg, g_tl.actor) : NULL;
                float cf[3];
                bool cam = kt_cam_fwd(cf);
                KT.locked = t && t->life > 0 && t->hd > 1;
                if (KT.locked) KT.face = atan2f(t->d[0], t->d[1]);
                else {
                    t = NULL;
                    if (cam && (cf[0] * cf[0] + cf[2] * cf[2]) > 1e-8f) KT.face = atan2f(cf[0], cf[2]);
                    t = target_auto(g_tg, g_ntg, KT.face, (float)g_kt_out * 30.0f + 160.0f);   // (what the blade reaches out)
                }
                KT.dir[0] = sinf(KT.face), KT.dir[1] = 0, KT.dir[2] = cosf(KT.face);
                if (!KT.locked && g_kt_aim3d && cam) {
                    memcpy(KT.dir, cf, sizeof KT.dir);
                    // the auto target from Sora's chest (Target dy is KH: down = +), against the aim line
                    float v[3] = {t ? t->d[0] : 0, t ? -t->dy - 100.0f : 0, t ? t->d[1] : 0};
                    if (t && !kt_cone_keep(KT.dir, v, g_kt_cone)) t = NULL;
                }
                KT.target = t && t->life > 0 ? t->actor : 0, KT.target_id = KT.target ? t->id : 0;
            }
        }
    }
    if (g_kt_prev_filter) g_kt_prev_filter();
}

// LoK kt_chain (sora.c step 2, before the motion-end check = combo_tick's): the aim hold, the throw, the catch
static void kt_chain(void) {
    if (!KT.ph) return;
    if (A.special != SP_KBTHROW || !S.mot || S.motion < 231 || S.motion > 234) { kt_end("interrupted (hit / fall / other)"); return; }
    if (KT.ph == KT_AIM) {
        if (S.clock < (float)S.mot->frames - KT_HOLD_EPS) return;
        if (!KT.rel) { S.clock = (float)S.mot->frames - KT_HOLD_EPS; return; }   // (held: the aim pose)
        float mp0 = MP.mp;
        if (g_kt_mp > 0) mp_change(-g_kt_mp);
        KT.ph = KT_THROW, KT.spawned = false;
        kt_play(232);
        g_kt_throws++;
        LOG("[kbthrow] throw: motion 232 slot %d, MP %.0f -> %.0f%s, target %llx%s, world %.2f s", S.mot ? S.mot->slot : -1, mp0, MP.mp,
            mp_charging() ? " (MP Charge)" : "", (unsigned long long)KT.target,
            KT.locked ? " (the lock block's)" : "", sora_totk_world_s());
    } else if (S.clock >= S.mot->frames) {
        if (KT.ph == KT_THROW && kt_mot(234)) {
            KT.ph = KT_CATCH;
            kt_play(234);
            if (g_kt_log) LOG("[kbthrow] catch: motion 234 slot %d", S.mot ? S.mot->slot : -1);
        } else {
            kt_end("done");
            A.special = SP_NONE, A.after = true;   // (combo.h attack_end's ground rule: pick_motion blends into idle / walk / run)
        }
    }
}

// LoK kt_spawn: the release at 232's frame trigger 9 (default frame 8)
static void kt_spawn(const float feet[3]) {
    if (KT.ph != KT_THROW || KT.spawned || !S.mot || S.clock < kt_frame_trigger(S.mot->ft, S.mot->nft, 9, 8)) return;
    KT.spawned = true;
    kt_shot_kill();   // (one blade)
    KtShot *o = &g_kt_shot;
    memset(o, 0, sizeof *o);
    float tip[3];
    cast_tip(feet, tip);
    o->on = true, o->atkp = 1866, o->power = g_kt_power, o->pct = g_kt_pct, o->out = g_kt_out;
    o->speed = 30, o->turn = 0.087266f, o->r = 160, o->life = 90, o->target = KT.target, o->target_id = KT.target_id;
    memcpy(o->pos, tip, sizeof o->pos);
    o->dir[0] = sinf(S.face), o->dir[1] = 0, o->dir[2] = cosf(S.face);
    if (g_kt_aim3d && !KT.locked) memcpy(o->dir, KT.dir, sizeof o->dir);   // (s262: the camera's line, up / down too)
    o->fx = sora_fx_event("limit_raid_trail", tip, S.face, KH_SCALE);
    int se = sora_sfx_event("limit_raid_trail", 1.0f);
    LOG("[kbthrow] the Keyblade flies (atkp %d power %d x %d%%, out %d frames, target %llx%s, fx %d, SE %d), aim %.2f %.2f %.2f = %.0f deg %s",
        o->atkp, o->power, o->pct, o->out, (unsigned long long)o->target,
        KT.locked ? " (lock block)" : "", o->fx, se, o->dir[0], o->dir[1], o->dir[2],
        fabsf(asinf(fmaxf(-1, fminf(1, o->dir[1])))) * 57.29578f, o->dir[1] > 0.01f ? "up" : o->dir[1] < -0.01f ? "down" : "level");
}

// LoK lm_hit: one flight hits one enemy (Power x pct, KH2's formula through sl_hit, the game's damage path)
static void kt_hit(KtShot *o, SoraTotkEnemy *e, const float feet[3]) {
    char why[200];
    int dmg = sl_hit(e, kt_power(o->power, o->pct), why, (int)sizeof why);
    float hx = e->pos[0] - feet[0], hz = e->pos[2] - feet[2];
    int before = e->life, after = totk_flinch_damage(e, dmg, hx, hz, 0);
    if (after < 0) {
        g_hits_refused++;
        LOG("[kbthrow] HIT %s id %u refused by the world API (gone this update)", e->name, e->id);
        return;
    }
    e->life = after;
    g_hits_n++, g_kt_hits++;
    sora_fx_event("hit_finish", o->pos, 0, KH_SCALE);
    sora_sfx_hit(o->atkp, 1.0f, e->pos);
    LOG("[kbthrow] HIT %s id %u: life %d -> %d (damage %d) by the thrown Keyblade (%s, atkp %d power %d x %d%%), %.2f m from Sora; %s",
        e->name, e->id, before, after, dmg, o->back ? "on its way back" : "out", o->atkp, o->power, o->pct, sqrtf(hx * hx + hz * hz), why);
    if (after == 0) {
        g_kills_n++;
        LOG("KILL %s id %u by the thrown Keyblade (kills %u)", e->name, e->id, g_kills_n);
        kill_watch(e);
    }
    if (g_on_blade_hit) g_on_blade_hit(o->atkp);   // (LoK lm_hit dg_hit: the Drive gauge, s320 drive)
    tl_on_hit(e, after);   // (s320 levels: the kill credit / EXP)
    if (after == 0) on_kill_hit(e);
    float l = sqrtf(o->dir[0] * o->dir[0] + o->dir[2] * o->dir[2]), dir[3] = {l > 1e-4f ? o->dir[0] / l : 0, 0, l > 1e-4f ? o->dir[2] / l : 1};
    totk_on_hit(e->actor, e->id, dmg, dir, 0, o->atkp);   // (helper flinch: the reaction, as a swing's hit)
}

// LoK lm_frame for the base blade: fly, hit, draw, catch
static void kt_flight(float kh, const float feet[3]) {
    KtShot *o = &g_kt_shot;
    if (!o->on) return;
    SoraTotkEnemy es[32];
    int n = sora_totk_enemies(es, 32, 30.0f);
    const float *tp = NULL;
    for (int i = 0; i < n && o->target; i++)
        if (es[i].actor == o->target && es[i].id == o->target_id && es[i].life > 0) tp = es[i].pos;
    if (kt_fly(o, kh, feet, tp, KH_SCALE)) {
        if (o->fx >= 0 && KTX.fx_kill) KTX.fx_kill(o->fx);
        sora_fx_event("limit_catch", o->pos, S.face, KH_SCALE);
        if (g_kt_log) LOG("[kbthrow] the Keyblade is caught (%.0f KH frames)", o->t);
        kt_blade_hand();
        return;
    }
    if (o->fx >= 0 && KTX.fx_move) KTX.fx_move(o->fx, o->pos, atan2f(o->dir[0], o->dir[2]));
    for (int i = 0; i < n && o->on; i++) {
        if (es[i].life <= 0 || kt_dead(&es[i]) || !kt_touch(o, es[i].pos, KH_SCALE) || !kt_first_hit(o, es[i].actor)) continue;
        kt_hit(o, &es[i], feet);
        if (es[i].actor == o->target && !o->back) o->back = true, o->nhit = 0;   // (the Keyblade turns back at its target)
    }
    kt_after(o, kh);
    if (KTX.weapon_at) {   // (the body shown now; a body switch mid-flight puts the old one's blade back)
        int cur = KTX.body ? KTX.body() : 0;
        if (KTX.blade_body >= 0 && KTX.blade_body != cur) KTX.weapon_at(KTX.blade_body, NULL, 0, 0);
        KTX.blade_body = cur;
        KTX.weapon_at(cur, o->pos, o->spin, KH_SCALE);
    }
}

// TEST AID (TOTK_SORA_KBTHROW_TEST=<n>): the test pad holds R + Triangle for 0.5 s of world time, then lets R go
static struct { int ph; double at; unsigned updates; } KTT;
static void kt_test_tick(const float feet[3], double t) {
    if (!g_kt_test || !KTX.test_press) return;
    if (KTT.ph == 0) {   // wait: Sora free on the ground, a live enemy within 12 m, 1 s after the last throw ended
        if (KT.ph || A.special || S.ph != PH_GROUND || t < KTT.at) return;
        SoraTotkEnemy es[8];
        int n = sora_totk_enemies(es, 8, 12.0f), ok = 0;
        for (int i = 0; i < n && !ok; i++) {
            float dx = es[i].pos[0] - feet[0], dz = es[i].pos[2] - feet[2];
            ok = es[i].life > 0 && dx * dx + dz * dz < 144 && !strstr(es[i].name, "Keese");
        }
        if (!ok) return;
        KTT.ph = 1, KTT.at = t + 0.5;
        LOG("[kbthrow] TEST AID: R + Triangle held (%d throw(s) left), world %.2f s", g_kt_test, t);
    }
    if (KTT.ph == 1) {
        KTX.test_press(t < KTT.at - 0.4 ? KT_R : KT_R | MG_X, 4);   // (R alone first: Triangle is then blocked from Link)
        if (t >= KTT.at) KTT.ph = 2, LOG("[kbthrow] TEST AID: R let go, world %.2f s", t);
        return;
    }
    if (KTT.ph == 2 && !KT.ph && !g_kt_shot.on) {
        KTT.ph = 0, KTT.at = t + 1.0;
        if (--g_kt_test <= 0) LOG("[kbthrow] TEST AID done: throws %u, hits %u, refused %u", g_kt_throws, g_kt_hits, g_kt_refused);
    }
}

// sora_totk.c, free play, after tgt_pre and before magic_pre / combo_tick: the chain (before combo_tick's end check)
static void kbthrow_pre(int verb) {
    if (!g_kt_on) return;
    KT.live = true, KT.verb = verb;
    kt_chain();
}
// after tgt_post: the facing through the throw, the release, the flight, the gyro aim, the test aid
static void kbthrow_post(const float feet[3], float kh, double t) {
    if (!g_kt_on) return;
    KT.live = false;
    if (KT.ph) {
        S.face = KT.face;
        g_tf.own = true, g_tf.face = KT.face;   // (sora_totk_target.h: Sora's own facing, kept through the throw)
    }
    kt_spawn(feet);
    kt_flight(kh, feet);
    kg_tick(KT.ph == KT_AIM && !KT.locked);
    kt_test_tick(feet, t);
}
// a rest (event, load, not drawn, no world): the throw ends, the blade back in his hand
static void kbthrow_rest(void) {
    if (!g_kt_on) return;
    KT.live = false;
    if (KT.ph) {
        kt_end("rest");
        if (A.special == SP_KBTHROW) A.special = SP_NONE;
    }
    if (g_kt_shot.on) kt_shot_kill();
    kg_tick(false);
    if (KTT.ph == 1) KTT.ph = 0;
}
static void kbthrow_unload(void) {
    if (g_kt_on) kt_shot_kill();
}
// (sora_totk.c init list) the pad filter + block chains, after magic_init (which sets g_pad_filter without chaining)
static void kbthrow_chain(void) {
    if (!g_kt_on) return;
    g_kt_prev_filter = g_pad_filter, g_pad_filter = kt_pad_filter;
    g_kt_prev_block = g_combo_block_extra, g_combo_block_extra = kt_block_extra;
}
#endif  // KT_HOST
