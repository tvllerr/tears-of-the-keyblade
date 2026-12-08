// Sora in TotK (Tears of the Keyblade), s320 moves: KH2's Dodge Roll and Glide on the guard button (PS Square), with
// Legend of Kairi's stamina rules on TotK's own stamina wheel. Included by sora_totk.c after sora_totk_guard.h.
// User (s320): "standing still and press square = guard, while moving press square = dodge roll, hold square in the air
// = glide; like Legend of Kairi, dodge roll and glide use stamina".
// Ported from Legend of Kairi (D:/SoraBotW/src/sw-a41/runtime/sora.c): the roll press (:9741 roll_learned + stam_pay
// "Dodge Roll", g_rollstam 125 = 1/8 of a 1000 wheel, g_dodgeempty 1 = no roll with the stamina out, :593 rollinv = 20
// invulnerable KH frames at the roll's start, :9847 the recovery wait held while a paid roll plays), the glide (:2283
// GLIDE_TRY: the held button in the air taps the game's own paraglider open, its release taps it closed; :7620
// glide_draw's KH2 motion pick: hover / glide / bank left / right).
//
// KH2 facts (VERIFIED, D:/SoraBotW/data/sora_motion.bin = sorabake of P_EX100.mset, read s320 with
// sb/s320/moves/tools/motdump.py):
//   Dodge Roll   motion 209, slot 838 (the bake's only variant), 52 frames; range triggers KEEP_MOTION 0-34, ALLOW_RC
//                8-51, BLEND_TO_IDLE 36-51; root motion forward 112 cm at frame 5, 221 at 10, 318 at 15, 406 at 20,
//                438 cm at 25, then still (4.4 m in 25 KH frames, ~10.5 m/s)
//   Glide        motion 205 slot 822 (glide), 206 slot 826 (bank left), 207 slot 830 (bank right), 208 slot 834
//                (hover), 60 / 60 / 60 / 100 frames, all looping, AIR range throughout (LoK MOT_GLIDE_*)
//   The roll's motion has NO invulnerable range (no NO_HIT trigger in slot 838): its i-frames are LoK's GUESS 20 KH
//   frames from the start (the contributor's number, user-tested in LoK s288). KH2's own window is not traced.
// TotK side (GUESS unless marked):
//   button       the guard button (TOTK_SORA_GUARD_BTN, default Switch X = the left face button = PS Square under TotK's
//                xbox pad_layout = TotK's JUMP). Stick neutral = KH2's Guard (sora_totk_guard.h), stick pushed = the
//                roll. While Sora can roll, X is blocked from Link on the ground whatever the stick (sora_input.h RULE:
//                blocked before the press), so with TOTK_SORA_ROLL=1 X is never TotK's jump on the ground (USER
//                DECISION: see the report). With the stamina out X stays blocked and nothing happens (LoK: a refused
//                roll does nothing). (s320 layout) With TOTK_SORA_LAYOUT=1 the guard button is B = PS Square and X is
//                Cross = TotK's jump, which stays a jump with the roll on (sora_totk_layout.h); the roll's default is
//                then ROLL_LAYOUT_DEFAULT and the glide's open tap is X (g_glide_open), no longer the guard button.
//   distance     (s320 move2) with TOTK_SORA_MOVE=1 the servo carries the roll's own root motion (sora_totk_move.h
//                move_root: KH2's 4.4 m), facing the stick at the press (LoK). Without it,
//                puppet mode: the body is TotK's. The stick stays Link's through the roll, so Link's own run carries
//                him (his run is ~half KH2's roll speed: the roll covers less ground than KH2's 4.4 m). No TotK body
//                push exists yet (no position / velocity write found): a later item.
//   i-frames     a hit in the roll's first TOTK_SORA_ROLLINV KH frames is dropped through the guard's drop path (the
//                exe's sora_totk_guard_set, else the guard's life refund), logged as the guard's "invulnerable frames"
//                swallow; needs the guard on (TOTK_SORA_GUARD=1, the default).
//   stamina      TotK 1.4.3 Link's stamina, exe sora_totk_stamina / sora_totk_stamina_pay (runtime/sora_world_win.c):
//                1000 = one wheel (the stamina update's own default max). The roll pays TOTK_SORA_ROLLSTAM (default 125
//                = 1/8 wheel) at its start, then holds TotK's recovery wait while it plays (LoK s97b: no regen during
//                a roll), at ROLL_WAIT.
//   glide        TotK's paraglider physics carry Link and TotK's paraglider pays its own stamina (= LoK glidestam 1,
//                "through Link's own stamina"). In the air (jump / fall) X is Sora's: held while Link sinks (past the
//                apex) = one X tap for TotK (sora_totk_inject, 4 reads: TotK opens the paraglider with X in the air);
//                let go while the paraglider is open = one TOTK_SORA_GLIDE_CLOSE tap (default B, GUESS: TotK's
//                paraglider cancel). No paraglider in the save / stamina out = TotK opens nothing: logged once, Sora
//                keeps falling. While it is open Sora plays KH2's glide motions (hover with the stick neutral, glide,
//                bank left / right when the stick is more than acos 0.98 off his facing, LoK glide_draw), blended
//                over 16 KH frames.
//                (s321 kh2glide) With TOTK_SORA_KH2GLIDE=1 (and the servo, TOTK_SORA_MOVE=1) none of this runs: LoK's own
//                KH2 glide (sw-a41 runtime/sora.c, the S32 port) glides on Sora's servo instead, sora_totk_kh2glide.h;
//                TotK's paraglider is never opened by it. This path = TOTK_SORA_KH2GLIDE=0 or the servo off.
// Settings (sora_totk_cfg: env, else totk.ini without "TOTK_"): TOTK_SORA_ROLL=0|1, TOTK_SORA_GLIDE=0|1 (defaults
// ROLL_DEFAULT / GLIDE_DEFAULT 0, but the roll is ROLL_LAYOUT_DEFAULT 1 under the KH2 layout and the glide follows
// TOTK_SORA_MOVE, both ON in today's build; 0 = exactly the driver without this file), TOTK_SORA_ROLLSTAM=<0..1000> (0 = free),
// TOTK_SORA_ROLLINV=<KH frames 0..120>, TOTK_SORA_GLIDE_CLOSE=<button>, TOTK_SORA_MOVESLOG=0|1 (per-event lines).
// Test aids: TOTK_SORA_ROLL_AUTO=<from>-<to> (world s: a roll starts every update one can, stick or not, as if X were
// tapped; proofs of the i-frames and the stamina-out rule only, never KH2's timing), TOTK_SORA_STAM_TEST=<world s>:<value> sets Link's green stamina to value once at that world second (proof
// of the stamina-out rule only); TOTK_SORA_STAMLOG=1 logs Link's stamina block every 30 updates while it changes.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifndef ROLL_DEFAULT
#define ROLL_DEFAULT 0
#endif
#ifndef GLIDE_DEFAULT
#define GLIDE_DEFAULT 0
#endif
#ifndef ROLL_LAYOUT_DEFAULT
#define ROLL_LAYOUT_DEFAULT 1   // (s320 layout, PASS runs l2 + e1) the roll with TOTK_SORA_LAYOUT=1: Square + stick, Cross still jumps
#endif
enum { MOT_ROLL = 209, MOT_GLIDE_LEFT = 206, MOT_GLIDE_RIGHT = 207, MOT_GLIDE_HOVER = 208 };
#define STAM_WHEEL 1000.0f       // one wheel (main+0x31d1e8's default max)
#define ROLL_STAM 125            // LoK g_rollstam (1/8 wheel)
#define ROLL_INV_KH 20           // LoK g_rollinv (GUESS)
#define ROLL_WAIT 10.0f          // TotK's own recovery wait after a drain (main+0x31d1e8 writes 10.0; its unit GUESS)
#define GLIDE_BANK_COS 0.98f     // LoK: the stick more than acos 0.98 off his facing = bank
#define GLIDE_TAP_READS 4        // sora_input.h: a tap = 4 game pad reads
#define GLIDE_OPEN_WAIT 40       // updates after the X tap before "TotK opened nothing" is logged (GUESS ~0.7 s)

// ---- the pure rules (no game: tools/sora/driver/moves_test.c)
// TotK's "stamina out": the exhausted bit (kept until the green wheel is full again), or nothing left in green + yellow
static bool moves_stam_empty(float cur, float extra, uint32_t flags) { return (flags & 1) || (cur <= 0 && extra <= 0); }
// the cost a roll asks for: the setting, or nothing when the stamina cannot be read (LoK: no Link = free, logged)
static bool moves_roll_pay_ok(int cost, bool have, float cur, float extra, uint32_t flags) {
    return cost <= 0 || !have || !moves_stam_empty(cur, extra, flags);
}
// KH2's glide motion for the stick: hover with no stick (only from hover or from outside the glide set), else the
// glide, banked left / right when the stick's world direction is off his facing (LoK glide_draw). dir = the stick in
// world x, z (any length), face = rad (sin, cos)
static int moves_glide_pick(int cur_motion, float dx, float dz, float face) {
    float dl = sqrtf(dx * dx + dz * dz);
    bool in_set = cur_motion >= 205 && cur_motion <= MOT_GLIDE_HOVER;
    if (dl < 1e-4f) return !in_set || cur_motion == MOT_GLIDE_HOVER ? MOT_GLIDE_HOVER : 205;
    float fx = sinf(face), fz = cosf(face);
    dx /= dl, dz /= dl;
    if (fx * dx + fz * dz < GLIDE_BANK_COS) return fz * dx - fx * dz > 0 ? MOT_GLIDE_LEFT : MOT_GLIDE_RIGHT;
    return 205;
}
// the stick (-32767..32767, up +y) in world x, z from the camera's forward (x, z) (LoK glide_draw: right = (-fz, fx))
static void moves_stick_world(int32_t lx, int32_t ly, float cfx, float cfz, float *dx, float *dz) {
    float sx = lx / 32767.0f, sy = ly / 32767.0f, l = sqrtf(cfx * cfx + cfz * cfz);
    if (l > 1e-6f) cfx /= l, cfz /= l;
    *dx = cfx * sy - cfz * sx, *dz = cfz * sy + cfx * sx;
}
// (s320 move2) the glide's default: GLIDE_DEFAULT, or ON with LoK's KH2 movement on (move_key = TOTK_SORA_MOVE's
// value: "1"), as LoK's g_glide_on = 1 (sw-a41 runtime/sora.c); an explicit TOTK_SORA_GLIDE still wins (moves_init)
#ifndef SORA_MOVE_DEFAULT
#define SORA_MOVE_DEFAULT 1   // (user s321: LoK's KH2 movement "works" -> default ON; TOTK_SORA_MOVE=0 = TotK Link's movement)
#endif
static int moves_glide_default(const char *move_key) {
    return GLIDE_DEFAULT || (move_key && *move_key ? *move_key == '1' : SORA_MOVE_DEFAULT);
}
// the glide's open tap: X held in the air while Sora falls (KH2: the glide starts at the apex), not yet tried in this hold
static bool moves_glide_open_now(bool air, bool held, bool sinking, bool tried, bool open) {
    return air && held && sinking && !tried && !open;
}

#ifndef SORA_MOVES_HOST
typedef int (*stam_read_fn)(SoraTotkStamina *out);
typedef float (*stam_pay_fn)(float cost, float hold_wait);
typedef void (*inject_fn)(uint64_t mask, int reads);
static int g_stamlog, g_roll_on = -1, g_glide2_on = -1, g_moveslog = 1, g_rollstam = ROLL_STAM, g_rollinv = ROLL_INV_KH;
static uint64_t g_glide_close = 1ull << 1;   // Switch B
static const char *g_glide_close_name = "B";
// (s320 layout) the open tap: TotK opens the paraglider with X (its jump) in the air. Off = the guard button, as before
// (X by default); with TOTK_SORA_LAYOUT=1 the guard button is B (Square), so the tap is X itself (Cross = TotK's jump)
static uint64_t g_glide_open = 1ull << 2;
static const char *g_glide_open_name = "X";
static double g_stam_test_at = -1, g_roll_auto_a = -1, g_roll_auto_b = -1;
static float g_stam_test_v;
static uint64_t (*g_moves_prev_extra)(void);
static unsigned g_roll_n, g_roll_refused, g_roll_inv_drops, g_glide_taps, g_glide_closes;

static struct {
    stam_read_fn read;
    stam_pay_fn pay;
    inject_fn inject;
    bool on, after;      // the roll owns Sora's motion / it just ended (blend from it)
    bool can;            // last update: a roll could start (ground, not busy) - the block hook
    float inv;           // KH frames left of the roll's invulnerable frames
    float p0[3];         // where the roll started (distance log)
    double at;
    unsigned inv_seen;   // the guard's swallow count as last seen
} RO;
static bool (*g_roll_ab_hook)(void);   // (s320 menuc, sora_totk_abil.h: the Dodge Roll once learned, LoK roll_learned; NULL = always)
static bool (*g_glide_wait_hook)(void);   // (s321 outdodge, sora_totk_bdodge.h bd_glide_wait: a Jump press that may be an Aerial Dodge, LoK bd_press first; NULL = never)
// (s323 growth, sora_totk_growth.h with TOTK_SORA_QRUN=1; NULL = as before) LoK's Quick Run rides the roll (S.special SP_ROLL):
// motion_ok = a motion that is still the roll's (Quick Run's 203 / 204, LoK qr_tick); form_ok = LoK's roll form gate
// (sora.c :9387 !fm_in_form() || IN_LIMIT: Wisdom Quick-Runs at once instead)
static bool (*g_roll_motion_ok)(int motion);
static bool (*g_roll_form_ok)(void);
static struct {
    bool mine;           // last update: X is Sora's in the air (blocked from Link)
    bool tried;          // the open tap went out in this hold
    bool told;           // "TotK opened nothing" said for this hold
    bool open_seen;      // TotK's paraglider was open in this hold
    bool closed;         // the close tap went out
    unsigned tap_at;     // sora_totk_updates() of the open tap
    double t0;           // world s the paraglider opened
    float s0;            // stamina then
} GL2;

static bool roll_owns(void) { return RO.on && !(mot_bits(S.mot, S.clock) & RB_FREE); }

static bool stam_now(SoraTotkStamina *s) { return RO.read && RO.read(s) == 1; }

static uint64_t moves_block_extra(void);
static bool kh2g_on(void);       // (s321 kh2glide, sora_totk_kh2glide.h: LoK's KH2 glide on the servo owns the air; TOTK_SORA_KH2GLIDE)
static int kh2g_motion(void);    // (its hover / glide / bank motion, -1 = not gliding)
static void moves_init(void) {
    const char *e;
    g_roll_on = kh2_layout() ? ROLL_LAYOUT_DEFAULT : ROLL_DEFAULT;
    // (s320 move2) with LoK's KH2 movement on (TOTK_SORA_MOVE=1), the glide follows LoK's default: ON (sw-a41
    // runtime/sora.c g_glide_on = 1); an explicit TOTK_SORA_GLIDE below still wins
    g_glide2_on = moves_glide_default(sora_totk_cfg("TOTK_SORA_MOVE"));
    if (!kh2_layout()) g_glide_open = g_guard_btn, g_glide_open_name = g_guard_btn_name;   // (guard_init ran first)
    if ((e = sora_totk_cfg("TOTK_SORA_ROLL")) && *e) g_roll_on = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_GLIDE")) && *e) g_glide2_on = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_MOVESLOG")) && *e) g_moveslog = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_STAMLOG")) && *e) g_stamlog = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ROLL_AUTO")) && *e && sscanf(e, "%lf-%lf", &g_roll_auto_a, &g_roll_auto_b) != 2) g_roll_auto_a = g_roll_auto_b = -1;
    if ((e = sora_totk_cfg("TOTK_SORA_ROLLSTAM")) && *e) g_rollstam = atoi(e) < 0 ? 0 : atoi(e) > 1000 ? 1000 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_ROLLINV")) && *e) g_rollinv = atoi(e) < 0 ? 0 : atoi(e) > 120 ? 120 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_STAM_TEST")) && *e && sscanf(e, "%lf:%f", &g_stam_test_at, &g_stam_test_v) != 2) g_stam_test_at = -1;
    if ((e = sora_totk_cfg("TOTK_SORA_GLIDE_CLOSE")) && *e) {
        const char *n = g_glide_close_name;
        uint64_t b = guard_btn_parse(e, &n);
        if (b) g_glide_close = b, g_glide_close_name = n;
    }
    if (!g_roll_on && !g_glide2_on) { LOG("moves off (TOTK_SORA_ROLL %d, TOTK_SORA_GLIDE %d)", kh2_layout() ? ROLL_LAYOUT_DEFAULT : ROLL_DEFAULT, GLIDE_DEFAULT); return; }
    if (!g_combo_on) { LOG("moves: off (the combo is off: no pad)"); g_roll_on = g_glide2_on = 0; return; }
    HMODULE exe = GetModuleHandleA(NULL);   // (looked up: an older exe still loads this driver)
    RO.read = (stam_read_fn)(void *)GetProcAddress(exe, "sora_totk_stamina");
    RO.pay = (stam_pay_fn)(void *)GetProcAddress(exe, "sora_totk_stamina_pay");
    RO.inject = (inject_fn)(void *)GetProcAddress(exe, "sora_totk_inject");
    if (g_roll_on && !mot_of(MOT_ROLL)) { LOG("moves: no Dodge Roll motion (slot 838) in the bakes: no roll"); g_roll_on = 0; }
    if (g_roll_on && g_guard_btn == PAD_Y) { LOG("moves: the guard button is Y (Sora's attack): no roll"); g_roll_on = 0; }
    if (g_glide2_on && !RO.inject) { LOG("moves: exe has no sora_totk_inject: no glide taps"); g_glide2_on = 0; }
    if (g_glide2_on && !mot_of(205)) { LOG("moves: no glide motion (slot 822): no glide"); g_glide2_on = 0; }
    g_moves_prev_extra = g_combo_block_extra, g_combo_block_extra = moves_block_extra;
    SoraTotkStamina s;
    bool have = stam_now(&s);
    const Mot *r = mot_of(MOT_ROLL);
    LOG("moves ON: roll %d (%s with the stick pushed, slot %d %d frames, stamina %d of %.0f a wheel, %d invulnerable KH frames%s), "
        "glide %d (%s held in the air -> TotK's paraglider, close %s; motions %d %d %d %d); exe stamina %s%s",
        g_roll_on, g_guard_btn_name, r ? r->slot : -1, r ? r->frames : 0, g_rollstam, STAM_WHEEL, g_rollinv,
        g_guard_on > 0 ? "" : " (guard off: NO i-frames)", g_glide2_on, g_guard_btn_name, g_glide_close_name,
        mot_of(205) ? mot_of(205)->slot : -1, mot_of(206) ? mot_of(206)->slot : -1, mot_of(207) ? mot_of(207)->slot : -1,
        mot_of(208) ? mot_of(208)->slot : -1, RO.read && RO.pay ? "found" : "MISSING (the roll is free)",
        have ? "" : " (no read yet: no world)");
}

static void roll_end(const char *why, bool blend) {
    float p[3] = {0, 0, 0};
    sora_totk_link_pos(p);
    float dx = p[0] - RO.p0[0], dz = p[2] - RO.p0[2];
    SoraTotkStamina s;
    bool have = stam_now(&s);
    if (g_moveslog)
        LOG("roll ended (%s) at clock %.1f, world %.2f s: %.2f m in %.2f s; stamina %.1f + extra %.1f%s", why, S.clock,
            sora_totk_world_s(), sqrtf(dx * dx + dz * dz), sora_totk_world_s() - RO.at, have ? s.cur : -1, have ? s.extra : -1,
            have && (s.flags & 1) ? " (exhausted)" : "");
    RO.on = false, RO.after = blend;
    if (S.ph == PH_JUMP || S.ph == PH_FALL) fall_motion(8), RO.after = false;
}

// the gate is shut / no world: no roll, no glide taps
static void moves_rest(void) {
    if (RO.on) roll_end("the gate shut", false);
    RO.can = false, RO.inv = 0;
    GL2.mine = false;
}

// once per update AFTER guard_tick, free play only: the roll press + its frames, the i-frames' drop, the glide taps
static void moves_tick(int verb, float clock_old, float kh) {
    if (g_roll_on <= 0 && g_glide2_on <= 0) return;
    double t = sora_totk_world_s();
    int ph = verb_phase(verb);
    SoraTotkStamina st;
    bool have = stam_now(&st);
    if (g_stam_test_at >= 0 && t >= g_stam_test_at && have && RO.pay) {   // (test aid: once)
        float was = st.cur, paid = RO.pay(st.cur - g_stam_test_v > 0 ? st.cur - g_stam_test_v : 0, ROLL_WAIT);
        g_stam_test_at = -1;
        have = stam_now(&st);
        LOG("moves: TEST stamina %.1f -> %.1f (paid %.1f) at world %.2f s", was, have ? st.cur : -1, paid, t);
    }
    if (g_stamlog && have && sora_totk_updates() % 30 == 0) {   // (test aid: the block while it changes)
        static float last_c = -9, last_x = -9;
        static uint32_t last_f = 99;
        if (st.cur != last_c || st.extra != last_x || st.flags != last_f)
            LOG("stamina %.1f + extra %.1f, wait %.2f (reload %.2f), flags %#x, delta %d + %d/1000, regen %.3f scale %.3f, verb %d %s, world %.2f s",
                st.cur, st.extra, st.wait, st.wait_reload, st.flags, st.delta, st.delta_milli, st.regen, st.scale, verb, verb_name(verb), t);
        last_c = st.cur, last_x = st.extra, last_f = st.flags;
    }
    // ---- the roll
    if (g_roll_on > 0) {
        if (RO.inv > 0 && (RO.inv -= kh) < 0) RO.inv = 0;
        if (RO.on && S.motion != MOT_ROLL && !(g_roll_motion_ok && g_roll_motion_ok(S.motion))) {   // a guard / swing / hurt reaction took the motion over
            if (g_moveslog) LOG("roll: motion %d took over at world %.2f s", S.motion, t);
            RO.on = false;
        }
        if (RO.on) {
            if (S.mot) {   // the roll's own frame triggers (KH2's roll sound)
                int n = sora_sfx_motion(S.mot->slot, clock_old, S.clock, NULL);
                if (n > 0) g_sfx_n += (unsigned)n;
            }
            if (RO.pay && g_rollstam > 0) RO.pay(0, ROLL_WAIT);   // (LoK s97b: no regen while a paid roll plays)
            if (ph != PH_GROUND && !((ph == PH_JUMP || ph == PH_FALL) && move_keeps_special())) roll_end(ph == PH_CLIMB ? "Link climbs" : ph == PH_GLIDE ? "Link glides" : "Link left the ground", false);
            else if (!S.mot || S.clock >= S.mot->frames) roll_end("its end", true);
            else if ((mot_bits(S.mot, S.clock) & RB_FREE) && V.hs > 0.4f) roll_end("free frames, Link moves", true);
        }
        if (g_guard_inv_n != RO.inv_seen) {   // (sora_totk_guard.h guard_block: a hit swallowed by invulnerable frames)
            if (RO.on || RO.inv > 0) {
                g_roll_inv_drops++;
                LOG("ROLL i-frames: a hit on Link dropped at roll clock %.1f, world %.2f s (#%u)", S.clock, t, g_roll_inv_drops);
            }
            RO.inv_seen = g_guard_inv_n;
        }
        bool stick0 = g_pad_ok && guard_stick_neutral(g_pad.lx, g_pad.ly);
        bool swing_free = !A.special || (mot_bits(S.mot, S.clock) & RB_FREE);
        RO.can = ph == PH_GROUND && swing_ok(verb) && !S.hold && swing_free && !hurt_owns() && !guard_owns() && !roll_owns() &&
                 (!g_roll_ab_hook || g_roll_ab_hook()) &&   // (s320 menuc: Dodge Roll learned, sora_totk_abil.h; NULL = always)
                 (!g_roll_form_ok || g_roll_form_ok());     // (s323 growth: LoK's form gate, TOTK_SORA_QRUN; NULL = any form)
        bool press = g_pad_ok && (g_pad.pressed & g_guard_btn) && !stick0;
        bool autop = g_roll_auto_a >= 0 && t >= g_roll_auto_a && t <= g_roll_auto_b && !RO.on;   // (test aid)
        if ((press || autop) && RO.can && !GU.on) {
            static double refused_at = -9;
            if (autop && !press && t - refused_at < 0.5) goto roll_done;   // (test aid: one refusal line per 0.5 s)
            if (!moves_roll_pay_ok(g_rollstam, have, st.cur, st.extra, st.flags)) {
                g_roll_refused++;
                refused_at = t;
                LOG("roll: NO roll, stamina out (%.1f + extra %.1f, flags %#x) at world %.2f s (#%u)%s", st.cur, st.extra, st.flags, t, g_roll_refused,
                    press ? "" : " (auto)");
            } else {
                float was = have ? st.cur : -1, wasx = have ? st.extra : -1;
                float paid = g_rollstam > 0 && RO.pay ? RO.pay((float)g_rollstam, ROLL_WAIT) : 0;
                SoraTotkStamina s2;
                bool h2 = stam_now(&s2);
                if (A.special) A.special = SP_NONE, A.after = false, A.d74 = A.d75 = 0, A.hit = false;   // (a swing's free frames)
                if (HU.on) HU.on = HU.blow = HU.landing = false;
                guard_play(MOT_ROLL);   // (sora.c play(): a cut to frame 0)
                RO.on = true, RO.after = false, RO.at = t, RO.inv = (float)g_rollinv;
                sora_totk_link_pos(RO.p0);
                g_roll_n++;
                int n = S.mot ? sora_sfx_motion(S.mot->slot, -1, 0, NULL) : 0;
                if (n > 0) g_sfx_n += (unsigned)n;
                LOG("ROLL #%u start at world %.2f s, verb %d %s, speed %.2f m/s, stick (%d, %d), face %.0f deg: stamina %.1f + extra %.1f "
                    "-> %.1f + extra %.1f (paid %.1f of %d)%s; %d invulnerable KH frames", g_roll_n, t, verb, verb_name(verb), V.hs,
                    g_pad.lx, g_pad.ly, S.face * 57.2958f, was, wasx, h2 ? s2.cur : -1, h2 ? s2.extra : -1, paid, g_rollstam,
                    RO.pay ? "" : " (no exe stamina: free)", g_rollinv);
            }
        }
    roll_done:;
    }
    // ---- the glide (the air): X is Sora's; held while sinking = TotK's paraglider open tap, let go = its close tap
    // (s321 kh2glide: with LoK's KH2 glide on, sora_totk_kh2glide.h glides on the servo instead: no tap, no paraglider)
    if (g_glide2_on > 0 && !kh2g_on()) {
        bool air = ph == PH_JUMP || ph == PH_FALL, open = ph == PH_GLIDE;
        GL2.mine = (air || open) && !verb_busy(verb) && !verb_hurt(verb);
        bool held = g_pad_ok && (g_pad.held & g_guard_btn);
        if (!held) GL2.tried = GL2.told = false;   // (a new hold may try again: KH2 glides again in the same fall)
        if (ph == PH_GROUND || ph == PH_CLIMB) {
            if (GL2.open_seen && g_moveslog) LOG("glide over (%s) at world %.2f s", ph == PH_GROUND ? "landed" : "climbs", t);
            GL2.tried = GL2.told = GL2.open_seen = GL2.closed = false;
        }
        bool sinking = S.motion == MOT_FALL;   // (the driver's apex Fall / a walk-off's Fall: KH2 glides from the apex; Link's measured vy lags a jump's start)
        if (moves_glide_open_now(air && GL2.mine, held, sinking, GL2.tried, open) && !(g_glide_wait_hook && g_glide_wait_hook())) {
            bool empty = have && moves_stam_empty(st.cur, st.extra, st.flags);
            GL2.tried = true, GL2.tap_at = sora_totk_updates(), GL2.open_seen = GL2.closed = false;
            if (empty) LOG("glide: %s held in the air, stamina out (%.1f + extra %.1f): no tap (TotK would not open it)", g_guard_btn_name, st.cur, st.extra);
            else {
                RO.inject(g_glide_open, GLIDE_TAP_READS);
                g_glide_taps++;
                LOG("GLIDE try: %s held in the air (verb %d %s, vy %.2f) at world %.2f s -> %s tap for TotK's paraglider; stamina %.1f + extra %.1f",
                    g_guard_btn_name, verb, verb_name(verb), V.vy, t, g_glide_open_name, have ? st.cur : -1, have ? st.extra : -1);
            }
        }
        if (GL2.tried && !GL2.told && !open && air && sora_totk_updates() - GL2.tap_at > GLIDE_OPEN_WAIT) {
            GL2.told = true;
            LOG("glide: TotK opened no paraglider %u updates after the tap (verb %d %s): no paraglider in this save, or not allowed here",
                GLIDE_OPEN_WAIT, verb, verb_name(verb));
        }
        if (open && !GL2.open_seen) {
            GL2.open_seen = true, GL2.closed = false, GL2.t0 = t, GL2.s0 = have ? st.cur : -1;
            LOG("GLIDE open at world %.2f s (verb %d %s): KH2's Glide motions; stamina %.1f + extra %.1f", t, verb, verb_name(verb),
                have ? st.cur : -1, have ? st.extra : -1);
        }
        if (open && !held && !GL2.closed && GL2.open_seen) {
            RO.inject(g_glide_close, GLIDE_TAP_READS);
            GL2.closed = true, g_glide_closes++;
            LOG("GLIDE end: %s let go at world %.2f s after %.2f s -> %s tap (close); stamina %.1f -> %.1f", g_guard_btn_name, t, t - GL2.t0,
                g_glide_close_name, GL2.s0, have ? st.cur : -1);
        }
        if (!open && GL2.open_seen && air && g_moveslog && !GL2.closed) {
            LOG("glide: TotK closed its paraglider at world %.2f s (verb %d %s; stamina %.1f + extra %.1f%s)", t, verb, verb_name(verb),
                have ? st.cur : -1, have ? st.extra : -1, have && moves_stam_empty(st.cur, st.extra, st.flags) ? ", out" : "");
            GL2.closed = true;
        }
    }
}

// once per update AFTER guard_tick: the roll's i-frames -> the guard's drop (the guard's own arm / disarm of this update
// came first; sora_input-like renewal: the exe's drop lapses 2 updates after the last arm)
static void moves_post(void) {
    if (g_roll_on <= 0 || !(RO.inv > 0) || g_guard_on <= 0) return;
    GU.armed = true;   // (the refund's reason in guard_hit_tick when the exe does not drop)
    if (GU.set) GU.set(1);
}

// pick_motion's glide (TOTK_SORA_GLIDE=1): KH2's hover / glide / banks from the stick and the camera
static void moves_glide_motion(const char **why) {
    int kgm = kh2g_motion();   // (s321 kh2glide: LoK's KH2 glide picked it from its ACTION, sora_totk_kh2glide.h)
    if (kgm >= 0) {
        if (kgm != S.motion && mot_of(kgm)) {
            change_motion(kgm, GLIDE_BLEND);
            *why = kgm == MOT_GLIDE_HOVER ? "KH2 glide: hover" : kgm == MOT_GLIDE_LEFT ? "KH2 glide: bank left" : kgm == MOT_GLIDE_RIGHT ? "KH2 glide: bank right" : "KH2 glide";
        }
        return;
    }
    float cf[2] = {sinf(S.face), cosf(S.face)};
    double eye[3], tg[3];
    if (sora_totk_camera(eye, tg, NULL)) cf[0] = (float)(tg[0] - eye[0]), cf[1] = (float)(tg[2] - eye[2]);
    float dx = 0, dz = 0;
    if (g_pad_ok) moves_stick_world(guard_stick_neutral(g_pad.lx, g_pad.ly) ? 0 : g_pad.lx, guard_stick_neutral(g_pad.lx, g_pad.ly) ? 0 : g_pad.ly,
                                    cf[0], cf[1], &dx, &dz);
    int want = moves_glide_pick(S.motion, dx, dz, S.face);
    if (want != S.motion && mot_of(want)) {
        change_motion(want, GLIDE_BLEND);
        *why = want == MOT_GLIDE_HOVER ? "glide: hover" : want == MOT_GLIDE_LEFT ? "glide: bank left" : want == MOT_GLIDE_RIGHT ? "glide: bank right" : "glide";
    }
}

// the buttons Sora takes from Link: X on the ground while a roll could start (whatever the stick: blocked before the
// press) and in the roll's non-free frames; X in the air while the glide is on (not the stick: Link's run carries the roll)
static uint64_t moves_block_extra(void) {
    uint64_t m = g_moves_prev_extra ? g_moves_prev_extra() : 0;
    if (g_roll_on > 0 && (RO.can || roll_owns())) m |= g_guard_btn;
    if (g_glide2_on > 0 && GL2.mine) m |= g_guard_btn;
    return m;
}
#endif  // SORA_MOVES_HOST
