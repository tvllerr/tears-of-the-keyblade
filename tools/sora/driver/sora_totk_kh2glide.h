// Sora in TotK (Tears of the Keyblade), s321 kh2glide: Legend of Kairi's KH2 glide on Sora's own servo (sora_totk_move.h).
// User s321: "I want gliding to feel like how it does in Legend of Kairi because we did it perfect over there."
// Ported from LoK (D:/SoraBotW/src/sw-a41 runtime/sora.c, the S32 glide port; same rules, order and log words):
//   arm    the glide button (LoK glidebtn 1: Square = the guard button g_guard_btn, B under TOTK_SORA_LAYOUT=1) PRESSED in
//          the jump ACTION (a jump, a fall, a walk-off, out of a dive; nothing special playing, base Sora or Final Form),
//          its hold keeps it armed (:9505-9509); the glide starts once the arc is past its apex (S.air >= S.apex: a fall's
//          arc has apex 0 = at once) and the floor is further below than GlideStartHeight (glide_start :7611)
//   act    ACTION 17 hover (started with the stick neutral: brakes what he came in with, 0.9 a physics step) / 18 glide
//          (GlideSpeed along his facing, eased by GlideAcceleration; turn = GlideTurnSpeed); a stick push turns hover into
//          glide for good (:9647-9659); motions 208 hover, 205 glide, 206 / 207 banks (the stick > acos 0.98 off his facing)
//   sink   (h - GlideFallHeight) * GlideFallRatio, at most GlideFallMax cm a KH frame; h = the floor under him by the
//          exe's ray (LoK floor_under: a hit = h, no hit = GLIDE_FLOOR_FAR 1000 cm once a hit was seen, else the last ground)
//   end    the button let go, the floor nearer than GlideEndHeight, or the stamina out -> Fall (16-frame blend), arc of
//          height 0 with the horizontal velocity kept (glide_end :7629); a swing / cast in the air ends it too (LoK: the
//          air swing's own arc; Tears' air swings keep the servo's arc, so a fall from here)
//   land   the sink stopped GLIDE_LAND_FRAMES updates in a row (section 1 :9240) -> Land (16-frame blend)
//   stamina  LoK glidestam 1: BotW's paraglider rate (EnergyGlide 28 a second after a 1 s NoEnergyTime grace), paid
//          through TotK's own stamina (exe sora_totk_stamina_pay, as the roll); no glide with the stamina out (glidestam_ok),
//          out mid-glide = the glide ends; the recovery wait is held while it pays (BotW's delta path, LoK mode 1)
//   level  LoK g_glide_lv (3, TOTK_SORA_GLIDE_LV), Final Form's own Glide level = its fmlv Growth byte (DV.growth) but
//          never below base Sora's (glide_lv_now; TOTK_SORA_FGLIDE_LV pins it); fmab row = level - 1
//   climb  (LoK gclimb / glideclimb 1, :9104-9190) a glide stopped against a wall (6 updates under a third of its move) or
//          an upright wall ray 1.1 m ahead at chest height 2 updates running = the climb try: Link gets the pad (TotK
//          grabs the wall), the servo's climb try path. (s324 polish F12) LoK glideclimb 2 (TOTK_SORA_GLIDECLIMB=2): X pulses
//          into a wall-ray try, a grab ends it, a stray paraglider closed (B tap): sora_totk_gclimb.h; key GLIDECLIMB_DEFAULT
//          2 = LoK's (1 = the try only, as before s324; 0 = LoK's old rule, no wall ray). LoK 1's stick INTO the wall: not ported.
//          MEASURED s324 (gc2 / gc3): TotK's own fall grabs the wall 0.07-0.1 s into the try with no press (verb 33 -> 70)
// KH2 numbers: params fmab.json (params_bake.py: 03system.bin pref fmab, the same 5 rows as LoK's compiled
// KH_GLIDE_ROWS; host test kh2glide_test.c checks both). No KH2 number is compiled in but the exe fact HOVER_BRAKE 0.9.
// TotK's paraglider: never opened while this runs (X + the glide button are Sora's in the air while the servo drives);
// Link's own states (the body TotK's: an R1 dive, a climb, a hurt reaction) keep TotK's buttons, as LoK keeps BotW's.
//   no fall damage  LoK drops ALL of BotW's fall damage in Sora mode (sw-a41 linkpos.c fall_gather_hook: "KH2 has no fall
//          damage"); Tears keeps TotK's (skydive / diveease reports), and TotK counts the whole height since Link left the
//          ground, so a KH2 glide's landing 40 m lower killed Link (run g1: verb 175 InterruptFallDamage, 16 -> 0). Here
//          (TOTK_SORA_KH2GLIDE_NOFALL, default 1) the exe's hit drop (sora_totk_guard_set, the roll's i-frame path) is armed
//          while the glide is within NOFALL_H of the floor and NOFALL_UPDATES after it lands / ends there / hands the
//          body to TotK (a climb try): only the glide's own touch-down, NOT LoK's general rule (that = an exe change: a question)
// (s322 updraft) LoK's updraft columns + fire updrafts: sora_totk_updraft.h (TotK's AscendingCurrent table + pots on fire).
// Key TOTK_SORA_KH2GLIDE (default KH2GLIDE_DEFAULT): 1 = this (needs TOTK_SORA_MOVE + TOTK_SORA_GLIDE), 0 = the s320
// paraglider path of sora_totk_moves.h exactly. TOTK_SORA_KH2GLIDE_LOG=0|1|2 (1: start / end / land / stamina lines,
// 2: + a line every 0.25 s while gliding with the asked and measured velocity).
#pragma once

#ifndef KH2GLIDE_DEFAULT
#define KH2GLIDE_DEFAULT 1   // (ON: the user asked for it, s321; kh2glide helper live PASS on tk_dl_rito, S321_HELPER_KH2GLIDE.md)
#endif
#define KH2G_NROW 5
#include "sora_totk_gclimb.h"   // (s324 polish F12: LoK glideclimb 2's pure part, host test gclimb_test.c)
#ifndef GLIDECLIMB_DEFAULT
#define GLIDECLIMB_DEFAULT 2   // (s324 polish: LoK g_glideclimb 2 after the live runs sb/s324/polish/runs gc2 (a grab ends the try,
                               // no X after it) + gc4 (X pulses reach TotK: Land -> Jump at the wall); 1 = the try only, as before)
#endif
static int g_glideclimb = GLIDECLIMB_DEFAULT;
#define NOFALL_H 300.0f        // cm above the floor: the drop is armed this near (GUESS: 2.5 updates of the 2 cm/f LV1 sink x 60)
#define NOFALL_UPDATES 15      // updates after the touch-down / the hand-over (GUESS: TotK's damage comes in the same few)
static int g_kh2g_nofall = 1;
static int g_kh2glide = KH2GLIDE_DEFAULT, g_kh2g_log = 1, g_glide_lv = 3, g_fglide_lv = 0, g_glidestam = 1;
static struct {
    MvkGlideRow row[KH2G_NROW];
    int nrow;
    stam_read_fn read;
    stam_pay_fn pay;
    bool armed, pressed;     // LoK S.glide_armed; the button pressed in this jump ACTION (the layout-off dodge wait)
    int stuck;               // LoK g_glide_stuck
    int want;                // this update's glide motion (pick_motion reads it), -1 = not gliding
    int hsrc;                // the source of the last height (0 last ground, 1 ray, 2 ray miss)
    bool ray_works;          // a floor ray hit once (else a miss may be a refused cast)
    float h;                 // last height above the floor (cm)
    float p0[3];             // where the glide started (log)
    double t0, said, gs_t0;  // world s of the start, of the last LOG=2 line, of the stamina's start
    bool gs_on, gs_out, gs_told;
    float gs_paid, gs_start;
    int gpush, wray_n;       // (gclimb) stopped glide updates, wall-ray updates in a row
    unsigned starts, ends, lands, refused, climbs, nofall_drops;
    unsigned safe_until, inv_seen;   // (nofall) sora_totk_updates() the drop stays armed until; the guard's swallow count
    GclState gcl;                    // (s324 polish F12) LoK glideclimb 2: this try's X pulses / watch / close
    void (*inject)(uint64_t, int);   // (F12) sora_totk_inject (NULL: an older exe, glideclimb 2 -> 1)
    unsigned gcl_x, gcl_grabs, gcl_closes;   // (F12) X updates sent, grabs that ended a try, paraglider closes
    bool safe_said;
} KH2G = {.want = -1};
static const char *const KH2G_SRC[] = {"last ground", "ray", "ray miss"};

static bool kh2g_on(void) { return g_kh2glide > 0 && g_move_on; }   // (needs the servo: TOTK_SORA_MOVE)
static bool kh2g_act(int a) { return a == MVK_GLIDE_HOVER || a == MVK_GLIDE; }
#include "sora_totk_updraft.h"   // (s322 updraft: TotK's updrafts lift the glide as LoK's, TOTK_SORA_UPDRAFT)
// sora_totk_moves.h pick_motion's PH_GLIDE: the KH2 glide's motion, -1 = none (moves.h's own pick)
static int kh2g_motion(void) { return kh2g_on() && MV.drove && kh2g_act(MV.act) ? KH2G.want : -1; }
// LoK fm_glide_ok: base Sora, or Final Form (KH2: Final's growth ability is Glide); no guest body (Mickey's, GUESS proxy:
// his own movement row is in force)
static bool kh2g_form_ok(void) {
    if (g_mv_body_hook && g_mv_body_hook()) return false;
    return !fm_in_form() || (FM.st == FM_FORM && FM.form == FORM_FINAL);
}
// LoK glide_lv_now
static int kh2g_lv(void) {
    int lv = g_glide_lv;
    if (FM.st == FM_FORM && FM.form == FORM_FINAL) {
        int lf = ff_lv(), g = lf >= 1 && lf <= FL_MAX_LV ? DV.growth[FORM_FINAL][lf] : 0;
        lv = g_fglide_lv > 0 ? g_fglide_lv : g > g_glide_lv ? g : g_glide_lv;
    }
    lv = lv < 1 ? 1 : lv > 5 ? 5 : lv;
    return lv > KH2G.nrow ? KH2G.nrow : lv;
}
static const MvkGlideRow *kh2g_row(void) { return &KH2G.row[kh2g_lv() - 1]; }

// LoK height_above_floor (floor_under + the s32 rule): cm above the floor under p
static float kh2g_height(const float p[3], float z_up) {
    if (MX.ray) {
        float a[3] = {p[0], p[1] + 0.5f, p[2]}, b[3] = {p[0], p[1] - 40.0f, p[2]}, h[3] = {0}, n[3] = {0};
        if (MX.ray(a, b, h, n) == 1) {
            KH2G.ray_works = true, KH2G.hsrc = 1;
            float d = z_up - h[1] * 100;
            return KH2G.h = d < 0 ? 0 : d;
        }
        if (KH2G.ray_works) return KH2G.hsrc = 2, KH2G.h = MVK_GLIDE_FLOOR_FAR;
    }
    KH2G.hsrc = 0;
    float d = z_up - MV.ground_z;
    return KH2G.h = d < 0 ? MVK_GLIDE_FLOOR_FAR : d;
}

static bool kh2g_stam(SoraTotkStamina *s) { return KH2G.read && KH2G.read(s) == 1; }
// LoK glidestam_ok: false = no glide, stamina out (logged once per refusal run)
static bool kh2g_stam_ok(void) {
    SoraTotkStamina s;
    if (!g_glidestam || !kh2g_stam(&s) || !moves_stam_empty(s.cur, s.extra, s.flags)) return KH2G.gs_told = false, true;
    if (!KH2G.gs_told) LOG("[sora] glidestam: no glide, stamina out (%.1f + extra %.1f, flags %#x)", s.cur, s.extra, s.flags), KH2G.gs_told = true;
    KH2G.refused++;
    return false;
}
// LoK glidestam_tick: pays this update's glide; true = the stamina is out (the glide ends)
static bool kh2g_stam_tick(float kh, double t) {
    bool gl = MV.drove && kh2g_act(MV.act);
    SoraTotkStamina s;
    bool have = gl && g_glidestam && kh2g_stam(&s);
    if (!have) {
        if (KH2G.gs_on && g_kh2g_log)
            LOG("[sora] glidestam off: paid %.1f in %.2f s, stamina %.1f -> %.1f", KH2G.gs_paid, t - KH2G.gs_t0, KH2G.gs_start, kh2g_stam(&s) ? s.cur : -1);
        KH2G.gs_on = KH2G.gs_out = false;
        return false;
    }
    if (!KH2G.gs_on) {
        KH2G.gs_on = true, KH2G.gs_out = false, KH2G.gs_paid = 0, KH2G.gs_start = s.cur, KH2G.gs_t0 = t;
        if (g_kh2g_log) LOG("[sora] glidestam on: stamina %.1f + extra %.1f, flags %#x (TotK's stamina, %s)", s.cur, s.extra, s.flags, KH2G.pay ? "paid" : "NO exe pay: free");
    }
    float dt = kh / MVK_FPS, in = (float)(t - KH2G.gs_t0) - dt, cost = mvk_glide_stam(in < 0 ? 0 : in, dt);
    if (cost > 0 && KH2G.pay && !moves_stam_empty(s.cur, s.extra, s.flags)) KH2G.gs_paid += KH2G.pay(cost, ROLL_WAIT);
    bool out = kh2g_stam(&s) && moves_stam_empty(s.cur, s.extra, s.flags);
    if (out && !KH2G.gs_out)
        LOG("[sora] glidestam out after %.1f paid in %.2f s (stamina %.1f extra %.1f flags %#x): glide ends", KH2G.gs_paid, t - KH2G.gs_t0, s.cur, s.extra, s.flags);
    KH2G.gs_out = out;
    return out;
}

static void kh2g_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_KH2GLIDE")) && *e) g_kh2glide = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_KH2GLIDE_LOG")) && *e) g_kh2g_log = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_GLIDE_LV")) && *e) g_glide_lv = atoi(e) < 1 ? 1 : atoi(e) > 5 ? 5 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_FGLIDE_LV")) && *e) g_fglide_lv = atoi(e) < 0 ? 0 : atoi(e) > 5 ? 5 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_GLIDESTAM")) && *e) g_glidestam = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_KH2GLIDE_NOFALL")) && *e) g_kh2g_nofall = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_GLIDECLIMB")) && *e) g_glideclimb = atoi(e) < 0 ? 0 : atoi(e) > 2 ? 2 : atoi(e);   // (s324 polish F12, LoK glideclimb)
    if (!kh2g_on()) { LOG("[sora] KH2 glide off (TOTK_SORA_KH2GLIDE=0): the glide opens TotK's paraglider (s320)"); return; }
    if (g_glide2_on <= 0) { LOG("[sora] KH2 glide off: the glide is off (TOTK_SORA_GLIDE)"); g_kh2glide = 0; return; }
    if (!mot_of(205)) { LOG("[sora] KH2 glide off: no glide motion (slot 822)"); g_kh2glide = 0; return; }
    PjTab tb;
    char why[240] = "";
    if (pj_load_table(DV.dir, "fmab.json", &tb, why, sizeof why)) {
        static const char *const C[8] = {"GlideSpeed", "GlideAcceleration", "GlideFallRatio", "GlideFallHeight", "GlideFallMax",
                                         "GlideStartHeight", "GlideEndHeight", "GlideTurnSpeed"};
        int c[8], ok = 1;
        for (int k = 0; k < 8; k++) ok &= (c[k] = pj_col(&tb, C[k])) >= 0;
        for (int r = 0; ok && r < tb.nrow && r < KH2G_NROW; r++) {
            float v[8];
            for (int k = 0; k < 8; k++) {
                double d = pj_at(&tb, r, c[k]);
                if (isnan(d)) ok = 0;
                v[k] = (float)d;
            }
            if (!ok) break;
            KH2G.row[r] = (MvkGlideRow){v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7]}, KH2G.nrow = r + 1;
        }
        pj_free(&tb);
        if (!ok && !*why) snprintf(why, sizeof why, "a Glide column missing");
    }
    if (!KH2G.nrow) { LOG("[sora] KH2 glide OFF: %s/fmab.json not read (%s; TOTK_SORA_PARAMS_DIR): the glide opens TotK's paraglider", DV.dir, why); g_kh2glide = 0; return; }
    HMODULE exe = GetModuleHandleA(NULL);
    KH2G.read = (stam_read_fn)(void *)GetProcAddress(exe, "sora_totk_stamina");
    KH2G.pay = (stam_pay_fn)(void *)GetProcAddress(exe, "sora_totk_stamina_pay");
    KH2G.inject = (void (*)(uint64_t, int))(void *)GetProcAddress(exe, "sora_totk_inject");   // (s324 polish F12)
    if (g_glideclimb >= 2 && !KH2G.inject) LOG("[sora] glide climb 2: exe has no sora_totk_inject: no X pulses (glideclimb 1)"), g_glideclimb = 1;
    LOG("[sora] glide climb %d (TOTK_SORA_GLIDECLIMB, LoK glideclimb 2): %s", g_glideclimb, g_glideclimb >= 2 ? "wall-ray try + X pulses after 8 presents, a grab ends it, a stray paraglider closed" :
        g_glideclimb == 1 ? "the stopped glide or a wall ray starts the try (Link gets the pad), no presses" : "only a stopped glide starts the try (no wall ray)");
    const MvkGlideRow *r = &KH2G.row[(g_glide_lv <= KH2G.nrow ? g_glide_lv : KH2G.nrow) - 1];
    LOG("[sora] KH2 glide ON (LoK's): %s pressed in the air + held past the apex; LV%d (fmab: speed %.0f accel %.2f sink (h - %.0f) x %.3f max %.1f cm/f, "
        "start %.0f end %.0f cm, turn %.4f), %d fmab rows; stamina %s; floor ray %s; touch-down fall damage %s; log %d",
        g_guard_btn_name, kh2g_lv(), r->speed, r->accel, r->fall_height, r->fall_ratio, r->fall_max, r->start_height, r->end_height, r->turn, KH2G.nrow,
        !g_glidestam ? "off (TOTK_SORA_GLIDESTAM=0)" : KH2G.read && KH2G.pay ? "28 a second after 1 s (TotK's wheel)" : "MISSING (free)",
        MX.ray ? "yes" : "NO (old exe: the last ground)",
        g_nofall_live ? "none (s322 nofall, LoK's)" : !g_kh2g_nofall ? "TotK's (TOTK_SORA_KH2GLIDE_NOFALL=0)" : g_guard_on > 0 && GU.set ? "dropped (the exe's hit drop)" : "TotK's (no guard / exe drop)", g_kh2g_log);
    ud_init();   // (s322 updraft)
}

// (nofall) arm the exe's hit drop for the glide's touch-down (LoK: no fall damage); every update from move_tick's top
static void kh2g_nofall(bool low) {
    if (g_nofall_live) return;   // (s322 nofall: LoK's general fall-damage drop is live; this touch-down drop drops ANY hit)
    if (!kh2g_on() || !g_kh2g_nofall || g_guard_on <= 0 || !GU.set) return;
    unsigned now = sora_totk_updates();
    if (g_guard_inv_n != KH2G.inv_seen) {   // (sora_totk_guard.h guard_block: a hit swallowed outside the guard's window)
        if (KH2G.safe_said) KH2G.nofall_drops++, LOG("[sora] glide touch-down: a hit on Link dropped (TotK's fall damage, LoK: none) at world %.2f s (#%u)", sora_totk_world_s(), KH2G.nofall_drops);
        KH2G.inv_seen = g_guard_inv_n;
    }
    bool on = low || now < KH2G.safe_until;
    if (on && !KH2G.safe_said && g_kh2g_log) LOG("[sora] glide touch-down: fall damage drop armed (%s) at world %.2f s", low ? "near the floor" : "landed / handed over", sora_totk_world_s());
    KH2G.safe_said = on;
    if (!on) return;
    GU.armed = true;   // (the refund's reason in guard_hit_tick when the exe does not drop)
    GU.set(1);
}
static void kh2g_safe(void) { KH2G.safe_until = sora_totk_updates() + NOFALL_UPDATES, kh2g_nofall(false); }

// the servo let go (move_off): no glide across it
static void kh2g_rest(void) {
    if (kh2g_act(MV.act)) kh2g_safe();   // (a climb try / a hand-over mid-glide: TotK's touch-down follows)
    KH2G.armed = KH2G.pressed = false, KH2G.stuck = 0, KH2G.want = -1, KH2G.gpush = KH2G.wray_n = 0;
    if (kh2g_act(MV.act) && g_kh2g_log) LOG("[sora] glide over: the body went back to TotK");
    if (kh2g_act(MV.act)) ud_glide_over();   // (s322 updraft)
    if (KH2G.gs_on && g_kh2g_log) LOG("[sora] glidestam off: paid %.1f in %.2f s (the body went back to TotK)", KH2G.gs_paid, sora_totk_world_s() - KH2G.gs_t0);
    KH2G.gs_on = KH2G.gs_out = false;
}

// LoK glide_start
static bool kh2g_start(const float p[3], float z_up, float sspeed, double t) {
    if (MV.act != MV_JUMP || A.special || !kh2g_form_ok()) return false;
    const MvkGlideRow *r = kh2g_row();
    if (!mvk_glide_can_start(r, kh2g_height(p, z_up))) return false;
    if (!kh2g_stam_ok()) return false;
    MV.act = sspeed > 0 ? MVK_GLIDE : MVK_GLIDE_HOVER;   // (_switch: vel kept, base untouched)
    MV.req_set = false, MV.ceiling = false, MV.jump_held = MV.jump_released = false, KH2G.armed = false, KH2G.stuck = 0;
    KH2G.want = sspeed > 0 ? 205 : 208, KH2G.t0 = t, KH2G.said = t, KH2G.gpush = KH2G.wray_n = 0, KH2G.starts++;
    memcpy(KH2G.p0, p, sizeof KH2G.p0);
    change_motion(KH2G.want, GLIDE_BLEND);   // (the first glide pose blends from Fall)
    ud_glide_start();   // (s322 updraft)
    LOG("[sora] glide start LV%d%s (%s) at %.3f %.3f %.3f h %.1f (%s), speed in %.1f cm/f, world %.2f s", kh2g_lv(), FM.st == FM_FORM && FM.form == FORM_FINAL ? " (Final)" : "",
        MV.act == MVK_GLIDE ? "glide" : "hover", p[0], p[1], p[2], KH2G.h, KH2G_SRC[KH2G.hsrc], hypotf(MV.vel[0], MV.vel[1]), t);
    return true;
}
// LoK glide_end: false = it goes on
static bool kh2g_end(const float p[3], float z_up, bool held, bool out, double t) {
    float h = kh2g_height(p, z_up);
    if (!mvk_glide_ends(kh2g_row(), held && !out, h)) return false;
    KH2G.ends++;
    LOG("[sora] glide end (%s) at %.3f %.3f %.3f after %.1f KH frames (%.2f s, %.1f m across, %.1f m down), h %.1f (%s)", held && !out ? "floor" : out ? "stamina out" : "B let go",
        p[0], p[1], p[2], MV.air, t - KH2G.t0, hypotf(p[0] - KH2G.p0[0], p[2] - KH2G.p0[2]), KH2G.p0[1] - p[1], h, KH2G_SRC[KH2G.hsrc]);
    mv_fall_start(0, z_up);   // (ACTION_JUMP, horizontal velocity kept; the turn speed back to prty's)
    MV.fall_motion = true, KH2G.want = -1;
    ud_glide_over();   // (s322 updraft)
    if (h < NOFALL_H) kh2g_safe();   // (nofall: an end near the floor = the touch-down follows in a few updates)
    change_motion(MOT_FALL, GLIDE_BLEND);   // (16-frame blend into Fall from the last glide pose)
    return true;
}

// move_tick step 1 (LoK section 1): the glide's sink was stopped GLIDE_LAND_FRAMES updates in a row = landed
static void kh2g_land_check(const float p[3], float z_up, double t) {
    if (!kh2g_act(MV.act) || !(MV.req < -0.05f)) return;
    float got = z_up - MV.prev_z;
    if (got > MV.req * MV_LAND_GOT) {
        if (++KH2G.stuck >= MVK_GLIDE_LAND_FRAMES) {
            LOG("[sora] glide land at %.3f %.3f %.3f after %.1f KH frames (%.2f s, %.1f m across, %.1f m down)", p[0], p[1], p[2], MV.air, t - KH2G.t0,
                hypotf(p[0] - KH2G.p0[0], p[2] - KH2G.p0[2]), KH2G.p0[1] - p[1]);
            MV.act = MV_IDLE, MV.req_set = false, MV.ground_z = z_up, MV.ground_move = 0, MV.fall_motion = false, KH2G.stuck = 0, KH2G.want = -1;
            MV.lands++, KH2G.lands++;
            change_motion(MOT_LAND, GLIDE_BLEND);   // (the Land blends in from the glide pose too)
            ud_glide_over();   // (s322 updraft)
            kh2g_safe();
        }
    } else KH2G.stuck = 0;
}

// move_tick step 3 (LoK presses, glidebtn 1): arm on the press in the jump ACTION, start past the apex
static void kh2g_press(const float p[3], float z_up, float sspeed, double t) {
    if (!kh2g_on()) return;
    bool held = g_pad_ok && (g_pad.held & g_guard_btn);
    if (g_pad_ok && (g_pad.pressed & g_guard_btn) && MV.act == MV_JUMP && MV.takeoff <= 0 && !A.special && kh2g_form_ok()) KH2G.pressed = true;
    if (!held || MV.act != MV_JUMP) KH2G.pressed = KH2G.armed = false;
    // (layout off: the glide shares X with the jump; LoK glidebtn 0 judges the Aerial Dodge's tap first, bd_glide_wait)
    if (KH2G.pressed && !KH2G.armed && !(g_glide_wait_hook && g_glide_wait_hook())) KH2G.armed = true;
    if (KH2G.armed && MV.air >= MV.apex) kh2g_start(p, z_up, sspeed, t);
}

// move_tick step 4 (LoK section 4): stamina, hover / glide / banks, the end; a swing / cast ends it (Tears: a fall)
static void kh2g_tick4(const float p[3], float z_up, float sspeed, const float sdir[2], double t, float kh) {
    bool out = kh2g_stam_tick(kh, t);
    ud_test_tick(p, t);   // (s322 updraft: TEST AID, off by default)
    if (!kh2g_act(MV.act)) return;
    if (A.special) {
        LOG("[sora] glide end (a swing / cast, motion %d) at %.3f %.3f %.3f after %.2f s", S.motion, p[0], p[1], p[2], t - KH2G.t0);
        KH2G.ends++, KH2G.want = -1;
        mv_fall_start(0, z_up), MV.fall_motion = true;
        ud_glide_over();   // (s322 updraft)
        return;
    }
    bool held = g_pad_ok && (g_pad.held & g_guard_btn);
    KH2G.want = mvk_glide_pick(&MV.act, sspeed, sdir, MV.face);
    kh2g_end(p, z_up, held, out, t);
}

// (LoK gclimb / glideclimb 1) the glide against a wall: the climb try (Link gets the pad). mv = the body's horizontal move
// this update (m), dt_kh = KH frames; MV.vel = last update's glide step
static void kh2g_climb(const float p[3], float mv, float kh, double t) {
    if (!kh2g_act(MV.act) || MV.act != MVK_GLIDE || A.special || !kh2g_form_ok() || t < MV.cool_until) { KH2G.gpush = KH2G.wray_n = 0; return; }
    float gwant = hypotf(MV.vel[0], MV.vel[1]) * kh * 0.01f;
    KH2G.gpush = gwant > 0.02f && mv < gwant / 3 ? KH2G.gpush + 1 : 0;
    bool wray = false;
    float wd = 0;
    if (MX.ray && g_glideclimb >= 1) {   // (chest height, 1.1 m along the glide: an upright wall facing him; LoK glideclimb 0 = none)
        float vl = hypotf(MV.vel[0], MV.vel[1]), dx = vl > 0.01f ? MV.vel[0] / vl : sinf(MV.face), dz = vl > 0.01f ? MV.vel[1] / vl : cosf(MV.face);
        float a[3] = {p[0], p[1] + 0.9f, p[2]}, b[3] = {a[0] + dx * 1.1f, a[1], a[2] + dz * 1.1f}, h[3] = {0}, n[3] = {0};
        if (MX.ray(a, b, h, n) == 1 && fabsf(n[1]) < 0.5f && n[0] * dx + n[2] * dz < -0.5f) wray = true, wd = hypotf(h[0] - a[0], h[2] - a[2]);
    }
    KH2G.wray_n = wray ? KH2G.wray_n + 1 : 0;
    if (KH2G.gpush >= 6 || KH2G.wray_n >= 2) {
        bool by_ray = KH2G.wray_n >= 2;
        MV.climb_until = t + MV_CLIMB_TRY / 60.0, MV.cool_until = t + (MV_CLIMB_TRY + MV_CLIMB_COOL) / 60.0, MV.tries++, KH2G.climbs++;
        LOG("[sora] glide climb try at %.3f %.3f %.3f (%s; moved %.3f of %.3f m): Link gets the pad%s", p[0], p[1], p[2], by_ray ? "wall ray" : "stopped", mv, gwant,
            by_ray ? "" : "");
        gcl_start(&KH2G.gcl, g_glideclimb, by_ray, t, MV.climb_until);   // (s324 polish F12, LoK :9053)
        if (by_ray && KH2G.gcl.pulse) LOG("[sora] glide->climb hand-over: wall %.2f m ahead, X pulses after %d presents (glideclimb %d)", wd, GCL_X_AFTER, g_glideclimb);
        else if (by_ray) LOG("[sora] glide->climb hand-over: wall %.2f m ahead", wd);
        KH2G.gpush = KH2G.wray_n = 0;
    }
}

// (s324 polish F12, LoK glideclimb 2: pad_tap :2486-2499 + the watch :8695-8705) once per update from move_tick's top, v =
// Link's verb, wf = the world flags: the try's X pulses, a grab ends the try, a stray paraglider closed with TotK's close
// tap (g_glide_close, sora_totk_moves.h: B, GUESS as there). glideclimb < 2 = nothing (exactly as before s324)
static void kh2g_gcl_tick(int v, unsigned wf, double t) {
    if (g_glideclimb < 2 || !KH2G.inject || !kh2g_on()) return;
    int ph = verb_phase(v);
    int o = gcl_step(&KH2G.gcl, t, ph == PH_CLIMB, ph == PH_GLIDE, (wf & 4) != 0);
    if (o & GCL_GRAB_END) MV.climb_until = t, KH2G.gcl_grabs++,
        LOG("[sora] glide->climb: Link grabbed (verb %d %s), try over: the pad is the player's (#%u)", v, verb_name(v), KH2G.gcl_grabs);
    else if (o & GCL_WATCH_GRAB) LOG("[sora] glide->climb: grabbed (verb %d %s)", v, verb_name(v));
    if (o & GCL_B_START) KH2G.gcl_closes++, LOG("[sora] glide->climb: no wall grab, closing TotK's paraglider (verb %d %s, %s tap, #%u)", v, verb_name(v), g_glide_close_name, KH2G.gcl_closes);
    if (o & (GCL_X | GCL_B)) {
        if ((o & GCL_X) && !KH2G.gcl_x++) LOG("[sora] glide->climb: first X pulse (verb %d %s) at world %.2f s", v, verb_name(v), t);
        KH2G.inject((o & GCL_X ? PAD_X : 0) | (o & GCL_B ? g_glide_close : 0), 2);   // (2 reads: one update; the next update renews or lets go)
    }
}

// move_tick step 5 (LoK section 5): the glide's move (cm) and sink; dz out
static void kh2g_physics(const float p[3], float z_up, float ratio, float kh, float move[2], float *dz, double t) {
    MV.air += kh;
    const MvkGlideRow *r = kh2g_row();
    float h = kh2g_height(p, z_up), sink = mvk_glide_sink(r, h);
    mvk_glide_vel(r, MV.act == MVK_GLIDE_HOVER, MV.face, ratio, MV.vel);
    move[0] = MV.vel[0] * kh, move[1] = MV.vel[1] * kh;
    *dz = -sink * kh;
    ud_glide(p, kh, move, dz, t);   // (s322 updraft: LoK section 5, inside an updraft column / above a fire: its push on top)
    MV.req = *dz, MV.req_set = false, MV.prev_z = z_up;   // (no landing check of the arc while gliding; kh2g_land_check's)
    if (z_up > MV.peak) MV.peak = z_up;
    MV.speed = 0;
    if (g_kh2g_log >= 2 && t - KH2G.said >= 0.25) {
        static float lp[3];
        static double lt = -1;
        float bv[3] = {0};
        int hv = MX.get_vel(bv);
        KH2G.said = t;
        LOG("[sora] glide t %.2f LV%d %s h %.1f (%s) sink %.3f cm/f vel %.3f cm/f (%.2f m/s) face %.1f ask v %.2f %.2f %.2f body v%s %.2f %.2f %.2f meas %.2f m/s",
            t, kh2g_lv(), MV.act == MVK_GLIDE ? "glide" : "hover", h, KH2G_SRC[KH2G.hsrc], sink, hypotf(MV.vel[0], MV.vel[1]), hypotf(MV.vel[0], MV.vel[1]) * MVK_FPS / 100,
            MV.face * 180 / PI, mvk_ms(move[0], kh), mvk_ms(*dz, kh), mvk_ms(move[1], kh), hv == 1 ? "" : "(none)", bv[0], bv[1], bv[2],
            lt >= 0 && t > lt ? hypotf(p[0] - lp[0], p[2] - lp[2]) / (float)(t - lt) : 0);
        memcpy(lp, p, sizeof lp), lt = t;
    }
}
