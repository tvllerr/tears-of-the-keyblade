// Sora in TotK, milestone-1 step 10 (drawing half): KH2's HUD over TotK's picture, ported from Sora in BotW's
// runtime/sora_hud.c (D:/SoraBotW/src/sw-a41; recon D:/SoraBotW/recon/SORA_HUD_RECON.md, S32 / S34 for the menu).
// KH2's own art from the BotW bakes (tools/hudbake there), read only:
//   hud.bin 'SKHD': image 0 = the KH2 PC HD gauge sheet (field2d/us/es0field.2dd 'gaug', 1024x512; the sprite rectangles
//   below are in the PS2 sheet's 512x256 pixels, scaled by the sheet's size), image 1 = Sora's portrait (384x384).
//   cmd.bin 'SKCM': image 0 = the KH2 PC HD 'comw' sheet, image 1 = the label atlas (Attack .. Cure), KH2's menu
//   animation groups pre-composed at their steady frame into quads (uv in PS2 px of the 512x256 sheet, 4 corner colours).
// Ported as is (same sprites, same numbers, same shader clips): the gauge (sora_hud.c's sora_hud_present "if (in.on)"
// part: portrait disc + face + rim, the HP ring + bar + 9 o'clock end cap, the dark red lost-HP ghost, the green fill,
// the low-HP red flash, the MP bar with KH2's MP Charge look) and the command menu's top page (menu_draw without the
// Drive page, Mickey's pad rows, the reaction slot and the text rows; s320 magic: the Magic + shortcut pages and the
// entry states, from sora_hud_menu_page). The clocks (ghost hold and
// drop, the flashes) run on wall time at KH2's 60 Hz instead of BotW's present count (TotK presents at 100-200 fps).
// (s320 lockon) + the lock-on icons (lock.bin, LoK's 'SKLK' v2 loader + its show / loop / release frames, KH2 frames on wall
// time x 60) and the enemy gauge (en_draw, LoK's shipped top-left place), from sora_hud_target / sora_hud_enemy.
// (s320 hud2) + LoK's Drive gauge (drive.bin: sora_hud_drive, drive_draw; KH2's SECTOR_MASK = shader mode 6), the Drive
// page's labels (cmd.bin's SKLX trailer: 8 Valor Form, 9 Revert ...; sora_hud_menu_top), the Drive dim (sora_hud_dim),
// the level-up panels (lvup.bin: sora_hud_levelup, its text atlas = texture 6) and the dream picker (dream.bin:
// sora_hud_dream, its atlas = texture 5): sora_hud.c's code, its clocks on wall time x 60 like the rest here. LoK's
// "3 presents without a call" (dim, dream) = 100 ms here (3 BotW frames at 30), "30 presents" (drive) = STALE_NS.
// (s321 e1) + LoK's party plates (party.bin: sora_hud_party / sora_hud_party_face, party_draw, shader mode 5 = KH2's
// CIRCLE_MASK), the summon's orb plate + face (sumface.bin: sora_hud_summon_face, orb_draw over the Drive gauge), Mickey's
// portrait (mkface.bin: sora_hud_face_id 2), the top page's row mask (sora_hud_menu_rows: page 2 without KH2's Party slot)
// and Mickey's / FPS Mode's button pane (sora_hud_menu_pad): sora_hud.c's code, its clocks on wall time x 60, "30 presents
// without a call" (party) = STALE_NS, "3 presents" (pad) = DIM_STALE_NS.
// Not ported: the pause-menu quads (sora_camp_win.c has its own), the name plates, the minimap dots, Roxas' portrait
// (Tears has no Roxas: sora_hud_face_id 1 keeps Sora's face, logged).
//
// Placement = sora_hud.c's defaults: the HUD unit = the game picture's height / 448 (KH2's screen) * scale, the ring's
// centre 60 units left and 177 up from the picture's bottom-right corner (BotW s57: above its minimap, which TotK has in
// the same corner); the command menu = KH2's 512 x 416 frame at the same unit, its bottom on the picture's, x centred
// then -85 (KH2 PC's widescreen menu shift) - 56 (BotW s111: further into the bottom-left corner), raised 12.
//
//   TOTK_SORA_HUD=0 | <path>          no HUD | hud.bin (default D:/SoraBotW/data/hud/hud.bin)
//   TOTK_SORA_HUD_CMD=0 | <path>      no command menu | cmd.bin (default D:/SoraBotW/data/hud/cmd.bin)
//   TOTK_SORA_HUD_SCALE=<f>           HUD unit = picture height / 448 * f (default 1)
//   TOTK_SORA_HUD_POS=<x>,<y>         ring centre, HUD units from the picture's bottom-right (default 60,177)
//   TOTK_SORA_HUD_MP_POS=<x>,<y>      MP bar's right end from the ring centre (default -40,31 = KH2's ag 116)
//   TOTK_SORA_HUD_HP_PX=<f>           straight HP bar length per max HP (default 2)
//   TOTK_SORA_HUD_MP_PX=<f>           MP bar length per max MP (default 0.5)
//   TOTK_SORA_MENU_POS=<dx>,<dy>      shift the menu, PS2 px right / down (default -56,-12)
//   TOTK_SORA_MENU_FONT=<h>           label height, PS2 px (default 21)
//   (s320 lockon, LoK's defaults)
//   TOTK_SORA_LOCK_ICON=0 | <path>    no lock-on icons | lock.bin (default D:/SoraBotW/data/hud/lock.bin)
//   TOTK_SORA_HUD_ENEMY_LEFT=0|1      the enemy gauge top-left (default 1 = LoK's enemyhud 1) | KH2's top-right
//   TOTK_SORA_HUD_EN_LEFT_POS=<x>,<y> top-left place: the bar's left end / centre line, HUD units (default 24,22 = LoK)
//   TOTK_SORA_HUD_EN_POS=<x>,<y>      top-right place: the bar's right end from the top-right (default 16,31)
//   TOTK_SORA_HUD_EN_HP=<f>           enemy life per full bar (default 300; length 199 u per bar, at least 24)
//   (s320 hud2, LoK's defaults; the installer bakes the three files from the player's KH2)
//   TOTK_SORA_DRIVE_BIN=0 | <path>    no Drive gauge | drive.bin (default D:/SoraBotW/data/hud/drive.bin)
//   TOTK_SORA_LVUP_BIN=0 | <path>     no level-up panels | lvup.bin (default D:/SoraBotW/data/hud/lvup.bin)
//   TOTK_SORA_DREAM_BIN=0 | <path>    no dream picker | dream.bin (default D:/SoraBotW/data/hud/dream.bin; needs cmd.bin)
//   TOTK_SORA_DREAM_POS=<x>,<y>       the message block's centre, PS2 px of the 512 x 416 frame (default 256,280: LoK GUESS)
//   TOTK_SORA_DREAM_FONT=<h>          message line height, PS2 px (default 21)
//   TOTK_SORA_LVUP_POS=<dx>,<dy>      shift the level-up panels, KH2 frame px right / down (default 0,0)
//   TOTK_SORA_MENU_DRIVE_TITLE=<grp>  a cmd.bin title group over the Drive page (default none, as LoK)
//   (s321 e1, LoK's defaults; the installer bakes them from the player's KH2)
//   TOTK_SORA_PARTY_BIN=0 | <path>    no party plates | party.bin (default D:/SoraBotW/data/hud/party.bin)
//   TOTK_SORA_SUMFACE_BIN=0 | <path>  no summon orb plate | sumface.bin (default D:/SoraBotW/data/hud/sumface.bin)
//   TOTK_SORA_MKFACE_BIN=0 | <path>   Sora's face for Mickey too | mkface.bin (default D:/SoraBotW/data/hud/mkface.bin)
//   TOTK_SORA_HUD_TEST=drive|lvup|dream|party|summon|mickey  TEST ONLY: the HUD draws that piece from fixed values (the
//                                     gauge + menu too) and ignores the driver's calls; one log line per phase. Unset = off.
//
// Threads: sora_hud_set / sora_hud_menu on the game thread (the driver), values under g_lock; sora_hud_present_vk on
// the present (any host thread, under gfx_present.c's lock) copies them and records the draw. The textures upload on
// the first present that draws.
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "cfg.h"
#include "host.h"
#include "platform/platform.h"
#include "vk.h"
#include "sora_hud.h"
#include "sora_hud_party_math.h"   // (s321 e1) the party / summon / pane layout maths (host-tested)
#include "sora_hud_quads.h"   // (s320 menu A1) sora_camp_shown_now
#include "sora_hud_vs_spv.h"
#include "sora_hud_fs_spv.h"

#define LOG(...) rt_logf(__VA_ARGS__)
#define STALE_NS 250000000ull   // the driver's last values older than this: nothing drawn (as sora_draw_win.c)
#define VB_SLOTS 4              // vertex buffers in flight: the present's frame slot (FRAMES 2) mod this
#define GRAVE 8

// ------------------------------------------------------------------ values (game thread -> render thread)
static PlatMutex g_lock = PLAT_MUTEX_INIT;
static struct { float hp, hp_max, mp, mp_max; unsigned flags; int cursor; uint64_t at; } g_in = {.cursor = 0};

// (s320 hud2) TOTK_SORA_HUD_TEST: 0 off, 1 drive, 2 lvup, 3 dream. While on, the render thread feeds the values itself
// (hud_test_feed) through the *_in_ functions below and the driver's calls to the exports are ignored.
// (s321 e1) 4 party, 5 summon, 6 mickey.
enum { HT_OFF, HT_DRIVE, HT_LVUP, HT_DREAM, HT_PARTY, HT_SUMMON, HT_MICKEY };
static int hud_test(void) {
    static volatile int t = -1;
    if (t < 0) {
        const char *e = cfg_get("TOTK_SORA_HUD_TEST");
        int v = !e || !*e ? HT_OFF : !strcmp(e, "drive") ? HT_DRIVE : !strcmp(e, "lvup") ? HT_LVUP : !strcmp(e, "dream") ? HT_DREAM
              : !strcmp(e, "party") ? HT_PARTY : !strcmp(e, "summon") ? HT_SUMMON : !strcmp(e, "mickey") ? HT_MICKEY : HT_OFF;
        if (e && *e) LOG("[sora-hud] TEST: TOTK_SORA_HUD_TEST=%s -> %s (the driver's HUD calls are ignored)\n", e,
                         v == HT_DRIVE ? "Drive gauge + page + dim + Revert" : v == HT_LVUP ? "level-up panels" : v == HT_DREAM ? "dream picker"
                         : v == HT_PARTY ? "party plates (Donald + Goofy, a hit, Riku's face)"
                         : v == HT_SUMMON ? "summon orb plate + face, page 2 without the Party slot"
                         : v == HT_MICKEY ? "Mickey's portrait + button pane" : "unknown: off");
        t = v;
    }
    return t;
}

static void set_in_(float hp, float hp_max, float mp, float mp_max, unsigned flags) {
    static unsigned last_flags = ~0u;
    plat_mutex_lock(&g_lock);
    g_in.hp = hp, g_in.hp_max = hp_max, g_in.mp = mp, g_in.mp_max = mp_max, g_in.flags = flags, g_in.at = plat_now_ns();
    plat_mutex_unlock(&g_lock);
    if (flags != last_flags) {
        LOG("[sora-hud] flags %#x (%s%s%s)\n", flags, flags & SORA_HUD_GAUGE ? "gauge " : "", flags & SORA_HUD_MENU ? "menu " : "",
            flags & SORA_HUD_HIDE ? "HIDDEN" : "");
        last_flags = flags;
    }
}
SORA_HUD_API void sora_hud_set(float hp, float hp_max, float mp, float mp_max, unsigned flags) {
    if (hud_test()) return;
    set_in_(hp, hp_max, mp, mp_max, flags);
}

static void menu_in_(int cursor) {
    plat_mutex_lock(&g_lock);
    g_in.cursor = cursor >= 0 && cursor < 4 ? cursor : -1;
    plat_mutex_unlock(&g_lock);
}
SORA_HUD_API void sora_hud_menu(int cursor) {
    if (hud_test()) return;
    menu_in_(cursor);
}

// (s320 hud2) the dream picker (LoK g_dream_in): sora_hud_off hides it too
static SoraHudDream g_dream_in;
static uint64_t g_dream_at;

SORA_HUD_API void sora_hud_off(void) {
    if (hud_test()) return;
    plat_mutex_lock(&g_lock);
    g_in.at = 0;
    g_dream_in.on = false;   // (s320 hud2: as LoK's sora_hud_off; NOT the level-up panels, they hold while hidden)
    plat_mutex_unlock(&g_lock);
}

// (s320 lockon) the lock-on icon + the locked enemy's gauge (sora_hud.c g_lk_in / g_en_in), kept with their time
static struct { int kind; float w[3]; uint64_t at; } g_lk_in;
static struct { float life, max; uint64_t at; } g_en_in;
SORA_HUD_API void sora_hud_target(int kind, const float world[3]) {
    plat_mutex_lock(&g_lock);
    g_lk_in.kind = world && kind >= 1 && kind <= 2 ? kind : 0;
    if (g_lk_in.kind) memcpy(g_lk_in.w, world, sizeof g_lk_in.w);
    g_lk_in.at = plat_now_ns();
    plat_mutex_unlock(&g_lock);
}
SORA_HUD_API void sora_hud_enemy(float life, float life_max) {
    plat_mutex_lock(&g_lock);
    g_en_in.max = life_max > 0 ? life_max : 0;
    g_en_in.life = life < 0 ? 0 : life > g_en_in.max ? g_en_in.max : life;
    g_en_in.at = plat_now_ns();
    plat_mutex_unlock(&g_lock);
}

// (s320 magic) the Magic / shortcut pages (sora_hud.h SoraHudPage), kept with their time; stale = the top page alone
static struct { SoraHudPage p; uint64_t at; } g_page;
static void page_in_(const SoraHudPage *p) {
    SoraHudPage c;
    memset(&c, 0, sizeof c);
    if (p) memcpy(&c, p, p->size < sizeof c ? p->size : sizeof c);
    if (c.n_sub < 0) c.n_sub = 0;
    if (c.n_sub > 8) c.n_sub = 8;
    plat_mutex_lock(&g_lock);
    g_page.p = c, g_page.at = p ? plat_now_ns() : 0;
    plat_mutex_unlock(&g_lock);
}
SORA_HUD_API void sora_hud_menu_page(const SoraHudPage *p) {
    static int said;
    if (hud_test()) return;
    page_in_(p);
    if (p && !said) said = 1, LOG("[sora-hud] command menu pages from the driver (Magic page, shortcut page)\n");
}

// (s320 hud2) LoK sora_hud.c's setters, the same clamps; at = plat_now_ns() of the last call
#define DIM_STALE_NS 100000000ull   // (LoK: 3 presents without a call at BotW's 30 fps; TotK presents faster than it updates)
#define LV_QUEUE 16
static SoraHudLevelUp g_lv_q[LV_QUEUE];   // KH2's ring of 16, taken while fewer than 15 wait (re:0x17DF70)
static int g_lv_nq;
static bool g_lv_drop;   // sora_hud_levelup(NULL): the render thread also clears the panels it shows
static struct { int state, bars, fill, max; uint64_t at; } g_dr_in;
static struct { float a; uint64_t at; } g_dim_in;
static volatile int8_t g_top_lab[4] = {0, 1, 2, 3};   // the top page's labels (cmd.bin label ids)
#define SORA_CMD_MAX_LABELS 128   // (LoK: the int8_t top-label limit; cmd.bin's SKLX trailer has 75 today)

static void dream_in_(const SoraHudDream *d) {
    plat_mutex_lock(&g_lock);
    if (d) g_dream_in = *d, g_dream_at = plat_now_ns();
    else g_dream_in.on = false;
    plat_mutex_unlock(&g_lock);
}
SORA_HUD_API void sora_hud_dream(const SoraHudDream *d) {
    static int said;
    if (hud_test()) return;
    dream_in_(d);
    if (d && d->on && !said) said = 1, LOG("[sora-hud] dream picker from the driver\n");
}

static void levelup_in_(const SoraHudLevelUp *u) {
    plat_mutex_lock(&g_lock);
    if (!u) g_lv_nq = 0, g_lv_drop = true;
    else if (g_lv_nq < LV_QUEUE - 1) g_lv_q[g_lv_nq++] = *u;
    plat_mutex_unlock(&g_lock);
}
SORA_HUD_API void sora_hud_levelup(const SoraHudLevelUp *u) {
    if (hud_test()) return;
    levelup_in_(u);
}

static void drive_in_(int state, int bars, int fill, int max_bars) {
    plat_mutex_lock(&g_lock);
    g_dr_in.max = max_bars < 0 ? 0 : max_bars > 9 ? 9 : max_bars;
    g_dr_in.bars = bars < 0 ? 0 : bars > g_dr_in.max ? g_dr_in.max : bars;
    g_dr_in.fill = fill < 0 ? 0 : fill > 100 ? 100 : fill;
    g_dr_in.state = state;
    g_dr_in.at = plat_now_ns();
    plat_mutex_unlock(&g_lock);
}
SORA_HUD_API void sora_hud_drive(int state, int bars, int fill, int max_bars) {
    static int said;
    if (hud_test()) return;
    drive_in_(state, bars, fill, max_bars);
    if (!said) said = 1, LOG("[sora-hud] Drive gauge from the driver: state %d, %d bars + %d of %d\n", state, bars, fill, max_bars);
}

static void dim_in_(float a) {
    plat_mutex_lock(&g_lock);
    g_dim_in.a = a < 0 ? 0 : a > 1 ? 1 : a;
    g_dim_in.at = plat_now_ns();
    plat_mutex_unlock(&g_lock);
}
SORA_HUD_API void sora_hud_dim(float a) {
    if (hud_test()) return;
    dim_in_(a);
}

static void menu_top_in_(int slot, int label) {
    if (slot >= 0 && slot < 4) {
        int8_t v = (int8_t)(label >= 0 && label < SORA_CMD_MAX_LABELS ? label : slot);
        if (g_top_lab[slot] != v) LOG("[sora-hud] command menu: top slot %d label %d -> %d\n", slot, g_top_lab[slot], v);
        g_top_lab[slot] = v;
    }
}
SORA_HUD_API void sora_hud_menu_top(int slot, int label) {
    if (hud_test()) return;
    menu_top_in_(slot, label);
}

// ------------------------------------------------------------------ (s321 e1) the party / summon / Mickey setters
// LoK sora_hud.c's, the same clamps; at = plat_now_ns() of the last call (LoK: vk_frame_counter()).
// (s57 party) the members' values; ch = sora_hud_party_face's KH2 character (0 = the slot's own: Donald / Goofy)
typedef struct { bool shown; float hp, hp_max, mp, mp_max; uint64_t at; int ch; } PtIn;
static PtIn g_pt_in[2];
static void party_in_(int member, float hp, float hp_max, float mp, float mp_max, bool shown) {
    if (member < 0 || member > 1) return;
    plat_mutex_lock(&g_lock);
    PtIn *o = &g_pt_in[member];
    o->shown = shown && hp_max > 0;
    o->hp_max = hp_max > 0 ? hp_max : 0;
    o->hp = hp < 0 ? 0 : hp > o->hp_max ? o->hp_max : hp;
    o->mp_max = mp_max > 0 ? mp_max : 0;
    o->mp = mp < -o->mp_max ? -o->mp_max : mp > o->mp_max ? o->mp_max : mp;   // (< 0: MP Charge, -mp = progress)
    o->at = plat_now_ns();
    plat_mutex_unlock(&g_lock);
}
SORA_HUD_API void sora_hud_party(int member, float hp, float hp_max, float mp, float mp_max, bool shown) {
    static int said;
    if (hud_test()) return;
    party_in_(member, hp, hp_max, mp, mp_max, shown);
    if (shown && !said) said = 1, LOG("[sora-hud] party plates from the driver (member %d first)\n", member);
}
// (s220 riku2) who stands in a party slot (on change): 2 Donald, 3 Goofy, 5 Auron, 6 Mulan, 7 Aladdin, 8 Jack Sparrow, 13 Riku,
// 15 Ping (00battle lvup character ids), 0 = the slot's own member
static void party_face_in_(int slot, int kh2_char) {
    if (slot < 0 || slot > 1) return;
    plat_mutex_lock(&g_lock);
    g_pt_in[slot].ch = kh2_char > 0 && kh2_char < 0x10000 ? kh2_char : 0;
    plat_mutex_unlock(&g_lock);
}
SORA_HUD_API void sora_hud_party_face(int slot, int kh2_char) {
    if (hud_test()) return;
    party_face_in_(slot, kh2_char);
}
// (s116 mkface) the portrait in Sora's orb: 0 Sora, 1 Roxas (none in Tears: Sora's face stays), 2 Mickey (mkface.bin)
static volatile int g_face_who;
static void face_id_in_(int who) {
    static const char *const nm[3] = {"Sora", "Roxas (none in Tears: Sora's face)", "Mickey"};
    if (who < 0 || who > 2) who = 0;
    if (g_face_who != who) LOG("[sora-hud] portrait: %s\n", nm[who]);
    g_face_who = who;
}
SORA_HUD_API void sora_hud_face_id(int who) {
    if (hud_test()) return;
    face_id_in_(who);
}
// (s139 sumplate) the summon's face on KH2's orb plate (drawn with the Drive gauge): 0 none (the plate fades out),
// 1 Chicken Little, 2 Stitch, 3 Genie, 4 Peter Pan, 5 Tinker Bell's spare image
static volatile int g_sf_id;
static void summon_face_in_(int id) {
    static const char *const nm[6] = {"none", "Chicken Little", "Stitch", "Genie", "Peter Pan", "Tinker Bell (spare)"};
    if (id < 0 || id > 5) id = 0;
    if (g_sf_id != id) LOG("[sora-hud] summon portrait: %s\n", nm[id]);
    g_sf_id = id;
}
SORA_HUD_API void sora_hud_summon_face(int id) {
    if (hud_test()) return;
    summon_face_in_(id);
}
// (s111 roxcmd / s137 smenu) which of the 4 top rows are drawn (bit i = slot i; 0 or 0xF = all): page 2 = 0xB (Attack /
// Summon / Limit, KH2's Party slot hidden). The visible rows are packed (frame, last-row cap, cursor and RC slot follow).
static volatile int g_top_mask = 0xF;
static void menu_rows_in_(int mask) {
    int m = (mask & 0xF) ? (mask & 0xF) : 0xF;
    if (g_top_mask != m) LOG("[sora-hud] command menu: top rows mask %#x -> %#x\n", g_top_mask, m);
    g_top_mask = m;
}
SORA_HUD_API void sora_hud_menu_rows(int mask) {
    if (hud_test()) return;
    menu_rows_in_(mask);
}
// (s119 mkmenu) KH2's button pane (Mickey's Jump / Pearl / Attack; s137 FPS Mode's Firecracker / End / Balls): n rows (0 =
// off), top to bottom, label ids + button-icon label ids (cmd.bin 28 Jump 29 Pearl 30..32 Circle / Square / Cross, 33..35
// Xbox B / X / A) + entry states. Resent every update; 100 ms without a call = gone. Returns 1 when the pane draws
// (cmd.bin loaded with labels 28..35), 0 when the normal menu stays (an old bake / not loaded yet).
#define PAD_MAX 4
#define PAD_LABELS 36
#define PAD_GX (-8.0f)   // (LoK GUESS: the icon's x / the label's x in the row, menu-local PS2 px, before label()'s +10)
#define PAD_TX 14.0f
typedef struct { int n; int8_t lab[PAD_MAX], btn[PAD_MAX]; uint8_t st[PAD_MAX]; uint64_t at; } PadIn;
static PadIn g_pad_in;
static int g_cmd_state;   // 0 not tried, 1 ready, -1 off / missing / bad (the gauge is unaffected)
static int g_nclabel;     // labels in cmd.bin (the SKLX trailer's n when present)
static void pad_in_(int n, const int8_t *lab, const int8_t *btn, const uint8_t *st) {
    if (n < 0 || n > PAD_MAX || (n && (!lab || !btn || !st))) n = 0;
    plat_mutex_lock(&g_lock);
    for (int i = 0; i < n; i++) g_pad_in.lab[i] = lab[i], g_pad_in.btn[i] = btn[i], g_pad_in.st[i] = st[i];
    g_pad_in.n = n, g_pad_in.at = plat_now_ns();
    plat_mutex_unlock(&g_lock);
}
SORA_HUD_API int sora_hud_menu_pad(int n, const int8_t *lab, const int8_t *btn, const uint8_t *st) {
    static int said;
    if (!hud_test()) pad_in_(n, lab, btn, st);
    if (n > 0 && !said) said = 1, LOG("[sora-hud] button pane from the driver (%d rows)\n", n);
    return n > 0 && n <= PAD_MAX && g_cmd_state == 1 && g_nclabel >= PAD_LABELS;
}

// ------------------------------------------------------------------ the bakes (sora_hud.c bake_load / cmd_load)
typedef struct { uint32_t w, h, off, reserved; } HImg;
static uint8_t *g_bake;
static const HImg *g_img;
static uint32_t g_nimg;
static int g_state;   // 0 not loaded, 1 ready, -1 off / failed

static uint8_t *read_all(const char *path, long *n) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *b = *n > 0 ? malloc((size_t)*n) : NULL;
    bool ok = b && fread(b, 1, (size_t)*n, f) == (size_t)*n;
    fclose(f);
    if (!ok) free(b);
    return ok ? b : NULL;
}

static bool bake_load(void) {
    const char *p = cfg_get("TOTK_SORA_HUD");
    if (p && !strcmp(p, "0")) { LOG("[sora-hud] off (TOTK_SORA_HUD=0)\n"); return false; }
    if (!p || !*p || !strcmp(p, "1")) p = "D:/SoraBotW/data/hud/hud.bin";
    long n = 0;
    g_bake = read_all(p, &n);
    if (!g_bake) { LOG("[sora-hud] no %s: no HUD\n", p); return false; }
    if (n <= 48 || memcmp(g_bake, "SKHD", 4)) { LOG("[sora-hud] bad %s: no HUD\n", p); return false; }
    g_nimg = ((const uint32_t *)g_bake)[2];
    g_img = (const HImg *)(g_bake + 16);
    if (g_nimg < 2 || 16 + 16ull * g_nimg > (uint64_t)n) { LOG("[sora-hud] %s: %u images, need 2: no HUD\n", p, g_nimg); return false; }
    for (uint32_t i = 0; i < 2; i++)
        if (!g_img[i].w || !g_img[i].h || g_img[i].w > 4096 || g_img[i].h > 4096 ||
            (uint64_t)g_img[i].off + (uint64_t)g_img[i].w * g_img[i].h * 4 > (uint64_t)n) {
            LOG("[sora-hud] %s truncated: no HUD\n", p);
            return false;
        }
    LOG("[sora-hud] %s: sheet %ux%u, face %ux%u\n", p, g_img[0].w, g_img[0].h, g_img[1].w, g_img[1].h);
    return true;
}

typedef struct { float l, t, r, b; uint32_t col[4]; float x0, y0, x1, y1; uint32_t blend; } CPart;   // 52 bytes
typedef struct { uint16_t x, y, w, h; } CLabel;
typedef struct { uint16_t id, n; uint32_t off; } CGrp;
#define N_LABEL 8
static uint8_t *g_cmd;
static const HImg *g_cimg;
static const CLabel *g_clabel;
static const CGrp *g_cgrp;
static const uint8_t *g_cparts;
static uint32_t g_ncimg, g_ncgrp, g_cparts_n;
// (g_cmd_state, g_nclabel: above, with sora_hud_menu_pad; s320 hud2: g_nclabel = the SKLX trailer's n when present, LoK s68)

static bool cmd_load(void) {
    const char *p = cfg_get("TOTK_SORA_HUD_CMD");
    if (p && !strcmp(p, "0")) { LOG("[sora-hud] command menu off (TOTK_SORA_HUD_CMD=0)\n"); return false; }
    if (!p || !*p || !strcmp(p, "1")) p = "D:/SoraBotW/data/hud/cmd.bin";
    long n = 0;
    g_cmd = read_all(p, &n);
    if (!g_cmd) { LOG("[sora-hud] no %s: no command menu\n", p); return false; }
    if (n <= 16 + 2 * 16 + N_LABEL * 8 || memcmp(g_cmd, "SKCM", 4) || ((const uint32_t *)g_cmd)[1] != 1) {
        LOG("[sora-hud] bad %s: no command menu\n", p);
        return false;
    }
    g_ncimg = ((const uint32_t *)g_cmd)[2], g_ncgrp = ((const uint32_t *)g_cmd)[3];
    uint64_t hdr = 16 + (uint64_t)g_ncimg * 16 + N_LABEL * 8 + (uint64_t)g_ncgrp * 8;
    if (g_ncimg < 2 || g_ncimg > 64 || g_ncgrp > 256 || hdr > (uint64_t)n) {
        LOG("[sora-hud] %s: %u images, %u groups: no command menu\n", p, g_ncimg, g_ncgrp);
        return false;
    }
    g_cimg = (const HImg *)(g_cmd + 16);
    g_clabel = (const CLabel *)(g_cmd + 16 + g_ncimg * 16);
    g_cgrp = (const CGrp *)(g_clabel + N_LABEL);
    g_cparts = (const uint8_t *)(g_cgrp + g_ncgrp);
    uint64_t parts_end = (uint64_t)n;   // the parts run up to the first image
    for (uint32_t i = 0; i < g_ncimg; i++) {
        if ((uint64_t)g_cimg[i].off + (uint64_t)g_cimg[i].w * g_cimg[i].h * 4 > (uint64_t)n || g_cimg[i].off < hdr ||
            !g_cimg[i].w || !g_cimg[i].h || g_cimg[i].w > 8192 || g_cimg[i].h > 8192) {
            LOG("[sora-hud] %s truncated: no command menu\n", p);
            return false;
        }
        if (g_cimg[i].off < parts_end) parts_end = g_cimg[i].off;
    }
    g_cparts_n = (uint32_t)((parts_end - hdr) / sizeof(CPart));
    for (uint32_t i = 0; i < g_ncgrp; i++)
        if (g_cgrp[i].off % sizeof(CPart) || g_cgrp[i].off / sizeof(CPart) + g_cgrp[i].n > g_cparts_n) {
            LOG("[sora-hud] %s: group %u out of range: no command menu\n", p, g_cgrp[i].id);
            return false;
        }
    // (s320 hud2, LoK s68) HImg[1].reserved = file offset of {'SKLX', u32 n, label[n]} = all labels (8 Valor Form, 9 Revert,
    // 10 Wisdom Form ..); else the 8 of the header
    g_nclabel = N_LABEL;
    uint32_t lx = g_cimg[1].reserved;
    if (lx && (uint64_t)lx + 8 <= (uint64_t)n && !memcmp(g_cmd + lx, "SKLX", 4)) {
        uint32_t ln = *(const uint32_t *)(g_cmd + lx + 4);
        if (ln >= N_LABEL && ln <= SORA_CMD_MAX_LABELS && (uint64_t)lx + 8 + ln * 8ull <= (uint64_t)n)
            g_clabel = (const CLabel *)(g_cmd + lx + 8), g_nclabel = (int)ln;
        else LOG("[sora-hud] %s: bad SKLX trailer (n %u): 8 labels\n", p, ln);
    }
    for (int i = 0; i < g_nclabel; i++)
        if ((uint32_t)g_clabel[i].x + g_clabel[i].w > g_cimg[1].w || (uint32_t)g_clabel[i].y + g_clabel[i].h > g_cimg[1].h) {
            LOG("[sora-hud] %s: label %d out of range: no command menu\n", p, i);
            return false;
        }
    LOG("[sora-hud] %s: sheet %ux%u, %d labels %ux%u, %u groups, %u parts\n", p, g_cimg[0].w, g_cimg[0].h, g_nclabel,
        g_cimg[1].w, g_cimg[1].h, g_ncgrp, g_cparts_n);
    return true;
}

// ------------------------------------------------------------------ (s320 lockon) the lock-on icons bake (lock.bin, 'SKLK' v2)
// sora_hud.c lock_load, unchanged but for the path key: header {magic, version 2, w, h, ps2_w, n_frames} + 2 icons
// {show_first, loop_start, release_first, end} (absolute frames: show_first..release_first-1 looping from loop_start, then
// the hide release_first..end-1); n_frames x {u32 off (in parts), u32 n}; the parts (LPart: 4 corners, PS2 px around the
// target, already rotated / scaled); the HD sheet RGBA8 (w x h) at the end. tools/hudbake LockBake(): icon 0 = KH2's
// tt0field 'fiel' group 5 / 4 (the yellow AUTO target), icon 1 = group 27 / 26 (the blue-white R1 LOCK, inner arcs
// turning). blend 1 = additive (sg 48's glow).
typedef struct { uint32_t magic, ver, w, h, ps2_w, n_frames; struct { uint32_t show, loop, rel, end; } icon[2]; } LHdr;
typedef struct { float l, t, r, b; uint32_t col[4]; float x[4], y[4]; uint32_t blend; } LPart;   // 68 bytes, corners TL TR BR BL
static uint8_t *g_lk;
static const LHdr *g_lkh;
static const uint32_t *g_lkfr;   // n_frames x {off, n}
static const LPart *g_lkparts;
static uint32_t g_lk_sheet;      // byte offset of the sheet
static int g_lk_state;           // 0 not tried, 1 ready, -1 off / missing / bad (the gauge is unaffected)

static bool lock_load(void) {
    const char *p = cfg_get("TOTK_SORA_LOCK_ICON");
    if (p && !strcmp(p, "0")) { LOG("[sora-hud] lock-on icon off (TOTK_SORA_LOCK_ICON=0)\n"); return false; }
    if (!p || !*p || !strcmp(p, "1")) p = "D:/SoraBotW/data/hud/lock.bin";
    long n = 0;
    g_lk = read_all(p, &n);
    if (!g_lk) { LOG("[sora-hud] no %s: no lock-on icon\n", p); return false; }
    g_lkh = (const LHdr *)g_lk;
    if (n <= (long)sizeof(LHdr) || memcmp(g_lk, "SKLK", 4) || g_lkh->ver != 2 || !g_lkh->w || !g_lkh->h || !g_lkh->ps2_w ||
        !g_lkh->n_frames || g_lkh->w > 8192 || g_lkh->h > 8192) {
        LOG("[sora-hud] bad %s (need v2): no lock-on icon\n", p);
        return false;
    }
    for (int i = 0; i < 2; i++) {
        uint32_t s = g_lkh->icon[i].show, l = g_lkh->icon[i].loop, r = g_lkh->icon[i].rel, e = g_lkh->icon[i].end;
        if (!(s <= l && l < r && r < e && e <= g_lkh->n_frames)) { LOG("[sora-hud] bad %s: icon %d frames: no lock-on icon\n", p, i); return false; }
    }
    uint64_t sheet = (uint64_t)g_lkh->w * g_lkh->h * 4, fr = sizeof(LHdr) + 8ull * g_lkh->n_frames;
    if (fr + sheet > (uint64_t)n) { LOG("[sora-hud] %s truncated: no lock-on icon\n", p); return false; }
    g_lk_sheet = (uint32_t)((uint64_t)n - sheet);
    g_lkfr = (const uint32_t *)(g_lk + sizeof(LHdr));
    g_lkparts = (const LPart *)(g_lk + fr);
    uint64_t nparts = (g_lk_sheet - fr) / sizeof(LPart);
    for (uint32_t i = 0; i < g_lkh->n_frames; i++)
        if ((uint64_t)g_lkfr[2 * i] + g_lkfr[2 * i + 1] > nparts) { LOG("[sora-hud] %s: frame %u out of range: no lock-on icon\n", p, i); return false; }
    LOG("[sora-hud] %s: sheet %ux%u (PS2 %u), %u frames, %llu parts; auto %u/%u/%u..%u, lock %u/%u/%u..%u\n", p, g_lkh->w, g_lkh->h,
        g_lkh->ps2_w, g_lkh->n_frames, (unsigned long long)nparts, g_lkh->icon[0].show, g_lkh->icon[0].loop, g_lkh->icon[0].rel,
        g_lkh->icon[0].end, g_lkh->icon[1].show, g_lkh->icon[1].loop, g_lkh->icon[1].rel, g_lkh->icon[1].end);
    return true;
}

// ------------------------------------------------------------------ (s320 hud2) the dream picker's labels (dream.bin, 'SKDM' v1)
// sora_hud.c dream_load, the TotK path key: header {u32 magic, version 1, w, h, n_label}; label[n] {u16 x, y, w, h}; the
// atlas RGBA8 w x h (tools/hudbake DreamBake: KH2's own Station of Awakening lines in the sys font)
static uint8_t *g_dm;
static const CLabel *g_dlabel;
static uint32_t g_dm_w, g_dm_h, g_dm_n, g_dm_off;
static int g_dm_state;   // 0 not tried, 1 ready, -1 off / missing / bad (logged once; nothing else is affected)

static bool dream_load(void) {
    const char *p = cfg_get("TOTK_SORA_DREAM_BIN");
    if (p && !strcmp(p, "0")) { LOG("[sora-hud] dream picker off (TOTK_SORA_DREAM_BIN=0)\n"); return false; }
    if (!p || !*p || !strcmp(p, "1")) p = "D:/SoraBotW/data/hud/dream.bin";
    long n = 0;
    g_dm = read_all(p, &n);
    if (!g_dm) { LOG("[sora-hud] no %s: no dream picker\n", p); return false; }
    if (n <= 20 || memcmp(g_dm, "SKDM", 4) || ((const uint32_t *)g_dm)[1] != 1) { LOG("[sora-hud] bad %s: no dream picker\n", p); return false; }
    g_dm_w = ((const uint32_t *)g_dm)[2], g_dm_h = ((const uint32_t *)g_dm)[3], g_dm_n = ((const uint32_t *)g_dm)[4];
    g_dm_off = 20 + g_dm_n * 8;
    if (!g_dm_w || !g_dm_h || g_dm_w > 8192 || g_dm_h > 8192 || g_dm_n > 1024 ||
        (uint64_t)g_dm_off + (uint64_t)g_dm_w * g_dm_h * 4 > (uint64_t)n) {
        LOG("[sora-hud] %s truncated: no dream picker\n", p);
        return false;
    }
    g_dlabel = (const CLabel *)(g_dm + 20);
    for (uint32_t i = 0; i < g_dm_n; i++)
        if ((uint32_t)g_dlabel[i].x + g_dlabel[i].w > g_dm_w || (uint32_t)g_dlabel[i].y + g_dlabel[i].h > g_dm_h) {
            LOG("[sora-hud] %s: label %u out of range: no dream picker\n", p, i);
            return false;
        }
    LOG("[sora-hud] dream.bin loaded: %s, atlas %ux%u, %u labels\n", p, g_dm_w, g_dm_h, g_dm_n);
    return true;
}
// (s321 zipfix, prezip P1) can the dream panel be drawn: 1 dream.bin loaded, 0 not tried yet (the HUD loads its files at
// its first draw, the picker's own call included), -1 never (no / bad dream.bin, cmd.bin or hud.bin). The driver opens no
// picker on -1 and closes one that is up, so the picker never takes the pad with no panel on screen. Any thread (plain ints).
SORA_HUD_API int sora_hud_dream_ready(void) { return g_state == -1 || g_cmd_state == -1 ? -1 : g_dm_state; }

// ------------------------------------------------------------------ (s320 hud2) the level-up panel bake (lvup.bin, 'SKLV' v1)
// sora_hud.c lvup_load: header {magic, version 1, n_grp, n_frames, atlas w, h, n_label, atlas px per frame px}; grp[n_grp]
// (16 B); frame[n] {part off, n parts, anchor x, y, anchor colour} (20 B); label[n] (24 B); the parts (LPart, KH2 frame
// px); the atlas (texture 6). tools/hudbake LvupBake(): es0field 'gaug' animation group 104 (one line) / 105 (two lines)
// per frame (0-200, 60 Hz, played once) + KH2's sys.bar lines in the system font.
typedef struct { uint32_t magic, ver, n_grp, n_frames, w, h, n_label, as; } VHdr;
typedef struct { uint16_t id, pad; int16_t light_x, text_x, text_y; uint16_t n; uint32_t first; } VGrp;
typedef struct { uint32_t off, n; int32_t ax, ay; uint32_t col; } VFrame;
typedef struct { uint16_t x, y, w, h; float ox, oy, adv; uint32_t key; } VLabel;
static uint8_t *g_lv;
static const VHdr *g_lvh;
static const VGrp *g_lvg;
static const VFrame *g_lvf;
static const VLabel *g_lvl;
static const LPart *g_lvp;
static uint32_t g_lv_atlas;   // byte offset of the atlas
static int g_lv_state;        // 0 not tried, 1 ready, -1 off / missing / bad (logged once; nothing else is affected)

static bool lvup_load(void) {
    const char *p = cfg_get("TOTK_SORA_LVUP_BIN");
    if (p && !strcmp(p, "0")) { LOG("[sora-hud] level-up panel off (TOTK_SORA_LVUP_BIN=0)\n"); return false; }
    if (!p || !*p || !strcmp(p, "1")) p = "D:/SoraBotW/data/hud/lvup.bin";
    long n = 0;
    g_lv = read_all(p, &n);
    if (!g_lv) { LOG("[sora-hud] no %s: no level-up panel\n", p); return false; }
    g_lvh = (const VHdr *)g_lv;
    if (n <= (long)sizeof(VHdr) || memcmp(g_lv, "SKLV", 4) || g_lvh->ver != 1 || g_lvh->n_grp != 2 || !g_lvh->n_frames ||
        !g_lvh->w || !g_lvh->h || g_lvh->w > 8192 || g_lvh->h > 8192 || !g_lvh->as || g_lvh->n_label > 4096) {
        LOG("[sora-hud] bad %s (need SKLV v1, 2 groups): no level-up panel\n", p);
        return false;
    }
    uint64_t parts0 = sizeof(VHdr) + 16ull * g_lvh->n_grp + 20ull * g_lvh->n_frames + 24ull * g_lvh->n_label,
             atlas = 4ull * g_lvh->w * g_lvh->h;
    if (parts0 + atlas > (uint64_t)n) { LOG("[sora-hud] %s truncated: no level-up panel\n", p); return false; }
    g_lv_atlas = (uint32_t)((uint64_t)n - atlas);
    g_lvg = (const VGrp *)(g_lv + sizeof(VHdr));
    g_lvf = (const VFrame *)(g_lvg + g_lvh->n_grp);
    g_lvl = (const VLabel *)(g_lvf + g_lvh->n_frames);
    g_lvp = (const LPart *)(g_lv + parts0);
    uint64_t nparts = (g_lv_atlas - parts0) / sizeof(LPart);
    for (uint32_t i = 0; i < g_lvh->n_grp; i++)
        if (!g_lvg[i].n || (uint64_t)g_lvg[i].first + g_lvg[i].n > g_lvh->n_frames) {
            LOG("[sora-hud] %s: group %u frames out of range: no level-up panel\n", p, i);
            return false;
        }
    for (uint32_t i = 0; i < g_lvh->n_frames; i++)
        if ((uint64_t)g_lvf[i].off + g_lvf[i].n > nparts) { LOG("[sora-hud] %s: frame %u out of range: no level-up panel\n", p, i); return false; }
    for (uint32_t i = 0; i < g_lvh->n_label; i++)
        if ((uint32_t)g_lvl[i].x + g_lvl[i].w > g_lvh->w || (uint32_t)g_lvl[i].y + g_lvl[i].h > g_lvh->h) {
            LOG("[sora-hud] %s: label %u out of range: no level-up panel\n", p, i);
            return false;
        }
    LOG("[sora-hud] lvup.bin loaded: %s, groups %u (%u frames) / %u (%u frames), %llu parts, %u labels, atlas %ux%u\n", p,
        g_lvg[0].id, g_lvg[0].n, g_lvg[1].id, g_lvg[1].n, (unsigned long long)nparts, g_lvh->n_label, g_lvh->w, g_lvh->h);
    return true;
}

static int lvup_label(uint32_t key) {   // the label of a key, -1 none (153 labels: a linear search is fine)
    for (uint32_t i = 0; i < g_lvh->n_label; i++)
        if (g_lvl[i].key == key) return (int)i;
    return -1;
}

// ------------------------------------------------------------------ (s320 hud2) the Drive gauge bake (drive.bin, 'SKDR' v1)
// sora_hud.c drive_load: header {magic, version 1, n_grp, n_frames, i32 digit x, y (the plate's anchor to the digit: ag 21
// LightPositionX, TextPositionY), 0, 0} (32 B); grp[n] {u16 id (KH2 anim group), u16 tex, u16 n_frames, u16 loop (0xFFFF =
// one-shot), u32 first, u32 0}; frame[n] {u32 off, n, f32 anchor x, y, u32 colour}; the parts (LPart: plate groups
// relative to Sora's orb, the children to the plate's anchor), all on the gauge sheet (texture 0).
typedef struct { uint32_t magic, ver, n_grp, n_frames; int32_t digit_x, digit_y; uint32_t reserved[2]; } DrHdr;
typedef struct { uint16_t id, tex, n, loop; uint32_t first, reserved; } PtGrp;
typedef struct { uint32_t off, n; float ax, ay; uint32_t col; } PtFrame;
static uint8_t *g_dr;
static const DrHdr *g_drh;
static const PtGrp *g_drg;
static const PtFrame *g_drf;
static const LPart *g_drp;
static int g_dr_state;   // 0 not tried, 1 ready, -1 off / missing / bad (logged once; nothing else is affected)
// the groups the draw uses (indices into g_drg, found once by id): KH2 ids 20-26, the digits 28-37 (0-9); optional: KH2's
// summon state (plate 141, fill 139, digits 144 + bars) and the summon orb plate 154 / 155 / 156 (its face = sumface.bin,
// a later step: the orb plate is not drawn here yet)
enum { DG_FULL, DG_INTRO, DG_BARUP, DG_PLATE, DG_FILL, DG_CHARGE, DG_DIGIT0, DG_BASE_N = DG_DIGIT0 + 10, DG_SFILL = DG_BASE_N,
       DG_SPLATE, DG_SDIGIT0, DG_SUM_N = DG_SDIGIT0 + 10, DG_ORB_IN = DG_SUM_N, DG_ORB, DG_ORB_OUT, DG_N };
static const uint16_t DG_ID[DG_N] = {20, 21, 22, 23, 25, 26, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 139, 141, 144, 145, 146,
                                     147, 148, 149, 150, 151, 152, 153, 154, 155, 156};
static int g_dg[DG_N];
static bool g_dg_sum;   // the summon groups are in drive.bin
static bool g_dg_orb;   // (s321 e1) the orb plate groups 154 / 155 / 156 are in drive.bin

static bool drive_load(void) {
    const char *p = cfg_get("TOTK_SORA_DRIVE_BIN");
    if (p && !strcmp(p, "0")) { LOG("[sora-hud] drive gauge off (TOTK_SORA_DRIVE_BIN=0)\n"); return false; }
    if (!p || !*p || !strcmp(p, "1")) p = "D:/SoraBotW/data/hud/drive.bin";
    long n = 0;
    g_dr = read_all(p, &n);
    if (!g_dr) { LOG("[sora-hud] no %s: no drive gauge\n", p); return false; }
    g_drh = (const DrHdr *)g_dr;
    if (n <= (long)sizeof(DrHdr) || memcmp(g_dr, "SKDR", 4) || g_drh->ver != 1 || !g_drh->n_grp || g_drh->n_grp > 64 ||
        !g_drh->n_frames || g_drh->n_frames > 65536) {
        LOG("[sora-hud] bad %s (need SKDR v1): no drive gauge\n", p);
        return false;
    }
    uint64_t parts0 = sizeof(DrHdr) + 16ull * g_drh->n_grp + 20ull * g_drh->n_frames;
    if (parts0 > (uint64_t)n) { LOG("[sora-hud] %s truncated: no drive gauge\n", p); return false; }
    g_drg = (const PtGrp *)(g_dr + sizeof(DrHdr));
    g_drf = (const PtFrame *)(g_drg + g_drh->n_grp);
    g_drp = (const LPart *)(g_dr + parts0);
    uint64_t nparts = ((uint64_t)n - parts0) / sizeof(LPart);
    for (uint32_t i = 0; i < g_drh->n_grp; i++)
        if (!g_drg[i].n || (uint64_t)g_drg[i].first + g_drg[i].n > g_drh->n_frames || (g_drg[i].loop != 0xFFFF && g_drg[i].loop >= g_drg[i].n)) {
            LOG("[sora-hud] %s: group %u frames out of range: no drive gauge\n", p, g_drg[i].id);
            return false;
        }
    for (uint32_t i = 0; i < g_drh->n_frames; i++)
        if ((uint64_t)g_drf[i].off + g_drf[i].n > nparts) { LOG("[sora-hud] %s: frame %u out of range: no drive gauge\n", p, i); return false; }
    for (int k = 0; k < DG_N; k++) {
        g_dg[k] = -1;
        for (uint32_t i = 0; i < g_drh->n_grp; i++)
            if (g_drg[i].id == DG_ID[k]) g_dg[k] = (int)i;
        if (g_dg[k] < 0 && k < DG_BASE_N) { LOG("[sora-hud] %s: no group %u: no drive gauge\n", p, DG_ID[k]); return false; }
    }
    g_dg_sum = true;
    for (int k = DG_BASE_N; k < DG_SUM_N; k++) g_dg_sum &= g_dg[k] >= 0;
    g_dg_orb = g_dg[DG_ORB_IN] >= 0 && g_dg[DG_ORB] >= 0 && g_dg[DG_ORB_OUT] >= 0;   // (s321 e1, LoK s139 sumplate)
    if (!g_dg_orb) LOG("[sora-hud] drive.bin: no summon orb plate groups 154-156 (a bake from before LoK s139): no orb plate\n");
    LOG("[sora-hud] drive.bin loaded: %s, %u groups, %u frames, %llu parts; digit at the plate's anchor + %d,%d; KH2 summon "
        "plate groups %s\n", p, g_drh->n_grp, g_drh->n_frames, (unsigned long long)nparts, g_drh->digit_x, g_drh->digit_y,
        g_dg_sum ? "present (state 2 draws them)" : "missing (a summon shows on the normal plate)");
    return true;
}

// ------------------------------------------------------------------ (s321 e1) the party plates bake (party.bin, 'SKPT' v1)
// sora_hud.c party_load (s57 + s220 face table), the TotK path key: header {magic, version 1, n_grp, n_frames, n_face, face
// w, h, face PS2 w; orb x, y, plate dx, dy, pitch, face table offset} (56 B); grp[n] / frame[n] as drive.bin's (KH2 anim
// groups; 0x100 + n = face group n); the parts (LPart: plate groups relative to Sora's orb, children and faces to the
// plate's anchor); at the face table offset {'SKPC', n, u16 KH2 character[n]}; the faces RGBA8 (face k = character k).
typedef struct { uint32_t magic, ver, n_grp, n_frames, n_face, face_w, face_h, face_ps2; int32_t orb_x, orb_y, slot_dx, slot_dy, pitch, reserved; } PtHdr;
static uint8_t *g_pt;
static const PtHdr *g_pth;
static const PtGrp *g_ptg;
static const PtFrame *g_ptf;
static const LPart *g_ptp;
static uint32_t g_pt_face;   // byte offset of the first face
static int g_pt_state;       // 0 not tried, 1 ready, -1 off / missing / bad (logged once; nothing else is affected)
#define PT_MAX_FACE 16
#define PT_FACE_GAP 4        // texture 7 = every face stacked, face k at y = k x (face_h + gap): transparent gaps against bleed
static uint16_t g_pt_ch[PT_MAX_FACE];
static uint32_t g_pt_nface;
enum { PG_TRACK, PG_HP, PG_MP, PG_LOW, PG_HIT, PG_INTRO, PG_NORMAL, PG_SLIDE_UP, PG_SLIDE_BACK, PG_F_LOW, PG_F_HURT, PG_F_KO, PG_F_NORMAL, PG_N };
static const uint16_t PG_ID[PG_N] = {64, 65, 66, 67, 70, 71, 72, 73, 74, 0x100, 0x101, 0x102, 0x103};
static int g_pg[PG_N];

static bool party_load(void) {
    const char *p = cfg_get("TOTK_SORA_PARTY_BIN");
    if (p && !strcmp(p, "0")) { LOG("[sora-hud] party gauges off (TOTK_SORA_PARTY_BIN=0)\n"); return false; }
    if (!p || !*p || !strcmp(p, "1")) p = "D:/SoraBotW/data/hud/party.bin";
    long n = 0;
    g_pt = read_all(p, &n);
    if (!g_pt) { LOG("[sora-hud] no %s: no party gauges\n", p); return false; }
    g_pth = (const PtHdr *)g_pt;
    if (n <= (long)sizeof(PtHdr) || memcmp(g_pt, "SKPT", 4) || g_pth->ver != 1 || !g_pth->n_grp || g_pth->n_grp > 64 ||
        !g_pth->n_frames || g_pth->n_frames > 65536 || g_pth->n_face < 2 || g_pth->n_face > PT_MAX_FACE || !g_pth->face_w ||
        !g_pth->face_h || g_pth->face_w > 2048 || g_pth->face_h > 2048 || !g_pth->face_ps2) {
        LOG("[sora-hud] bad %s (need SKPT v1, 2 faces): no party gauges\n", p);
        return false;
    }
    uint64_t parts0 = sizeof(PtHdr) + 16ull * g_pth->n_grp + 20ull * g_pth->n_frames, faces = 4ull * g_pth->face_w * g_pth->face_h * g_pth->n_face;
    if (parts0 + faces > (uint64_t)n) { LOG("[sora-hud] %s truncated: no party gauges\n", p); return false; }
    g_pt_face = (uint32_t)((uint64_t)n - faces);
    g_ptg = (const PtGrp *)(g_pt + sizeof(PtHdr));
    g_ptf = (const PtFrame *)(g_ptg + g_pth->n_grp);
    g_ptp = (const LPart *)(g_pt + parts0);
    uint64_t pend = g_pt_face;   // (s220) the parts end at the face table when there is one
    g_pt_nface = 2, g_pt_ch[0] = 2, g_pt_ch[1] = 3;
    uint32_t to = (uint32_t)g_pth->reserved, tn = 0;
    if (to) {
        if ((uint64_t)to >= parts0 && (uint64_t)to + 8 <= g_pt_face) memcpy(&tn, g_pt + to + 4, 4);
        if ((uint64_t)to < parts0 || (uint64_t)to + 8 > g_pt_face || memcmp(g_pt + to, "SKPC", 4) || tn != g_pth->n_face ||
            tn > PT_MAX_FACE || (uint64_t)to + 8 + 2ull * tn > g_pt_face) {
            LOG("[sora-hud] %s: bad face table at %u: faces 0 / 1 = Donald / Goofy only\n", p, to);
        } else {
            memcpy(g_pt_ch, g_pt + to + 8, 2ull * tn);
            g_pt_nface = tn, pend = to;
        }
    }
    uint64_t nparts = (pend - parts0) / sizeof(LPart);
    for (uint32_t i = 0; i < g_pth->n_grp; i++)
        if (!g_ptg[i].n || (uint64_t)g_ptg[i].first + g_ptg[i].n > g_pth->n_frames || (g_ptg[i].loop != 0xFFFF && g_ptg[i].loop >= g_ptg[i].n)) {
            LOG("[sora-hud] %s: group %u frames out of range: no party gauges\n", p, g_ptg[i].id);
            return false;
        }
    for (uint32_t i = 0; i < g_pth->n_frames; i++)
        if ((uint64_t)g_ptf[i].off + g_ptf[i].n > nparts) { LOG("[sora-hud] %s: frame %u out of range: no party gauges\n", p, i); return false; }
    for (int k = 0; k < PG_N; k++) {
        g_pg[k] = -1;
        for (uint32_t i = 0; i < g_pth->n_grp; i++)
            if (g_ptg[i].id == PG_ID[k]) g_pg[k] = (int)i;
        if (g_pg[k] < 0) { LOG("[sora-hud] %s: no group %#x: no party gauges\n", p, PG_ID[k]); return false; }
    }
    char chs[96] = "";
    for (uint32_t k = 0; k < g_pt_nface; k++) snprintf(chs + strlen(chs), sizeof chs - strlen(chs), "%s%u", k ? " " : "", g_pt_ch[k]);
    LOG("[sora-hud] party.bin loaded: %s, %u groups, %u frames, %llu parts, %u faces %ux%u (KH2 characters %s%s); plate at orb + "
        "%d,%d, member 2 + %d\n", p, g_pth->n_grp, g_pth->n_frames, (unsigned long long)nparts, g_pt_nface, g_pth->face_w,
        g_pth->face_h, chs, g_pt_nface > 2 ? "" : ", a bake from before s220", g_pth->slot_dx, g_pth->slot_dy, g_pth->pitch);
    return true;
}

// ------------------------------------------------------------------ (s321 e1) Mickey's portrait (mkface.bin, 'SKRF' v1)
// sora_hud.c face_load: {magic, ver, w, h} + RGBA8 (KH2's Jiminy journal menu/jmface_ex18, King Mickey); texture 8, drawn in
// place of Sora's face (texture 1) while sora_hud_face_id(2) is set. A missing file = Sora's face stays.
static uint8_t *g_mf;
static uint32_t g_mf_w, g_mf_h;
static int g_mf_state;   // 0 not tried, 1 ready, -1 off / missing / bad (logged once)
static bool mkface_load(void) {
    const char *p = cfg_get("TOTK_SORA_MKFACE_BIN");
    if (p && !strcmp(p, "0")) { LOG("[sora-hud] Mickey's portrait off (TOTK_SORA_MKFACE_BIN=0): Sora's face\n"); return false; }
    if (!p || !*p || !strcmp(p, "1")) p = "D:/SoraBotW/data/hud/mkface.bin";
    long n = 0;
    g_mf = read_all(p, &n);
    if (!g_mf) { LOG("[sora-hud] no %s: Mickey keeps Sora's face on the HUD\n", p); return false; }
    uint32_t w = n > 16 ? ((const uint32_t *)g_mf)[2] : 0, h = n > 16 ? ((const uint32_t *)g_mf)[3] : 0;
    if (n <= 16 || memcmp(g_mf, "SKRF", 4) || !w || !h || w > 2048 || h > 2048 || 16 + 4ull * w * h > (uint64_t)n) {
        LOG("[sora-hud] bad %s: Mickey keeps Sora's face on the HUD\n", p);
        return false;
    }
    g_mf_w = w, g_mf_h = h;
    LOG("[sora-hud] mkface.bin loaded: %s, Mickey's face %ux%u\n", p, w, h);
    return true;
}

// ------------------------------------------------------------------ (s321 e1) the summon portraits (sumface.bin, 'SKSF' v1)
// sora_hud.c sface_load: {magic, ver, n, tile px, atlas w, h, cols} (28 B), n x {i32 l, t, r, b} (the face part's rect in
// PS2 px around the orb plate's anchor), then the RGBA8 atlas (tiles in a grid). Texture 9. A missing / bad file = no orb
// plate at all (an empty plate would look wrong).
static uint8_t *g_sfb;
static struct { uint32_t n, tile, w, h, cols, off; int32_t rect[8][4]; } g_sf;
static int g_sf_state;   // 0 not tried, 1 ready, -1 off / missing / bad (logged once)
static bool sface_load(void) {
    const char *p = cfg_get("TOTK_SORA_SUMFACE_BIN");
    if (p && !strcmp(p, "0")) { LOG("[sora-hud] summon orb plate off (TOTK_SORA_SUMFACE_BIN=0)\n"); return false; }
    if (!p || !*p || !strcmp(p, "1")) p = "D:/SoraBotW/data/hud/sumface.bin";
    long n = 0;
    g_sfb = read_all(p, &n);
    if (!g_sfb) { LOG("[sora-hud] no %s: no summon orb plate / portrait\n", p); return false; }
    const uint32_t *h = (const uint32_t *)g_sfb;
    uint64_t off = n > 28 ? 28ull + 16ull * h[2] : 0;
    if (n <= 28 || memcmp(g_sfb, "SKSF", 4) || h[1] != 1 || !h[2] || h[2] > 8 || !h[3] || !h[4] || !h[5] || h[4] > 4096 ||
        h[5] > 4096 || !h[6] || off + 4ull * h[4] * h[5] > (uint64_t)n) {
        LOG("[sora-hud] bad %s: no summon orb plate / portrait\n", p);
        return false;
    }
    g_sf.n = h[2], g_sf.tile = h[3], g_sf.w = h[4], g_sf.h = h[5], g_sf.cols = h[6], g_sf.off = (uint32_t)off;
    memcpy(g_sf.rect, g_sfb + 28, 16 * h[2]);
    LOG("[sora-hud] sumface.bin loaded: %s, %u summon faces, atlas %ux%u\n", p, g_sf.n, g_sf.w, g_sf.h);
    return true;
}

// ------------------------------------------------------------------ the knobs (sora_hud.c params_init, TotK names)
static struct {
    float scale, pos_x, pos_y, mp_x, mp_y, hp_px, mp_px, menu_dx, menu_dy, menu_font;
    float en_x, en_y, en_hp, en_min, en_lx, en_ly;   // (s320 lockon) the enemy gauge
    bool en_left;
    float dream_x, dream_y, dream_font, lv_dx, lv_dy;   // (s320 hud2) the dream picker, the level-up panels' shift
    int drive_title;                                    // (s320 hud2) a title group over the Drive page (-1 none)
} P;

static void params_init(void) {
    P.scale = 1, P.pos_x = 60, P.pos_y = 177, P.mp_x = -40, P.mp_y = 31, P.hp_px = 2.0f, P.mp_px = 0.5f;
    P.menu_dx = -56, P.menu_dy = -12, P.menu_font = 21;
    // (s320 lockon) the enemy gauge: sora_hud.c's numbers; LoK ships it top-left (sora.c g_enemy_left 1 with enx / eny 0
    // = sora_hud_enemy_place(24, 22)); KH2's own place = top-right 16,31 (anim group 38 at (498, 31) of the 512 frame)
    P.en_x = 16, P.en_y = 31, P.en_hp = 300, P.en_min = 24, P.en_left = true, P.en_lx = 24, P.en_ly = 22;
    const char *e;
    if ((e = cfg_get("TOTK_SORA_HUD_SCALE")) && *e) P.scale = strtof(e, NULL);
    if ((e = cfg_get("TOTK_SORA_HUD_POS")) && *e) sscanf(e, "%f,%f", &P.pos_x, &P.pos_y);
    if ((e = cfg_get("TOTK_SORA_HUD_MP_POS")) && *e) sscanf(e, "%f,%f", &P.mp_x, &P.mp_y);
    if ((e = cfg_get("TOTK_SORA_HUD_HP_PX")) && *e) P.hp_px = strtof(e, NULL);
    if ((e = cfg_get("TOTK_SORA_HUD_MP_PX")) && *e) P.mp_px = strtof(e, NULL);
    if ((e = cfg_get("TOTK_SORA_MENU_POS")) && *e) sscanf(e, "%f,%f", &P.menu_dx, &P.menu_dy);
    if ((e = cfg_get("TOTK_SORA_MENU_FONT")) && *e) P.menu_font = strtof(e, NULL);
    if ((e = cfg_get("TOTK_SORA_HUD_EN_POS")) && *e) sscanf(e, "%f,%f", &P.en_x, &P.en_y);
    if ((e = cfg_get("TOTK_SORA_HUD_EN_LEFT_POS")) && *e) sscanf(e, "%f,%f", &P.en_lx, &P.en_ly);
    if ((e = cfg_get("TOTK_SORA_HUD_EN_HP")) && *e) P.en_hp = strtof(e, NULL);
    if ((e = cfg_get("TOTK_SORA_HUD_ENEMY_LEFT")) && *e) P.en_left = *e != '0';
    if (!(P.en_hp > 0)) P.en_hp = 300;
    if (!(P.scale > 0)) P.scale = 1;
    if (!(P.menu_font > 0)) P.menu_font = 21;
    // (s320 hud2) sora_hud.c's: the dream message block's centre (256,280 = LoK's GUESS placement), its line height, the
    // level-up panels' shift, the Drive page's title (none: KH2's Drive title group was not found)
    P.dream_x = 256, P.dream_y = 280, P.dream_font = 21, P.lv_dx = 0, P.lv_dy = 0, P.drive_title = -1;
    if ((e = cfg_get("TOTK_SORA_DREAM_POS")) && *e) sscanf(e, "%f,%f", &P.dream_x, &P.dream_y);
    if ((e = cfg_get("TOTK_SORA_DREAM_FONT")) && *e) P.dream_font = strtof(e, NULL);
    if (!(P.dream_font > 0)) P.dream_font = 21;
    if ((e = cfg_get("TOTK_SORA_LVUP_POS")) && *e) sscanf(e, "%f,%f", &P.lv_dx, &P.lv_dy);
    if ((e = cfg_get("TOTK_SORA_MENU_DRIVE_TITLE")) && *e) P.drive_title = atoi(e);
    LOG("[sora-hud] layout: scale %.2f, ring %.0f,%.0f from the picture's bottom-right, mp %.0f,%.0f, hp %.2f / mp %.2f u per point, "
        "menu %+.0f,%+.0f font %.0f\n", P.scale, P.pos_x, P.pos_y, P.mp_x, P.mp_y, P.hp_px, P.mp_px, P.menu_dx, P.menu_dy, P.menu_font);
}

// ------------------------------------------------------------------ the sprites (gaug sheet, PS2 pixel coordinates)
// uv rect l, t, r, b (r == l: a single texel column, stretched) and the sprite's tint (KH2 0xAABBGGRR, 0x80 = 1.0).
typedef struct { float l, t, r, b; uint32_t tint; } Spr;
static const Spr SP_RING_BLACK = {1, 60, 46, 105, 0x80808080};      // sprite 106
static const Spr SP_RING_GREEN = {50, 60, 95, 105, 0x80808080};     // 107
static const Spr SP_RING_RED = {99, 60, 144, 105, 0x80180880};      // 108 (grey arc tinted dark red: the lost-HP ghost)
static const Spr SP_BAR_BLACK = {45, 60, 46, 105, 0x80808080};      // 111 (the ring's cross section, 1 column)
static const Spr SP_BAR_GREEN = {95, 60, 95, 105, 0x80808080};      // 110
static const Spr SP_BAR_RED = {144, 60, 144, 105, 0x80180480};      // 112
static const Spr SP_END_LINE = {189, 49, 234, 52, 0x80808080};      // 109 (the 9 o'clock end cap, sg 91)
static const Spr SP_MP_BG = {183, 49, 185, 59, 0x80540B04};         // 120 (dark navy bar)
static const Spr SP_MP_CAP = {154, 37, 157, 47, 0x80808080};        // 121 (3 px between the bar and the label)
static const Spr SP_MP_LABEL = {157, 37, 181, 47, 0x80C8814D};      // 119 ("mp")
static const Spr SP_MP_FILL = {216, 40, 217, 46, 0x80808080};       // 122 (blue, 6 tall)
static const Spr SP_MP_BG_CHG = {183, 49, 185, 59, 0x80040454};     // 118 (MP Charge: dark red bar)
static const Spr SP_MP_LABEL_CHG = {157, 37, 181, 47, 0x80614CC8};  // 117
static const Spr SP_MP_FILL_CHG = {219, 40, 220, 46, 0x808714A8};   // 123 (pink)
static const Spr SP_FRAME_DISC = {119, 146, 156, 183, 0x40808080};  // 127 (quadrant, faint)
static const Spr SP_FRAME_RIM = {217, 0, 254, 37, 0x80808080};      // 128 (quadrant)
// (s320 lockon) the enemy gauge (sg 63-71, sora_hud.c): the fill and the green pip carry a corner gradient (en_green)
static const Spr SP_EN_FRAME = {183, 49, 185, 59, 0x80212121};      // 80 (dark bar, stretched)
static const Spr SP_EN_CAP = {155, 49, 157, 59, 0x80808080};        // 81 / 73 (2 px end caps)
static const Spr SP_EN_TAB = {155, 49, 180, 59, 0x80808080};        // 79 (the black housing of the pip row, sg 63)
static const Spr SP_EN_FILL = {2, 3, 2, 4, 0x80808080};             // 82 (green, 6 tall)
static const Spr SP_EN_GHOST = {1, 3, 2, 4, 0x80180880};            // 85 (dark red: the life just lost, sg 70)
static const Spr SP_EN_PIP_OFF = {209, 159, 222, 169, 0x80212121};  // 83 (an emptied bar, sg 67)
static const Spr SP_EN_PIP_ON = {209, 148, 222, 158, 0x80808080};   // 84 (a bar left, sg 68)
#define EN_LEN 199.0f   // one full bar (sg 69)

#define RING_OUT 45.0f
#define RING_IN 37.0f
#define RING_MID 41.0f
#define RING_ARC (0.75f * 6.2831853f * RING_MID)   // the 3/4 ring's length along its middle
#define FRAME_R 37.0f
#define FACE_R 34.0f

// ------------------------------------------------------------------ quads (sora_hud.c, unchanged maths)
typedef struct { float x, y, u, v, r, g, b, a, lx, ly; } Vtx;   // target NDC, uv 0..1, colour, HUD-local position
#define MAX_VTX (6 * 1280)  // (s320 lockon: was 320; + the lock-on icons' parts and the enemy gauge; s320 hud2: 480 -> 960,
                            // + 4 level-up panels, the Drive gauge, the dream picker, the Drive page; s321 e1: 1280, + the
                            // 2 party plates, the summon orb plate)
static Vtx g_vtx[MAX_VTX];
static int g_nvtx;
typedef struct { int first, n, tex; float pc[4]; } Batch;   // pc = (cut, L, rmid, mode)
#define MAX_BATCH 192   // (s320 lockon: was 32; the icons add one per additive / alpha change; s320 hud2: 64 -> 128; s321 e1:
                        // 192, the party plates add ~5 each, the orb plate 2)
static Batch g_batch[MAX_BATCH];
static int g_nbatch;

static struct { float ox, oy, unit, W, H; } T;   // origin in target px, HUD unit in px, target size

static void batch_begin(int tex, float cut, float L, float mode) {
    if (g_nbatch >= MAX_BATCH) return;
    Batch *b = &g_batch[g_nbatch++];
    b->first = g_nvtx, b->n = 0, b->tex = tex;
    b->pc[0] = cut, b->pc[1] = L, b->pc[2] = RING_MID, b->pc[3] = mode;
}

static void vtx(float lx, float ly, float u, float v, const float c[4]) {
    if (g_nvtx >= MAX_VTX || !g_nbatch) return;
    Vtx *o = &g_vtx[g_nvtx++];
    float px = T.ox + lx * T.unit, py = T.oy + ly * T.unit;
    o->x = px / T.W * 2 - 1, o->y = py / T.H * 2 - 1;
    o->u = u, o->v = v, o->r = c[0], o->g = c[1], o->b = c[2], o->a = c[3], o->lx = lx, o->ly = ly;
    g_batch[g_nbatch - 1].n++;
}

// A quad at HUD-local (x0, y0)-(x1, y1) (x0 > x1 or y0 > y1 mirrors the sprite, as KH2's sprite parts do) showing the
// sheet sprite s (tinted). Texel coordinates: PS2 pixels * the sheet's scale; a zero-width rect samples its column.
static void quad(const Spr *s, float x0, float y0, float x1, float y1) {
    float sc = (float)g_img[0].w / 512.0f, W = (float)g_img[0].w, H = (float)g_img[0].h;
    float u0 = s->l * sc / W, u1 = s->r * sc / W, v0 = s->t * sc / H, v1 = s->b * sc / H;
    if (s->r == s->l) u0 = u1 = (s->l * sc + 0.5f) / W;
    if (s->b == s->t) v0 = v1 = (s->t * sc + 0.5f) / H;
    float c[4] = {(s->tint & 0xFF) / 128.0f, ((s->tint >> 8) & 0xFF) / 128.0f, ((s->tint >> 16) & 0xFF) / 128.0f,
                  ((s->tint >> 24) & 0xFF) / 128.0f};
    vtx(x0, y0, u0, v0, c), vtx(x1, y0, u1, v0, c), vtx(x1, y1, u1, v1, c);
    vtx(x0, y0, u0, v0, c), vtx(x1, y1, u1, v1, c), vtx(x0, y1, u0, v1, c);
}

// The ring's three quadrants (sprite groups 91 / 93 / 95): top-left as drawn, top-right X-mirrored, bottom-right
// XY-mirrored; the bottom-left quadrant is open (the bar enters there).
static void ring(const Spr *arc) {
    quad(arc, -RING_OUT, -RING_OUT, 0, 0);
    quad(arc, RING_OUT, -RING_OUT, 0, 0);
    quad(arc, RING_OUT, RING_OUT, 0, 0);
}
// The straight bar (sprite groups 92 / 94 / 96): the cross-section column from x = -L to 0, Y-mirrored so the ring's
// top-edge cross section lands at the bottom (y 37..45).
static void bar(const Spr *col, float L) { quad(col, -L, RING_OUT, 0, 0); }

// ------------------------------------------------------------------ (s320 lockon) the enemy gauge (sora_hud.c en_draw)
static void col4(uint32_t c, float o[4]);
static void quad_c(const Spr *s, float x0, float y0, float x1, float y1, const float c[4][4]) {   // corners TL TR BR BL
    float sc = (float)g_img[0].w / 512.0f, W = (float)g_img[0].w, H = (float)g_img[0].h;
    float u0 = s->l * sc / W, u1 = s->r * sc / W, v0 = s->t * sc / H, v1 = s->b * sc / H;
    if (s->r == s->l) u0 = u1 = (s->l * sc + 0.5f) / W;
    if (s->b == s->t) v0 = v1 = (s->t * sc + 0.5f) / H;
    vtx(x0, y0, u0, v0, c[0]), vtx(x1, y0, u1, v0, c[1]), vtx(x1, y1, u1, v1, c[2]);
    vtx(x0, y0, u0, v0, c[0]), vtx(x1, y1, u1, v1, c[2]), vtx(x0, y1, u0, v1, c[3]);
}
static void en_green(const Spr *s, float x0, float y0, float x1, float y1) {   // L/T 8007E794, R/B 8001BD23 (pquad's rule)
    float g1[4], g2[4], c[4][4];
    col4(0x8007E794, g1), col4(0x8001BD23, g2);
    for (int j = 0; j < 4; j++) c[0][j] = g1[j], c[2][j] = g2[j], c[1][j] = c[3][j] = (g1[j] + g2[j]) * 0.5f;
    quad_c(s, x0, y0, x1, y1, c);
}

// render thread: the ghost of the life just lost (t = KH2 frames since the hit: sora_hud.c counts presents, here wall
// time x 60 as the gauge's own clocks)
static struct { float ghost, last, max, t; bool valid; } E;

// left: T.ox = the picture's left edge + x, the bar placed by its left end (sora_hud.c s92); else by its right end
static void en_draw(float life, float max, bool left, float dt60) {
    float per = P.en_hp;
    int nb = (int)ceilf(max / per), b = life > 0 ? (int)ceilf(life / per) : 1;
    if (nb < 1) nb = 1;
    if (b > nb) b = nb;
    float base = per * (float)(b - 1), cap = b == nb ? max - base : per;
    float L = nb > 1 ? EN_LEN : fminf(EN_LEN, fmaxf(P.en_min, max * EN_LEN / per));
    if (left) T.ox += (L + 2.0f) * T.unit;   // (s92: the bar spans -L-2 .. +2 around its origin, the pips and tab inside)
    float frac = fminf(fmaxf((life - base) / cap, 0), 1);
    // the ghost starts at the life before the first hit of a run; a hit while it shows restarts its clock
    if (!E.valid || E.max != max || life > E.last) E.ghost = life, E.t = 91, E.max = max, E.valid = true;
    else if (life < E.last) {
        if (E.t > 90) E.ghost = E.last;
        E.t = 0;
    }
    E.last = life;
    if (E.t <= 90) E.t += dt60;
    float gfrac = fminf(fmaxf((E.ghost - base) / cap, frac), 1);   // (a ghost from the bar above shows this bar full)

    batch_begin(0, 0, 0, 0);
    if (nb > 1) {
        quad(&SP_EN_TAB, -23, 3, 2, 13);
        for (int k = 1; k < nb && k <= 16; k++) {
            float x1 = -20 - 11.0f * (float)(k - 1), x0 = x1 - 13;
            if (k < b) en_green(&SP_EN_PIP_ON, x0, 3, x1, 13);
            else quad(&SP_EN_PIP_OFF, x0, 3, x1, 13);
        }
    }
    quad(&SP_EN_FRAME, -L, -5, 0, 5);
    quad(&SP_EN_CAP, -L - 2, -5, -L, 5), quad(&SP_EN_CAP, 2, -5, 0, 5);
    if (E.t <= 90 && gfrac > frac) {
        float k = E.t <= 10 ? 2.0f - E.t / 10.0f : 1.0f, a = E.t <= 60 ? 1.0f : 1.0f - (E.t - 60) / 30.0f, c[4][4];
        col4(SP_EN_GHOST.tint, c[0]);
        c[0][0] *= k, c[0][1] *= k, c[0][2] *= k, c[0][3] *= a;
        for (int j = 1; j < 4; j++) memcpy(c[j], c[0], sizeof c[0]);
        batch_begin(0, -L * gfrac, 0, 2);
        quad_c(&SP_EN_GHOST, -L, -3, 0, 3, c);
    }
    if (frac > 0) {
        batch_begin(0, -L * frac, 0, 2);
        en_green(&SP_EN_FILL, -L, -3, 0, 3);
    }
}

// ------------------------------------------------------------------ the command menu (textures 2 = comw sheet, 3 = labels)
static void col4(uint32_t c, float o[4]) {
    o[0] = (c & 0xFF) / 128.0f, o[1] = ((c >> 8) & 0xFF) / 128.0f, o[2] = ((c >> 16) & 0xFF) / 128.0f, o[3] = ((c >> 24) & 0xFF) / 128.0f;
}

// one baked part at menu-local (x, y): a corner colour = the mean of its side and its top / bottom colour (KH2's
// bilinear sprite colouring, hudbake Render)
static void cquad(const CPart *p, float x, float y) {
    float sc = (float)g_cimg[0].w / 512.0f, W = (float)g_cimg[0].w, H = (float)g_cimg[0].h;
    float u0 = p->l * sc / W, u1 = p->r * sc / W, v0 = p->t * sc / H, v1 = p->b * sc / H;
    if (p->r == p->l) u0 = u1 = (p->l * sc + 0.5f) / W;
    if (p->b == p->t) v0 = v1 = (p->t * sc + 0.5f) / H;
    float cl[4], ct[4], cr[4], cb[4], c00[4], c10[4], c11[4], c01[4];
    col4(p->col[0], cl), col4(p->col[1], ct), col4(p->col[2], cr), col4(p->col[3], cb);
    for (int k = 0; k < 4; k++)
        c00[k] = (cl[k] + ct[k]) * 0.5f, c10[k] = (cr[k] + ct[k]) * 0.5f, c11[k] = (cr[k] + cb[k]) * 0.5f, c01[k] = (cl[k] + cb[k]) * 0.5f;
    float x0 = x + p->x0, y0 = y + p->y0, x1 = x + p->x1, y1 = y + p->y1;
    vtx(x0, y0, u0, v0, c00), vtx(x1, y0, u1, v0, c10), vtx(x1, y1, u1, v1, c11);
    vtx(x0, y0, u0, v0, c00), vtx(x1, y1, u1, v1, c11), vtx(x0, y1, u0, v1, c01);
}

static void sgroup(int id, float x, float y) {   // a baked animation group (its steady frame) at menu-local (x, y)
    for (uint32_t g = 0; g < g_ncgrp; g++) {
        if (g_cgrp[g].id != id) continue;
        const CPart *p = (const CPart *)(g_cparts + g_cgrp[g].off);
        for (uint32_t i = 0; i < g_cgrp[g].n; i++) cquad(&p[i], x, y);
        return;
    }
}

// Labels are queued while the sprites are emitted and drawn after them (one texture switch): a label's atlas strip
// at the row + (10, -8), P.menu_font PS2 px tall, tinted by the KH2 text colour.
static struct { int id; float x, y; uint32_t col; } g_lab[24];   // (s320 hud2: 24 as LoK)
static int g_nlab;

static void label(int id, float x, float y, uint32_t col) {
    if (id < 0 || id >= g_nclabel || g_nlab >= (int)(sizeof g_lab / sizeof g_lab[0])) return;
    g_lab[g_nlab].id = id, g_lab[g_nlab].x = x, g_lab[g_nlab].y = y, g_lab[g_nlab].col = col, g_nlab++;
}

static void labels_flush(void) {
    if (!g_nlab) return;
    batch_begin(3, 0, 0, 0);
    float W = (float)g_cimg[1].w, H = (float)g_cimg[1].h;
    for (int i = 0; i < g_nlab; i++) {
        const CLabel *l = &g_clabel[g_lab[i].id];
        if (!l->w || !l->h) continue;
        float k = P.menu_font / (float)l->h, x0 = g_lab[i].x + 10, y0 = g_lab[i].y - P.menu_font * 0.583f,
              x1 = x0 + l->w * k, y1 = y0 + l->h * k;
        float u0 = l->x / W, v0 = l->y / H, u1 = (l->x + l->w) / W, v1 = (l->y + l->h) / H, c[4];
        col4(g_lab[i].col, c);
        vtx(x0, y0, u0, v0, c), vtx(x1, y0, u1, v0, c), vtx(x1, y1, u1, v1, c);
        vtx(x0, y0, u0, v0, c), vtx(x1, y1, u1, v1, c), vtx(x0, y1, u0, v1, c);
    }
    g_nlab = 0;
}

// KH2's text colours (hud_kh2 entry state 0 = normal), plain / selected row
#define COL_PLAIN 0x80B4B4B4u
#define COL_SEL 0x80E6E6E6u

// the frame's left edge in HUD units: centred 512 wide on the picture, then KH2 PC's widescreen shift of -85; narrower
// than 16:9 keeps the 16:9 place (sora_hud.c menu_left_u)
static float menu_left_u(float vw, float vh) {
    const float u169 = (vh * 16.0f / 9.0f / T.unit - 512.0f) * 0.5f - 85.0f;
    float u = (vw / T.unit - 512.0f) * 0.5f - 85.0f;
    return u < u169 ? u169 : u;
}

// (s320 magic) KH2's text colours by entry state (sora_hud.c COL_ST / SEL_ST: 2 = below the MP cost, orange; 5 greyed)
static const uint32_t COL_ST[6] = {0x80B4B4B4, 0x80B4B4B4, 0x800079B7, 0x80B4B4B4, 0x80B4B4B4, 0x80646464};
static const uint32_t SEL_ST[6] = {0x80E6E6E6, 0x80E6E6E6, 0x8000A7FF, 0x80E6E6E6, 0x80E6E6E6, 0x80969696};
#define ST(tab, s) ((tab)[(s) < 6 ? (s) : 0])

// sora_hud.c menu_draw: background (group 6), title (18), the rows (9 selected + 45 icon frame + the icon 37 / 41 / 39 / 44
// + 20 cursor, else 16 plain / 11 last), labels 0..3 = Attack Magic Items Drive. (s320 magic) With a fresh page from the
// driver (pg != NULL): the top rows' entry states, the Magic page one level right (title 60, rows 57 selected / 59 plain /
// 58 last, the cursor on the open page only), or the shortcut page (title 65, rows 67 69 68 66) instead of the top.
// Without one: the top page alone at state 0, exactly as before.
// (s320 abilcmd) the menu's place in target px, set by menu_draw, read once by the camp layer in the same present
static float g_mxf[3];
static int g_mxf_ok;
int sora_hud_menu_xform(float xf[3]) {
    int r = g_mxf_ok;
    if (r) xf[0] = g_mxf[0], xf[1] = g_mxf[1], xf[2] = g_mxf[2];
    g_mxf_ok = 0;
    return r;
}

// (s320 world) KH2's Reaction Command slot, Sora in BotW runtime/sora_hud.c (s134 rcslot) sora_hud_menu_rc + rc_draw, the
// same numbers: comw group 2 (offered) / 4 (flash over it) at menu-local (36, 377 - 22 nv), the icon label at RC_ICON_X
// (GUESS there: +10 in labels_flush = 25, the circle's left edge), colour 0x80808080. The name's quads go to the camp layer
// (sora_camp_rc_text), which draws them after the HUD in a present where rc_draw drew the slot (sora_hud_menu_rc_drawn).
// (s321 e1) nv = the visible top rows (sora_hud_menu_rows' mask, the pane's rows): the slot sits right above the title
// (377 - 22 nv), and sora_hud_menu_rc_drawn returns 1 + (4 - nv) so the camp layer moves the name 22 x (4 - nv) down with it
// (LoK rc_draw's dy).
#define RC_ICON_X 15.0f
static struct { int state, icon; uint64_t at; } g_rc_in;
static int g_rc_drawn;
static bool grp_has(int id) {
    for (uint32_t g = 0; g < g_ncgrp; g++)
        if (g_cgrp[g].id == id) return true;
    return false;
}
SORA_HUD_API int sora_hud_menu_rc(int state, int icon_label, const struct SoraTkQuad *q, int n) {
    static int said;
    plat_mutex_lock(&g_lock);
    g_rc_in.state = state, g_rc_in.icon = icon_label, g_rc_in.at = plat_now_ns();
    plat_mutex_unlock(&g_lock);
    sora_camp_rc_text(state > 0 ? q : NULL, state > 0 ? n : 0);
    if (state > 0 && !said) said = 1, LOG("[sora-hud] reaction command slot from the driver (sora_hud_menu_rc)\n");
    if (g_cmd_state == 0) return -1;   // (cmd.bin not read yet: ask again)
    return g_cmd_state == 1 && state > 0 && grp_has(2) && icon_label >= 0 && icon_label < g_nclabel;
}
int sora_hud_menu_rc_drawn(void) {
    int r = g_rc_drawn;
    g_rc_drawn = 0;
    return r;
}
static void rc_draw(int nv) {
    int state, icon;
    plat_mutex_lock(&g_lock);
    bool on = g_rc_in.state > 0 && plat_now_ns() - g_rc_in.at < DIM_STALE_NS;
    state = g_rc_in.state, icon = g_rc_in.icon;
    plat_mutex_unlock(&g_lock);
    if (!on || g_cmd_state != 1 || !grp_has(2) || icon < 0 || icon >= g_nclabel) return;
    float y = hpm_rc_y(nv);
    batch_begin(2, 0, 0, 0);
    sgroup(2, 36, y);
    if (state == 2) sgroup(4, 36, y);   // (LoK GUESS: the use flash is an additive burst)
    label(icon, RC_ICON_X, y, 0x80808080);
    labels_flush();
    g_rc_drawn = hpm_rc_drawn(nv);
}

// (s321 e1) the button pane rows to draw now (0 = the normal menu), a snapshot in *o (sora_hud.c pad_rows)
static int pad_rows(PadIn *o) {
    plat_mutex_lock(&g_lock);
    *o = g_pad_in;
    plat_mutex_unlock(&g_lock);
    if (o->n <= 0 || plat_now_ns() - o->at > DIM_STALE_NS) return 0;
    if (g_nclabel < PAD_LABELS) {
        static int warned;
        if (!warned) warned = 1, LOG("[sora-hud] button pane needs cmd.bin labels 28..35 (this bake has %d): the normal menu stays\n", g_nclabel);
        return 0;
    }
    return o->n;
}
// sora_hud.c pad_draw: the frame, the top page's title (LoK GUESS: pane 14's title style is not traced), each row plain (no
// cursor: KH2's button panes fire on the button itself), the button icon then the label
static void pad_draw(const PadIn *p) {
    const float x = 28;
    const int n = p->n;
    sgroup(6, x, 322);
    sgroup(18, x, hpm_title_y(n));
    for (int i = 0; i < n; i++) {
        float y = hpm_row_y(n, i);
        sgroup(i == n - 1 ? 11 : 16, x, y);
        label(p->btn[i], x + PAD_GX, y, 0x80808080);   // (the icon keeps its own colours)
        label(p->lab[i], x + PAD_TX, y, ST(COL_ST, p->st[i]));
    }
    labels_flush();
}

static void menu_draw(int cursor, const SoraHudPage *pg, float vx, float vy, float vw, float vh) {
    static const int ICON[4] = {37, 41, 39, 44};   // Attack, Magic, Items, Drive (KH2 CmdIcon 0x25 0x29 0x27 0x2C)
    static const int SC_G[4] = {67, 69, 68, 66};
    float sox = T.ox, soy = T.oy;
    T.ox = vx + (menu_left_u(vw, vh) + P.menu_dx) * T.unit;
    T.oy = vy + vh - (416.0f - P.menu_dy) * T.unit;
    g_mxf[0] = T.ox, g_mxf[1] = T.oy, g_mxf[2] = T.unit, g_mxf_ok = 1;   // (s320 abilcmd: sora_hud_menu_xform)
    batch_begin(2, 0, 0, 0);
    const float x = 28;
    const int n = 4;
    {   // (s321 e1, LoK s119 mkmenu) Mickey's / FPS Mode's button pane instead of the pages
        static int was;
        PadIn pin;
        int np = pad_rows(&pin);
        if (!!np != was) was = !!np, LOG("[sora-hud] button pane %s\n", np ? "drawn (instead of the command menu)" : "off");
        if (np) {
            pad_draw(&pin);
            rc_draw(np);
            T.ox = sox, T.oy = soy;
            return;
        }
    }
    sgroup(6, x, 322);
    if (pg && pg->shortcut) {
        sgroup(65, x, 388 - 22 * 4);
        for (int i = 0; i < 4; i++) {
            float y = 410 - 22 * 4 + 22 * i;
            sgroup(SC_G[i], x, y);
            if (pg->sc_label[i] >= 0) label(pg->sc_label[i], x, y, ST(COL_ST, pg->sc_state[i]));
        }
        labels_flush();
        rc_draw(4);   // (s320 world: LoK draws the RC slot over every page)
        T.ox = sox, T.oy = soy;
        return;
    }
    bool sub = pg && (pg->sub == 1 || pg->sub == 2) && pg->n_sub > 0;   // (s320 abilcmd: 2 = the same look, no title)
    // (s321 e1, LoK s111 roxcmd / s137 smenu) only the rows of the mask, packed (default all 4 = exactly as before)
    int pos[4];
    const int nv = hpm_rows(g_top_mask, pos);
    sgroup(18, x, hpm_title_y(nv));
    for (int i = 0; i < n; i++) {
        if (pos[i] < 0) continue;
        float y = hpm_row_y(nv, pos[i]);
        int st = pg ? pg->top_state[i] : 0;
        if (i == cursor) {
            sgroup(9, x + 8, y), sgroup(45, x + 8, y), sgroup(ICON[i], x + 8, y);
            if (!sub) sgroup(20, x + 8, y);
            label(g_top_lab[i], x + 8, y, pg ? ST(SEL_ST, st) : COL_SEL);   // (s320 hud2: sora_hud_menu_top)
        } else {
            sgroup(pos[i] == nv - 1 ? 11 : 16, x, y);
            label(g_top_lab[i], x, y, pg ? ST(COL_ST, st) : COL_PLAIN);
        }
    }
    if (sub) {   // KH2 stacks the pages: the Magic page (16 right) drawn whole over the top page, after its labels
        labels_flush();
        batch_begin(2, 0, 0, 0);
        int ns = pg->n_sub;
        float xs = x + 16;
        int title = pg->sub == 1 ? 60 : P.drive_title;   // (group 60 = the MAGIC title; LoK sora_hud.c: the Drive page has none
        if (title >= 0) sgroup(title, xs, 388 - 22 * ns);   // unless TOTK_SORA_MENU_DRIVE_TITLE)
        for (int i = 0; i < ns; i++) {
            float y = 410 - 22 * ns + 22 * i;
            bool sel = i == pg->sub_cursor;
            sgroup(sel ? 57 : i == ns - 1 ? 58 : 59, xs + (sel ? 8 : 0), y);
            if (sel) sgroup(20, xs + 8, y);
            label(pg->sub_label[i], xs + (sel ? 8 : 0), y, ST(sel ? SEL_ST : COL_ST, pg->sub_state[i]));
        }
    }
    labels_flush();
    rc_draw(nv);   // (s320 world: the RC slot, LoK sora_hud.c menu_draw's last step; s321 e1: over the visible rows)
    T.ox = sox, T.oy = soy;
}

// ------------------------------------------------------------------ (s320 hud2) baked frames, the Drive gauge, dream, level-up
// a baked frame's parts around T.ox / T.oy on the gauge sheet (texture 0, PS2 px of 512 x 256); mode 6 = the Drive fill's
// sector clip at cut. Corner colours as pquad. addit: a part with blend 1 draws additive (mode 4) in a batch of its own,
// as the lock-on icon's, where mode is 0. (s321 e1) sora_hud.c lp_parts whole: tex 7 = a party face (PS2 px of face_ps2,
// row g_lp_face of texture 7's stack), mode 5 = the party arc clip at cut (radians from 6 o'clock).
static int g_lp_face;   // the face row lp_parts draws (render thread: party_draw sets it before a face)
static void lp_parts(const LPart *parts0, const PtFrame *fr, int tex, int mode, float cut, bool addit) {
    bool face = tex == 7;
    float W = face ? (float)g_pth->face_w : (float)g_img[0].w, H = face ? (float)g_pth->face_h : (float)g_img[0].h;
    float sc = face ? W / (float)g_pth->face_ps2 : W / 512.0f, vo = 0;
    if (face) vo = (float)g_lp_face * (float)(g_pth->face_h + PT_FACE_GAP), H = (float)g_pt_nface * (float)(g_pth->face_h + PT_FACE_GAP);
    batch_begin(tex, cut, 0, (float)mode);
    float cur = (float)mode;
    const LPart *p = parts0 + fr->off;
    for (uint32_t i = 0; i < fr->n; i++, p++) {
        float want = addit && mode == 0 && p->blend ? 4.0f : (float)mode;
        if (want != cur) batch_begin(tex, cut, 0, cur = want);
        float u0 = p->l * sc / W, u1 = p->r * sc / W, v0 = (p->t * sc + vo) / H, v1 = (p->b * sc + vo) / H;
        if (p->r == p->l) u0 = u1 = (p->l * sc + 0.5f) / W;
        if (p->b == p->t) v0 = v1 = (p->t * sc + 0.5f + vo) / H;
        float cl[4], ct[4], cr[4], cb[4], c[4][4];
        col4(p->col[0], cl), col4(p->col[1], ct), col4(p->col[2], cr), col4(p->col[3], cb);
        for (int j = 0; j < 4; j++)
            c[0][j] = (cl[j] + ct[j]) * 0.5f, c[1][j] = (cr[j] + ct[j]) * 0.5f, c[2][j] = (cr[j] + cb[j]) * 0.5f, c[3][j] = (cl[j] + cb[j]) * 0.5f;
        vtx(p->x[0], p->y[0], u0, v0, c[0]), vtx(p->x[1], p->y[1], u1, v0, c[1]), vtx(p->x[2], p->y[2], u1, v1, c[2]);
        vtx(p->x[0], p->y[0], u0, v0, c[0]), vtx(p->x[2], p->y[2], u1, v1, c[2]), vtx(p->x[3], p->y[3], u0, v1, c[3]);
    }
}

// KH2's Drive tick (re:0x1816C0 per LoK; sora_hud.c drive_draw): first shown = the plate's intro (21) then 23 (26 while MP
// Charge runs); a change of bars restarts the digit (28 + bars) and a gain plays the bar-up effect (22) once; the full
// effect (20) loops while bars = max. The fill (25, its steady frame) is cut by mode 6 at 0.004014257 x points (full: 200).
typedef struct { int g, next; double t; } DrAn;   // DG_* now and after a one-shot (-1 none); t = KH2 frames (60 Hz)
static struct {
    bool shown, full, sum;
    int bars;
    DrAn plate, digit;
    double barup_t, full_t;   // KH2 frames into ag 22 (< 0: not playing) / ag 20
} DR;

static void dr_set(DrAn *a, int g, int next) { a->g = g, a->next = next, a->t = 0; }
static const PtFrame *dr_frame(DrAn *a) {   // a one-shot goes on to its next group, a loop wraps
    const PtGrp *g = &g_drg[g_dg[a->g]];
    if (a->t >= g->n && g->loop == 0xFFFF && a->next >= 0) {
        a->t -= g->n, a->g = a->next, a->next = -1;
        g = &g_drg[g_dg[a->g]];
    }
    if (a->t >= g->n && g->loop != 0xFFFF) a->t = g->loop + fmod(a->t - g->loop, (double)(g->n - g->loop));
    int f = (int)a->t;
    return &g_drf[g->first + (f < g->n ? f : g->n - 1)];
}
static const PtFrame *dr_at(int dg, double t) {   // a group's frame at clock t (looping groups wrap, one-shots hold)
    DrAn a = {dg, -1, t};
    return dr_frame(&a);
}

// (s321 e1, LoK s139 sumplate) KH2's summon orb plate (FUN_140180e00 / FUN_14017f210 per LoK): group 154 (fade in) -> 155
// (loop) while a summon is out, 156 (fade out) when it ends; the summon's own face (its 'face' sprite, priority 13000 over
// the plate's 7000) sits at the plate's anchor, drawn plain. Plate at the orb, anchor = orb + (ax, ay). sora_hud.c orb_draw.
static struct { bool on, out; int id; DrAn an; } ORB;
static void orb_draw(double dt60, bool gauge) {
    if (!gauge) { ORB.on = false; return; }   // (the gauge is hidden: the plate goes at once)
    int sid = g_sf_id;
    int want = g_dg_orb && g_sf_state == 1 && sid > 0 && (uint32_t)sid <= g_sf.n ? sid : 0;
    if (want && (!ORB.on || ORB.out)) {
        ORB.on = true, ORB.out = false, ORB.id = want, dr_set(&ORB.an, DG_ORB_IN, DG_ORB);
        LOG("[sora-hud] summon orb plate: in (face %d)\n", want);
    } else if (want && ORB.on) ORB.id = want;
    else if (!want && ORB.on && !ORB.out) {
        ORB.out = true, dr_set(&ORB.an, DG_ORB_OUT, -1);
        LOG("[sora-hud] summon orb plate: out\n");
    }
    if (!ORB.on) return;
    ORB.an.t += dt60;
    if (ORB.out && ORB.an.t >= g_drg[g_dg[DG_ORB_OUT]].n) { ORB.on = false; return; }
    const PtFrame *pf = dr_frame(&ORB.an);
    lp_parts(g_drp, pf, 0, 0, 0, true);
    // the face: the plate's anchor colour alpha (0x80 = opaque) fades it with the plate (LoK GUESS: not traced in KH2's exe)
    float a = (float)(pf->col >> 24) / 128.0f, sox = T.ox, soy = T.oy;
    if (a > 1) a = 1;
    int i = ORB.id - 1;
    const int32_t *r = g_sf.rect[i];
    T.ox = sox + pf->ax * T.unit, T.oy = soy + pf->ay * T.unit;
    float uv[4];
    hpm_sface_uv(ORB.id, g_sf.cols, g_sf.tile, g_sf.w, g_sf.h, uv);
    const float u0 = uv[0], v0 = uv[1], u1 = uv[2], v1 = uv[3];
    float c[4] = {1, 1, 1, a};
    batch_begin(9, 0, 0, 0);
    vtx((float)r[0], (float)r[1], u0, v0, c), vtx((float)r[2], (float)r[1], u1, v0, c), vtx((float)r[2], (float)r[3], u1, v1, c);
    vtx((float)r[0], (float)r[1], u0, v0, c), vtx((float)r[2], (float)r[3], u1, v1, c), vtx((float)r[0], (float)r[3], u0, v1, c);
    T.ox = sox, T.oy = soy;
}

// around the ring centre (T.ox, T.oy) = KH2's orb; charge = MP Charge runs; dt60 = KH2 frames since the last present
static void drive_draw(int state, int bars, int fill, int max, bool charge, double dt60) {
    if (!state || max <= 0) {
        if (DR.shown) LOG("[sora-hud] drive: hidden\n");
        DR.shown = false;
        orb_draw(dt60, false);   // (s321 e1, LoK s139: the orb plate goes with the gauge)
        return;
    }
    bool sum = state == 2 && g_dg_sum;   // (LoK s137) a summon is out: KH2's drive state 3 art
    bool full = bars >= max && !sum;
    int plate = sum ? DG_SPLATE : charge ? DG_CHARGE : DG_PLATE;
    const int dig0 = sum ? DG_SDIGIT0 : DG_DIGIT0;
    if (DR.shown && sum != DR.sum) {   // KH2 sets the plate / fill / digit groups at once when the state changes
        DR.sum = sum, DR.barup_t = -1, DR.full = full, DR.full_t = 0, DR.bars = bars;
        dr_set(&DR.plate, plate, -1), dr_set(&DR.digit, dig0 + bars, -1);
        LOG("[sora-hud] drive: %s plate\n", sum ? "summon (KH2 drive state 3)" : "normal");
    }
    if (!DR.shown) {
        DR.shown = true, DR.sum = sum, DR.bars = bars, DR.full = full, DR.barup_t = -1, DR.full_t = 0;
        dr_set(&DR.plate, sum ? plate : DG_INTRO, plate), dr_set(&DR.digit, dig0 + bars, -1);
        LOG("[sora-hud] drive: shown (intro), %d bars + %d of %d%s\n", bars, fill, max, full ? " FULL" : "");
    } else {
        if (DR.plate.g == DG_INTRO) DR.plate.next = plate;
        else if (DR.plate.g != plate) dr_set(&DR.plate, plate, -1);
        if (bars != DR.bars) {
            if (bars > DR.bars && !sum) DR.barup_t = 0;
            LOG("[sora-hud] drive: bars %d -> %d%s\n", DR.bars, bars, bars > DR.bars ? " (bar-up fx)" : "");
            DR.bars = bars, dr_set(&DR.digit, dig0 + bars, -1);
        }
        if (full != DR.full) LOG("[sora-hud] drive: %s\n", full ? "FULL (fx 20 on)" : "not full"), DR.full = full, DR.full_t = 0;
    }
    DR.plate.t += dt60, DR.digit.t += dt60, DR.full_t += dt60;
    if (DR.barup_t >= 0 && (DR.barup_t += dt60) >= g_drg[g_dg[DG_BARUP]].n) DR.barup_t = -1;
    // the plate at the orb, its children at the plate's anchor
    float sox = T.ox, soy = T.oy;
    const PtFrame *pf = dr_frame(&DR.plate);
    lp_parts(g_drp, pf, 0, 0, 0, true);
    T.ox = sox + pf->ax * T.unit, T.oy = soy + pf->ay * T.unit;
    {
        const PtGrp *g = &g_drg[g_dg[sum ? DG_SFILL : DG_FILL]];
        float ang = 0.004014257f * (float)(full ? 200 : fill);
        lp_parts(g_drp, &g_drf[g->first + (g->loop != 0xFFFF ? g->loop : g->n - 1)], 0, 6, ang, false);
        if (g_nbatch) g_batch[g_nbatch - 1].pc[1] = 50, g_batch[g_nbatch - 1].pc[2] = 100;   // (the mask's pivot from the anchor)
    }
    float ax = T.ox, ay = T.oy;
    T.ox = ax + (float)g_drh->digit_x * T.unit, T.oy = ay + (float)g_drh->digit_y * T.unit;
    lp_parts(g_drp, dr_frame(&DR.digit), 0, 0, 0, true);
    T.ox = ax, T.oy = ay;
    if (DR.barup_t >= 0) lp_parts(g_drp, dr_at(DG_BARUP, DR.barup_t), 0, 0, 0, true);
    if (full) lp_parts(g_drp, dr_at(DG_FULL, DR.full_t), 0, 0, 0, true);
    T.ox = sox, T.oy = soy;
    orb_draw(dt60, true);   // (s321 e1, LoK s139: the summon's orb plate + face, over the digits as KH2's 7000 / 13000 priorities)
}

// ------------------------------------------------------------------ (s321 e1) the party plates (render thread)
// sora_hud.c party_draw (s57 + s220): KH2's GaugeFriend tick (re:0x182730 per LoK): state 0 normal / 1 low (HP <= max HP / 4
// in integers) / 2 KO (HP 0). First shown = the intro (71), then the state's plate (72 / 67); a loss = the hit (70) + the
// track restarted at the HP before it (64) + the hurt face; a gain = the state's plate and face, no track; member 2 slides
// down (73) when member 1 is not shown and back up (74) when he is again. The HP / MP / track arcs = their group's steady
// frame clipped by shader mode 5 at ratio x pi (KH2's CIRCLE_MASK). Clocks = KH2 frames on wall time x 60.
typedef struct { int g, next; double t; } PtAn;   // PG_* now and after a one-shot (-1 none)
static struct {
    bool shown, slid;
    int state;
    float hp, hurt;    // ratios: HP now, and the track's (the HP before the last loss)
    PtAn slot, face;
    double track_t;    // KH2 frames into ag 64 (< 0: no track)
    int ch, row;       // the character shown and its face row (ch 0 = not resolved yet)
} PT[2];
static const char *pt_name(int ch) {
    switch (ch) {
    case 2: return "Donald";
    case 3: return "Goofy";
    case 5: return "Auron";
    case 6: return "Mulan";
    case 7: return "Aladdin";
    case 8: return "Jack Sparrow";
    case 13: return "Riku";
    case 15: return "Ping";
    default: return "a party member";
    }
}
static int pt_row(int ch) {
    for (uint32_t k = 0; k < g_pt_nface; k++)
        if (g_pt_ch[k] == ch) return (int)k;
    return -1;
}
static void pt_pick(int k, int want) {   // slot k's face for the wanted character (0 = the slot's own), logged once per change
    int home = k ? 3 : 2, ch = want > 0 ? want : home;
    if (ch == PT[k].ch) return;
    int row = pt_row(ch);
    if (row < 0) {
        int hr = pt_row(home);
        LOG("[sora-hud] party %d: no face for %s (KH2 character %d) in party.bin (a bake from before s220): %s's face\n", k, pt_name(ch),
            ch, pt_name(home));
        row = hr >= 0 ? hr : k;
    } else
        LOG("[sora-hud] party %d: %s's face (KH2 character %d, face %d of %u)\n", k, pt_name(ch), ch, row, g_pt_nface);
    PT[k].ch = ch, PT[k].row = row;
}
static int pt_plate(int st) { return st == 1 ? PG_LOW : PG_NORMAL; }
static int pt_face(int st) { return st == 2 ? PG_F_KO : st == 1 ? PG_F_LOW : PG_F_NORMAL; }
static bool pt_oneshot(int pg) { return g_ptg[g_pg[pg]].loop == 0xFFFF; }
static void pt_set(PtAn *a, int g, int next) { a->g = g, a->next = next, a->t = 0; }
static void pt_want(PtAn *a, int g) {   // the state's group: now, or after the one-shot playing
    if (pt_oneshot(a->g)) a->next = g;
    else if (a->g != g) pt_set(a, g, -1);
}
static const PtFrame *pt_frame(PtAn *a) {   // as dr_frame, on party.bin
    const PtGrp *g = &g_ptg[g_pg[a->g]];
    if (a->t >= g->n && g->loop == 0xFFFF && a->next >= 0) {
        a->t -= g->n, a->g = a->next, a->next = -1;
        g = &g_ptg[g_pg[a->g]];
    }
    if (a->t >= g->n && g->loop != 0xFFFF) a->t = g->loop + fmod(a->t - g->loop, (double)(g->n - g->loop));
    int f = (int)a->t;
    return &g_ptf[g->first + (f < g->n ? f : g->n - 1)];
}
static const PtFrame *pt_steady(int pg) {   // a looping child's steady frame (ag 65 / 66: one colour all along)
    const PtGrp *g = &g_ptg[g_pg[pg]];
    return &g_ptf[g->first + (g->loop != 0xFFFF ? g->loop : g->n - 1)];
}
static void pt_parts(const PtFrame *fr, int tex, int mode, float cut) { lp_parts(g_ptp, fr, tex, mode, cut, false); }

// both plates around the ring centre (T.ox, T.oy) = KH2's orb; dt60 = KH2 frames since the last present
static void party_draw(const PtIn in[2], double dt60) {
    float sox = T.ox, soy = T.oy;
    for (int k = 1; k >= 0; k--) {   // (KH2's creation order: member 2's plate, member 1's, then the player gauge)
        const PtIn *v = &in[k];
        pt_pick(k, v->ch);
        const char *NAME[2] = {pt_name(PT[0].ch ? PT[0].ch : 2), pt_name(PT[1].ch ? PT[1].ch : 3)};
        if (!v->shown) {
            if (PT[k].shown) LOG("[sora-hud] party %d (%s): hidden\n", k, NAME[k]);
            PT[k].shown = false;
            continue;
        }
        float hp = v->hp / v->hp_max, mp = v->mp_max > 0 ? fabsf(v->mp) / v->mp_max : 0;
        int st = hpm_party_state(v->hp, v->hp_max);
        if (!PT[k].shown) {
            PT[k].shown = true, PT[k].state = st, PT[k].hp = PT[k].hurt = hp, PT[k].track_t = -1;
            PT[k].slid = k == 1 && !in[0].shown;
            pt_set(&PT[k].slot, PG_INTRO, pt_plate(st)), pt_set(&PT[k].face, pt_face(st), -1);
            LOG("[sora-hud] party %d (%s): shown (intro), hp %.0f/%.0f mp %.0f/%.0f%s\n", k, NAME[k], v->hp, v->hp_max, v->mp, v->mp_max,
                PT[k].slid ? ", in member 1's place" : "");
        } else {
            int prev = PT[k].state;
            PT[k].state = st;
            if (hp < PT[k].hp - 1e-4f) {
                PT[k].hurt = PT[k].hp, PT[k].hp = hp, PT[k].track_t = 0;
                pt_set(&PT[k].slot, PG_HIT, pt_plate(st)), pt_set(&PT[k].face, PG_F_HURT, pt_face(st));
                LOG("[sora-hud] party %d (%s): hit, hp %.0f/%.0f (track from %.0f%%), state %d\n", k, NAME[k], v->hp, v->hp_max,
                    PT[k].hurt * 100, st);
            } else if (hp > PT[k].hp + 1e-4f) {
                PT[k].hp = PT[k].hurt = hp, PT[k].track_t = -1;
                pt_want(&PT[k].slot, pt_plate(st)), pt_set(&PT[k].face, pt_face(st), -1);
            } else if (prev != st) pt_want(&PT[k].slot, pt_plate(st)), pt_want(&PT[k].face, pt_face(st));
            if (k == 1 && !in[0].shown && !PT[k].slid) {
                PT[k].slid = true, pt_set(&PT[k].slot, PG_SLIDE_UP, pt_plate(st));
                LOG("[sora-hud] party 1 (%s): slides into member 1's place\n", NAME[1]);
            } else if (k == 1 && in[0].shown && PT[k].slid) {
                PT[k].slid = false, pt_set(&PT[k].slot, PG_SLIDE_BACK, pt_plate(st));
                LOG("[sora-hud] party 1 (%s): slides back up\n", NAME[1]);
            }
        }
        PT[k].slot.t += dt60, PT[k].face.t += dt60;
        if (PT[k].track_t >= 0 && (PT[k].track_t += dt60) >= g_ptg[g_pg[PG_TRACK]].n) PT[k].track_t = -1;   // (faded out)
        // the plate at the ring centre + its base (member 2: pitch up unless slid), the children at the plate's anchor
        float base = k == 1 && !PT[k].slid ? (float)g_pth->pitch : 0;
        T.ox = sox, T.oy = soy + base * T.unit;
        const PtFrame *sf = pt_frame(&PT[k].slot);
        pt_parts(sf, 0, 0, 0);
        T.ox = sox + sf->ax * T.unit, T.oy = soy + (base + sf->ay) * T.unit;
        if (PT[k].track_t >= 0 && PT[k].hurt > PT[k].hp) {
            const PtGrp *g = &g_ptg[g_pg[PG_TRACK]];
            int f = (int)PT[k].track_t;
            pt_parts(&g_ptf[g->first + (f < g->n ? f : g->n - 1)], 0, 5, hpm_cut(PT[k].hurt));
        }
        if (hp > 0) pt_parts(pt_steady(PG_HP), 0, 5, hpm_cut(hp));
        if (mp > 0) pt_parts(pt_steady(PG_MP), 0, 5, hpm_cut(mp));
        g_lp_face = PT[k].row;
        pt_parts(pt_frame(&PT[k].face), 7, 0, 0);   // (texture 7 = every face, row = the member's)
    }
    T.ox = sox, T.oy = soy;
}

// the dream picker (sora_hud.c dream_draw): the message lines centred on (P.dream_x, P.dream_y) of a 512 x 416 frame centred
// in the picture, P.dream_font tall, 1.15 apart, on a dark box (one texel of the gauge sheet's dark bar, ~70% alpha: LoK's
// GUESS look); the choices as the command menu's slots in its frame (the selected one 8 px right with the cursor), labels
// as the menu's. Texture 5 = dream.bin's atlas.
static const Spr SP_DREAM_BOX = {184, 54, 184, 54, 0x5A0C0C0F};
static void dream_label(int id, float x0, float y0, float h, uint32_t col) {   // one atlas strip at (x0, y0), h tall
    if (id < 0 || (uint32_t)id >= g_dm_n) return;
    const CLabel *l = &g_dlabel[id];
    if (!l->w || !l->h) return;
    float k = h / (float)l->h, x1 = x0 + l->w * k, y1 = y0 + l->h * k, W = (float)g_dm_w, H = (float)g_dm_h, c[4];
    float u0 = l->x / W, v0 = l->y / H, u1 = (l->x + l->w) / W, v1 = (l->y + l->h) / H;
    col4(col, c);
    vtx(x0, y0, u0, v0, c), vtx(x1, y0, u1, v0, c), vtx(x1, y1, u1, v1, c);
    vtx(x0, y0, u0, v0, c), vtx(x1, y1, u1, v1, c), vtx(x0, y1, u0, v1, c);
}
static float dream_w(int id, float h) {
    return id < 0 || (uint32_t)id >= g_dm_n || !g_dlabel[id].h ? 0 : g_dlabel[id].w * h / g_dlabel[id].h;
}

static void dream_draw(const SoraHudDream *d, float vx, float vy, float vw, float vh) {
    float sox = T.ox, soy = T.oy;
    int nt = d->n_text < 0 ? 0 : d->n_text > 4 ? 4 : d->n_text, nr = d->n_rows < 0 ? 0 : d->n_rows > 4 ? 4 : d->n_rows;
    if (nt) {   // the message: its own frame, centred in the picture (no widescreen shift)
        T.ox = vx + (vw / T.unit - 512.0f) * 0.5f * T.unit, T.oy = vy + vh - 416.0f * T.unit;
        float h = P.dream_font, pitch = h * 1.15f, top = P.dream_y - nt * pitch * 0.5f, mw = 0;
        for (int j = 0; j < nt; j++)
            if (dream_w(d->text[j], h) > mw) mw = dream_w(d->text[j], h);
        batch_begin(0, 0, 0, 0);
        quad(&SP_DREAM_BOX, P.dream_x - mw * 0.5f - 10, top - 5, P.dream_x + mw * 0.5f + 10, top + nt * pitch + 5);
        batch_begin(5, 0, 0, 0);
        for (int j = 0; j < nt; j++)
            dream_label(d->text[j], P.dream_x - dream_w(d->text[j], h) * 0.5f, top + j * pitch + (pitch - h) * 0.5f, h, 0x80E6E6E6);
    }
    if (nr) {   // the choices: the command menu's frame and slots (menu_draw's origin and row spacing)
        T.ox = vx + (menu_left_u(vw, vh) + P.menu_dx) * T.unit;
        T.oy = vy + vh - (416.0f - P.menu_dy) * T.unit;
        const float x = 28;
        batch_begin(2, 0, 0, 0);
        sgroup(6, x, 322);
        for (int i = 0; i < nr; i++) {
            float y = 410 - 22 * nr + 22 * i;
            if (i == d->cursor) sgroup(9, x + 8, y), sgroup(20, x + 8, y);
            else sgroup(i == nr - 1 ? 11 : 16, x, y);
        }
        batch_begin(5, 0, 0, 0);
        for (int i = 0; i < nr; i++) {
            float y = 410 - 22 * nr + 22 * i, xr = x + (i == d->cursor ? 8 : 0);
            dream_label(d->row[i], xr + 10, y - P.menu_font * 0.583f, P.menu_font, i == d->cursor ? SEL_ST[0] : COL_ST[0]);
        }
    }
    T.ox = sox, T.oy = soy;
}

// the level-up panels on screen (render thread; sora_hud.c LVB): one batch of up to 4 (LEVELUP_INFO re:0x17E050), stacked
// by their group's UiPadding, all started together; t = the seconds the batch has been shown (its clock stops while the
// gauge is hidden). Text placement = dk::LEVEL_UP's draw re:0x17D630 per LoK: line 1 at the anchor + (0x55 +
// LightPositionX, TextPositionY); the name right-aligned at the anchor + 0x55; the level at the anchor + TextPositionX +
// 0x55; line 2 at the anchor + (LightPositionX + 0x55, 0x11 + TextPositionY) (the +0x55 when that x >= 0x100, else -0x55:
// KH2's side test); alpha = the anchor animation's.
#define LV_BATCH 4
#define LV_XOFF 0x55
static struct {
    int n;                                     // panels in the batch (0 = idle)
    int grp[LV_BATCH], y[LV_BATCH];            // group index (0 = 104 one line, 1 = 105 two lines), stack y (frame px)
    int lab[LV_BATCH][2], nl[LV_BATCH];        // the lines' labels
    int lab_lv[LV_BATCH], lab_name[LV_BATCH];  // the level's and the name's labels (per panel, Sora or a form)
    double t;                                  // seconds shown
} LVB;

static void lvup_start(const SoraHudLevelUp *u, int n) {   // a new batch from the queue's first n requests
    static uint32_t said_missing;
    int y = 0;
    LVB.n = 0, LVB.t = 0;
    for (int i = 0; i < n && i < LV_BATCH; i++) {
        int k = LVB.n, nl = 0, want = u[i].n_lines < 0 ? 0 : u[i].n_lines > 2 ? 2 : u[i].n_lines;
        if ((LVB.lab_name[k] = lvup_label(u[i].name)) < 0) {   // (a form's name missing from an older lvup.bin = Sora)
            if (said_missing != u[i].name) said_missing = u[i].name, LOG("[sora-hud] level-up: no label for name key %#x (Sora's used)\n", u[i].name);
            LVB.lab_name[k] = lvup_label(0);
        }
        for (int j = 0; j < want; j++) {
            int id = lvup_label(u[i].line[j]);
            if (id >= 0) LVB.lab[k][nl++] = id;
            else if (said_missing != u[i].line[j]) said_missing = u[i].line[j], LOG("[sora-hud] level-up: no label for line key %#x (left out)\n", u[i].line[j]);
        }
        int lv = u[i].level < 1 ? 1 : u[i].level > 99 ? 99 : u[i].level;
        LVB.nl[k] = nl, LVB.grp[k] = nl >= 2 ? 1 : 0, LVB.lab_lv[k] = lvup_label((uint32_t)lv), LVB.y[k] = y;
        y += g_lvg[LVB.grp[k]].pad;   // (re:0x192DE0: 44 one line, 64 two)
        LVB.n++;
        LOG("[sora-hud] level-up panel: LV %d, name key %#x, %d line%s (group %u), stack y %d\n", lv, u[i].name, nl, nl == 1 ? "" : "s",
            g_lvg[LVB.grp[k]].id, LVB.y[k]);
    }
}

static void lvup_text(int id, float x, float y, float alpha, bool right) {   // one baked text at its KH2 top-left (x, y)
    if (id < 0) return;
    const VLabel *l = &g_lvl[id];
    float k = 1.0f / (float)g_lvh->as, W = (float)g_lvh->w, H = (float)g_lvh->h, c[4] = {1, 1, 1, alpha};
    if (right) x -= l->adv;   // (KH2 align 1: x - the text's width)
    float x0 = x + l->ox, y0 = y + l->oy, x1 = x0 + l->w * k, y1 = y0 + l->h * k;
    float u0 = l->x / W, v0 = l->y / H, u1 = (l->x + l->w) / W, v1 = (l->y + l->h) / H;
    vtx(x0, y0, u0, v0, c), vtx(x1, y0, u1, v0, c), vtx(x1, y1, u1, v1, c);
    vtx(x0, y0, u0, v0, c), vtx(x1, y1, u1, v1, c), vtx(x0, y1, u0, v1, c);
}

static void lvup_draw(int f, float vx, float vy, float vw) {
    float sox = T.ox, soy = T.oy;
    // KH2's frame + the right-side HUD's widescreen 0x55: x 512 + 0x55 = 597 on the picture's right edge, y 0 on its top
    T.ox = vx + vw - (512.0f + LV_XOFF - P.lv_dx) * T.unit, T.oy = vy + P.lv_dy * T.unit;
    float sc = (float)g_img[0].w / 512.0f, W = (float)g_img[0].w, H = (float)g_img[0].h;
    int mode = -1;
    for (int k = 0; k < LVB.n; k++) {   // the panels' sprites (the gauge sheet, texture 0), the bake's order
        const VGrp *g = &g_lvg[LVB.grp[k]];
        const VFrame *fr = &g_lvf[g->first + (f < (int)g->n ? f : (int)g->n - 1)];
        const LPart *p = g_lvp + fr->off;
        for (uint32_t i = 0; i < fr->n; i++, p++) {
            int pm = p->blend ? 4 : 0;
            if (pm != mode) batch_begin(0, 0, 0, (float)(mode = pm));
            float u0 = p->l * sc / W, u1 = p->r * sc / W, v0 = p->t * sc / H, v1 = p->b * sc / H;
            if (p->r == p->l) u0 = u1 = (p->l * sc + 0.5f) / W;
            if (p->b == p->t) v0 = v1 = (p->t * sc + 0.5f) / H;
            float cl[4], ct[4], cr[4], cb[4], c[4][4], X[4], Y[4];
            col4(p->col[0], cl), col4(p->col[1], ct), col4(p->col[2], cr), col4(p->col[3], cb);
            for (int j = 0; j < 4; j++)   // (corner = the mean of its side and its top / bottom colour, as pquad)
                c[0][j] = (cl[j] + ct[j]) * 0.5f, c[1][j] = (cr[j] + ct[j]) * 0.5f, c[2][j] = (cr[j] + cb[j]) * 0.5f, c[3][j] = (cl[j] + cb[j]) * 0.5f;
            for (int j = 0; j < 4; j++) X[j] = LV_XOFF + p->x[j], Y[j] = (float)LVB.y[k] + p->y[j];
            vtx(X[0], Y[0], u0, v0, c[0]), vtx(X[1], Y[1], u1, v0, c[1]), vtx(X[2], Y[2], u1, v1, c[2]);
            vtx(X[0], Y[0], u0, v0, c[0]), vtx(X[2], Y[2], u1, v1, c[2]), vtx(X[3], Y[3], u0, v1, c[3]);
        }
    }
    batch_begin(6, 0, 0, 0);   // the text (atlas, texture 6; colour baked in, alpha = the anchor's)
    for (int k = 0; k < LVB.n; k++) {
        const VGrp *g = &g_lvg[LVB.grp[k]];
        const VFrame *fr = &g_lvf[g->first + (f < (int)g->n ? f : (int)g->n - 1)];
        float a = (float)((fr->col >> 24) & 0xFF) / 128.0f;
        if (a <= 0.004f) continue;
        if (a > 1) a = 1;
        int ax = fr->ax, ay = fr->ay + LVB.y[k], lx = ax + g->text_x, l2 = ax + g->light_x;
#define LV_SIDE(x) ((x) >= 0x100 ? LV_XOFF : -LV_XOFF)
        if (LVB.nl[k] >= 1) lvup_text(LVB.lab[k][0], (float)(LV_XOFF + ax + g->light_x), (float)(ay + g->text_y), a, false);
        lvup_text(LVB.lab_name[k], (float)(ax + LV_SIDE(ax)), (float)ay, a, true);
        lvup_text(LVB.lab_lv[k], (float)(lx + LV_SIDE(lx)), (float)ay, a, false);
        if (LVB.nl[k] >= 2) lvup_text(LVB.lab[k][1], (float)(l2 + LV_SIDE(l2)), (float)(ay + 0x11 + g->text_y), a, false);
#undef LV_SIDE
    }
    T.ox = sox, T.oy = soy;
}

// (s320 hud2) TOTK_SORA_HUD_TEST: the render thread feeds fixed values through the setters' inner halves, as the driver
// would (tests only). t = seconds since the first test present. drive: a 10 s cycle of 0-5 s the Drive page open (Valor
// Form, Wisdom Form greyed) with the gauge filling 80 points a second up to FULL (3 bars), 5-6.5 s KH2's dim at LoK's
// 38 % GUESS peak, 6.5-10 s "in a form": top slot 3 = Revert (label 9), the gauge draining from 2 bars (a form's time).
// lvup: a panel every 4 s (LV 5 Sora + Strength / Magic; LV 2 Valor + Defense). dream: KH2's examine view (lines 3 + 4,
// rows Sword / Shield / Staff, cursor on Sword).
static void hud_test_feed(uint64_t now) {
    static uint64_t t0;
    static int phase = -1, lv_n = -1;
    int mode = hud_test();
    if (!t0) t0 = now;
    double t = (double)(now - t0) / 1e9;
    set_in_(90, 120, 70, 100, SORA_HUD_GAUGE | SORA_HUD_MENU);
    if (mode == HT_DRIVE) {
        double c = fmod(t, 10.0);
        int ph = c < 5 ? 0 : c < 6.5 ? 1 : 2;
        if (ph != phase) {
            phase = ph;
            LOG("[sora-hud] TEST drive: phase %s at %.1f s\n", ph == 0 ? "Drive page + gauge filling" : ph == 1 ? "dim" : "form (Revert, gauge draining)", t);
            menu_top_in_(3, ph == 2 ? 9 : 3);
        }
        SoraHudPage pg;
        memset(&pg, 0, sizeof pg);
        pg.size = sizeof pg, pg.sub = -1;
        if (ph == 0) {
            int p = (int)(c * 80.0);
            int bars = p / 100, fill = p % 100;
            if (bars >= 3) bars = 3, fill = 100;
            drive_in_(1, bars, fill, 3);
            pg.sub = 2, pg.n_sub = 2, pg.sub_cursor = 0;
            pg.sub_label[0] = 8, pg.sub_label[1] = 10, pg.sub_state[0] = 0, pg.sub_state[1] = 5;
            menu_in_(3);
        } else if (ph == 1) {
            drive_in_(1, 3, 100, 3);
            dim_in_(0.38f);
            menu_in_(0);
        } else {
            int p = 200 - (int)((c - 6.5) * 40.0);
            drive_in_(1, p / 100, p % 100, 3);
            menu_in_(3);
        }
        page_in_(&pg);
    } else if (mode == HT_LVUP) {
        int k = (int)(t / 4.0);
        if (k != lv_n) {
            lv_n = k;
            SoraHudLevelUp u = k & 1 ? (SoraHudLevelUp){.level = 2, .n_lines = 1, .line = {SORA_LVUP_DEF}, .name = SORA_LVUP_NAME_FORM(1)}
                                     : (SoraHudLevelUp){.level = 5, .n_lines = 2, .line = {SORA_LVUP_STR, SORA_LVUP_MAG}, .name = SORA_LVUP_NAME_SORA};
            LOG("[sora-hud] TEST lvup: panel %d queued at %.1f s (LV %d, %d lines)\n", k, t, u.level, u.n_lines);
            levelup_in_(&u);
        }
        menu_in_(0);
    } else if (mode == HT_DREAM) {
        SoraHudDream d = {.on = true, .n_text = 2, .text = {3, 4}, .n_rows = 3, .row = {0, 1, 2}, .cursor = 0};
        if (phase < 0) phase = 0, LOG("[sora-hud] TEST dream: the examine view (lines 3 + 4, rows 0 1 2) at %.1f s\n", t);
        dream_in_(&d);
        menu_in_(0);
    } else if (mode == HT_PARTY) {
        // (s321 e1) a 16 s cycle: 0-4 s Donald + Goofy full; 4-8 s Goofy hit to low HP, Donald in MP Charge; 8-12 s Riku in
        // Donald's slot (LoK pchar1); 12-16 s Donald's slot empty (Goofy slides into his place)
        double c = fmod(t, 16.0);
        int ph = (int)(c / 4.0);
        if (ph != phase) {
            phase = ph;
            static const char *const nm[4] = {"Donald + Goofy full", "Goofy hit (low), Donald MP Charge", "Riku in slot 0", "slot 0 empty"};
            LOG("[sora-hud] TEST party: phase %d (%s) at %.1f s\n", ph, nm[ph], t);
            party_face_in_(0, ph == 2 ? 13 : 0);
        }
        party_in_(0, ph == 2 ? 160 : 100, ph == 2 ? 200 : 100, ph == 1 ? -40 : 60, 100, ph != 3);
        party_in_(1, ph == 0 ? 120 : 25, 120, 30, 100, true);
        drive_in_(1, 1, 50, 3);
        menu_in_(0);
    } else if (mode == HT_SUMMON) {
        // (s321 e1) page 2 (rows mask 0xB: Attack / Summon / Limit, KH2's Party slot hidden): 0-4 s before the cast (cmd.bin
        // 44 Summon, 23 Limit); 4-10 s Chicken Little out (50 Dismiss, 46 FPS Mode; the summon plate + his face on the orb
        // plate, the gauge draining); 10-12 s his face gone (the orb plate fades out)
        double c = fmod(t, 12.0);
        int ph = c < 4 ? 0 : c < 10 ? 1 : 2;
        if (ph != phase) {
            phase = ph;
            LOG("[sora-hud] TEST summon: phase %s at %.1f s\n", ph == 0 ? "page 2, no summon" : ph == 1 ? "Chicken Little out" : "summon gone", t);
            menu_rows_in_(0xB);
            menu_top_in_(0, 0), menu_top_in_(1, ph == 1 ? 50 : 44), menu_top_in_(3, ph == 1 ? 46 : 23);
            summon_face_in_(ph == 1 ? 1 : 0);
        }
        if (ph == 1) {
            int p = 400 - (int)((c - 4) * 50.0);
            drive_in_(2, p / 100, p % 100, 4);
        } else drive_in_(1, 3, 100, 3);
        menu_in_(1);
    } else if (mode == HT_MICKEY) {
        // (s321 e1) Mickey out: his portrait, 60 HP / 100 MP, his pane (LoK sora.c mkmenu: Jump / Pearl / Attack, PlayStation
        // icons Cross / Square / Circle; Pearl orange below 18 MP: here 10 MP for 3 s of every 6)
        if (phase < 0) phase = 0, LOG("[sora-hud] TEST mickey: portrait + pane (Jump / Pearl / Attack) at %.1f s\n", t);
        face_id_in_(2);
        bool low = fmod(t, 6.0) >= 3.0;
        set_in_(60, 60, low ? 10 : 100, 100, SORA_HUD_GAUGE | SORA_HUD_MENU);
        const int8_t lab[3] = {28, 29, 0}, btn[3] = {32, 31, 30};
        const uint8_t st[3] = {0, (uint8_t)(low ? 2 : 0), 0};
        pad_in_(3, lab, btn, st);
        drive_in_(1, 2, 40, 3);
        menu_in_(0);
    }
}

// ------------------------------------------------------------------ the GPU side
static struct {
    bool init, failed;
    VkDescriptorSetLayout dsl;
    VkDescriptorPool pool;
    VkPipelineLayout layout;
    VkSampler sampler;
    VkShaderModule vs, fs;
    struct { VkFormat fmt; int layer; VkPipeline p; } pipes[3];
#define N_TEX 10
    VkImage tex[N_TEX];   // 0 gauge sheet, 1 portrait, 2 comw sheet, 3 labels, 4 (s320 lockon) the lock-on sheet,
                          // (s320 hud2) 5 dream.bin's atlas, 6 lvup.bin's text atlas, (s321 e1) 7 party.bin's faces stacked,
                          // 8 Mickey's face (mkface.bin), 9 the summon faces (sumface.bin); LoK's 7 / 12 / 14
    VmaAllocation tex_mem[N_TEX];
    VkImageView view[N_TEX];
    VkDescriptorSet set[N_TEX];
    bool tex_up;
    struct { VkBuffer buf; VmaAllocation mem; void *ptr; VkDeviceSize size; } vb[VB_SLOTS];
    struct { VmaAllocation mem; VkBuffer buf; unsigned at; } grave[GRAVE];
    unsigned calls;
    uint64_t drawn, rec_ns, last_ns;
} G;

static void bury(VmaAllocation mem, VkBuffer buf) {
    for (int i = 0; i < GRAVE; i++)
        if (!G.grave[i].buf) { G.grave[i].mem = mem, G.grave[i].buf = buf, G.grave[i].at = G.calls; return; }
    vk_queue_lock();   // (full: wait for the GPU once, then free it now)
    vkDeviceWaitIdle(vk_ctx()->device);
    vk_queue_unlock();
    vmaDestroyBuffer(vk_ctx()->vma, buf, mem);
}
static void dig(void) {
    for (int i = 0; i < GRAVE; i++)
        if (G.grave[i].buf && G.calls - G.grave[i].at > GRAVE / 2) {
            vmaDestroyBuffer(vk_ctx()->vma, G.grave[i].buf, G.grave[i].mem);
            G.grave[i].buf = VK_NULL_HANDLE;
        }
}

static void img_barrier(VkCommandBuffer cb, VkImage img, VkImageLayout from, VkImageLayout to, VkPipelineStageFlags2 s0,
                        VkAccessFlags2 a0, VkPipelineStageFlags2 s1, VkAccessFlags2 a1) {
    VkImageMemoryBarrier2 b = {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2, .srcStageMask = s0, .srcAccessMask = a0,
                               .dstStageMask = s1, .dstAccessMask = a1, .oldLayout = from, .newLayout = to,
                               .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                               .image = img, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    VkDependencyInfo d = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &b};
    vkCmdPipelineBarrier2(cb, &d);
}

static VkShaderModule module_of(const uint32_t *code, size_t bytes) {
    VkShaderModuleCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = bytes, .pCode = code};
    VkShaderModule m = VK_NULL_HANDLE;
    return vkCreateShaderModule(vk_ctx()->device, &ci, NULL, &m) == VK_SUCCESS ? m : VK_NULL_HANDLE;
}

static bool gpu_init(void) {
    VkDevice dev = vk_ctx()->device;
    VkDescriptorSetLayoutBinding b = {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL};
    VkDescriptorSetLayoutCreateInfo li = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1,
                                          .pBindings = &b};
    VkDescriptorPoolSize psz = {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, N_TEX};
    VkDescriptorPoolCreateInfo dpi = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = N_TEX, .poolSizeCount = 1,
                                      .pPoolSizes = &psz};
    VkPushConstantRange r = {VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32};
    VkSamplerCreateInfo si = {.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO, .magFilter = VK_FILTER_LINEAR,
                              .minFilter = VK_FILTER_LINEAR, .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
                              .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                              .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, .maxLod = 0};
    if (vkCreateDescriptorSetLayout(dev, &li, NULL, &G.dsl) != VK_SUCCESS ||
        vkCreateDescriptorPool(dev, &dpi, NULL, &G.pool) != VK_SUCCESS || vkCreateSampler(dev, &si, NULL, &G.sampler) != VK_SUCCESS)
        return false;
    VkPipelineLayoutCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1,
                                     .pSetLayouts = &G.dsl, .pushConstantRangeCount = 1, .pPushConstantRanges = &r};
    if (vkCreatePipelineLayout(dev, &ci, NULL, &G.layout) != VK_SUCCESS) return false;
    G.vs = module_of(sora_hud_vs_spv, sizeof sora_hud_vs_spv);
    G.fs = module_of(sora_hud_fs_spv, sizeof sora_hud_fs_spv);
    if (!G.vs || !G.fs) { LOG("[sora-hud] shaders refused by the GPU driver\n"); return false; }
    return true;
}

// premultiplied colour (ONE, ONE_MINUS_SRC_ALPHA); the swapchain's alpha is kept, the HDR10 layer's alpha is the
// coverage vk_hdr_ui_compose blends with (premultiplied "over"), as sora_hud.c make_pipe's blend 0
static VkPipeline make_pipeline(VkFormat fmt, int layer) {
    VkPipelineShaderStageCreateInfo stages[2] = {
        {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = G.vs, .pName = "main"},
        {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = G.fs, .pName = "main"}};
    VkVertexInputBindingDescription bind = {0, sizeof(Vtx), VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription attr[4] = {{0, 0, VK_FORMAT_R32G32_SFLOAT, 0},
                                                 {1, 0, VK_FORMAT_R32G32_SFLOAT, 8},
                                                 {2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 16},
                                                 {3, 0, VK_FORMAT_R32G32_SFLOAT, 32}};
    VkPipelineVertexInputStateCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
                                               .vertexBindingDescriptionCount = 1, .pVertexBindingDescriptions = &bind,
                                               .vertexAttributeDescriptionCount = 4, .pVertexAttributeDescriptions = attr};
    VkPipelineInputAssemblyStateCreateInfo ia = {.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
                                                 .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    VkPipelineViewportStateCreateInfo vps = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
                                             .viewportCount = 1, .scissorCount = 1};
    VkPipelineRasterizationStateCreateInfo rs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
                                                 .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .lineWidth = 1};
    VkPipelineMultisampleStateCreateInfo ms = {.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
                                               .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT};
    VkPipelineColorBlendAttachmentState cba = {.blendEnable = VK_TRUE, .srcColorBlendFactor = VK_BLEND_FACTOR_ONE,
                                               .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                                               .colorBlendOp = VK_BLEND_OP_ADD,
                                               .srcAlphaBlendFactor = layer ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_ZERO,
                                               .dstAlphaBlendFactor = layer ? VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA : VK_BLEND_FACTOR_ONE,
                                               .alphaBlendOp = VK_BLEND_OP_ADD, .colorWriteMask = 0xF};
    VkPipelineColorBlendStateCreateInfo cb = {.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
                                              .attachmentCount = 1, .pAttachments = &cba};
    VkDynamicState dyn[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dy = {.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
                                           .dynamicStateCount = 2, .pDynamicStates = dyn};
    VkPipelineRenderingCreateInfo ri = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO, .colorAttachmentCount = 1,
                                        .pColorAttachmentFormats = &fmt};
    VkGraphicsPipelineCreateInfo pi = {.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .pNext = &ri, .stageCount = 2,
                                       .pStages = stages, .pVertexInputState = &vi, .pInputAssemblyState = &ia,
                                       .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms,
                                       .pColorBlendState = &cb, .pDynamicState = &dy, .layout = G.layout};
    VkPipeline p = VK_NULL_HANDLE;
    VkResult pr = vkCreateGraphicsPipelines(vk_ctx()->device, VK_NULL_HANDLE, 1, &pi, NULL, &p);
    if (pr != VK_SUCCESS) { LOG("[sora-hud] pipeline failed (%d), colour format %d\n", (int)pr, (int)fmt); return VK_NULL_HANDLE; }
    LOG("[sora-hud] pipeline for colour format %d (%s)\n", (int)fmt, layer ? "the HDR10 menu image" : "the swapchain image");
    return p;
}

static VkPipeline pipe_for(VkFormat fmt, int layer) {
    int n = (int)(sizeof G.pipes / sizeof G.pipes[0]), i = 0;
    for (; i < n; i++)
        if (G.pipes[i].p && G.pipes[i].fmt == fmt && G.pipes[i].layer == layer) return G.pipes[i].p;
    for (i = 0; i < n - 1 && G.pipes[i].p; i++) {}
    G.pipes[i].fmt = fmt, G.pipes[i].layer = layer;   // (a dropped one is leaked: earlier presents may still use it)
    G.pipes[i].p = make_pipeline(fmt, layer);
    if (!G.pipes[i].p) G.failed = true;
    return G.pipes[i].p;
}

// the textures (RGBA8 as baked): staging copies recorded into cb (outside rendering), then SHADER_READ_ONLY_OPTIMAL
static bool tex_upload(VkCommandBuffer cb) {
    VkCtx *c = vk_ctx();
    HImg lk = {0};   // (s320 lockon) the lock-on sheet: w x h RGBA8 at the end of lock.bin
    if (g_lk_state == 1) lk.w = g_lkh->w, lk.h = g_lkh->h, lk.off = g_lk_sheet;
    HImg dm = {0}, lv = {0};   // (s320 hud2) dream.bin's atlas, lvup.bin's text atlas
    if (g_dm_state == 1) dm.w = g_dm_w, dm.h = g_dm_h, dm.off = g_dm_off;
    if (g_lv_state == 1) lv.w = g_lvh->w, lv.h = g_lvh->h, lv.off = g_lv_atlas;
    // (s321 e1) the party faces stacked with transparent gaps (lp_parts' rows), Mickey's face, the summon faces' atlas
    HImg pf = {0}, mf = {0}, sf = {0};
    uint8_t *stack = NULL;
    if (g_pt_state == 1) {
        uint32_t fw = g_pth->face_w, fh = g_pth->face_h, rh = fh + PT_FACE_GAP;
        stack = calloc((size_t)fw * rh * g_pt_nface, 4);
        if (stack) {
            for (uint32_t k = 0; k < g_pt_nface; k++)
                memcpy(stack + (size_t)k * rh * fw * 4, g_pt + g_pt_face + (size_t)k * fh * fw * 4, (size_t)fh * fw * 4);
            pf.w = fw, pf.h = rh * g_pt_nface;
        } else g_pt_state = -1, LOG("[sora-hud] party faces: out of memory: no party gauges\n");
    }
    if (g_mf_state == 1) mf.w = g_mf_w, mf.h = g_mf_h, mf.off = 16;
    if (g_sf_state == 1) sf.w = g_sf.w, sf.h = g_sf.h, sf.off = g_sf.off;
    const HImg *im[N_TEX] = {&g_img[0], &g_img[1], g_cmd_state == 1 ? &g_cimg[0] : NULL, g_cmd_state == 1 ? &g_cimg[1] : NULL,
                             g_lk_state == 1 ? &lk : NULL, g_dm_state == 1 ? &dm : NULL, g_lv_state == 1 ? &lv : NULL,
                             g_pt_state == 1 ? &pf : NULL, g_mf_state == 1 ? &mf : NULL, g_sf_state == 1 ? &sf : NULL};
    const uint8_t *src[N_TEX] = {g_bake, g_bake, g_cmd, g_cmd, g_lk, g_dm, g_lv, stack, g_mf, g_sfb};
    size_t total = 0;
    for (int i = 0; i < N_TEX; i++)
        if (im[i]) total += (size_t)im[i]->w * im[i]->h * 4;
    VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = total, .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT};
    VmaAllocationCreateInfo hi = {.usage = VMA_MEMORY_USAGE_AUTO,
                                  .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT};
    VkBuffer st = VK_NULL_HANDLE;
    VmaAllocation st_mem = NULL;
    VmaAllocationInfo sinfo;
    if (vmaCreateBuffer(c->vma, &bi, &hi, &st, &st_mem, &sinfo) != VK_SUCCESS || !sinfo.pMappedData) {
        LOG("[sora-hud] texture staging (%zu bytes) could not be made\n", total);
        free(stack);
        return false;
    }
    size_t off = 0;
    bool ok = true;
    for (int i = 0; i < N_TEX && ok; i++) {
        if (!im[i]) continue;
        VkImageCreateInfo ic = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D,
                                .format = VK_FORMAT_R8G8B8A8_UNORM, .extent = {im[i]->w, im[i]->h, 1}, .mipLevels = 1,
                                .arrayLayers = 1, .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = VK_IMAGE_TILING_OPTIMAL,
                                .usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT};
        VmaAllocationCreateInfo ai = {.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
        if (vmaCreateImage(c->vma, &ic, &ai, &G.tex[i], &G.tex_mem[i], NULL) != VK_SUCCESS) {
            G.tex[i] = VK_NULL_HANDLE, ok = false;
            break;
        }
        size_t n = (size_t)im[i]->w * im[i]->h * 4;
        memcpy((uint8_t *)sinfo.pMappedData + off, src[i] + im[i]->off, n);
        img_barrier(cb, G.tex[i], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0,
                    VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        VkBufferImageCopy rg = {.bufferOffset = off, .imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1},
                                .imageExtent = {im[i]->w, im[i]->h, 1}};
        vkCmdCopyBufferToImage(cb, st, G.tex[i], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &rg);
        img_barrier(cb, G.tex[i], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                    VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        off += n;
        VkImageViewCreateInfo vc = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = G.tex[i], .viewType = VK_IMAGE_VIEW_TYPE_2D,
                                    .format = VK_FORMAT_R8G8B8A8_UNORM, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
        VkDescriptorSetAllocateInfo dai = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = G.pool,
                                           .descriptorSetCount = 1, .pSetLayouts = &G.dsl};
        if (vkCreateImageView(c->device, &vc, NULL, &G.view[i]) != VK_SUCCESS ||
            vkAllocateDescriptorSets(c->device, &dai, &G.set[i]) != VK_SUCCESS) {
            ok = false;
            break;
        }
        VkDescriptorImageInfo ii = {G.sampler, G.view[i], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkWriteDescriptorSet w = {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = G.set[i], .dstBinding = 0,
                                  .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &ii};
        vkUpdateDescriptorSets(c->device, 1, &w, 0, NULL);
    }
    bury(st_mem, st);   // (the images that were made stay: this runs once, a failure turns the HUD off for good)
    free(stack);
    if (!ok) LOG("[sora-hud] textures could not be made: no HUD\n");
    else LOG("[sora-hud] %d textures on the GPU (%zu bytes)%s%s%s\n", (g_cmd_state == 1 ? 4 : 2) + (g_lk_state == 1) + (g_dm_state == 1) +
             (g_lv_state == 1) + (g_pt_state == 1) + (g_mf_state == 1) + (g_sf_state == 1), total, g_pt_state == 1 ? ", party faces" : "",
             g_mf_state == 1 ? ", Mickey's face" : "", g_sf_state == 1 ? ", summon faces" : "");
    return ok;
}

static bool vb_for(unsigned s, VkDeviceSize need) {
    VkCtx *c = vk_ctx();
    if (G.vb[s].buf && G.vb[s].size >= need) return true;
    if (G.vb[s].buf) bury(G.vb[s].mem, G.vb[s].buf), G.vb[s].buf = VK_NULL_HANDLE;
    VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = need, .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT};
    VmaAllocationCreateInfo ai = {.usage = VMA_MEMORY_USAGE_AUTO,
                                  .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT};
    VmaAllocationInfo info;
    if (vmaCreateBuffer(c->vma, &bi, &ai, &G.vb[s].buf, &G.vb[s].mem, &info) != VK_SUCCESS || !info.pMappedData) {
        G.vb[s].buf = VK_NULL_HANDLE;
        LOG("[sora-hud] vertex buffer (%llu bytes) could not be made\n", (unsigned long long)need);
        return false;
    }
    G.vb[s].ptr = info.pMappedData, G.vb[s].size = need;
    return true;
}

// ------------------------------------------------------------------ the frame
// When the present last drew KH2's gauge (0 = never): runtime/sora_tkhud_win.c hides TotK's own hearts while it is fresh
static uint64_t g_gauge_drawn_ns;
uint64_t sora_hud_gauge_drawn_ns(void) { return __atomic_load_n(&g_gauge_drawn_ns, __ATOMIC_RELAXED); }

// Display state (render thread): the dark red ghost of lost HP eases down to the current HP after a short hold, the
// low-HP flash alternates the green fill with the red pieces. KH2 frames = wall time x 60.
static struct { float ghost_hp, hold; bool valid; double t; } D;
// (s320 lockon) the two icons' frames (render thread; [0] auto, [1] lock), sora_hud.c's LK: show.. when its kind comes on,
// looping loop..rel-1 while it stays; when it goes off (another kind or none), rel..end-1 once at the last place, then
// nothing. Auto -> lock = the yellow mark hides while the lock flies in, as KH2 does it. sora_hud.c steps one frame per
// present (BotW's 30 / 60); here `acc` counts KH2 frames on wall time x 60 (TotK presents at 100-200 fps).
static struct { bool active, releasing; uint32_t f; float w[3]; } LK[2];
static double g_lk_acc;
static void lk_tick(int kind, const float w[3], double dt60) {
    g_lk_acc += dt60;
    int steps = (int)g_lk_acc;
    g_lk_acc -= steps;
    for (int i = 0; i < 2; i++) {
        uint32_t show = g_lkh->icon[i].show, loop = g_lkh->icon[i].loop, rel = g_lkh->icon[i].rel, end = g_lkh->icon[i].end;
        if (kind == i + 1) {
            if (!LK[i].active || LK[i].releasing) LK[i].active = true, LK[i].releasing = false, LK[i].f = show;
            else
                for (int k = 0; k < steps; k++)
                    if (++LK[i].f >= rel) LK[i].f = loop;
            memcpy(LK[i].w, w, sizeof LK[i].w);
        } else if (LK[i].active) {
            if (!LK[i].releasing) LK[i].releasing = true, LK[i].f = rel;
            else
                for (int k = 0; k < steps && LK[i].active; k++)
                    if (++LK[i].f >= end) LK[i].active = false;
        }
    }
}
// this frame's parts around the target's projection (sora_draw_project: the body's camera), in the bake's order (KH2's
// draw order: the additive glow first), a new batch at each alpha / additive change (sora_hud.c, unchanged)
int sora_draw_project(const float w[3], const int to[4], float *x, float *y);   // (runtime/sora_draw.h)
static void lk_draw(const int to[4]) {
    for (int k = 0; k < 2; k++) {
        float lk_x, lk_y;
        if (!LK[k].active || !sora_draw_project(LK[k].w, to, &lk_x, &lk_y)) continue;
        float sox = T.ox, soy = T.oy, sc = (float)g_lkh->w / (float)g_lkh->ps2_w, W = (float)g_lkh->w, H = (float)g_lkh->h;
        T.ox = lk_x, T.oy = lk_y;
        const LPart *p = g_lkparts + g_lkfr[2 * LK[k].f];
        int mode = -1;
        for (uint32_t i = 0; i < g_lkfr[2 * LK[k].f + 1]; i++, p++) {
            int pm = p->blend ? 4 : 0;
            if (pm != mode) batch_begin(4, 0, 0, (float)(mode = pm));
            float u0 = p->l * sc / W, u1 = p->r * sc / W, v0 = p->t * sc / H, v1 = p->b * sc / H;
            if (p->r == p->l) u0 = u1 = (p->l * sc + 0.5f) / W;
            if (p->b == p->t) v0 = v1 = (p->t * sc + 0.5f) / H;
            float cl[4], ct[4], cr[4], cb[4], c[4][4];
            col4(p->col[0], cl), col4(p->col[1], ct), col4(p->col[2], cr), col4(p->col[3], cb);
            for (int j = 0; j < 4; j++)   // (corner = the mean of its side and its top / bottom colour, as pquad)
                c[0][j] = (cl[j] + ct[j]) * 0.5f, c[1][j] = (cr[j] + ct[j]) * 0.5f, c[2][j] = (cr[j] + cb[j]) * 0.5f, c[3][j] = (cl[j] + cb[j]) * 0.5f;
            vtx(p->x[0], p->y[0], u0, v0, c[0]), vtx(p->x[1], p->y[1], u1, v0, c[1]), vtx(p->x[2], p->y[2], u1, v1, c[2]);
            vtx(p->x[0], p->y[0], u0, v0, c[0]), vtx(p->x[2], p->y[2], u1, v1, c[2]), vtx(p->x[3], p->y[3], u0, v1, c[3]);
        }
        T.ox = sox, T.oy = soy;
    }
}
static uint64_t g_lk_drawn, g_en_drawn;   // (log) presents that drew an icon / the enemy gauge

int sora_hud_present_vk(VkCommandBuffer cb, unsigned slot, VkImageView target, VkFormat fmt, VkExtent2D ext,
                        const int to[4], int layer) {
    uint64_t t0 = plat_now_ns();
    G.calls++;
    dig();
    g_mxf_ok = 0;   // (s320 abilcmd: set again below only when this present draws the command menu)
    if (g_state < 0 || G.failed || !target || !ext.width || !ext.height || to[2] <= 0 || to[3] <= 0) return 0;
    if (sora_camp_shown_now()) return 0;   // (s320 menu A1) KH2's pause menu owns the screen (sora_camp_win.c)
    if (hud_test()) hud_test_feed(t0);     // (s320 hud2) TOTK_SORA_HUD_TEST: fixed values instead of the driver's
    plat_mutex_lock(&g_lock);
    typeof(g_in) in = g_in;
    typeof(g_lk_in) lki = g_lk_in;   // (s320 lockon)
    typeof(g_en_in) eni = g_en_in;
    SoraHudDream dm = g_dream_in;    // (s320 hud2) the dream picker, the Drive gauge + dim, a level-up drop
    uint64_t dm_at = g_dream_at;
    typeof(g_dr_in) dri = g_dr_in;
    typeof(g_dim_in) dmi = g_dim_in;
    bool lv_drop = g_lv_drop;
    g_lv_drop = false;
    PtIn pt[2];   // (s321 e1) the party members
    memcpy(pt, g_pt_in, sizeof pt);
    plat_mutex_unlock(&g_lock);
    // (s320 hud2) the time again after the snapshot: a value set after the first reading (the test feed above, or a driver
    // call on the game thread in between) would make t0 - at wrap around (unsigned) = stale for a frame
    t0 = plat_now_ns();
    if (dm.on && t0 - dm_at > DIM_STALE_NS) dm.on = false;
    float dim_a = dmi.at && t0 - dmi.at < DIM_STALE_NS ? dmi.a : 0;
    for (int k = 0; k < 2; k++)   // (s321 e1, LoK: 30 presents without a call = not shown)
        if (!pt[k].at || t0 - pt[k].at > STALE_NS) pt[k].shown = false;
    if (lv_drop) LVB.n = 0;   // (s320 hud2, LoK: before any early return, so no taken request is lost)
    double dt = G.last_ns ? (double)(t0 - G.last_ns) / 1e9 : 0;   // seconds since the last present that came here
    G.last_ns = t0;
    if (dt < 0) dt = 0;
    if (dt > 0.1) dt = 0.1;   // (a hitch or a pause: no jump)
    bool fresh = in.at && t0 - in.at < STALE_NS && !(in.flags & SORA_HUD_HIDE);
    bool gauge = fresh && (in.flags & SORA_HUD_GAUGE) && in.hp_max > 0, menu = fresh && (in.flags & SORA_HUD_MENU);
    // (s320 lockon) the icon + the enemy gauge: only with a fresh, shown HUD feed, and their own call fresh too
    int lk_kind = fresh && lki.at && t0 - lki.at < STALE_NS ? lki.kind : 0;
    bool enemy = fresh && eni.at && t0 - eni.at < STALE_NS && eni.max > 0;
    if (!gauge) D.valid = false;
    if (!enemy) E.valid = false;
    if (!fresh) LK[0].active = LK[1].active = false, g_lk_acc = 0;   // (hidden / stale: no release animation later)
    bool icons = lk_kind || LK[0].active || LK[1].active;
    // (s320 hud2) the dream picker with a fresh shown feed (LoK: sora_hud_off hid it); the dim on its own call (as LoK)
    bool dream = fresh && dm.on;
    if (!gauge && !menu && !icons && !enemy && !dream && !(dim_a > 0)) return 0;
    if (!g_state) {
        g_state = bake_load() ? 1 : -1;
        if (g_state == 1) g_cmd_state = cmd_load() ? 1 : -1;
        if (g_state == 1) g_lk_state = lock_load() ? 1 : -1;   // (s320 lockon: the reticle rides on the gauge's bake too)
        if (g_state == 1 && g_cmd_state == 1) g_dm_state = dream_load() ? 1 : -1;   // (s320 hud2: needs cmd.bin's slots)
        if (g_state == 1) g_lv_state = lvup_load() ? 1 : -1;   // (s320 hud2: its sprites are on the gauge sheet)
        if (g_state == 1) g_dr_state = drive_load() ? 1 : -1;   // (s320 hud2: the same sheet)
        if (g_state == 1) g_pt_state = party_load() ? 1 : -1;   // (s321 e1: the plates are on the gauge sheet too)
        if (g_state == 1) g_mf_state = mkface_load() ? 1 : -1;  // (s321 e1: texture 8)
        if (g_state == 1) g_sf_state = sface_load() ? 1 : -1;   // (s321 e1: texture 9, drawn with drive.bin's orb plate)
        if (g_state == 1) params_init();
        if (g_state != 1) return 0;
    }
    if (menu && g_cmd_state != 1) menu = false;
    if (g_lk_state != 1) icons = false;
    if (dream && g_dm_state != 1) dream = false;   // (no dream.bin = no picker, logged once in dream_load)
    // (s320 hud2) level-up: a new batch from the queue when none shows, only while the gauge is up (LoK); no lvup.bin =
    // nothing to wait for
    SoraHudLevelUp lv_take[LV_BATCH];
    int lv_ntake = 0;
    if (g_lv_state != 0) {
        plat_mutex_lock(&g_lock);
        if (g_lv_state < 0) g_lv_nq = 0;
        else if (gauge && !LVB.n && g_lv_nq) {
            lv_ntake = g_lv_nq < LV_BATCH ? g_lv_nq : LV_BATCH;
            memcpy(lv_take, g_lv_q, sizeof lv_take[0] * (size_t)lv_ntake);
            memmove(g_lv_q, g_lv_q + lv_ntake, sizeof g_lv_q[0] * (size_t)(g_lv_nq - lv_ntake));
            g_lv_nq -= lv_ntake;
        }
        plat_mutex_unlock(&g_lock);
    }
    if (lv_ntake) lvup_start(lv_take, lv_ntake);
    if (!gauge && !menu && !icons && !enemy && !dream && !(dim_a > 0)) return 0;
    if (!G.init) {
        G.init = true;
        if (!gpu_init()) { G.failed = true; LOG("[sora-hud] GPU setup failed: no HUD\n"); return 0; }
    }
    if (!G.tex_up) {
        G.tex_up = true;
        if (!tex_upload(cb)) { G.failed = true; return 0; }
    }
    VkPipeline pipe = pipe_for(fmt, layer);
    if (!pipe) return 0;

    // placement: HUD unit from the picture's height, ring centre from its bottom-right corner
    const float vx = (float)to[0], vy = (float)to[1], vw = (float)to[2], vh = (float)to[3];
    T.W = (float)ext.width, T.H = (float)ext.height;
    T.unit = vh / 448.0f * P.scale;
    T.ox = vx + vw - P.pos_x * T.unit, T.oy = vy + vh - P.pos_y * T.unit;
    g_nvtx = g_nbatch = 0;
    D.t += dt * 60.0;
    if (dim_a > 0) {   // (s320 hud2, LoK s71 dim) first = under everything else: one opaque texel of the MP bar, tinted black
        Spr d = {184, 54, 184, 54, (uint32_t)(dim_a * 128.0f + 0.5f) << 24};
        float sox = T.ox, soy = T.oy, su = T.unit;
        T.ox = vx, T.oy = vy, T.unit = 1;
        batch_begin(0, 0, 0, 0);
        quad(&d, 0, 0, vw, vh);
        T.ox = sox, T.oy = soy, T.unit = su;
        static int said;
        if (!said) said = 1, LOG("[sora-hud] Drive dim drawn (first): alpha %.2f over the picture %.0fx%.0f\n", dim_a, vw, vh);
    }
    if (icons) {   // (s320 lockon) the lock-on icons first (under the gauge and the menu), as sora_hud.c
        lk_tick(lk_kind, lki.w, dt * 60.0);
        int n0 = g_nvtx;
        lk_draw(to);
        if (g_nvtx > n0 && (g_lk_drawn++ == 0 || g_lk_drawn % 600 == 0))
            LOG("[sora-hud] lock-on icon drawn (present %llu with one): kind %d, auto %s frame %u, lock %s frame %u, world %.2f %.2f %.2f\n",
                (unsigned long long)g_lk_drawn, lk_kind, LK[0].active ? (LK[0].releasing ? "releasing" : "on") : "off", LK[0].f,
                LK[1].active ? (LK[1].releasing ? "releasing" : "on") : "off", LK[1].f, lki.w[0], lki.w[1], lki.w[2]);
    }
    float L = 0;
    bool low = false;
    if (gauge) {
        // the ghost: holds 20 KH2 frames after a loss, then drops at hp_max per 1.5 s; jumps up with healing
        if (!D.valid || D.ghost_hp < in.hp) D.ghost_hp = in.hp, D.hold = 0, D.valid = true;
        else if (D.ghost_hp > in.hp) {
            if (D.hold < 20) D.hold += (float)(dt * 60.0);
            else {
                D.ghost_hp -= in.hp_max / 90.0f * (float)(dt * 60.0);
                if (D.ghost_hp < in.hp) D.ghost_hp = in.hp;
            }
        }
        low = in.hp > 0 && in.hp <= in.hp_max * 0.25f;
        bool flash = low && ((long long)(D.t / 15.0) & 1);
        L = in.hp_max * P.hp_px;
        float total = L + RING_ARC;
        float hp = in.hp > in.hp_max ? in.hp_max : in.hp;
        float cut_fill = total * (1 - hp / in.hp_max), cut_ghost = total * (1 - D.ghost_hp / in.hp_max);
        float Lm = in.mp_max * P.mp_px;
        bool charge = in.mp_max > 0 && in.mp < 0;   // KH2 MP Charge look (pink, flashing): mp < 0, -mp = the charge so far

        if (g_pt_state == 1) party_draw(pt, dt * 60.0);   // (s321 e1: under Sora's ring, as KH2 draws them)
        // portrait: faint disc (sprite 127 x4), the face inside a circle, the rim (sprite 128 x4)
        batch_begin(0, 0, L, 0);
        quad(&SP_FRAME_DISC, -FRAME_R, -FRAME_R, 0, 0), quad(&SP_FRAME_DISC, FRAME_R, -FRAME_R, 0, 0);
        quad(&SP_FRAME_DISC, FRAME_R, FRAME_R, 0, 0), quad(&SP_FRAME_DISC, -FRAME_R, FRAME_R, 0, 0);
        batch_begin(g_face_who == 2 && g_mf_state == 1 ? 8 : 1, FACE_R, L, 3);   // (s321 e1: Mickey's face, LoK texture 12)
        {
            float c[4] = {1, 1, 1, 1}, r = FACE_R + 1;
            vtx(-r, -r, 0, 0, c), vtx(r, -r, 1, 0, c), vtx(r, r, 1, 1, c);
            vtx(-r, -r, 0, 0, c), vtx(r, r, 1, 1, c), vtx(-r, r, 0, 1, c);
        }
        batch_begin(0, 0, L, 0);
        quad(&SP_FRAME_RIM, -FRAME_R, -FRAME_R, 0, 0), quad(&SP_FRAME_RIM, FRAME_R, -FRAME_R, 0, 0);
        quad(&SP_FRAME_RIM, FRAME_R, FRAME_R, 0, 0), quad(&SP_FRAME_RIM, -FRAME_R, FRAME_R, 0, 0);
        // HP: black ring + bar + end cap (sg 91/92), the red ghost (sg 95/96), the green fill (sg 93/94)
        ring(&SP_RING_BLACK), bar(&SP_BAR_BLACK, L);
        quad(&SP_END_LINE, -RING_OUT, 0, 0, 2);
        if (D.ghost_hp > hp) {
            batch_begin(0, cut_ghost, L, 1);
            ring(&SP_RING_RED), bar(&SP_BAR_RED, L);
        }
        if (hp > 0) {
            batch_begin(0, cut_fill, L, 1);
            if (flash) ring(&SP_RING_RED), bar(&SP_BAR_RED, L);
            else ring(&SP_RING_GREEN), bar(&SP_BAR_GREEN, L);
        }
        // MP: bar background, cap, label (sg 111, 112, 110), the fill (sprite 122, 6 tall) clipped from its left end
        if (in.mp_max > 0) {
            float mx = P.mp_x, my = P.mp_y;
            batch_begin(0, 0, L, 0);
            quad(charge ? &SP_MP_BG_CHG : &SP_MP_BG, mx - Lm, my - 5, mx, my + 5);
            quad(&SP_MP_CAP, mx - 3, my - 5, mx, my + 5);
            quad(charge ? &SP_MP_LABEL_CHG : &SP_MP_LABEL, mx, my - 5, mx + 24, my + 5);
            float fill = charge ? -in.mp : in.mp;   // (charging: the pink gauge fills up with the charge's progress)
            if (fill > in.mp_max) fill = in.mp_max;
            if (fill > 0 && (!charge || ((long long)(D.t / 8.0) & 1))) {   // (KH2: the Charge gauge flashes)
                batch_begin(0, mx - Lm * (fill / in.mp_max), L, 2);
                quad(charge ? &SP_MP_FILL_CHG : &SP_MP_FILL, mx - Lm, my - 3, mx, my + 3);
            }
        }
        // (s320 hud2) the Drive gauge: over the gauge, KH2 creates the plate last (LoK: 30 presents without a call = hidden;
        // here STALE_NS)
        if (g_dr_state == 1) {
            bool dr_fresh = dri.at && t0 - dri.at < STALE_NS;
            drive_draw(dr_fresh ? dri.state : 0, dri.bars, dri.fill, dri.max, charge, dt * 60.0);
        }
    }
    if (enemy) {   // (s320 lockon) the locked enemy's gauge: LoK's top-left place (or KH2's top-right)
        float sox = T.ox, soy = T.oy;
        if (P.en_left) T.ox = vx + P.en_lx * T.unit, T.oy = vy + P.en_ly * T.unit;
        else T.ox = vx + vw - P.en_x * T.unit, T.oy = vy + P.en_y * T.unit;
        en_draw(eni.life, eni.max, P.en_left, (float)(dt * 60.0));
        T.ox = sox, T.oy = soy;
        if (g_en_drawn++ == 0 || g_en_drawn % 600 == 0)
            LOG("[sora-hud] enemy gauge drawn (present %llu with one): life %.0f / %.0f, %s at px %.0f %.0f, unit %.2f\n",
                (unsigned long long)g_en_drawn, eni.life, eni.max, P.en_left ? "top-left" : "top-right",
                P.en_left ? vx + P.en_lx * T.unit : vx + vw - P.en_x * T.unit, vy + (P.en_left ? P.en_ly : P.en_y) * T.unit, T.unit);
    }
    // (s320 hud2) the level-up panels (KH2 priority 9000: over the gauges), top right; their clock = wall time at KH2's 60 Hz,
    // only while the gauge shows (a pause holds them); the batch ends with its first panel's last frame
    if (LVB.n && g_lv_state == 1 && gauge) {
        LVB.t += dt;
        int f = (int)(LVB.t * 60.0);
        if (f >= (int)g_lvg[LVB.grp[0]].n) LVB.n = 0;
        else lvup_draw(f, vx, vy, vw);
    }
    static uint64_t dm_drawn;
    if (dream) {   // (s320 hud2) the dream picker replaces the command menu while it is up (LoK)
        dream_draw(&dm, vx, vy, vw, vh);
        if (dm_drawn++ == 0 || dm_drawn % 600 == 0)
            LOG("[sora-hud] dream picker drawn (present %llu with it): %d lines, %d rows, cursor %d\n", (unsigned long long)dm_drawn,
                dm.n_text, dm.n_rows, dm.cursor);
    } else if (menu) {
        plat_mutex_lock(&g_lock);
        SoraHudPage pg = g_page.p;
        bool pg_fresh = g_page.at && t0 - g_page.at < STALE_NS;
        plat_mutex_unlock(&g_lock);
        menu_draw(in.cursor, pg_fresh ? &pg : NULL, vx, vy, vw, vh);
    }
    if (!g_nvtx) return 0;

    unsigned s = slot % VB_SLOTS;
    VkDeviceSize bytes = (VkDeviceSize)g_nvtx * sizeof(Vtx);
    if (!vb_for(s, (VkDeviceSize)MAX_VTX * sizeof(Vtx))) return 0;
    memcpy(G.vb[s].ptr, g_vtx, (size_t)bytes);
    vmaFlushAllocation(vk_ctx()->vma, G.vb[s].mem, 0, bytes);

    VkRenderingAttachmentInfo ca = {.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = target,
                                    .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                                    .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD, .storeOp = VK_ATTACHMENT_STORE_OP_STORE};
    VkRenderingInfo ri = {.sType = VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = {{0, 0}, ext}, .layerCount = 1,
                          .colorAttachmentCount = 1, .pColorAttachments = &ca};
    vkCmdBeginRendering(cb, &ri);
    VkViewport vp = {0, 0, T.W, T.H, 0, 1};
    VkRect2D sc = {{to[0], to[1]}, {(uint32_t)to[2], (uint32_t)to[3]}};   // (never over the black bars)
    vkCmdSetViewport(cb, 0, 1, &vp);
    vkCmdSetScissor(cb, 0, 1, &sc);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
    VkDeviceSize vo = 0;
    vkCmdBindVertexBuffers(cb, 0, 1, &G.vb[s].buf, &vo);
    const bool srgb = fmt == VK_FORMAT_B8G8R8A8_SRGB || fmt == VK_FORMAT_R8G8B8A8_SRGB || fmt == VK_FORMAT_A8B8G8R8_SRGB_PACK32;
    int last_tex = -1;
    for (int i = 0; i < g_nbatch; i++) {
        const Batch *b = &g_batch[i];
        if (!b->n || !G.set[b->tex]) continue;
        if (b->tex != last_tex) {
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, G.layout, 0, 1, &G.set[b->tex], 0, NULL);
            last_tex = b->tex;
        }
        float pc[8] = {b->pc[0], b->pc[1], b->pc[2], b->pc[3], srgb ? 1.0f : 0.0f, 0, 0, 0};
        vkCmdPushConstants(cb, G.layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof pc, pc);
        vkCmdDraw(cb, (uint32_t)b->n, 1, (uint32_t)b->first, 0);
    }
    vkCmdEndRendering(cb);
    VkMemoryBarrier2 mb = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                           .srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                           .dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                           .dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT};
    VkDependencyInfo dep = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .memoryBarrierCount = 1, .pMemoryBarriers = &mb};
    vkCmdPipelineBarrier2(cb, &dep);

    G.drawn++;
    if (gauge) __atomic_store_n(&g_gauge_drawn_ns, t0, __ATOMIC_RELAXED);   // (sora_tkhud_win.c hides TotK's hearts by it)
    G.rec_ns += plat_now_ns() - t0;
    if (G.drawn == 1 || G.drawn % 600 == 0)
        LOG("[sora-hud] drawn frame %llu (%s, format %d, %ux%u, picture %d,%d %dx%d): hp %.0f/%.0f (ghost %.0f%s) mp %.0f/%.0f, "
            "ring at px %.0f %.0f, unit %.2f px, bar %.0f u, menu %s cursor %d, %d verts %d batches, record %.3f ms\n",
            (unsigned long long)G.drawn, layer ? "HDR10 menu image" : "swapchain", (int)fmt, ext.width, ext.height, to[0], to[1],
            to[2], to[3], in.hp, in.hp_max, D.ghost_hp, low ? ", LOW" : "", in.mp, in.mp_max, T.ox, T.oy, T.unit, L,
            menu ? "on" : "off", in.cursor, g_nvtx, g_nbatch, (double)G.rec_ns / (double)G.drawn / 1e6);
    if ((G.drawn == 1 || G.drawn % 600 == 0) && g_pt_state == 1 && gauge && (pt[0].shown || pt[1].shown))   // (s321 e1, LoK's line)
        LOG("[sora-hud] frame %llu: party %s %s hp %.0f/%.0f mp %.0f/%.0f, %s %s hp %.0f/%.0f mp %.0f/%.0f; orb plate %s (face %d)%s\n",
            (unsigned long long)G.drawn, pt_name(PT[0].ch ? PT[0].ch : 2), pt[0].shown ? "shown" : "hidden", pt[0].hp, pt[0].hp_max,
            pt[0].mp, pt[0].mp_max, pt_name(PT[1].ch ? PT[1].ch : 3), pt[1].shown ? "shown" : "hidden", pt[1].hp, pt[1].hp_max, pt[1].mp,
            pt[1].mp_max, ORB.on ? (ORB.out ? "out" : "on") : "off", ORB.id, PT[1].slid ? ", member 2 in member 1's place" : "");
    return 1;
}
