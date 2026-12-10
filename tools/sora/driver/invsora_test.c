// Host test of the pure parts of tools/sora/driver/sora_totk_invsora.h (Sora in TotK's inventory, LoK sora_invsora.h) and
// sora_totk_padhip.h (the Purah Pad on Sora's hip, LoK sora_slatehip.h), no game.
// Build + run: sh tools/sora/driver/invsora_test.sh
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SORA_INV_HOST
#define SORA_PAD_HOST
#include "sora_totk_invsora.h"
#include "sora_totk_padhip.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int near(double a, double b, double e) { return fabs(a - b) <= e; }
// islayer on / off with the isl numbers (s333's inv_mask_on; s334 tinvsora2: inv_mask_rect without a live box)
static bool inv_mask_on(const InvPlace *pl, int info) {
    int r[4];
    return inv_mask_rect(pl, info, NULL, r);
}

// project a point with the screen camera (eye on +z looking down -z, fovy, 16:9) -> picture fraction (0..1, y down)
static void proj(const double eye[3], float fovy, const float p[3], double *fx, double *fy) {
    double dz = eye[2] - p[2], t = tan(fovy / 2);
    double ny = (p[1] - eye[1]) / (dz * t), nx = (p[0] - eye[0]) / (dz * t * 16.0 / 9.0);
    *fx = 0.5 + nx * 0.5, *fy = 0.5 - ny * 0.5;
}

// ---- (s333 tinvsora) a fake guest memory for the Pouch_00 layout reads: main's screen manager slot + one heap block
#define H 0x200000000ull
static uint8_t g_heap[0x10000];
static uint64_t g_smslot;   // [main + INV_SCREEN_MGR]
static int g_rd_fail;       // 1: every read fails (unreadable)
static int fake_rd(uint64_t a, void *out, uint32_t n) {
    if (g_rd_fail) return 0;
    if (a == INV_MAIN + INV_SCREEN_MGR && n == 8) { memcpy(out, &g_smslot, 8); return 1; }
    if (a >= H && a + n <= H + sizeof g_heap) { memcpy(out, g_heap + (a - H), n); return 1; }
    return 0;
}
static void put64(uint64_t a, uint64_t v) { memcpy(g_heap + (a - H), &v, 8); }
static void put32(uint64_t a, uint32_t v) { memcpy(g_heap + (a - H), &v, 4); }
static void put8(uint64_t a, uint8_t v) { g_heap[a - H] = v; }
static void putf(uint64_t a, float v) { memcpy(g_heap + (a - H), &v, 4); }
static void puts_(uint64_t a, const char *s) { memcpy(g_heap + (a - H), s, strlen(s) + 1); }
static void mk_screen(uint64_t scr, const char *name, uint8_t state, uint64_t root) {
    put64(scr, INV_MAIN + 0x3700000), put8(scr + INV_SCR_STATE, state);
    uint64_t lyt = scr + 0x400;
    put64(scr + INV_SCR_LAYOUT, lyt), put64(lyt + INV_LYT_ROOT, root), put64(lyt + INV_LYT_NAME, scr + 0x500), puts_(scr + 0x500, name);
    putf(lyt + INV_LYT_SIZE, 1920), putf(lyt + INV_LYT_SIZE + 4, 1080);
}
static void mk_pane(uint64_t p, uint64_t parent, const char *name, uint8_t flag, uint8_t alpha) {
    put64(p + INV_PANE_PARENT, parent), put8(p + INV_PANE_FLAG, flag), put8(p + INV_PANE_ALPHA, alpha), puts_(p + INV_PANE_NAME, name);
    put64(p + INV_PANE_CHILDREN, p + INV_PANE_CHILDREN);   // (no children yet: the head points at itself)
}
// children in this order: head -> c[0] -> c[1] ... -> head (links at child + 8)
static void mk_children(uint64_t p, const uint64_t *c, int n) {
    uint64_t at = p + INV_PANE_CHILDREN;
    for (int i = 0; i < n; i++) put64(at, c[i] + INV_PANE_LINK), at = c[i] + INV_PANE_LINK;
    put64(at, p + INV_PANE_CHILDREN);
}
static void test_layout(void) {
    InvPlace d = INV_PLACE_DEFAULT;
    CHECK(d.layer == 2 && d.l[0] == 556 && d.l[1] == 668 && d.l[2] == 1000 && d.l[3] == 914, "islayer 2 + TotK's panel rectangle (Pouch_00.bflyt P_Base_00)");
    const uint64_t SM = H, ARR = H + 0x100, S_BG = H + 0x1000, S_P = H + 0x2000, S_PC = H + 0x3000;
    const uint64_t ROOT = H + 0x8000, OTHER = H + 0x8400, SYS = H + 0x8800, INFO = H + 0x8c00, ST = H + 0x9000, BASE = H + 0x9400;
    g_smslot = SM;
    put64(SM, INV_MAIN + 0x3600000), put32(SM + INV_SM_COUNT, 3), put64(SM + INV_SM_SCREENS, ARR);
    put64(ARR, S_PC), put64(ARR + 8, S_BG), put64(ARR + 16, S_P);   // (a closed Pouch_00 first: skipped)
    mk_screen(S_PC, "Pouch_00", 1, H + 0xa000), mk_screen(S_BG, "PauseMenuBG_00", 2, H + 0xa400), mk_screen(S_P, "Pouch_00", 2, ROOT);
    mk_pane(ROOT, 0, "RootPane", 1, 255), mk_pane(OTHER, ROOT, "Pa_SlideList_00", 1, 255), mk_pane(SYS, ROOT, "N_InOutSystem_00", 1, 255);
    mk_pane(INFO, SYS, "N_Info_00", 1, 255), mk_pane(ST, INFO, "N_State_01", 1, 255), mk_pane(BASE, ST, "P_Base_00", 1, 180);
    uint64_t rc[2] = {OTHER, SYS}, sc[1] = {INFO}, ic[1] = {ST}, tc[1] = {BASE};
    mk_children(ROOT, rc, 2), mk_children(SYS, sc, 1), mk_children(INFO, ic, 1), mk_children(ST, tc, 1);

    uint64_t root = 0, lyt = inv_screen_layout(fake_rd, "Pouch_00", &root);
    CHECK(lyt == S_P + 0x400 && root == ROOT, "the OPENED Pouch_00's layout + root (%llx %llx)", (unsigned long long)lyt, (unsigned long long)root);
    CHECK(!inv_screen_layout(fake_rd, "Pouch_0", NULL) && !inv_screen_layout(fake_rd, "Title_00", NULL), "a name must match whole");
    CHECK(inv_pane_child(fake_rd, ROOT, "N_InOutSystem_00") == SYS, "N_InOutSystem_00 = the 2nd child of the root");
    CHECK(inv_pane_child(fake_rd, SYS, "N_Info_00") == INFO, "N_Info_00 under it");
    CHECK(inv_pane_child(fake_rd, ST, "P_Base_00") == BASE, "P_Base_00 under N_State_01");
    CHECK(!inv_pane_child(fake_rd, ROOT, "N_Info_00"), "direct children only (no deep walk)");
    CHECK(!inv_pane_child(fake_rd, BASE, "N_Info_00"), "an empty list: none");
    put64(SYS + INV_PANE_PARENT, OTHER);
    CHECK(!inv_pane_child(fake_rd, ROOT, "N_InOutSystem_00"), "a child whose parent is not the pane: the walk stops");
    put64(SYS + INV_PANE_PARENT, ROOT);
    uint8_t f = 0, a = 0;
    CHECK(inv_pane_state(fake_rd, SYS, "N_InOutSystem_00", &f, &a) && f == 1 && a == 255, "flag + alpha read");
    CHECK(!inv_pane_state(fake_rd, SYS, "N_Info_00", &f, &a), "a cached pane with another name: refused");
    // the System tab: InSystem fades N_InOutSystem_00
    put8(SYS + INV_PANE_ALPHA, 0);
    CHECK(inv_pane_state(fake_rd, SYS, "N_InOutSystem_00", &f, &a) && inv_page_items(true, f, a) == 0, "alpha 0 = the System tab");
    CHECK(inv_page_items(true, 1, 128) == 1 && inv_page_items(true, 1, 127) == 0 && inv_page_items(true, 0, 255) == 0, "alpha >= 128 and visible");
    CHECK(inv_page_items(false, 1, 255) == -1, "no pane: unknown (draw as before)");
    g_rd_fail = 1;
    CHECK(!inv_screen_layout(fake_rd, "Pouch_00", &root) && !inv_pane_child(fake_rd, ROOT, "N_InOutSystem_00") &&
          !inv_pane_state(fake_rd, SYS, "N_InOutSystem_00", &f, &a), "unreadable: nothing found");
    g_rd_fail = 0;
    g_smslot = H + 0x20;   // (no game object there: no vtable in main)
    CHECK(!inv_screen_layout(fake_rd, "Pouch_00", &root), "the manager slot not a game object: none");
    g_smslot = SM;

    // islayer
    InvPlace p = INV_PLACE_DEFAULT;
    CHECK(inv_mask_on(&p, 1) && !inv_mask_on(&p, 0) && inv_mask_on(&p, -1), "islayer 2: shown / hidden / unknown = shown");
    p.layer = 1;
    CHECK(inv_mask_on(&p, 0), "islayer 1 (LoK): always");
    p.layer = 0;
    CHECK(!inv_mask_on(&p, 1), "islayer 0: never");
    p = INV_PLACE_DEFAULT, p.l[2] = p.l[0];
    CHECK(!inv_mask_on(&p, 1), "an empty rectangle: no mask");

    // (s334 tinvsora2) F1: the panel = N_Info_00 visible + N_State_01 visible, alpha >= 128
    CHECK(inv_panel_info(true, 1, true, 1, 255) == 1 && inv_panel_info(true, 1, true, 1, 128) == 1, "F1 shown");
    CHECK(inv_panel_info(true, 1, true, 1, 127) == 0 && inv_panel_info(true, 1, true, 0, 255) == 0, "F1 N_State_01 faded / hidden: not shown");
    CHECK(inv_panel_info(true, 0, true, 1, 255) == 0 && inv_panel_info(false, 1, true, 1, 255) == -1, "F1 N_Info_00 hidden / not read");
    CHECK(inv_panel_info(true, 1, false, 0, 0) == 1, "F1 N_State_01 not read: N_Info_00 alone (s333)");
    // F2: the live box as the mask
    int bx[4], cl[4], r[4];
    int b16[4] = {556, 668, 1001, 914}, b1610[4] = {556, 651, 1001, 873}, wide[4] = {-200, 668, 1500, 914}, flat[4] = {556, 668, 1001, 672};
    CHECK(inv_box_sane(b16, bx) && bx[2] == 1000 && bx[0] == 556, "F2 TotK's own box: sane, 1001 clamped to 1000");
    CHECK(inv_box_sane(b1610, cl) && cl[1] == 651 && cl[3] == 873, "F2 16:10 box sane");
    CHECK(!inv_box_sane(wide, r) && !inv_box_sane(flat, r), "F2 off the picture / too thin: not sane");
    p = INV_PLACE_DEFAULT;
    CHECK(inv_mask_rect(&p, 1, cl, r) && r[1] == 651 && r[3] == 914, "F2 islbox 1: the live box, its bottom kept at isl3 914 (%d)", r[3]);
    int low[4] = {556, 700, 1000, 960};
    CHECK(inv_mask_rect(&p, 1, low, r) && r[1] == 700 && r[3] == 960, "F2 a box lower than isl3: its own bottom");
    CHECK(inv_mask_rect(&p, 1, NULL, r) && r[1] == 668, "F2 no box: the isl numbers");
    p.lbox = 0;
    CHECK(inv_mask_rect(&p, 1, cl, r) && r[1] == 668, "F2 islbox 0: the isl numbers");
    p = INV_PLACE_DEFAULT;
    CHECK(!inv_mask_rect(&p, 0, cl, r), "F2 islayer 2 + panel hidden: no mask with the box either");
    // F3: the layout reads only when a key needs them
    CHECK(inv_layout_needed(&p, 1, 0) && inv_layout_needed(&p, 0, 0), "F3 isreq / islayer 2: reads");
    p.layer = 0;
    CHECK(!inv_layout_needed(&p, 0, 0) && inv_layout_needed(&p, 0, 2), "F3 keys 0: none; the TEST AID: reads");

    // the live panel box (the log line) for TotK's own numbers
    float sz[2] = {854, 266}, m[12] = {1, 0, 0, 534, 0, 1, 0, -314, 0, 0, 1, 0};
    int b[4];
    inv_box_frac(sz, m, 0, 1920, 1080, b);
    CHECK(b[0] == 556 && b[1] == 668 && b[2] == 1001 && b[3] == 914, "P_Base_00 -> %d %d %d %d", b[0], b[1], b[2], b[3]);
    inv_box_frac(sz, m, 1 | 4, 0, 0, b);   // left / top origin: the translation is the top-left corner (and 0 size = 1920x1080)
    CHECK(b[0] == 778 && b[1] == 791, "left/top origin: %d %d", b[0], b[1]);
    float m2[12] = {0.5f, 0, 0, 0, 0, 0.5f, 0, 0, 0, 0, 1, 0};
    inv_box_frac(sz, m2, 0, 1920, 1080, b);
    CHECK(b[2] - b[0] == 222 && b[3] - b[1] == 124, "the global scale counts: %d x %d", b[2] - b[0], b[3] - b[1]);

    char nm[16];
    CHECK(inv_pouch_name("PauseMenuBG_00 Pouch_00 BoxCursor_00", nm, sizeof nm) && !strcmp(nm, "Pouch_00"), "Pouch_00 from the list");
    CHECK(!inv_pouch_name("PauseMenuBG_00", nm, sizeof nm) && !inv_pouch_name(NULL, nm, sizeof nm), "no Pouch");
    CHECK(!inv_pouch_name("Pouch_00000000000000000", nm, sizeof nm), "too long for out: none");
}

int main(void) {
    // ---- defaults: new keys start OFF (skill rule), LoK's numbers otherwise
    CHECK(INVSORA_DEFAULT == 3, "invsora default 3 = LoK (s321 lab PASS)");
    CHECK(PADHIP_DEFAULT == 0, "padhip default 0 (LoK 1; not seen drawn in s321)");
    CHECK(PAD_CFG_DEFAULT.snap == 2 && PAD_CFG_DEFAULT.bone == 39, "LoK shsnap 2 on bone 39");
    CHECK(PAD_CFG_DEFAULT.off[0] == 26 && PAD_CFG_DEFAULT.off[1] == -4 && PAD_CFG_DEFAULT.off[2] == -8, "LoK s113 left hip 26 -4 -8 cm");
    CHECK(PAD_CFG_DEFAULT.hand == 1 && PAD_CFG_DEFAULT.hr == 50 && PAD_CFG_DEFAULT.wr == 75, "LoK shhand 1, shhr 50, shwr 75");

    // ---- the inventory screen
    CHECK(inv_pouch_open("AttentionLockOn_00 PauseMenuBG_00 Pouch_00 BoxCursor_00"), "Pouch_00 in the middle");
    CHECK(inv_pouch_open("Pouch_01"), "Pouch_01 alone");
    CHECK(!inv_pouch_open("PauseMenuBG_00 MapPouchX_00 Location_00"), "Pouch_ only at a name's start");
    CHECK(!inv_pouch_open("") && !inv_pouch_open(NULL), "nothing open");

    // ---- the idle clock (LoK mw_clock)
    CHECK(inv_clock(5, 1, 0) == 0, "a 1-frame motion stands still");
    CHECK(near(inv_clock(10, 60, 0), 10, 1e-4), "before the end: the frame itself");
    CHECK(near(inv_clock(70, 60, 0), 10, 1e-4), "loops from 0");
    CHECK(near(inv_clock(70, 60, 20), 30, 1e-4), "loops from the loop frame (20 + (70-20) mod 40)");
    CHECK(near(inv_clock(70, 60, 59.5f), 10, 1e-4), "a loop frame past frames-1 = loop from 0");

    // ---- the screen camera: Sora's feet land at (x, y) of the picture, his height = h %
    InvPlace pl = INV_PLACE_DEFAULT;
    double eye[3], tg[3], fx, fy, hx, hy;
    float fov, feet[3];
    inv_screen_cam(&pl, eye, tg, &fov, feet);
    CHECK(near(fov, 30 * 3.14159265 / 180, 1e-5) && eye[0] == 0 && tg[2] == 0 && near(eye[1], tg[1], 1e-9), "LoK camera: fovy 30, level, down -z");
    proj(eye, fov, feet, &fx, &fy);
    CHECK(near(fx, pl.x / 1000.0, 1e-3) && near(fy, pl.y / 1000.0, 1e-3), "feet at isx/isy: %.4f %.4f", fx, fy);
    float head[3] = {feet[0], feet[1] + 1.65f, feet[2]};
    proj(eye, fov, head, &hx, &hy);
    CHECK(near(fy - hy, pl.h / 100.0, 1e-3), "165 cm = iss %% of the picture: %.4f", fy - hy);
    pl.h = 1;
    inv_screen_cam(&pl, eye, tg, &fov, feet);
    proj(eye, fov, feet, &fx, &fy);
    head[0] = feet[0], head[1] = feet[1] + 1.65f, head[2] = feet[2];
    proj(eye, fov, head, &hx, &hy);
    CHECK(near(fy - hy, 0.10, 1e-3), "iss clamped to 10 %%");

    // ---- facing
    pl = INV_PLACE_DEFAULT;
    CHECK(near(inv_face(&pl, false, 0, 90), -15 * 3.14159265 / 180, 1e-6), "no preview yaw: isface only");
    CHECK(near(inv_face(&pl, true, 10, 40), 15 * 3.14159265 / 180, 1e-5), "isyaw 1: + the preview's turn (30)");
    CHECK(near(inv_face(&pl, true, 170, -170), 5 * 3.14159265 / 180, 1e-5), "the turn wraps (+20 across 180)");
    pl.yaw = 0;
    CHECK(near(inv_face(&pl, true, 10, 40), -15 * 3.14159265 / 180, 1e-6), "isyaw 0: the turn ignored");
    float id[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}, r90[12] = {0, 0, 1, 0, 0, 1, 0, 0, -1, 0, 0, 0}, flat[12] = {1, 0, 0, 0, 0, 0, 1, 0, 0, -1, 0, 0};
    float d = 99;
    CHECK(inv_mtx_yaw(id, &d) && near(d, 0, 1e-4), "identity yaw 0");
    CHECK(inv_mtx_yaw(r90, &d) && near(d, 90, 1e-4), "forward +x = yaw 90: %.3f", d);
    CHECK(!inv_mtx_yaw(flat, &d), "forward straight up/down: no yaw");

    // ---- the Pad: shown (LoK sh_tick)
    PadCfg c = PAD_CFG_DEFAULT;
    c.mode = 0;
    CHECK(!pad_show(&c, true, PAD_HAND), "mode 0: never");
    c.mode = 1;
    CHECK(!pad_show(&c, false, PAD_HIP) && pad_show(&c, true, PAD_HIP) && pad_show(&c, false, PAD_HAND) && pad_show(&c, false, PAD_WORLD),
          "mode 1: events + out of the hip");
    c.mode = 2;
    CHECK(pad_show(&c, false, PAD_HIP), "mode 2: always");

    // ---- the Pad: Link's frame (x = his left, z forward)
    float rel[3], ft[3] = {10, 5, -3};
    float p1[3] = {10, 6, -2};   // 1 m up, 1 m along +z
    pad_to_link(p1, ft, 0, rel);
    CHECK(near(rel[0], 0, 1e-5) && near(rel[1], 1, 1e-5) && near(rel[2], 1, 1e-5), "yaw 0: +z = forward");
    pad_to_link(p1, ft, 3.14159265f / 2, rel);   // facing +x: the +z point is on his left? (x = c*dx - s*dz = -1)
    CHECK(near(rel[0], -1, 1e-5) && near(rel[2], 0, 1e-5), "yaw 90: +z is x -1 (%.3f %.3f)", rel[0], rel[2]);
    float p2[3] = {11, 5, -3};
    pad_to_link(p2, ft, 3.14159265f / 2, rel);
    CHECK(near(rel[2], 1, 1e-5) && near(rel[0], 0, 1e-5), "yaw 90: +x is forward");

    // ---- the Pad: hip / hand / world with the dwell
    c = PAD_CFG_DEFAULT;
    CHECK(pad_state(&c, PAD_HIP, 5, 2.0f) == PAD_HIP, "inside the dwell: no change");
    CHECK(pad_state(&c, PAD_HIP, 21, 0.3f) == PAD_HIP, "30 cm: the hip");
    CHECK(pad_state(&c, PAD_HIP, 21, 0.6f) == PAD_HAND, "60 cm: a hand");
    CHECK(pad_state(&c, PAD_HIP, 21, 0.9f) == PAD_WORLD, "90 cm: the world");
    CHECK(pad_state(&c, PAD_WORLD, 21, 0.1f) == PAD_HIP, "world -> back on the hip (LoK s112)");
    CHECK(pad_state(&c, PAD_HAND, 21, 0.1f) == PAD_HIP, "hand -> hip");
    c.wr = 20;
    CHECK(pad_state(&c, PAD_HIP, 21, 0.6f) == PAD_WORLD, "shwr below shhr = shhr");
    c = PAD_CFG_DEFAULT, c.hand = 0;
    CHECK(pad_state(&c, PAD_WORLD, 0, 2.0f) == PAD_HIP, "shhand 0: always the hip");
    CHECK(!strcmp(pad_state_name(PAD_HAND), "hand"), "names");

    test_layout();
    printf("invsora_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
