// Host test of sora_totk_netmm_core.h (s332 tminimap): TotK's minimap pane read on a FAKE screen + pane tree in host memory
// (a reader over an arena, like LoK runtime/test/mm_test.c's fake tree), and the camera forward.
// Checks: the AppMap_00 screen is found among others; the fixed path RootPane > N_InOut_00 > N_Cut_01 > P_MapCapture_00 with
// direct children only (Pa_Map_00's subtree is never entered: its panes are unreadable here); the cache (no walk on the 2nd call);
// a hidden pane on the chain / a closed screen -> mmp_factor 0; global alpha fades; a broken parent link / an unreadable pane =
// not found, no crash, retried at LoK's MMP_RETRY pace; a child list that never comes back to its head stops at 64.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "sora_totk_netmm_core.h"

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

#define BASE 0x10000000ull
#define ARENA (1u << 20)
static uint8_t mem[ARENA];
static uint64_t top = BASE + 0x100;
static uint64_t bad_lo, bad_hi;   // an unreadable range
static int reads;

static int rd(uint64_t a, void *out, uint32_t n) {
    reads++;
    if (a < BASE || a + n > BASE + ARENA) return 0;
    if (a < bad_hi && a + n > bad_lo) return 0;
    memcpy(out, mem + (a - BASE), n);
    return 1;
}
static uint64_t alloc(uint32_t n) { uint64_t a = top; top += (n + 15) & ~15u; return a; }
static void w64(uint64_t a, uint64_t v) { memcpy(mem + (a - BASE), &v, 8); }
static void w8(uint64_t a, uint8_t v) { mem[a - BASE] = v; }
#define VT 0x7000001000ull

static uint64_t pane(const char *name, uint64_t parent) {
    uint64_t p = alloc(0xd0);
    w64(p, VT);
    w64(p + TMM_PANE_PARENT, parent);
    w64(p + TMM_PANE_CHILDREN, p + TMM_PANE_CHILDREN);   // (empty list: head -> head)
    w8(p + TMM_PANE_FLAG, 1), w8(p + TMM_PANE_ALPHA, 255), w8(p + TMM_PANE_GALPHA, 255);
    strncpy((char *)mem + (p + TMM_PANE_NAME - BASE), name, 24);
    if (parent) {   // append: the last link's next -> this link -> head
        uint64_t head = parent + TMM_PANE_CHILDREN, link = head, next;
        while ((next = *(uint64_t *)(mem + (link - BASE))) != head) link = next;
        w64(link, p + TMM_PANE_LINK);
        w64(p + TMM_PANE_LINK, head);
    }
    return p;
}
static uint64_t screen(const char *lyt_name, uint64_t root) {
    uint64_t s = alloc(0x180), l = alloc(0x40), nm = alloc(32);
    w64(s, VT), w64(l, VT);
    w64(s + TMM_SCR_LAYOUT, l), w8(s + TMM_SCR_STATE, TMM_SCR_OPENED);
    w64(l + TMM_LYT_ROOT, root), w64(l + TMM_LYT_NAME, nm);
    strcpy((char *)mem + (nm - BASE), lyt_name);
    return s;
}

int main(void) {
    // the tree (appmap_panes.txt, trimmed): RootPane > N_InOut_00 > {N_Cut_00 > N_Capture_00 > Pa_Map_00, N_Cut_01 > {N_MiniMapLine_00,
    // P_MapCapture_00}}, N_InOut_01
    uint64_t root = pane("RootPane", 0), io = pane("N_InOut_00", root), c0 = pane("N_Cut_00", io), cap = pane("N_Capture_00", c0);
    uint64_t map = pane("Pa_Map_00", cap), c1 = pane("N_Cut_01", io);
    pane("N_MiniMapLine_00", c1);
    uint64_t pmc = pane("P_MapCapture_00", c1);
    pane("N_InOut_01", root);
    uint64_t other = screen("PlayerStatus_00", pane("RootPane", 0)), app = screen(TMM_SCREEN_NAME, root);
    uint64_t sm = alloc(0x20), arr = alloc(16);
    w64(sm, VT), w64(arr, other), w64(arr + 8, app);
    *(int32_t *)(mem + (sm + TMM_SM_COUNT - BASE)) = 2;
    w64(sm + TMM_SM_SCREENS, arr);
    uint64_t mgr_at = alloc(8);
    w64(mgr_at, sm);
    const uint64_t main_lo = mgr_at - TMM_SCREEN_MGR;   // (the fake sInstance)
    bad_lo = map + 0x10, bad_hi = map + 0xd0;            // Pa_Map_00's body unreadable: a walk into it would be seen as found = 0

    TmmCache c = {0};
    SoraMmPane o = {.size = sizeof o};
    int r = tmm_probe(rd, main_lo, &c, &o);
    CHECK(r == 1 && o.screen && o.draws && o.found && o.vis && o.chain_vis && o.depth == 3 && c.chain[3] == pmc,
          "found: r %d screen %d draws %d found %d chain %d depth %d", r, o.screen, o.draws, o.found, o.chain_vis, o.depth);
    CHECK(o.walked <= 6 && o.searches == 1 && c.scans == 1, "direct children only: walked %d, searches %d", o.walked, o.searches);
    CHECK(mmp_factor(1, &o, MMP_ALL) == 1, "shown = x1");
    reads = 0;
    r = tmm_probe(rd, main_lo, &c, &o);
    CHECK(r == 1 && o.walked == 0 && o.searches == 1 && c.scans == 1 && reads < 40, "cached: walked %d, %d reads", o.walked, reads);

    w8(c1 + TMM_PANE_FLAG, 0);
    r = tmm_probe(rd, main_lo, &c, &o);
    CHECK(r == 1 && !o.chain_vis && !strcmp(o.hidden_at, "N_Cut_01") && mmp_factor(1, &o, MMP_ALL) == 0, "N_Cut_01 hidden -> 0 (%s)", o.hidden_at);
    CHECK(mmp_factor(1, &o, MMP_ALL & ~MMP_PANE) == 1, "mask without PANE");
    w8(c1 + TMM_PANE_FLAG, 1);
    w8(pmc + TMM_PANE_GALPHA, 128);
    tmm_probe(rd, main_lo, &c, &o);
    CHECK(fabsf(mmp_factor(1, &o, MMP_ALL) - 128.0f / 255.0f) < 1e-4f, "global alpha fades");
    w8(pmc + TMM_PANE_GALPHA, 255);
    w8(app + TMM_SCR_STATE, 1);
    tmm_probe(rd, main_lo, &c, &o);
    CHECK(o.screen && !o.draws && mmp_factor(1, &o, MMP_ALL) == 0, "screen closed -> 0");
    w8(app + TMM_SCR_STATE, TMM_SCR_OPENED);

    // a broken parent link: not found, then LoK's retry pace (30 calls), no crash
    w64(pmc + TMM_PANE_PARENT, io);
    r = tmm_probe(rd, main_lo, &c, &o);
    CHECK(r == 0 && !o.found && o.searches == 2, "broken link: not found (r %d, searches %d)", r, o.searches);
    int n = 0;
    while (tmm_probe(rd, main_lo, &c, &o) == 0 && o.searches == 2 && n < 100) n++;
    CHECK(n == MMP_RETRY && o.searches == 3, "retry after %d calls (LoK MMP_RETRY %d)", n, MMP_RETRY);
    w64(pmc + TMM_PANE_PARENT, c1);
    n = 0;
    while (tmm_probe(rd, main_lo, &c, &o) == 0 && n < 100) n++;
    CHECK(o.found && n <= MMP_RETRY, "found again after %d calls", n);

    // an unreadable chain pane: not found, no crash; the screen array gone: screen 0
    bad_lo = c1 + 0x50, bad_hi = c1 + 0x60;
    r = tmm_probe(rd, main_lo, &c, &o);
    CHECK(r == 0 && !o.found, "an unreadable flag byte: not found");
    bad_lo = bad_hi = 0;
    TmmCache c2 = {0};
    SoraMmPane o2 = {.size = sizeof o2};
    w64(mgr_at, 0);
    CHECK(tmm_probe(rd, main_lo, &c2, &o2) == 0 && !o2.screen && mmp_factor(0, &o2, MMP_ALL) == 1, "no screen manager: unknown = as is");
    w64(mgr_at, sm);

    // a child list that never returns to its head: capped at 64
    uint64_t loop = pane("Loop", 0), a = pane("A", loop);
    w64(a + TMM_PANE_LINK, a + TMM_PANE_LINK);   // a -> a -> a ...
    int walked = 0;
    CHECK(tmm_child(rd, loop, "Nope", &walked) == 0 && walked == TMM_KIDS_MAX, "capped: walked %d", walked);

    // the camera forward
    double eye[3] = {0, 2, 0}, tg[3] = {3, 2, 4};
    float f[2] = {0, 0};
    bool have = false;
    CHECK(tmm_fwd(eye, tg, f, &have) && fabsf(f[0] - 0.6f) < 1e-5f && fabsf(f[1] - 0.8f) < 1e-5f, "unit flat forward %.3f %.3f", f[0], f[1]);
    double down[3] = {0.01, -3, 0.01};
    CHECK(tmm_fwd(eye, down, f, &have) && fabsf(f[0] - 0.6f) < 1e-5f, "straight down: the last one held");
    have = false;
    float g2[2] = {0, 0};
    CHECK(!tmm_fwd(eye, down, g2, &have), "straight down with none held: none");

    // (s334 tcoopflip3) the compiled defaults: mmicons + mmhide ON together (LoK's), and key 0 = the driver before
    CHECK(TMM_ICONS_DEFAULT == 1 && TMM_HIDE_DEFAULT == 1, "defaults: mmicons 1 + mmhide 1 (s334 flip, = LoK)");
    CHECK(!tmm_idle(TMM_ICONS_DEFAULT, false, false, false, false), "default keys: mm_tick runs (dots for a room's friends)");
    CHECK(tmm_idle(false, false, false, false, false), "mmicons=0 (no fake / probe / pin, nothing sent): idle = no exe call, no line (as before)");
    CHECK(!tmm_idle(false, false, false, false, true), "mmicons=0 after dots were sent: one more update takes them back");
    CHECK(!tmm_idle(false, true, false, false, false) && !tmm_idle(false, false, true, false, false) && !tmm_idle(false, false, false, true, false),
          "mmfake / mmprobe / the test pin each run it alone");
    // (s334 trcfix, review334c C3) mm_tick's gate with the room: default keys + no room = idle (no camera read, no line)
    CHECK(tmm_idle(tmm_icons_live(TMM_ICONS_DEFAULT, false), false, false, false, false), "C3: mmicons 1 + no room (Solo, net off): idle, as single player");
    CHECK(!tmm_idle(tmm_icons_live(TMM_ICONS_DEFAULT, true), false, false, false, false), "C3: mmicons 1 + a room: runs");
    CHECK(!tmm_idle(tmm_icons_live(TMM_ICONS_DEFAULT, false), false, false, false, true), "C3: the room ended after dots were sent: one more update takes them back");
    CHECK(!tmm_idle(tmm_icons_live(false, true), true, false, false, false), "C3: mmfake still runs with mmicons 0");
    // (s334 trcfix, review334c C4) the pane probe for dots: not once the exe is known to lack sora_hud_minimap
    CHECK(tmm_probe_dots(true, false, false), "C4: not tried yet: probe (as before)");
    CHECK(tmm_probe_dots(true, true, true), "C4: the exe draws dots: probe");
    CHECK(!tmm_probe_dots(true, true, false), "C4: tried, no sora_hud_minimap in this exe: no probe");
    CHECK(!tmm_probe_dots(false, false, true), "C4: no dots possible: no probe (as before)");

    printf("%s: %d checks, %d failed\n", fails ? "FAIL" : "PASS", checks, fails);
    return fails != 0;
}
