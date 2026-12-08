// Host test of tools/sora/driver/sora_totk_gear.h (s321 gear, LOKPLAN W3 / B6): Link's TotK gear on KH2's Equipment page, ported
// from Legend of Kairi (sora_wpn.h / sora_armor.h / sora_shield.h): the gear table file, the pouch reads behind a fake access
// table, TotK's shown Attack / Guard (fuse + modifier), LoK's wpn_len / wpn_dmg / wpn_reach / shield_def_bonus, the snapshot
// refresh (a NEW weapon switches back to it), the hits hooks, the "wpnuse" sidecar, and the KH2 page itself through
// sora_totk_camp.h (Armor rows, Shield row, Status Def, the "TotK Weapons" tab, the refused picks). The table rows below are a
// FIXTURE of MADE-UP gear (not TotK's names or numbers). The camp glue's fakes are camp_test.c's. Reads
// D:/SoraBotW/data/hud/camp_seq.bin (or argv[1]) read only. Build + run: sh tools/sora/driver/gear_test.sh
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
static const char *g_cfg_ab = NULL, *g_cfg_ab_file = "Z:/no/such/kh2_abilities.json";   // (s320 menuc)
static const char *sora_totk_cfg(const char *n) {
    if (!strcmp(n, "TOTK_SORA_CAMP")) return g_cfg_camp;
    if (!strcmp(n, "TOTK_SORA_CAMPSEQ")) return g_seq_path;
    if (!strcmp(n, "TOTK_SORA_CAMP_PAGES")) return g_cfg_pages;
    if (!strcmp(n, "TOTK_SORA_KB")) return g_cfg_kb;
    if (!strcmp(n, "TOTK_SORA_KB_FILE")) return g_cfg_kb_file;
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
#define SORA_GEAR_HOST 1
#define GR_LOG LOG
#include "sora_totk_gear.h"
#include "sora_attach.h"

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

// ---- the fixture table (MADE-UP rows in gear.py's "TKGR 1" shape)
static const char FX[] =
    "# TKGR 1 (gear_test fixture: made-up rows)\r\n"
    "W\tTest_Sword_A\t0\t10\t20\t100\t-300\t900\t0\tTest Sword A\r\n"
    "W\tTest_Claymore\t1\t20\t30\t200\t-200\t1300\t0\tTest Claymore\n"
    "W\tTest_Spear\t2\t12\t25\t100\t-500\t900\t0\tTest Spear\n"
    "W\tTest_Torch\t0\t2\t10\t100\t0\t500\t1\tTest Torch\n"
    "W\tWeapon_Sword_019\t0\t4\t8\t100\t0\t300\t0\tTest Arm\n"
    "W\tTest_Nameless\t0\t5\t9\t100\t0\t300\t0\t\n"
    "S\tTest_Shield_A\t25\t12\t100\tTest Shield A\n"
    "S\tTest_Shield_B\t40\t20\t100\tShield of the Test Long Name\n"
    "A\tTest_Helm\t0\t3\tTest Helm\n"
    "A\tTest_Mail\t1\t5\tTest Mail\n"
    "A\tTest_Boots\t2\t2\tTest Boots\n"
    "A\tTest_Cap\t0\t1\tTest Cap\n"   // (s323 armour: a second head piece)
    "A\tTest_Bad\t7\t9\tBad Slot\n"
    "M\tTest_Rock\t6\t2\tTest Rock\n"
    "X\tjunk\n";
static bool fx_load(void) {
    char *b = malloc(sizeof FX);
    memcpy(b, FX, sizeof FX);
    return gt_parse(b) > 0;
}

// ---- the fake pouch (GrIO)
static char p_s[GP_N][GR_WMAX][64];
static int32_t p_i[GP_N][GR_WMAX];
static int p_n[GP_N];
static bool f_geti(int m, int i, int32_t *v) { if (m < 0 || m >= GP_N || i < 0 || i >= p_n[m]) return false; *v = p_i[m][i]; return true; }
static bool f_gets(int m, int i, char out[64]) { if (m < 0 || m >= GP_N || i < 0 || i >= p_n[m]) return false; memcpy(out, p_s[m][i], 64); return true; }
static int f_count(int m) { return m >= 0 && m < GP_N ? p_n[m] : 0; }
static const GrIO FIO = {f_geti, f_gets, f_count};
static void pouch_clear(void) {
    memset(p_s, 0, sizeof p_s), memset(p_i, 0, sizeof p_i);
    for (int m = 0; m < GP_N; m++) p_n[m] = GR_WMAX;
    p_n[GP_WEQ] = p_n[GP_SEQ] = p_n[GP_AHEAD] = p_n[GP_AUPPER] = p_n[GP_ABOTTOM] = 2;
    p_i[GP_WEQ][0] = p_i[GP_SEQ][0] = p_i[GP_AHEAD][0] = p_i[GP_AUPPER][0] = p_i[GP_ABOTTOM][0] = -1;
    p_i[GP_WEQ][1] = p_i[GP_SEQ][1] = p_i[GP_AHEAD][1] = p_i[GP_AUPPER][1] = p_i[GP_ABOTTOM][1] = -1;
}
// weapon / shield pouch entry i
static void put(bool shield, int i, const char *actor, int life, const char *fuse, uint32_t ty, int val) {
    int b = shield ? GP_SNAME : GP_WNAME;
    snprintf(p_s[b][i], 64, "%s", actor), snprintf(p_s[b + 2][i], 64, "%s", fuse ? fuse : "");
    p_i[b + 1][i] = life, p_i[b + 3][i] = (int32_t)ty, p_i[b + 4][i] = val;
}
static void arm(int i, const char *actor) { snprintf(p_s[GP_ANAME][i], 64, "%s", actor); }
// the standard pouch: Sword A (fused Rock, AttackUp 5) equipped, a Claymore (Rock), a Torch; Shield A equipped (Rock, GuardUp 3),
// Shield B; the Helm + Boots worn, the Mail in the pouch
static void pouch_std(void) {
    pouch_clear();
    put(false, 0, "Test_Sword_A", 15, "Test_Rock", GR_ATTACKUP, 5);
    put(false, 1, "Test_Claymore", 30, "Test_Rock", 0xb6eede09u, 0);
    put(false, 2, "Test_Torch", 10, NULL, 0, 0);
    p_i[GP_WEQ][0] = 0;
    put(true, 0, "Test_Shield_A", 12, "Test_Rock", GR_GUARDUP, 3);
    put(true, 1, "Test_Shield_B", 20, NULL, 0, 0);
    p_i[GP_SEQ][0] = 0;
    arm(0, "Test_Mail"), arm(1, "Test_Helm"), arm(2, "Test_Boots");
    p_i[GP_AHEAD][0] = 1, p_i[GP_ABOTTOM][0] = 2;
}
static void gear_reset(int on, int shdef, int wpn) {
    memset(&GS, 0, sizeof GS);
    g_gr_on = on, g_gr_shdef = shdef, g_wpn_on = wpn, g_wpn_use = 1, g_wpn_fake = 0, g_wpace = 65, g_gr_base = true, g_wpn_last[0] = 0;
}
static bool feq(float a, float b) { return fabsf(a - b) < 1e-3f; }

static void test_table(void) {
    char *bad = malloc(16);
    snprintf(bad, 16, "# TKGR 2\nW\tx");
    CHECK(gt_parse(bad) == -1 && GT.nw == 0, "not TKGR 1: refused");
    CHECK(gt_parse(NULL) == -1, "no file: refused");
    CHECK(fx_load(), "fixture read");
    CHECK(GT.nw == 6 && GT.ns == 2 && GT.na == 4 && GT.nm == 1, "rows W %d S %d A %d M %d (bad slot + junk dropped)", GT.nw, GT.ns, GT.na, GT.nm);
    const GrWpn *w = gr_wpn("Test_Sword_A");
    CHECK(w && w->type == 0 && w->attack == 10 && w->life == 20 && w->mul == 100 && feq(w->zmin, -0.3f) && feq(w->zmax, 0.9f) && !w->kb &&
          !strcmp(w->name, "Test Sword A"), "CRLF row read (%s)", w ? w->name : "-");
    CHECK(gr_wpn("Test_Torch")->kb && gr_kb_only(gr_wpn("Test_Torch")) && gr_kb_only(NULL), "kb rows / unknown = Keyblade only");
    CHECK(!gr_wpn("Nope") && !gr_wpn("") && !gr_wpn(NULL) && gr_shd("Test_Shield_B")->guard == 40 && gr_arm("Test_Mail")->slot == 1 &&
          gr_mat("Test_Rock")->fuse == 6 && gr_mat("Test_Rock")->guard == 2, "lookups");
    CHECK(gr_wpn("Test_Nameless") && gr_wpn("Test_Nameless")->name[0] == 0, "an empty name kept empty");
}

static void test_numbers(void) {
    // LoK wpn_len: the longer end + the type's grip allowance, the type's floor; the monster arms their own reach
    CHECK(feq(gr_len(gr_wpn("Test_Sword_A")), 1.0f), "one-hander 0.9 + 0.10 = 1.00 (%.3f)", gr_len(gr_wpn("Test_Sword_A")));
    CHECK(feq(gr_len(gr_wpn("Test_Claymore")), 1.5f), "two-hander 1.3 + 0.20 = 1.50 (%.3f)", gr_len(gr_wpn("Test_Claymore")));
    CHECK(feq(gr_len(gr_wpn("Test_Spear")), 1.8f), "spear 0.65 -> the 1.8 floor (%.3f)", gr_len(gr_wpn("Test_Spear")));
    CHECK(feq(gr_len(gr_wpn("Test_Torch")), 0.78f), "short: the Keyblade floor 0.78 (%.3f)", gr_len(gr_wpn("Test_Torch")));
    CHECK(feq(gr_len(gr_wpn("Weapon_Sword_019")), (1.688f - 0.25f) * 0.7f), "the Bokoblin Arm: LoK's (xmax - grip) x scale (%.3f)",
          gr_len(gr_wpn("Weapon_Sword_019")));
    // LoK wpn_dmg
    CHECK(gr_dmg(21, 100) == 14 && gr_dmg(21, 50) == 7 && gr_dmg(1, 30) == 1 && gr_dmg(0, 100) == 1, "dmg = round(Attack x power x 65 %%) >= 1 (%d %d)",
          gr_dmg(21, 100), gr_dmg(21, 50));
    g_wpace = 100;
    CHECK(gr_dmg(21, 100) == 21, "wpace 100");
    g_wpace = 65;
    float seg[6] = {1, 2, 3, 1, 2, 4};
    gr_reach(seg, 1.5f);
    CHECK(seg[0] == 1 && seg[3] == 1 && feq(seg[5], 4.5f), "reach: grip kept, tip at 1.5 m (%.2f)", seg[5]);
    float z[6] = {1, 1, 1, 1, 1, 1};
    gr_reach(z, 2);
    CHECK(z[5] == 1, "a zero segment left alone");
    CHECK(gr_shield_def(49) == 4 && gr_shield_def(0) == 0 && gr_shield_def(-5) == 0, "shield Def = Guard / 10");
}

static void test_pouch(void) {
    pouch_std();
    GrItem it;
    CHECK(gr_equipped(&FIO, false, &it) && it.w && it.idx == 0 && it.eq, "equipped weapon read");
    CHECK(it.value == 10 + 6 + 5 && it.up == 5 && it.life == 15 && it.life_max == 20 && !strcmp(it.fuse_actor, "Test_Rock"),
          "Attack = base 10 + fused 6 + up 5 = %d (life %d/%d)", it.value, it.life, it.life_max);
    CHECK(gr_item(&FIO, false, 1, 0, &it) && it.value == 20 + 12 && !it.eq && it.up == 0, "Gerudo-like mul 2.0: 20 + 6 x 2 = %d", it.value);
    CHECK(gr_equipped(&FIO, true, &it) && it.s && it.value == 25 + 6 + 2 + 3, "Guard = 25 + fused 6 + material guard 2 + up 3 = %d", it.value);
    GrItem l[GR_WMAX];
    CHECK(gr_pouch(&FIO, false, l, GR_WMAX) == 3 && gr_pouch(&FIO, true, l, GR_WMAX) == 2 && gr_pouch(&FIO, false, NULL, 2) == 2, "pouch lists packed");
    put(false, 3, "Unknown_Weapon", 5, NULL, 0, 0);
    CHECK(gr_item(&FIO, false, 3, 0, &it) == 1 && !it.w && it.value == 0, "unknown actor: read, no row");
    char nm[3][24], ac[3][48];
    int df[3];
    uint8_t unk[3];
    CHECK(gr_armor(&FIO, nm, df, ac, unk) == 2, "two pieces worn");
    CHECK(!strcmp(nm[0], "Test Helm") && df[0] == 3 && !strcmp(nm[1], "None") && df[1] == 0 && !strcmp(nm[2], "Test Boots") && df[2] == 2 && !unk[0],
          "rows: %s %d / %s %d / %s %d", nm[0], df[0], nm[1], df[1], nm[2], df[2]);
    arm(3, "Armor_Unknown_Upper"), p_i[GP_AUPPER][0] = 3;
    CHECK(gr_armor(&FIO, nm, df, ac, unk) == 3 && unk[1] && !strcmp(nm[1], "Armor_Unknown_Upper") && df[1] == 0, "an unknown piece: its actor, Def 0");
    p_i[GP_AUPPER][0] = 39;
    CHECK(gr_armor(&FIO, nm, df, ac, unk) == 2 && !strcmp(nm[1], "None"), "an empty entry = None");
    p_i[GP_WEQ][0] = 41;
    CHECK(!gr_equipped(&FIO, false, &it), "equip index out of range: none");
    p_n[GP_WEQ] = 0;
    CHECK(!gr_equipped(&FIO, false, &it), "no equip array: none");
}

static void test_refresh(void) {
    gear_reset(1, 1, 1);
    pouch_std();
    gr_refresh(&FIO);
    CHECK(GS.ok && GS.has_wpn && GS.has_shd && GS.nw == 3 && GS.ns == 2 && GS.arm_n == 2 && gr_wpn_active(), "snapshot: weapon + shield + 2 pieces");
    CHECK(gr_shield_bonus() == 3 && !strcmp(g_wpn_last, "Test_Sword_A"), "shield bonus %d (Guard 36)", gr_shield_bonus());
    g_wpn_use = 0;
    gr_refresh(&FIO);
    CHECK(!g_wpn_use && !gr_wpn_active(), "the same weapon: the Keyblade stays picked");
    p_i[GP_WEQ][0] = 1;
    gr_refresh(&FIO);
    CHECK(g_wpn_use == 1 && gr_wpn_active() && !strcmp(GS.wpn.actor, "Test_Claymore"), "a NEW weapon equipped: Sora swings it (LoK s128)");
    p_i[GP_WEQ][0] = 2;
    gr_refresh(&FIO);
    CHECK(!GS.has_wpn && !gr_wpn_active(), "the Torch: Keyblade only");
    p_i[GP_WEQ][0] = 0, p_i[GP_WLIFE][0] = 0;
    gr_refresh(&FIO);
    CHECK(!GS.has_wpn, "a broken weapon (life 0): not swung");
    p_i[GP_WLIFE][0] = 15;
    gr_refresh(&FIO);
    g_gr_base = false;
    CHECK(!gr_wpn_active(), "a Drive Form: the Keyblades (LoK: base form only)");
    g_gr_base = true, g_gr_shdef = 0;
    CHECK(gr_shield_bonus() == 0, "TOTK_SORA_SHIELD_DEF off: no bonus");
    g_gr_shdef = 1, p_i[GP_SEQ][0] = -1;
    gr_refresh(&FIO);
    CHECK(!GS.has_shd && gr_shield_bonus() == 0, "no shield: +0");
    g_wpn_fake = 1;   // (the table sorted: row 0 = Test_Claymore)
    p_i[GP_WEQ][0] = -1;
    gr_refresh(&FIO);
    CHECK(GS.has_wpn && !strcmp(GS.wpn.actor, GT.w[0].actor) && GS.wpn.value == GT.w[0].attack, "wpnfake: row 1 pretended (%s)", GS.wpn.actor);
    g_wpn_fake = 0;
}

// (s321 gear2) runtime/sora_attach.h sora_attach_mtx: LoK wpn_model's matrix (model X = bone A0, Y = A2, Z = -A1, turns, back,
// scale, grip point). The bone: identity axes at (1, 2, 3).
static void test_attach_mtx(void) {
    const float g[12] = {1, 0, 0, 1, 0, 1, 0, 2, 0, 0, 1, 3};
    float off[8] = {0, 0, 0, 0, 1, 0, 0, 0}, o[12];
    sora_attach_mtx(g, off, o);
    CHECK(feq(o[0], 1) && feq(o[4], 0) && feq(o[8], 0) && feq(o[1], 0) && feq(o[5], 0) && feq(o[9], 1) && feq(o[2], 0) && feq(o[6], -1) && feq(o[10], 0),
          "axes: X = A0, Y = A2, Z = -A1");
    CHECK(feq(o[3], 1) && feq(o[7], 2) && feq(o[11], 3), "no offset: on the bone (%.2f %.2f %.2f)", o[3], o[7], o[11]);
    off[0] = 0.1f;
    sora_attach_mtx(g, off, o);
    CHECK(feq(o[3], 1) && feq(o[7], 2.1f) && feq(o[11], 3), "back 0.1: origin = bone - Z x 0.1 (%.2f %.2f %.2f)", o[3], o[7], o[11]);
    off[0] = 0, off[1] = 180;
    sora_attach_mtx(g, off, o);
    CHECK(feq(o[0], -1) && feq(o[9], -1) && feq(o[6], -1), "roll 180 (LoK wroll): X and Y flipped, Z kept");
    off[1] = 0, off[4] = 2, off[7] = 0.5f;
    sora_attach_mtx(g, off, o);
    CHECK(feq(o[0], 2) && feq(o[6], -2) && feq(o[7], 3), "scale 2 + grip point z 0.5: axes x2, origin = bone - 2 x Z x 0.5 (y %.2f)", o[7]);
    off[4] = 9;
    sora_attach_mtx(g, off, o);
    CHECK(feq(o[0], 1), "scale out of 0.05..4: 1");
}

static void test_hits_hooks(void) {
    gear_reset(1, 1, 1);
    pouch_std();
    gr_refresh(&FIO);
    float seg[6] = {0, 0, 0, 0, 0, 0.5f};
    char why[300];
    CHECK(gr_hit_reach(seg) && feq(seg[5], 1.0f), "reach hook: the Sword's 1.00 m (%.2f)", seg[5]);
    g_gr_hits = 0;
    CHECK(gr_hit_dmg(100, why, sizeof why) == 14 && strstr(why, "Attack 21 (base 10, fused Test_Rock +6, up +5) x power 100% x wpace 65% = 14"), "dmg hook: %s", why);
    CHECK(g_gr_hits == 1, "(s321 gear2) one landed hit = one wear point queued (LoK wpn_wear(1)): %d", g_gr_hits);
    g_wpn_on = 0;
    float s2[6] = {0, 0, 0, 0, 0, 0.5f};
    CHECK(!gr_hit_reach(s2) && s2[5] == 0.5f && gr_hit_dmg(100, why, sizeof why) == 0, "TOTK_SORA_WPN off: the Keyblade as before");
    g_wpn_on = 1, g_wpn_use = 0;
    CHECK(!gr_hit_reach(s2) && gr_hit_dmg(100, why, sizeof why) == 0, "the Keyblade picked: as before");
    CHECK(g_gr_hits == 1, "Keyblade / off hits wear nothing (%d)", g_gr_hits);
    g_gr_hits = 0;
    g_wpn_use = 1;
    // the sidecar
    char b[64];
    FILE *f = tmpfile();
    gr_sc_out(f);
    rewind(f);
    size_t n = fread(b, 1, sizeof b - 1, f);
    b[n] = 0;
    fclose(f);
    CHECK(!strcmp(b, ",\"wpnuse\":1"), "sidecar out (%s)", b);
    gr_sc_in("{\"v\":1,\"wpnuse\":0}", 1, "test load");
    CHECK(g_wpn_use == 0 && g_wpn_last[0] == 0, "sidecar in: 0");
    gr_sc_in("", 0, "test new slot");
    CHECK(g_wpn_use == 1, "no sidecar: the weapon");
    gr_sc_in("{\"v\":1}", 1, "test old");
    CHECK(g_wpn_use == 1, "no key: the weapon");
}

// (camp_test.c's Keyblade fixture: MADE-UP Keyblades, not KH2's) TOTK_SORA_KB on for the tab tests
static char g_kb_fx[MAX_PATH];
static void kb_fixture(void) {
    char d[MAX_PATH];
    GetTempPathA(sizeof d, d);
    snprintf(g_kb_fx, sizeof g_kb_fx, "%stotk_gear_kb_fixture.json", d);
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

// the KH2 page (camp glue + LoK's pages): the gear on (test_page: TOTK_SORA_KB on, the tab needs Keyblade rows)
static void page_to_equipment(void) {
    open_menu();
    for (int i = 0; i < 5 && TC.page.row != CP_ROW_EQUIP; i++) pres(CP_BTN_UP);
    pres(CP_BTN_A);
    until_open(4);
    pres(CP_BTN_A), pres_n(20);   // the member -> the slot list
}
static void slot_to(int slot) {
    for (int i = 0; i < 8 && TC.page.eq_slot != slot; i++) pres(CP_BTN_UP);
    for (int i = 0; i < 8 && TC.page.eq_slot != slot; i++) pres(CP_BTN_DOWN);
}
static void test_page(void) {
    kb_fixture();
    kb_on();
    reset(true);
    gear_reset(1, 1, 1);
    pouch_std();
    gr_refresh(&FIO);
    gr_camp_hooks();
    page_to_equipment();
    CHECK(TC.page.page == 4 && TC.page.sub == 1 && !logged("Equipment: not in Tears"), "gear on: Equipment opens without TOTK_SORA_KB (page %d sub %d)",
          TC.page.page, TC.page.sub);
    CHECK(TC.v.arm_n == 3 && !strcmp(TC.v.arm_name[0], "Test Helm") && !strcmp(TC.v.arm_name[1], "None") && TC.v.arm_def[2] == 2, "Armor rows");
    CHECK(TC.v.sh_on && TC.v.sh_n == 2 && TC.v.sh_cur == 0 && TC.v.sh_guard[0] == 36 && !strcmp(TC.v.sh_name[1], "Test Long Name"),
          "Shield row: 2 shields, A equipped, Guard 36; a long 'Shield of the' name cut (%s)", TC.v.sh_name[1]);
    CHECK(TC.v.st[0].def == 3 + 3 + 2 + 3, "Status Def = 3 + armour 5 + shield 3 = %d", TC.v.st[0].def);
    CHECK(TC.v.wpn_on && TC.v.wpn_use && TC.v.wpn_atk == 21 && !strcmp(TC.v.wpn_name, "Test Sword A") && TC.v.bw_base && TC.v.bw_n == 2 &&
          TC.v.bw_eq[0] && !TC.v.bw_eq[1] && TC.v.bw_atk[1] == 32, "weapon + the TotK Weapons tab (2: the Torch left out)");
    CHECK(logged("[gear] camp: Equipment rows: armor 3 (Head Test Helm Def 3, Body None Def 0, Legs Test Boots Def 2), shield 1 (Test Shield A, Guard 36, Def +3), TotK Weapons tab 2 weapons; Status Def 11"),
          "the camp rows log line");
    CHECK(tree_has("Test Helm") && tree_has("Test Boots") && tree_has("Test Shield A"), "the rows drawn");
    // the Weapons picker: the tab of what is in the hand, L1 / R1 name it "TotK Weapons"
    pres(CP_BTN_A), pres_n(20);
    CHECK(TC.page.sub == 2 && g_eq_tab == 1 && tree_has("L1 < TotK Weapons > R1"), "picker opens on the TotK Weapons tab (sub %d tab %d)", TC.page.sub, g_eq_tab);
    pres(CP_BTN_DOWN), pres(CP_BTN_A), pres_n(20);   // the Claymore: not equipped -> refused
    CHECK(!strcmp(f_last_se, "error") && logged("Test Claymore is not equipped: equip it in TotK's own menu") && g_wpn_use == 1 && TC.v.wpn_atk == 21,
          "a weapon not equipped: refused (se %s)", f_last_se);
    CHECK(!logged("change NOT kept"), "no NOT-kept line (handled)");
    // the Keyblade picked in the Weapons slot -> wpn_use 0 (LoK wpn_set 2)
    if (TC.page.sub == 1) pres(CP_BTN_A), pres_n(20);
    pres(CP_BTN_L), pres_n(20);
    CHECK(g_eq_tab == 0 && tree_has("L1 < Keyblades > R1"), "L1: the Keyblades tab");
    pres(CP_BTN_A), pres_n(20);
    CHECK(g_wpn_use == 0 && logged("[wpn] camp: Weapons slot -> Keyblade") && !TC.v.wpn_use, "the Keyblade picked: Sora swings the Keyblade");
    if (TC.page.sub == 2) pres(CP_BTN_B), pres_n(20);
    pres(CP_BTN_A), pres_n(20);
    pres(CP_BTN_R), pres_n(20);
    pres(CP_BTN_A), pres_n(20);   // the equipped Sword A from the tab: back to the weapon
    CHECK(g_wpn_use == 1 && logged("Weapons slot -> TotK weapon"), "the equipped weapon picked: Sora swings it again");
    if (TC.page.sub == 2) pres(CP_BTN_B), pres_n(20);
    // the Shield row: the picker, another shield refused, the equipped one kept
    slot_to(CP_EQ_SHD);
    CHECK(TC.page.eq_slot == CP_EQ_SHD, "on the Shield row (%d)", TC.page.eq_slot);
    pres(CP_BTN_A), pres_n(20);
    CHECK(TC.page.sub == 2 && TC.page.eq_pick == CP_EQ_SH + 0, "shield picker on the equipped one (%d)", TC.page.eq_pick);
    pres(CP_BTN_DOWN), pres(CP_BTN_A), pres_n(20);
    CHECK(!strcmp(f_last_se, "error") && logged("Shield Test Long Name refused") && TC.v.sh_cur == 0 && TC.v.st[0].def == 11,
          "another shield: refused, the page back to the real one (Def %d)", TC.v.st[0].def);
    // an armour row: show only (LoK s120)
    slot_to(CP_EQ_ARM + 0);
    pres(CP_BTN_A), pres_n(5);
    CHECK(!strcmp(f_last_se, "error") && TC.page.sub == 1, "an armour row: show only");
    CHECK(tree_has("Armor worn in TotK.") && !tree_has("Armor worn in BotW."), "the help line names TotK (CP_EQ_GAME)");
    for (int i = 0; i < 300 && TC.page.state != CP_CLOSED; i++) camp_update(NULL);
    g_tc_gear_on = NULL, g_tc_gear_vals = NULL, g_tc_gear_out = NULL;
    kb_off();
}
// gear off: exactly today's page
static void test_off_page(void) {
    reset(true);
    gear_reset(0, 0, 0);
    open_menu();
    pres(CP_BTN_A);
    CHECK(TC.page.page == 0 && logged("Equipment: not in Tears"), "hooks unset: Equipment refused as before");
    CHECK(TC.v.arm_n == 0 && !TC.v.sh_on && !TC.v.bw_base && TC.v.st[0].def == 3, "no gear values");
    for (int i = 0; i < 300 && TC.page.state != CP_CLOSED; i++) camp_update(NULL);
    gear_reset(1, 1, 1);
    pouch_std();
    gr_refresh(&FIO);
    gr_camp_hooks();
    g_gr_on = 0;   // (the hooks set, the key off: values untouched)
    tc_vals(&TC.v, &TC.snap);
    CHECK(TC.v.arm_n == 0 && TC.v.st[0].def == 3, "TOTK_SORA_GEAR 0: no rows, Def as before");
    g_tc_gear_on = NULL, g_tc_gear_vals = NULL, g_tc_gear_out = NULL;
    g_eqtabs = g_eqarmor = g_eqshield = 0;
}
// TOTK_SORA_WPN off: the rows + shield, no tab
static void test_no_wpn(void) {
    reset(true);
    gear_reset(1, 0, 0);
    pouch_std();
    gr_refresh(&FIO);
    gr_camp_hooks();
    page_to_equipment();
    CHECK(TC.page.sub == 1 && !TC.v.bw_base && !TC.v.wpn_on && TC.v.arm_n == 3 && TC.v.sh_n == 2, "WPN off: rows + shield, no weapon / tab");
    CHECK(TC.v.st[0].def == 3 + 5, "SHIELD_DEF off: Def 3 + armour 5 = %d", TC.v.st[0].def);
    pres(CP_BTN_A), pres_n(20);
    CHECK(!tree_has("L1 < TotK Weapons > R1"), "no tab title");
    for (int i = 0; i < 300 && TC.page.state != CP_CLOSED; i++) camp_update(NULL);
    g_tc_gear_on = NULL, g_tc_gear_vals = NULL, g_tc_gear_out = NULL;
    g_eqtabs = g_eqarmor = g_eqshield = 0;
}

// (s321 bstance) equipping from the KH2 menu through the exe's sora_totk_pouch_equip (LoK wpn_equip_ask / wpn_equip_tick):
// a fake export that writes the fake pouch's EquipIndex as TotK's own call does (answer f_eq_ans; -1 = not the game thread)
static int f_eq_ans, f_eq_calls, f_eq_type, f_eq_idx;
static int f_equip(int type, int idx) {
    f_eq_calls++, f_eq_type = type, f_eq_idx = idx;
    if (f_eq_ans == 1 && type == 4) {   // (s323 armour: TotK picks the slot from the piece itself)
        const GrArm *r = gr_arm(p_s[GP_ANAME][idx]);
        if (r) p_i[GP_AHEAD + r->slot][0] = idx;
    } else if (f_eq_ans == 1) p_i[type ? GP_SEQ : GP_WEQ][0] = idx;
    return f_eq_ans;
}
static int f_un_ans, f_un_calls, f_un_type, f_un_hand;
static int f_unequip(int type, int hand) {
    f_un_calls++, f_un_type = type, f_un_hand = hand;
    if (f_un_ans == 1) p_i[type >= 4 && type <= 6 ? GP_AHEAD + type - 4 : GP_SEQ][0] = -1;
    return f_un_ans;
}
static void test_menu_equip(void) {
    kb_fixture();
    kb_on();
    reset(true);
    gear_reset(1, 1, 1);
    pouch_std();
    gr_refresh(&FIO);
    gr_camp_hooks();
    g_gr_equip = f_equip, g_gr_io = &FIO, f_eq_ans = 1, f_eq_calls = 0;
    page_to_equipment();
    pres(CP_BTN_A), pres_n(20);
    CHECK(TC.page.sub == 2 && g_eq_tab == 1, "picker on the TotK Weapons tab");
    logs_clear();
    pres(CP_BTN_DOWN), pres(CP_BTN_A), pres_n(20);   // the Claymore (pouch entry 1): equipped through the exe
    CHECK(f_eq_calls == 1 && f_eq_type == 0 && f_eq_idx == 1 && strcmp(f_last_se, "error"), "the Claymore: one equip call, type 0 entry 1 (se %s)", f_last_se);
    CHECK(logged("[wpn] eqtabs: Test Claymore (Test_Claymore, pouch entry 1) picked") && logged("[wpn] eqtabs: equip Test_Claymore -> done (TotK's own calls)"),
          "the eqtabs log lines");
    CHECK(g_wpn_use == 1 && !GQ.on && g_gr_refresh_now, "taken: Sora swings it, a refresh asked");
    gr_refresh(&FIO);
    CHECK(GS.has_wpn && !strcmp(GS.wpn.actor, "Test_Claymore") && GO.widx == -1, "the pouch read: the Claymore equipped (%s)", GS.wpn.actor);
    if (TC.page.sub == 2) pres(CP_BTN_B), pres_n(20);
    // the Shield row: Shield B (entry 1)
    slot_to(CP_EQ_SHD);
    pres(CP_BTN_A), pres_n(20);
    logs_clear();
    pres(CP_BTN_DOWN), pres(CP_BTN_A), pres_n(20);
    CHECK(f_eq_calls == 2 && f_eq_type == 3 && f_eq_idx == 1 && strcmp(f_last_se, "error") && logged("[shield] eqshield: equip Test_Shield_B -> done"),
          "Shield B: equip call type 3 entry 1 (se %s)", f_last_se);
    gr_refresh(&FIO);
    CHECK(GS.has_shd && !strcmp(GS.shd.actor, "Test_Shield_B"), "the pouch read: Shield B equipped (%s)", GS.shd.actor);
    // not the game thread (the paused menu): kept, shown at once, done by the update's try
    p_i[GP_SEQ][0] = 0, gr_refresh(&FIO), tc_vals(&TC.v, &TC.snap);
    f_eq_ans = -1;
    logs_clear();
    CpOut out;
    memset(&out, 0, sizeof out);
    out.sh_set = 1, out.sh_idx = 1;
    gr_camp_out(&out);
    CHECK(GQ.on && GO.sidx == 1 && TC.v.sh_cur == 1 && out.se != CP_SE_ERROR && logged("not now (paused menu)"),
          "not now: pending, the page shows Shield B (cur %d)", TC.v.sh_cur);
    gr_refresh(&FIO);
    CHECK(GO.sidx == 1, "a refresh while pending keeps the mark");
    f_eq_ans = 1;
    CHECK(gr_equip_tick(false) == 1 && !GQ.on && p_i[GP_SEQ][0] == 1, "the update's try: done");
    // TotK says no: refused, page back to the real values
    p_i[GP_WEQ][0] = 0, gr_refresh(&FIO), tc_vals(&TC.v, &TC.snap);
    f_eq_ans = 0;
    memset(&out, 0, sizeof out);
    out.wpn_set = 1, out.bw_pick = 2;
    logs_clear();
    gr_camp_out(&out);
    CHECK(out.se == CP_SE_ERROR && GO.widx == -1 && TC.v.bw_eq[0] && !TC.v.bw_eq[1] && logged("TotK said no"), "TotK said no: refused, the page back");
    // the item gone from the pouch since the pick: -3, no call
    f_eq_ans = 1, f_eq_calls = 0;
    gr_equip_ask(0, 1, "Test_Other", "Other");
    CHECK(gr_equip_tick(false) == -3 && !f_eq_calls && logged("not in the pouch any more"), "entry changed: refused without a call");
    // 30 tries off the game thread, then given up
    f_eq_ans = -1;
    gr_equip_ask(0, 1, "Test_Claymore", "Test Claymore");
    int r = 0, n = 0;
    while (GQ.on && n < 40) r = gr_equip_tick(false), n++;
    CHECK(n == 30 && !GQ.on && r == -1 && GO.widx == -1, "given up after 30 tries (%d)", n);
    // Shield None: refused (no TotK unequip call yet)
    memset(&out, 0, sizeof out);
    out.sh_set = 1, out.sh_idx = -1;
    logs_clear();
    gr_camp_out(&out);
    CHECK(out.se == CP_SE_ERROR && logged("Shield None refused"), "Shield None: refused");
    // (s321 polish) Shield None with the exe's unequip (LoK linkpos_pouch_unequip): one call type 3, the page shows None
    p_i[GP_SEQ][0] = 1, gr_refresh(&FIO), tc_vals(&TC.v, &TC.snap);
    CHECK(TC.v.sh_cur == 1, "Shield B on before None (cur %d)", TC.v.sh_cur);
    g_gr_unequip = f_unequip, f_un_ans = -1, f_un_calls = 0;
    memset(&out, 0, sizeof out);
    out.sh_set = 1, out.sh_idx = -1;
    logs_clear();
    gr_camp_out(&out);
    CHECK(f_un_calls == 1 && f_un_type == 3 && f_un_hand == GR_UNHAND_DEFAULT && out.se != CP_SE_ERROR && GQ.on && GO.sidx == -2 &&
          TC.v.sh_cur == -1 && logged("not now (paused menu)"), "None not now: pending, the page shows None (cur %d, sidx %d)", TC.v.sh_cur, GO.sidx);
    f_un_ans = 1;
    CHECK(gr_equip_tick(false) == 1 && !GQ.on && f_un_calls == 2 && p_i[GP_SEQ][0] == -1 && logged("[shield] eqshield: unequip (None) -> done"),
          "None: the update's try takes it off");
    gr_refresh(&FIO);
    CHECK(!GS.has_shd && GO.sidx == -1, "the pouch read: no shield");
    p_i[GP_SEQ][0] = 1, gr_refresh(&FIO), tc_vals(&TC.v, &TC.snap), f_un_ans = 0;
    memset(&out, 0, sizeof out);
    out.sh_set = 1, out.sh_idx = -1;
    logs_clear();
    gr_camp_out(&out);
    CHECK(out.se == CP_SE_ERROR && GO.sidx == -1 && TC.v.sh_cur == 1 && logged("TotK said no"), "None: TotK said no = refused, the page back");
    g_gr_unequip = NULL;
    for (int i = 0; i < 300 && TC.page.state != CP_CLOSED; i++) camp_update(NULL);
    g_gr_equip = NULL, g_gr_io = NULL;
    g_tc_gear_on = NULL, g_tc_gear_vals = NULL, g_tc_gear_out = NULL;
    kb_off();
}

// (s323 armour) LoK eqarmor: the Head / Body / Legs pickers wear a piece / take it off through the exe's armour equip
// (sora_totk_pouch_equip(4, entry), sora_totk_pouch_unequip(4 + slot)); key TOTK_SORA_EQ_ARMOR + the exe's caps
static void test_menu_armour(void) {
    kb_fixture();
    kb_on();
    reset(true);
    gear_reset(1, 1, 1);
    pouch_std();
    arm(3, "Test_Cap");
    // key off: no list reads, show only (as before)
    g_gr_eqarm = 0;
    gr_refresh(&FIO);
    gr_camp_hooks();
    tc_vals(&TC.v, &TC.snap);
    CHECK(GS.an[0] == 0 && !TC.v.ar_on && g_eqarmor == 0 && TC.v.arm_n == 3 && TC.v.st[0].def == 8, "key off: no lists, show only (Def %d: no snapshot yet = level Def 0)", TC.v.st[0].def);
    g_gr_eqarm = 1, g_gr_caps = 0x0b | 0x08 << 8;   // an exe without the armour caps
    g_gr_equip = f_equip, g_gr_unequip = f_unequip, g_gr_io = &FIO, f_eq_ans = 1, f_un_ans = 1, f_eq_calls = f_un_calls = 0;
    gr_refresh(&FIO);
    CHECK(GS.an[0] == 2 && GS.an[1] == 1 && GS.an[2] == 1 && GS.al[0][0].idx == 1 && GS.al[0][0].eq && GS.al[0][1].idx == 3 &&
          !GS.al[0][1].eq && !GS.al[1][0].eq && GS.al[2][0].eq && !GS.aunk[0] && !GS.aunk[1] && !GS.aunk[2],
          "lists: head Helm* Cap, body Mail, legs Boots* (%d %d %d)", GS.an[0], GS.an[1], GS.an[2]);
    gr_camp_hooks();
    tc_vals(&TC.v, &TC.snap);
    CHECK(!TC.v.ar_on && g_eqarmor == 1, "an exe without the armour caps: show only");
    g_gr_caps = 0x1b | 0x78 << 8;
    tc_vals(&TC.v, &TC.snap);
    CHECK(TC.v.ar_on && TC.v.ar_n[0] == 2 && TC.v.ar_eq[0][0] && !TC.v.ar_eq[0][1] && TC.v.ar_def[0][1] == 1 && TC.v.ar_item[0][1] == 3 &&
          !strcmp(TC.v.ar_name[0][1], "Test Cap") && !strcmp(TC.v.ar_actor[1][0], "Test_Mail") && TC.v.st[0].def == 8,
          "caps: the pickers' values (Def %d)", TC.v.st[0].def);
    page_to_equipment();
    slot_to(CP_EQ_ARM + 0);
    CHECK(TC.page.eq_slot == CP_EQ_ARM + 0, "on the Head row (%d)", TC.page.eq_slot);
    pres(CP_BTN_A), pres_n(20);
    CHECK(TC.page.sub == 2 && TC.page.eq_pick == CP_EQ_AR + 0, "head picker on the Helm (%d)", TC.page.eq_pick);
    logs_clear();
    pres(CP_BTN_DOWN), pres(CP_BTN_A), pres_n(20);   // the Cap (pouch entry 3)
    CHECK(f_eq_calls == 1 && f_eq_type == 4 && f_eq_idx == 3 && strcmp(f_last_se, "error") && p_i[GP_AHEAD][0] == 3,
          "the Cap: one equip call, type 4 entry 3 (calls %d type %d idx %d se %s)", f_eq_calls, f_eq_type, f_eq_idx, f_last_se);
    CHECK(logged("[armor] eqarmor: Test Cap (Test_Cap, pouch entry 3) picked in the KH2 menu for the Head row") &&
          logged("[armor] eqarmor: equip Test_Cap -> done (TotK's own calls)") && logged("[armor] camp: Head -> Test Cap (Defense 1)"), "the eqarmor log lines");
    gr_refresh(&FIO), tc_vals(&TC.v, &TC.snap);
    CHECK(!strcmp(GS.arm_actor[0], "Test_Cap") && TC.v.ar_eq[0][1] && !TC.v.ar_eq[0][0] && TC.v.st[0].def == 3 + 1 + 2 + 3,
          "the pouch read: the Cap worn, Def 3 + 1 + 2 + shield 3 (%d)", TC.v.st[0].def);
    // the same piece again: nothing to do
    CpOut out;
    memset(&out, 0, sizeof out);
    out.ar_set = 1, out.ar_idx = 1, f_eq_calls = 0;
    logs_clear();
    gr_camp_out(&out);
    CHECK(!f_eq_calls && out.se != CP_SE_ERROR && logged("Head -> Test Cap (already worn)"), "the worn piece again: no call");
    // Legs None through the page: one unequip call type 6
    if (TC.page.sub == 2) pres(CP_BTN_B), pres_n(20);
    slot_to(CP_EQ_ARM + 2);
    pres(CP_BTN_A), pres_n(20);
    CHECK(TC.page.sub == 2 && TC.page.eq_pick == CP_EQ_AR + 0, "legs picker on the Boots (%d)", TC.page.eq_pick);
    logs_clear();
    pres(CP_BTN_UP), pres(CP_BTN_A), pres_n(20);
    CHECK(f_un_calls == 1 && f_un_type == 6 && p_i[GP_ABOTTOM][0] == -1 && strcmp(f_last_se, "error") && logged("[armor] eqarmor: unequip (None) -> done"),
          "Legs None: unequip call type 6 (calls %d type %d)", f_un_calls, f_un_type);
    gr_refresh(&FIO), tc_vals(&TC.v, &TC.snap);
    CHECK(!GS.arm_actor[2][0] && !strcmp(TC.v.arm_name[2], "None") && TC.v.st[0].def == 3 + 1 + 3, "the pouch read: no legs (Def %d)", TC.v.st[0].def);
    // Legs None again: nothing worn, no call
    memset(&out, 0, sizeof out);
    out.ar_set = 3, out.ar_idx = -1, f_un_calls = 0;
    logs_clear();
    gr_camp_out(&out);
    CHECK(!f_un_calls && out.se != CP_SE_ERROR && logged("Legs -> None (nothing worn)"), "None with nothing worn: no call");
    // not now (the paused menu): pending, shown at once, done by the update's try
    f_eq_ans = -1, f_eq_calls = 0;
    memset(&out, 0, sizeof out);
    out.ar_set = 2, out.ar_idx = 0;
    logs_clear();
    gr_camp_out(&out);
    CHECK(GQA[1].on && GQA[1].type == 5 && !GQ.on && GO.aidx[1] == 0 && TC.v.ar_eq[1][0] && !strcmp(TC.v.arm_name[1], "Test Mail") && TC.v.st[0].def == 3 + 1 + 5 + 3 &&
          out.se != CP_SE_ERROR && logged("not now (paused menu)"), "Body Mail not now: pending, the page shows it (Def %d)", TC.v.st[0].def);
    gr_refresh(&FIO);
    CHECK(GO.aidx[1] == 0, "a refresh while pending keeps the mark");
    f_eq_ans = 1;
    CHECK(gr_req_tick(&GQA[1], false) == 1 && !GQA[1].on && f_eq_type == 4 && p_i[GP_AUPPER][0] == 0, "the update's try: the Mail worn");
    gr_refresh(&FIO);
    CHECK(GO.aidx[1] == -1 && !strcmp(GS.arm_actor[1], "Test_Mail"), "marks back to the pouch's");
    // TotK says no: refused, the page back to the real values
    tc_vals(&TC.v, &TC.snap);
    f_eq_ans = 0;
    memset(&out, 0, sizeof out);
    out.ar_set = 1, out.ar_idx = 0;
    logs_clear();
    gr_camp_out(&out);
    CHECK(out.se == CP_SE_ERROR && GO.aidx[0] == -1 && TC.v.ar_eq[0][1] && !TC.v.ar_eq[0][0] && logged("TotK said no"), "TotK said no: refused, the page back");
    // the entry changed since the pick: -3, no call
    f_eq_ans = 1, f_eq_calls = 0;
    gr_equip_ask(4, 1, "Test_Other", "Other");
    CHECK(gr_req_tick(&GQA[0], false) == -3 && !f_eq_calls && GO.aidx[0] == -1, "entry changed: refused without a call");
    // two rows picked in one paused visit (live s323 armmenu1: one shared request lost the Head pick): both kept, both applied
    gr_refresh(&FIO), tc_vals(&TC.v, &TC.snap);
    f_eq_ans = -1, f_un_ans = -1, f_eq_calls = f_un_calls = 0;
    memset(&out, 0, sizeof out);
    out.ar_set = 1, out.ar_idx = 0;   // the Helm
    gr_camp_out(&out);
    memset(&out, 0, sizeof out);
    out.ar_set = 2, out.ar_idx = -1;  // Body None
    gr_camp_out(&out);
    CHECK(GQA[0].on && GQA[1].on && GO.aidx[0] == 1 && GO.aidx[1] == -2 && !strcmp(TC.v.arm_name[0], "Test Helm") && !strcmp(TC.v.arm_name[1], "None"),
          "two rows pending, both shown (%s / %s)", TC.v.arm_name[0], TC.v.arm_name[1]);
    f_eq_ans = 1, f_un_ans = 1;
    gr_reqs_tick();
    CHECK(!GQA[0].on && !GQA[1].on && p_i[GP_AHEAD][0] == 1 && p_i[GP_AUPPER][0] == -1 && f_un_type == 5, "the update: both applied");
    gr_refresh(&FIO);
    CHECK(!strcmp(GS.arm_actor[0], "Test_Helm") && !GS.arm_actor[1][0] && GO.aidx[0] == -1 && GO.aidx[1] == -1, "the pouch read: Helm, no body");
    // a worn piece the table does not know: its None is refused (LoK s288), another piece still taken
    arm(4, "Test_Unknown_Head"), p_i[GP_AHEAD][0] = 4;
    gr_refresh(&FIO), tc_vals(&TC.v, &TC.snap);
    CHECK(GS.aunk[0] && TC.v.ar_unk[0] && !strcmp(TC.v.arm_name[0], "Test_Unknown_Head"), "unknown worn head: ar_unk");
    memset(&out, 0, sizeof out);
    out.ar_set = 1, out.ar_idx = -1, f_un_calls = 0;
    logs_clear();
    gr_camp_out(&out);
    CHECK(!f_un_calls && out.se == CP_SE_ERROR && logged("Head None refused"), "unknown worn head: None refused");
    // (the TEST AID h / b / l picks go through gr_camp_out as above; it is game-side only, checked in the live run)
    for (int i = 0; i < 300 && TC.page.state != CP_CLOSED; i++) camp_update(NULL);
    g_gr_eqarm = GR_EQARM_DEFAULT, g_gr_caps = 0x0b | 0x08 << 8;
    g_gr_equip = NULL, g_gr_unequip = NULL, g_gr_io = NULL;
    g_tc_gear_on = NULL, g_tc_gear_vals = NULL, g_tc_gear_out = NULL;
    g_eqtabs = g_eqarmor = g_eqshield = 0;
    kb_off();
}

int main(int argc, char **argv) {
    if (argc > 1) g_seq_path = argv[1];
    if (getenv("CAMP_TEST_VERBOSE")) g_verbose = 1;
    FILE *f = fopen(g_seq_path, "rb");
    if (!f) { printf("SKIP: no %s\n", g_seq_path); return 1; }
    fclose(f);
    test_table();
    test_numbers();
    test_pouch();
    test_refresh();
    test_hits_hooks();
    test_attach_mtx();
    test_page();
    test_off_page();
    test_no_wpn();
    test_menu_equip();
    test_menu_armour();
    if (g_verbose) printf("  fakes: quads %d inject %#llx pad %d life %d\n", f_nquads, (unsigned long long)f_inj_mask, f_pad_calls, f_set_life);
    gt_free();
    printf("gear_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
