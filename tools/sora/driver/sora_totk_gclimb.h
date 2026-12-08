// Sora in TotK (Tears of the Keyblade), s324 polish (gap audit F12): the pure part of Legend of Kairi's "glideclimb 2", the
// glide->climb hand-over's X pulses and the stray-paraglider close. Used by sora_totk_kh2glide.h (kh2g_climb starts it,
// kh2g_gcl_tick runs it once per update); no game call here (host test gclimb_test.c).
// LoK (D:/SoraBotW/src/sw-a41 runtime/sora.c, s88 b3-climb A + review, same rules and numbers):
//   :2258-2264  glideclimb 0 = the old rule only (the glide stopped 6 frames), 1 = + the wall ray starts the try at once,
//               2 = + if Link has not grabbed after GCL_X_AFTER presents, X pulses (BotW's paraglider: a paraglider pushed
//               into a wall grabs it) and a stray paraglider is closed again (B tap) if no climb came. LoK default 2.
//   :2271       GCL_X_AFTER 8 presents into the try (LoK's own GUESS: the no-X try grabbed in s47 / s52 logs)
//   :2486-2499  pad_tap: X only for a WALL-RAY try (a glide stalled by a headwind or an enemy's body passes the "stopped"
//               rule too, and X there would open the paraglider in mid-air), not in a menu, from GCL_X_AFTER presents into
//               the try to its end, every other 4 presents (now / 4 % 2 == 0); B while now < g_gcl_cancel_until
//   :8695-8705  a grab (Link's climb state) ends the try at once (its X pulses would be the climbing jump); the watch
//               (try start + CLIMB_TRY + 60 presents) ends on a grab or its time; Link still in the paraglider 2 presents
//               after the try = the close: B for 4 presents, one log line
//   :9053       the watch starts only for glideclimb >= 2 and a wall-ray try
// Tears differences: presents = world seconds x 60 (sora_totk_world_s, as the driver's other present counts); "a climb" =
// Link's verb in the climb phase (68-71, 96: sora_totk.c verb_phase PH_CLIMB), "the paraglider" = the glide phase (94
// ParasailGlide / 95 AnimalGlide, LoK's state 0x8002); the presses reach TotK through sora_totk_inject (after the block).
// LoK's s89b "held B eaten after a grab" needs nothing here: Tears' block keeps a button held while blocked blocked until it
// is let go (runtime/sora_input_win.c g_sticky), and the KH2 glide blocks its button (sora_totk_move.h move_block_extra).
// NOT ported: LoK glideclimb 1's stick pointed INTO the wall while Link has the pad (pad_tap's lx / ly): Tears has no driver
// stick write for players (sora_totk_test_stick is a TEST AID), so the player's own stick goes to TotK (a question).
#pragma once
#include <stdbool.h>

#define GCL_X_AFTER 8          // presents into the try before the X pulses (LoK :2271)
#define GCL_WATCH_MORE 60      // presents after the try's end the watch lasts (LoK :9053, CLIMB_TRY + 60)
#define GCL_CANCEL_WAIT 2      // presents after the try's end before a paraglider counts as stray (LoK :8702)
#define GCL_CANCEL_LEN 4       // presents B is held (LoK :8703)

enum { GCL_X = 1, GCL_B = 2, GCL_GRAB_END = 4, GCL_WATCH_GRAB = 8, GCL_WATCH_CLOSE = 16, GCL_WATCH_TIME = 32, GCL_B_START = 64 };

typedef struct {
    bool pulse;            // this try pulses X (glideclimb 2 + a wall-ray try; LoK g_climb_air with g_gcl_dir set)
    double t0, until;      // world s: the try's start / end (the caller's MV.climb_until)
    double watch_until;    // world s, 0 = no watch (LoK g_gcl_watch_until)
    double cancel_until;   // world s: B held until (LoK g_gcl_cancel_until)
} GclState;

static long gcl_present(double t) { return (long)(t * 60.0 + 1e-6); }

// a glide climb try starts (LoK :9051-9053): mode = glideclimb, by_ray = the wall ray started it, until = its end
static void gcl_start(GclState *g, int mode, bool by_ray, double t, double until) {
    g->pulse = mode >= 2 && by_ray;
    g->t0 = t, g->until = until;
    g->watch_until = mode >= 2 && by_ray ? until + GCL_WATCH_MORE / 60.0 : 0;
}

// one update at world s t. climb / para = Link's verb is a climb / his paraglider, menu = a menu screen is open (no presses).
// Returns GCL_* bits: X = X held for TotK this update, B = B held (the close), GRAB_END = the try ends now (Link grabbed:
// the caller sets its try end to t), WATCH_* = the watch ended (log), B_START = the close started (log)
static int gcl_step(GclState *g, double t, bool climb, bool para, bool menu) {
    int out = 0;
    bool in_try = t < g->until;
    if (g->pulse && in_try && climb) g->until = t, in_try = false, g->pulse = false, out |= GCL_GRAB_END;   // (LoK :8695)
    if (!in_try) g->pulse = false;
    if (g->watch_until > 0) {   // (LoK :8698-8705)
        if (t >= g->watch_until || climb) out |= t < g->watch_until ? GCL_WATCH_GRAB : GCL_WATCH_TIME, g->watch_until = 0;
        else if (para && t >= g->until + GCL_CANCEL_WAIT / 60.0)
            g->cancel_until = t + GCL_CANCEL_LEN / 60.0, g->watch_until = 0, out |= GCL_WATCH_CLOSE | GCL_B_START;
    }
    if (!menu) {
        long n = gcl_present(t);
        if (g->pulse && in_try && n >= gcl_present(g->t0) + GCL_X_AFTER && n / 4 % 2 == 0) out |= GCL_X;   // (LoK :2497)
        if (t < g->cancel_until) out |= GCL_B;   // (LoK :2499)
    }
    return out;
}
