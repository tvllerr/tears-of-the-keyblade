// Sora in TotK (Tears of the Keyblade), s323 screens (gap audit H4, LOKBUGS row 8): the on-screen "Sora's model can't be
// drawn" notice. Port of Legend of Kairi's runtime/sora_diag.h (D:/SoraBotW/src/sw-a41, s183 kairi-diag): a tester who sees
// no body gets the reason on the screenshot. The decision is LoK's own pure core, runtime/sora_diag_core.h (dgc_tick +
// dgc_wrap, compiled from the Legend of Kairi tree on the driver's -I list, host-tested there in test/diag_test.c); the
// reasons come from the exe (runtime/sora_draw_win.c sora_draw_diag: the first latched draw failure "D<n> text", else the
// latest skip "DC / DD") and from this DLL (E1 never posed, E2 no Link). The text is composed with KH2's sys font (the camp
// font savept / the Reaction Commands use, camp_seq.bin) and handed to the exe's sora_hud_notice (runtime/sora_camp_win.c,
// s323: drawn last, bottom-left of KH2's 512 x 416 frame, over everything; gone 3 presents after the last call).
// What LoK does and Tears does the same: DG_NODRAW = the driver posed the body > 5 s but the exe drew nothing; DG_NOPOSE =
// playing > 30 s without one pose; DG_NOLINK = a world > 20 s without Link's position; timers reset on a stall > 1.5 s
// (a pause / load never counts); the text recomposed only when it changes, logged 5 times at most; "recovered" logged 3 times.
// Tears differences: the message names Tears of the Keyblade, its log (logs\totk.log) and the GitHub issues page (the
// installer's bake error wording, s322: no personal name; s324 polish L1: + LoK's "or the bug report zip", the zip of the
// install's Make bug report.bat, tools/sora/installer/bugreport.py). Tears also shows
// Link again after NODRAW_SHOW updates without a drawn Sora (sora_totk.c, s319): the notice comes on top of that.
// The flags: posed = the update reached the driver's draw (sora_mod_frame's end: every update with a world poses Sora,
// pose_draw / the mimic / a summon's call), playing = Link found, life > 0 and no load (set before the frame's early
// returns: no idle motion / no bake = E1 after 30 s; KH2's Game Over = life 0), nolink = the world clock runs, no load /
// menu screen, but Link's position was not found. Ticked once per update at the start of the next one (one update late).
// Settings (sora_totk_cfg, read once): TOTK_SORA_DIAG=0|1 (DIAG_DEFAULT; LoK: always on).
// Exe parts (GetProcAddress): sora_draw_diag, sora_hud_notice (an older exe: log only, as LoK).
#pragma once
#include "sora_diag_core.h"   // (Legend of Kairi runtime/, unchanged: dgc_tick, dgc_wrap, DG_*)

#ifndef DIAG_DEFAULT
#define DIAG_DEFAULT 1   // (s323 screens: ON after the live PASS, sb/s323/screens/runs/dg2 + shot; no notice in go1..go5; LoK: always on)
#endif
#define DG_SCALE 0.5f          // sys font 24 px tall in KH2's 416 px frame -> 12 (LoK)
#define DG_MAX_W 490.0f        // virtual px per line (LoK)
#define DG_CHARS 300           // a letter is one quad (+ the box) (LoK)
#define DG_NQ 512

// ---- pure part (host-tested: diag_test.c, -DSORA_DG_HOST)
// the player's message: Tears' name, its log, the GitHub issues page (no personal name); the reason cut at 150 chars
static void dg_message(const char *reason, char *msg, size_t n) {
    snprintf(msg, n, "Tears of the Keyblade: Sora's model can't be drawn (%.*s). Please attach logs/totk.log or the bug report zip "
             "to an issue on github.com/tvllerr/tears-of-the-keyblade/issues.", 150, reason);
}

#ifndef SORA_DG_HOST
static bool g_dg_posed, g_dg_playing, g_dg_nolink;   // set by sora_mod_frame, consumed by diag_tick (next update)
#ifndef SORA_TOTK_NO_CAMP
typedef int (*DgExeDiag)(char *, int, uint64_t *);
static struct {
    bool tried, on;
    DgExeDiag exe;
    void (*notice)(const TcQuad *, int);
    DgCore core;
    int shown_kind, nlogged, nrecov;
    char text[320];
    SoraHudQuad lok[DG_NQ];
    TcQuad q[DG_NQ];
    int nq;
} KDG;

static void dg_bytes(const char *s, int len, uint8_t *out, int *n) {
    int k = 0;
    for (int i = 0; i < len && k < 250; i++) {
        uint8_t b = s[i] == ' ' ? 0x01 : cs_ascii(&SVP.seq, s[i]);
        if (b) out[k++] = b;
    }
    *n = k;
}
static float dg_measure(void *ud, const char *s, int len) {
    (void)ud;
    uint8_t m[256];
    int n;
    dg_bytes(s, len, m, &n);
    float w = 0, h = 0;
    cs_text(&SVP.seq, NULL, m, n, 0, 0, DG_SCALE, NULL, &w, &h);
    return w;
}
// LoK dg_compose: the message as quads in the 512 x 416 frame, bottom-left; the count (0 = nothing: no font)
static int dg_compose(const char *msg, SoraHudQuad *q, int cap) {
    if (!SVP.font || cap < 8) return 0;
    int st[8], ln[8];
    int nl = dgc_wrap(msg, DG_MAX_W, dg_measure, NULL, st, ln, 8);
    if (nl <= 0) return 0;
    const float lh = 24.0f * DG_SCALE + 1.0f, x0 = 6.0f, bottom = 408.0f;
    const float y_top = bottom - (float)nl * lh;
    float wmax = 0;
    for (int i = 0; i < nl; i++) {
        float w = dg_measure(NULL, msg + st[i], ln[i]);
        if (w > wmax) wmax = w;
    }
    SoraHudQuad *b = &q[0];   // the dark box behind the text
    memset(b, 0, sizeof *b);
    const float bx0 = x0 - 4, bx1 = x0 + wmax + 4, by0 = y_top - 3, by1 = bottom + 2;
    b->x[0] = bx0, b->y[0] = by0, b->x[1] = bx1, b->y[1] = by0, b->x[2] = bx0, b->y[2] = by1, b->x[3] = bx1, b->y[3] = by1;
    for (int k = 0; k < 4; k++) b->col[k] = 0x60000000u;
    b->tex = 2;
    CsOut o = {q, 1, cap};
    const float tc[4] = {1.0f, 0.9f, 0.5f, 1};   // (no shadow pass: the dark box carries it, one quad a letter)
    for (int i = 0; i < nl; i++) {
        uint8_t m[256];
        int n;
        dg_bytes(msg + st[i], ln[i], m, &n);
        const float y = y_top + (float)i * lh;
        cs_text(&SVP.seq, &o, m, n, x0, y, DG_SCALE, tc, NULL, NULL);
    }
    return o.n;
}

// once per update (sora_mod_frame's start): the previous update's flags
static void diag_tick(void) {
    uint64_t now_ms = GetTickCount64();
    if (!KDG.tried) {
        KDG.tried = true;
        KDG.on = DIAG_DEFAULT;
        const char *e = sora_totk_cfg("TOTK_SORA_DIAG");
        if (e && *e) KDG.on = *e != '0';
        if (KDG.on) {
            HMODULE exe = GetModuleHandleA(NULL);
            KDG.exe = (DgExeDiag)(void *)GetProcAddress(exe, "sora_draw_diag");
            KDG.notice = (void (*)(const TcQuad *, int))(void *)GetProcAddress(exe, "sora_hud_notice");
            if (!SVP.seq_buf) sv_font_load();   // (the font: the same file the Save / Dodge prompts use)
        }
        LOG("[kairi-diag] on-screen notice %s: exe diag %s, notice %s, font %s", KDG.on ? "ON" : "off (TOTK_SORA_DIAG=1)",
            KDG.exe ? "yes" : "NO (older exe)", KDG.notice ? "yes" : "NO (older exe)", SVP.font ? "yes" : "NO (log only)");
    }
    if (!KDG.on) { g_dg_posed = g_dg_playing = g_dg_nolink = false; return; }
    uint64_t drawn = now_ms;   // (no exe diag: "drawn" every tick, so the no-draw rule cannot fire)
    char why[200] = "";
    int latched = 0;
    if (KDG.exe) latched = KDG.exe(why, sizeof why, &drawn);
    int kind = dgc_tick(&KDG.core, now_ms, g_dg_posed && g_dg_playing, g_dg_playing, g_dg_nolink, drawn);
    g_dg_posed = g_dg_playing = g_dg_nolink = false;
    if (kind == DG_OK) {
        if (KDG.shown_kind) {
            if (KDG.notice) KDG.notice(NULL, 0);
            if (KDG.nrecov++ < 3) LOG("[kairi-diag] recovered: the body is being drawn again");
            KDG.shown_kind = 0;
        }
        return;
    }
    char reason[240];
    if (kind == DG_NODRAW) {
        if (!KDG.exe) return;
        snprintf(reason, sizeof reason, "%s", why[0] ? why : "DZ the draw pass did not run");
    } else if (kind == DG_NOPOSE) {
        snprintf(reason, sizeof reason, "%s%s", "E1 the game reached the world but made no pose for Sora", latched ? "; " : "");
        if (latched) snprintf(reason + strlen(reason), sizeof reason - strlen(reason), "%s", why);
    } else {
        snprintf(reason, sizeof reason, "E2 TotK's world is running but Link's position was not found");
    }
    char msg[320];
    dg_message(reason, msg, sizeof msg);
    if (strcmp(msg, KDG.text)) {   // new text: compose again, log it (a few times only)
        snprintf(KDG.text, sizeof KDG.text, "%s", msg);
        KDG.nq = dg_compose(msg, KDG.lok, DG_CHARS + 1);
        for (int i = 0; i < KDG.nq; i++) tc_quad_from_lok(&KDG.q[i], &KDG.lok[i]);
        if (KDG.nlogged++ < 5) LOG("[kairi-diag] %s | notice %s", reason, KDG.nq && KDG.notice ? "shown" : "NOT shown (no font / older exe)");
    }
    KDG.shown_kind = kind;
    if (KDG.nq && KDG.notice) KDG.notice(KDG.q, KDG.nq);
}
#else
static void diag_tick(void) { g_dg_posed = g_dg_playing = g_dg_nolink = false; }
#endif
// LoK g_dg_playing (Link on the ground / in the air, alive, no load): Link's position, a world clock, life > 0, no load flag
static void diag_playing(void) {
#ifndef SORA_TOTK_NO_CAMP
    if (!KDG.on) return;
#endif
    float lp[3];
    int32_t dl = -1, dm = -1;
    g_dg_playing = sora_totk_link_pos(lp) && sora_totk_world_s() >= 0 && !(sora_totk_world_flags() & 2) &&
                   sora_totk_link_life(&dl, &dm) == 1 && dl > 0;
}
#endif   // SORA_DG_HOST
