// Sora in TotK (Tears of the Keyblade), s320 world: KH2's chest-open motion when Link opens a treasure chest. Sora plays
// KH2's own chest motion (the small chest's: Sora swings the Keyblade at the lid) over Link's event pose, holds its last
// frame while the chest event lasts and blends back out.
// Ported by copy from Legend of Kairi (Sora in BotW, D:/SoraBotW/src/sw-a41): runtime/sora_chestanim.h SLICE 2 (s108 /
// s288: cxp_tick + cxp_blend, chestkh2 1). Same numbers. Included once by sora_totk.c after sora_totk_savept.h. Game thread.
//
// What LoK does and Tears does the same:
//   - the start: Link in an event (LoK: Link in his own states, no known event) and a treasure chest actor (name "TBox_")
//     within chestreach 300 cm of Link (LoK: exe linkpos_tbox_near; Tears: exe sora_totk_tbox_near, runtime/sora_world_win.c,
//     the same actor pool walk as the enemy list). One start per event stretch (re-armed when the event is over).
//   - the motion: KH2 slot CXP_KH2_SMALL 1600 (F_EX030.mset AZ10 '0010', the motion bake's chest slot; LoK chestkh2 1 = the
//     small chest's on every chest, user-tested there), ms x 0.06 = KH2 frames, from start + chestlead (0 ms), blended in
//     over 150 ms (smoothstep), played once, its last frame held (chesthold 6000 ms), blended out over 150 ms once the event
//     has been over 250 ms, a hard cap of 6 s. The Keyblade is drawn while it plays (chestkb 1). The slot's own KH2 sounds
//     fire as it plays (sora_sfx_motion, once per new frame).
//   - TOTK_SORA_CHESTANIM_KH2=2: shrine chests (TBox_Dungeon_*) play the big chest's 1604 instead (LoK chestkh2 2).
// Different in Tears:
//   - it rides on the mimic's event class (sora_totk_mimic.h mimic_tick, MC_EVENT): Sora takes Link's pose in an event and
//     the chest motion is blended over THAT pose (LoK blends over its Link puppet, which every event has). With
//     TOTK_SORA_MIMIC=0 or the event class off / no usable bones, nothing plays (logged once per stretch).
//   - LoK's chestsw (Link's state word 0 = BotW holds him for the chest demo) has no Tears twin yet: any event near a chest
//     starts it (GUESS: TotK's chest opening runs as an event, EventMgr +0x58 != 0; CHECK live).
//   - the frame blend: the exe's sora_draw_slot_pose takes the fractional frame (as pose_draw), LoK slerps two whole
//     frames itself; the weight blend = mimic_blend (Tears' lerp + re-orthogonalise, as pose_draw / the get-up blend).
//   - LoK's old fallbacks for an exe without the chest read ("kneel" / "event-timeout") are not ported: no start then.
//
// Settings (sora_totk_cfg, read once at the first update):
//   TOTK_SORA_CHESTANIM=1         the feature (default 0 = OFF: one "off" line, no actor walk, as before)  (LoK chestanim)
//   TOTK_SORA_CHESTANIM_REACH=<cm> chest distance for a start (300)                                       (LoK chestreach)
//   TOTK_SORA_CHESTANIM_HOLD=<ms>  the last frame's hold (6000)  _LEAD=<ms> start delay (0)               (LoK chesthold / lead)
//   TOTK_SORA_CHESTANIM_KB=0       the Keyblade hidden while it plays                                     (LoK chestkb)
//   TOTK_SORA_CHESTANIM_KH2=1|2    the small chest's motion on every chest | the big one on shrine chests (LoK chestkh2)
#pragma once

#define CXP_KH2_SMALL 1600
#define CXP_KH2_BIG 1604
static int g_chestanim = 0, g_cxp_kb = 1, g_cxp_kh2 = 1, g_cxp_lead = 0, g_cxp_hold = 6000, g_cxp_reach = 300, g_cxp_n;
static struct {
    bool on;
    int phase;   // 1 playing / holding, 2 blending out
    int slot, n, frames;
    double t_start, t_out, prev_f, ev_off_ms;
    float p[3];
} CP;
static double g_cxp_ev_ms;        // when the current event began (0 = none)
static bool g_cxp_armed = true;   // re-armed once an event is over
static bool g_cxp_init, g_cxp_drew, g_cxp_nomimic_said;
static float (*g_cxp_tbox)(float *, char *, int);   // exe sora_totk_tbox_near
static float g_cxp_pose[POSE_BUF_BONES * 12];

static double cxp_now(void) { return qpc_ms(); }
static bool cxp_blend(float *pose, int nb);

static int cxp_frames(int slot) {   // the slot's baked frames on Sora's body (0 = not in the bake)
    return sora_draw_actor_slot_frames(0, slot);
}
static void cxp_init(void) {
    const char *e;
    g_cxp_init = true;
    if ((e = sora_totk_cfg("TOTK_SORA_CHESTANIM")) && *e) g_chestanim = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_CHESTANIM_REACH")) && *e) g_cxp_reach = atoi(e) < 50 ? 50 : atoi(e) > 600 ? 600 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_CHESTANIM_HOLD")) && *e) g_cxp_hold = atoi(e) < 0 ? 0 : atoi(e) > 6000 ? 6000 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_CHESTANIM_LEAD")) && *e) g_cxp_lead = atoi(e) < 0 ? 0 : atoi(e) > 3000 ? 3000 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_CHESTANIM_KB")) && *e) g_cxp_kb = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_CHESTANIM_KH2")) && *e) g_cxp_kh2 = *e == '2' ? 2 : 1;
    if (!g_chestanim) { LOG("[chestanim] off (TOTK_SORA_CHESTANIM=1 = KH2's chest-open motion when Link opens a chest)"); return; }
    g_cxp_tbox = (float (*)(float *, char *, int))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_tbox_near");
    int fs = cxp_frames(CXP_KH2_SMALL), fb = cxp_frames(CXP_KH2_BIG);
    LOG("[chestanim] on: start = an event + a chest within %d cm (exe sora_totk_tbox_near %s); slot %d %d frames, slot %d %d frames "
        "(chestkh2 %d), hold %d ms, Keyblade %s; mimic %s",
        g_cxp_reach, g_cxp_tbox ? "found" : "MISSING: no start", CXP_KH2_SMALL, fs, CXP_KH2_BIG, fb, g_cxp_kh2, g_cxp_hold,
        g_cxp_kb ? "shown" : "hidden", g_mimic > 0 ? "on (the event class carries it)" : "OFF: nothing can play");
    if (g_cxp_tbox && fs > 1) g_mimic_chest = cxp_blend;
    else g_chestanim = 0, LOG("[chestanim] off: %s", g_cxp_tbox ? "the motion bake has no chest slot 1600" : "the exe lacks sora_totk_tbox_near");
}

// every update with a world, after the world flags (LoK cxp_tick: the start / end rules)
static void cxp_tick(unsigned wf, const float p[3]) {
    if (!g_cxp_init) cxp_init();
    if (!g_chestanim) return;
    static bool said;
    if (!said && !(wf & 3)) {   // (the read's own check, once at the first free play: the nearest chest)
        char tn[48] = "";
        float tp[3] = {0, 0, 0}, td = g_cxp_tbox(tp, tn, sizeof tn);
        said = true, LOG("[chestanim] nearest chest at free play: %s %.1f m away at %.1f %.1f %.1f", td >= 0 ? tn : "none", td, tp[0], tp[1], tp[2]);
    }
    double now = cxp_now();
    bool ev = (wf & SORA_WORLD_EVENT) && !(wf & SORA_WORLD_LOADING);
    if (CP.on) {
        double el = now - CP.t_start;
        if (!ev) {
            if (!CP.ev_off_ms) CP.ev_off_ms = now;
            if (CP.phase == 1 && now - CP.ev_off_ms >= 250.0) CP.phase = 2, CP.t_out = now, LOG("[chestanim] event over: blending out (%.0f ms after the start)", el);
        } else CP.ev_off_ms = 0;
        if (CP.phase == 2 && now - CP.t_out >= 150.0) CP.on = false, LOG("[chestanim] done (open #%d, slot %d)", CP.n, CP.slot);
        else if (el >= 6000.0) CP.on = false, LOG("[chestanim] hard cap 6 s reached (open #%d, slot %d): off", CP.n, CP.slot);
        if (!CP.on) g_cxp_armed = false;
        return;
    }
    if (!ev) { g_cxp_ev_ms = 0, g_cxp_armed = true; return; }
    if (!g_cxp_ev_ms) g_cxp_ev_ms = now;
    if (!g_cxp_armed) return;
    char tn[48] = "";
    float td = g_cxp_tbox(NULL, tn, sizeof tn);
    if (!(td >= 0 && td * 100.0f <= (float)g_cxp_reach)) return;
    int slot = g_cxp_kh2 == 2 && strstr(tn, "Dungeon") ? CXP_KH2_BIG : CXP_KH2_SMALL;
    int fr = cxp_frames(slot);
    if (fr < 2) { LOG("[chestanim] start via chest but slot %d is not in the motion bake: nothing played", slot), g_cxp_armed = false; return; }
    g_cxp_n++;
    memset(&CP, 0, sizeof CP);
    CP.on = true, CP.phase = 1, CP.slot = slot, CP.n = g_cxp_n, CP.frames = fr, CP.t_start = now, CP.prev_f = -1;
    memcpy(CP.p, p, sizeof CP.p);
    g_cxp_armed = false, g_cxp_drew = false;
    LOG("[chestanim] chest %s %.2f m from Link", tn, td);
    LOG("[chestanim] start via chest (event for %.0f ms)", now - g_cxp_ev_ms);
    LOG("[chestanim] open #%d plays slot %d (%d frames = %.2f s), lead %d ms", g_cxp_n, slot, fr, fr / 60.0, g_cxp_lead);
}
static void cxp_rest(void) {
    if (CP.on) LOG("[chestanim] off (no world) after %.0f ms", cxp_now() - CP.t_start);
    CP.on = false, g_cxp_ev_ms = 0, g_cxp_armed = true;
}

// sora_totk_mimic.h mimic_tick's hook, before its draw: the slot pose blended into pose (nb bones). True = the Keyblade
// is shown (chestkb, the motion's weight > 0). (LoK cxp_blend)
static bool cxp_blend(float *pose, int nb) {
    if (!CP.on || !g_chestanim) return false;
    double now = cxp_now(), tm = now - CP.t_start - g_cxp_lead;
    if (tm < 0 || nb <= 0 || nb > POSE_BUF_BONES || CP.frames < 2) return false;
    double f = tm * 0.06, last = CP.frames - 1;
    if (f > last) f = last;   // (hold the last frame; chesthold below, the 6 s cap in cxp_tick)
    float w = (float)(tm / 150.0);
    w = w > 1 ? 1 : w;
    w = w * w * (3 - 2 * w);
    if (tm * 0.06 > last && tm - last / 0.06 > g_cxp_hold) w = 0;   // (held longer than chesthold: back to Link's pose)
    if (CP.phase == 2) {
        float o = (float)((now - CP.t_out) / 150.0);
        o = o > 1 ? 1 : o;
        w *= 1 - o * o * (3 - 2 * o);
    }
    if (!sora_draw_slot_pose(CP.slot, (float)f, g_cxp_pose)) return false;
    if (w > 0) mimic_blend(pose, g_cxp_pose, w, nb, pose);
    if (!g_cxp_drew) g_cxp_drew = true, LOG("[chestanim] drawn over Link's event pose (weight %.2f at frame %.1f)", w, f);
    if (f > CP.prev_f) {   // the slot's own KH2 sounds / voice, once per new frame
        sora_sfx_motion(CP.slot, CP.prev_f < 0 ? -1.0f : (float)CP.prev_f, (float)f, CP.p);
        CP.prev_f = f;
    }
    return w > 0 && g_cxp_kb;
}
// (once per update after mimic_tick) a start the mimic never drew: say why once per stretch
static void cxp_post(bool mimic_drew) {
    if (!CP.on || mimic_drew || g_cxp_drew || g_cxp_nomimic_said) return;
    if (cxp_now() - CP.t_start > 500.0)
        g_cxp_nomimic_said = true, LOG("[chestanim] not drawn: the mimic's event class is not running (TOTK_SORA_MIMIC / _CLASSES, or no usable bones)");
}
