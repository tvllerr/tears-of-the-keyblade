// Sora in TotK (Tears of the Keyblade), s320 world: KH2's save points at the shrines. A ring on the ground beside each
// shrine door (s320 shrines, user: EVERY shrine, all 152); stepping into it refills Sora's HP and MP, and Triangle in it
// shows TotK's own pause menu (save / load / options) with the "Save" reaction command.
// (s320 shrines) The doors come from the PLAYER's own TotK romfs, read at install time by tools/sora/installer/shrines.py
// into sora-data/world/totk_shrines.txt ("TKSH 1": id x y z yaw kind name per line; every DgnObj_ZonauShrineEntrance_A_01
// of Banc/MainField: 90 surface + 32 sky + 29 cave + 1 castle = 152); nothing of TotK's map is compiled in except the 4
// Great Sky Island doors below (s320 world, kept as the fallback when there is no file: an older install). Only the points
// within SV_NEAR_M of Link are ticked (a near list rebuilt every second or after a 25 m move / teleport), so 152 points
// cost one distance each per second.
// Ported by copy from Legend of Kairi (Sora in BotW, D:/SoraBotW/src/sw-a41): runtime/sora_savept.h (s131 savept) and the
// Save prompt of runtime/sora_react.h (REACT_SAVE: rc_open / rc_tick / rc_draw / rc_run) + runtime/sora_rcslot.h (s134
// rcs_show). Same names, same numbers, same GUESSes. Included once by sora_totk.c after sora_totk_seek.h (it uses magic's
// MP / M, drive's DG, camp's font + TcQuad, layout's kh2_layout, the combo's pad + block chain). Game thread, plus
// savept_present on the present while TotK is paused.
//
// What LoK does and Tears does the same (LoK's live keys = Tears' start keys, read once; LoK's compiled defaults kept):
//   - the points: the shrine door (actor pos + yaw) + forward x fwd (1.0 m) + side x side (10.5 m) (LoK sv_place, the
//     user's spot at Ja Baij). Tears' doors: the 4 Great Sky Island shrines (S320_HELPER_RECON2 R10: positions VERIFIED from
//     Banc StartIslandMerge2_Static DgnObj_ZonauShrineEntrance_A_01, the facing a GUESS: forward = (sin yaw, cos yaw) as LoK).
//   - the look: KH2's Cure ring (fx.bin cure_ring, size 45 %) as the stand-in, within 40 m of Sora (INVENTED in LoK: KH2's
//     obj/SAVE_POINT.a.us + SAVE_POINT.mdlx are not in fx.bin; not in Tears' fx.bin either).
//   - entering (inside 1.8 m and |dy| < 2 m, armed): Link's life to his max (if alive), KH2 MP to its max, MP Charge ended,
//     the Drive gauge untouched (KH2's save point restores HP and MP only, believed in LoK), Cure's heal chime (cure_heal 0.8,
//     INVENTED SE in LoK: KH2's save point SE is not in sfx.bin) + Cure's sparkle (cure_sparkle) at Sora. Re-armed 2.5 m
//     beyond the radius.
//   - the Save prompt (LoK savemenu 1): while Sora stands in a ring on the ground and no KH2 menu is up, KH2's Reaction
//     Command slot shows "Save" over the command menu (the exe's sora_hud_menu_rc, cmd.bin group 2 + label 42 Triangle, 43
//     Y with TOTK_PROMPTS=xbox); an exe / cmd.bin without it = LoK's camp-font box (sora_hud_quads). Triangle (KH2's
//     reaction button: Switch A with TOTK_SORA_LAYOUT on, X off; blocked from TotK while the prompt is up) = KH2's decide
//     sound, then + for TotK (sora_totk_inject: TotK's pause menu; KH2's pause menu never sees an injected press), and
//     700 ms later the tab jump: tab_btn pressed tab_n times (LoK GUESS: R once; TotK: R = the next tab, VERIFIED s320).
//     LoK menu 2 (+ pressed by itself on entry, after 0.7 s) and 0 (no prompt) as well.
//   - TotK's own save stays TotK's (no KH2 "Save?" panel).
// Not ported / different:
//   - (s323 env, gap audit K2) the floor snap = LoK sv_snap: within 60 m, at most every 3 s, a ray from 6 m above the point
//     to 10 m below it (the exe's sora_totk_raycast, s321 rollfix, LoK's linkpos_raycast signature; VERIFIED live s321 /
//     s322); a hit on a floor (normal y > 0.5) puts the point 5 cm above it. TOTK_SORA_SAVEPT_SNAP (default
//     SAVEPT_SNAP_DEFAULT); off / an exe without the ray = the door's height as before s323.
//   - LoK's g_camp_skip_until (BotW's camp saw the injected +): Tears' camp reads the tap, which injected presses skip.
//   - the board / Mickey / Limit / dream gates of LoK's prompt (no twins in Tears); "in the air" = not on the ground phase.
//   - Tears-only test aid TOTK_SORA_SAVEPT_TESTCLOSE (below), and a "[savept] screens:" line while the menu opens.
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_; read once at the first update):
//   TOTK_SORA_SAVEPT=1            the feature (default 0 = OFF: one "off" line, no rings, no refill, no prompt, as before)
//   TOTK_SORA_SAVEPT_FX=0         no ring / sparkle visuals (the refill and prompt still work)             (LoK savefx)
//   TOTK_SORA_SAVEPT_R=<x10 cm>   trigger radius (18 = 1.8 m, GUESS)                                       (LoK saver)
//   TOTK_SORA_SAVEPT_SIZE=<%>     the ring's size (45)                                                     (LoK savesize)
//   TOTK_SORA_SAVEPT_SIDE / _FWD=<x10 cm>  from the door (105 / 10)                                         (LoK saveside / savefwd)
//   TOTK_SORA_SAVEPT_FLIP<i>=1    shrine i on the other side (0 Ukouh, 1 Gutanbac, 2 In-isa, 3 Nachoyah)   (LoK saveflip<i>)
//   TOTK_SORA_SAVEPT_FLIPS=<n,..> (s320 shrines) these shrines (Dungeon number, e.g. 60,140) on the other side
//   TOTK_SORA_SAVEPT_FILE=<path>  (s320 shrines) the door list (the launcher's sora-data\world\totk_shrines.txt; else
//                                 <exe dir>/sora-data/world/totk_shrines.txt, then dev D:/SoraBotW/data/world/totk_shrines.txt;
//                                 none / 0 = the 4 compiled Great Sky Island doors as before)
//   TOTK_SORA_SAVEPT_MENU=0|1|2   no prompt | Triangle "Save" prompt (default) | + by itself on entry       (LoK savemenu)
//   TOTK_SORA_SAVEPT_TABBTN=<bit> the tab jump's button (sora_input.h bit: 6 L, 7 R (default), 8 ZL, 9 ZR, 12 LEFT, 14 RIGHT)
//   TOTK_SORA_SAVEPT_TABN=<n>     presses (1, 0 = no jump)  TOTK_SORA_SAVEPT_TABMS=<ms> delay after + (700) (LoK savetab*)
//     MEASURED s320 (runs f1-f3, tk_sky_1201, pictures): TotK's pause opens on the last used tab (here Weapons, the only
//     category yet); its tab bar ends at System (the gear) and does NOT wrap: R x1 and R x2 both show System. So LoK's R x1
//     reaches System only from the tab next to it; R x8 (Weapons .. Key Items + Zonai Devices = 8 tabs before System, GUESS
//     on the count) always ends there. Kept LoK's x1 (exact port); x8 = a question for the main session.
//   TOTK_SORA_SAVEPT_RCSLOT=0     LoK's camp-font box instead of KH2's RC slot                             (LoK rcslot)
//   TOTK_SORA_SAVEPT_LOG=0        no refill lines (default 1)                                              (LoK savelog)
//   TOTK_SORA_SAVEPT_SNAP=0|1     (s323 env) LoK's floor snap of the points (default SAVEPT_SNAP_DEFAULT)
//   Test aids: TOTK_SORA_SAVEHERE=1 (LoK savehere: a debug point at Link's feet at the first free-play update, not armed:
//   step out 4.3 m and back in), TOTK_SORA_SAVEHERE_DY=<cm> (s323 env: that point this much above Link's feet, so the
//   floor snap shows: a line when it moves it), TOTK_SORA_SAVEPT_TESTCLOSE=<ms> (Tears only: + again that long after the menu opened,
//   so a scripted run, whose world clock stops in TotK's pause, goes on).
// Exe parts (GetProcAddress, an older exe still loads this): sora_totk_inject (no menu without it), sora_hud_menu_rc (s320
// world: else the camp-font box), sora_hud_quads, sora_fx_alive / _kill / _serial, sora_totk_screens.
// Host test: tools/sora/driver/savept_test.c (-DSORA_SV_HOST: the pure part only).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---------------------------------------------------------------- the pure part (host-tested)
#define SV_NSKY 4             // the compiled Great Sky Island doors (the fallback without a door file)
#define SV_NDOOR SV_NSKY      // (s320 world's name for them, kept for the host test)
#define SV_MAX 256            // (s320 shrines) doors from the file (TotK 1.4.3 has 152)
#define SV_DBG SV_MAX         // the debug point's index (LoK: SKB_N)
#define SV_N (SV_MAX + 1)     // the doors + the debug point (LoK: SKB_N + 1)
#define SV_NEAR_M 100.0f      // (s320 shrines) points within this of Link (2D) are ticked: > the ring's 40 m fx range + a move
#define SV_NEAR_MOVE 25.0f    //   the near list is rebuilt after Link moved this far (a teleport / fast travel at once)
#define SV_NEAR_MS 1000       //   or this often
#define SV_PLUS (1ull << 10)   // runtime/sora_input.h bit 10 = + (TotK's pause menu)
#ifndef SAVEPT_SNAP_DEFAULT
#define SAVEPT_SNAP_DEFAULT 1  // (s323 env: LoK's floor snap; ON after its live PASS, run e1: 1 m above -> the floor)
#endif
static const char *const SV_NAME[SV_NSKY] = {"Ukouh", "Gutanbac", "In-isa", "Nachoyah"};
// x y z yaw known: S320_HELPER_RECON2 R10 (Banc StartIslandMerge2_Static, DgnObj_ZonauShrineEntrance_A_01; yaw = the
// effective yaw of its Rotate, [+-pi, t, +-pi] = pi - t)
static const float SV_DOOR[SV_NSKY][5] = {
    {275.165f, 1565.382f, 911.742f, -0.2618f, 1},    // Dungeon060 Ukouh (Ultrahand)
    {709.017f, 1689.75f, 1383.68f, 3.0282f, 1},      // Dungeon061 Gutanbac (Ascend)
    {25.067f, 1513.85f, 1503.598f, 1.5708f, 1},      // Dungeon062 In-isa (Fuse)
    {390.495f, 2404.007f, 1661.954f, -2.0944f, 1}};  // Dungeon063 Nachoyah (Recall)

// (s320 shrines) the doors in use: the file's (shrines.py) or the 4 compiled ones
static struct {
    int n, from_file, kinds[4];   // kinds: surface, sky, cave, castle (other = surface)
    float d[SV_MAX][4];           // x y z yaw
    int num[SV_MAX];              // the Dungeon number (060 -> 60)
    char name[SV_MAX][40];        // "Ukouh Shrine" ("" = none: the log says DungeonNNN)
} SVD;

static struct {
    int on, fx, log, r, size, side, fwd, menu, rcslot;
    bool flipd[SV_MAX];   // (s320 shrines) by Dungeon number (LoK saveflip<i>: FLIP0..3 = Dungeon060..063)
    uint64_t menu_at;   // when to press + (menu 2; 0 = none)
    int inside;         // point index + 1 Sora stands in this update, 0 = none
    uint64_t tri_cool;  // no Save prompt before this (ms): after a use, the menu comes up first
    int tab_btn, tab_n, tab_delay, tab_gap;   // after TotK's menu opens: press tab_btn (sora_input.h bit) tab_n times
    int tab_left;       // presses still to do
    uint64_t tab_at;    // next press (ms)
    bool init, armed[SV_N], have_dbg;
    float pos[SV_N][3];
    uint64_t snap_ms[SV_N];   // (s323 env, LoK sv_snap) the last floor ray of each point (ms; 0 = never)
    int snap;                 // TOTK_SORA_SAVEPT_SNAP
    int fxh[SV_N];       // fx handle + 1 (0 = none)
    uint32_t fxg[SV_N];  // that handle's spawn serial (LoK g_fx_gen / fx_mine)
    unsigned refills, menus;
    int nlist[SV_MAX], nnear;   // (s320 shrines) the doors ticked now
    bool isnear[SV_MAX], near_ok;
    float near_p[3];
    uint64_t near_ms;
} SV = {.on = 1, .fx = 1, .log = 1, .r = 18, .size = 45, .side = 105, .fwd = 10, .menu = 1, .rcslot = 1, .tab_btn = 7,
        .tab_n = 1, .tab_delay = 700, .tab_gap = 250, .snap = SAVEPT_SNAP_DEFAULT};   // (LoK: on 1; Tears' brief: TOTK_SORA_SAVEPT default 0)

// the 4 compiled Great Sky Island doors (s320 world)
static void sv_doors_sky(void) {
    memset(&SVD, 0, sizeof SVD);
    for (int i = 0; i < SV_NSKY; i++) {
        memcpy(SVD.d[i], SV_DOOR[i], sizeof SVD.d[i]);
        SVD.num[i] = 60 + i;
        snprintf(SVD.name[i], sizeof SVD.name[i], "%s", SV_NAME[i]);
    }
    SVD.n = SV_NSKY, SVD.kinds[1] = SV_NSKY;
}
// (s320 shrines) the door file's text (shrines.py: "# TKSH 1" first, then "DungeonNNN\tx\ty\tz\tyaw\tkind\tname" lines)
// -> doors read (SVD filled), -1 = not a door file. Bad lines are skipped; a number seen twice keeps the first.
static int sv_doors_parse(const char *t) {
    if (!t || strncmp(t, "# TKSH 1", 8)) return -1;
    memset(&SVD, 0, sizeof SVD);
    bool seen[SV_MAX] = {0};
    for (const char *l = t; l && *l; l = strchr(l, '\n') ? strchr(l, '\n') + 1 : NULL) {
        if (*l == '#' || *l == '\n' || SVD.n >= SV_MAX) continue;
        char kind[16] = "", name[64] = "";
        int num = -1, used = 0;
        float v[4];
        if (sscanf(l, "Dungeon%3d\t%f\t%f\t%f\t%f\t%15[^\t\n]%n", &num, &v[0], &v[1], &v[2], &v[3], kind, &used) < 6 || num < 0 ||
            num >= SV_MAX || seen[num])
            continue;
        bool ok = true;
        for (int k = 0; k < 4; k++) ok = ok && isfinite(v[k]) && fabsf(v[k]) < 100000.0f;
        if (!ok) continue;
        if (l[used] == '\t') sscanf(l + used + 1, "%63[^\t\n]", name);
        seen[num] = true;
        int i = SVD.n++;
        memcpy(SVD.d[i], v, sizeof v), SVD.num[i] = num;
        snprintf(SVD.name[i], sizeof SVD.name[i], "%s", name);
        SVD.kinds[!strcmp(kind, "sky") ? 1 : !strcmp(kind, "cave") ? 2 : !strcmp(kind, "castle") ? 3 : 0]++;
    }
    SVD.from_file = 1;
    return SVD.n;
}
// door i's name for the log ("Ukouh Shrine", else "Dungeon060"); the debug point = "the debug"
static const char *sv_name(int i) {
    static char b[16];
    if (i < 0 || i >= SVD.n) return "the debug";
    if (SVD.name[i][0]) return SVD.name[i];
    snprintf(b, sizeof b, "Dungeon%03d", SVD.num[i]);
    return b;
}

// the position of point i (LoK sv_place: door + forward x fwd - side x side, both from the door's yaw)
static void sv_place(int i) {
    if (i < 0 || i >= SVD.n) return;
    const float *D = SVD.d[i];
    float r = D[3], f = (float)SV.fwd / 10.0f, sd = (float)SV.side / 10.0f * (SV.flipd[SVD.num[i]] ? -1.0f : 1.0f);
    SV.pos[i][0] = D[0] + sinf(r) * f - cosf(r) * sd, SV.pos[i][1] = D[1], SV.pos[i][2] = D[2] + cosf(r) * f + sinf(r) * sd;
    SV.snap_ms[i] = 0;   // (LoK sv_place: a new place is snapped again)
}
// (s323 env) LoK sv_snap's rule, pure: the ray's ends for point pos (6 m above, 10 m below) and the new height of a hit
// (a floor: normal y > 0.5 -> hit + 5 cm; else the height stays)
static void sv_snap_ray(const float pos[3], float a[3], float b[3]) {
    a[0] = b[0] = pos[0], a[2] = b[2] = pos[2], a[1] = pos[1] + 6.0f, b[1] = pos[1] - 10.0f;
}
static float sv_snap_y(float y, int got, const float h[3], const float n[3]) { return got == 1 && n[1] > 0.5f ? h[1] + 0.05f : y; }
// (s320 shrines) TOTK_SORA_SAVEPT_FLIPS: "60,140" -> those Dungeon numbers flipped; -> how many
static int sv_flips(const char *s) {
    int n = 0;
    for (const char *c = s; c && *c;) {
        char *e;
        long v = strtol(c, &e, 10);
        if (e == c) { c++; continue; }
        if (v >= 0 && v < SV_MAX) SV.flipd[v] = true, n++;
        c = e;
    }
    return n;
}
// point i's horizontal distance from p (LoK hypotf of dx, dz)
static float sv_dist(int i, const float p[3]) { return hypotf(p[0] - SV.pos[i][0], p[2] - SV.pos[i][2]); }
// (s320 shrines) the near list: due every SV_NEAR_MS or after an SV_NEAR_MOVE move (Tears only: LoK ticks its 5 every frame)
static bool sv_near_due(const float p[3], uint64_t now) {
    return !SV.near_ok || now - SV.near_ms >= SV_NEAR_MS || hypotf(p[0] - SV.near_p[0], p[2] - SV.near_p[2]) > SV_NEAR_MOVE;
}
// rebuild it at p: the doors within SV_NEAR_M -> how many. A door that left it is re-armed (it is far beyond r + 2.5 m) and
// reported through left[] (the caller kills its ring), -> *nleft.
static int sv_near_build(const float p[3], uint64_t now, int *left, int *nleft) {
    int nl = 0;
    SV.nnear = 0;
    for (int i = 0; i < SVD.n; i++) {
        bool in = sv_dist(i, p) < SV_NEAR_M;
        if (in) SV.nlist[SV.nnear++] = i;
        else if (SV.isnear[i]) {
            SV.armed[i] = true;
            if (left) left[nl++] = i;
        }
        SV.isnear[i] = in;
    }
    if (nleft) *nleft = nl;
    memcpy(SV.near_p, p, sizeof SV.near_p), SV.near_ms = now, SV.near_ok = true;
    return SV.nnear;
}
// LoK sv_tick's ring rule for point i at p: 1 = entered while armed (refill now); sets SV.inside. Re-arms beyond r + 2.5 m.
static int sv_step(int i, const float p[3]) {
    float d = sv_dist(i, p), rr = (float)SV.r / 10.0f;   // (trigger radius GUESS 1.8 m; re-arm 2.5 m further out GUESS)
    bool in = d < rr && fabsf(p[1] - SV.pos[i][1]) < 2.0f;
    if (in) SV.inside = i + 1;
    if (SV.armed[i] && in) { SV.armed[i] = false; return 1; }
    if (!SV.armed[i] && d > rr + 2.5f) SV.armed[i] = true;
    return 0;
}
// KH2's reaction button = Triangle (LoK BTN_CLIMB, Switch X); with KH2's layout on, Triangle is Switch A (sora_totk_layout.h)
static uint64_t sv_tri_bit(bool kh2) { return kh2 ? 1ull << 0 : 1ull << 2; }
// the Save prompt may show (LoK sv_offer, without the caller's menu / air gates)
static bool sv_offer(uint64_t now) { return SV.on && SV.menu == 1 && SV.inside && now >= SV.tri_cool; }
static int sv_clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

#ifndef SORA_SV_HOST
// =====================================================================================================================
// The game glue
__declspec(dllimport) int sora_totk_link_set_life(int32_t life);
__declspec(dllimport) int sora_fx_event(const char *name, const float pos[3], float yaw, float scale);   // (runtime/sora_fx.h)
int sora_sfx_event(const char *name, float gain);   // (sora_totk_sfx.c = BotW's sora_sfx.c)

static struct {
    void (*inject)(uint64_t, int);
    int (*alive)(int);
    void (*kill)(int);
    uint32_t (*serial)(int);
    int (*screens)(char *, int);
    long here, testclose;
    uint64_t here_ms;
    int here_n;
    bool here_done, no_ray_said, prompt_said;
    int (*ray)(const float *, const float *, float *, float *);   // (s323 env) sora_totk_raycast, NULL = no snap
    long here_dy;   // TEST AID TOTK_SORA_SAVEHERE_DY (cm)
    unsigned snaps, snap_moves, snap_miss;
    uint64_t opened_at;   // ms the + went in (screens line + test close)
    char scr[300];
} SVX = {.here = -1, .testclose = -1};

static bool sv_fx_mine(int i) {   // (LoK fx_mine: the slot still holds the ring this point spawned)
    int h = SV.fxh[i] - 1;
    if (h < 0 || !SVX.alive || !SVX.alive(h)) return false;
    return !SVX.serial || SVX.serial(h) == SV.fxg[i];
}
static void sv_fx_off(int i) {
    if (SV.fxh[i] > 0 && sv_fx_mine(i) && SVX.kill) SVX.kill(SV.fxh[i] - 1);
    SV.fxh[i] = 0;
}
static void sv_off_all(void) {
    for (int i = 0; i < SV_N; i++) sv_fx_off(i);
}

// ---- the Save prompt (LoK sora_react.h REACT_SAVE + sora_rcslot.h rcs_show)
static struct {
    bool up, box, rc_said, rc_warned;
    uint64_t t0;
    int (*rc)(int, int, const TcQuad *, int);   // exe sora_hud_menu_rc
    void (*quads)(const TcQuad *, int);         // exe sora_hud_quads
    int icon;
    uint64_t blocked;   // the Triangle bit blocked from TotK while the prompt is up (sv_block_extra)
#ifndef SORA_TOTK_NO_CAMP
    CampSeq seq;
    uint8_t *seq_buf;
    bool font;
    SoraHudQuad lok[48];
    TcQuad q[48];
#endif
} SVP;
static uint64_t (*g_sv_prev_extra)(void);
static bool (*g_sv_busy_hook)(void);   // (s323 screens, sora_totk_react.h: another Reaction Command holds the slot (LoK REACT.kind); NULL = never)
static uint64_t sv_block_extra(void) { return (g_sv_prev_extra ? g_sv_prev_extra() : 0) | SVP.blocked; }

#ifndef SORA_TOTK_NO_CAMP
static void sv_font_load(void) {
    char path[400];
    const char *e = sora_totk_cfg("TOTK_SORA_CAMPSEQ");
    snprintf(path, sizeof path, "%s", e && *e ? e : "D:/SoraBotW/data/hud/camp_seq.bin");
    FILE *f = fopen(path, "rb");
    long n = 0;
    if (f) fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    SVP.seq_buf = f && n > 0 ? malloc((size_t)n) : NULL;
    SVP.font = SVP.seq_buf && fread(SVP.seq_buf, 1, (size_t)n, f) == (size_t)n && cs_load(&SVP.seq, SVP.seq_buf, (size_t)n);
    if (f) fclose(f);
    if (!SVP.font) free(SVP.seq_buf), SVP.seq_buf = NULL, LOG("[savept] %s missing or bad (KH2's font for \"Save\"): no prompt", path);
}
// (LoK rcs_show) the RC slot with the name this update; false = the exe / cmd.bin cannot (the caller draws the box)
static bool sv_rcs_show(const char *name) {
    if (!SV.rcslot || !SVP.rc || !SVP.font) return false;
    CsOut o = {SVP.lok, 0, 48};
    uint8_t msg[32];
    int len = 0;
    for (int c = 0; name[c] && len < 31; c++) {
        uint8_t b = name[c] == ' ' ? 0x01 : cs_ascii(&SVP.seq, name[c]);
        if (b) msg[len++] = b;
    }
    // the slot's text origin = slot + (10, -8) (hud_kh2.py TEXT_OFF), the name at pen x 2; the page rows' size / row box
    static const float W[4] = {1, 1, 1, 1};
    cs_text(&SVP.seq, &o, msg, len, 36.0f + 10.0f + 2.0f, 377.0f - 22.0f * 4 - 12.0f, 0.8f, W, NULL, NULL);
    for (int i = 0; i < o.n; i++) {
        for (int c = 0; c < 4; c++) SVP.lok[i].col[c] = 0x80E6E6E6;
        tc_quad_from_lok(&SVP.q[i], &SVP.lok[i]);
    }
    int ok = SVP.rc(1, SVP.icon, SVP.q, o.n);
    if (ok == 0 && !SVP.rc_warned) SVP.rc_warned = true, LOG("[savept] cmd.bin has no RC slot art (group 2 / label %d): the camp-font box", SVP.icon);
    if (ok > 0 && !SVP.rc_said) SVP.rc_said = true, LOG("[savept] %s prompt in KH2's reaction command slot (label %d)", name, SVP.icon);
    return ok > 0;
}
// (LoK rc_draw's box, sora_react.h) a dim box, a green Triangle and the name ("Save"; s323 screens: react.h's "Dodge") in the camp frame
static void sv_box_draw_txt(const char *txt) {
    if (!SVP.quads || !SVP.font) return;
    uint8_t msg[24];
    int len = 0;
    for (int c = 0; txt[c] && len < 23; c++) {
        uint8_t b = cs_ascii(&SVP.seq, txt[c]);
        if (b) msg[len++] = b;
    }
    uint64_t age = GetTickCount64() - SVP.t0;
    float fade = age < 150 ? (float)age / 150.0f : 1.0f;
    CsOut o = {SVP.lok, 0, 48};
    float w = 0, h = 0;
    cs_text(&SVP.seq, NULL, msg, len, 0, 0, 1.0f, NULL, &w, &h);
    const float x0 = 28.0f, y0 = 318.0f, bw = 58.0f + w, bh = h + 14.0f;
    SoraHudQuad *q = &SVP.lok[o.n++];   // the dim box
    memset(q, 0, sizeof *q);
    q->x[0] = q->x[2] = x0, q->x[1] = q->x[3] = x0 + bw, q->y[0] = q->y[1] = y0, q->y[2] = q->y[3] = y0 + bh;
    const float bc[4] = {0.05f, 0.05f, 0.08f, 0.7f * fade};
    for (int k = 0; k < 4; k++) q->col[k] = cs_pack_(bc);
    q->tex = 2;
    q = &SVP.lok[o.n++];   // the Triangle icon: a quad with the top edge collapsed to a point
    memset(q, 0, sizeof *q);
    float cx = x0 + 22.0f, cy = y0 + bh * 0.5f, r = 11.0f;
    q->x[0] = q->x[1] = cx, q->y[0] = q->y[1] = cy - r;
    q->x[2] = cx - r, q->x[3] = cx + r, q->y[2] = q->y[3] = cy + r * 0.8f;
    const float tc[4] = {0.35f, 0.9f, 0.55f, fade};   // KH2's Triangle is green
    for (int k = 0; k < 4; k++) q->col[k] = cs_pack_(tc);
    q->tex = 2;
    const float sh[4] = {0, 0, 0, 0.75f * fade}, col[4] = {1, 1, 1, fade};
    cs_text(&SVP.seq, &o, msg, len, x0 + 46.5f, y0 + 7.5f, 1.0f, sh, NULL, NULL);
    cs_text(&SVP.seq, &o, msg, len, x0 + 45.0f, y0 + 6.0f, 1.0f, col, NULL, NULL);
    for (int i = 0; i < o.n; i++) tc_quad_from_lok(&SVP.q[i], &SVP.lok[i]);
    SVP.quads(SVP.q, o.n);
    SVP.box = true;
}
static void sv_box_draw(void) { sv_box_draw_txt("Save"); }
#else
static void sv_font_load(void) { LOG("[savept] no camp font in this driver (SORA_TOTK_NO_CAMP): no Save prompt"); }
static bool sv_rcs_show(const char *name) { (void)name; return false; }
static void sv_box_draw(void) {}
static void sv_box_draw_txt(const char *txt) { (void)txt; }
#endif
static bool sv_prompt_ok(void) {   // (LoK rc_open: the camp font + the exe's quads, else no prompt)
#ifndef SORA_TOTK_NO_CAMP
    return SVP.font && (SVP.quads || SVP.rc);
#else
    return false;
#endif
}
static void sv_prompt_clear(void) {
    if (SVP.box && SVP.quads) SVP.quads(NULL, 0);
    SVP.box = false;
    if (SVP.rc) SVP.rc(0, SVP.icon, NULL, 0);
}
static void sv_prompt_close(const char *why) {
    if (!SVP.up) return;
    SVP.up = false, SVP.blocked = 0;
    sv_prompt_clear();
    LOG("[savept] Save prompt closed (%s)", why);
}
static void sv_prompt_draw(void) {
    if (sv_rcs_show("Save")) {   // KH2's slot over the command menu; an old box that was up is cleared once
        if (SVP.box && SVP.quads) SVP.quads(NULL, 0), SVP.box = false;
        return;
    }
    sv_box_draw();
}

// ---- TotK's pause menu (LoK sv_menu_now / sv_tab_tick / sv_menu_tick)
static void sv_menu_now(void) {
    uint64_t now = GetTickCount64();
    SV.tri_cool = now + 1500;   // GUESS: the prompt waits until the menu is up (the game pauses) / closed again
    if (!SVX.inject) { LOG("[savept] menu: no sora_totk_inject in this exe: no menu"); return; }
    if (SV.tab_n > 0) SV.tab_left = SV.tab_n, SV.tab_at = now + (uint64_t)SV.tab_delay;
    SVX.inject(SV_PLUS, 4);   // (4 game pad reads = one press, as the camp's / abilcmd's taps)
    SV.menus++, SVX.opened_at = now, SVX.scr[0] = 0;
    LOG("[savept] menu: + pressed: TotK's pause menu (save / load / options)%s", SV.tab_n > 0 ? "; tab jump follows" : "");
}
static void sv_screens_log(uint64_t now) {   // (Tears) what TotK shows for 4 s after the +: the tab jump's check
    if (!SVX.opened_at || now - SVX.opened_at > 4000 || !SVX.screens) return;
    char s[300];
    SVX.screens(s, sizeof s);
    if (strcmp(s, SVX.scr)) memcpy(SVX.scr, s, sizeof s), LOG("[savept] screens at +%llu ms: %s", (unsigned long long)(now - SVX.opened_at), s);
}
static void sv_tab_tick(uint64_t now) {
    if (!SV.tab_left || now < SV.tab_at) return;
    if (!SVX.inject || SV.tab_btn < 0 || SV.tab_btn > 15) { SV.tab_left = 0; return; }
    SVX.inject(1ull << SV.tab_btn, 4);   // GUESS (LoK): 4 reads = one press
    SV.tab_left--, SV.tab_at = now + (uint64_t)SV.tab_gap;
    LOG("[savept] tab jump: button bit %d (%d left)", SV.tab_btn, SV.tab_left);
}
static void sv_test_close(uint64_t now) {   // (Tears test aid) + again: TotK's pause closes
    if (SVX.testclose < 0 || !SVX.opened_at || !SVX.inject || now - SVX.opened_at < (uint64_t)SVX.testclose) return;
    SVX.inject(SV_PLUS, 4);
    LOG("[savept] test: + again %llu ms after the menu (TOTK_SORA_SAVEPT_TESTCLOSE)", (unsigned long long)(now - SVX.opened_at));
    SVX.testclose = -1;
}

// (s320 shrines) the door list: TOTK_SORA_SAVEPT_FILE (the launcher's), else <exe dir>/sora-data/world/totk_shrines.txt, else
// the dev copy D:/SoraBotW/data/world/totk_shrines.txt; none (or the key 0) = the 4 compiled Great Sky Island doors.
// -> what was used, for the "on" line.
static const char *sv_doors_load(void) {
    static char used[400];
    char cand[3][400];
    int nc = 0;
    const char *e = sora_totk_cfg("TOTK_SORA_SAVEPT_FILE");
    if (e && !strcmp(e, "0")) {
        sv_doors_sky();
        return "the 4 compiled Great Sky Island doors (TOTK_SORA_SAVEPT_FILE=0)";
    }
    if (e && *e) snprintf(cand[nc++], sizeof cand[0], "%s", e);
    char exe[MAX_PATH];
    DWORD k = GetModuleFileNameA(NULL, exe, sizeof exe);
    if (k > 0 && k < sizeof exe) {
        char *s = strrchr(exe, '\\'), *s2 = strrchr(exe, '/');
        if (s2 > s) s = s2;
        if (s) *s = 0, snprintf(cand[nc++], sizeof cand[0], "%s/sora-data/world/totk_shrines.txt", exe);
    }
    snprintf(cand[nc++], sizeof cand[0], "D:/SoraBotW/data/world/totk_shrines.txt");
    for (int c = 0; c < nc; c++) {
        FILE *f = fopen(cand[c], "rb");
        if (!f) continue;
        char *buf = malloc(256 * 1024);
        size_t n = buf ? fread(buf, 1, 256 * 1024 - 1, f) : 0;
        fclose(f);
        int got = -1;
        if (buf) buf[n] = 0, got = sv_doors_parse(buf);
        free(buf);
        if (got > 0) {
            snprintf(used, sizeof used, "%s", cand[c]);
            return used;
        }
        LOG("[savept] %s: %s", cand[c], got < 0 ? "not a door file (TKSH 1)" : "no doors in it");
    }
    sv_doors_sky();
    snprintf(used, sizeof used, "no door file (%s%s): the 4 compiled Great Sky Island doors", e && *e ? e : "TOTK_SORA_SAVEPT_FILE unset",
             e && *e ? " missing" : "");
    return used;
}

static void savept_init(void) {
    const char *e;
#define SV_KEY(name, field, lo, hi) if ((e = sora_totk_cfg(name)) && *e) SV.field = sv_clampi(atoi(e), lo, hi)
    SV_KEY("TOTK_SORA_SAVEPT", on, 0, 1);
    SV_KEY("TOTK_SORA_SAVEPT_FX", fx, 0, 1);
    SV_KEY("TOTK_SORA_SAVEPT_R", r, 5, 100);
    SV_KEY("TOTK_SORA_SAVEPT_SIZE", size, 5, 300);
    SV_KEY("TOTK_SORA_SAVEPT_SIDE", side, -300, 300);
    SV_KEY("TOTK_SORA_SAVEPT_FWD", fwd, -300, 300);
    SV_KEY("TOTK_SORA_SAVEPT_MENU", menu, 0, 2);
    SV_KEY("TOTK_SORA_SAVEPT_TABBTN", tab_btn, 0, 15);
    SV_KEY("TOTK_SORA_SAVEPT_TABN", tab_n, 0, 9);   // (LoK clamps 0..6; TotK may need 8, see below)
    SV_KEY("TOTK_SORA_SAVEPT_TABMS", tab_delay, 100, 5000);
    SV_KEY("TOTK_SORA_SAVEPT_RCSLOT", rcslot, 0, 1);
    SV_KEY("TOTK_SORA_SAVEPT_LOG", log, 0, 2);   // (s320 shrines: 2 = every point's line at the start)
#undef SV_KEY
    for (int i = 0; i < SV_NDOOR; i++) {
        char k[40];
        snprintf(k, sizeof k, "TOTK_SORA_SAVEPT_FLIP%d", i);
        if ((e = sora_totk_cfg(k)) && *e) SV.flipd[60 + i] = *e != '0';   // (0..3 = Dungeon060..063, as s320 world)
    }
    if ((e = sora_totk_cfg("TOTK_SORA_SAVEPT_FLIPS")) && *e) sv_flips(e);
    if ((e = sora_totk_cfg("TOTK_SORA_SAVEHERE")) && *e) SVX.here = atol(e);
    if ((e = sora_totk_cfg("TOTK_SORA_SAVEHERE_DY")) && *e) SVX.here_dy = atol(e);
    if ((e = sora_totk_cfg("TOTK_SORA_SAVEPT_SNAP")) && *e) SV.snap = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_SAVEPT_TESTCLOSE")) && *e) SVX.testclose = atol(e);
    if (!SV.on) { LOG("[savept] off (TOTK_SORA_SAVEPT=1 = KH2 save points beside the shrines)"); return; }
    HMODULE exe = GetModuleHandleA(NULL);
    SVX.inject = (void (*)(uint64_t, int))(void *)GetProcAddress(exe, "sora_totk_inject");
    SVX.alive = (int (*)(int))(void *)GetProcAddress(exe, "sora_fx_alive");
    SVX.kill = (void (*)(int))(void *)GetProcAddress(exe, "sora_fx_kill");
    SVX.serial = (uint32_t (*)(int))(void *)GetProcAddress(exe, "sora_fx_serial");
    SVX.screens = (int (*)(char *, int))(void *)GetProcAddress(exe, "sora_totk_screens");
    if (SV.snap) SVX.ray = (int (*)(const float *, const float *, float *, float *))(void *)GetProcAddress(exe, "sora_totk_raycast");
    if (!SVX.alive || !SVX.kill) SV.fx = 0;   // (an exe without the s320 magic fx calls: no rings)
#ifndef SORA_TOTK_NO_CAMP
    SVP.rc = (int (*)(int, int, const TcQuad *, int))(void *)GetProcAddress(exe, "sora_hud_menu_rc");
    SVP.quads = (void (*)(const TcQuad *, int))(void *)GetProcAddress(exe, "sora_hud_quads");
#endif
    e = sora_totk_cfg("TOTK_PROMPTS");
    SVP.icon = e && !strcmp(e, "xbox") ? 43 : 42;   // (LoK: g_mkpad 2 = the Xbox pad's Y, else Triangle)
    if (SV.menu == 1) sv_font_load();
    g_sv_prev_extra = g_combo_block_extra, g_combo_block_extra = sv_block_extra;
    const char *src = sv_doors_load();
    for (int i = 0; i < SVD.n; i++) sv_place(i), SV.armed[i] = true;
    SV.init = true;
    LOG("[savept] on: %d save points beside TotK's shrines (%s: surface %d, sky %d, cave %d, castle %d; near list %.0f m): "
        "radius %.1f m, ring %d %% (%s), side %.1f m fwd %.1f m; menu %d (%s), tab jump bit %d x%d after %d ms; exe %s%s%s",
        SVD.n, src, SVD.kinds[0], SVD.kinds[1], SVD.kinds[2], SVD.kinds[3], SV_NEAR_M, SV.r / 10.0f, SV.size,
        SV.fx ? "Cure's ring" : "no visuals", SV.side / 10.0f, SV.fwd / 10.0f, SV.menu,
        SV.menu == 1 ? "Triangle Save prompt" : SV.menu == 2 ? "+ on entry" : "none", SV.tab_btn, SV.tab_n, SV.tab_delay,
        SVX.inject ? "has sora_totk_inject" : "LACKS sora_totk_inject (no menu)",
        SVP.rc ? ", sora_hud_menu_rc (KH2's RC slot)" : ", no sora_hud_menu_rc (camp-font box)", SVX.serial ? "" : ", no sora_fx_serial");
    LOG("[savept] floor snap %s", !SV.snap ? "off (TOTK_SORA_SAVEPT_SNAP=1 = LoK's ray down every 3 s): the points stand at the door's height"
                                 : SVX.ray ? "ON (LoK sv_snap: a ray 6 m above to 10 m below, every 3 s within 60 m; sora_totk_raycast)"
                                           : "wanted, but this exe has no sora_totk_raycast: the door's height");
    for (int i = 0; i < SVD.n; i++)   // (the 4 Great Sky Island points as in s320 world; TOTK_SORA_SAVEPT_LOG=2: every point)
        if (SV.log >= 2 || (SVD.num[i] >= 60 && SVD.num[i] <= 63))
            LOG("[savept] %s (Dungeon%03d): door %.1f %.1f %.1f yaw %.3f -> point %.1f %.1f %.1f", sv_name(i), SVD.num[i], SVD.d[i][0],
                SVD.d[i][1], SVD.d[i][2], SVD.d[i][3], SV.pos[i][0], SV.pos[i][1], SV.pos[i][2]);
}

// LoK sv_refill: HP + MP to the max, the Drive gauge untouched, the chime + sparkle at Sora
static void sv_refill(const float p[3], int i) {
    int32_t life = -1, mx = -1, life2;
    sora_totk_link_life(&life, &mx);
    life2 = life;
    if (life > 0 && mx > 0) {   // (up to TotK's max hearts; the call returns the life written, -1 = no Link)
        int32_t w = sora_totk_link_set_life(mx);
        life2 = w >= 0 ? w : life;
    }
    float mp0 = MP.mp;
    bool ch = mp_charging();
    MP.mp = MP.mp_max, MP.charge = MP.charge_total = 0;
    SV.refills++;
    if (SV.log)
        LOG("[savept] refill at %s save point: HP %d -> %d (max %d), MP %.0f%s -> %.0f%s; Drive untouched (%d bars + %d)",
            sv_name(i), life, life2, mx, mp0, ch ? " (charging)" : "", MP.mp, g_mg_on ? "" : " (magic off)",
            DG.bars, DG.fill);
    sora_sfx_event("cure_heal", 0.8f);   // GUESS / INVENTED SE (LoK)
    if (SV.fx) sora_fx_event("cure_sparkle", p, S.face, KH_SCALE);
    if (SV.menu == 2) SV.menu_at = GetTickCount64() + 700;   // (LoK: after the sparkle, GUESS 0.7 s)
}

// every update with a world (sora_mod_frame, after KH2's pause menu block; the first call reads the settings): block = no free play (event, load, a menu
// screen, Sora not drawn, KH2's pause menu)
// (s323 env) LoK sv_snap: stand point i on the floor (a ray down), at most every 3 s. A ring already shown at the old height
// is ended so it comes back at the new one (LoK leaves it until it ends by itself).
static void sv_snap(int i, uint64_t now) {
    if (!SV.snap || !SVX.ray || now - SV.snap_ms[i] < 3000) return;
    SV.snap_ms[i] = now;
    float a[3], b[3], h[3] = {0}, n[3] = {0};
    sv_snap_ray(SV.pos[i], a, b);
    int got = SVX.ray(a, b, h, n);
    float y0 = SV.pos[i][1], y = sv_snap_y(y0, got, h, n);
    SVX.snaps++;
    if (got != 1) SVX.snap_miss++;
    if (fabsf(y - y0) > 0.02f) {
        SV.pos[i][1] = y, SVX.snap_moves++;
        if (SV.fxh[i] > 0) sv_fx_off(i);
        if (SV.log) LOG("[savept] floor snap: %s point %.2f -> %.2f (floor %.2f, normal y %.2f)", sv_name(i == SV_DBG ? -1 : i), y0, y, h[1], n[1]);
    } else if (got != 1 && SV.log && SVX.snap_miss <= 5)
        LOG("[savept] floor snap: %s point at %.2f: no floor within 6 m above / 10 m below (ray %d), stays", sv_name(i == SV_DBG ? -1 : i), y0, got);
}

static void savept_tick(const float p[3], bool block, bool latch) {
    static bool tried;
    if (!tried) tried = true, savept_init();   // (lazy: the shared init chain line stays as it is)
    if (!SV.on || !SV.init) return;
    if (latch) pad_tick();   // (no combo / KH2 pause menu read the pad this update)
    uint64_t now = GetTickCount64();
    if (!block && SVX.here > 0 && !SVX.here_done) {   // (LoK savehere: the debug point at Link's feet, not armed)
        SVX.here_done = true;
        memcpy(SV.pos[SV_DBG], p, 12), SV.have_dbg = true, SV.armed[SV_DBG] = false, SV.snap_ms[SV_DBG] = 0;
        SV.pos[SV_DBG][1] += SVX.here_dy / 100.0f;   // (s323 env TEST AID: above the floor, for the snap)
        LOG("[savept] debug point at %.2f %.2f %.2f (TOTK_SORA_SAVEHERE: not armed, step out %.1f m and back in)", p[0], p[1], p[2],
            SV.r / 10.0f + 2.5f);
    }
    (void)SVX.no_ray_said;
    sv_tab_tick(now);
    sv_test_close(now);
    sv_screens_log(now);
    if (SV.menu_at && now >= SV.menu_at) {   // (LoK sv_menu_tick: menu 2)
        SV.menu_at = 0;
        if (!block) sv_menu_now();
    }
    if (SV.have_dbg && SVX.here_done && now - SVX.here_ms >= 500 && SVX.here_n < 40) {   // (test aid: where Link is from it, 20 s)
        SVX.here_ms = now, SVX.here_n++;
        LOG("[savept] debug point: Link %.2f m away (dy %.2f), armed %d", sv_dist(SV_DBG, p), p[1] - SV.pos[SV_DBG][1], SV.armed[SV_DBG]);
    }
    SV.inside = 0;
    if (block) { sv_prompt_close("no free play"); return; }
    if (sv_near_due(p, now)) {   // (s320 shrines) only the doors near Link are ticked; a ring that left the list goes
        int left[SV_MAX], nl = 0, was = SV.nnear;
        int n = sv_near_build(p, now, left, &nl);
        for (int k = 0; k < nl; k++) sv_fx_off(left[k]);
        static bool said;   // (the first list always, then on a change: with the nearest point of all, wherever it is)
        if (SV.log && (n != was || !said)) {
            int best = -1;
            for (int i = 0; i < SVD.n; i++)
                if (best < 0 || sv_dist(i, p) < sv_dist(best, p)) best = i;
            said = true;
            LOG("[savept] near Link: %d save point(s) within %.0f m; nearest %s at %.0f m", n, SV_NEAR_M, best >= 0 ? sv_name(best) : "none",
                best >= 0 ? sv_dist(best, p) : 0.0f);
        }
    }
    for (int k = 0; k <= SV.nnear; k++) {
        int i = k < SV.nnear ? SV.nlist[k] : SV_DBG;
        if (i == SV_DBG && !SV.have_dbg) continue;
        float d = sv_dist(i, p);
        if (d < 60.0f) sv_snap(i, now);   // (s323 env, LoK: before the ring's spawn below)
        if (SV.fx && d < 40.0f) {   // the ring's fx only close by (the exe's 32 fx slots are shared with the spells)
            if (!sv_fx_mine(i)) {
                int h = sora_fx_event("cure_ring", SV.pos[i], 0, KH_SCALE * (float)SV.size / 100.0f);
                SV.fxh[i] = h >= 0 ? h + 1 : 0, SV.fxg[i] = h >= 0 && SVX.serial ? SVX.serial(h) : 0;
            }
        } else if (SV.fxh[i] > 0) sv_fx_off(i);
        if (sv_step(i, p)) sv_refill(p, i);
    }
    // the Save prompt (LoK rc_tick's first block): on the ground, no KH2 menu up
    bool menu0 = (g_mg_on && (M.sub >= 0 || M.shortcut)) || camp_busy();
    bool sok = sv_offer(now) && !menu0 && S.ph == PH_GROUND && sv_prompt_ok() && !(g_sv_busy_hook && g_sv_busy_hook());
    uint64_t tri = sv_tri_bit(kh2_layout());
    if (SVP.up) {
        if (!sok) { sv_prompt_close(SV.inside ? "busy" : "left the ring"); return; }
        if (g_pad_ok && (g_pad.pressed & tri)) {
            g_pad.pressed &= ~tri;
            sora_sfx_event("decide", 1.0f);
            LOG("[savept] Save: Triangle (Switch bit %llu)", (unsigned long long)(tri == 1 ? 0 : 2));
            sv_prompt_close("used");
            sv_menu_now();
            return;
        }
        sv_prompt_draw();
        return;
    }
    if (sv_offer(now) && !sv_prompt_ok() && !SVX.prompt_said) SVX.prompt_said = true, LOG("[savept] camp font / exe quads missing: no Save prompt");
    if (sok) {
        SVP.up = true, SVP.t0 = now, SVP.blocked = tri;
        sora_sfx_event("submenu", 1.0f);   // GUESS (LoK): KH2's REACT appear SE was not found; the menu's submenu SE
        LOG("[savept] Save prompt up (Triangle) at the %s point", SV.inside - 1 == SV_DBG ? "debug" : sv_name(SV.inside - 1));
        sv_prompt_draw();
    }
}
// on the present while TotK is paused (sora_mod_present): the tab jump and the test close run on (no player update then)
static void savept_present(void) {
    if (!SV.on || !SV.init) return;
    uint64_t now = GetTickCount64();
    sv_tab_tick(now);
    sv_test_close(now);
    sv_screens_log(now);
}
static void savept_rest(void) {   // no world (a load): the rings and the prompt go; the points stay
    if (!SV.on || !SV.init) return;
    sv_prompt_close("no world");
    sv_off_all();
}
static void savept_unload(void) {
    if (!SV.on || !SV.init) return;
    sv_prompt_close("unload");
    sv_off_all();
    LOG("[savept] unload: %u refill(s), %u menu(s); floor snap %u ray(s), %u moved, %u no floor", SV.refills, SV.menus, SVX.snaps,
        SVX.snap_moves, SVX.snap_miss);
}
#endif
