// Sora in TotK (Tears of the Keyblade), s324 mickey2 (gap audit row D3): KH2's Drive swap blend, a port of Legend of Kairi's
// (Sora in BotW sw-a41) runtime/sora_form.h fm_swap_draw (s71) + its start in fm_enter and stop in fm_revert.
// LoK: base Sora's CHANGEFORM pose at the swap (sampled in fm_enter BEFORE the body changes: the slot is in base Sora's
// bake) lerps into the form's pose over g_fsw_len KH frames (smoothstep), bones 0..239 (a form's own bones past 240 = its
// second blade draw as the form's). KH2 itself cuts under the sphere; the blend is LoK's own (user s71). LoK default 10 KH
// frames, live "set fmblend <KH frames>" (0 = the cut).
// Tears: included by sora_totk_form.h (fm_enter starts it, fm_revert / the body reset stop it); sora_totk.c draws through
// fm_swap_draw before its pose_draw (as LoK sora.c's pose drawer, :9736). The math = LoK's (rows lerped, their lengths
// lerped, made orthogonal again: sora_retarget_core.h rgc_blend_bone + rgc_ortho_rows, the same as LoK's own loop).
// Key (sora_totk_cfg): TOTK_SORA_FMBLEND=<KH frames> (LoK fmblend; compiled default FMSWAP_DEFAULT, 10 since s324; 0 = the cut = exactly
// the driver before s324, no pose read at the swap). Its lines go with TOTK_SORA_FORMS_LOG (one at the start, one at the end).
#pragma once

#ifndef FMSWAP_DEFAULT
#define FMSWAP_DEFAULT 10   // (s324 mickey2: LoK's 10 after the live PASS mk2_fsw1 / mk2_fsw2)
#endif
#define FMSWAP_LOK 10.0f   // (LoK sora_form.h g_fsw_len)

// ---- the pure part (host test: fmswap_test.c defines FMSWAP_HOST)
// the weight t KH frames into a blend of len (LoK: u = t / len, smoothstep)
static float fmswap_weight(float t, float len) {
    if (!(len > 0)) return 1;
    float u = t / len;
    u = u < 0 ? 0 : u > 1 ? 1 : u;
    return u * u * (3 - 2 * u);
}
// LoK fm_swap_draw's loop: bones 0..nb-1 of `to` (in / out) lerped from `from` at weight w, rows made orthogonal with their
// lengths lerped (s52); the caller caps nb at base Sora's SORA_RAG_BONES (the bones past it draw as the form's)
static void fmswap_mix(const float *from, float *to, float w, int nb) {
    for (int k = 0; k < nb; k++) {
        float len[3];
        rgc_blend_bone(from + k * 12, to + k * 12, w, to + k * 12, len);
        rgc_ortho_rows(to + k * 12, len);
    }
}

#ifndef FMSWAP_HOST
// ---- the game side
static float g_fsw_from[POSE_BUF_BONES * 12], g_fsw_pose[POSE_BUF_BONES * 12];
static float g_fsw_t = -1, g_fsw_len = FMSWAP_DEFAULT;
static int g_fsw_body = -1, g_fsw_draws;
static bool g_fsw_inited;
static void fmswap_init(void) {
    if (g_fsw_inited) return;
    g_fsw_inited = true;
    const char *e = sora_totk_cfg("TOTK_SORA_FMBLEND");
    if (e && *e) g_fsw_len = (float)atof(e) < 0 ? 0 : (float)atof(e);
    LOG("[form] swap blend %.0f KH frames (TOTK_SORA_FMBLEND, compiled %d; LoK fmblend %.0f; 0 = the cut)", g_fsw_len, FMSWAP_DEFAULT, FMSWAP_LOK);
}
// fm_enter, BEFORE the body changes (LoK: sampled while base Sora's bake is drawn); false = no blend this swap
static void fmswap_start(bool log) {
    fmswap_init();
    g_fsw_t = -1;
    if (!(g_fsw_len > 0)) return;
    int nb = sora_draw_bone_count();
    if (!S.mot || nb != SORA_RAG_BONES) {
        if (log) LOG("[form] swap blend skipped: %s", !S.mot ? "no motion drawn" : "the drawn body is not base Sora's 240 bones");
        return;
    }
    if (!sora_draw_slot_pose(S.mot->slot, S.clock, g_fsw_from)) {
        if (log) LOG("[form] swap blend skipped: slot %d not in the bake", S.mot->slot);
        return;
    }
    g_fsw_t = 0, g_fsw_body = -1, g_fsw_draws = 0;
    if (log) LOG("[form] swap blend: base Sora's pose (slot %d, clock %.1f) into the form over %.0f KH frames", S.mot->slot, S.clock, g_fsw_len);
}
// fm_enter, right after the body changed (the form's draw actor)
static void fmswap_body(int actor) { if (g_fsw_t >= 0) g_fsw_body = actor; }
static void fmswap_stop(void) { g_fsw_t = -1; }   // (LoK fm_revert: g_fsw_t = -1)
// sora_totk.c's pose drawer, before pose_draw: true = drawn here this update (LoK fm_swap_draw)
static bool fm_swap_draw(float kh, bool log) {
    if (g_fsw_t < 0 || !S.mot) return false;
    g_fsw_t += kh;
    int nb = sora_draw_bone_count();
    bool same = g_fsw_body < 0 || g_fm_body == g_fsw_body;   // (a body change mid-blend, e.g. Mickey's: the cut)
    if (g_fsw_t >= g_fsw_len || !same || nb <= 0 || nb > POSE_BUF_BONES || !sora_draw_slot_pose(S.mot->slot, S.clock, g_fsw_pose)) {
        if (log) LOG("[form] swap blend done after %d draws (%.1f of %.0f KH frames%s)", g_fsw_draws, g_fsw_t, g_fsw_len, same ? "" : ", the body changed");
        g_fsw_t = -1;
        return false;
    }
    fmswap_mix(g_fsw_from, g_fsw_pose, fmswap_weight(g_fsw_t, g_fsw_len), nb > SORA_RAG_BONES ? SORA_RAG_BONES : nb);
    sora_draw_world(g_fsw_pose, S.face, KH_SCALE);   // (LoK: S.face, no root yaw)
    g_fsw_draws++;
    return true;
}
#endif
