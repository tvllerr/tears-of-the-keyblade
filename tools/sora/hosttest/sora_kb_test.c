// Host test of tools/sora/driver/sora_totk_kb.h with sora_totk_levels.h (s320 menub): the Keyblade fields in the save
// slot's sidecar through levels' generic hook (tl_extra_add): written at a save commit, read back at a load, missing =
// the start pair, and NO hook = the sidecar bytes exactly as before. The Keyblade rows are a FIXTURE of MADE-UP names /
// numbers written at run time (no KH2 data). The menu side (Equipment / Debug / Status) is in driver/camp_test.c.
// Build + run: sh tools/sora/hosttest/test_kb.sh [scratch dir]
#define TL_HOST_TEST 1
#define KBT_HOST_TEST 1
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

static int g_fail, g_pass;
#define CHECK(c, ...) do { if (c) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static char g_last[512];
static void LOG(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_last, sizeof g_last, fmt, ap);
    va_end(ap);
    if (getenv("KB_TEST_VERBOSE")) printf("  log: %s\n", g_last);
}

// ---- stubs (as sora_levels_test.c)
typedef struct { uint64_t actor; uint32_t id; int32_t state; float pos[3]; float dist; int32_t life, max_life; char name[48]; } SoraTotkEnemy;
typedef struct { uint64_t actor; uint32_t id; int32_t max_life; uint8_t kh_level; uint8_t tab, named, pct, flags; uint16_t exp; bool boss; } SlCredit;   // (s324 fixups: + the s323 worldlv members levels.h reads, as chests2's sora_chestabil_test.c)
static SlCredit g_cr;
static const SlCredit *sl_credit(const SoraTotkEnemy *e) { g_cr.actor = e->actor, g_cr.id = e->id; return &g_cr; }
static double sora_totk_world_s(void) { return 0; }
static int sora_totk_enemy_life(uint64_t a, uint32_t id, int32_t *life, int32_t *mx) { (void)a, (void)id, (void)life, (void)mx; return -1; }
static const char *g_cfg_kb = "1", *g_cfg_kb_file;
static const char *sora_totk_cfg(const char *n) {
    return !strcmp(n, "TOTK_SORA_KB") ? g_cfg_kb : !strcmp(n, "TOTK_SORA_KB_FILE") ? g_cfg_kb_file : NULL;
}

#include "../driver/sora_totk_kh2data.h"
#define SL_SORA_STR ((int)TL_LV[0].str)
#include "../driver/sora_totk_levels.h"
#define SL_KEY_STR 3   // (= sora_totk_hits.h / sora_totk_magic.h)
#define MG_KEY_MAG 1
#include "../driver/sora_totk_kb.h"
static int g_form_now = -1;   // (fixrev #8) the form Sora is in, as sora_totk_form.h's fm_kb_form says
static int test_form(void) { return g_form_now; }
// (s320 drive2) the exe's sora_draw_actor_blade + sora_totk_form.h's fm_kb_actor, as stand-ins
static int g_valor_actor = -1, t_nb, t_sent[8][2];
static int t_form_actor(int f) { return f == 0 ? g_valor_actor : -1; }
static void t_blade(int id, int chain, int alt) { if (id >= 0 && id < 8 && chain >= 0 && chain < 2) t_sent[id][chain] = alt; t_nb++; }

static int slurp(const char *p, char *b, size_t n) {
    FILE *f = fopen(p, "rb");
    if (!f) return -1;
    size_t k = fread(b, 1, n - 1, f);
    fclose(f);
    b[k] = 0;
    return (int)k;
}

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : ".";
    char fx[600], side[700], b[1100];
    snprintf(fx, sizeof fx, "%s/kb_fixture.json", dir);
    FILE *f = fopen(fx, "wb");
    if (!f) { printf("cannot write %s\n", fx); return 1; }
    fputs("{\"_meta\": {\"v\": 1}, \"keyblades\": [\n"
          "  {\"alt\": 1, \"id\": 257, \"name\": \"Made Up A\", \"str\": 2, \"mag\": 1, \"ability\": 0, \"kh2\": true, \"reach\": [[1, 0, 40]]},\n"
          "  {\"alt\": 2, \"id\": 258, \"name\": \"Made Up B\", \"str\": 4, \"mag\": 3, \"ability\": 0, \"kh2\": true, \"reach\": [[1, 0, 40]]},\n"
          "  {\"alt\": 3, \"id\": 259, \"name\": \"Made Up C\", \"str\": 6, \"mag\": 0, \"ability\": 0, \"kh2\": true, \"reach\": [[1, 0, 50]]}\n"
          " ]}\n", f);
    fclose(f);
    g_cfg_kb_file = fx;
    memset(&TL, 0, sizeof TL);
    TL.on = 1, TL.lv = 1, TL.read_at = -1;
    snprintf(TL.profile, sizeof TL.profile, "%s", dir);
    snprintf(side, sizeof side, "%s/sora_kh2/slot_05.json", dir);

    // no hook: the levels sidecar exactly as before
    CHECK(tl_file_write("slot_05") && slurp(side, b, sizeof b) > 0, "write without a hook");
    CHECK(!strcmp(b, "{\"v\":1,\"exp\":0,\"kills\":0,\"lv\":1,\"str\":0,\"slot\":\"slot_05\"}\n"), "no hook: the old bytes (%s)", b);

    // KB on: kbt_init adds the hook
    SetEnvironmentVariableA(KBT_ENV, NULL);
    kbt_init();
    CHECK(kbt_on() && g_tl_nx == 1, "KB on, one sidecar hook");
    CHECK(kbt_swap_v(KB_MAIN, 258, "test") == 1 && KBT.kb[KB_MAIN] == 258 && kbt_key_str() == 4 && kbt_key_mag() == 3, "B in the hand");
    kbt_unlock(2, "test");
    CHECK(tl_file_write("slot_05") && slurp(side, b, sizeof b) > 0, "save commit: sidecar written");
    CHECK(!strcmp(b, "{\"v\":1,\"exp\":0,\"kills\":0,\"lv\":1,\"str\":0,\"slot\":\"slot_05\",\"keyblade\":16843010,\"kb_owned\":4}\n"),
          "the Keyblade members after slot (%s)", b);
    // another process: start pair, then the game loads slot_05
    kb_default(KBT.kb), KBT.own = 0;
    tl_load_slot("slot_05", "test load");
    CHECK(KBT.kb[KB_MAIN] == 258 && KBT.kb[KB_VALOR] == 257 && KBT.own == 4 && kbt_own_mask() == 7 && kbt_key_str() == 4,
          "load: B back in the hand, C still owned");
    CHECK(TL.exp == 0 && !strcmp(TL.slot, "slot_05"), "levels' own fields still read");
    // a slot with no sidecar: the start pair
    tl_load_slot("slot_09", "test load");
    CHECK(KBT.kb[KB_MAIN] == 257 && KBT.own == 0 && kbt_own_mask() == 3, "no sidecar: the start pair");
    // an old sidecar (levels only): the start pair, levels read
    f = fopen(side, "wb");
    fputs("{\"v\":1,\"exp\":0,\"kills\":7,\"lv\":1,\"str\":0,\"slot\":\"slot_05\"}\n", f);
    fclose(f);
    kbt_swap_v(KB_MAIN, 258, "test");
    tl_load_slot("slot_05", "test load");
    CHECK(KBT.kb[KB_MAIN] == 257 && TL.kills == 7, "an older sidecar: levels read, the start Keyblade");
    // the Debug unlock is never saved: the real set goes into the sidecar
    kbt_swap_v(KB_MAIN, 258, "test");
    kbt_set_all(1, "test");
    CHECK(kbt_set_v(KB_MAIN, 259, "test") == 1 && KBT.kb[KB_MAIN] == 259, "unlock on: an unowned row in the hand");
    CHECK(tl_file_write("slot_05") && slurp(side, b, sizeof b) > 0 && strstr(b, "\"keyblade\":16843010,\"kb_owned\":0}") != NULL,
          "unlock on: the sidecar keeps the real set (%s)", b);
    kbt_set_all(0, "test");
    CHECK(KBT.kb[KB_MAIN] == 258, "unlock off: the real one back");
    // the same hook twice (hot reload's init again): still one
    tl_extra_add("keyblades", kbt_sc_out, kbt_sc_in);
    CHECK(g_tl_nx == 1, "re-added: replaced, not doubled");

    // (s320 fixrev, review #8; LoK sora.c ab_combo_lim) the Keyblade's own Combo Plus / Air Combo Plus, no ability needed
    {
        int ia = kb_index(257), ib = kb_index(258), ic = kb_index(259), g, a;
        KB_TAB[ia].ability = KBT_COMBO_PLUS, KB_TAB[ib].ability = KBT_AIR_COMBO_PLUS, KB_TAB[ic].ability = 0;
        g_kbt_form = NULL;
        KBT.kb[KB_MAIN] = 258, KBT.kb[KB_VALOR] = 259;
        g = 4, a = 3, kbt_combo_lim(&g, &a);
        CHECK(g == 4 && a == 4, "Air Combo Plus in the hand: air +1 (%d %d)", g, a);
        KBT.kb[KB_MAIN] = 257;
        g = 4, a = 3, kbt_combo_lim(&g, &a);
        CHECK(g == 5 && a == 3, "Combo Plus in the hand, base Sora: ground +1 (%d %d)", g, a);
        g_form_now = -1, g_kbt_form = test_form;
        g = 4, a = 3, kbt_combo_lim(&g, &a);
        CHECK(g == 5 && a == 3, "the form hook says base Sora: ground +1 (%d %d)", g, a);
        // in a form: no Combo Plus; Valor / Master / Final add the 2nd blade's Air Combo Plus, Wisdom does not
        struct { int f, valor_kb, g, a; const char *what; } C[] = {
            {0, 258, 4, 4, "Valor, 2nd blade Air Combo Plus: air +1, no ground"},
            {1, 258, 4, 3, "Wisdom: no 2nd blade, no ground"},
            {0, 259, 4, 3, "Valor, 2nd blade without: nothing"},
            {4, 258, 4, 4, "Final, its auto slot = Valor's: air +1"},
        };
        for (size_t i = 0; i < sizeof C / sizeof *C; i++) {
            g_form_now = C[i].f, KBT.kb[KB_VALOR] = C[i].valor_kb, KBT.kb[KB_MASTER] = KBT.kb[KB_FINAL] = 0;
            g = 4, a = 3, kbt_combo_lim(&g, &a);
            CHECK(g == C[i].g && a == C[i].a, "%s (%d %d)", C[i].what, g, a);
        }
        // KB off: the start pair (main = row 0, Combo Plus in this fixture) still counts: LoK's rule is always there
        KBT.on = 0, g_form_now = -1;
        g = 4, a = 3, kbt_combo_lim(&g, &a);
        CHECK(!kbt_on() && g == 5 && a == 3, "KB off: the default main Keyblade's Combo Plus still applies (%d %d)", g, a);
        KBT.on = 1;
    }
    // (s320 drive2, review #4 / #10; LoK kb_send) every body: base actor 0 + each Drive Form body, chain 0 = the main
    // Keyblade, chain 1 = that form's 2nd blade (Valor: the Equipment page's Valor row); a pick in a form redraws at once
    {
        KBT.blade = t_blade, g_kbt_form_actor = t_form_actor, g_kbt_form = test_form;
        KBT.kb[KB_MAIN] = 257, KBT.kb[KB_VALOR] = 258, g_form_now = -1, g_valor_actor = -1;
        t_nb = 0, kbt_tick();
        CHECK(t_nb == 2 && t_sent[0][0] == kbt_alt1(257) && t_sent[0][1] == kbt_alt1(258), "base Sora: actor 0 main + Valor's blade (%d calls)", t_nb);
        g_valor_actor = 5, g_form_now = 0;
        t_nb = 0, g_last[0] = 0, kbt_tick();
        CHECK(t_nb == 4 && t_sent[5][0] == kbt_alt1(257) && t_sent[5][1] == kbt_alt1(258), "in Valor: its body draws main + the Valor row's (%d calls)", t_nb);
        CHECK(strstr(g_last, "Valor body actor 5 2nd blade") != NULL, "one line on the change (%s)", g_last);
        g_last[0] = 0, kbt_tick();
        CHECK(g_last[0] == 0, "no change: no line");
        kbt_swap_v(KB_MAIN, 258, "test");   // (the Equipment page's pick in a form: Valor's slot holds it, a swap)
        t_nb = 0, kbt_tick();
        CHECK(t_sent[5][0] == kbt_alt1(258) && t_sent[5][1] == kbt_alt1(257) && t_sent[0][0] == kbt_alt1(258), "a pick in Valor: the form body redrawn at once");
        CHECK(strstr(g_last, "its body redrawn now") != NULL, "... the redraw line (%s)", g_last);
        KBT.blade = NULL, g_kbt_form_actor = NULL, g_form_now = -1;
    }
    printf("sora_kb_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
