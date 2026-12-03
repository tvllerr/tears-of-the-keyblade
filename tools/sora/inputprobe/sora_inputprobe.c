// Sora in TotK s319: the input-tap test driver. Once per player update (runtime/sora_host_win.c) it reads the pad tap
// (sora_totk_pad, runtime/sora_input_win.c) and logs every frame with a press, a release or a verb change; it can block
// buttons from the game (sora_totk_block) for the whole run or a window of world time.
//   SORA_INPUTPROBE_BLOCK=<mask>        buttons to block (hex or decimal; 8 = Y). Unset / 0 = no block (vanilla).
//   SORA_INPUTPROBE_FROM=<s> / _TO=<s>  block only while the world clock is in [from, to) seconds (default: always)
// Build: sh tools/sora/inputprobe/build_inputprobe.sh [out dir]
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

typedef struct SoraTotkPad {   // runtime/sora_input.h
    uint32_t size, reads;
    uint64_t held, pressed, released;
    int32_t lx, ly, rx, ry;
    uint64_t blocked, seq;
} SoraTotkPad;

__declspec(dllimport) double sora_totk_world_s(void);
__declspec(dllimport) void sora_totk_log(const char *msg);
__declspec(dllimport) unsigned sora_totk_updates(void);
__declspec(dllimport) int sora_totk_verb(void);
__declspec(dllimport) int sora_totk_pad(SoraTotkPad *out);
__declspec(dllimport) void sora_totk_block(uint64_t mask);

static const char *const names[24] = {"A", "B", "X", "Y", "LCLICK", "RCLICK", "L", "R", "ZL", "ZR", "PLUS", "MINUS",
                                      "LEFT", "UP", "RIGHT", "DOWN", "SL<", "SL^", "SL>", "SLv", "SR<", "SR^", "SR>", "SRv"};

static void bits(char *out, size_t n, uint64_t b) {
    out[0] = 0;
    if (!b) { snprintf(out, n, "-"); return; }
    for (int i = 0; i < 24; i++)
        if (b >> i & 1) {
            size_t l = strlen(out);
            snprintf(out + l, n - l, "%s%s", l ? "+" : "", names[i]);
        }
}

static uint64_t g_mask;
static double g_from = -1e9, g_to = 1e9;
static unsigned g_calls, g_frames_with_reads, g_zero_read_frames, g_max_reads, g_v57, g_verb_changes;
static int g_verb = -2;

static void summary(const char *why) {
    char out[300];
    snprintf(out, sizeof out, "inputprobe: %s: updates %u, frames with reads %u, without %u, max reads/frame %u, verb "
             "57 seen in %u updates, %u verb changes, block %#llx", why, g_calls, g_frames_with_reads, g_zero_read_frames,
             g_max_reads, g_v57, g_verb_changes, (unsigned long long)g_mask);
    sora_totk_log(out);
}

__declspec(dllexport) void sora_mod_frame(void) {
    if (!g_calls++) {
        const char *m = getenv("SORA_INPUTPROBE_BLOCK"), *f = getenv("SORA_INPUTPROBE_FROM"),
                   *t = getenv("SORA_INPUTPROBE_TO");
        g_mask = m ? strtoull(m, NULL, 0) : 0;
        if (f) g_from = atof(f);
        if (t) g_to = atof(t);
        char out[160];
        snprintf(out, sizeof out, "inputprobe: start, block %#llx from %.1f to %.1f s", (unsigned long long)g_mask,
                 g_from, g_to);
        sora_totk_log(out);
    }
    double w = sora_totk_world_s();
    uint64_t want = (w >= g_from && w < g_to) ? g_mask : 0;
    if (g_mask) sora_totk_block(want);   // renewed every update (no block call at all when the mask is 0 = vanilla)
    SoraTotkPad p = {.size = sizeof p};
    int ok = sora_totk_pad(&p);
    if (p.reads) g_frames_with_reads++;
    else g_zero_read_frames++;
    if (p.reads > g_max_reads) g_max_reads = p.reads;
    int v = sora_totk_verb();
    if (v == 57) g_v57++;
    int verb_changed = v != g_verb;
    if (verb_changed && g_verb != -2) g_verb_changes++;
    g_verb = v;
    if (p.pressed || p.released || verb_changed) {
        char h[128], pr[128], rl[128], bl[128], out[600];
        bits(h, sizeof h, p.held), bits(pr, sizeof pr, p.pressed), bits(rl, sizeof rl, p.released);
        bits(bl, sizeof bl, p.blocked);
        snprintf(out, sizeof out, "inputprobe: update %u world %.3f ok %d reads %u seq %llu held %s pressed %s released "
                 "%s sticks %d %d %d %d blocked %s verb %d%s", sora_totk_updates(), w, ok, p.reads,
                 (unsigned long long)p.seq, h, pr, rl, p.lx, p.ly, p.rx, p.ry, bl, v, verb_changed ? " (verb change)" : "");
        sora_totk_log(out);
    }
    if (g_calls % 300 == 0) summary("tick");
}

__declspec(dllexport) void sora_mod_unload(void) {
    if (g_mask) sora_totk_block(0);
    summary("unload");
}
