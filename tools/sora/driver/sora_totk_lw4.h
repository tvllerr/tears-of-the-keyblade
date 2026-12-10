// Sora in TotK (Tears of the Keyblade), s328 lwtears2: KH2 FM Lingering Will's ROD weapon mode, glue side. A port of Legend of Kairi's
// runtime/sora_boss_lw4_glue.h (sw-a41 s325 lw4: the log lines of sora_boss_lw4.h's events, o->lw.ev4) + the part of
// sora_boss_lw_glue.h's hl_lw2_late the ROD acts use (s325 lw2's events, o->lw.ev2: the warp before a rod act, the ground ray after it,
// the not-built acts the ROD brains name, the effect ids his script asks for). LoK's core (sora_boss_lw4.h / _lw2.h) does the acts.
// Included by sora_totk_heartless.h before sora_totk_lw.h (hl_lw_late calls these for a lwrod-1 one). Key TOTK_SORA_LWROD (LoK lwrod,
// default 0): with it 0 nothing here runs (his ROD phases stay SWORD & KNUCKLE's stand-in, the rod acts skipped, as before).
// Tears differences (LoK -> Tears): Sora's feet = HL.body (LoK g_body), KH units = KH_SCALE (LoK 0.01 * g_k), LOG adds its own line
// end. Not here (not in Tears yet, as the seplw report's list): LoK's lwfx (his effects + sounds: hl_lw3_late, the lw3 bake rows):
// lw.fxon stays 0, so his effects (26 / 27 / 38, the desperation's 36 / 37 / 84..89 / 96) are only logged as ids, as LoK with lwfx 0.
// (s328 lwsh) lwsh (SUPER_HARD) is in now (key TOTK_SORA_LWSH, default 0): hl_lw_late calls hl_lw2_late below for a lwsh-1 one too, so
// the SUPER_HARD lines fire as LoK's.
#pragma once

// (s325 lw2) SUPER_HARD's events (o->lw.ev2, sora_boss_lw2.h): the desperation's steps + warps, the not-built acts skipped, the effects
// his script asked for (ids only: not drawn yet)
static const char *const HL_LW2_SS_NAME[12] = {"-", "214 wind-up", "215 dash", "216 (not reached: warp)", "217", "218", "219", "220",
                                               "221 fall from 450 cm", "222 land", "223", "224 (atkp 2003 Power 800)"};
static void hl_lw2_late(int i) {
    HlObj *o = &HL.o[i];
    HlLwVars *w = &o->lw;
    int e = w->ev2;
    w->ev2 = 0;
    // (LoK: `if (w->fxon && e) hl_lw3_late(i, e)`: lwfx is not in Tears, fxon is always 0)
    if (!e) { w->nfx = w->nfxk = 0; return; }
    // an air warp: the floor ray goes on from the floor the pick found there (KH2's ground ray, G: the glue's own short ray starts at
    // its last floor and would miss a new one far higher / lower)
    if ((e & HLW2_WARP_IN) && !w->warp_kind) HL.ray_y[i] = o->floor_y * KH_SCALE, HL.ray_ok[i] = true;
    if (e & HLW2_NB)
        LOG("[heartless] Lingering Will #%d: %s: NOT BUILT (its weapon mode / the options come in a later stage): skipped (GUESS: one frame)",
            i, w->nb >= 0 && w->nb < HLA_N ? HL_ACT_NAME[w->nb] : "?");
    if (e & HLW2_LEVEL)
        LOG("[heartless] Lingering Will #%d: btl_super_hard: SUPER_HARD_LEVEL W180 %d (KH2: 0 -> a rod act, 2+ -> a bow act; then the super "
            "sword)", i, w->w180);
    if (e & HLW2_RESERVE) LOG("[heartless] Lingering Will #%d: ----- call reserve ----- (W236 1: atk_super_sword pushed)", i);
    if (e & HLW2_KC) LOG("[heartless] Lingering Will #%d: atk_knuckle_combo: %d combo knuckle(s) + 1 plain (KH2 random_get(100))", i, w->kc_n);
    if (e & HLW2_SS)
        LOG("[heartless] Lingering Will #%d: atk_super_sword: motion %s, %.0f cm from Sora, %.0f cm up%s", i,
            w->ss >= 0 && w->ss < 12 ? HL_LW2_SS_NAME[w->ss] : "?", hypotf(o->pos[0] - HL.body[0] / KH_SCALE, o->pos[2] - HL.body[2] / KH_SCALE),
            o->pos[1] - o->floor_y, o->aloft ? " (flying)" : o->air ? " (falling)" : "");
    if (e & HLW2_REACH) LOG("[heartless] Lingering Will #%d: atk_super_sword: 215's dash reached Sora (within 400 cm): no warp, 217 here", i);
    if (e & HLW2_LAND) LOG("[heartless] Lingering Will #%d: atk_super_sword: landed (222)%s", i, (e & HLW2_FALL_TO) ? " (300-frame safety: no floor)" : "");
    if (e & HLW2_SS_END) LOG("[heartless] Lingering Will #%d: atk_super_sword over (KH2 light fade-out over 20 frames: not built)", i);
    if (g_hl_log) {
        float to_u = KH_SCALE;
        if (e & HLW2_WARP_OUT) LOG("[heartless] Lingering Will #%d: warp out (fade 6, no hits)", i);
        if (e & HLW2_WARP_IN)
            LOG("[heartless] Lingering Will #%d: warp in %.0f cm from Sora, %.0f cm over his feet%s (KH2 bg_get_random_pos%s r %.0f h %.0f)", i,
                hypotf(w->warp_at[0] - HL.body[0] / to_u, w->warp_at[2] - HL.body[2] / to_u), w->warp_at[1] - HL.body[1] / to_u,
                w->warp_fb ? ": NO clear sector, KH2's fallback" : "", w->warp_kind ? "" : "_air", w->warp_r, w->warp_kind ? 0.0f : w->warp_h);
        if ((e & HLW2_FX) && w->nfx) {
            char b[96];
            int n = 0;
            for (int k = 0; k < w->nfx && n < 80; k++) n += snprintf(b + n, sizeof b - (size_t)n, "%s%d", k ? " " : "", w->fx[k]);
            LOG("[heartless] Lingering Will #%d: effects %s (B_EX420 PAX elements: %s)", i, b,
                w->fxon ? "started, lwfx 1" : "not baked yet, not drawn");  // (s325 lw3)
        }
    }
    w->nfx = w->nfxk = 0;
}

// (s325 lw4) the ROD acts' events (o->lw.ev4)
static void hl_lw4_late(int i) {
    HlObj *o = &HL.o[i];
    HlLwVars *w = &o->lw;
    int e = w->ev4;
    w->ev4 = 0;
    if (!e) return;
    const char *rod = w->w216 ? "atk_rod_attack" : "atk_rod_magic";
    if (e & HLW4_ROD)
        LOG("[heartless] Lingering Will #%d: %s (ROD; W24 %d, W244 %d)%s, %.0f cm from Sora", i, rod, w->w24, w->w244,
            (e & HLW4_ROD_WARP) ? ": warps first (KH2: W24 2, or W24 1 + W244; ground pick r 300 round Sora)" : "", o->tgt_d);
    if (e & HLW4_213)
        LOG("[heartless] Lingering Will #%d: %s: motion 213, effect %d at frame %.0f, one atkp %d attack in frames %.0f..%.0f (a sphere of "
            "%.0f cm on him)", i, rod, w->w216 ? 26 : 27, HL_LW4_F_T1, w->w216 ? 2050 : 2051, HL_LW4_F_ATK0, HL_LW4_F_ATK1 - 1.0f,
            HL_LW_SPH[HL_LW_NSPH - 1].r);  // (Tears: the bake's frames / radius, LoK's 2 / 40..124 / 800)
    if (e & HLW4_LOCK_NB)
        LOG("[heartless] Lingering Will #%d: %s (atkp %d) landed on Sora: KH2 locks Sora's %s command here (L4680 / L5856, gauge 1, "
            "the orbs): NOT BUILT (the command lock is a later stage)", i, rod, w->w216 ? 2050 : 2051, w->w216 ? "Attack" : "Magic");
    if (e & HLW4_END)
        LOG("[heartless] Lingering Will #%d: %s over: end callback (L17142 / L17342): %s -> W16 %d, W244 0", i,
            w->rod_done == HL_LW4_ATK ? "atk_rod_attack" : "atk_rod_magic", w->lock ? "locked" : "not locked", w->w16);
    if (g_hl_log && (e & (HLW4_BTL | HLW4_RVG | HLW4_REV)))
        LOG("[heartless] Lingering Will #%d: %s's ROD brain (V %s): %s + %d queued, W16 %d%s", i,
            (e & HLW4_BTL) ? "btl" : (e & HLW4_RVG) ? "rvg" : "revenge", (e & HLW4_BTL) ? "L32066" : (e & HLW4_RVG) ? "L35015" : "L37678",
            hl_act_name(o), o->nq, w->w16, w->lock ? " (locked)" : "");
}
