// Sora in TotK: KH2's HUD (runtime/sora_hud_win.c, in totk.exe), ported from Sora in BotW's runtime/sora_hud.c
// (D:/SoraBotW/src/sw-a41): the HP ring + bar with Sora's portrait, the MP bar, and the command menu's top page.
// Windows only for now, like the driver DLL loader. The driver DLL calls the game-thread half through totk.dll.a (each
// is __declspec(dllexport)); the present (gfx_present.c present_image) calls the render-thread half.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define SORA_HUD_API __declspec(dllexport)   // in totk.dll.a for the driver DLL

// ---- game thread (the driver DLL, every update while Sora is in control)
// flags for sora_hud_set
#define SORA_HUD_GAUGE 1u   // the gauge: HP ring + bar, Sora's portrait, the MP bar (mp_max > 0)
#define SORA_HUD_MENU 2u    // the command menu (Attack / Magic / Items / Drive), cursor from sora_hud_menu
#define SORA_HUD_HIDE 4u    // hide everything (menus, pause, cutscenes): nothing drawn, the values are kept

// hp / hp_max: Sora's HP (the straight bar is hp_max * 2 HUD units long, then 3/4 of the ring; BotW feeds Link's life in
// quarter hearts). mp / mp_max: MP (mp < 0 = KH2's MP Charge look: -mp = the charge so far, pink and flashing).
// Nothing is drawn when the last call is more than 250 ms old (the driver stopped: a load, the pause menu).
SORA_HUD_API void sora_hud_set(float hp, float hp_max, float mp, float mp_max, unsigned flags);
// The command menu's cursor: 0 Attack, 1 Magic, 2 Items, 3 Drive (-1 = no row selected). Default 0.
SORA_HUD_API void sora_hud_menu(int cursor);
// Nothing drawn until the next sora_hud_set.
SORA_HUD_API void sora_hud_off(void);
// (s320 magic) the rest of KH2's command menu, as Sora in BotW's SoraHudMenu (runtime/sora_hud.h there): the top page's
// entry states, the Magic page one level right, or the shortcut page (L held) instead of the top. Sent every update
// while magic is on (the driver looks it up by name: an older exe lacks it); none for 250 ms = the top page alone, as
// before. Entry states = KH2's (re:0x401D60): 0 usable, 2 below its MP cost (orange), 5 greyed.
typedef struct SoraHudPage {
    uint32_t size;          // sizeof(SoraHudPage) of the caller
    int32_t sub;            // -1 the top page only, 1 the Magic page open over it, 2 (s320 abilcmd) a page of the same
                            // look without the MAGIC title (LoK's Drive / Slate page look; its rows' names = the
                            // driver's text, sora_hud_menu_text, sub_label 255 = no atlas label)
    int32_t sub_cursor;     // the Magic page's selected row
    int32_t n_sub;          // its rows, 0..8
    uint8_t sub_label[8];   // cmd.bin label ids (4..7 = Fire Blizzard Thunder Cure)
    uint8_t sub_state[8];
    uint8_t top_state[4];   // Attack / Magic / Items / Drive
    int32_t shortcut;       // 1 = the shortcut page (rows Triangle / Square / Cross / Circle = X / Y / B / A)
    int8_t sc_label[4];     // -1 = an empty slot
    uint8_t sc_state[4];
} SoraHudPage;
SORA_HUD_API void sora_hud_menu_page(const SoraHudPage *p);
// (s320 abilcmd) text for the command menu (the row names cmd.bin has no label for: Ultrahand, Fuse ...): KH2 sys-font
// quads (runtime/sora_hud_quads.h struct SoraTkQuad, tex 1) in the MENU's own units (sora_hud_win.c menu_draw: the
// 512 x 416 frame at the HUD unit, rows at y = 410 - 22 * n + 22 * i), drawn by the camp layer (sora_camp_win.c) right
// after the HUD, only while the HUD drew the command menu in that present. Sent every update like the page (3 presents
// without a call = gone); n <= 0 hides them now. Unlike sora_hud_quads they do not hide the HUD.
struct SoraTkQuad;
SORA_HUD_API void sora_hud_menu_text(const struct SoraTkQuad *q, int n);
// render thread (sora_camp_win.c): the menu's place in the present the HUD just drew (menu unit -> target px:
// px = xf[0] + x * xf[2], py = xf[1] + y * xf[2]); 1 = the HUD drew the command menu this present (and clears it)
int sora_hud_menu_xform(float xf[3]);
// (s320 world) Legend of Kairi's Reaction Command slot (Sora in BotW runtime/sora_hud.c sora_hud_menu_rc, s134 rcslot): KH2's
// RC slot art (cmd.bin anim group 2 offered, 4 = the flash over it) above the command menu at menu-local (36, 377 - 22 x 4),
// the button icon (cmd.bin label 42 Triangle / 43 Y) in its circle, and the name text: q / n = KH2 sys-font quads
// (struct SoraTkQuad, tex 1) in the MENU's own units, composed by the driver at the slot's text origin (as
// sora_hud_menu_text; drawn by the camp layer right after the HUD, only while the HUD drew the slot in that present).
// state 0 = none, 1 = offered, 2 = flash. Resent every update; 100 ms without a call = gone (LoK: 3 presents at 30 fps).
// Returns 1 = drawn (cmd.bin has group 2 + the icon label), 0 = cannot (the driver keeps its own box), -1 = not loaded
// yet (ask again, no warning). Game thread. Used by tools/sora/driver/sora_totk_savept.h (the Save prompt).
SORA_HUD_API int sora_hud_menu_rc(int state, int icon_label, const struct SoraTkQuad *q, int n);
// render thread: > 0 = the HUD drew the RC slot in the present it just drew (and clears it); sora_camp_win.c draws its text
// then. (s321 e1) The value is 1 + (4 - the visible top rows): the camp layer moves the name 22 x (value - 1) menu units down.
int sora_hud_menu_rc_drawn(void);
// game thread -> the camp layer (sora_camp_win.c): the RC slot's name quads (n <= 0 = none)
void sora_camp_rc_text(const struct SoraTkQuad *q, int n);

// (s320 lockon) Legend of Kairi's lock-on HUD (Sora in BotW runtime/sora_hud.h sora_hud_target / sora_hud_enemy):
// the two KH2 lock-on icons from hud/lock.bin (tools/hudbake `lock`, 'SKLK' v2; TOTK_SORA_LOCK_ICON = 0 | <path>):
// kind 1 = the yellow AUTO target mark (where a swing will go), 2 = the blue-white R1 LOCK (inner arcs turning), 0 = none.
// world = the icon's point (TotK world metres), projected with the camera of the present's body draw (sora_draw_project).
// It flies in on a new kind, loops while it stays, plays KH2's release once when it goes. Game thread, every update.
SORA_HUD_API void sora_hud_target(int kind, const float world[3]);
// KH2's enemy HP gauge ('gaug' sprite groups 63-71) for the locked target: its life and max life (the game's numbers),
// life_max <= 0 hides it. One full bar per TOTK_SORA_HUD_EN_HP life (default 300, LoK's), more = extra bars (the pips).
// Place = LoK's shipped one (sora.c enemyhud 1: top-left, where the hearts were, left end 24 u in, centre line 22 u
// down; TOTK_SORA_HUD_ENEMY_LEFT=0 = KH2's top-right place, TOTK_SORA_HUD_EN_POS). Game thread, every update.
// Both are drawn only while the gauge's sora_hud_set is fresh and not hidden, and 250 ms after their last call = gone.
SORA_HUD_API void sora_hud_enemy(float life, float life_max);

// (s320 hud2) Legend of Kairi's Drive gauge, Drive page, dim, level-up panel and dream picker: Sora in BotW runtime/sora_hud.h,
// SAME names + signatures (the driver looks each up by name: an older exe lacks them = nothing drawn). Game thread.
// KH2's Drive gauge beside Sora's orb (hud/drive.bin = hudbake `drive`, 'SKDR'; TOTK_SORA_DRIVE_BIN = 0 | <path>): state 0
// hidden / 1 shown / 2 the summon plate, bars 0..max_bars full bars, fill 0..100 the next one (100 with bars = max_bars =
// full). Every update with sora_hud_set (a Drive Form's time goes through the same call, as LoK's dg_hud / fm_gauge);
// 250 ms without a call = hidden; drawn only while Sora's gauge is.
SORA_HUD_API void sora_hud_drive(int state, int bars, int fill, int max_bars);
// KH2's Drive screen dim: a black full-picture quad under the HUD at alpha a (0..1). Every update while dimmed; 100 ms
// without a call (LoK: 3 presents at BotW's 30) = off.
SORA_HUD_API void sora_hud_dim(float a);
// The top page's label for <slot> 0..3 (cmd.bin label id; default = the slot): 9 Revert in a Drive Form (cmd.bin's SKLX
// labels: 8 Valor Form, 9 Revert, 10 Wisdom Form ...). The Drive page = sora_hud_menu_page with sub 2 (no title).
SORA_HUD_API void sora_hud_menu_top(int slot, int label);

// KH2's Dream Weapon picker (hud/dream.bin = hudbake `dream`, 'SKDM'; TOTK_SORA_DREAM_BIN = 0 | <path>): a message box over
// a command-menu-style list of choices, drawn instead of the command menu while on. Labels = ids into dream.bin
// (LoK sora_dream.h SORA_DREAM_L_*). Every update it shows; 100 ms without a call = hidden (sora_hud_off too).
typedef struct {
    bool on;
    int n_text;
    int16_t text[4];  // the message lines, top to bottom (centred, on a dark box)
    int n_rows;
    int16_t row[4];   // the choices, top to bottom (KH2 command-menu slots; 0 rows = the message alone)
    int cursor;       // the selected row
} SoraHudDream;
SORA_HUD_API void sora_hud_dream(const SoraHudDream *d);
// (s321 zipfix) 1 the dream panel can be drawn (dream.bin loaded), 0 not tried yet, -1 never (no dream / cmd / hud bake)
SORA_HUD_API int sora_hud_dream_ready(void);

// KH2's level-up panel (dk::LEVEL_UP; hud/lvup.bin = hudbake `lvup`, 'SKLV'; TOTK_SORA_LVUP_BIN = 0 | <path>): the red
// "LEVEL UP! LV. n  Sora" panel at the top right with up to two of KH2's lines. One call = one panel; queued like KH2's
// LEVELUP_INFO (16 waiting at most, up to 4 shown at once stacked, each 200 KH2 frames = 3.3 s; the clock runs only
// while Sora's gauge shows). NULL = drop the queue and the panels on screen. Lines: KH2's order = the stats that grew,
// then the level's ability.
#define SORA_LVUP_STR 0x101          // "Strength Increased!"      (sys.bar 0xade)
#define SORA_LVUP_MAG 0x102          // "Magic Increased!"         (0xadf)
#define SORA_LVUP_DEF 0x103          // "Defense Increased!"       (0xae0)
#define SORA_LVUP_AP 0x104           // "Maximum AP Increased!"    (0xae1)
#define SORA_LVUP_ABILITY(item) (0x10000u + (uint32_t)(item))  // "<icon><name>!" (0xae8 + the KH2 item's name / icon)
#define SORA_LVUP_NAME_SORA 0u                                    // the name slot: "Sora" (sys.bar 0x51f)
#define SORA_LVUP_NAME_FORM(form) (0x200u + (uint32_t)(form))     // "Valor" / "Wisdom" (sys.bar 485 / 486, first word)
typedef struct {
    int level;         // 1..99 (the "LV." number)
    int n_lines;       // 0..2
    uint32_t line[2];  // SORA_LVUP_* keys, top to bottom (a key missing from lvup.bin = that line left out, logged)
    uint32_t name;     // SORA_LVUP_NAME_*: whose level (a key missing from lvup.bin = Sora, logged)
} SoraHudLevelUp;
SORA_HUD_API void sora_hud_levelup(const SoraHudLevelUp *u);

// (s321 e1) Legend of Kairi's party / summon / Mickey HUD (Sora in BotW runtime/sora_hud.c / .h), SAME names + signatures
// (the driver looks each up by name: an older exe lacks them = one line + nothing drawn there). Game thread.
// KH2's party plates above Sora's ring (hud/party.bin = hudbake `party`, 'SKPT'; TOTK_SORA_PARTY_BIN = 0 | <path>): member 0
// / 1 (Donald's / Goofy's slot), HP / MP (mp < 0 = MP Charge, -mp = its progress), shown. Every update; 250 ms without a
// call = that plate hidden. Drawn only while Sora's gauge is.
SORA_HUD_API void sora_hud_party(int member, float hp, float hp_max, float mp, float mp_max, bool shown);
// who stands in a party slot (on change): the KH2 character (2 Donald, 3 Goofy, 5 Auron, 6 Mulan, 7 Aladdin, 8 Jack Sparrow,
// 13 Riku, 15 Ping), 0 = the slot's own. A character without a face in party.bin keeps the slot's own face (logged).
SORA_HUD_API void sora_hud_party_face(int slot, int kh2_char);
// the portrait in Sora's orb (on change): 0 Sora, 1 Roxas (none in Tears: Sora's face), 2 Mickey (hud/mkface.bin,
// TOTK_SORA_MKFACE_BIN = 0 | <path>; missing = Sora's face)
SORA_HUD_API void sora_hud_face_id(int who);
// the summon's face on KH2's orb plate, drawn with the Drive gauge (hud/sumface.bin, TOTK_SORA_SUMFACE_BIN = 0 | <path>; on
// change): 0 none (the plate fades out), 1 Chicken Little, 2 Stitch, 3 Genie, 4 Peter Pan, 5 Tinker Bell's spare image
SORA_HUD_API void sora_hud_summon_face(int id);
// which of the 4 top rows are drawn (bit i = slot i; 0 / 0xF = all, the default): page 2 = 0xB (no Party slot). The rows
// are packed (frame, last-row cap, cursor, RC slot follow). Kept until the next call.
SORA_HUD_API void sora_hud_menu_rows(int mask);
// KH2's button pane instead of the command menu (Mickey's Jump / Pearl / Attack, FPS Mode's rows): n rows 0..4 (0 = off),
// top to bottom: cmd.bin label ids, button-icon label ids (30..32 Circle / Square / Cross, 33..35 Xbox B / X / A), entry
// states. Every update; 100 ms without a call = gone. 1 = drawn (cmd.bin has labels 28..35), 0 = the normal menu stays.
SORA_HUD_API int sora_hud_menu_pad(int n, const int8_t *lab, const int8_t *btn, const uint8_t *st);

// ---- render thread (gfx_present.c present_image, under its lock, right after Sora's body pass)
#ifdef VK_VERSION_1_0
// Records the HUD into cb (outside any rendering; its own dynamic rendering, colour only): target = a view in
// COLOR_ATTACHMENT_OPTIMAL of ext's size, fmt its format; to = where the game's picture lies in it {x, y, w, h} (the
// HUD is laid out on the picture, KH2's 448-unit-tall screen); layer = the target is HDR10's RGBA8 menu image
// (premultiplied over a clear 0, composed at the HUD's white by vk_hdr_ui_compose). slot = the present's frame slot
// (its fence was waited: that slot's vertex buffer is free). Leaves a colour-attachment write -> colour-attachment
// read/write memory barrier behind. 1 when something was drawn.
int sora_hud_present_vk(VkCommandBuffer cb, unsigned slot, VkImageView target, VkFormat fmt, VkExtent2D ext,
                        const int to[4], int layer);
#endif

// ---- render thread, every present (gfx_present.c present_image)
// plat_now_ns() of the last present that drew KH2's gauge (0 = never)
uint64_t sora_hud_gauge_drawn_ns(void);
// TotK's own hearts / stamina wheel hidden while KH2's gauge shows (runtime/sora_tkhud_win.c, TOTK_SORA_HIDE_TOTK_HUD)
void sora_tkhud_tick(void);
