// Sora in TotK (Tears of the Keyblade), s323 screens (gap audit B7): KH2's Reaction Command "Dodge" on a Lynel's charge.
// Port of Legend of Kairi's runtime/sora_react.h (D:/SoraBotW/src/sw-a41, s131 helper B feature 5; REACT_DODGE: rc_open /
// rc_close / rc_draw / rc_run / rc_detect / rc_tick, g_react 1, reactauto 1). The Save prompt of the same LoK file is already
// in sora_totk_savept.h; this reuses its Reaction Command slot + camp-font box (sv_rcs_show / sv_box_draw_txt / sv_prompt_clear,
// the same font, the exe's sora_hud_menu_rc / sora_hud_quads). LoK's Guardian "Reflect" (reacttest 1, reactbeam) is N/A:
// TotK has no Guardians (gap audit B8).
// What LoK does and Tears does the same (same numbers, same GUESS / INVENTED marks as LoK's header):
//   KH2: the Triangle prompt that shows for a short window, one press runs the command; the motion = Sora's real KH2 Dodge
//        Roll (A180, motion 209).
//   INVENTED in LoK (kept): the trigger (KH2 has no Lynels), the name "Dodge", the 800 ms window, the 40 invulnerable KH
//        frames (half the guard's 80), the 5 s cooldown after a use, 1.5 s after any other close; the SE "submenu" on
//        appear (GUESS: KH2's REACT appear SE not found), "decide" on use, "error" when Sora is busy.
//   detection (GUESS in LoK): every 6th update, a live Lynel 3..14 m away whose OWN motion toward Sora is faster than
//        6 m/s (closing speed from its last sample >= 80 ms old; Sora running at a standing Lynel does not count).
//   the dodge: Sora faces across the charge line (toward the Lynel + 90 deg, always the same side; INVENTED), plays the
//        Dodge Roll (no learned check / stamina cost, unlike the normal roll), and Link's incoming hits are dropped for 40
//        KH frames through the guard's drop (the exe's sora_totk_guard_set, armed at once: LoK s258).
//   gates (LoK rc_tick): only while Sora stands free on the ground (no swing / hurt / guard / roll, not in a Drive Form, not
//        Mickey, no party Limit, no Dream Weapon picker), no KH2 menu up (the magic menu, KH2's pause menu, Mickey's
//        choice), not while the Save prompt is up (the slot is the Save prompt's; LoK: one REACT.kind at a time).
// TotK side: the Lynels = the enemy list's names starting "Enemy_Lynel" (VERIFIED from the player's romfs index s323:
//   Pack/Actor/Enemy_Lynel_Junior / _Middle / _Senior / _Dark / _Boss / _Boss_Middle / _Boss_Senior / _Boss_Dark; the
//   FldObj_Figure_Enemy_Lynel_* statues are not "Enemy_" names, so never listed); positions + life from sora_totk_enemies
//   (VERIFIED s319). Whether a TotK Lynel's charge reaches 6 m/s: GUESS (LoK's BotW number, no Lynel in any test save).
//   Triangle = KH2's reaction button (Switch A with TOTK_SORA_LAYOUT on, X off: savept's sv_tri_bit), blocked from TotK
//   while the prompt is up (the combo's block chain, as the Save prompt). The roll = sora_totk_moves.h's (needs
//   TOTK_SORA_ROLL on: LoK's roll always exists; Tears' roll key off = no Dodge, logged; the drop needs the guard on).
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_; read once at the first update):
//   TOTK_SORA_REACT=0|1       the feature (REACT_DEFAULT; LoK react 1)
//   TOTK_SORA_REACTAUTO=0|1   automatic Lynel detection (1, LoK reactauto 1); 0 = only the test key
//   TOTK_SORA_REACTLOG=1      a line per Lynel closing faster than 3 m/s (LoK reactlog; its Guardian leaf part is N/A)
//   TOTK_SORA_REACTTEST=2     TEST AID (LoK live "reacttest 2"): the Dodge prompt once, at the first update Sora can take it
//                             after TOTK_SORA_REACTTEST_AT world seconds (default 0), no Lynel needed (no threat position:
//                             the roll goes straight ahead, LoK review 7); TOTK_SORA_REACTTEST_MS = the test prompt's
//                             window (default 800, LoK's; a longer one for pictures)
// Host test: tools/sora/driver/react_test.c (-DSORA_RC_HOST: the pure part only).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#ifndef REACT_DEFAULT
#define REACT_DEFAULT 1   // (s323 screens: ON after the live test-key PASS (prompt in the RC slot + Dodge Roll, go1 / go4); the Lynel trigger itself: host test only; LoK g_react 1)
#endif
#define RC_COOL_MS 5000        // INVENTED (LoK)
#define RC_CLOSE_COOL_MS 1500  // GUESS (LoK): after any close but a use (no flashing re-fire)
#define RC_WIN_DODGE_MS 800    // INVENTED (LoK)
#define RC_CHARGE_SPEED 6.0f   // m/s: the Lynel's own speed toward Sora (GUESS, LoK); the 3..14 m range is a GUESS too
#define RC_DODGE_INV_KH 40.0f  // invulnerable KH frames of the dodge (INVENTED in LoK: half the guard's 80)
#define RC_NPREV 8             // LoK REACT.prev[8]

// ---- pure part (host-tested)
static bool rc_is_lynel(const char *name) { return name && !strncmp(name, "Enemy_Lynel", 11); }
typedef struct { uint64_t actor; uint32_t id; float x, z; uint64_t ms; } RcSample;
// LoK rc_detect's sample slot: this actor's, else a free / stale (> 3 s) one; -1 = none
static int rc_slot(const RcSample *prev, uint64_t actor, uint32_t id, uint64_t now) {
    int s = -1;
    for (int j = 0; j < RC_NPREV; j++) if (prev[j].actor == actor && prev[j].id == id) s = j;
    if (s < 0) for (int j = 0; j < RC_NPREV && s < 0; j++) if (!prev[j].actor || now - prev[j].ms > 3000) s = j;
    return s;
}
// LoK (review 1): the Lynel's OWN motion toward Sora (m/s): its move since the sample along the unit vector to Sora
static float rc_closing(const RcSample *was, float x, float z, const float p[3], uint64_t now) {
    float dx = x - p[0], dz = z - p[2], d = sqrtf(dx * dx + dz * dz);
    float dt = (float)(now - was->ms) / 1000.0f;
    if (!(dt > 0)) return 0;
    float ux = d > 0.01f ? -dx / d : 0.0f, uz = d > 0.01f ? -dz / d : 0.0f;
    return ((x - was->x) * ux + (z - was->z) * uz) / dt;
}
static bool rc_is_charge(float closing, float d) { return closing > RC_CHARGE_SPEED && d > 3.0f && d < 14.0f; }
// LoK rc_run: the sidestep's facing: toward the threat + 90 deg (INVENTED); no threat position = the facing as it is
static float rc_dodge_face(float tx, float tz, const float p[3], float face) {
    float dx = tx - p[0], dz = tz - p[2];
    bool have = isfinite(tx) && isfinite(tz) && dx * dx + dz * dz > 0.01f;
    return have ? atan2f(dx, dz) + 3.14159265f * 0.5f : face;
}

#ifndef SORA_RC_HOST
// =====================================================================================================================
// The game glue (needs savept's SVP / sv_*, moves' RO / MOT_ROLL, the guard's GU, move's MV, the combo's pad + block chain)
static struct {
    bool init;
    int on, autod, log, test;
    double test_at;
    int test_ms;
    bool up;                  // the Dodge prompt is up
    uint64_t t0, until, cool; // ms (GetTickCount64)
    float tx, tz;             // the threat's position (NAN: the test key)
    uint64_t blocked;         // Triangle blocked from TotK while it is up
    unsigned frame, opens, uses, refused;
    RcSample prev[RC_NPREV];
} RC;
static uint64_t (*g_rc_prev_extra)(void);
static uint64_t rc_block_extra(void) { return (g_rc_prev_extra ? g_rc_prev_extra() : 0) | RC.blocked; }
static bool rc_busy(void) { return RC.up; }

static void react_init(void) {
    if (RC.init) return;
    RC.init = true;
    RC.on = REACT_DEFAULT, RC.autod = 1;
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_REACT")) && *e) RC.on = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_REACTAUTO")) && *e) RC.autod = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_REACTLOG")) && *e) RC.log = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_REACTTEST")) && *e) RC.test = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_REACTTEST_AT")) && *e) RC.test_at = atof(e);
    RC.test_ms = RC_WIN_DODGE_MS;
    if ((e = sora_totk_cfg("TOTK_SORA_REACTTEST_MS")) && *e) RC.test_ms = atoi(e) < 100 ? 100 : atoi(e) > 30000 ? 30000 : atoi(e);
    if (RC.test != 2) RC.test = 0;
    if (!RC.on) { LOG("[react] off (TOTK_SORA_REACT=1 = KH2's Reaction Command \"Dodge\" on a Lynel's charge, LoK react 1)"); return; }
#ifndef SORA_TOTK_NO_CAMP
    HMODULE exe = GetModuleHandleA(NULL);   // (savept's: the same exe calls; savept off = looked up here)
    if (!SVP.rc) SVP.rc = (int (*)(int, int, const TcQuad *, int))(void *)GetProcAddress(exe, "sora_hud_menu_rc");
    if (!SVP.quads) SVP.quads = (void (*)(const TcQuad *, int))(void *)GetProcAddress(exe, "sora_hud_quads");
    if (!SVP.icon) { e = sora_totk_cfg("TOTK_PROMPTS"); SVP.icon = e && !strcmp(e, "xbox") ? 43 : 42; }
    if (!SVP.seq_buf) sv_font_load();
#endif
    g_rc_prev_extra = g_combo_block_extra, g_combo_block_extra = rc_block_extra;
    g_sv_busy_hook = rc_busy;
    LOG("[react] on: Dodge on a Lynel's charge (%s detection: > %.0f m/s at 3..14 m, window %d ms, %.0f invulnerable KH frames); "
        "slot %s, font %s; roll %s, guard drop %s%s",
        RC.autod ? "automatic" : "NO automatic", RC_CHARGE_SPEED, RC_WIN_DODGE_MS, RC_DODGE_INV_KH,
        SVP.rc ? "KH2's Reaction Command slot" : "the camp-font box", sv_prompt_ok() ? "ok" : "MISSING (no prompt)",
        g_roll_on > 0 ? "on" : "OFF (TOTK_SORA_ROLL: no Dodge)", g_guard_on > 0 && GU.set ? "yes" : "no", RC.test ? "; TEST key 2" : "");
}

static void rc_close(const char *why) {
    if (!RC.up) return;
    LOG("[react] Dodge prompt closed: %s", why);
    if (strcmp(why, "used")) {   // (LoK review 2) every close but a use: a short cooldown
        uint64_t c = GetTickCount64() + RC_CLOSE_COOL_MS;
        if (c > RC.cool) RC.cool = c;
    }
    RC.up = false, RC.blocked = 0;
    sv_prompt_clear();
}
static void rc_open(float tx, float tz, const char *why) {
    uint64_t now = GetTickCount64();
    if (!sv_prompt_ok()) { LOG("[react] camp font / exe quads missing: no prompt"); RC.cool = now + RC_COOL_MS; return; }
    int win = isfinite(tx) ? RC_WIN_DODGE_MS : RC.test_ms;   // (the test key's window: TOTK_SORA_REACTTEST_MS)
    RC.up = true, RC.t0 = now, RC.until = now + (uint64_t)win, RC.tx = tx, RC.tz = tz, RC.opens++;
    RC.blocked = sv_tri_bit(kh2_layout());
    SVP.t0 = now;   // (the box's fade in, LoK REACT.t0)
    sora_sfx_event("submenu", 1.0f);   // GUESS (LoK): KH2's REACT appear SE was not found; the menu's submenu SE
    LOG("[react] Triangle prompt Dodge (%s) for %d ms, t %llu ms", why, win, (unsigned long long)now);
}
static void rc_draw(void) {
    if (sv_rcs_show("Dodge")) {   // KH2's slot over the command menu; an old box that was up is cleared once
        if (SVP.box && SVP.quads) SVP.quads(NULL, 0), SVP.box = false;
        return;
    }
    sv_box_draw_txt("Dodge");
}
// Triangle pressed during the prompt (LoK rc_run REACT_DODGE)
static void rc_run(const float p[3], bool free_) {
    if (!free_) { sora_sfx_event("error", 1.0f); LOG("[react] Triangle but Sora is busy: nothing"); RC.refused++; rc_close("busy"); return; }
    if (g_roll_on <= 0 || !mot_of(MOT_ROLL)) { sora_sfx_event("error", 1.0f); RC.refused++; rc_close("no roll motion (TOTK_SORA_ROLL off)"); return; }
    sora_sfx_event("decide", 1.0f);
    float dx = RC.tx - p[0], dz = RC.tz - p[2];
    bool have = isfinite(RC.tx) && isfinite(RC.tz) && dx * dx + dz * dz > 0.01f;
    float away = rc_dodge_face(RC.tx, RC.tz, p, S.face);   // INVENTED (LoK): across the charge line, always the +90 deg side
    S.face = away;
    if (g_move_on && MV.drove) MV.face = away;   // (Sora's own KH2 facing while the servo drives: the roll goes there)
    if (HU.on) HU.on = HU.blow = HU.landing = false;
    guard_play(MOT_ROLL);   // (sora.c play(): a cut to frame 0)
    RO.on = true, RO.after = false, RO.at = sora_totk_world_s();
    if (RO.inv < RC_DODGE_INV_KH) RO.inv = RC_DODGE_INV_KH;   // (LoK g_rc_inv: the roll's own counter, no enemy test)
    sora_totk_link_pos(RO.p0);
    g_roll_n++, MV.roll_seen = g_roll_n, MV.roll_cm = 0;   // (counted as a roll; the servo keeps the facing set above, not the stick's)
    int n = S.mot ? sora_sfx_motion(S.mot->slot, -1, 0, NULL) : 0;
    if (n > 0) g_sfx_n += (unsigned)n;
    bool drop = g_guard_on > 0 && GU.set;
    if (drop) GU.armed = true, GU.set(1);   // (LoK s258: the exe's drop set at once, not a frame late)
    RC.uses++;
    LOG("[react] DODGE: Dodge Roll motion %d, %.0f invulnerable frames, t %llu ms, threat %.1f m away, face %.0f deg, drop set %s",
        MOT_ROLL, RO.inv, (unsigned long long)GetTickCount64(), have ? sqrtf(dx * dx + dz * dz) : -1.0f, away * 57.2958f,
        drop ? "now" : "NOT (guard off / no exe drop)");
    RC.cool = GetTickCount64() + RC_COOL_MS;
    rc_close("used");
}
// LoK rc_detect: the Lynels near Sora, a few times a second
static void rc_detect(const float p[3], uint64_t now) {
    SoraTotkEnemy en[16];
    int n = sora_totk_enemies(en, 16, 20.0f);
    for (int i = 0; i < n; i++) {
        if (en[i].life <= 0 || !rc_is_lynel(en[i].name)) continue;
        float dx = en[i].pos[0] - p[0], dz = en[i].pos[2] - p[2], d = sqrtf(dx * dx + dz * dz);
        int s = rc_slot(RC.prev, en[i].actor, en[i].id, now);
        if (s < 0) continue;
        RcSample *w = &RC.prev[s];
        bool same = w->actor == en[i].actor && w->id == en[i].id;
        if (same && now - w->ms >= 80) {
            float closing = rc_closing(w, en[i].pos[0], en[i].pos[2], p, now);
            if (RC.log && closing > 3.0f) LOG("[react] %s %.1f m closing %.1f m/s", en[i].name, d, closing);
            if (!RC.up && now >= RC.cool && rc_is_charge(closing, d)) rc_open(en[i].pos[0], en[i].pos[2], "Lynel charge");
        }
        if (!same || now - w->ms >= 80) w->actor = en[i].actor, w->id = en[i].id, w->x = en[i].pos[0], w->z = en[i].pos[2], w->ms = now;
    }
}

// every world update after savept_tick (the pad latched this update). block = no free play (event, load, a menu screen,
// Sora not drawn, KH2's pause menu): the prompt goes.
static void react_tick(const float p[3], bool block) {
    react_init();
    if (!RC.on) return;
    uint64_t now = GetTickCount64();
    bool menu = (g_mg_on && (M.sub >= 0 || M.shortcut)) || camp_busy() || MKC.on || DRG.c.st != DR_OFF;
    bool free_ = S.ph == PH_GROUND && !A.special && !hurt_owns() && !guard_owns() && !roll_owns();
    bool can = !block && free_ && !fm_in_form() && !MK.active && !MK.body && !PLM.on;   // (LoK: forms, Mickey, a Limit's window)
    if (RC.up) {
        uint64_t tri = sv_tri_bit(kh2_layout());
        if (block) { rc_close("no free play"); return; }
        if (now > RC.until) { rc_close("window over"); return; }
        if (!can) { rc_close("Sora busy"); return; }
        if (menu) { rc_close("a menu opened"); return; }
        if (g_pad_ok && (g_pad.pressed & tri)) {
            g_pad.pressed &= ~tri;
            LOG("[react] Dodge: Triangle (Switch bit %d)", tri == 1 ? 0 : 2);
            rc_run(p, free_);
            return;
        }
        rc_draw();
        return;
    }
    if (!can || menu || SVP.up || now < RC.cool) return;
    if (RC.test && sora_totk_world_s() >= RC.test_at) {   // (TEST AID, LoK reacttest 2: once)
        RC.test = 0, RC.cool = 0;
        rc_open(NAN, NAN, "test key");
        if (RC.up) rc_draw();
        return;
    }
    if (RC.autod && ++RC.frame % 6 == 0) {
        rc_detect(p, now);
        if (RC.up) rc_draw();
    }
}
static void react_rest(void) {   // no world (a load)
    if (RC.up) rc_close("no world");
    memset(RC.prev, 0, sizeof RC.prev);
}
static void react_unload(void) {
    if (RC.up) rc_close("unload");
    if (RC.on) LOG("[react] unload: %u Dodge prompt(s), %u used, %u refused", RC.opens, RC.uses, RC.refused);
}
#endif   // SORA_RC_HOST
