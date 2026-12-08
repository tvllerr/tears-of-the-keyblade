// Sora in TotK: TotK's own hearts and stamina wheel hidden while KH2's HUD (runtime/sora_hud_win.c) shows, so the screen
// does not show two life gauges. Everything else of TotK's HUD stays: the button prompts (CtrlGuide_00), the minimap,
// the Purah Pad, the menus, the enemy gauges.
//
// How (per screen, no game code called): TotK 1.4.3's UI is eui screens over nn::ui2d layouts. Each present
// (gfx_present.c present_image calls sora_tkhud_tick) finds the named screens in eui::ScreenMgr's screen array and
// clears the visible bit of their layout's ROOT pane while KH2's gauge drew within the last 250 ms (or 4 presents);
// nn::ui2d draws no pane under an invisible root. When the gauge stops (TOTK_SORA_HUD=0, the driver's feed 0, the pause menu / inventory
// / map / a load: the driver's player update stops, so the KH2 gauge goes stale) or the key goes off, the bit is set
// again on exactly the panes this file cleared.
// Field offsets (VERIFIED in 1.4.3 by runtime/menu_cursor.c and runtime/sora_world_win.c, both live):
//   eui::ScreenMgr::sInstance main+0x3acf960: screen count s32 +0x8, screen pointers +0x10;
//   eui::Screen: nn::ui2d::Layout* +0x28, state byte +0x16e (2 = open);
//   nn::ui2d::Layout: root pane +0x18, name (char*) +0x30;  nn::ui2d::Pane: flag byte +0x58 (bit 0 = visible).
// Screen names: PlayerStatus_00 = the hearts (top left), PlayerStatus3D_00 = the stamina wheel beside Link (s319 shots,
// D:/SoraBotW/recon/s319/S319_HELPER_HIDEHUD.md).
//
//   TOTK_SORA_HIDE_TOTK_HUD (live: re-read when the settings change; default 1 since the s319 shots)
//       0 = off (TotK's HUD untouched: no write at all)
//       1 = hide the hearts + the stamina wheel while KH2's gauge shows (the s319 default)
//       2 = hide the hearts only (the default since s323: LoK keeps the stamina wheel, TKHUD_DEFAULT)
//       <Name_00,Name_00,...> = hide these screens (layout names; tests)
//   TOTK_SORA_HIDE_TOTK_HUD_LOG=1   log the open screens whenever the set changes (to find a screen's name)
//
// Threads: the present thread only (gfx_present.c's lock). The screens are the game's resident ones (built once at
// boot, VERIFIED: same pointers over a whole run); every pointer is still checked with mem_guest_readable and a vtable in
// main's image before each read, the screen array is walked again every 200 ms, and a cached root pane is used only
// while its screen still holds the same layout and the layout the same root. The flag bit is changed with an atomic
// and / or (never a whole-byte store), so a game write of the pane's other flag bits is not lost.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cfg.h"
#include "host.h"
#include "layout.h"
#include "platform/platform.h"
#include "sora_hud.h"

#define LOG(...) rt_logf(__VA_ARGS__)
#define SCREEN_MGR 0x3acf960ull   // eui::ScreenMgr::sInstance (runtime/menu_cursor.c SCREEN_MGR_V143)
enum { SM_COUNT = 0x8, SM_SCREENS = 0x10, SCR_LAYOUT = 0x28, SCR_STATE = 0x16e, SCR_OPENED = 2, LYT_ROOT = 0x18,
       LYT_NAME = 0x30, PANE_FLAG = 0x58, PANE_SIZE = 0x90 };
#define PANE_VISIBLE 1u
#define GAUGE_FRESH_NS 250000000ull   // KH2's gauge drawn within this: TotK's hidden (sora_hud_win.c STALE_NS)
#define GAUGE_FRESH_PRESENTS 4        // ... or within this many presents (a slow frame)
#define RESCAN_NS 200000000ull
// (s323 env, gap audit H2; user s322: "stamina wheel = SHOW like LoK") the compiled default of TOTK_SORA_HIDE_TOTK_HUD.
// Legend of Kairi keeps BotW's stamina wheel on screen with Link hidden (sw-a41 runtime/sora.c g_wheel 1, "set wheel":
// wheel_tick forces the stamina screen's +0x9e on) and hides only BotW's hearts (g_hearts_hide 1). Tears' mode 2 = hide
// TotK's hearts only, PlayerStatus3D_00 (the wheel) stays = LoK's look. "1" = the s319 default (hearts + wheel hidden).
#ifndef TKHUD_DEFAULT
#define TKHUD_DEFAULT "2"   // (s323 env: flipped after its FULL shot, the wheel beside Sora with KH2's HUD)
#endif

static int ok(uint64_t a, uint64_t n) { return a >= 0x10000 && a < (1ull << 47) && !(a & 7) && mem_guest_readable(a, n); }
static uint64_t q(uint64_t a) { return ok(a, 8) ? *(volatile const uint64_t *)(uintptr_t)a : 0; }
static int in_main(uint64_t v) { return v >= MOD_MAIN_BASE && v < MOD_MAIN_BASE + MOD_MAIN_SIZE; }
static int game_object(uint64_t p, uint64_t n) { return ok(p, n) && in_main(q(p)); }
static void name_of(uint64_t lyt, char *out, int n) {
    uint64_t s = q(lyt + LYT_NAME);
    int i = 0;
    for (; s && i < n - 1 && mem_guest_readable(s + (uint64_t)i, 1); i++) {
        char c = *(volatile const char *)(uintptr_t)(s + (uint64_t)i);
        if (c < 0x20 || c > 0x7e) break;
        out[i] = c;
    }
    out[i] = 0;
}

// ---- the key
#define MAX_NAMES 8
static struct { int mode; int n; char names[MAX_NAMES][40]; unsigned ver; int read; } K;
static void key_read(void) {
    unsigned v = cfg_version();
    if (K.read && v == K.ver) return;
    K.ver = v;
    const char *s = cfg_get("TOTK_SORA_HIDE_TOTK_HUD");
    if (!s || !*s) s = TKHUD_DEFAULT;   // (s319: 1 after its shots; s323 env: 2 = LoK's wheel, see TKHUD_DEFAULT)
    int mode = 0, n = 0;
    char names[MAX_NAMES][40];
    if (s && *s && strcmp(s, "0")) {
        if (!strcmp(s, "1") || !strcmp(s, "2")) {
            mode = s[0] - '0';
            strcpy(names[n++], "PlayerStatus_00");
            if (mode == 1) strcpy(names[n++], "PlayerStatus3D_00");
        } else {
            mode = 3;
            for (const char *p = s; *p && n < MAX_NAMES;) {
                size_t l = strcspn(p, ",; ");
                if (l && l < sizeof names[0]) memcpy(names[n], p, l), names[n][l] = 0, n++;
                p += l;
                p += strspn(p, ",; ");
            }
        }
    }
    int changed = !K.read || mode != K.mode || n != K.n || memcmp(names, K.names, sizeof names[0] * (size_t)n);
    K.read = 1;
    if (!changed) return;
    K.mode = mode, K.n = n;
    memcpy(K.names, names, sizeof names);
    char list[MAX_NAMES * 41] = "";
    for (int i = 0; i < n; i++) strcat(list, i ? "," : ""), strcat(list, names[i]);
    LOG("[sora-tkhud] TOTK_SORA_HIDE_TOTK_HUD=%s: %s\n", s ? s : "(unset)",
        mode ? list : "off (TotK's own HUD untouched)");
}

// ---- the screens
typedef struct { uint64_t scr, lyt, root; int hidden; } Slot;
static Slot g_slot[MAX_NAMES];
static uint64_t g_scan_at;
static struct { uint64_t hides, rehides, shows; } C;

static void scan(int log_open) {
    uint64_t sm = q(MOD_MAIN_BASE + SCREEN_MGR);
    if (!game_object(sm, SM_SCREENS + 8)) return;
    int32_t cnt = (int32_t)*(volatile const uint32_t *)(uintptr_t)(sm + SM_COUNT);
    uint64_t arr = q(sm + SM_SCREENS);
    if (cnt <= 0 || cnt > 1024 || !ok(arr, 8ull * (uint64_t)cnt)) return;
    static uint64_t open_hash;
    uint64_t h = 1469598103934665603ull;
    char open[1536];
    int at = 0;
    open[0] = 0;
    for (int32_t i = 0; i < cnt; i++) {
        uint64_t scr = q(arr + 8ull * (uint64_t)i);
        if (!game_object(scr, SCR_STATE + 1)) continue;
        uint64_t lyt = q(scr + SCR_LAYOUT);
        if (!game_object(lyt, LYT_NAME + 8)) continue;
        char nm[40];
        name_of(lyt, nm, sizeof nm);
        int opened = *(volatile const uint8_t *)(uintptr_t)(scr + SCR_STATE) == SCR_OPENED;
        if (log_open && opened) {
            for (const char *c = nm; *c; c++) h = (h ^ (uint8_t)*c) * 1099511628211ull;
            if (at < (int)sizeof open - 48) at += snprintf(open + at, sizeof open - (size_t)at, "%s%s", at ? " " : "", nm);
        }
        for (int k = 0; k < K.n; k++) {
            if (strcmp(nm, K.names[k])) continue;
            uint64_t root = q(lyt + LYT_ROOT);
            if (!game_object(root, PANE_SIZE)) continue;
            Slot *s = &g_slot[k];
            if (s->scr != scr || s->lyt != lyt || s->root != root) {
                if (s->hidden) s->hidden = 0;   // (a new layout: the old one is not ours to touch any more)
                LOG("[sora-tkhud] %s: screen %#llx layout %#llx root pane %#llx, flag %#x, %s\n", nm,
                    (unsigned long long)scr, (unsigned long long)lyt, (unsigned long long)root,
                    *(volatile const uint8_t *)(uintptr_t)(root + PANE_FLAG), opened ? "open" : "closed");
                s->scr = scr, s->lyt = lyt, s->root = root;
            }
        }
    }
    if (log_open && h != open_hash) open_hash = h, LOG("[sora-tkhud] open screens: %s\n", open);
}

// the cached root pane of slot k, still the one its screen draws (0 = gone)
static uint64_t root_of(int k) {
    Slot *s = &g_slot[k];
    if (!s->root || !game_object(s->scr, SCR_STATE + 1) || q(s->scr + SCR_LAYOUT) != s->lyt ||
        !game_object(s->lyt, LYT_NAME + 8) || q(s->lyt + LYT_ROOT) != s->root || !game_object(s->root, PANE_SIZE)) {
        s->scr = s->lyt = s->root = 0, s->hidden = 0;
        return 0;
    }
    return s->root;
}

static void show_all(const char *why) {
    int n = 0;
    for (int k = 0; k < MAX_NAMES; k++) {
        if (!g_slot[k].hidden) continue;
        uint64_t r = root_of(k);
        if (r) __atomic_fetch_or((uint8_t *)(uintptr_t)(r + PANE_FLAG), (uint8_t)PANE_VISIBLE, __ATOMIC_SEQ_CST), n++;
        g_slot[k].hidden = 0;
    }
    if (n) C.shows++, LOG("[sora-tkhud] TotK's HUD shown again (%d screens: %s)\n", n, why);
}

void sora_tkhud_tick(void) {
    key_read();
    static int log_open = -1;
    if (log_open < 0) {
        const char *l = cfg_get("TOTK_SORA_HIDE_TOTK_HUD_LOG");
        log_open = l && *l && strcmp(l, "0");
    }
    if (!K.mode && !log_open) {
        show_all("the key is off");
        return;
    }
    // KH2's gauge counts as shown while it drew within 250 ms OR within the last few presents: a slow frame (s319: 450 ms
    // frames while other builds ran) must not flash TotK's hearts in for one frame. (The HUD draws after this tick in the
    // same present, so a gauge drawn every present is seen one present late: 1.)
    static uint64_t presents, seen_drawn, seen_at;
    uint64_t now = plat_now_ns(), drawn = sora_hud_gauge_drawn_ns();
    presents++;
    if (drawn != seen_drawn) seen_drawn = drawn, seen_at = presents;
    int want = K.mode && drawn && (now - drawn < GAUGE_FRESH_NS || presents - seen_at <= GAUGE_FRESH_PRESENTS);
    // (s320 rev3 N2) the screen scan only while there is something to hide (or the open-screens log is on): with no KH2
    // gauge (the mod off, Sora not drawn) the present thread reads nothing of the game's screens
    if ((want || log_open) && now - g_scan_at > RESCAN_NS) g_scan_at = now, scan(log_open);
    if (!want) {
        show_all(K.mode ? "KH2's gauge is not shown" : "the key is off");
        return;
    }
    int hid = 0;
    for (int k = 0; k < K.n; k++) {
        uint64_t r = root_of(k);
        if (!r) continue;
        uint8_t *f = (uint8_t *)(uintptr_t)(r + PANE_FLAG);
        if (!(*(volatile uint8_t *)f & PANE_VISIBLE)) continue;   // (ours, or hidden by the game itself: left alone)
        __atomic_fetch_and(f, (uint8_t)~PANE_VISIBLE, __ATOMIC_SEQ_CST);
        if (g_slot[k].hidden) C.rehides++;   // the game set it visible again since our last tick
        else g_slot[k].hidden = 1, hid++;
    }
    if (hid) {
        C.hides++;
        if (C.hides <= 20 || C.hides % 100 == 0)
            LOG("[sora-tkhud] TotK's HUD hidden (%d screens; hides %llu, re-hides %llu)\n", hid,
                (unsigned long long)C.hides, (unsigned long long)C.rehides);
    }
    static uint64_t last_rehide_log, rehides_logged;
    if (C.rehides != rehides_logged && now - last_rehide_log > 5000000000ull)
        last_rehide_log = now, rehides_logged = C.rehides, LOG("[sora-tkhud] re-hides so far %llu (the game set a hidden pane visible again)\n",
                                    (unsigned long long)C.rehides);
}
