// Sora in TotK (s320 menu A2): the probe for the paused tick and the press inject. A driver DLL with no Sora in it:
// sora_mod_frame (player update) + sora_mod_present (the present's paused tick, runtime/sora_present.h) log what they see,
// and sora_totk_inject (runtime/sora_input.h) presses + / B for the game, so one scripted run answers:
//   - does sora_mod_present run while TotK's pause is open, how often, and does it stop when the world runs again?
//   - does the game read the pad while paused (inject counts game reads)?
//   - does an injected + open TotK's pause (PauseMenuBG_00 / Pouch_00) and close it again? does B close it?
//   - does an inject reach the game through a full block renewed from the paused tick?
// Cycles (each waits for free play, world flags 0, for 2 s first; a step that does not happen in 4 s is logged + skipped):
//   1  + opens, + closes             (no block)
//   2  + opens, B closes             (full block renewed from the paused tick while paused)
//   3  + opens, + closes             (full block renewed from the paused tick while paused)
//   4  + opens, + closes             (no block; each inject only 1 game read long)
// Build: sh tools/sora/pauseprobe/build.sh [game dir]. Log lines: "pauseprobe:" ([sora] tag).
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

#define sora_totk_pad sora_totk_pad_exe_side_
#define sora_totk_block sora_totk_block_exe_side_
#define sora_totk_inject sora_totk_inject_exe_side_
#include "../../../runtime/sora_input.h"
#undef sora_totk_pad
#undef sora_totk_block
#undef sora_totk_inject
#include "../../../runtime/sora_present.h"

__declspec(dllimport) int sora_totk_pad(SoraTotkPad *out);
__declspec(dllimport) void sora_totk_block(uint64_t mask);
__declspec(dllimport) void sora_totk_inject(uint64_t mask, int reads);
__declspec(dllimport) void sora_totk_log(const char *msg);
__declspec(dllimport) unsigned sora_totk_updates(void);
__declspec(dllimport) double sora_totk_world_s(void);
__declspec(dllimport) unsigned sora_totk_world_flags(void);
__declspec(dllimport) int sora_totk_screens(char *out, int n);
__declspec(dllimport) int sora_totk_since_update_ms(void);
__declspec(dllimport) int sora_totk_update_gap_ms(void);

#define B_A (1ull << 0)
#define B_B (1ull << 1)
#define B_PLUS (1ull << 10)
#define BLOCK_ALL 0xffffffull   // buttons + both sticks
#define TAP_READS 4

enum { WAIT_FREE, OPENING, PAUSED, CLOSING, DONE };
static const struct { uint64_t close; int block, reads; const char *name; } k_cycle[] = {
    {B_PLUS, 0, TAP_READS, "1: + opens, + closes, no block"},
    {B_B, 1, TAP_READS, "2: + opens, B closes, full block from the paused tick"},
    {B_PLUS, 1, TAP_READS, "3: + opens, + closes, full block from the paused tick"},
    {B_PLUS, 0, 1, "4: + opens, + closes, no block, 1-read injects"},
};
#define CYCLES (int)(sizeof k_cycle / sizeof *k_cycle)

static int g_cycle, g_state = WAIT_FREE, g_b_retry;
static ULONGLONG g_t0;          // when the current state began (ms)
static ULONGLONG g_inject_t;    // when the last inject was sent
static ULONGLONG g_free_since;  // free play since (0 = not free)
static char g_screens[512];
static unsigned g_present_calls, g_present_total, g_paused_reads, g_paused_pad_calls;
static ULONGLONG g_present_first, g_present_last;
static DWORD g_present_thread;

static void LOG(const char *fmt, ...) {
    char b[700];
    va_list ap;
    va_start(ap, fmt);
    int n = snprintf(b, sizeof b, "pauseprobe: ");
    vsnprintf(b + n, sizeof b - (size_t)n, fmt, ap);
    va_end(ap);
    sora_totk_log(b);
}

static void enter(int st) {
    g_state = st;
    g_t0 = GetTickCount64();
}

// a screen change: logged with the time since the last inject
static void screens_watch(const char *where) {
    char s[512];
    int n = sora_totk_screens(s, sizeof s);
    if (strcmp(s, g_screens)) {
        LOG("%s screens (%d open, %llu ms after the last inject, flags %u): %s", where, n,
            g_inject_t ? GetTickCount64() - g_inject_t : 0ull, sora_totk_world_flags(), s);
        snprintf(g_screens, sizeof g_screens, "%s", s);
    }
}
static int paused_screen(void) { return strstr(g_screens, "PauseMenuBG_00") || strstr(g_screens, "Pouch_00"); }

static void inject(uint64_t mask, const char *why) {
    g_inject_t = GetTickCount64();
    sora_totk_inject(mask, k_cycle[g_cycle].reads);
    LOG("cycle %s: inject %#llx (%d reads): %s", k_cycle[g_cycle].name, (unsigned long long)mask, k_cycle[g_cycle].reads,
        why);
}

__declspec(dllexport) void sora_mod_frame(void) {
    static unsigned calls;
    ULONGLONG now = GetTickCount64();
    if (!calls++) LOG("first update (world %.2f s), thread %lu", sora_totk_world_s(), GetCurrentThreadId());
    SoraTotkPad pad = {.size = sizeof pad};
    sora_totk_pad(&pad);   // (keeps the "since the last call" window short; the paused tick reads its own)
    screens_watch("update");
    if (g_present_calls) {
        LOG("world runs again: update gap %d ms; paused tick: %u calls in %llu ms on thread %lu (update thread %lu), "
            "%u game pad reads in %u pad calls while paused",
            sora_totk_update_gap_ms(), g_present_calls, g_present_last - g_present_first, g_present_thread,
            GetCurrentThreadId(), g_paused_reads, g_paused_pad_calls);
        g_present_calls = g_paused_reads = g_paused_pad_calls = 0;
    }
    unsigned fl = sora_totk_world_flags();
    g_free_since = fl ? 0 : g_free_since ? g_free_since : now;
    if (g_cycle >= CYCLES) return;
    switch (g_state) {
    case WAIT_FREE:
        if (g_free_since && now - g_free_since > 2000 && sora_totk_updates() > 60) {
            inject(B_PLUS, "open TotK's pause");
            enter(OPENING);
        }
        break;
    case OPENING:   // still updating: the pause did not open (yet)
        if (now - g_t0 > 4000) {
            LOG("cycle %s: + did NOT stop the player update in 4 s (screens: %s)", k_cycle[g_cycle].name, g_screens);
            g_cycle++, enter(WAIT_FREE);
        }
        break;
    case PAUSED:
    case CLOSING:   // an update ran: the world is back
        LOG("cycle %s: the world runs again %llu ms after the close inject (state %s)", k_cycle[g_cycle].name,
            g_inject_t ? now - g_inject_t : 0ull, g_state == CLOSING ? "closing" : "paused, no close sent");
        if (g_state == CLOSING) {
            sora_totk_block(0);
            g_cycle++;
            g_b_retry = 0;
            if (g_cycle >= CYCLES) LOG("all %d cycles done (%u paused ticks in all)", CYCLES, g_present_total);
        }
        enter(WAIT_FREE);
        break;
    }
}

__declspec(dllexport) void sora_mod_present(void) {
    ULONGLONG now = GetTickCount64();
    if (!g_present_calls++) {
        g_present_first = now;
        g_present_thread = GetCurrentThreadId();
        LOG("paused tick #1 of this pause: since update %d ms, thread %lu, world %.2f s, flags %u", sora_totk_since_update_ms(),
            g_present_thread, sora_totk_world_s(), sora_totk_world_flags());
    }
    g_present_last = now;
    g_present_total++;
    g_free_since = 0;   // (the world stands still: free play starts over when it runs again)
    SoraTotkPad pad = {.size = sizeof pad};
    sora_totk_pad(&pad);
    g_paused_reads += pad.reads;
    g_paused_pad_calls++;
    if (pad.pressed) LOG("paused: the player pressed %#llx (blocked %#llx)", (unsigned long long)pad.pressed,
                         (unsigned long long)pad.blocked);
    screens_watch("paused tick");
    if (g_present_calls % 120 == 0)
        LOG("paused tick #%u: since update %d ms, %u game pad reads so far", g_present_calls, sora_totk_since_update_ms(),
            g_paused_reads);
    if (g_cycle >= CYCLES) return;
    if (k_cycle[g_cycle].block && (g_state == PAUSED || g_state == CLOSING)) sora_totk_block(BLOCK_ALL);
    switch (g_state) {
    case OPENING:
        LOG("cycle %s: the player update stopped %llu ms after the open inject", k_cycle[g_cycle].name, now - g_inject_t);
        enter(PAUSED);
        break;
    case PAUSED:
        if (now - g_t0 > 2500 && paused_screen()) {
            inject(k_cycle[g_cycle].close, "close TotK's pause");
            enter(CLOSING);
        } else if (now - g_t0 > 6000) {
            LOG("cycle %s: no pause screen in 6 s (screens: %s): + to close", k_cycle[g_cycle].name, g_screens);
            inject(B_PLUS, "fallback close");
            enter(CLOSING);
        }
        break;
    case CLOSING:   // still paused
        if (now - g_t0 > 3000) {
            LOG("cycle %s: still paused 3 s after inject %#llx (screens: %s)", k_cycle[g_cycle].name,
                (unsigned long long)k_cycle[g_cycle].close, g_screens);
            if (++g_b_retry <= 2) inject(k_cycle[g_cycle].close, "again");
            else inject(B_PLUS, "fallback close with +");
            g_t0 = now;
        }
        break;
    }
}

__declspec(dllexport) void sora_mod_unload(void) { sora_totk_block(0); }
