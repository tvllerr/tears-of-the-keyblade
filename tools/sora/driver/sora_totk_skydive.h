// Sora in TotK (Tears of the Keyblade), s321 skydive: the user's own rule for TotK's skydive (BotW has none, so Legend of
// Kairi has none: NOT a LoK port). User s321: "keep Sora's KH2 fall pose and normal fall speed, but if I press a button I
// can enter diving" (Link's fast head-first dive); button = HOLD R1 (Switch R, TotK's own dive button); let go = back to
// Sora's KH2 fall. Included by sora_totk_move.h after its MV / MVP state (game part), or alone with SKYDIVE_HOST (the pure
// part; host test skydive_test.c).
//
// Key TOTK_SORA_SKYDIVE (default SKYDIVE_DEFAULT):
//   0 = s321 review F4 exactly: TotK's verbs 19 AirDive / 20 GuideDive hand the body to Link ("Link's dive"), Sora plays
//       his KH2 fall motion over it, R stays Sora's (kbthrow's block)
//   1 = a long fall stays Sora's: the servo keeps driving (KH2's G, FallMax, air control) with his KH2 Fall, through
//       19 / 20 too (MEASURED s321: a servo fall of 64 m stays TotK verb 33 Fall, TotK never started its skydive);
//       R1 HELD in the air (a fall: the servo's arc past the apex / a walk-off, or Link's Fall / dive verbs; Sora free:
//       no throw chain, swing / magic / Limit / item (A.special), hurt, guard, roll; free play, not in a menu) = the
//       body goes to TotK ("Sora dives (R1)"), R reaches Link: TotK's dive (verb 5 "Glide" at once, its prompt
//       "Accelerate (Hold) R", -60 m/s in 0.6 s, its steering), Sora copies Link's pose through the mimic (class "dive",
//       verbs 5 / 19 / 20, the mimic's own blend in / out). sora_totk.c verb_phase: verb 5 = a fall while the key is on
//       (it was taken for a paraglider: moves.h then tapped B into TotK's dive); the paraglider is verb 94 (MEASURED).
//       R is never blocked in the air (sora_input_win.c keeps a button blocked at its press blocked until let go).
//       R1 let go in the air = the servo takes the body back at KH2's fall cap straight away (no stop in mid-air);
//       landing, the paraglider (X: TotK's own while Link has the body), water and fall damage stay TotK's as before.
// TOTK_SORA_SKYDIVE_EASE=<s> (s321 diveease, user's pick; default SKYDIVE_EASE_DEFAULT 0.5): R1 let go = the KH2 fall's
//   speed eases from the body's measured dive speed down to FallMax over <s> s (skd_ease_cap), horizontal air control as
//   the KH2 fall; 0 = s321 skydive's instant snap to FallMax.
// TOTK_SORA_SKYDIVE_GLIDE (s322 nofall, user s322; default SKYDIVE_GLIDE_DEFAULT 1): R1 held mid KH2 glide / hover
//   (sora_totk_kh2glide.h) counts as in the air: R is not blocked, the glide ends (move_off -> kh2g_rest) and TotK's dive
//   starts as from a fall; 0 = s321 (the glide button let go first).
// TOTK_SORA_SKYDIVE_LOG=0|1|2 (default 1: a line per dive start / end + the ease's start / end; 2 = + a line every
//   0.25 s in the air and one per update of the ease).
// TEST AID TOTK_SORA_SKYDIVE_SCAN=<m>: once, 45 driving updates in, the floor along 16 headings every 5 m out to <m>
// (ray from +40 m to -600 m vs the feet), to find a long fall without a teleport.
#pragma once
#include <stdbool.h>

// ================================================================== the pure part (host test: skydive_test.c)
// TotK 1.4.3 verbs of a dive (main+0x36370b8 names): 5 "Glide" = the R dive (MEASURED s321 r1: R in a Fall -> verb 5 at
// once, then -31 m/s; not the paraglider), 19 AirDive / 20 GuideDive (GUESS: the skydive without R / a Skyview launch;
// never seen in s321's runs: the servo's fall at FallMax never got one)
static bool skd_verb(int v) { return v == 5 || v == 19 || v == 20; }
// the dive is wanted: the key, R1 held, Sora free, and in the air (a dive verb of Link's, or a fall)
static bool skd_want(bool key, bool r1, bool busy, bool dive_verb, bool falling) { return key && r1 && !busy && (dive_verb || falling); }
// (s322 nofall, user s322: "R1 mid-glide ends the glide and starts the dive") in the air for the dive: while the servo
// drives, its fall (the arc past the apex / a walk-off) or, with glide on, Sora's KH2 glide / hover (sora_totk_kh2glide.h
// acts MVK_GLIDE / MVK_GLIDE_HOVER); while Link has the body, his Fall verbs (link_fall)
static bool skd_falling(bool drove, bool jump_fall, bool gliding, bool glide, bool link_fall) {
    return drove ? jump_fall || (glide && gliding) : link_fall;
}
// Sora's KH2 fall (sora_totk_movek.h mvk_arc_at with a height 0) already at its cap: the arc's time *air = apex + t0
// (t0 = FallMax / G: the frame its speed reaches FallMax) and its base raised so the arc is at z now
static void skd_fall_at_cap(float g, float fall_max, float apex, float z, float *air, float *base) {
    float t0 = g > 0 ? fall_max / g : 0;
    *air = apex + t0, *base = z + g * t0 * t0 * 0.5f;
}
// (s321 diveease, user s321: "pulling out of the dive, not hitting a wall") the fall's speed cap (cm a KH frame) e s
// after the servo took the body back out of a dive at v0 (cm a KH frame): an ease-out from v0 down to FallMax over ease
// s, (1 - u)^2 (the most slowing at once, settling into FallMax with no kink). ease 0 / v0 <= FallMax / e >= ease =
// FallMax (s321 skydive's instant snap). The arc is started at v0 (skd_fall_at_cap with v0) so this cap is what binds.
static float skd_ease_cap(float v0, float fall_max, float ease, float e) {
    if (ease <= 0 || v0 <= fall_max || e >= ease) return fall_max;
    float k = 1 - (e > 0 ? e / ease : 0);
    return fall_max + (v0 - fall_max) * k * k;
}

#ifndef SKYDIVE_HOST
// ================================================================== the game side
#ifndef SKYDIVE_DEFAULT
#define SKYDIVE_DEFAULT 1   // (ON: the user asked for it, s321; skydive helper live PASS on tk_dl_rito, S321_HELPER_SKYDIVE.md)
#endif
#ifndef SKYDIVE_EASE_DEFAULT
#define SKYDIVE_EASE_DEFAULT 0.5f   // (s321 diveease: the user's pick, "about half a second")
#endif
#ifndef SKYDIVE_GLIDE_DEFAULT
#define SKYDIVE_GLIDE_DEFAULT 1   // (ON: the user asked for it, s322; nofall helper live PASS, S322_HELPER_NOFALL.md)
#endif
static int g_skydive = SKYDIVE_DEFAULT, g_sky_log = 1, g_sky_glide = SKYDIVE_GLIDE_DEFAULT;
static float g_sky_scan, g_sky_ease = SKYDIVE_EASE_DEFAULT;
static struct {
    bool on;
    float v0, air0;     // the dive speed the ease starts at (cm a KH frame), MV.air when the servo took him
    double t0;          // world s of the take (log)
} SKE;
static const char *const g_sky_why = "Sora dives (R1)";   // (move_off's off_why: one pointer)
static struct {
    bool dive;          // the dive owns the body this update (R1 held, ...)
    bool air;           // the key on, in the air (a fall / a dive verb), no throw chain: R is TotK's (not blocked)
    double t0, said;    // world s of the dive's start; of the last LOG=2 line
    float y0;           // feet height at the start (m)
    int verb0;
    unsigned dives;
} SKD;

// TEST AID TOTK_SORA_SKYDIVE_TEST=<heading deg>,<R1 after s>,<R1 hold s>[,<stick s>[,<air push s>[,<B at s>]]] (never for players; pass --env
// TOTK_INPUT=none): the exe's test pad (runtime/sora_input.h sora_totk_test_stick / _press, as sora_totk_seek.h) runs
// Link along <heading> (world, his facing's convention: atan2(x, z)) relative to the camera's heading (stick left = a
// positive angle, seek's MEASURED xsign) from 3 s of free play until a fall starts (falling and 2 m under the last
// ground), then lets the stick go; R held from <after> to <after + hold> s of the fall (hold 0 = no R). <stick s> > 0:
// the stick stops after that many seconds even on the ground. <air push s> > 0: the stick keeps pushing that long into the fall. <B at s> > 0: Switch B (the KH2 layout's Square = Sora's
// glide) held from that second of the fall on (the paraglider check).
static struct {
    bool on, fall, done;
    float head, r_at, r_len, stick_s, air_s, b_at, ground_y;
    double t_free, t_fall, said;
    void (*stick)(int32_t, int32_t, int);
    void (*press)(uint64_t, int);
} SKT;
static void sky_test_init(const char *e) {
    float a[6] = {0, 0, 0, 0, 0, 0};
    int n = sscanf(e, "%f,%f,%f,%f,%f,%f", &a[0], &a[1], &a[2], &a[3], &a[4], &a[5]);
    HMODULE exe = GetModuleHandleA(NULL);
    SKT.stick = (void (*)(int32_t, int32_t, int))(void *)GetProcAddress(exe, "sora_totk_test_stick");
    SKT.press = (void (*)(uint64_t, int))(void *)GetProcAddress(exe, "sora_totk_test_press");
    SKT.on = n >= 1 && SKT.stick && SKT.press, SKT.head = a[0] * PI / 180, SKT.r_at = a[1], SKT.r_len = a[2], SKT.stick_s = a[3], SKT.air_s = a[4], SKT.b_at = a[5], SKT.t_free = -1;
    LOG("[move] skydive TEST AID %s: heading %.0f deg, R1 at +%.1f s of the fall for %.1f s%s", SKT.on ? "on" : "OFF (no test pad in this exe)", a[0], a[1], a[2],
        a[3] > 0 ? ", stick time capped" : "");
}
static void sky_test_tick(int v, bool free, bool falling, const float p[3], double t) {
    if (!SKT.on || SKT.done) return;
    if (!free || !g_sora_shown) { SKT.t_free = -1; return; }
    if (SKT.t_free < 0) SKT.t_free = t;
    if (t - SKT.t_free < 3) return;
    if (!SKT.fall) {
        if (!falling) SKT.ground_y = p[1];
        else if (p[1] < SKT.ground_y - 2) SKT.fall = true, SKT.t_fall = t, LOG("[move] skydive TEST: the fall starts at %.3f %.3f %.3f world %.2f s (verb %d %s)", p[0], p[1], p[2], t, v, verb_name(v));
    }
    if (SKT.fall && SKT.air_s >= 0 && t - SKT.t_fall >= SKT.air_s) SKT.stick(0, 0, 0), SKT.air_s = -1;
    if (!SKT.fall || SKT.air_s >= 0) {
        if (!SKT.fall && SKT.stick_s > 0 && t - SKT.t_free - 3 > SKT.stick_s) { SKT.stick(0, 0, 0); return; }
        double eye[3], tg[3];
        float fov, ch = S.face;
        if (sora_totk_camera(eye, tg, &fov)) ch = (float)atan2(tg[0] - eye[0], tg[2] - eye[2]);
        float rel = SKT.head - ch;
        SKT.stick((int32_t)(-sinf(rel) * 32767), (int32_t)(cosf(rel) * 32767), 6);
        if (t - SKT.said >= 1) SKT.said = t, LOG("[move] skydive TEST walk at %.3f %.3f %.3f cam %.1f verb %d", p[0], p[1], p[2], ch * 180 / PI, v);
        if (!SKT.fall) return;
    }
    double f = t - SKT.t_fall;
    uint64_t m = 0;
    if (SKT.r_len > 0 && f >= SKT.r_at && f < SKT.r_at + SKT.r_len) m |= KT_R;
    if (SKT.b_at > 0 && f >= SKT.b_at) m |= 1ull << 1;
    if (m) SKT.press(m, 4);
    if (f > 60) SKT.done = true;
}

static void sky_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_SKYDIVE")) && *e) g_skydive = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_SKYDIVE_LOG")) && *e) g_sky_log = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_SKYDIVE_GLIDE")) && *e) g_sky_glide = *e != '0';
    g_verb5_dive = g_skydive != 0;   // (sora_totk.c verb_phase: verb 5 = a fall, not a glide)
    if ((e = sora_totk_cfg("TOTK_SORA_SKYDIVE_EASE")) && *e) g_sky_ease = (float)atof(e);
    if (!(g_sky_ease > 0)) g_sky_ease = 0;
    if ((e = sora_totk_cfg("TOTK_SORA_SKYDIVE_SCAN")) && *e) g_sky_scan = (float)atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_SKYDIVE_TEST")) && *e) sky_test_init(e);
    LOG("[move] skydive (s321, the user's rule) %s", g_skydive ? "ON (TOTK_SORA_SKYDIVE=1): a long fall is Sora's KH2 fall; hold R1 in the air = TotK's dive + the mimic's dive pose"
                                                              : "OFF (TOTK_SORA_SKYDIVE=0): TotK's AirDive / GuideDive are Link's (s321 F4)");
    if (g_skydive && g_sky_ease > 0) LOG("[move] skydive ease (s321 diveease): R1 let go = the fall eases from the dive speed to FallMax over %.2f s (TOTK_SORA_SKYDIVE_EASE)", g_sky_ease);
    else if (g_skydive) LOG("[move] skydive ease OFF (TOTK_SORA_SKYDIVE_EASE=0): R1 let go = FallMax at once");
    if (g_skydive) LOG("[move] skydive from the KH2 glide (s322) %s", g_sky_glide ? "ON (TOTK_SORA_SKYDIVE_GLIDE=1): R1 mid-glide ends the glide and starts the dive"
                                                                              : "OFF (TOTK_SORA_SKYDIVE_GLIDE=0): let the glide go first (s321)");
}

// once per update, before move_tick's gate (free = the free-play block ran, the pad read). true = the dive owns the body.
static bool sky_tick(int v, bool free, const float p[3], double t) {
    bool gliding = MV.act == MVK_GLIDE || MV.act == MVK_GLIDE_HOVER;   // (s322: Sora's KH2 glide, sora_totk_kh2glide.h kh2g_act)
    bool falling = skd_falling(MV.drove, MV.act == MV_JUMP && MV.fall_motion, gliding, g_sky_glide != 0, verb_phase(v) == PH_FALL);
    bool busy = !free || !g_pad_ok || KT.ph || A.special || HU.on || GU.on || RO.on;
    sky_test_tick(v, free, falling || skd_verb(v), p, t);   // (TEST AID, off by default)
    // (R must reach TotK at the PRESS: runtime/sora_input_win.c keeps a button blocked at its press blocked until it is let
    // go. So in the air R is never blocked, held or not: kbthrow's R is a ground press, LoK's throw never starts there)
    SKD.air = g_skydive && (falling || skd_verb(v)) && !KT.ph;
    bool want = skd_want(g_skydive != 0, g_pad_ok && (g_pad.held & KT_R), busy, skd_verb(v), falling);
    if (want != SKD.dive) {
        if (want) SKD.dives++, SKD.t0 = t, SKD.y0 = p[1], SKD.verb0 = v;
        if (want && MV.drove && gliding && g_sky_log) LOG("[move] skydive: R1 mid-glide: the glide ends, the dive starts (TOTK_SORA_SKYDIVE_GLIDE=1)");
        if (g_sky_log)
            LOG(want ? "[move] skydive: R1 held in the air (verb %d %s, %s): the body + R go to TotK's dive, mimic dive on Link's dive verbs at world %.2f s (#%u)"
                     : "[move] skydive: off (verb %d %s, %s) at world %.2f s (#%u)",
                v, verb_name(v), want ? (MV.drove ? "Sora's fall" : "Link's fall") : (!free ? "no free play" : !(g_pad_ok && (g_pad.held & KT_R)) ? "R1 let go" : busy ? "busy" : "landed / not in the air"),
                t, SKD.dives);
        if (!want && g_sky_log) LOG("[move] skydive: dived %.2f s, %.1f m down", t - SKD.t0, SKD.y0 - p[1]);
    }
    SKD.dive = want;
    g_mimic_dive = want;   // (sora_totk_mimic.h: the class "dive" only while this holds)
    if (g_sky_log >= 2 && (want || verb_phase(v) == PH_FALL || skd_verb(v)) && t - SKD.said >= 0.25) {
        float bv[3] = {0};
        int hv = MX.get_vel(bv);
        SKD.said = t, LOG("[move] skydive t %.2f verb %d %s mode %d R %d dive %d drove %d act %d air %.1f body v%s %.2f %.2f %.2f y %.2f", t, v, verb_name(v), MX.mode(),
                         g_pad_ok && (g_pad.held & KT_R) ? 1 : 0, want, MV.drove, MV.act, MV.air, hv == 1 ? "" : "(none)", bv[0], bv[1], bv[2], p[1]);
    }
    return want;
}

// the servo takes the body in the air after a dive (or in TotK's dive verbs): KH2's fall at its cap straight away, or
// (s321 diveease, TOTK_SORA_SKYDIVE_EASE > 0) the arc started at the body's measured dive speed and its cap eased down
// to FallMax (sky_fall_cap)
static void sky_take(int v, float z_up, double t) {
    SKE.on = false;
    if (!g_skydive || (MV.off_why != g_sky_why && !skd_verb(v))) return;
    float bv[3] = {0};
    int hv = MX.get_vel(bv);
    float v0 = hv == 1 ? -bv[1] * 100 / MVK_FPS : 0;   // (m/s down -> cm a KH frame)
    bool ease = g_sky_ease > 0 && v0 > MVP.fall_max;
    skd_fall_at_cap(MVP.g, ease ? v0 : MVP.fall_max, MV.apex, z_up, &MV.air, &MV.base);
    MV.fall_motion = true;
    if (ease) SKE.on = true, SKE.v0 = v0, SKE.air0 = MV.air, SKE.t0 = t;
    if (g_sky_log) {
        if (ease) LOG("[move] skydive: Sora's KH2 fall again: eases from %.1f m/s (body) to %.1f m/s (FallMax) over %.2f s, at world %.2f s", -bv[1], MVP.fall_max * MVK_FPS / 100, g_sky_ease, t);
        else LOG("[move] skydive: Sora's KH2 fall again at %.1f m/s (FallMax), body was %.1f m/s down, at world %.2f s", MVP.fall_max * MVK_FPS / 100, -bv[1], t);
    }
}

// the fall's speed cap this update (cm a KH frame; move.h step 5, after MV.air += kh): FallMax, or the ease out of a dive
static float sky_fall_cap(float kh, double t) {
    if (!SKE.on) return MVP.fall_max;
    if (MV.act != MV_JUMP || MV.air < SKE.air0) { SKE.on = false; return MVP.fall_max; }   // (landed / a new arc: a jump, the aerial dodge)
    float e = (MV.air - kh * 0.5f - SKE.air0) / MVK_FPS, cap = skd_ease_cap(SKE.v0, MVP.fall_max, g_sky_ease, e);   // (mid-step)
    if (g_sky_log >= 2) {
        float bv[3] = {0};
        int hv = MX.get_vel(bv);
        LOG("[move] skydive ease t %.3f e %.3f cap %.2f m/s body vy%s %.2f", t, e, cap * MVK_FPS / 100, hv == 1 ? "" : "(none)", bv[1]);
    }
    if (e >= g_sky_ease) {
        SKE.on = false;
        if (g_sky_log) LOG("[move] skydive: eased out to FallMax %.1f m/s after %.2f s (from %.1f m/s), at world %.2f s", MVP.fall_max * MVK_FPS / 100, t - SKE.t0, SKE.v0 * MVK_FPS / 100, t);
    }
    return cap;
}

// TEST AID: the floor along 16 headings (see the top)
static void sky_scan(const float p[3]) {
    if (g_sky_scan <= 0 || !MX.ray) return;
    LOG("[move] skydive scan around %.3f %.3f %.3f (m below the feet every 5 m; -- = no floor within 600 m)", p[0], p[1], p[2]);
    for (int i = 0; i < 16; i++) {
        float ang = i * 2 * PI / 16;
        char row[400];
        int k = snprintf(row, sizeof row, "%3.0f deg:", ang * 180 / PI);
        for (float d = 5; d <= g_sky_scan && k < (int)sizeof row - 10; d += 5) {
            float a[3] = {p[0] + sinf(ang) * d, p[1] + 40, p[2] + cosf(ang) * d}, b[3] = {a[0], p[1] - 600, a[2]}, h[3] = {0}, n[3] = {0};
            k += MX.ray(a, b, h, n) == 1 ? snprintf(row + k, sizeof row - k, " %.0f", p[1] - h[1]) : snprintf(row + k, sizeof row - k, " --");
        }
        LOG("[move] skydive scan %s", row);
    }
}
#endif
