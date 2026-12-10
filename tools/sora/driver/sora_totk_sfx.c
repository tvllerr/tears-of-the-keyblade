// Sora in TotK (Tears of the Keyblade), step 8: KH2's sound effects in the driver DLL.
//
// The player is Sora in BotW's own runtime/sora_sfx.c (D:/SoraBotW/src/sw-a41, read only), built UNCHANGED into the
// driver: tools/sora/build_driver.sh copies it next to nothing else (a temp folder) so its quoted includes "hle.h",
// "settings.h", "sora_path.h" come from tools/sora/driver/sfx_shim/ instead of BotW's exe headers. One fix, both games.
//
// Why SDL3 in the DLL (not TotK's audio renderer): TotK's runtime/audio_mixer.c already plays the game through an SDL3
// audio stream of the same SDL3.dll (game/SDL3.dll); sora_sfx.c opens a second logical stream on the default playback
// device and SDL mixes the two, exactly as in BotW. Nothing of TotK's own audio path is touched, no exe change, and the
// DLL hot-reloads. (TotK's renderer would need the game's own voice / wave-buffer structures: an exe hook for no gain.)
//
// Env (TotK names, mapped onto sora_sfx.c's own before its first call):
//   TOTK_SORA_SFX=<path>|0    sfx.bin (default D:/SoraBotW/data/sfx/sfx.bin; 0 = silent)
//   TOTK_SORA_SFX_GAIN=<g>    extra gain (default 1)
//   TOTK_SORA_SFX_LOG=1       one line per sound played
//   TOTK_VOLUME=<percent>     the player's master volume (as audio_mixer.c host_volume; env only, the ini is not read)
//   TOTK_AUDIO=none           no sound device: Sora stays silent too
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "settings.h"  // (sfx_shim)

Settings g_settings = {1.0f};

__declspec(dllimport) void sora_totk_log(const char *msg);

void sora_totk_sfx_log(const char *fmt, ...) {
    char out[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(out, sizeof out, fmt, ap);
    va_end(ap);
    size_t l = strlen(out);
    if (l && out[l - 1] == '\n') out[l - 1] = 0;
    sora_totk_log(out);
}

// sora_sfx.c pans by Link's body and the camera (BotW's linkpos.c). The driver passes no position (Sora IS the listener's
// body in TotK's third-person camera), so these are never asked for a pan; false = centred.
#include <stdbool.h>
#ifndef SORA_TOTK_NET
bool linkpos_link_pos(float p[3]) { (void)p; return false; }
bool linkpos_camera_fwd(float f[2]) { (void)f; return false; }
#else
// (s324 tcoop02, co-op driver only) a co-op friend's sounds (sora_totk_netav.h: his motion sounds + sound events) set
// g_tnet_sfx_listener around their calls: then LoK's own listener answers (Link's feet = sora_totk_link_pos, the camera's
// forward in x / z = sora_totk_camera's eye -> target), so sora_sfx.c's spatial() pans them and gives them LoK's distance
// falloff (gain 1 within 2 m, then 2 / d). Every other sound stays centred, exactly as the single-player driver's.
#include <stdint.h>
__declspec(dllimport) int sora_totk_link_pos(float xyz[3]);
__declspec(dllimport) int sora_totk_camera(double eye[3], double target[3], float *fovy);
int g_tnet_sfx_listener;
bool linkpos_link_pos(float p[3]) { return g_tnet_sfx_listener && sora_totk_link_pos(p); }
bool linkpos_camera_fwd(float f[2]) {
    double e[3], t[3];
    if (!g_tnet_sfx_listener || !sora_totk_camera(e, t, NULL)) return false;
    f[0] = (float)(t[0] - e[0]), f[1] = (float)(t[2] - e[2]);
    return true;
}
// LoK sora.c sfx_event_g / sfx_play_at_g: sora_sfx.c's own two calls are renamed in it (its internal calls stay local, as
// LoK's sora_sfx.c is its own unit there); the driver's calls reach the wrappers below, which tell the co-op driver
#define sora_sfx_event sora_sfx_event_local
#define sora_sfx_play_at sora_sfx_play_at_local
#endif

#include "sora_sfx.c"  // (copied by build_driver.sh from $SORA_BOTW_SRC/runtime)

#ifdef SORA_TOTK_NET
#undef sora_sfx_event
#undef sora_sfx_play_at
void (*g_tnet_sfx_note)(int id, float gain, const float *pos, const char *name);   // (sora_totk_net.h tnet_frame sets it)
int sora_sfx_event(const char *name, float gain) {
    int h = sora_sfx_event_local(name, gain);
    if (g_tnet_sfx_note && name) g_tnet_sfx_note(-1, gain, NULL, name);
    return h;
}
int sora_sfx_play_at(int id, float gain, const float pos[3]) {
    int h = sora_sfx_play_at_local(id, gain, pos);
    if (g_tnet_sfx_note) g_tnet_sfx_note(id, gain, pos, NULL);
    return h;
}
#endif

// The TotK env onto sora_sfx.c's names; call once before any sora_sfx_* call.
void sora_totk_sfx_setup(void) {
    static const char *const map[][2] = {{"TOTK_SORA_SFX", "SAVAGEWIND_SORA_SFX"},
                                         {"TOTK_SORA_SFX_GAIN", "SAVAGEWIND_SORA_SFX_GAIN"},
                                         {"TOTK_SORA_SFX_LOG", "SAVAGEWIND_SORA_SFX_LOG"}};
    for (size_t i = 0; i < sizeof map / sizeof *map; i++) {
        const char *v = getenv(map[i][0]);
        if (v && *v) _putenv_s(map[i][1], v);
    }
    const char *a = getenv("TOTK_AUDIO");
    if (a && !strcmp(a, "none")) _putenv_s("SAVAGEWIND_NO_AUDIO", "1");
    const char *v = getenv("TOTK_VOLUME");
    if (v && *v) {
        double pct = atof(v);
        g_settings.volume = (float)((pct < 0 ? 0 : pct > 100 ? 100 : pct) / 100);
    }
}

// Hot reload (runtime/sora_host_win.c keeps the old copy loaded, but its stream would keep mixing): close the stream,
// so the next copy opens its own. Safe when nothing was opened.
void sora_totk_sfx_shutdown(void) {
    if (G.stream) SDL_DestroyAudioStream(G.stream), G.stream = NULL;  // (stops the device callback first)
    if (G.lock) SDL_DestroyMutex(G.lock), G.lock = NULL;
    if (G.state > 0) SDL_QuitSubSystem(SDL_INIT_AUDIO);  // (balances init's SDL_InitSubSystem)
    free(G.pack), free(G.cycle);
    G.pack = NULL, G.cycle = NULL, G.state = 0;
}
