// Sora in TotK, step 4: the idle driver DLL. Runs on the game thread once per player update (runtime/sora_host_win.c)
// and poses Sora (draw actor 0, runtime/sora_draw_win.c) at Link's feet every update: KH2's field idle (mset slot 3,
// sora.c's MOT_IDLE variant order 3, 2, 0, 1) looping at 60 KH frames a second, facing along Link's last move on the
// ground (fixed until he first moves; Link's own rotation is not read yet). Logs what it does every ~5 s.
// Build: sh tools/sora/build_idle.sh [label]
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

#ifndef IDLE_LABEL
#define IDLE_LABEL "idle"
#endif
#define KH_SCALE 0.01f   // KH cm -> TotK metres (Sora in BotW's 0.01 * g_k, g_k = 1: KH2's own size)

__declspec(dllimport) int sora_totk_link_pos(float xyz[3]);
__declspec(dllimport) void sora_totk_log(const char *msg);
__declspec(dllimport) unsigned sora_totk_updates(void);
__declspec(dllimport) int sora_totk_player(uint64_t *state, uint64_t *actor);
__declspec(dllimport) void sora_draw_pose(int slot, float clock, float face, float scale);
__declspec(dllimport) void sora_draw_off(void);
__declspec(dllimport) int sora_draw_bone_count(void);
__declspec(dllimport) int sora_draw_actor_slot_frames(int id, int slot);
__declspec(dllimport) int sora_draw_diag(char *why, int cap, uint64_t *drawn_frame);
__declspec(dllimport) void sora_totk_hide_link(int on);
__declspec(dllimport) double sora_totk_world_s(void);
__declspec(dllimport) int sora_totk_link_face(float *yaw);
__declspec(dllimport) const char *sora_totk_cfg(const char *name);

static unsigned g_calls;
static int g_slot = -1, g_frames;
static double g_clock, g_last_t;
static float g_face, g_move_face, g_prev[3];
static int g_agree, g_disagree;
static bool g_have_prev;

static double now_s(void) {
    static LARGE_INTEGER f;
    LARGE_INTEGER c;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / (double)f.QuadPart;
}

__declspec(dllexport) void sora_mod_frame(void) {
    char out[300];
    double t = now_s();
    if (!g_calls++) {
        static const int var[4] = {3, 2, 0, 1};
        for (int i = 0; i < 4 && g_slot < 0; i++)
            if ((g_frames = sora_draw_actor_slot_frames(0, var[i])) > 0) g_slot = var[i];
        snprintf(out, sizeof out, IDLE_LABEL ": Sora's bake %d bones, idle slot %d (%d frames)", sora_draw_bone_count(), g_slot,
                 g_frames);
        sora_totk_log(out);
        g_last_t = t;
    }
    if (g_slot < 0) return;
    double dt = t - g_last_t;
    g_last_t = t;
    if (dt > 0.25) dt = 0.25;   // (a hitch / load: no jump of the clock)
    g_clock += dt * 60.0;
    if (g_frames > 1) g_clock = fmod(g_clock, (double)(g_frames - 1));
    float p[3];
    if (sora_totk_link_pos(p)) {
        if (g_have_prev) {
            float dx = p[0] - g_prev[0], dz = p[2] - g_prev[2];
            if (dx * dx + dz * dz > 0.02f * 0.02f && dx * dx + dz * dz < 4.0f) {
                g_move_face = atan2f(dx, dz);
                float d = fabsf(remainderf(g_move_face - g_face, 6.2831853f));   // vs Link's own facing (below, last update)
                if (d < 0.5f) g_agree++;
                else if (d > 2.6f) g_disagree++;
            }
        }
        g_prev[0] = p[0], g_prev[1] = p[1], g_prev[2] = p[2], g_have_prev = true;
    }
    // Link's own facing (helper s318, main+0x2b05c8), read by the exe: runtime/sora_host_win.c sora_totk_link_face
    sora_totk_link_face(&g_face);
    sora_draw_pose(g_slot, (float)g_clock, g_face, KH_SCALE);
    // step 5: Link + his gear hidden while Sora is posed (sora_host_win.c; TOTK_SORA_HIDE=0 = never).
    // Test switch TOTK_SORA_SHOW_AT=<s>: show Link again from that world-clock second on (checks the way back).
    static double show_at = -2;
    if (show_at == -2) {
        const char *e = sora_totk_cfg("TOTK_SORA_SHOW_AT");
        show_at = e && *e ? atof(e) : -1;
    }
    sora_totk_hide_link(!(show_at >= 0 && sora_totk_world_s() >= show_at));
    if (g_calls % 900 == 1) {
        char why[160];
        uint64_t drawn = 0;
        sora_draw_diag(why, sizeof why, &drawn);
        snprintf(out, sizeof out, IDLE_LABEL ": update %u pose slot %d clock %.1f face %.2f at %.2f %.2f %.2f; drawn frames %llu; facing vs move: agree %d opposite %d%s%s",
                 sora_totk_updates(), g_slot, g_clock, g_face, p[0], p[1], p[2], (unsigned long long)drawn, g_agree, g_disagree, *why ? ", note: " : "", why);
        sora_totk_log(out);
    }
}

__declspec(dllexport) void sora_mod_unload(void) {
    sora_draw_off();
    sora_totk_hide_link(0);
    sora_totk_log(IDLE_LABEL ": unloaded");
}
