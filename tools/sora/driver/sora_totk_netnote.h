// Sora in TotK (Tears of the Keyblade), co-op row C4 (s328 helper twarp, report D:/SoraBotW/recon/s328/S328_HELPER_TWARP.md):
// Legend of Kairi's net note line on the Tears HUD. LoK (sw-a41 runtime/sora_warp.h net_hud_say / net_note_busy / warp_note_*,
// set as g_nudp_hud + g_net_note_busy in warp_tick) shows on one line, centred near the top of KH2's 512 x 416 frame:
//   "<name> joined the room" / "<name> left the room" (sora_net_roomnote.h nrn_tick, one at a time, waiting while a note shows)
//   "No answer from <name>: check Tailscale ..."      (the one-time 10 s quiet hint, same queue)
//   "No room key ..." / "Someone with a wrong room key tried to join" / "Friend runs <rel>, you run <rel>" (sora_net_udp.h nudp_hud)
//   "<name> warped to you"                            (the warp to a friend, sora_totk_netwarp.h, when that is on)
// Before s328 Tears never set g_nudp_hud: all of these went to the log only ("[net] room note: ..."), nothing on screen.
// Same look as LoK warp_note_compose: the camp font (mkc_seq, as the revive / duel text), scale 0.5 (shrunk to fit 480 px),
// white text on a 0x60-alpha black box, x centred (LoK warpnx -1), y 34 (LoK warpny), shown WN_SHOW_MS (4 s) with the last
// WN_FADE_MS (0.6 s) fading (LoK sora_warp_core.h wn_alpha, in through sora_net_warp.h).
// The one HUD notice slot (the exe's sora_hud_notice) is shared: kairi-diag's notice wins (LoK), and the revive's text wins
// (LoK draws rv_tick after warp_tick, so the revive's call is the frame's last; Tears' rv_tick runs BEFORE tnet_frame, so the
// note yields while RV.notice_sent instead). The duel's text draws after this (du_frame), as LoK.
// Tears-only (no LoK answer, GUESS-free reason): TotK's pause stops the world update and the driver's HUD calls with it, so the
// note's 4 s count only world updates (tnn_draw, from tnet_frame); while paused the line reads "busy", so the room notes wait in
// LoK's own queue (NRN_Q, dropped after LoK's 15 s) instead of fading behind the menu. LoK's 10 s hint names "Savage Wind":
// the Tears line names "totk.exe" instead (tnn_say, the only text change).
// TOTK_SORA_NET_NOTE=0|1 (default TNN_DEFAULT 1 = LoK, which has no key: user s292 "joined + left, yes"); 0 = the log only, as
// before s328 (g_nudp_hud / g_net_note_busy stay NULL: exactly the old calls). Read once at tnet_frame's first run.
// Co-op driver only (SORA_TOTK_NET, included by sora_totk_net.h after sora_totk_netrevive.h). Game thread only.
#pragma once
#include "sora_totk_netnote_core.h"   // (the pure parts: tnn_text, tnn_alpha, tnn_dt; netnote_test.c)

#ifndef TNN_DEFAULT
#define TNN_DEFAULT 1
#endif
#define TNN_SCALE 0.5f   // (LoK WARP_NOTE_SCALE)
#define TNN_NQ 128       // (LoK WARP_NOTE_NQ)
#define TNN_Y 34.0f      // (LoK g_warp_ny default)
#define TNN_MAX_W 480.0f // (LoK neon s304-5: long hints stay inside a 4:3 512 px frame)

static int g_tnn_on = TNN_DEFAULT;

static struct {
    char note[112];   // (LoK WP.note)
    bool active;      // a note is up (its age < WN_SHOW_MS)
    uint64_t age;     // ms of world updates since it came (the pause does not count)
    uint64_t last;    // the tick of the last tnn_draw (0 = none yet)
    bool sent;        // our quads are in the notice slot
    uint32_t said, shown;
    void (*notice)(const TcQuad *, int);
#ifndef SORA_TOTK_NO_CAMP
    SoraHudQuad q[TNN_NQ];
    TcQuad tq[TNN_NQ];
#endif
    int nq;
} TNN;

static bool tnn_font_ok(void) {
#ifndef SORA_TOTK_NO_CAMP
    return mkc_seq() != NULL;
#else
    return false;
#endif
}

// ---- LoK net_hud_say: the UDP path's notes + the room notes (g_nudp_hud) ----
static void tnn_show(const char *txt, const char *tag) {   // (tag: the log line's, "[net]" / "[warp]" as LoK)
    tnn_text(TNN.note, sizeof TNN.note, txt);
    TNN.active = TNN.note[0] != 0, TNN.age = 0, TNN.said++;
    LOG("%s note: \"%s\"%s", tag, TNN.note, tnn_font_ok() ? "" : " (no font: log only)");
}
static void tnn_say(const char *txt) { tnn_show(txt, "[net]"); }
// LoK net_note_busy (g_net_note_busy): a note still shows. (s330 review T4) A pause does not hold the queue: LoK's line shows
// "X joined" with a menu open; the age counts world updates only, so a note taken while paused shows its full 4 s after
static bool tnn_busy(void) { return TNN.active; }

// ---- the line (LoK warp_note_compose, the Tears quads) ----
static void tnn_compose(float alpha) {
    TNN.nq = 0;
#ifndef SORA_TOTK_NO_CAMP
    const CampSeq *seq = mkc_seq();
    if (!seq) return;
    uint8_t m[112];
    int n = 0;
    for (int i = 0; TNN.note[i] && n < 108; i++) {
        uint8_t b = TNN.note[i] == ' ' ? 0x01 : cs_ascii(seq, TNN.note[i]);
        if (b) m[n++] = b;
    }
    if (!n) return;
    float sc = TNN_SCALE, w = 0, h = 0;
    cs_text(seq, NULL, m, n, 0, 0, sc, NULL, &w, &h);
    if (w > TNN_MAX_W) {
        sc = TNN_SCALE * (TNN_MAX_W / w);
        cs_text(seq, NULL, m, n, 0, 0, sc, NULL, &w, &h);
    }
    float x0 = 256.0f - w * 0.5f, y0 = TNN_Y;
    SoraHudQuad *b = &TNN.q[0];
    memset(b, 0, sizeof *b);
    const float bx0 = x0 - 6, bx1 = x0 + w + 6, by0 = y0 - 3, by1 = y0 + h + 2;
    b->x[0] = bx0, b->y[0] = by0, b->x[1] = bx1, b->y[1] = by0, b->x[2] = bx0, b->y[2] = by1, b->x[3] = bx1, b->y[3] = by1;
    uint32_t ba = (uint32_t)(0x60 * alpha + 0.5f);
    for (int k = 0; k < 4; k++) b->col[k] = ba << 24;
    b->tex = 2;
    CsOut o = {TNN.q, 1, TNN_NQ};
    const float tc[4] = {1, 1, 1, alpha};   // (LoK: white, as KH2's information line; GUESS on the exact look)
    cs_text(seq, &o, m, n, x0, y0, sc, tc, NULL, NULL);
    for (int i = 0; i < o.n; i++) tc_quad_from_lok(&TNN.tq[i], &TNN.q[i]);
    TNN.nq = o.n;
#else
    (void)alpha;
#endif
}
// the slot is someone else's this frame: kairi-diag's notice (LoK) or the revive's text (see the top)
static bool tnn_slot_taken(void) { return KDG.shown_kind || RV.notice_sent; }

// every tnet_frame (world updates only; LoK warp_note_tick)
static void tnn_draw(uint64_t now) {
    uint64_t dt = tnn_dt(TNN.last, now);
    TNN.last = now;
    if (TNN.active) TNN.age += dt;
    float al = TNN.active ? tnn_alpha(TNN.age) : 0;
    if (al <= 0) {
        if (TNN.sent && TNN.notice && !tnn_slot_taken()) TNN.notice(NULL, 0);
        TNN.sent = false, TNN.active = false;
        return;
    }
    if (!TNN.notice) TNN.notice = (void (*)(const TcQuad *, int))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_hud_notice");
    if (!TNN.notice || tnn_slot_taken()) return;
    tnn_compose(al);
    if (!TNN.nq) return;
    if (!TNN.sent) TNN.shown++;
#ifndef SORA_TOTK_NO_CAMP
    TNN.notice(TNN.tq, TNN.nq), TNN.sent = true;
#endif
}

// tnet_frame's first run: hand LoK's net core the line (TOTK_SORA_NET_NOTE)
static void tnn_init(void) {
    const char *e = sora_totk_cfg("TOTK_SORA_NET_NOTE");
    if (e && *e) g_tnn_on = *e != '0';
    if (g_tnn_on) g_nudp_hud = tnn_say, g_net_note_busy = tnn_busy;
    LOG("[tnet] net notes (joined / left the room, room key, release): %s (TOTK_SORA_NET_NOTE, default %d)",
        g_tnn_on ? "on the HUD (LoK's note line)" : "the log only", TNN_DEFAULT);
}
static void tnn_unload(void) {
    if (TNN.sent && TNN.notice && !tnn_slot_taken()) TNN.notice(NULL, 0);
    TNN.sent = false;
    g_nudp_hud = NULL, g_net_note_busy = NULL;
}
