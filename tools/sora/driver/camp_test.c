// Host test of tools/sora/driver/sora_totk_camp.h (s320 menu A3): the glue around Sora in BotW's KH2 menu pages: the +
// gate, the open / close state machine across the player update and the paused present, page routing (refused rows,
// Status, the Debug page's hide mask, God Mode, the "TotK Menu" hand-over), the pad block, the close press, the late
// edge, the aborts, and the quad conversion. Fakes stand in for the exe. Reads D:/SoraBotW/data/hud/camp_seq.bin (or
// argv[1]) read only. Build + run: sh tools/sora/driver/camp_test.sh
#define TC_HOST_TEST 1
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

static int g_fail, g_pass;
#define CHECK(c, ...) do { if (c) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static char g_logs[64][300];
static int g_nlog, g_verbose;
static void LOG(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_logs[g_nlog % 64], sizeof g_logs[0], fmt, ap);
    va_end(ap);
    if (g_verbose) printf("  log: %s\n", g_logs[g_nlog % 64]);
    g_nlog++;
}
static bool logged(const char *part) {   // in the last 64 lines
    for (int i = 0; i < 64 && i < g_nlog; i++) if (strstr(g_logs[i], part)) return true;
    return false;
}
static void logs_clear(void) { g_nlog = 0; memset(g_logs, 0, sizeof g_logs); }

#include "sora_input.h"   // (runtime/: SoraTotkPad; its exe prototypes are not called here)

static const char *g_seq_path = "D:/SoraBotW/data/hud/camp_seq.bin";
static const char *g_cfg_camp = "1", *g_cfg_pages = NULL;
static const char *g_cfg_kb = NULL, *g_cfg_kb_file = "Z:/no/such/kh2_keyblades.json";   // (s320 menub)
static const char *g_cfg_buster = NULL;   // (s324 bustertears: TOTK_SORA_KBBUSTER)
static const char *g_cfg_ab = NULL, *g_cfg_ab_file = "Z:/no/such/kh2_abilities.json";   // (s320 menuc)
static const char *sora_totk_cfg(const char *n) {
    if (!strcmp(n, "TOTK_SORA_CAMP")) return g_cfg_camp;
    if (!strcmp(n, "TOTK_SORA_CAMPSEQ")) return g_seq_path;
    if (!strcmp(n, "TOTK_SORA_CAMP_PAGES")) return g_cfg_pages;
    if (!strcmp(n, "TOTK_SORA_KB")) return g_cfg_kb;
    if (!strcmp(n, "TOTK_SORA_KB_FILE")) return g_cfg_kb_file;
    if (!strcmp(n, "TOTK_SORA_KBBUSTER")) return g_cfg_buster;
    if (!strcmp(n, "TOTK_SORA_ABIL")) return g_cfg_ab;   // (s320 menuc)
    if (!strcmp(n, "TOTK_SORA_ABIL_FILE")) return g_cfg_ab_file;
    return NULL;
}

// (s320 menub) the Keyblades (sora_totk_kb.h, included by the camp header): no levels / hits here
#define KBT_HOST_TEST 1
#define KBT_NO_LEVELS 1
#define ABT_HOST_TEST 1   // (s320 menuc: sora_totk_abil.h without the driver's combo / levels)
#define ABT_NO_LEVELS 1
#define SL_KEY_STR 3   // (= sora_totk_hits.h / sora_totk_magic.h: the Kingdom Key's Str / Mag while TOTK_SORA_KB is off)
#define MG_KEY_MAG 1
#include "sora_totk_camp.h"

// ---- the fake exe
static int f_nquads, f_quad_calls, f_clears;
static TcQuad f_q[TC_QUADS];
static void f_quads(const TcQuad *q, int n) { f_quad_calls++; f_nquads = n; if (n > 0) memcpy(f_q, q, sizeof *q * (size_t)n); else f_clears++; }
static uint64_t f_inj_mask; static int f_inj_reads, f_injects;
static void f_inject(uint64_t m, int r) { f_inj_mask = m, f_inj_reads = r, f_injects++; }
static char f_scr[300];
static int f_screens(char *out, int n) { snprintf(out, (size_t)n, "%s", f_scr); return f_scr[0] ? 1 : 0; }
static uint64_t f_block = 0; static int f_block_calls;
static void f_blockfn(uint64_t m) { f_block = m, f_block_calls++; }
static uint64_t f_pad_pressed, f_pad_held; static int f_pad_calls;
static int f_pad(SoraTotkPad *o) { f_pad_calls++; o->pressed = f_pad_pressed, o->held = f_pad_held, f_pad_pressed = 0; return 1; }
static int f_since = 0;
static int f_since_fn(void) { return f_since; }
static unsigned f_updates = 1;
static unsigned f_updates_fn(void) { return f_updates; }
static int32_t f_set_life = -1; static int f_set_life_calls;
static int f_set_life_fn(int32_t l) { f_set_life = l, f_set_life_calls++; return l; }
static char f_last_se[32]; static int f_se_n;
static int f_sfx(const char *n, float g) { (void)g; snprintf(f_last_se, sizeof f_last_se, "%s", n); f_se_n++; return 0; }
static double f_now = 1000;
static double f_now_fn(void) { return f_now; }

static void bind_fakes(bool with_inject) {
    memset(&TCX, 0, sizeof TCX);
    TCX.quads = f_quads, TCX.inject = with_inject ? f_inject : NULL, TCX.screens = f_screens, TCX.block = f_blockfn, TCX.pad = f_pad;
    TCX.since_update_ms = f_since_fn, TCX.updates = f_updates_fn, TCX.set_life = f_set_life_fn, TCX.sfx = f_sfx, TCX.now_ms = f_now_fn;
}
static void reset(bool with_inject) {
    free(TC.buf);
    memset(&TC, 0, sizeof TC);
    TC.log = 1, TC.inject_reads = 2, TC.repulse_ms = 500, TC.close_btn = CP_BTN_PLUS;
    snprintf(TC.pause_name, sizeof TC.pause_name, "PauseMenuBG_00");
    g_tc_god = 0;
    camp_init();
    bind_fakes(with_inject);
    f_scr[0] = 0, f_block = 0, f_injects = 0, f_quad_calls = f_clears = 0, f_set_life_calls = 0, f_since = 0, f_se_n = 0;
    logs_clear();
}
static TcIn world(void) {
    TcIn in = {.in_world = true, .wflags = 0, .sora_shown = true, .life = 12, .max = 12, .lv = 3, .exp = 120, .next_exp = 184,
               .str = 4, .mag = 6, .def = 3, .ap_max = 4};
    return in;
}
// one player update (16.7 ms) with these presses
static void upd(TcIn in, uint64_t press, uint64_t held) {
    f_now += 16.7, f_updates++, f_since = 0;
    in.pressed = press, in.held = held;
    camp_update(&in);
}
// one paused present (16.7 ms)
static void pres(uint64_t press) {
    f_now += 16.7, f_since += 17;
    f_pad_pressed = press;
    camp_present();
}
static void pres_n(int n) { for (int i = 0; i < n; i++) pres(0); }
// the open path: + in an update, TotK's pause opens, presents until the layout is up
static void open_menu(void) {
    upd(world(), CP_BTN_PLUS, CP_BTN_PLUS);
    snprintf(f_scr, sizeof f_scr, "PlayerStatus_00 PauseMenuBG_00 Pouch_00");
    f_since = 120;
    for (int i = 0; i < 200 && !(TC.page.state == CP_OPEN && TC.page.layout_l2 == 1); i++) pres(0);
}
static bool tree_has(const char *txt) {
    for (int i = 0; i < TC.page.tree.used; i++) if (!strcmp(TC.page.tree.n[i].d.text, txt)) return true;
    return false;
}
static void until_open(int page) { for (int i = 0; i < 300 && !(TC.page.state == CP_OPEN && TC.page.page == page && TC.page.layout_l2 == 1); i++) pres(0); }

static void test_hide_mask(void) {
    CHECK(tc_db_nshown_() == 2, "God Mode + Mod Cost shown, got %d", tc_db_nshown_());   // (s328 costmeter: + LoK's read-only Mod Cost)
    CHECK(tc_db_be_(0) == 5, "shown row 0 = God Mode (backend 5), got %d", tc_db_be_(0));
    CHECK(tc_db_be_(1) == CP_DB_R_COST, "shown row 1 = Mod Cost (backend %d), got %d", CP_DB_R_COST, tc_db_be_(1));
}

// (s321 outdodge) a later header's Debug rows (sora_totk_outfit.h 8 Outfit, sora_totk_bdodge.h 17 Aerial Dodge): shown in
// CP_DB_ORD's order while hooked, their value / set routed to the hooks, hidden again without them
static int h_of, h_ad, h_sets;
static int h_of_state(void) { return h_of; }
static int h_of_set(int v, const char *why) { (void)why; h_sets++; return h_of = v; }
static int h_ad_state(void) { return h_ad; }
static int h_ad_set(int v, const char *why) { (void)why; h_sets++; return h_ad = v > 3 ? 3 : v; }
static void test_row_hooks(void) {
    g_tc_row_state[8] = h_of_state, g_tc_row_set[8] = h_of_set;
    g_tc_row_state[17] = h_ad_state, g_tc_row_set[17] = h_ad_set;
    CHECK(tc_db_nshown_() == 4, "Outfit + God Mode + Aerial Dodge + Mod Cost shown, got %d", tc_db_nshown_());
    CHECK(tc_db_be_(0) == 8 && tc_db_be_(1) == 5 && tc_db_be_(2) == 17, "LoK's order Outfit, God Mode, Aerial Dodge, got %d %d %d",
          tc_db_be_(0), tc_db_be_(1), tc_db_be_(2));
    CHECK(tc_dbm_set(8, 3, "test") == 3 && h_of == 3 && tc_dbm_state(8) == 3, "Outfit row set 3 -> hook, got %d", h_of);
    CHECK(tc_dbm_set(17, 5, "test") == 3 && tc_dbm_state(17) == 3, "Aerial Dodge row clamps to LV3, got %d", h_ad);
    CHECK(h_sets == 2, "two hook sets, got %d", h_sets);
    g_tc_row_set[17] = NULL;   // (half a hook = hidden)
    CHECK(tc_db_nshown_() == 3, "a row without its set hook is hidden, got %d", tc_db_nshown_());
    g_tc_row_state[8] = NULL, g_tc_row_set[8] = NULL, g_tc_row_state[17] = NULL;
    CHECK(tc_db_nshown_() == 2 && tc_db_be_(0) == 5, "no hooks: God Mode (+ Mod Cost) only again, got %d", tc_db_nshown_());
    CHECK(tc_dbm_set(8, 2, "test") == 0, "Outfit row refused without its hook");
}

static void test_quad(void) {
    SoraHudQuad s;
    memset(&s, 0, sizeof s);
    float xs[4] = {10, 30, 10, 30}, ys[4] = {5, 5, 25, 25};
    for (int k = 0; k < 4; k++) s.x[k] = xs[k], s.y[k] = ys[k], s.u[k] = (float)(k * 2), s.v[k] = (float)(k * 3), s.col[k] = 0x80808080u + (uint32_t)k;
    s.wrap[0] = 4, s.wrap[1] = 20, s.tex = 0, s.blend = 2;
    TcQuad d;
    tc_quad_from_lok(&d, &s);
    CHECK(d.flags == (TC_Q_CORNERS | TC_Q_WRAP), "flags %#x", d.flags);
    CHECK(d.x == 10 && d.y == 5 && d.w == 20 && d.h == 20, "rect %g %g %g %g", d.x, d.y, d.w, d.h);
    bool same = true;
    for (int k = 0; k < 4; k++) same &= d.cx[k] == s.x[k] && d.cy[k] == s.y[k] && d.cu[k] == s.u[k] && d.cv[k] == s.v[k] && d.ccol[k] == s.col[k] && d.wrap[k] == s.wrap[k];
    CHECK(same, "corners / colours / wrap copied");
    CHECK(d.blend == 2 && d.tex == 0, "blend / tex");
    s.tex = 2, s.wrap[0] = s.wrap[1] = 0;
    tc_quad_from_lok(&d, &s);
    CHECK(d.flags == (TC_Q_CORNERS | TC_Q_SOLID), "solid flags %#x", d.flags);
}

static void test_off(void) {
    g_cfg_camp = "0";
    reset(true);
    CHECK(!camp_on(), "TOTK_SORA_CAMP 0 = off");
    upd(world(), CP_BTN_PLUS, CP_BTN_PLUS);
    CHECK(TC.page.state == CP_CLOSED && f_block_calls == 0 && f_quad_calls == 0, "off: + left alone, no block, no quads");
    g_cfg_camp = "1";
}

static void test_gate(void) {
    reset(true);
    TcIn in = world();
    in.life = 0;
    upd(in, CP_BTN_PLUS, CP_BTN_PLUS);
    CHECK(TC.page.state == CP_CLOSED && logged("Link not alive"), "dead Link: + left to TotK");
    in = world(), in.wflags = 1;
    upd(in, CP_BTN_PLUS, CP_BTN_PLUS);
    CHECK(TC.page.state == CP_CLOSED && logged("event"), "event: + left to TotK");
    in = world(), in.wflags = 4, in.hud_only = false;
    upd(in, CP_BTN_PLUS, CP_BTN_PLUS);
    CHECK(TC.page.state == CP_CLOSED, "a menu screen: + left to TotK");
    in = world(), in.sora_shown = false;
    upd(in, CP_BTN_PLUS, CP_BTN_PLUS);
    CHECK(TC.page.state == CP_CLOSED, "Sora not drawn: + left to TotK");
    in = world(), in.wflags = 4, in.hud_only = true;
    upd(in, CP_BTN_PLUS, CP_BTN_PLUS);
    CHECK(TC.page.state == CP_WAIT_PAUSE, "only HUD screens: opens (state %d)", TC.page.state);
    CHECK(f_block == (TC_ALL_BTNS & ~CP_BTN_PLUS), "open: all blocked but + (%#llx)", (unsigned long long)f_block);
    CHECK(f_nquads > 1 && f_q[0].tex == 2 && (f_q[0].flags & TC_Q_SOLID), "quads sent, backdrop first (n %d)", f_nquads);
    CHECK(!strcmp(f_last_se, "submenu"), "open sound, got %s", f_last_se);
}

static void test_no_exe_parts(void) {
    reset(false);   // an exe without sora_totk_inject
    upd(world(), CP_BTN_PLUS, CP_BTN_PLUS);
    CHECK(TC.page.state == CP_CLOSED && !TC.ok && logged("sora_totk_inject not in this exe"), "no inject: + stays TotK's");
    reset(true);
    TCX.quads = NULL;
    upd(world(), CP_BTN_PLUS, CP_BTN_PLUS);
    CHECK(TC.page.state == CP_CLOSED && logged("sora_hud_quads not in this exe"), "no quads: + stays TotK's");
}

static void test_no_pause_abort(void) {
    reset(true);
    upd(world(), CP_BTN_PLUS, CP_BTN_PLUS);
    for (int i = 0; i < 40 && TC.page.state != CP_CLOSED; i++) upd(world(), 0, 0);   // TotK never pauses, the world runs
    CHECK(TC.page.state == CP_CLOSED && logged("abort no-pause") && f_block == 0 && f_clears > 0, "no pause: abort, pad + screen back");
}

static void test_status_and_close(void) {
    reset(true);
    TcIn w0 = world();
    CHECK(!camp_needs_vals(&w0) && !camp_needs_vals(NULL), "(fixrev #20) closed, no +: no page values read");
    w0.pressed = CP_BTN_PLUS;
    CHECK(camp_needs_vals(&w0), "(fixrev #20) closed, + this update: the values read (the snapshot may open)");
    open_menu();
    CHECK(camp_busy(), "busy while open");
    w0.pressed = 0;
    CHECK(camp_needs_vals(&w0), "(fixrev #20) open: the values read every update");
    CHECK(TC.page.state == CP_OPEN && TC.page.layout_l2 == 1, "open on the present side (state %d l2 %d)", TC.page.state, TC.page.layout_l2);
    CHECK(tree_has("TotK Menu"), "the hand-over row reads TotK Menu");
    CHECK(!tree_has("BotW Menu"), "no BotW Menu row");
    CHECK(f_block == TC_ALL_BTNS, "open: everything blocked (%#llx)", (unsigned long long)f_block);
    // Equipment (row 0): refused
    pres(CP_BTN_A);
    CHECK(TC.page.page == 0 && TC.page.state == CP_OPEN && !strcmp(f_last_se, "error") && logged("Equipment: not in Tears"), "Equipment refused");
    pres(CP_BTN_DOWN);
    pres(CP_BTN_A);
    CHECK(TC.page.page == 0 && !strcmp(f_last_se, "error"), "Abilities refused");
    pres(CP_BTN_DOWN);
    pres(CP_BTN_A);
    CHECK(TC.page.page == 0 && !strcmp(f_last_se, "error"), "Customize refused");
    pres(CP_BTN_DOWN);
    CHECK(TC.page.row == CP_ROW_STATUS, "row Status (%d)", TC.page.row);
    pres(CP_BTN_A);
    until_open(1);
    CHECK(TC.page.page == 1 && TC.page.state == CP_OPEN, "Status page (page %d state %d)", TC.page.page, TC.page.state);
    CHECK(TC.v.st[0].lv == 3 && TC.v.st[0].str == 4 + 3 && TC.v.st[0].mag == 6 + 1 && TC.v.st[0].ap_max == 4 && TC.v.st[0].next == 64,
          "Status values: LV %d Str %d Mag %d AP %d next %d", TC.v.st[0].lv, TC.v.st[0].str, TC.v.st[0].mag, TC.v.st[0].ap_max, TC.v.st[0].next);
    CHECK(TC.v.munny < 0 && TC.v.time_s < 0 && TC.v.hp[0] == 12, "munny / time -- , HP 12");
    pres(CP_BTN_B);
    until_open(0);
    CHECK(TC.page.page == 0 && TC.page.row == CP_ROW_STATUS, "B: back to the top page on Status");
    // + closes: close anims, then the close press is injected until TotK unpauses
    int inj0 = f_injects;
    pres(CP_BTN_PLUS);
    for (int i = 0; i < 200 && TC.page.state != CP_PULSE; i++) pres(0);
    CHECK(TC.page.state == CP_PULSE, "closing -> pulse (%d)", TC.page.state);
    pres_n(3);
    CHECK(f_injects == inj0 + 1 && f_inj_mask == CP_BTN_PLUS && f_inj_reads == 2, "one + injected (%d)", f_injects - inj0);
    CHECK(!(f_block & CP_BTN_PLUS), "the close button is not blocked while it pulses");
    pres_n(10);   // TotK still paused: the second pulse edge comes ~133 ms later; refused until 500 ms
    CHECK(f_injects == inj0 + 1, "no second press before 500 ms (%d)", f_injects - inj0);
    f_scr[0] = 0;   // TotK's pause closed: the world runs again
    upd(world(), 0, 0);
    CHECK(TC.page.state == CP_CLOSED && f_block == 0 && TC.closes == 1, "closed, pad back (block %#llx)", (unsigned long long)f_block);
    CHECK(f_nquads == 0, "quads cleared");
}

static void test_repulse(void) {
    reset(true);
    open_menu();
    pres(CP_BTN_B);
    for (int i = 0; i < 200 && TC.page.state != CP_PULSE; i++) pres(0);
    int inj0 = f_injects;
    for (int i = 0; i < 40 && TC.page.state == CP_PULSE; i++) pres(0);   // TotK ignores the presses
    CHECK(f_injects - inj0 >= 2, "TotK stays paused: the press again after 500 ms (%d)", f_injects - inj0);
    for (int i = 0; i < 100 && TC.page.state != CP_CLOSED; i++) pres(0);
    CHECK(TC.page.state == CP_CLOSED && logged("abort close-timeout") && f_block == 0, "close timeout: abort, pad back");
}

static void test_handover(void) {
    reset(true);
    open_menu();
    for (int i = 0; i < 4; i++) pres(CP_BTN_DOWN);
    CHECK(TC.page.row == CP_ROW_BOTW, "row TotK Menu (%d)", TC.page.row);
    CHECK(tree_has("Open the TotK menu."), "its help line");
    pres(CP_BTN_A);
    CHECK(TC.page.state == CP_HANDOVER && f_block == 0 && f_nquads == 0 && TC.handovers == 1, "handover: no block, no quads");
    pres_n(5);
    CHECK(TC.page.state == CP_HANDOVER, "stays handed over while TotK's menu is open");
    f_scr[0] = 0;
    upd(world(), CP_BTN_PLUS, CP_BTN_PLUS);   // (the + that closed TotK's inventory was latched by the paused presents; a stray one here does not reopen)
    CHECK(TC.page.state == CP_CLOSED, "TotK unpaused: closed (%d)", TC.page.state);
}

static void test_debug_god(void) {
    reset(true);
    open_menu();
    pres(CP_BTN_UP);   // (wraps to the last row)
    CHECK(TC.page.row == CP_ROW_DEBUG, "row Debug Menu (%d)", TC.page.row);
    pres(CP_BTN_A);
    until_open(5);
    CHECK(TC.page.page == 5, "Debug page");
    CHECK(tree_has("God Mode") && !tree_has("Sora Level") && !tree_has("No Clip") && !tree_has("Become Sora"), "only God Mode shown");
    pres(CP_BTN_DOWN);   // (s328 costmeter: the read-only Mod Cost row under it; A there sets nothing)
    CHECK(TC.page.db_row == 1 && tree_has("Mod Cost"), "Mod Cost under God Mode (%d)", TC.page.db_row);
    pres(CP_BTN_A);
    CHECK(g_tc_god == 0 && TC.page.db_v[5] == 0, "A on Mod Cost: nothing set");
    pres(CP_BTN_DOWN);
    CHECK(TC.page.db_row == 1, "last row: the cursor stays (%d)", TC.page.db_row);
    pres(CP_BTN_UP);
    CHECK(TC.page.db_row == 0, "back on God Mode (%d)", TC.page.db_row);
    pres(CP_BTN_A);
    CHECK(g_tc_god == 1 && TC.page.db_v[5] == 1, "A: God Mode on");
    pres(0);   // (db_rebuild)
    CHECK(tree_has("On"), "shows On");
    char env[32] = "";
    GetEnvironmentVariableA(TC_ENV, env, sizeof env);
    CHECK(!strcmp(env, "god=1"), "kept in the env for a hot reload (%s)", env);
    pres(CP_BTN_B);
    until_open(0);
    CHECK(TC.page.row == CP_ROW_DEBUG, "back on the Debug row");
    TcIn in = world();
    in.life = 5;
    f_scr[0] = 0;
    upd(in, 0, 0);   // (world running under the menu: counts toward the abort, God refills meanwhile)
    CHECK(f_set_life == 12 && f_set_life_calls == 1, "God Mode refills Link (%d)", f_set_life);
    in.life = 0;
    upd(in, 0, 0);
    CHECK(f_set_life_calls == 1, "dead Link left alone");
    for (int i = 0; i < 5; i++) upd(world(), 0, 0);
    CHECK(TC.page.state == CP_CLOSED && logged("world runs again under the menu") && f_block == 0, "world runs under the menu: abort");
    // a hot reload keeps it: camp_init reads the env
    TC.inited = false;
    g_tc_god = 0;
    camp_init();
    CHECK(g_tc_god == 1, "God Mode back after a reload");
    SetEnvironmentVariableA(TC_ENV, NULL);
    g_tc_god = 0;
}

#if SORA_COOPDBG
// (s325 tcoop06) the co-op driver's Co-op Tests status rows: shown after the Debug page's own rows, R1 jumps there (title
// "Co-op Tests"), L1 back; A = read again through the driver's set hook; the tick hook runs while the page is open
static int c_sets, c_set_i = -9, c_set_v = -9, c_ticks, c_vals, c_hps;
static void c_vals_fn(CpVals *v) {
    c_vals++;
    static const int V[6] = {DBC_ROOM_UDP, 1, 23, 5, 1, 1};   // Room UDP, 1 friend, 23 ms, 0.5%, same release, sealed
    for (int i = 0; i < DBC_N; i++) v->db_v[CP_DB_BASE_ROWS + i] = DBC_ROWS[i].kind == DBC_K_STATUS ? V[DBC_ROWS[i].id] : -1;
    for (int i = 0; i < DBC_N; i++)   // (s327 hpscale2) the Enemy HP scaling row: the key's number (the driver's g_hpscale)
        if (DBC_ROWS[i].key && !strcmp(DBC_ROWS[i].key, "hpscale")) v->db_v[CP_DB_BASE_ROWS + i] = c_hps;
    memset(v->db_fname, 0, sizeof v->db_fname);
    snprintf(v->db_fname[0], sizeof v->db_fname[0], "B");
}
static int c_set_fn(int i, int val, const char *why) {
    (void)why;
    c_sets++, c_set_i = i, c_set_v = val;
    if (DBC_ROWS[i].key && !strcmp(DBC_ROWS[i].key, "hpscale")) c_hps = val;   // (s327 hpscale2: as net_live_set: in force)
    return val;
}
static void c_tick_fn(CampPage *pg, CpVals *v) { (void)pg, (void)v; c_ticks++; }
static void test_coop_rows(void) {
    reset(true);
    CHECK(tc_db_nshown_() == 2, "no driver hooks: God Mode (+ Mod Cost) only (%d)", tc_db_nshown_());   // (s328 costmeter: + Mod Cost, a shown row before the co-op rows)
    g_tc_dbc_vals = c_vals_fn, g_tc_dbc_set = c_set_fn, g_tc_dbc_tick = c_tick_fn;
    int hp = -1;   // (s327 hpscale2) LoK's Enemy HP scaling row (a LoK tree with it): shown after the status rows
    for (int i = 0; i < DBC_N; i++) if (DBC_ROWS[i].key && !strcmp(DBC_ROWS[i].key, "hpscale")) hp = i;
    int ns = 8 + (hp >= 0);
    CHECK(tc_db_nshown_() == ns && tc_db_nbase_() == 2, "God Mode + Mod Cost + 6 status rows%s (%d, base %d)", hp >= 0 ? " + Enemy HP scaling" : "",
          tc_db_nshown_(), tc_db_nbase_());
    CHECK(tc_db_be_(0) == 5 && tc_db_be_(1) == CP_DB_R_COST && tc_db_be_(2) == CP_DB_BASE_ROWS && tc_db_be_(7) == CP_DB_BASE_ROWS + 5,
          "shown -> backend: %d %d %d %d", tc_db_be_(0), tc_db_be_(1), tc_db_be_(2), tc_db_be_(7));
    CHECK(hp < 0 || tc_db_be_(8) == CP_DB_BASE_ROWS + hp, "shown 8 -> the hpscale row (%d)", tc_db_be_(8));
    open_menu();
    pres(CP_BTN_UP);
    pres(CP_BTN_A);
    until_open(5);
    CHECK(TC.page.page == 5 && tree_has("Debug Menu") && tree_has("God Mode") && !tree_has("Co-op Tests"), "Debug page, own title");
    CHECK(c_vals > 0 && TC.page.db_v[CP_DB_BASE_ROWS] == DBC_ROOM_UDP, "values at open from the driver (%d)", TC.page.db_v[CP_DB_BASE_ROWS]);
    int t0 = c_ticks;
    pres(CP_BTN_R);
    CHECK(TC.page.db_row == 2 && TC.page.db_top <= 2 && TC.page.db_row < TC.page.db_top + CP_DB_VIS, "R1: the first co-op row (shown %d, top %d)",
          TC.page.db_row, TC.page.db_top);   // (s327: 8 rows with hpscale: the 7-row window starts at the co-op rows)
    CHECK(tree_has("Co-op Tests") && tree_has("Room") && tree_has("UDP") && tree_has("Ping") && tree_has("23 ms") && tree_has("Encrypted"),
          "Co-op Tests title + status rows with their values");
    CHECK(!tree_has("Slam outside duels") && !tree_has("Warp to Friend") && !tree_has("Blood Moon now"), "LoK's toggles / warps hidden");
    CHECK(c_ticks > t0, "the tick hook runs while the page is open (%d)", c_ticks - t0);
    for (int i = 0; i < 9; i++) pres(CP_BTN_DOWN);
    CHECK(TC.page.db_row == ns - 1, "Down stops on the last co-op row (%d)", TC.page.db_row);
    if (hp >= 0) {   // (s327 hpscale2) Enemy HP scaling: Off -> 50% through the driver's set hook (LoK's page input: the key's number)
        CHECK(tree_has("Enemy HP scaling") && !tree_has("50%"), "the Enemy HP scaling row, Off");
        pres(CP_BTN_RIGHT), pres(0);   // (pres(0): the release + the page's redraw after the hook)
        CHECK(c_sets == 1 && c_set_i == hp && c_set_v == 50 && TC.page.db_v[CP_DB_BASE_ROWS + hp] == 50 && tree_has("50%"),
              "Right: hpscale 50 through the hook (sets %d, row %d, val %d)", c_sets, c_set_i, c_set_v);
        pres(CP_BTN_RIGHT), pres(0);
        CHECK(c_sets == 2 && c_set_v == 100 && tree_has("100%"), "Right: hpscale 100 (val %d)", c_set_v);
        pres(CP_BTN_RIGHT), pres(0);
        CHECK(c_sets == 2, "Right at 100%%: nothing (%d)", c_sets);
        pres(CP_BTN_A), pres(0);
        CHECK(c_sets == 3 && c_set_v == 0, "A wraps to Off (val %d)", c_set_v);
        c_sets = 0, c_set_i = c_set_v = -9;
    }
    for (int i = 0; i < 9 && TC.page.db_row > 3; i++) pres(CP_BTN_UP);
    CHECK(TC.page.db_row == 3, "Friends row (%d)", TC.page.db_row);
    pres(CP_BTN_A);
    CHECK(c_sets == 1 && c_set_i == 1 && c_set_v == 1, "A: read again through the hook (row %d, val %d)", c_set_i, c_set_v);
    CHECK(g_tc_god == 0, "God Mode untouched");
    pres(0);
    pres(CP_BTN_L);
    CHECK(TC.page.db_row == 0 && tree_has("Debug Menu") && !tree_has("Co-op Tests"), "L1: back to the top (%d)", TC.page.db_row);
    pres(CP_BTN_A);
    CHECK(g_tc_god == 1 && c_sets == 1, "God Mode row still its own");
    g_tc_god = 0;
    SetEnvironmentVariableA(TC_ENV, NULL);
    pres(CP_BTN_B);
    until_open(0);
    g_tc_dbc_vals = NULL, g_tc_dbc_set = NULL, g_tc_dbc_tick = NULL;
}
#endif

static void test_late_edge(void) {
    reset(true);
    upd(world(), 0, 0);   // the last update: free play
    snprintf(f_scr, sizeof f_scr, "PauseMenuBG_00");
    f_since = 110;
    pres(CP_BTN_PLUS);    // TotK paused on the + read: the first paused present latches it
    CHECK(TC.page.state == CP_OPEN && TC.late_opens == 1, "late edge opens (state %d)", TC.page.state);
    // no late edge when the world stood still long before (Purah Pad, then +)
    reset(true);
    upd(world(), 0, 0);
    snprintf(f_scr, sizeof f_scr, "PauseMenuBG_00");
    f_since = 900;
    pres(CP_BTN_PLUS);
    CHECK(TC.page.state == CP_CLOSED, "late + after 900 ms: TotK's");
    // and only once per pause: later paused presents do not latch the pad at all
    int pc = f_pad_calls;
    pres_n(3);
    CHECK(f_pad_calls == pc, "closed + paused: no more pad latches (%d)", f_pad_calls - pc);
    // not when the last update was not free play
    reset(true);
    TcIn in = world();
    in.wflags = 1;
    upd(in, 0, 0);
    snprintf(f_scr, sizeof f_scr, "PauseMenuBG_00");
    f_since = 110;
    pres(CP_BTN_PLUS);
    CHECK(TC.page.state == CP_CLOSED, "late + after an event update: TotK's");
}

static void test_mp(void) {
    reset(true);
    TcIn in = world();
    TC.snap = in;
    tc_vals(&TC.v, &TC.snap);
    CHECK(TC.v.mp[0] == 100 && TC.v.mp_max[0] == 100, "magic off: MP 100 / 100");
    in.mp = 37, in.mp_max = 100;
    tc_vals(&TC.v, &in);
    CHECK(TC.v.mp[0] == 37 && TC.v.st[0].mp == 37, "magic on: its MP (%d)", TC.v.mp[0]);
}

static void test_no_world(void) {
    reset(true);
    open_menu();
    camp_update(NULL);
    CHECK(TC.page.state == CP_CLOSED && f_block == 0 && logged("abort no world"), "no world: abort");
}

static void test_pages_switch(void) {
    g_cfg_pages = "1";
    reset(true);
    open_menu();
    pres(CP_BTN_A);
    until_open(4);
    CHECK(TC.page.page == 4, "TOTK_SORA_CAMP_PAGES=1: Equipment opens (page %d)", TC.page.page);
    g_cfg_pages = NULL;
}

#ifndef SORA_TOTK_NO_KB
// (s320 menub) TOTK_SORA_KB=1 with a FIXTURE of MADE-UP Keyblades (not KH2's: names / numbers invented here), in the
// bake's JSON shape (tools/sora/kh2bake/kb_bake.py): Equipment lists the owned ones, a pick swaps with the hidden Valor
// slot, Status Str / Mag follow, the Debug row "Unlock Keyblades" shows and lists every row, off puts the real one back.
static char g_kb_fx[MAX_PATH];
static void kb_fixture(void) {
    char d[MAX_PATH];
    GetTempPathA(sizeof d, d);
    snprintf(g_kb_fx, sizeof g_kb_fx, "%stotk_camp_kb_fixture.json", d);
    FILE *f = fopen(g_kb_fx, "wb");
    fputs("{\"_meta\": {\"rows\": 4, \"v\": 1},\n \"keyblades\": [\n"
          "  {\"alt\": 1, \"id\": 257, \"name\": \"Test Key A\", \"str\": 2, \"mag\": 1, \"ability\": 0, \"kh2\": true, \"model\": \"m\", \"reach\": [[1, 0, 40], [1, 60, 40], [2, 10, 60]]},\n"
          "  {\"alt\": 2, \"id\": 258, \"name\": \"Test Key B\", \"str\": 5, \"mag\": 0, \"ability\": 7, \"kh2\": true, \"model\": \"m\", \"reach\": [[1, 0, 40], [1, 90, 50], [2, 10, 60]]},\n"
          "  {\"alt\": 3, \"id\": 259, \"name\": \"Test \\\"Key\\\" C\", \"str\": 1, \"mag\": 4, \"ability\": 0, \"kh2\": true, \"model\": \"m\", \"reach\": [[1, 0, 40]]},\n"
          "  {\"alt\": 4, \"id\": 32257, \"name\": \"Test Key D\", \"str\": 7, \"mag\": 2, \"ability\": 0, \"kh2\": false, \"model\": \"ours\", \"reach\": [[1, 0, 40], [1, 60, 40], [2, 10, 60]]}\n"
          " ]}\n", f);
    fclose(f);
}
static void kb_on(void) {
    memset(&KBT, 0, sizeof KBT);
    KBT.sent_alt = -1;
    SetEnvironmentVariableA(KBT_ENV, NULL);
    g_cfg_kb = "1", g_cfg_kb_file = g_kb_fx;
    kbt_init();
}
static void kb_off(void) {
    g_cfg_kb = NULL, g_cfg_kb_file = "Z:/no/such/kh2_keyblades.json";
    memset(&KBT, 0, sizeof KBT);
    kbt_clear();
    SetEnvironmentVariableA(KBT_ENV, NULL);
}
static void test_kb_file(void) {
    kb_fixture();
    kb_off();
    kbt_init();
    CHECK(!kbt_on() && g_kb_n == 0 && KBT.state == -1 && logged("no Keyblade rows"), "no file: off, no rows");
    CHECK(kbt_key_str() == SL_KEY_STR && kbt_key_mag() == MG_KEY_MAG, "off: the constants");
    g_cfg_kb_file = g_kb_fx;
    kbt_init();
    CHECK(!kbt_on() && g_kb_n == 4 && kbt_key_str() == SL_KEY_STR, "the file without TOTK_SORA_KB: rows read, still off");
    kb_on();
    CHECK(kbt_on() && g_kb_n == 4 && KB_KINGDOM_KEY == 257 && KB_STAR_SEEKER == 258, "on: 4 rows, rows 0 / 1 = the start pair");
    CHECK(!strcmp(KB_TAB[2].name, "Test \"Key\" C") && KB_TAB[3].id == 32257 && KB_TAB[1].ability == 7 && KBT.nsph[0] == 3,
          "row fields (%s)", KB_TAB[2].name);
    CHECK(KBT.kb[KB_MAIN] == 257 && KBT.kb[KB_VALOR] == 258 && kbt_own_mask() == 3 && kbt_key_str() == 2 && kbt_key_mag() == 1,
          "start: row 0 in the hand, rows 0 + 1 owned");
    float dr, dd;
    CHECK(!kbt_reach(1, 0, &dd, &dr), "row 0 in the hand: today's sweep");
    // bad files: refused whole
    static const char *const BAD[] = {
        "{\"_meta\": {\"v\": 2}, \"keyblades\": []}",
        "{\"_meta\": {\"v\": 1}, \"keyblades\": [{\"alt\": 1, \"id\": 1, \"name\": \"a\", \"str\": 1, \"mag\": 1, \"ability\": 0, \"reach\": [[1, 0, 4]]}]}",
        "{\"_meta\": {\"v\": 1}, \"keyblades\": [{\"alt\": 1, \"id\": 1, \"name\": \"a\", \"str\": 1, \"mag\": 1, \"ability\": 0, \"reach\": [[1, 0, 4]]},"
        " {\"alt\": 3, \"id\": 2, \"name\": \"b\", \"str\": 1, \"mag\": 1, \"ability\": 0, \"reach\": [[1, 0, 4]]}]}",
        "{\"_meta\": {\"v\": 1}, \"keyblades\": [{\"alt\": 1, \"id\": 1, \"name\": \"a\", \"str\": 1, \"mag\": 1, \"ability\": 0, \"reach\": [[1, 0, 4]]},"
        " {\"alt\": 2, \"id\": 1, \"name\": \"b\", \"str\": 1, \"mag\": 1, \"ability\": 0, \"reach\": [[1, 0, 4]]}]}",
        "{\"_meta\": {\"v\": 1}, \"keyblades\": [{\"alt\": 1, \"id\": 1, \"name\": \"a\", \"str\": 1, \"mag\": 1, \"ability\": 0, \"reach\": [[1, 0, 4]]},"
        " {\"alt\": 2, \"id\": 2, \"name\": \"b\", \"str\": 999, \"mag\": 1, \"ability\": 0, \"reach\": [[1, 0, 4]]}]}",
        "{\"_meta\": {\"v\": 1}, \"keyblades\": [{\"alt\": 1, \"id\": 1, \"name\": \"a\", \"str\": 1, \"mag\": 1, \"ability\": 0, \"reach\": [[1, 0, 4]]},"
        " {\"alt\": 2, \"id\": 2, \"name\": \"b\", \"str\": 1, \"mag\": 1, \"ability\": 0, \"reach\": [[1, 0]]}]}",
    };
    for (int i = 0; i < (int)(sizeof BAD / sizeof BAD[0]); i++) {
        char why[200] = "";
        CHECK(!kbt_parse(BAD[i], why, sizeof why) && g_kb_n == 0 && why[0], "bad file %d refused (%s)", i, why);
    }
    kb_off();
}
// (s324 bustertears, LoK s324 buster) the bake's last row = the Buster Sword (0x7e05): key off = left out (the rows of before),
// key on = a 5th row the Equipment picker lists (Debug unlock) and equips (Str 6), LoK's kb_index gate open
static void test_kb_buster(void) {
    char d[MAX_PATH], fx[MAX_PATH];
    GetTempPathA(sizeof d, d);
    snprintf(fx, sizeof fx, "%stotk_camp_kb_buster.json", d);
    FILE *f = fopen(fx, "wb");
    fputs("{\"_meta\": {\"rows\": 5, \"v\": 1},\n \"keyblades\": [\n"
          "  {\"alt\": 1, \"id\": 257, \"name\": \"Test Key A\", \"str\": 2, \"mag\": 1, \"ability\": 0, \"kh2\": true, \"model\": \"m\", \"reach\": [[1, 0, 40]], \"tip\": 78},\n"
          "  {\"alt\": 2, \"id\": 258, \"name\": \"Test Key B\", \"str\": 5, \"mag\": 0, \"ability\": 0, \"kh2\": true, \"model\": \"m\", \"reach\": [[1, 0, 40]]},\n"
          "  {\"alt\": 3, \"id\": 259, \"name\": \"Test Key C\", \"str\": 1, \"mag\": 4, \"ability\": 0, \"kh2\": true, \"model\": \"m\", \"reach\": [[1, 0, 40]]},\n"
          "  {\"alt\": 4, \"id\": 32257, \"name\": \"Test Key D\", \"str\": 7, \"mag\": 2, \"ability\": 0, \"kh2\": false, \"model\": \"ours\", \"reach\": [[1, 0, 40]]},\n"
          "  {\"alt\": 5, \"id\": 32261, \"name\": \"Test Cut\", \"str\": 6, \"mag\": 0, \"ability\": 0, \"kh2\": false, \"model\": \"kh2cut\", \"reach\": [[1, 0, 101]], \"tip\": 196}\n"
          " ]}\n", f);
    fclose(f);
    // key off (TOTK_SORA_KBBUSTER=0; default ON since s328): 4 rows, the cut row never there
    g_cfg_buster = "0";   // (s328: the default is ON now; key off = 0)
    memset(&KBT, 0, sizeof KBT), KBT.sent_alt = -1;
    SetEnvironmentVariableA(KBT_ENV, NULL);
    g_cfg_kb = "1", g_cfg_kb_file = fx;
    logs_clear();
    kbt_init();
    CHECK(kbt_on() && g_kb_n == 4 && kb_index(0x7e05) < 0 && kbt_tip_cm(0x7e05) == 0 && logged("kbbuster 0: the bake's Buster Sword row is left out"),
          "kbbuster off: 4 rows (%d), no 0x7e05", g_kb_n);
    CHECK(kbt_set_all(1, "test") == 1 && kbt_own_mask() == 0xF && kbt_set_v(KB_MAIN, 0x7e05, "test") < 0, "kbbuster off: Debug unlock = 4 rows, 0x7e05 refused");
    kbt_set_all(0, "test");
    // key on: 5 rows, listed + equipped through the menu
    g_cfg_buster = "1";
    memset(&KBT, 0, sizeof KBT), KBT.sent_alt = -1;
    SetEnvironmentVariableA(KBT_ENV, NULL);
    logs_clear();
    kbt_init();
    CHECK(kbt_on() && g_kb_n == 5 && kb_index(0x7e05) == 4 && kbt_tip_cm(0x7e05) == 196 && logged("kbbuster 1 (TOTK_SORA_KBBUSTER): the Buster Sword is a Keyblade (row 4"),
          "kbbuster on: 5 rows (%d), row 4 = 0x7e05", g_kb_n);
    CHECK(kbt_set_v(KB_MAIN, 0x7e05, "test") < 0, "kbbuster on: not owned yet: refused");
    reset(true);
    open_menu();
    pres(CP_BTN_UP);
    pres(CP_BTN_A);
    until_open(5);
    pres(CP_BTN_A);   // Debug: Unlock Keyblades on
    pres(0);
    CHECK(KBT.all == 1 && TC.v.kb_own == 0x1F, "kbbuster on: Debug unlock = 5 rows (own %#x)", TC.v.kb_own);
    pres(CP_BTN_B);
    until_open(0);
    for (int i = 0; i < 5 && TC.page.row != CP_ROW_EQUIP; i++) pres(CP_BTN_DOWN);
    pres(CP_BTN_A);
    until_open(4);
    pres(CP_BTN_A), pres_n(20);
    pres(CP_BTN_A), pres_n(20);
    for (int i = 0; i < 6; i++) pres(CP_BTN_DOWN);
    CHECK(TC.page.eq_pick == 4, "kbbuster on: the picker lists the 5th row (pick %d)", TC.page.eq_pick);
    pres(CP_BTN_A), pres_n(20);
    CHECK(KBT.kb[KB_MAIN] == 0x7e05 && kbt_key_str() == 6 && kbt_key_mag() == 0 && kb_alt(0x7e05) == 5 && logged("equipped Test Cut"),
          "kbbuster on: equipped from the menu (Str %d, alt %d)", kbt_key_str(), kb_alt(0x7e05));
    for (int i = 0; i < 300 && TC.page.state != CP_CLOSED; i++) camp_update(NULL);
    // a save holding it, read with the key off: back to the default (LoK kb_load + the gate)
    char js[200];
    snprintf(js, sizeof js, "{\"v\":1,\"keyblade\":%u,\"kb_owned\":%u}", kb_pack(KBT.kb), 1u << 4);
    g_cfg_buster = "0";
    memset(&KBT, 0, sizeof KBT), KBT.sent_alt = -1;
    SetEnvironmentVariableA(KBT_ENV, NULL);
    kbt_init();
    kbt_sc_in(js, 1, "test load");
    CHECK(KBT.kb[KB_MAIN] == 257 && KBT.own == 0 && g_kb_n == 4, "kbbuster off: a saved Buster goes back (main 0x%x own %#x)", KBT.kb[KB_MAIN], KBT.own);
    g_cfg_buster = NULL;
    kb_off();
}
static void test_kb_equip(void) {
    kb_on();
    CHECK(tc_db_nshown_() == 3 && tc_db_be_(0) == 1 && tc_db_be_(1) == 5 && tc_db_be_(2) == CP_DB_R_COST, "Debug: Unlock Keyblades + God Mode (+ Mod Cost) shown");
    reset(true);
    open_menu();
    CHECK(TC.v.kb[KB_MAIN] == 257 && TC.v.kb_own == 3 && TC.v.st[0].str == 4 + 2 && TC.v.st[0].mag == 6 + 1, "values: row 0, Str %d Mag %d",
          TC.v.st[0].str, TC.v.st[0].mag);
    pres(CP_BTN_A);   // Equipment: open now
    until_open(4);
    CHECK(TC.page.page == 4 && !logged("Equipment: not in Tears"), "TOTK_SORA_KB=1: Equipment opens (page %d)", TC.page.page);
    int nv[KB_SLOTS];
    CHECK(cp_eq_vis(&TC.v, nv) == 1 && nv[0] == KB_MAIN, "one Keyblade row (no Valor row)");
    pres(CP_BTN_A), pres_n(20);   // the slot list
    pres(CP_BTN_A), pres_n(20);   // the main slot's picker
    CHECK(TC.page.sub == 2 && TC.page.eq_pick == 0, "picker on row 0 (sub %d pick %d)", TC.page.sub, TC.page.eq_pick);
    pres(CP_BTN_DOWN);
    pres(CP_BTN_DOWN);   // (2 owned: clamped)
    CHECK(TC.page.eq_pick == 1, "owned rows only (pick %d)", TC.page.eq_pick);
    pres(CP_BTN_A);
    pres_n(20);
    CHECK(KBT.kb[KB_MAIN] == 258 && KBT.kb[KB_VALOR] == 257 && logged("equipped Test Key B by a swap"), "pick row 1: swapped with Valor's");
    CHECK(TC.v.st[0].str == 4 + 5 && TC.v.st[0].mag == 6 + 0 && kbt_key_str() == 5 && kbt_key_mag() == 0, "Str / Mag follow (Str %d Mag %d)",
          TC.v.st[0].str, TC.v.st[0].mag);
    CHECK(kb_alt(KBT.kb[KB_MAIN]) == 2, "draws alt 2");
    float dd, dr;
    CHECK(kbt_reach(1, 0, &dd, &dr) && dd == 40 && dr == 10, "group 1 reach +40 cm, radius +10 (%.0f %.0f)", dd, dr);
    CHECK(!kbt_reach(2, 0, &dd, &dr), "group 2 the same shape: today's");
    CHECK(!kbt_reach(1, 30, &dd, &dr), "a body-shape window: today's");
    char env[160] = "";
    GetEnvironmentVariableA(KBT_ENV, env, sizeof env);
    CHECK(strstr(env, "kb=16843010") != NULL, "hot-reload env (%s)", env);   // 258 | 257 << 16
    // Debug: Unlock Keyblades on -> every row owned; pick row 3 (ours); off -> back to the real one
    pres(CP_BTN_B), pres_n(20);   // (the pick put the page back on the slot list)
    pres(CP_BTN_B);
    until_open(0);
    pres(CP_BTN_UP);
    pres(CP_BTN_A);
    until_open(5);
    CHECK(tree_has("Unlock Keyblades") && tree_has("God Mode"), "Debug shows Unlock Keyblades + God Mode");
    CHECK(TC.page.db_row == 0, "cursor on Unlock Keyblades");
    pres(CP_BTN_A);
    pres(0);
    CHECK(KBT.all == 1 && TC.page.db_v[1] == 1 && TC.v.kb_own == 0xF, "Unlock on: all 4 usable (own %#x)", TC.v.kb_own);
    pres(CP_BTN_B);
    until_open(0);
    for (int i = 0; i < 5 && TC.page.row != CP_ROW_EQUIP; i++) pres(CP_BTN_DOWN);
    pres(CP_BTN_A);
    until_open(4);
    pres(CP_BTN_A), pres_n(20);
    pres(CP_BTN_A), pres_n(20);
    for (int i = 0; i < 3; i++) pres(CP_BTN_DOWN);
    CHECK(TC.page.eq_pick == 3, "all rows listed (pick %d)", TC.page.eq_pick);
    pres(CP_BTN_A), pres_n(20);
    CHECK(KBT.kb[KB_MAIN] == 32257 && kbt_key_str() == 7 && TC.v.st[0].str == 4 + 7, "row 3 in the hand (Str %d)", TC.v.st[0].str);
    CHECK(!kbt_reach(1, 0, &dd, &dr), "ours: the Kingdom Key's spheres = today's sweep");
    CHECK(kbt_set_all(0, "test") == 0 && KBT.kb[KB_MAIN] == 258 && logged("back to what is really owned"), "Unlock off: the real one back (%d)",
          KBT.kb[KB_MAIN]);
    CHECK(kbt_set_v(KB_MAIN, 259, "test") < 0 && KBT.refused, "not owned: refused");
    CHECK(kbt_unlock(2, "test milestone") == 1 && kbt_set_v(KB_MAIN, 259, "test") == 1 && kbt_key_mag() == 4, "the milestone hook unlocks a row");
    // the sidecar fields (levels writes / reads them: sora_levels_test + the game run)
    char b[200];
    FILE *f = tmpfile();
    kbt_sc_out(f);
    rewind(f);
    size_t n = fread(b, 1, sizeof b - 1, f);
    b[n] = 0;
    fclose(f);
    CHECK(!strcmp(b, ",\"keyblade\":16843011,\"kb_owned\":4"), "sidecar members (%s)", b);   // 259 | 257 << 16 (Valor holds A since the swap)
    char js[300];
    snprintf(js, sizeof js, "{\"v\":1,\"exp\":0,\"slot\":\"slot_05\"%s}", b);
    kb_default(KBT.kb), KBT.own = 0;
    kbt_sc_in(js, 1, "test load");
    CHECK(KBT.kb[KB_MAIN] == 259 && KBT.kb[KB_VALOR] == 257 && KBT.own == 4 && kbt_own_mask() == 7, "sidecar read back");
    kbt_sc_in("", 0, "test new slot");
    CHECK(KBT.kb[KB_MAIN] == 257 && KBT.own == 0 && kbt_own_mask() == 3, "no sidecar: the start pair");
    kbt_sc_in("{\"v\":1,\"keyblade\":65535,\"kb_owned\":4294967295}", 1, "test bad");
    CHECK(KBT.kb[KB_MAIN] == 257 && KBT.own == 0xF, "bad id: the default; mask cut to the rows");
    // hot reload: the env state back
    kbt_set_v(KB_MAIN, 32257, "test");
    memset(&KBT, 0, sizeof KBT);
    kbt_init();
    CHECK(KBT.kept && KBT.kb[KB_MAIN] == 32257 && KBT.own == 0xF, "hot reload keeps the state");
    float seg[6] = {1, 2, 3, 1, 2, 5}, st[6];
    kbt_stretch(seg, 0.5f, st);
    CHECK(st[0] == 1 && st[3] == 1 && st[5] == 5.5f, "reach: the blade lengthened from the grip (%.2f)", st[5]);
    kbt_tick();   // (no exe draw call in the host test: nothing)
    kbt_unload();
    CHECK(logged("keyblades: sets"), "unload summary");
    for (int i = 0; i < 300 && TC.page.state != CP_CLOSED; i++) camp_update(NULL);
    kb_off();
}
#endif

#ifndef SORA_TOTK_NO_ABIL
// (s320 menuc) the abilities (sora_totk_abil.h, included by the camp header; no levels / combo here: ABT_NO_LEVELS / ABT_HOST_TEST).
// A FIXTURE of MADE-UP rows in the bake's JSON shape (tools/sora/kh2bake/abil_bake.py), no KH2 data: 51 rows, ids 1000 + row,
// row 0 taught by the sword column at LV 1, story rows 25 / 47 / 50 at LV 1 and 26 at LV 3.
static char g_ab_fx[MAX_PATH];
static void ab_fixture(void) {
    char d[MAX_PATH];
    GetTempPathA(sizeof d, d);
    snprintf(g_ab_fx, sizeof g_ab_fx, "%stotk_camp_ab_fixture.json", d);
    FILE *f = fopen(g_ab_fx, "wb");
    fputs("{\"_meta\": {\"rows\": 51, \"v\": 1},\n \"abilities\": [\n", f);
    for (int r = 0; r < 51; r++) {
        int key = r < 25 ? 100 + 2 * r : 500 + 2 * (r - 25), kind = r == 50 ? 3 : r >= 23 && r <= 46 ? 2 : 0;
        int ap = r == 50 ? 2 : r == 48 ? 0 : 1;
        fprintf(f, "  {\"row\": %d, \"key\": %d, \"id\": %d, \"name\": \"Test Ability %d\", \"ap\": %d, \"kind\": %d, \"rec\": %d, \"ptya\": 0, "
                   "\"lvup\": [%d, 0, 0], \"story\": 0}%s\n", r, key, 1000 + r, r, ap, kind, r, r == 0 ? 1 : 0, r < 50 ? "," : "");
    }
    fputs(" ],\n \"learn_story\": [[25, 1], [47, 1], [50, 1], [26, 3]],\n \"kb_abilities\": [\n", f);
    for (int i = 0; i < 8; i++) fprintf(f, "  {\"key\": %d, \"id\": %d, \"name\": \"Test Kb Ability %d\"}%s\n", 610 + i, 2000 + i, i, i < 7 ? "," : "");
    fputs(" ]}\n", f);
    fclose(f);
}
static void ab_off(void) {
    g_cfg_ab = NULL, g_cfg_ab_file = "Z:/no/such/kh2_abilities.json";
    memset(&ABT, 0, sizeof ABT);
    ABT.aplv = 1, ABT.key = -1;
    abt_clear();
    SetEnvironmentVariableA(ABT_ENV, NULL);
}
static void ab_on_(void) {
    ab_off();
    g_cfg_ab = "1", g_cfg_ab_file = g_ab_fx;
    abt_init();
}
static void ab_sc_text(char *b, size_t cap) {
    FILE *f = tmpfile();
    abt_sc_out(f);
    rewind(f);
    size_t n = fread(b, 1, cap - 1, f);
    b[n] = 0;
    fclose(f);
}
static void test_abil(void) {
    ab_fixture();
    ab_off();
    abt_init();
    CHECK(!abt_on() && g_ab_n == 0 && logged("abilities off"), "TOTK_SORA_ABIL unset: off, nothing read");
    g_cfg_ab = "1";
    abt_init();
    CHECK(!abt_on() && g_ab_n == 0 && logged("no ability rows"), "no file: off");
    ab_on_();
    CHECK(abt_on() && g_ab_n == 51 && AB_STORY_N == 4 && g_cp_eq_ab_id[1] == 2001 && AB_GUARD == 1025 && AB_DODGE_ROLL == 1050 &&
          !g_chestfirst, "on: 51 rows, 4 story rows, the Keyblade ability ids, the named rows by row");
    g_abt_test_lv = 1, g_abt_test_ap = 0;
    abt_tick();
    CHECK(ABT.n == 4 && ABT.order[0] == 1000 && ABT.order[1] == 1025 && ABT.order[3] == 1050, "LV 1: learn order (%d)", ABT.n);
    CHECK(abt_ap_max() == 2 && ABT.m_on == ((abm_t)1 << 0 | (abm_t)1 << 25) &&
          ABT.m_seen == ((abm_t)1 << 0 | (abm_t)1 << 25 | (abm_t)1 << 47 | (abm_t)1 << 50),
          "AP 2: rows 0 + 25 equipped, 47 / 50 seen but too dear (on %#llx)", (unsigned long long)ABT.m_on);
    g_abt_test_lv = 3;
    abt_tick();
    CHECK(abt_ap_max() == 4 && ABT.n == 5 && ab_on(ABT.m_on, 1026) && !ab_on(ABT.m_on, 1047) && ab_used(ABT.m_on) == 3,
          "LV 3: AP 4, row 26 learned + auto-equipped, the seen ones stay off");
    // the menu: Abilities opens, Status AP, the list, Triangle (Switch X) toggles at once
    CHECK(tc_db_nshown_() == 3 && tc_db_be_(0) == 4 && tc_db_be_(1) == 5 && tc_db_be_(2) == CP_DB_R_COST, "Debug: All Abilities + God Mode (+ Mod Cost) shown");
    reset(true);
    open_menu();
    CHECK(TC.v.ab_n == 5 && TC.v.ab_ap_max == 4 && TC.v.st[0].ap_used == 3 && TC.v.st[0].ap_max == 4, "values: 5 learned, AP 3/4");
    for (int i = 0; i < 8 && TC.page.row != CP_ROW_ABIL; i++) pres(CP_BTN_DOWN);
    pres(CP_BTN_A);
    until_open(2);
    CHECK(TC.page.page == 2 && !logged("Abilities: not in Tears"), "TOTK_SORA_ABIL=1: Abilities opens (page %d)", TC.page.page);
    pres(CP_BTN_A), pres_n(20);   // Sora's list
    CHECK(TC.page.sub == 1 && cp_ab_sel_(&TC.v, 0) == 1025 && cp_ab_sel_(&TC.v, 2) == 1050 && cp_ab_sel_(&TC.v, 3) == 1000,
          "list in KH2's order: Action, Growth, Support (%d %d %d)", cp_ab_sel_(&TC.v, 0), cp_ab_sel_(&TC.v, 2), cp_ab_sel_(&TC.v, 3));
    pres(CP_BTN_X), pres_n(5);
    CHECK(!ab_on(ABT.m_on, 1025) && logged("Test Ability 25 OFF (camp)") && TC.v.st[0].ap_used == 2, "Triangle: row 25 off at once, AP 2/4");
    pres(CP_BTN_DOWN), pres(CP_BTN_DOWN), pres_n(5);   // row 50 (AP 2): 2 + 2 = 4 fits
    pres(CP_BTN_X), pres_n(5);
    CHECK(ab_on(ABT.m_on, 1050) && ab_used(ABT.m_on) == 4, "row 50 on (AP 4/4)");
    pres(CP_BTN_UP), pres(CP_BTN_UP), pres_n(5);
    pres(CP_BTN_X), pres_n(5);
    CHECK(!ab_on(ABT.m_on, 1025) && ABT.toggles == 2, "AP short: row 25 stays off (toggles %u)", ABT.toggles);
    CHECK(abt_menu_set((abm_t)1 << 30, 1030) < 0 && ABT.refused == 1, "a mask with an unlearned row: refused");
    // the sidecar members (levels writes / reads them: hosttest/test_abil.sh + the game run)
    char b[200], exp[200];
    unsigned long long want_on = (unsigned long long)ABT.m_on, want_seen = (unsigned long long)ABT.m_seen;
    snprintf(exp, sizeof exp, ",\"ab_on\":%llu,\"ab_seen\":%llu", want_on, want_seen);
    ab_sc_text(b, sizeof b);
    CHECK(!strcmp(b, exp), "sidecar members (%s)", b);
    // Debug: All Abilities on = every row on, AP 999; the sidecar keeps the real masks; off = back
    abt_set_all(1, "test");
    CHECK(abt_all() && ABT.n == 51 && abt_ap_max() == 999 && ABT.m_on == (((abm_t)1 << 51) - 1) && ABT.a_on == (abm_t)want_on,
          "All Abilities on: 51 rows equipped");
    ab_sc_text(b, sizeof b);
    CHECK(!strcmp(b, exp), "under All Abilities the sidecar keeps the real masks (%s)", b);
    abt_set_all(0, "test");
    CHECK(!abt_all() && ABT.m_on == (abm_t)want_on && ABT.n == 5, "All Abilities off: the real ones back");
    char js[300];
    snprintf(js, sizeof js, "{\"v\":1,\"exp\":0,\"slot\":\"slot_05\"%s}", exp);
    ABT.m_on = ABT.m_seen = 0;
    abt_sc_in(js, 1, "test load");
    abt_tick();
    CHECK(ABT.m_on == (abm_t)want_on && ABT.m_seen == (abm_t)want_seen, "sidecar read back");
    abt_sc_in("", 0, "test new slot");
    abt_tick();
    CHECK(ab_on(ABT.m_on, 1025) && ab_on(ABT.m_on, 1026) && ab_on(ABT.m_on, 1000) && !ab_on(ABT.m_on, 1050), "no sidecar: a new game's set");
    // hot reload: the env state back
    abm_t keep = ABT.m_on;
    memset(&ABT, 0, sizeof ABT);
    ABT.aplv = 1, ABT.key = -1;
    abt_init();
    CHECK(ABT.kept && ABT.m_on == keep, "hot reload keeps the state");
    abt_unload();
    CHECK(logged("abilities: syncs"), "unload summary");
    for (int i = 0; i < 300 && TC.page.state != CP_CLOSED; i++) camp_update(NULL);
    ab_off();
}
#endif

int main(int argc, char **argv) {
    if (argc > 1) g_seq_path = argv[1];
    if (getenv("CAMP_TEST_VERBOSE")) g_verbose = 1;
    FILE *f = fopen(g_seq_path, "rb");
    if (!f) { printf("SKIP: no %s\n", g_seq_path); return 1; }
    fclose(f);
    test_hide_mask();
    test_row_hooks();
    test_quad();
    test_off();
    test_gate();
    test_no_exe_parts();
    test_no_pause_abort();
    test_status_and_close();
    test_repulse();
    test_handover();
    test_debug_god();
#if SORA_COOPDBG
    test_coop_rows();   // (s325 tcoop06: the co-op driver's build only)
#endif
    test_late_edge();
    test_no_world();
    test_mp();
    test_pages_switch();
#ifndef SORA_TOTK_NO_KB
    test_kb_file();
    test_kb_equip();
    test_kb_buster();
#endif
#ifndef SORA_TOTK_NO_ABIL
    test_abil();
#endif
    camp_unload();
    CHECK(!camp_busy() && f_block == 0 && logged("camp: opens"), "unload: closed, summary line");
    printf("camp_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
