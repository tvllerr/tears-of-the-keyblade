// sora_cost_core.h: (s328 costmeter) the MOD COST METER's numbers, shared by Legend of Kairi (runtime/sora_cost.h, the DLL glue)
// and Tears of the Keyblade (tools/sora/driver/sora_totk_cost.h). Pure: no game calls, no clock of its own (the glue gives the
// times), host-tested in test/cost_test.c.
//
// Why (user s328): an fps benchmark said Tears loses 128 -> 46 fps with the mod, his own play disagreed, and nobody could say
// where the mod's time goes. Each frame the glue hands over what the mod spent on its CPU threads, split into buckets that match
// the code, plus the frame time; this keeps a 1 s window (average per frame + the largest frame) and closes it into a CostSnap:
//   draw  = posing / skinning Sora + party + avatars + summons + Heartless (the exe's skin publish, called from the mod's frame)
//           and the KH2 effects' tick, + (Tears) the exe's present-side recording of the mod's passes (draw_present >= 0)
//   logic = the rest of the mod's frame (Sora's tick, mimic / retarget, HUD + menu state, the abilities ...)
//   net   = the co-op net step (recv / SNAP / HELLO, friends' state; their DRAWING counts as draw)
//   mod   = draw + logic + net (CPU ms; the game threads may overlap, so it is not simply "the frames lost")
//   frame = the time from one mod frame call to the next (= the game's frame time while it runs)
//   gpu   = GPU ms of the mod's passes where a timestamp query exists (< 0 = not measured)
// The log line: "[cost] frame 8.1 ms | mod 0.92 (draw 0.31 logic 0.40 net 0.21) max 2.13" (+ "| draw game / present",
// "| gpu" when measured, "| <n> frames"). The Debug page row: its tag "0.92 ms" (the mod's average) and its help line.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum { COST_DRAW, COST_LOGIC, COST_NET, COST_NB };

typedef struct {
    int n;                    // frames in the window
    double frame, frame_max;  // ms: average / largest frame time (frames with a known time only)
    double b[COST_NB];        // ms per frame, by bucket (draw = draw_game + draw_present)
    double mod, mod_max;      // ms per frame: the mod's total, and its largest frame
    double draw_game;         // ms per frame: the draw part on the mod's frame thread
    double draw_present;      // ms per frame: the draw part on the present thread (Tears), < 0 = not measured
    double gpu;               // ms per frame of the mod's GPU passes, < 0 = not measured
    unsigned seq;             // windows closed so far (0 = no snapshot yet)
} CostSnap;

typedef struct {
    double t0;  // the window's start (s), < 0 = not started
    int n, nf, npres, ngpu;
    double frame, frame_max, game, logic, net, present, gpu, mod_max;
    CostSnap snap;  // the last closed window
} CostMeter;

static inline void cost_init(CostMeter *m) {
    *m = (CostMeter){.t0 = -1};
}

// One mod frame: t = a seconds clock; frame_ms = the time since the last call (<= 0: unknown, e.g. the first call);
// draw_game / logic / net = ms on the mod's frame thread; present = ms on the present thread since the last call (< 0 = not
// measured); gpu = ms (< 0 = not measured). -> true when a 1 s window closed (m->snap is new).
static inline bool cost_frame(CostMeter *m, double t, double frame_ms, double draw_game, double logic, double net, double present,
                              double gpu) {
    if (m->t0 < 0 || t < m->t0) {  // (first call, or a clock that went back: a fresh window)
        CostSnap s = m->snap;  // (the last snapshot stays readable)
        *m = (CostMeter){.t0 = t, .snap = s};
    }
    if (draw_game < 0) draw_game = 0;
    if (logic < 0) logic = 0;
    if (net < 0) net = 0;
    double mod = draw_game + logic + net + (present > 0 ? present : 0);
    m->n++;
    if (frame_ms > 0) {
        m->nf++, m->frame += frame_ms;
        if (frame_ms > m->frame_max) m->frame_max = frame_ms;
    }
    m->game += draw_game, m->logic += logic, m->net += net;
    if (present >= 0) m->npres++, m->present += present;
    if (gpu >= 0) m->ngpu++, m->gpu += gpu;
    if (mod > m->mod_max) m->mod_max = mod;
    if (t - m->t0 < 1.0) return false;
    CostSnap s = {.n = m->n, .seq = m->snap.seq + 1};
    double n = m->n;
    s.frame = m->nf ? m->frame / m->nf : 0, s.frame_max = m->frame_max;
    s.draw_game = m->game / n;
    s.draw_present = m->npres ? m->present / n : -1;  // (per mod frame: the present thread's work spread over the window's frames)
    s.b[COST_DRAW] = s.draw_game + (m->npres ? s.draw_present : 0);
    s.b[COST_LOGIC] = m->logic / n, s.b[COST_NET] = m->net / n;
    s.mod = s.b[COST_DRAW] + s.b[COST_LOGIC] + s.b[COST_NET], s.mod_max = m->mod_max;
    s.gpu = m->ngpu ? m->gpu / m->ngpu : -1;
    *m = (CostMeter){.t0 = t, .snap = s};
    return true;
}

// (the Debug page's "Mod Cost" row, sora_camp_dbg.h) the snapshot it shows: set by the glue (LoK: the last window while the game
// ran), NULL = no meter in this build (host tests): "--"
static const CostSnap *g_cost_shown;

// The 1 s log line (no newline). -> its length (snprintf's).
static inline int cost_line(const CostSnap *s, char *b, int cap) {
    int k = snprintf(b, (size_t)cap, "[cost] frame %.1f ms | mod %.2f (draw %.2f logic %.2f net %.2f) max %.2f", s->frame, s->mod,
                     s->b[COST_DRAW], s->b[COST_LOGIC], s->b[COST_NET], s->mod_max);
    if (k >= 0 && k < cap && s->draw_present >= 0)
        k += snprintf(b + k, (size_t)(cap - k), " | draw: game %.2f present %.2f", s->draw_game, s->draw_present);
    if (k >= 0 && k < cap && s->gpu >= 0) k += snprintf(b + k, (size_t)(cap - k), " | gpu %.2f", s->gpu);
    if (k >= 0 && k < cap) k += snprintf(b + k, (size_t)(cap - k), " | frame max %.1f, %d frames", s->frame_max, s->n);
    return k;
}

// The Debug page row (sora_camp_dbg.h "Mod Cost"): tag = the value column (<= 9 chars), help = the help line (<= 63 chars).
// No window closed yet: "--" and a hint.
static inline void cost_row(const CostSnap *s, char *tag, int ntag, char *help, int nhelp) {
    if (!s || !s->seq) {
        snprintf(tag, (size_t)ntag, "--");
        snprintf(help, (size_t)nhelp, "Mod CPU ms per frame (no 1 s sample yet)");
        return;
    }
    snprintf(tag, (size_t)ntag, "%.2f ms", s->mod > 99.99 ? 99.99 : s->mod);
    int k = snprintf(help, (size_t)nhelp, "frame %.1f draw %.2f logic %.2f net %.2f max %.2f", s->frame, s->b[COST_DRAW], s->b[COST_LOGIC],
                     s->b[COST_NET], s->mod_max);
    if (k >= 0 && k < nhelp && s->gpu >= 0) snprintf(help + k, (size_t)(nhelp - k), " gpu %.2f", s->gpu);
}
