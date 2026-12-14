// Host test of tools/sora/driver/sora_totk_netwarp_core.h (s328 twarp: the warp to a friend's pure parts), no game.
// Build + run: sh tools/sora/driver/netwarp_test.sh
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "sora_warp_core.h"   // (LoK: NWF_* through the run's names; the core stands alone too)
#include "sora_totk_netwarp_core.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// (s334 review334i) true when <dir>/<file> holds <text> (a missing file = false: the pin FAILs, never skips)
static bool src_has(const char *dir, const char *file, const char *text) {
    char p[768];
    snprintf(p, sizeof p, "%s/%s", dir, file);
    FILE *f = fopen(p, "rb");
    if (!f) { printf("netwarp_test: cannot read %s\n", p); return false; }
    static char b[1 << 20];
    size_t n = fread(b, 1, sizeof b - 1, f);
    fclose(f);
    b[n] = 0;
    return strstr(b, text) != NULL;
}

// ---- (s334 twarpban) twb_read on a fake guest memory: the chain main+0x3add238 -> gm -> sc -> comp 0x2f -> flags
#define FM_MAIN 0x7000000000ull
#define FM_GM 0x10000000ull
#define FM_SC 0x10001000ull
#define FM_ARR 0x10002000ull
#define FM_GS 0x10003000ull
static uint64_t fm_holder, fm_gm_sc, fm_arr_p, fm_slot, fm_vt;
static uint32_t fm_count, fm_id, fm_reads;
static uint16_t fm_flags;
static int fm_rd(uint64_t a, void *out, uint32_t n) {
    fm_reads++;
    const void *p = NULL;
    uint32_t len = 0;
    if (a == FM_MAIN + TWB_SCENE_HOLDER) p = &fm_holder, len = 8;
    else if (a == FM_GM + TWB_GM_SCENE) p = &fm_gm_sc, len = 8;
    else if (a == FM_SC + 0x50) p = &fm_count, len = 4;
    else if (a == FM_SC + 0x58) p = &fm_arr_p, len = 8;
    else if (a == FM_ARR + 8 * TWB_COMP) p = &fm_slot, len = 8;
    else if (a == FM_GS) p = &fm_vt, len = 8;
    else if (a == FM_GS + TWB_FLAGS) p = &fm_flags, len = 2;
    else if (a == FM_GS + TWB_ID) p = &fm_id, len = 4;
    if (!p || n != len) return 0;   // (unreadable / a wrong size = not copied)
    memcpy(out, p, n);
    return 1;
}
static void fm_reset(void) {
    fm_holder = FM_GM, fm_gm_sc = FM_SC, fm_count = 0x40, fm_arr_p = FM_ARR, fm_slot = FM_GS, fm_vt = FM_MAIN + TWB_VTABLE;
    fm_flags = 0, fm_id = 0x1234, fm_reads = 0;
}
static void test_twb(void) {
    bool ban = true;
    uint16_t f = 9;
    uint32_t id = 9;
    fm_reset();
    CHECK(twb_read(fm_rd, FM_MAIN, &ban, &f, &id) == TWB_READ && !ban && f == 0 && id == 0x1234, "twb: free play = read, no ban");
    fm_reset(), fm_flags = 0x0004;
    CHECK(twb_read(fm_rd, FM_MAIN, &ban, &f, &id) == TWB_READ && ban && f == 4, "twb: bit 2 = ban");
    fm_reset(), fm_flags = 0xfffb;   // every other bit set
    CHECK(twb_read(fm_rd, FM_MAIN, &ban, &f, &id) == TWB_READ && !ban, "twb: only bit 2 counts");
    fm_reset(), fm_flags = 4, fm_vt = FM_MAIN + 0x36d8f38ull;   // (the WarpMgr's vtable: another type)
    CHECK(twb_read(fm_rd, FM_MAIN, &ban, &f, &id) == TWB_NONE && !ban, "twb: another type = not read = allowed");
    fm_reset(), fm_flags = 4, fm_count = 0x2f;
    CHECK(twb_read(fm_rd, FM_MAIN, &ban, &f, &id) == TWB_NONE && !ban, "twb: count <= 0x2f = no component = allowed");
    fm_reset(), fm_flags = 4, fm_slot = 0;
    CHECK(twb_read(fm_rd, FM_MAIN, &ban, &f, &id) == TWB_NONE && !ban, "twb: empty slot = allowed");
    fm_reset(), fm_flags = 4, fm_slot = FM_GS + 2;
    CHECK(twb_read(fm_rd, FM_MAIN, &ban, &f, &id) == TWB_NONE && !ban, "twb: misaligned object = not read");
    fm_reset(), fm_flags = 4, fm_holder = 0;
    CHECK(twb_read(fm_rd, FM_MAIN, &ban, &f, &id) == TWB_NONE && !ban, "twb: no scene holder (title / load) = allowed");
    fm_reset(), fm_flags = 4, fm_gm_sc = 0x20000000ull;   // (unreadable scene)
    CHECK(twb_read(fm_rd, FM_MAIN, &ban, &f, &id) == TWB_NONE && !ban, "twb: unreadable = allowed");
    fm_reset(), fm_flags = 4;
    CHECK(twb_read(NULL, FM_MAIN, &ban, &f, &id) == TWB_NONE && !ban && fm_reads == 0, "twb: no sora_totk_mem_read = nothing read");
    CHECK(twb_test_on("1") && !twb_test_on(NULL) && !twb_test_on("") && !twb_test_on("0") && !twb_test_on("2"), "test aid: only \"1\"");
}

int main(int argc, char **argv) {
    // ---- (s334 tcoopflip4) the compiled default: ON (LoK's own default), TOTK_SORA_NET_WARP=0 = off
    CHECK(TWP_DEFAULT == 1, "TOTK_SORA_NET_WARP default 1 (s334 flip after the warp labs)");
    CHECK(twp_on_from(NULL) == TWP_DEFAULT && twp_on_from("") == TWP_DEFAULT, "warp: unset / empty = the default");
    CHECK(twp_on_from("0") == 0 && twp_on_from("1") == 1, "warp: 0 = off (the driver before s328), 1 = on");

    // ---- range: TotK's sky islands + Depths are in, BotW's 1800 cap is not used
    float sky[3] = {-1000, 2600, -800}, depths[3] = {500, -1200, 300}, far_x[3] = {7000, 100, 0}, zero[3] = {0, 0, 0}, nan3[3] = {NAN, 0, 0};
    CHECK(twp_pos_ok(sky), "a sky island (y 2600) is in");
    CHECK(twp_pos_ok(depths), "the Depths (y -1200) are in");
    CHECK(!twp_pos_ok(far_x), "x 7000 out");
    CHECK(!twp_pos_ok(zero), "0,0,0 = never set");
    CHECK(!twp_pos_ok(nan3), "NaN out");
    CHECK(!twp_pos_ok(NULL), "NULL out");

    // ---- choose: LoK wsp_choose's order (his live feet on the ground, else the safe spot), MainField only, no -180
    float live[3] = {100, 50, 200}, save[3] = {90, 40, 190}, pos[3], deg = 0;
    CHECK(twp_choose(1 | 2 | 4, live, 30, save, 10, pos, &deg) == TWP_LIVE && pos[0] == 100 && deg == 30, "ground + MainField = his feet, his facing as it is");
    CHECK(twp_choose(2 | 4, live, 30, save, 10, pos, &deg) == TWP_SAFE && pos[0] == 90 && deg == 10, "in the air = his safe spot");
    CHECK(twp_choose(1 | 2, live, 30, save, 10, pos, &deg) == TWP_NONE, "not on MainField = none");
    CHECK(twp_choose(4, live, 30, save, 10, pos, &deg) == TWP_NONE, "no ground, no safe = none");
    CHECK(twp_choose(1 | 2 | 4, zero, 30, save, 10, pos, &deg) == TWP_SAFE, "a bad live spot falls back to the safe one");
    CHECK(twp_choose(1 | 4, zero, 30, save, 10, pos, &deg) == TWP_NONE, "a bad live spot, no safe = none");
    CHECK(twp_choose(0, live, 30, save, 10, pos, &deg) == TWP_NONE, "LoK's no-hook answer (flags 0) = refused");

    // ---- degrees -> radians, [-pi, pi)
    CHECK(fabsf(twp_rad(0)) < 1e-6f, "0 deg = 0");
    CHECK(fabsf(twp_rad(90) - 1.5707963f) < 1e-5f, "90 deg");
    CHECK(fabsf(twp_rad(-90) + 1.5707963f) < 1e-5f, "-90 deg");
    CHECK(fabsf(twp_rad(270) + 1.5707963f) < 1e-5f, "270 = -90");
    CHECK(fabsf(twp_rad(180) + 3.1415927f) < 1e-5f, "180 = -pi");
    CHECK(fabsf(twp_rad(-540) + 3.1415927f) < 1e-5f, "-540 = -pi");
    CHECK(twp_rad(NAN) == 0, "NaN = 0");

    // ---- the safe spot: only on the ground, kept in the air
    float safe[3] = {0}, sd = 0;
    bool have = false;
    twp_safe_step(false, true, live, 45, safe, &sd, &have);
    CHECK(!have, "in the air: nothing yet");
    twp_safe_step(true, true, live, 45, safe, &sd, &have);
    CHECK(have && safe[1] == 50 && sd == 45, "on the ground: kept");
    twp_safe_step(false, true, sky, 10, safe, &sd, &have);
    CHECK(safe[1] == 50 && sd == 45, "in the air again: the old one stays");
    twp_safe_step(true, true, zero, 10, safe, &sd, &have);
    CHECK(safe[1] == 50, "a bad spot is never kept");
    // (s334 review334i W1) MainField only: a shrine / temple scene (or "" = not known) forgets it, on the ground or not
    twp_safe_step(true, false, sky, 10, safe, &sd, &have);
    CHECK(!have, "W1: on the ground in a shrine: the MainField spot is forgotten");
    CHECK(safe[1] == 50, "W1: and the shrine's own coordinates are never kept");
    twp_safe_step(false, true, live, 45, safe, &sd, &have);
    CHECK(!have, "W1: back on MainField in the air: still none");
    twp_safe_step(true, true, live, 45, safe, &sd, &have);
    CHECK(have && safe[1] == 50, "W1: back on MainField on the ground: a new spot");
    have = true;
    twp_safe_step(false, false, sky, 10, safe, &sd, &have);
    CHECK(!have, "W1: in the air off MainField: forgotten too");
    // (W1) a load = keep false too (his fast travel): the spot he leaves is forgotten; his new one comes with his next ground update
    twp_safe_step(true, true, live, 45, safe, &sd, &have);
    twp_safe_step(false, false, live, 45, safe, &sd, &have);
    CHECK(!have, "W1: a load forgets the spot he is leaving");
    twp_safe_step(true, true, sky, 20, safe, &sd, &have);
    CHECK(have && safe[1] == 2600 && sd == 20, "W1: after the load, on the ground: the new spot");
    // (s334 review334i W1) the answer's NWF_SAVE: never in a load (LoK warp_spot_fill `!g_loading`)
    CHECK(twp_save_give(true, false), "W1: a safe spot, no load = given");
    CHECK(!twp_save_give(true, true), "W1: a safe spot during a load (his fast travel) = NOT given");
    CHECK(!twp_save_give(false, false) && !twp_save_give(false, true), "W1: no safe spot = not given");
    // the whole answer while he loads: no ground (twp_ground), no save -> the asker is refused, never sent to the old spot
    CHECK(twp_choose(4 | (twp_save_give(true, true) ? 2 : 0), live, 30, save, 10, pos, &deg) == TWP_NONE, "W1: MainField + loading = refused");
    // (s334 review334i W3) the Warp to Friend row: the key on and the exe export
    CHECK(twp_row_on(1, true), "W3: key on + export = row shown");
    CHECK(!twp_row_on(1, false), "W3: key on, an old exe (no sora_totk_warp_to) = row hidden");
    CHECK(!twp_row_on(0, true) && !twp_row_on(0, false), "W3: key off = row hidden");

    // ---- the gate, in its order
    TwgIn g = {.export_ok = true, .ready = true, .life_ok = true, .life = 12, .para_ok = true, .para = true};
    CHECK(twg_gate(&g) == TWG_OK, "all fine = allowed");
    TwgIn t = g; t.export_ok = false;
    CHECK(twg_gate(&t) == TWG_NO_EXPORT, "no export first");
    t = g, t.event = true, t.ready = false;
    CHECK(twg_gate(&t) == TWG_EVENT, "an event before not-ready");
    t = g, t.loading = true;
    CHECK(twg_gate(&t) == TWG_LOADING, "a load");
    t = g, t.screen = true;
    CHECK(twg_gate(&t) == TWG_SCREEN, "a menu");
    t = g, t.ready = false;
    CHECK(twg_gate(&t) == TWG_NOT_READY, "the managers not ready");
    t = g, t.life_ok = false;
    CHECK(twg_gate(&t) == TWG_LIFE_UNKNOWN, "life not readable");
    t = g, t.life = 0;
    CHECK(twg_gate(&t) == TWG_DEAD, "dead");
    t = g, t.para = false;
    CHECK(twg_gate(&t) == TWG_PROLOGUE, "no paraglider = the prologue rule");
    t = g, t.para_ok = false;
    CHECK(twg_gate(&t) == TWG_PROLOGUE, "paraglider not read = refused too");
    CHECK(twg_gate(NULL) == TWG_NO_EXPORT, "NULL");
    for (int i = 0; i < TWG_N; i++) CHECK(TWG_WHY[i] && TWG_WHY[i][0], "reason %d has words", i);
    // (s334 twarpban) TotK's own travel ban = LoK's WG_PROHIBITED: right after the export, before the event (LoK's order)
    t = g, t.ban = true;
    CHECK(twg_gate(&t) == TWG_PROHIBITED, "ban: refused");
    t = g, t.ban = true, t.event = true, t.loading = true, t.ready = false, t.para = false;
    CHECK(twg_gate(&t) == TWG_PROHIBITED, "ban before event / load / ready / prologue (LoK order)");
    t = g, t.ban = true, t.export_ok = false;
    CHECK(twg_gate(&t) == TWG_NO_EXPORT, "no export still first");
    CHECK(TWG_PROHIBITED == 9 && TWG_PROLOGUE == 8 && TWG_N == 10, "older reasons keep their numbers");
    CHECK(strstr(TWG_WHY[TWG_PROHIBITED], "travel") != NULL, "ban reason names travel");
    test_twb();

    // ---- test aids
    int slot = 0;
    float secs = 0, to[3], d = 0;
    CHECK(twp_parse_test("2", &slot, &secs) && slot == 2 && secs == 20, "slot, default 20 s");
    CHECK(twp_parse_test("1@45", &slot, &secs) && slot == 1 && secs == 45, "slot@secs");
    CHECK(!twp_parse_test("4", &slot, &secs), "slot 4 refused (3 friends at most)");
    CHECK(!twp_parse_test("0", &slot, &secs), "slot 0 refused");
    CHECK(!twp_parse_test("", &slot, &secs) && !twp_parse_test(NULL, &slot, &secs), "empty / NULL = none");
    CHECK(!twp_parse_test("1@9999", &slot, &secs), "a wait over 600 s refused");
    CHECK(twp_parse_to("-1000.5,2600,-800,90@30", to, &d, &secs) && to[0] == -1000.5f && to[1] == 2600 && d == 90 && secs == 30, "x,y,z,deg@secs");
    CHECK(twp_parse_to("100,50,200", to, &d, &secs) && d == 0 && secs == 20, "x,y,z: deg 0, 20 s");
    CHECK(!twp_parse_to("100,50", to, &d, &secs), "two numbers refused");
    CHECK(!twp_parse_to("9000,50,0", to, &d, &secs), "out of range refused");
    CHECK(!twp_parse_to("0,0,0", to, &d, &secs), "0,0,0 refused");

    // ---- (s334 review334i) the call sites use the rules above (a source pin: these lines live in game-only headers)
    char dir[512];
    snprintf(dir, sizeof dir, "%s", argc > 1 ? argv[1] : __FILE__);
    if (argc <= 1) {
        char *e = strrchr(dir, '/'), *e2 = strrchr(dir, '\\');
        if (e2 > e) e = e2;
        if (e) *e = 0; else snprintf(dir, sizeof dir, ".");
    }
    CHECK(src_has(dir, "sora_totk_netwarp.h", "if (g_twp_on && (sora_totk_world_flags() & SORA_WORLD_LOADING)) TWP.have_safe = false;"), "L1 (334j): twp_present forgets the safe spot in a load before the WR_IDLE return");
    CHECK(src_has(dir, "sora_totk_netwarp.h", "if (twp_save_give(TWP.have_safe, (sora_totk_world_flags() & SORA_WORLD_LOADING) != 0)) m->flags |= NWF_SAVE"), "W1: twp_spot_fill gives NWF_SAVE through twp_save_give(.., the real load: LoK g_loading, a paused menu still answers)");
    CHECK(src_has(dir, "sora_totk_netwarp.h", "    twp_safe_step(world && twp_ground(), !strcmp(NET.area, \"MainField\") && !(wf & 2),"), "W1: twp_tick steps the safe spot every frame with the MainField + load test");
    CHECK(src_has(dir, "sora_totk_netdbg.h", "g_tc_dbc_warp = twp_row_on(g_twp_on, TWP.warp_to != NULL);"), "W3: the row needs the export");
    CHECK(src_has(dir, "sora_totk_netdbg.h", "if (net_warp_slot_ok(k) && NET.slot[k].used && NET.slot[k].p.st == PEER_LIVE) {   // (review334i W4"), "W4: the DBCWARP aid tests the slot range first");

    printf("netwarp_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
