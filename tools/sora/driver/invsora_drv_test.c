// (s334 tinvsora2) Host test of the DRIVER part of tools/sora/driver/sora_totk_invsora.h (invsora_present on TotK's Pouch_00
// layout), no game: the exe's exports come from a fake GetProcAddress (as kbgyro_test.c), guest memory is a fake heap (as
// invsora_test.c test_layout). Rows for review334a F1 (N_State_01's fade), F2 (the live P_Base_00 box as the mask), F3 (keys 0 =
// no layout read) and F4 ("Sora drawn at feet" once per inventory).
// Build + run: sh tools/sora/driver/invsora_drv_test.sh
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-parameter"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int nearly(double a, double b, double e) { return fabs(a - b) <= e; }

// ---- the log (LOG = sora_totk.c's) and the settings
static char g_log[1 << 16];
static size_t g_logn;
static void ev(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    size_t room = sizeof g_log - g_logn;
    int n = vsnprintf(g_log + g_logn, room, fmt, a);
    va_end(a);
    if (n > 0) g_logn += (size_t)n < room ? (size_t)n : room - 1;
}
#define LOG(...) (ev(__VA_ARGS__), ev("\n"))
static int log_count(const char *s) {
    int n = 0;
    for (const char *p = g_log; (p = strstr(p, s)); p++) n++;
    return n;
}
static const char *g_cfgk[8], *g_cfgv[8];
static int g_ncfg;
static void cfg(const char *k, const char *v) { g_cfgk[g_ncfg] = k, g_cfgv[g_ncfg++] = v; }
static const char *sora_totk_cfg(const char *k) {
    for (int i = 0; i < g_ncfg; i++)
        if (!strcmp(k, g_cfgk[i])) return g_cfgv[i];
    return NULL;
}
static int sora_totk_screens(char *out, int n) { snprintf(out, (size_t)n, "PauseMenuBG_00 Pouch_00 BoxCursor_00"); return 1; }

// ---- the motion bake + the draw imports (sora_totk.c / runtime/sora_draw_win.c)
enum { MOT_IDLE = 0 };
typedef struct Mot {
    uint16_t slot, frames, loop, flags, nft, start;
} Mot;
static Mot g_mots[1] = {{.slot = 3, .frames = 60}};
static int g_nmots = 1;
static const Mot *mot_find(const Mot *t, int n, int slot) {
    for (int i = 0; i < n; i++)
        if (t[i].slot == slot) return &t[i];
    return NULL;
}
static uint64_t g_drawn;
static int sora_draw_actor_slot_frames(int id, int slot) { return 60; }
static void sora_draw_off(void) {}
static int sora_draw_diag(char *why, int cap, uint64_t *d) { *d = g_drawn; return 1; }
static void sora_draw_actor_pose(int id, int slot, float clock, const float feet[3], float face, float scale) { g_drawn++; }

// ---- fake guest memory (main's screen manager slot + one heap block); g_reads counts every read (F3). Defined after the header.
#define H 0x200000000ull
static uint8_t g_heap[0x10000];
static uint64_t g_smslot;
static unsigned g_reads;
static int fake_rd(uint64_t a, void *out, uint32_t n);
// ---- the exe's exports
static int x_find(const char *n, int i, uint64_t *a, uint32_t *id) { *a = 0x123450, *id = 7; return 1; }
static int x_alive(uint64_t a, uint32_t id) { return 1; }
static int x_show(uint64_t a, uint32_t id, int on) { return 2; }
static int x_mtx(uint64_t a, uint32_t id, float *m) {
    static const float I[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    memcpy(m, I, sizeof I);
    return 1;
}
static int g_scr;   // last sora_draw_screen on / off
static void x_screen(int on, const double *e, const double *t, float f) { g_scr = on; }
static float g_mask[4];
static unsigned g_masks;
static void x_mask(float l, float t, float r, float b) { g_mask[0] = l, g_mask[1] = t, g_mask[2] = r, g_mask[3] = b, g_masks++; }
static int x_alpha(uint64_t a, uint32_t id, float v, float *old) { if (old) *old = 1; return 1; }
static int x_mc(uint64_t a, uint32_t id, unsigned *v, unsigned *dt, float *al) { return 0; }
static void x_inject(uint64_t b, int f) {}
static void *t_gpa(HMODULE m, const char *n) {
    static const struct { const char *n; void *f; } T[] = {
        {"sora_totk_find_actor", (void *)x_find}, {"sora_totk_actor_ok", (void *)x_alive}, {"sora_totk_actor_show", (void *)x_show},
        {"sora_totk_actor_mtx", (void *)x_mtx}, {"sora_draw_screen", (void *)x_screen}, {"sora_draw_screen_mask", (void *)x_mask},
        {"sora_totk_actor_alpha", (void *)x_alpha}, {"sora_totk_actor_mc", (void *)x_mc}, {"sora_totk_mem_read", (void *)fake_rd},
        {"sora_totk_inject", (void *)x_inject}};
    for (size_t i = 0; i < sizeof T / sizeof T[0]; i++)
        if (!strcmp(n, T[i].n)) return T[i].f;
    return NULL;
}
#define GetProcAddress t_gpa
#define GetModuleHandleA(x) ((HMODULE)0)
static uint64_t g_now = 100000;
#define GetTickCount64() g_now

#include "sora_totk_invsora.h"

static int fake_rd(uint64_t a, void *out, uint32_t n) {
    g_reads++;
    if (a == INV_MAIN + INV_SCREEN_MGR && n == 8) { memcpy(out, &g_smslot, 8); return 1; }
    if (a >= H && a + n <= H + sizeof g_heap) { memcpy(out, g_heap + (a - H), n); return 1; }
    return 0;
}

// ---- the Pouch_00 layout (as invsora_test.c test_layout) + the panel panes with a global matrix
static void put64(uint64_t a, uint64_t v) { memcpy(g_heap + (a - H), &v, 8); }
static void put32(uint64_t a, uint32_t v) { memcpy(g_heap + (a - H), &v, 4); }
static void put8(uint64_t a, uint8_t v) { g_heap[a - H] = v; }
static void putf(uint64_t a, float v) { memcpy(g_heap + (a - H), &v, 4); }
static void puts_(uint64_t a, const char *s) { memcpy(g_heap + (a - H), s, strlen(s) + 1); }
static void mk_pane(uint64_t p, uint64_t parent, const char *name, uint8_t flag, uint8_t alpha) {
    put64(p + INV_PANE_PARENT, parent), put8(p + INV_PANE_FLAG, flag), put8(p + INV_PANE_ALPHA, alpha), puts_(p + INV_PANE_NAME, name);
    put64(p + INV_PANE_CHILDREN, p + INV_PANE_CHILDREN);
}
static void mk_children(uint64_t p, const uint64_t *c, int n) {
    uint64_t at = p + INV_PANE_CHILDREN;
    for (int i = 0; i < n; i++) put64(at, c[i] + INV_PANE_LINK), at = c[i] + INV_PANE_LINK;
    put64(at, p + INV_PANE_CHILDREN);
}
static const uint64_t SM = H, ARR = H + 0x100, S_P = H + 0x2000, ROOT = H + 0x8000, SYS = H + 0x8800, INFO = H + 0x8c00,
                      ST = H + 0x9000, BASE = H + 0x9400;
// P_Base_00's global matrix: sy = the root's y scale (1 at 16:9; 16:10 = (16/10) / (16/9) = 0.9, tools/ultrawide_layout.py)
static void set_base(float sx, float sy) {
    float m[12] = {sx, 0, 0, 534 * sx, 0, sy, 0, -314 * sy, 0, 0, 1, 0};
    for (int i = 0; i < 12; i++) putf(BASE + INV_PANE_MTX + 4 * i, m[i]);
}
static void mk_layout(void) {
    memset(g_heap, 0, sizeof g_heap);
    g_smslot = SM;
    put64(SM, INV_MAIN + 0x3600000), put32(SM + INV_SM_COUNT, 1), put64(SM + INV_SM_SCREENS, ARR), put64(ARR, S_P);
    put64(S_P, INV_MAIN + 0x3700000), put8(S_P + INV_SCR_STATE, 2);
    uint64_t lyt = S_P + 0x400;
    put64(S_P + INV_SCR_LAYOUT, lyt), put64(lyt + INV_LYT_ROOT, ROOT), put64(lyt + INV_LYT_NAME, S_P + 0x500), puts_(S_P + 0x500, "Pouch_00");
    putf(lyt + INV_LYT_SIZE, 1920), putf(lyt + INV_LYT_SIZE + 4, 1080);
    mk_pane(ROOT, 0, "RootPane", 1, 255), mk_pane(SYS, ROOT, "N_InOutSystem_00", 1, 255), mk_pane(INFO, SYS, "N_Info_00", 1, 255);
    mk_pane(ST, INFO, "N_State_01", 1, 255), mk_pane(BASE, ST, "P_Base_00", 1, 180);
    uint64_t rc[1] = {SYS}, sc[1] = {INFO}, ic[1] = {ST}, tc[1] = {BASE};
    mk_children(ROOT, rc, 1), mk_children(SYS, sc, 1), mk_children(INFO, ic, 1), mk_children(ST, tc, 1);
    putf(BASE + INV_PANE_SIZE, 854), putf(BASE + INV_PANE_SIZE + 4, 266), put8(BASE + INV_PANE_BASE, 0);
    set_base(1, 1);
}
// a fresh driver (DLL load) with these settings: name value pairs, NULL-terminated
static void fresh(const char *k0, ...) {
    g_ncfg = 0;
    va_list a;
    va_start(a, k0);
    for (const char *k = k0; k; k = va_arg(a, const char *)) cfg(k, va_arg(a, const char *));
    va_end(a);
    memset(&IV, 0, sizeof IV);
    IV.mode = INVSORA_DEFAULT, IV.opa = 1, IV.req = 1, IV.islog = 1, IV.page = IV.info = -1, IV.box_src = -1;
    g_logn = 0, g_log[0] = 0, g_reads = 0, g_masks = 0, g_scr = -1;
    invsora_init();
    mk_layout();
}
static void run(int presents) {
    for (int i = 0; i < presents; i++) g_now += 17, invsora_present(false);
}
static bool mask_is(float l, float t, float r, float b) {
    return nearly(g_mask[0], l, 1e-5) && nearly(g_mask[1], t, 1e-5) && nearly(g_mask[2], r, 1e-5) && nearly(g_mask[3], b, 1e-5);
}
#define MASKF "mask %.3f %.3f %.3f %.3f"
#define MASKA g_mask[0], g_mask[1], g_mask[2], g_mask[3]

int main(void) {
    // ---- defaults, 16:9: the live box = TotK's own rectangle (1001 clamped to 1000)
    fresh(NULL);
    run(40);
    CHECK(g_scr == 1 && mask_is(0.556f, 0.668f, 1.0f, 0.914f), "16:9 defaults: Sora drawn, " MASKF, MASKA);
    CHECK(log_count("islayer rectangle = TotK's live panel box 556 668 1000 914 (islbox 1; bottom kept >= isl3 914)") == 1, "F2: the live-box line once");
    CHECK(log_count("Pouch layout reads on") == 1, "init: layout reads on");

    // ---- F2: a 16:10 output (root y scale 0.9): the mask follows the live panel (review334a: y 651..873; the bottom kept at 914)
    fresh(NULL);
    set_base(1, 0.9f);
    run(40);
    CHECK(mask_is(0.556f, 0.651f, 1.0f, 0.914f), "F2 16:10: the mask = the live box, " MASKF, MASKA);
    fresh("TOTK_SORA_ISLBOX", "0", NULL);
    set_base(1, 0.9f);
    run(40);
    CHECK(mask_is(0.556f, 0.668f, 1.0f, 0.914f), "F2 islbox 0: the isl numbers, " MASKF, MASKA);
    CHECK(log_count("islayer rectangle = isl 556 668 1000 914 (islbox 0)") == 1, "F2 islbox 0 line");
    fresh(NULL);
    set_base(0, 0);   // (a box not laid out yet: empty)
    run(40);
    CHECK(mask_is(0.556f, 0.668f, 1.0f, 0.914f), "F2 an empty live box: the isl numbers, " MASKF, MASKA);
    CHECK(log_count("(the live box is not sane)") == 1, "F2 not-sane line");
    set_base(1, 0.9f);   // (laid out a moment later: taken at the next 250 ms read)
    run(20);
    CHECK(mask_is(0.556f, 0.651f, 1.0f, 0.914f), "F2 the box laid out later: taken, " MASKF, MASKA);
    fresh(NULL);
    set_base(3, 1);   // (3x wide: off the picture)
    run(40);
    CHECK(mask_is(0.556f, 0.668f, 1.0f, 0.914f), "F2 a box off the picture: the isl numbers, " MASKF, MASKA);

    // ---- F1: N_State_01 faded by alpha (Pouch_00_State) while N_Info_00 stays visible: no mask under islayer 2
    fresh(NULL);
    run(20);
    CHECK(mask_is(0.556f, 0.668f, 1.0f, 0.914f), "F1 panel shown: masked, " MASKF, MASKA);
    put8(ST + INV_PANE_ALPHA, 0);
    run(5);
    CHECK(mask_is(0, 0, 0, 0), "F1 N_State_01 alpha 0: no mask, " MASKF, MASKA);
    CHECK(log_count("description panel hidden (N_Info_00 flag 0x1, N_State_01 read flag 0x1 alpha 0): no mask") == 1, "F1 hidden line");
    put8(ST + INV_PANE_ALPHA, 127);
    run(5);
    CHECK(mask_is(0, 0, 0, 0), "F1 alpha 127: still no mask");
    put8(ST + INV_PANE_ALPHA, 128);
    run(5);
    CHECK(mask_is(0.556f, 0.668f, 1.0f, 0.914f), "F1 alpha 128: masked again, " MASKF, MASKA);
    put8(ST + INV_PANE_FLAG, 0);
    run(5);
    CHECK(mask_is(0, 0, 0, 0), "F1 N_State_01 not visible: no mask");
    put8(ST + INV_PANE_FLAG, 1), put8(INFO + INV_PANE_FLAG, 0);
    run(5);
    CHECK(mask_is(0, 0, 0, 0), "N_Info_00 hidden: no mask (s333's rule kept)");
    fresh("TOTK_SORA_ISLAYER", "1", NULL);
    put8(ST + INV_PANE_ALPHA, 0);
    run(20);
    CHECK(mask_is(0.556f, 0.668f, 1.0f, 0.914f), "F1 islayer 1 (LoK): always masked, " MASKF, MASKA);
    // pure rows
    CHECK(inv_panel_info(false, 1, true, 1, 255) == -1, "N_Info_00 not read: unknown");
    CHECK(inv_panel_info(true, 1, false, 0, 0) == 1, "N_State_01 not read: N_Info_00 alone");
    CHECK(inv_panel_info(true, 1, true, 1, 0) == 0 && inv_panel_info(true, 1, true, 1, 200) == 1 && inv_panel_info(true, 0, true, 1, 255) == 0,
          "faded / shown / N_Info_00 hidden");

    // ---- F3: ISREQ 0 + ISLAYER 0 = s321's path: not one guest read, mask (0,0,0,0), Sora drawn on every page
    fresh("TOTK_SORA_ISREQ", "0", "TOTK_SORA_ISLAYER", "0", NULL);
    put8(SYS + INV_PANE_ALPHA, 0);   // (the System tab: s321 drew Sora there too)
    run(40);
    CHECK(g_reads == 0, "F3 keys 0: %u guest reads (want 0)", g_reads);
    CHECK(g_scr == 1 && g_masks > 0 && mask_is(0, 0, 0, 0), "F3 keys 0: Sora drawn, no mask, " MASKF, MASKA);
    CHECK(log_count("Pouch layout reads off (s321's path)") == 1 && log_count("[invsora] Pouch_00 layout") == 0, "F3 keys 0: no layout lines");
    fresh("TOTK_SORA_ISREQ", "0", "TOTK_SORA_ISLAYER", "1", "TOTK_SORA_ISLBOX", "0", NULL);
    run(40);
    CHECK(g_reads == 0 && mask_is(0.556f, 0.668f, 1.0f, 0.914f), "F3 LoK exact (isreq 0, islayer 1, islbox 0): no read, the isl mask (%u reads)", g_reads);
    fresh("TOTK_SORA_ISREQ", "0", "TOTK_SORA_ISLAYER", "0", "TOTK_SORA_TEST_INVTABS", "3", NULL);
    run(10);
    CHECK(g_reads > 0, "F3 the TEST AID still reads the page (%u reads)", g_reads);
    fresh("TOTK_SORA_ISREQ", "0", NULL);   // (islayer 2 default: needs the panel)
    run(10);
    CHECK(g_reads > 0, "F3 islayer 2 reads (%u)", g_reads);
    InvPlace pl = INV_PLACE_DEFAULT;
    CHECK(inv_layout_needed(&pl, 1, 0) && inv_layout_needed(&pl, 0, 0), "needed: isreq / islayer 2");
    pl.layer = 0;
    CHECK(!inv_layout_needed(&pl, 0, 0) && inv_layout_needed(&pl, 0, 1), "keys 0: not needed; the TEST AID: needed");
    pl.layer = 1;
    CHECK(inv_layout_needed(&pl, 0, 0), "islayer 1 + islbox: needed (the box)");
    pl.lbox = 0;
    CHECK(!inv_layout_needed(&pl, 0, 0), "islayer 1 + islbox 0: not needed");

    // ---- F4: "Sora drawn at feet" once per inventory, not per System-tab round trip
    fresh(NULL);
    run(20);
    for (int k = 0; k < 3; k++) {
        put8(SYS + INV_PANE_ALPHA, 0);
        run(5);
        CHECK(g_scr == 0, "F4 System tab %d: Sora off", k);
        put8(SYS + INV_PANE_ALPHA, 255);
        run(5);
        CHECK(g_scr == 1, "F4 item pages %d: Sora on", k);
    }
    CHECK(log_count("Sora drawn at feet") == 1, "F4 three round trips: %d drawn lines (want 1)", log_count("Sora drawn at feet"));
    invsora_world();
    run(20);
    CHECK(log_count("Sora drawn at feet") == 2, "F4 the next inventory: logged again (%d)", log_count("Sora drawn at feet"));

    printf("invsora_drv_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
