// Sora in TotK: the smallest driver DLL. Runs on the game thread once per player update (runtime/sora_host_win.c) and
// logs what the bridge reads: Link's position, the action verb, the camera pose. Checks the loader, the exports, the
// hooks and the hot reload without Sora's real code.
// Build: sh tools/sora/build_probe.sh [label]   (the label goes into every line: a rebuild with a new label while the
// game runs shows the reload in the log)
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

#ifndef PROBE_LABEL
#define PROBE_LABEL "probe"
#endif
#define EVERY 30   // a full line every this many player updates; a verb change is logged at once

__declspec(dllimport) int sora_totk_link_pos(float xyz[3]);
__declspec(dllimport) double sora_totk_world_s(void);
__declspec(dllimport) void sora_totk_log(const char *msg);
__declspec(dllimport) int sora_totk_player(uint64_t *state, uint64_t *actor);
__declspec(dllimport) unsigned sora_totk_updates(void);
__declspec(dllimport) int sora_totk_verb(void);
__declspec(dllimport) int sora_totk_camera(double eye[3], double target[3], float *fovy);

static unsigned g_calls;
static int g_verb = -2;
static DWORD g_thread;

static void line(const char *why) {
    char out[400], cam[160] = "camera -";
    float p[3] = {0};
    double eye[3], target[3];
    float fovy = 0;
    if (sora_totk_camera(eye, target, &fovy))
        snprintf(cam, sizeof cam, "camera eye %.1f %.1f %.1f target %.1f %.1f %.1f fovy %.3f", eye[0], eye[1], eye[2],
                 target[0], target[1], target[2], fovy);
    int pos = sora_totk_link_pos(p);
    snprintf(out, sizeof out, PROBE_LABEL ": %s update %u world %.2f s verb %d (0x%x) pos %s%.2f %.2f %.2f %s", why,
             sora_totk_updates(), sora_totk_world_s(), g_verb, g_verb, pos ? "" : "? ", p[0], p[1], p[2], cam);
    sora_totk_log(out);
}

__declspec(dllexport) void sora_mod_frame(void) {
    if (!g_calls++) {
        uint64_t state = 0, actor = 0;
        sora_totk_player(&state, &actor);
        char name[16] = "?";
        const char *const *np = actor ? (const char *const *)(uintptr_t)(actor + 0x218) : NULL;
        if (np && *np) memcpy(name, *np, 7), name[7] = 0;
        char out[200];
        snprintf(out, sizeof out, PROBE_LABEL ": first update on thread %lu, state 0x%llx actor 0x%llx named \"%s\"",
                 g_thread, (unsigned long long)state, (unsigned long long)actor, name);
        sora_totk_log(out);
    }
    static int changes;
    if (GetCurrentThreadId() != g_thread) {   // the thread each update runs on: every change, the first 40
        if (++changes <= 40) {
            char out[160];
            snprintf(out, sizeof out, PROBE_LABEL ": thread %lu -> %lu at update %u world %.2f s", g_thread,
                     GetCurrentThreadId(), sora_totk_updates(), sora_totk_world_s());
            sora_totk_log(out);
        }
        g_thread = GetCurrentThreadId();
    }
    int v = sora_totk_verb();
    if (v != g_verb) {
        g_verb = v;
        line("verb");
    } else if (g_calls % EVERY == 0)
        line("tick");
}

__declspec(dllexport) void sora_mod_unload(void) { sora_totk_log(PROBE_LABEL ": unloaded"); }
