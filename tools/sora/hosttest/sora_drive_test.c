// Host test of tools/sora/driver/sora_totk_drive.h (s320 drive): the params reader (sora_totk_params.h) on a JSON FIXTURE
// of MADE-UP numbers the test writes at run time (no KH2 number in this test), the form levels, the Drive gauge's math
// (drain x DriveEnemy, MP Charge rate, the mul, truncation, the bar carry, a full gauge, kill orbs, none in a form) and the
// save slot's sidecar fields through levels' hook (tl_extra_add): written at a save commit, read back at a load, missing =
// an empty gauge + LV1 forms, no Drive = the sidecar bytes exactly as before. Missing params = the Drive stays OFF.
// Optional 2nd argument: a real params dir (the installer's bake) is only LOADED (no number checked).
// Build + run: sh tools/sora/hosttest/test_drive.sh [scratch dir] [real params dir]
#define TL_HOST_TEST 1
#define DV_HOST_TEST 1
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

static int g_fail, g_pass;
#define CHECK(c, ...) do { if (c) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static char g_last[1024];
static void LOG(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_last, sizeof g_last, fmt, ap);
    va_end(ap);
    if (getenv("DRIVE_TEST_VERBOSE")) printf("  log: %s\n", g_last);
}

// ---- stubs (as sora_kb_test.c) + what sora_totk.c / magic.h / form.h give the header
typedef struct { uint64_t actor; uint32_t id; int32_t state; float pos[3]; float dist; int32_t life, max_life; char name[48]; } SoraTotkEnemy;
typedef struct { uint64_t actor; uint32_t id; int32_t max_life; uint8_t kh_level; uint8_t tab, named, pct, flags; uint16_t exp; bool boss; } SlCredit;   // (s324 fixups: + the s323 worldlv members levels.h reads, as chests2's sora_chestabil_test.c)
static SlCredit g_cr;
static const SlCredit *sl_credit(const SoraTotkEnemy *e) { g_cr.actor = e->actor, g_cr.id = e->id; return &g_cr; }
static double sora_totk_world_s(void) { return 0; }
static int sora_totk_enemy_life(uint64_t a, uint32_t id, int32_t *life, int32_t *mx) { (void)a, (void)id, (void)life, (void)mx; return -1; }
static const char *g_cfg_drive = "1", *g_cfg_dir, *g_cfg_mul;
static const char *sora_totk_cfg(const char *n) {
    return !strcmp(n, "TOTK_SORA_DRIVE") ? g_cfg_drive : !strcmp(n, "TOTK_SORA_PARAMS_DIR") ? g_cfg_dir
           : !strcmp(n, "TOTK_SORA_DRIVE_MUL") ? g_cfg_mul : NULL;
}
#define KH_SCALE 0.01f
static bool g_charging, g_in_form, g_in_wisdom, g_hold;
static bool mp_charging(void) { return g_charging; }
static char g_se[64];
static int g_nse;
static int sora_sfx_event(const char *name, float gain) { (void)gain; snprintf(g_se, sizeof g_se, "%s", name), g_nse++; return 1; }
static int sora_sfx_id(const char *name) { (void)name; return 1; }
static int sora_fx_event(const char *name, const float p[3], float yaw, float scale) { (void)name, (void)p, (void)yaw, (void)scale; return -1; }
static bool fm_in_form(void) { return g_in_form; }
static bool fm_in_wisdom(void) { return g_in_wisdom; }
static bool dbm_form_hold(void) { return g_hold; }
static bool fm_gauge(int *bars, int *fill, int *max) { (void)bars, (void)fill, (void)max; return false; }

#include "../driver/sora_totk_kh2data.h"
#define SL_SORA_STR ((int)TL_LV[0].str)
#include "../driver/sora_totk_levels.h"
#include "sora_params.h"   // (KhPtya: Sora in BotW runtime/, as the driver)
#include "../driver/sora_totk_drive.h"

static int slurp(const char *p, char *b, size_t n) {
    FILE *f = fopen(p, "rb");
    if (!f) return -1;
    size_t k = fread(b, 1, n - 1, f);
    fclose(f);
    b[k] = 0;
    return (int)k;
}
static bool put(const char *dir, const char *name, const char *text) {
    char p[700];
    snprintf(p, sizeof p, "%s/%s", dir, name);
    FILE *f = fopen(p, "wb");
    if (!f) return false;
    fputs(text, f);
    return fclose(f) == 0;
}
#define PTYA_COLS "[\"id\",\"type\",\"sub\",\"combo_offset\",\"flag\",\"motion\",\"next\",\"jump\",\"jump_max\",\"jump_min\",\"speed_min\"," \
    "\"speed_max\",\"near_\",\"far_\",\"low\",\"high\",\"inner_min\",\"inner_max\",\"blend\",\"dist_adjust\",\"ability\",\"score\"]"
// the MADE-UP fixture (every number invented for the test)
static bool fixture(const char *d) {
    return put(d, "sstm.json", "{\"_meta\": {\"v\": 1}, \"sstm\": {\"DriveEnemy\": 0.5, \"MpDriveRate\": 3.0, \"DriveTime\": 100.0, \"DriveTimeRelax\": 0.25}}\n") &&
           put(d, "fmlv.json", "{\"_meta\": {\"v\": 1}, \"cols\": [\"Form\", \"Level\", \"Growth\", \"Ability\", \"Exp\"], \"rows\": [\n"
               "[1,1,1,0,10],[1,2,1,7,20],[1,3,2,0,30],[1,4,2,162,40],[1,5,3,0,50],[1,6,3,162,60],[1,7,4,0,0],\n"
               "[2,1,1,0,5],[2,2,2,0,5],[2,3,2,0,5],[2,4,3,0,5],[2,5,3,0,5],[2,6,4,0,5],[2,7,4,0,0]]}\n") &&
           put(d, "cmd.json", "{\"_meta\": {\"v\": 1}, \"cols\": [\"Id\", \"Cost\", \"DisableForm\", \"Text\"], \"rows\": [\n"
               "[2,0,10,\"x\"],[6,2,0,null],[7,3,0,null],[673,4,0,null],[11,5,0,null],[12,6,0,null],[13,1,0,null]]}\n") &&
           put(d, "atkp.json", "{\"_meta\": {\"v\": 1}, \"cols\": [\"Id\", \"SubId\", \"Power\", \"DriveDrain\"], \"rows\": [\n"
               "[126,0,10,4],[502,512,5,3],[502,1024,6,1],[502,1024,7,2],[859,0,11,0],[859,768,12,0],[859,1280,13,0]]}\n") &&
           put(d, "body_valor.json", "{\"_meta\": {\"v\": 1}, \"body\": \"valor\", \"defines\": {\"COMBO_GROUND\": 2, \"COMBO_AIR\": 1, "
               "\"COMBO_FINISHERS\": 1, \"MSLOT_FINISH_V\": 9}, \"ptya\": {\"cols\": " PTYA_COLS ", \"rows\": [\n"
               "[1,0,0,0,1,600,0,0,0,0,0,9,0,2,0,1,0,0,4,0,0,5],[2,0,1,0,0,601,0,0,0,0,0,9,0,2,0,1,0,0,4,0,0,6]]}}\n") &&
           put(d, "body_wisdom.json", "{\"_meta\": {\"v\": 1}, \"body\": \"wisdom\", \"defines\": {\"COMBO_GROUND\": 1, \"COMBO_AIR\": 1, "
               "\"COMBO_FINISHERS\": 0}, \"ptya\": {\"cols\": " PTYA_COLS ", \"rows\": [\n"
               "[3,0,0,0,0,700,0,0,0,0,0,9,0,2,0,1,0,0,4,0,0,5]]}}\n");
}

// (s321 forms2) the MADE-UP rows of Limit / Master / Final (forms 3 / 4 / 5) + their bodies, in a 2nd fixture dir
static bool fixture5(const char *d) {
    char b[2000];
    snprintf(b, sizeof b, "{\"_meta\": {\"v\": 1}, \"cols\": [\"Form\", \"Level\", \"Growth\", \"Ability\", \"Exp\"], \"rows\": [\n"
             "[1,1,1,0,10],[1,2,1,7,20],[1,3,2,0,30],[1,4,2,162,40],[1,5,3,0,50],[1,6,3,162,60],[1,7,4,0,0],\n"
             "[2,1,1,0,5],[2,2,2,0,5],[2,3,2,0,5],[2,4,3,0,5],[2,5,3,0,5],[2,6,4,0,5],[2,7,4,0,0],\n"
             "[3,1,1,0,2],[3,2,1,0,2],[3,3,2,0,2],[3,4,2,0,2],[3,5,3,0,2],[3,6,3,0,2],[3,7,4,0,0],\n"
             "[4,1,1,0,4],[4,2,1,0,4],[4,3,2,0,4],[4,4,2,163,4],[4,5,3,0,4],[4,6,3,163,4],[4,7,4,0,0],\n"
             "[5,1,1,0,3],[5,2,1,0,3],[5,3,2,0,3],[5,4,2,0,3],[5,5,3,0,3],[5,6,3,0,3],[5,7,4,0,0]]}\n");
    bool ok = fixture(d) && put(d, "fmlv.json", b);
    static const char *const NM[3] = {"limit", "master", "final"};
    for (int i = 0; i < 3 && ok; i++) {
        char n[40];
        snprintf(n, sizeof n, "body_%s.json", NM[i]);
        snprintf(b, sizeof b, "{\"_meta\": {\"v\": 1}, \"body\": \"%s\", \"defines\": {\"COMBO_GROUND\": %d, \"COMBO_AIR\": %d, "
                 "\"COMBO_FINISHERS\": 1}, \"ptya\": {\"cols\": " PTYA_COLS ", \"rows\": [\n"
                 "[9,0,0,0,0,800,0,0,0,0,0,9,0,2,0,1,0,0,4,0,0,5]]}}\n", NM[i], 3 + i, 2 + i);
        ok = put(d, n, b);
    }
    return ok;
}
static int t_inf, t_prev, t_loads;   // (s320 drive2) sora_totk_form.h fm_side_drive / fm_side_loaded, as stand-ins
static int t_side_drive(void) { return t_inf ? t_prev : dg_points(); }
static void t_side_loaded(const char *why) { (void)why; if (t_inf) t_prev = dg_points(), t_loads++; }

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : ".";
    char fx[600], side[700], b[1100];
    snprintf(fx, sizeof fx, "%s/params", dir);
    CreateDirectoryA(fx, NULL);
    if (!fixture(fx)) { printf("cannot write the fixture in %s\n", fx); return 1; }
    memset(&TL, 0, sizeof TL);
    TL.on = 1, TL.lv = 1, TL.read_at = -1;
    snprintf(TL.profile, sizeof TL.profile, "%s", dir);
    snprintf(side, sizeof side, "%s/sora_kh2/slot_05.json", dir);
    SetEnvironmentVariableA(DG_ENV, NULL), SetEnvironmentVariableA(VL_ENV, NULL), SetEnvironmentVariableA(WL_ENV, NULL);

    // ---- params missing: OFF, one line, no sidecar hook (the sidecar exactly as before)
    char bad[700];
    snprintf(bad, sizeof bad, "%s/no_such_dir", dir);
    g_cfg_dir = bad;
    dv_init();
    CHECK(!dv_on() && strstr(g_last, "[drive] OFF: KH2 params not read") != NULL, "missing params: OFF (%s)", g_last);
    CHECK(g_tl_nx == 0, "missing params: no sidecar hook");
    CHECK(tl_file_write("slot_05") && slurp(side, b, sizeof b) > 0 &&
          !strcmp(b, "{\"v\":1,\"exp\":0,\"kills\":0,\"lv\":1,\"str\":0,\"slot\":\"slot_05\"}\n"), "Drive off: the old bytes (%s)", b);
    g_cfg_drive = "0", g_cfg_dir = fx;
    dv_init();
    CHECK(!dv_on() && strstr(g_last, "[drive] off") != NULL && g_tl_nx == 0, "TOTK_SORA_DRIVE=0: off, no hook");

    // ---- the fixture: every number from the files
    g_cfg_drive = "1";
    dv_init();
    CHECK(dv_on() && g_tl_nx == 1, "ON with the fixture, one sidecar hook (%s)", DV.why);
    CHECK(DV.drive_enemy == 0.5f && DV.mp_drive_rate == 3.0f && DV.drive_time == 100.0f && DV.drive_relax == 0.25f, "sstm");
    CHECK(DV.cost[0] == 2 && DV.cost[1] == 3 && DV.cost[2] == 4 && DV.cost[3] == 5 && DV.cost[4] == 6 && DV.cost[5] == 1, "cmd Cost by command id");
    CHECK(DV.exp_at[0][1] == 10 && DV.exp_at[0][2] == 30 && DV.exp_at[0][6] == 210 && DV.exp_at[1][6] == 30, "fmlv EXP cumulative");
    CHECK(DV.body[0].ok && DV.body[0].n == 2 && DV.body[0].combo_ground == 2 && DV.body[0].mslot_finish_v == 9 && DV.body[0].ptya[1].motion == 601 &&
          DV.body[0].ptya[0].flag == 1 && DV.body[0].ptya[1].sub == 1, "body_valor ptya + defines");
    CHECK(DV.body[1].ok && DV.body[1].n == 1 && DV.body[1].combo_fin == 0 && DV.body[1].mslot_finish_v == -1, "body_wisdom (no MSLOT_FINISH_V)");
    CHECK(!DV.body[2].ok && !DV.body[3].ok && !DV.body[4].ok && dv_on(), "(s321 forms2) no Limit / Master / Final bodies: those greyed, the Drive still ON");
    CHECK(ll_lv() == 1 && ml_lv() == 1 && ff_lv() == 1 && ml_air_plus() == 0, "(s321 forms2) no fmlv rows for forms 3..5: LV1, never LV7");
    CHECK(dv_atkp(859, 768, 0, DV.c_power) == 12 && dv_atkp(859, 1280, 0, DV.c_power) == 13 && dv_atkp(1, 0, 0, DV.c_power) < 0, "atkp Power by Id + SubId");
    // ---- form levels
    CHECK(fl_lv(0, 0) == 1 && fl_lv(0, 9) == 1 && fl_lv(0, 10) == 2 && fl_lv(0, 29) == 2 && fl_lv(0, 210) == 7 && fl_lv(0, 99999) == 7, "Valor LV by EXP");
    CHECK(fl_lvup_item(0, 2) == 7 && fl_lvup_item(0, 3) == FL_GROW_ITEM[0] && fl_lvup_item(0, 5) == FL_GROW_ITEM[0] + 1 && fl_lvup_item(1, 2) == FL_GROW_ITEM[1],
          "level-up line: the Ability, else the growth item raised");
    CHECK(fl_lvup_item(0, 4) == 162 && fl_lvup_item(1, 3) == 0, "LV4 Combo Plus row; a level with nothing");
    CHECK(vl_lv() == 1 && vl_gauge_bars() == 3 && vl_combo_plus() == 0 && dg_max() == 3, "start: LV1, 3-bar form gauge, max 3");
    g_in_form = true;   // (in Valor: fm_in_wisdom false; vl_hit's caller, form.h fm_on_blade_hit, checks Valor as LoK's blade hit)
    for (int i = 0; i < 30; i++) vl_hit();
    CHECK(VL.exp == 30 && vl_lv() == 3 && VL.queue == 2 && strstr(g_last, "LEVEL UP: Valor LV3"), "30 hits in Valor: LV3, two level-ups queued");
    g_hold = true, vl_hit(), g_hold = false;
    CHECK(VL.exp == 30, "held by the Debug Menu: no EXP");
    for (int i = 0; i < 30; i++) vl_hit();
    CHECK(vl_lv() == 4 && vl_combo_plus() == 1 && dg_max() == 6, "LV4: Combo Plus +1, Drive max 3 + 3");
    wl_kill(0);
    CHECK(WL.exp == 0, "a kill outside Wisdom: no Wisdom EXP");
    g_in_wisdom = true;
    wl_kill(2);
    CHECK(WL.exp == 0, "an animal: no Wisdom EXP");
    for (int i = 0; i < 6; i++) wl_kill(0);
    CHECK(WL.exp == 6 && wl_lv() == 2 && wl_gauge_bars() == 4 && dg_max() == 7, "6 kills in Wisdom: LV2, max 7");
    g_in_wisdom = false;
    // ---- the gauge (in a form: no gain)
    dg_set(0, 0, "test");
    dg_hit(126);
    CHECK(DG.bars == 0 && DG.fill == 0, "in a form: no Drive");
    g_in_form = false;
    dg_hit(126);
    CHECK(DG.bars == 0 && DG.fill == 2, "hit 126: drain 4 x DriveEnemy 0.5 = 2 (%d)", DG.fill);
    g_charging = true, dg_hit(126), g_charging = false;
    CHECK(DG.fill == 8, "during MP Charge: x3 = 6 (%d)", DG.fill);
    dg_hit(50211);
    CHECK(DG.fill == 9, "pseudo key 50211 = 502 / 1024, the 2nd row: drain 2 x 0.5 = 1 (%d)", DG.fill);
    dg_hit(50202);
    CHECK(DG.fill == 9 && strstr(g_last, "atkp 50202 not in DG_DRAIN"), "502 / 515 not in the fixture: no row, logged, nothing (%s)", g_last);
    int f0 = DG.fill;
    dg_hit(4242);
    CHECK(DG.fill == f0 && strstr(g_last, "atkp 4242 not in DG_DRAIN"), "unknown atkp: logged, nothing");
    g_last[0] = 0, dg_hit(4242);
    CHECK(!g_last[0], "an unknown atkp logged once");
    DV.mul = 50, dg_hit(126), DV.mul = 100;
    CHECK(DG.fill == 10, "mul 50: 2 x 0.5 = 1 (%d)", DG.fill);
    DV.mul = 10, dg_hit(126), DV.mul = 100;
    CHECK(DG.fill == 10 && strstr(g_last, "0.20 points -> 0 (truncated)"), "mul 10: 0.2 truncated (%s)", g_last);
    g_nse = 0, dg_add(95, "test");
    CHECK(DG.bars == 1 && DG.fill == 5 && !strcmp(g_se, "drive_bar") && strstr(g_last, " BAR"), "carry into a bar + its SE (%d + %d)", DG.bars, DG.fill);
    dg_add(-10, "test");
    CHECK(DG.bars == 0 && DG.fill == 95, "negative borrows a bar (%d + %d)", DG.bars, DG.fill);
    dg_add(10000, "test");
    CHECK(DG.bars == 7 && DG.fill == 100 && dg_full() && !strcmp(g_se, "drive_full") && strstr(g_last, " FULL"), "full: max bars, fill 100 + its SE");
    g_nse = 0, dg_add(50, "test");
    CHECK(DG.bars == 7 && DG.fill == 100 && g_nse == 0, "full stays full, no SE");
    dg_set(0, 0, "test");
    dg_kill(100, 0);
    CHECK(DG.fill == 2, "kill (100 %%): 2 orbs");
    dg_kill(120, 0);
    CHECK(DG.fill == 8, "kill (120 %%): 6");
    dg_kill(100, 1);
    CHECK(DG.fill == 20, "boss: 12");
    dg_kill(100, 2);
    CHECK(DG.fill == 20, "an animal: none");
    // ---- the sidecar (one hook, three members after levels' own)
    dg_set(2, 50, "test");
    CHECK(tl_file_write("slot_05") && slurp(side, b, sizeof b) > 0, "save commit: sidecar written");
    CHECK(!strcmp(b, "{\"v\":1,\"exp\":0,\"kills\":0,\"lv\":1,\"str\":0,\"slot\":\"slot_05\",\"drive\":250,\"valor\":60,\"wisdom\":6,\"limit\":0,\"master\":0,\"final\":0}\n"),
          "the Drive members after slot (%s)", b);
    VL.exp = WL.exp = 0, dg_set(0, 0, "test");   // (another process)
    tl_load_slot("slot_05", "test load");
    CHECK(VL.exp == 60 && WL.exp == 6 && DG.bars == 2 && DG.fill == 50 && dg_max() == 7, "load: gauge + both forms' EXP back (%d + %d, %u, %u)",
          DG.bars, DG.fill, VL.exp, WL.exp);
    tl_load_slot("slot_09", "test load");
    CHECK(VL.exp == 0 && WL.exp == 0 && DG.bars == 0 && DG.fill == 0 && dg_max() == 3, "no sidecar: empty gauge, LV1 forms");
    put(dir, "sora_kh2/slot_05.json", "{\"v\":1,\"exp\":0,\"kills\":7,\"lv\":1,\"str\":0,\"slot\":\"slot_05\"}\n");
    VL.exp = 40;
    tl_load_slot("slot_05", "test load");
    CHECK(VL.exp == 0 && TL.kills == 7 && DG.bars == 0, "an older sidecar (levels only): levels read, Drive empty");
    put(dir, "sora_kh2/slot_05.json", "{\"v\":1,\"exp\":0,\"kills\":0,\"lv\":1,\"str\":0,\"slot\":\"slot_05\",\"drive\":99999,\"valor\":0,\"wisdom\":0}\n");
    tl_load_slot("slot_05", "test load");
    CHECK(DG.bars == 3 && DG.fill == 100, "an over-max gauge: clamped full at the slot's max (%d + %d)", DG.bars, DG.fill);
    dv_init();
    CHECK(g_tl_nx == 1, "init again (hot reload): the hook replaced, not doubled");
    // ---- (s320 drive2, review #5; LoK dbm_suspend / dbm_resume) Infinite Drive never reaches the save
    g_dv_side_drive = t_side_drive, g_dv_side_loaded = t_side_loaded;
    t_inf = 1, t_prev = 120, dg_set(3, 100, "test: Infinite Drive's full gauge");
    CHECK(tl_file_write("slot_05") && slurp(side, b, sizeof b) > 0 && strstr(b, "\"drive\":120,"), "Infinite Drive ON: the save gets the gauge from before (%s)", b);
    CHECK(DG.bars == 3 && DG.fill == 100, "... the live gauge untouched (%d + %d)", DG.bars, DG.fill);
    put(dir, "sora_kh2/slot_05.json", "{\"v\":1,\"exp\":0,\"kills\":0,\"lv\":1,\"str\":0,\"slot\":\"slot_05\",\"drive\":240,\"valor\":0,\"wisdom\":0}\n");
    tl_load_slot("slot_05", "test load");
    CHECK(t_prev == 240 && t_loads == 1, "a load under Infinite Drive: that slot's gauge is the new before (%d, %d calls)", t_prev, t_loads);
    t_inf = 0;
    CHECK(tl_file_write("slot_05") && slurp(side, b, sizeof b) > 0 && strstr(b, "\"drive\":240,"), "Infinite Drive off: the live gauge saved (%s)", b);
    g_dv_side_drive = NULL, g_dv_side_loaded = NULL;
    CHECK(tl_file_write("slot_05") && slurp(side, b, sizeof b) > 0 && strstr(b, "\"drive\":240,"), "no hooks: the live gauge, as before");
    // ---- (s320 drive2; LoK fm_other) a form Sora does not drive
    CHECK(dv_away_rule(0, true, true) == DVA_DRIVEN, "base Sora: nothing to revert");
    CHECK(dv_away_rule(2, false, false) == DVA_DRIVEN, "form, driven: the gauge runs");
    CHECK(dv_away_rule(2, true, false) == DVA_HOLD, "form, Link's own state (climb / swim / ride): keeps its body, gauge holds");
    CHECK(dv_away_rule(1, true, false) == DVA_REVERT_CHANGE, "CHANGEFORM not driven: reverts");
    CHECK(dv_away_rule(2, true, true) == DVA_REVERT_HARD && dv_away_rule(1, false, true) == DVA_REVERT_HARD, "load / dead without the dying pose: reverts");

    // ---- (s321 forms2) Limit / Master / Final: their levels, EXP rules, Air Combo Plus, the sidecar's three keys
    {
        char f5[600];
        snprintf(f5, sizeof f5, "%s/params5", dir);
        CreateDirectoryA(f5, NULL);
        CHECK(fixture5(f5), "fixture5 written");
        SetEnvironmentVariableA(LL_ENV, NULL), SetEnvironmentVariableA(ML_ENV, NULL), SetEnvironmentVariableA(FF_ENV, NULL);
        memset(&DV.body, 0, sizeof DV.body);
        memset(&LL, 0, sizeof LL), memset(&ML, 0, sizeof ML), memset(&FF, 0, sizeof FF);
        LL.mul = ML.mul = FF.mul = 1;
        g_cfg_dir = f5;
        dv_init();
        CHECK(dv_on() && DV.body[2].ok && DV.body[3].ok && DV.body[4].ok && DV.body[3].combo_ground == 4 && DV.body[4].combo_air == 4,
              "the three bodies read (%s)", DV.why);
        CHECK(DV.exp_at[FORM_LIMIT][1] == 2 && DV.exp_at[FORM_MASTER][6] == 24 && DV.exp_at[FORM_FINAL][1] == 3, "fmlv forms 3..5 cumulative");
        dg_set(0, 0, "test"), VL.exp = WL.exp = 0;
        int m0 = dg_max();
        ll_finish("Sonic Rave");
        CHECK(LL.exp == 1 && strstr(g_last, "[limit] finisher Sonic Rave: limit EXP +1 -> EXP 1 (LV1)"), "a Limit finisher: limit EXP +1 (%s)", g_last);
        ll_finish("Sonic Rave");
        CHECK(LL.exp == 2 && ll_lv() == 2 && LL.queue == 1 && dg_max() == m0 + 1, "2 finishers: Limit LV2, a level-up queued, Drive max +1");
        g_hold = true, ll_finish("x"), g_hold = false;
        CHECK(LL.exp == 2, "held by the Debug Menu: no Limit EXP");
        ml_kill(100, 0);
        CHECK(ML.exp == 2 && strstr(g_last, "[master] kill: 2 orbs"), "a small kill in Master: 2 orbs = +2 EXP (%s)", g_last);
        ml_kill(160, 0);
        CHECK(ML.exp == 6, "a big one (pct > 150): 4 orbs");
        ml_kill(100, 1);
        CHECK(ML.exp == 10, "a boss: 4 orbs");
        ml_kill(100, 2);
        CHECK(ML.exp == 10, "an animal: none");
        CHECK(ml_lv() == 3 && ml_air_plus() == 0, "Master LV3 (EXP 10 of 4 / 8 / 12): no Air Combo Plus yet");
        for (int i = 0; i < 2; i++) ml_kill(100, 0);
        CHECK(ml_lv() == 4 && ml_air_plus() == 1, "Master LV4: Air Combo Plus +1 (fmlv Ability 163)");
        for (int i = 0; i < 9; i++) ml_kill(100, 0);
        CHECK(ml_lv() == 7 && ml_air_plus() == 2 && ML.exp == 24, "Master LV7 (capped at the LV7 total): Air Combo Plus +2");
        ff_kill(0), ff_kill(2);
        CHECK(FF.exp == 1 && strstr(g_last, "[final] kill: EXP 1"), "Final: +1 per kill, none for an animal (%s)", g_last);
        CHECK(fm_lv_bonus() == (ll_lv() - 1) + (ml_lv() - 1) + (ff_lv() - 1) && ll_gauge_bars() == 4 && ml_gauge_bars() == 9 && ff_gauge_bars() == 3,
              "the Drive max bonus + each form's (LV - 1 + 3) bars");
        dg_set(1, 0, "test");
        CHECK(tl_file_write("slot_05") && slurp(side, b, sizeof b) > 0 && strstr(b, ",\"limit\":2,\"master\":24,\"final\":1}"),
              "the sidecar's limit / master / final keys (%s)", b);
        LL.exp = ML.exp = FF.exp = 0;
        tl_load_slot("slot_05", "test load");
        CHECK(LL.exp == 2 && ML.exp == 24 && FF.exp == 1, "load: the three forms' EXP back (%u %u %u)", LL.exp, ML.exp, FF.exp);
        put(dir, "sora_kh2/slot_05.json", "{\"v\":1,\"exp\":0,\"kills\":0,\"lv\":1,\"str\":0,\"slot\":\"slot_05\",\"drive\":0,\"valor\":0,\"wisdom\":0}\n");
        tl_load_slot("slot_05", "test load");
        CHECK(LL.exp == 0 && ML.exp == 0 && FF.exp == 0, "an s320 sidecar (no limit / master / final): LV1");
        g_cfg_dir = fx;
        memset(&DV.body, 0, sizeof DV.body);
    }
    // ---- a real bake (optional): only loaded, no number checked here
    if (argc > 2) {
        g_cfg_dir = argv[2];
        memset(&DV.body, 0, sizeof DV.body);
        dv_init();
        CHECK(dv_on() && DV.body[0].ok && DV.body[1].ok && DV.drive_time > 0 && DV.cost[0] > 0, "the real bake %s loads (%s)", argv[2], DV.why);
        CHECK(DV.body[2].ok && DV.body[3].ok && DV.body[4].ok && DV.exp_at[FORM_LIMIT][1] > 0 && DV.exp_at[FORM_FINAL][1] > 0,
              "(s321 forms2) the real bake has Limit / Master / Final bodies + fmlv rows");
        printf("  real bake: %s\n", g_last);
    }
    printf("sora_drive_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
