// Sora in TotK (Tears of the Keyblade), s324 kbA300: the blow's landing waits for Link's body on the ground (included by
// sora_totk_hurt.h). Bug (RESUME s324 "Open bug"): after a big knockback the first ground press A300 was cut one
// update later by "Link left the ground".
//
// Cause (MEASURED, D:/SoraBotW/recon/s324/S324_HELPER_KBA300.md): TotK's huge hit (verb 153 InterruptHugeHit) flings
// Link up for about a second and his verb turns to 34 (named "SlippingDown" in main+0x36370b8) at once, while his Cct
// step stays in its air mode (sora_totk_cct_mode() 1, gravity) until he touches down. Verb 34 is a ground verb for the
// driver (verb_phase), so hurt_tick took Link as "up" 0.03 s after the hit and played the blow's landing + get-up
// (17 / 19) in the air; its free frames (40+) came while he still flew, a press there started a GROUND A300, the servo
// then took the body in the Cct air mode as a fall (sora_totk_move.h "taken in the air") and the combo's next update saw
// the air: attack_end("Link left the ground").
//
// LoK (sw-a41 runtime/sora.c sora_mod_frame_body step 0, "the blow"): the blow loops while BotW's ragdoll lasts and its
// landing plays only once Link is up AND on the ground (rag <= 0 && st == LINK_GROUND, linkpos.c's body state). The
// Tears port read only the verb; Link's Cct step mode is the body's own ground / air flag (TOTK_HOOKS_MAP "Cct step
// mode", VERIFIED 0 ground / 1 air), so here it counts too: the blow keeps looping while the step is in its air mode.
//
// Key TOTK_SORA_HURT_LANDWAIT (sora_totk_cfg: env, else totk.ini), default KBL_DEFAULT; 0 = exactly the s323 rule (the
// verb alone). One log line at start. TEST AID (log only, never for players): TOTK_SORA_HURT_TRACE=1 = a line per
// update from a big hit until 2.5 s after the reaction ends (verb, Cct mode, feet height, Sora's motion / clock, swing).
#pragma once
#include <stdbool.h>

#ifndef KBL_DEFAULT
#define KBL_DEFAULT 1   // (s324 kbA300: flipped ON after the live PASS, sb/s324/kba300/runs k8on + k11on: 12 big hits, 0 cuts)
#endif

// the pure rule (host test kbland_test.c): Link's body still flies for the blow = his verb's own air phase, or (key on)
// his Cct step in its air mode (1). Mode -1 = no servo bridge / not read yet: the verb alone, as before.
static inline bool kbl_blow_air(bool verb_air, int cct_mode, bool on) { return verb_air || (on && cct_mode == 1); }

#ifndef KBL_HOST_TEST
static int g_kbl_on = KBL_DEFAULT, g_kbl_trace;
static unsigned g_kbl_waits;   // (summary) blows whose landing waited for the Cct ground
static int (*g_kbl_mode_fn)(void);
static bool g_kbl_bound;
static int kbl_cct_mode(void) {   // (the exe's sora_totk_cct_mode, looked up by name: an older exe = -1 = the verb alone)
    if (!g_kbl_bound) g_kbl_bound = true, g_kbl_mode_fn = (int (*)(void))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_cct_mode");
    return g_kbl_mode_fn ? g_kbl_mode_fn() : -1;
}
static void kbl_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_HURT_LANDWAIT")) && *e) g_kbl_on = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_HURT_TRACE")) && *e) g_kbl_trace = *e == '1';
    LOG("hurt: blow landing %s (TOTK_SORA_HURT_LANDWAIT, default %d)%s", g_kbl_on ? "waits for Link's body on the ground (Cct step mode 0, LoK st == LINK_GROUND)"
        : "on Link's verb alone (s323)", KBL_DEFAULT, g_kbl_trace ? "; TEST AID TOTK_SORA_HURT_TRACE: a line per update around a big hit" : "");
}
// TEST AID trace: from a big hit until 2.5 s after the reaction ended (log only)
static void kbl_trace(int verb, const float feet[3], int mode, bool hu_on, bool blow, bool landing, int motion, float clock, bool swing) {
    static double until = -1;
    double t = sora_totk_world_s();
    if (!g_kbl_trace) return;
    if (hu_on && blow) until = t + 2.5;
    else if (hu_on && until < t) return;   // (a small flinch: not traced)
    if (t > until) return;
    LOG("hurt trace: world %.3f verb %d cct %d y %.3f hurt %d blow %d landing %d motion %d clock %.1f swing %d", t, verb, mode, feet[1], hu_on,
        blow, landing, motion, clock, swing);
}
#endif
