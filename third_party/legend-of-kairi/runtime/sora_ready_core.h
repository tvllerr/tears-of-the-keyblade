// sora_ready_core.h (s328 readystate, user pick s328 ~10 pm): the READY-TO-PLAY state, the pure part. Shared: Legend of
// Kairi's sora_ready.h and Tears of the Keyblade's tools/sora/driver/sora_totk_ready.h include it (Tears reads this tree
// through -I, like the other *_core.h). Host test: runtime/test/ready_test.c.
//
// Why: lab scripts timed / acted while the game sat in a menu (s328: a Tears fps run sat in the Dream Weapon picker the
// whole time). The game side picks ONE state per tick from the signals it already has, logs "[ready] <state>" on every
// change and writes a tiny state file next to the game's log (<log minus .log>.ready.txt), so a script can poll it
// cheaply (tools/main/wait_ready.sh). The state file:
//   line 1: the state text, the same as the log ("in-control", "menu pause", "dream-picker pending", "loading" ...)
//   line 2: since_ms=<epoch ms the state began> pid=<game pid> game=<lok|tears> seq=<changes so far>
// Rewritten only on a change (a reader sees since_ms; "how long" = now - since_ms).
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { RDY_NONE = 0, RDY_IN_CONTROL, RDY_MENU, RDY_DREAM, RDY_LOADING, RDY_CUTSCENE, RDY_DEAD, RDY_TITLE, RDY_N };
static const char *const RDY_NAME[RDY_N] = {"none", "in-control", "menu", "dream-picker", "loading", "cutscene", "dead", "title"};

// One tick's signals (each game fills what it has; false / NULL = not so)
typedef struct {
    bool title;          // the title screen is up
    bool loading;        // a load (fade / card / no world / no player yet)
    bool dead;           // Link died: the Game Over stretch until he stands again
    bool cutscene;       // an event: the game owns the player (cutscene, talk, scripted stretch)
    const char *menu;    // a menu is up: which ("pause", "kh2", a screen name ...); NULL = none
    const char *dream;   // the Dream Weapon picker: "" = open, "pending" = opens once Sora stands; NULL = none
} RdyIn;

// The one state. Order: title > loading > dead > menu > dream-picker > cutscene > in-control (a load after Continue is
// "loading" though Link is still dead; the Game Over menu is "dead"; the picker only opens in free play).
static int rdy_pick(const RdyIn *in, const char **which) {
    const char *w = "";
    int st = RDY_IN_CONTROL;
    if (in->title) st = RDY_TITLE;
    else if (in->loading) st = RDY_LOADING;
    else if (in->dead) st = RDY_DEAD;
    else if (in->menu) st = RDY_MENU, w = *in->menu ? in->menu : "?";
    else if (in->dream) st = RDY_DREAM, w = in->dream;
    else if (in->cutscene) st = RDY_CUTSCENE;
    if (which) *which = w;
    return st;
}

// "in-control", "menu pause", "dream-picker pending" (which: no spaces, cut to 31 chars)
static int rdy_text(int st, const char *which, char *out, int n) {
    if (st < 0 || st >= RDY_N) st = RDY_NONE;
    return snprintf(out, (size_t)n, "%s%s%s", RDY_NAME[st], which && *which ? " " : "", which ? which : "");
}

typedef struct {
    int st;               // RDY_* now (RDY_NONE before the first tick)
    char which[32];
    uint64_t since_ms;    // the caller's monotonic ms at the change
    uint64_t since_epoch; // epoch ms at the change (the file's since_ms)
    unsigned seq;         // changes so far
    // the state before the last change, for the log line
    int prev_st;
    char prev_which[32];
    uint64_t prev_for_ms;
} RdyState;

static void rdy_copy_which(char *dst, const char *src) {
    size_t k = 0;
    for (; src && src[k] && k < 31; k++) dst[k] = src[k] == ' ' || src[k] == '\n' || src[k] == '\r' ? '_' : src[k];
    dst[k] = 0;
}

// One tick: true = the state changed (the caller logs and writes the file). now_ms monotonic, epoch_ms wall clock.
static bool rdy_step(RdyState *s, int st, const char *which, uint64_t now_ms, uint64_t epoch_ms) {
    char w[32];
    rdy_copy_which(w, which);
    if (s->seq && st == s->st && !strcmp(w, s->which)) return false;
    s->prev_st = s->seq ? s->st : RDY_NONE;
    memcpy(s->prev_which, s->which, sizeof s->which);
    s->prev_for_ms = s->seq && now_ms >= s->since_ms ? now_ms - s->since_ms : 0;
    s->st = st;
    memcpy(s->which, w, sizeof w);
    s->since_ms = now_ms, s->since_epoch = epoch_ms;
    s->seq++;
    return true;
}

// The log line's text after "[ready] ": "in-control (was loading for 3.2 s, change 4)"
static int rdy_line(const RdyState *s, char *out, int n) {
    char now[48], was[48];
    rdy_text(s->st, s->which, now, sizeof now);
    if (s->seq <= 1) return snprintf(out, (size_t)n, "%s (first state)", now);
    rdy_text(s->prev_st, s->prev_which, was, sizeof was);
    return snprintf(out, (size_t)n, "%s (was %s for %.1f s, change %u)", now, was, (double)s->prev_for_ms / 1000.0, s->seq);
}

// The state file's two lines
static int rdy_file_body(const RdyState *s, unsigned pid, const char *game, char *out, int n) {
    char now[48];
    rdy_text(s->st, s->which, now, sizeof now);
    return snprintf(out, (size_t)n, "%s\nsince_ms=%llu pid=%u game=%s seq=%u\n", now, (unsigned long long)s->since_epoch, pid,
                    game ? game : "?", s->seq);
}

// (s330 review L2) The state file: a change (or a failed write) marks it dirty; a write is TRIED at most every RDY_FLUSH_MS
// (the first one at once). Bounds the file writes if a signal ever flips per frame, and a failed write (a reader / virus
// scanner held the file) is tried again instead of leaving the old state until the next change. wait_ready.sh needs
// 1500 ms of in-control, so the lag is harmless. last_try_ms 0 = never tried; a clock that went back = due.
#define RDY_FLUSH_MS 200
static bool rdy_flush_due(bool dirty, uint64_t now_ms, uint64_t last_try_ms) {
    return dirty && (!last_try_ms || now_ms < last_try_ms || now_ms - last_try_ms >= RDY_FLUSH_MS);
}

// The state file's path from the game's log path (stderr's file): "\\?\" taken off, ".log" -> ".ready.txt" (any other
// name: + ".ready.txt"). 0 = no path (empty log path or too long).
static int rdy_path_from_log(const char *log, char *out, int n) {
    if (!log || !*log || n < 16) return 0;
    if (!strncmp(log, "\\\\?\\", 4) && strncmp(log + 4, "UNC\\", 4)) log += 4;
    size_t l = strlen(log);
    size_t base = l >= 4 && (!strcmp(log + l - 4, ".log") || !strcmp(log + l - 4, ".LOG")) ? l - 4 : l;
    if (base + 11 > (size_t)n) return 0;
    memcpy(out, log, base);
    memcpy(out + base, ".ready.txt", 11);
    return 1;
}
