// Sora in TotK (Tears of the Keyblade), s320 magic: KH2's Magic with MP for the puppet driver - Fire, Blizzard, Thunder,
// Cure - from the command menu, with the Legend of Kairi controls (user s320: "the same controls we used from legend of
// kairi"). Included once by sora_totk.c after sora_totk_target.h (it uses the combo's pad / gate / motion layer, the
// hits' KH2 damage + kill watch, the hurt rule and the target block). Game thread only.
//
// Ported by copy from Sora in BotW, D:/SoraBotW/src/sw-a41 runtime/sora.c ("Legend of Kairi" @ 639685bb, same names):
//   KH_SPELLS (:3318), MP + mp_change / mp_tick (:3335-3352, re:0x3D3CF0 / re:0x3C0DE0), spell_list / spell_state
//   (:3446 / :3454, re:0x401D60), menu_tick (:3460, the top page + Magic page + the shortcut page, re:0x3F2470), the cast
//   start in the combo (:9771-9794: combo_gate, the finisher's FinishMotion, the air motion), cast_tip / cast_frame
//   (:3557-3570), the spell tiers (:3573-3600), spell_spawn (:3671), spell_hit (:3694, the damage part), spell_tick
//   (:3850: Fire's ring on Sora, Blizzard's shard + the s59 homing assist, Thunder's bolt at the target, Cure's heal),
//   the cast frame + MP spend (:10118-10130) and the HUD feed of hud_update (:4190, :4246-4268).
//   Ported later in other files (hooks below): Wisdom's shots + the Drive gauge per hit (sora_totk_form.h / drive.h),
//   element Boosts (abil.h), the airhold pop (airhold.h), (s322 magic2) Magnet / Reflect + Scan / Leaf Bracer / Magic
//   Lock-On (sora_totk_magic2.h). TotK's own freeze / shock (LoK mgelem): sora_totk_magicelem.h. NOT ported: fire on BotW's world
//   (fire_world / brk_spell / bb_spell), the duel, Roxas' menus.
//
// KH2 numbers (VERIFIED, re-read s320 in D:/KH2Extract/kh2_first/original/03system.bin): cmd 0x31 / 0x33 / 0x32 / 0x34
// at 0x9C4 / 0xA24 / 0x9F4 / 0xA54 with MP cost at +0x1C = 12 / 15 / 18 / 255 (255 = all MP), prty MpChargeTime at
// 0x17CFC = 3000.0 KH frames. Cast motions (sora_motion.bin, P_EX100.mset; LoK's magc rows 00battle @0x339A8..): Fire
// 56 / finisher 57 / air 58, Blizzard 59 / 60 / 61, Thunder 62 / 63 / 64, Cure 65 / - / 67; the cast frame = the
// motion's frame trigger 17 whose parameter is the motion id (Fire 22, Fira-finisher 28, Blizzard 16, Thunder 18 ...).
// Spell power (00battle atkp, VERIFIED in LoK s87c): Fire 502 ticks 50 x 3 waves (the last 150), Blizzard 248 and
// Thunder 250 Power 250. Damage = the hits' KH2 formula (sora_totk_hits.h sl_kh_apply) with Sora's Magic: LV 1 Mag 6
// (KH2 lvup, VERIFIED) + the Kingdom Key's 1 (03system.bin@0x13ED4, VERIFIED) = 7.
// GUESS / LoK's own (marked in LoK too): the spells' shapes (PHH spells_kh2.py radii / speeds: Fire ring r 200 h 80,
// Blizzard shard 40 cm a frame for 30 frames r 80, Thunder burst r 170 after 6 frames, 300 cm ahead without a target),
// the cast glow's place (110 cm up, 50 cm ahead), Cure = 2 hearts (user s85f in LoK: TOTK_SORA_CUREQ quarter hearts),
// Blizzard's homing assist (LoK's user wish s59, KH2 Lv1 does not home: TOTK_SORA_BLIZ_HOME=0 = off), the tier LVs
// (25 / 50, LoK's numbers), Sora's max MP = KH2's base 100 (no Get Bonus rows yet).
//
// The controls = Legend of Kairi's (sora.c menu_tick; Switch buttons, the same bits in TotK's pad):
//   d-pad Up / Down     move the cursor (top page: Attack / Magic / Items / Drive; Magic page: Fire .. Cure)
//   d-pad Right or A    open the row (Magic opens its page; Items / Drive greyed = KH2's error sound)
//   A                   on the Magic page: cast the selected spell (a cast is a combo step: combo_gate, as KH2)
//   B or d-pad Left     close the Magic page (the cursor goes back to Attack)
//   L held              KH2's shortcut page: L + X / Y / B / A = Fire / Blizzard / Thunder / Cure (KH2 Triangle /
//                       Square / Cross / Circle; LoK's default slots, sora_levels.h SC = {0, 1, 2, 3})
// TotK side (the block, runtime/sora_input.h RULE: a button is Sora's for as long as he could use it, never as a reaction
// to its press): while magic runs (free play, Sora drawn) the d-pad is always Sora's (TotK's quick menus get none), L too
// (TotK's ability wheel gets none) unless TOTK_SORA_MAGIC_L=0; A while the cursor is off Attack or the Magic page is open;
// B while the Magic page is open; X / Y / B / A while L is held. Link busy with his own things (the combo's verb_busy:
// riding, carrying, abilities, a bow, talking ...) = the menu rests and Link has all of it (as the combo's Y, rev2 N2).
// With the cursor on Attack, A stays TotK's (pick up / talk), as in LoK where A on Attack was Sora's attack.
// USER DECISIONS (listed in the s320 report, not decided here): L and the d-pad are TotK buttons Sora needs (Ultrahand /
// Fuse / Ascend / Recall / Autobuild on L, weapon / shield / item quick menus + the whistle on the d-pad); LoK's confirm
// is A while Sora's attack in TotK is Y (LoK had attack + confirm on one button).
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_MAGIC=1 (default 1 = ON; 0 = OFF: no menu input, no MP,
// MP 100 / 100 on the HUD and the top page at Attack, exactly the driver before it), TOTK_SORA_MAGIC_L=0 (no shortcut
// page: L stays TotK's), TOTK_SORA_MAGIC_AIR=0 (casts on the ground only), TOTK_SORA_MAGIC_LOG=0 (no per-event lines),
// TOTK_SORA_CUREQ=<quarter hearts> (default 8), TOTK_SORA_MP_CHARGE=<KH frames> (default 3000), TOTK_SORA_BLIZ_HOME=0,
// TOTK_SORA_SPTIER=1..3 (force a tier; 0 = by Sora's LV), TOTK_SORA_SPTIER2 / 3=<LV> (25 / 50).
// Levels hook (helper `levels`, sora_totk_levels.h, merged s320): g_mg_level / g_mg_mag / g_mg_on_hit, set in magic_init
// to Sora's LV, his KH2 Magic at that LV and the levels' kill credit (NULL = LV 1 tiers, Mag 6, no EXP for spell kills).
//
// Host test: tools/sora/driver/magic_test.c (SORA_MG_HOST: only the pure part below, no game calls).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

// ---- the pad (runtime/sora_input.h bits = LoK's BTN_*: A 0 = KH2 Circle, B 1 = Cross, X 2 = Triangle, Y 3 = Square)
// (s320 layout) With TOTK_SORA_LAYOUT=1 the exe maps the face buttons by KH2's positions (runtime/sora_layout.h FIELD:
// Circle = Y, Cross = X, Triangle = A, Square = B), so the same four KH2 buttons are other Switch bits: mg_face_layout.
static uint64_t g_mg_face[4] = {1ull << 0, 1ull << 1, 1ull << 2, 1ull << 3};   // MG_A (Circle), MG_B (Cross), MG_X (Triangle), MG_Y (Square)
#define MG_A (g_mg_face[0])
#define MG_B (g_mg_face[1])
#define MG_X (g_mg_face[2])
#define MG_Y (g_mg_face[3])
static void mg_face_layout(bool kh2) {
    static const uint64_t lok[4] = {1ull << 0, 1ull << 1, 1ull << 2, 1ull << 3}, kh[4] = {1ull << 3, 1ull << 2, 1ull << 0, 1ull << 1};
    for (int i = 0; i < 4; i++) g_mg_face[i] = kh2 ? kh[i] : lok[i];
}
#define MG_L (1ull << 6)
#define MG_LEFT (1ull << 12)
#define MG_UP (1ull << 13)
#define MG_RIGHT (1ull << 14)
#define MG_DOWN (1ull << 15)
#define MG_DPAD (MG_LEFT | MG_UP | MG_RIGHT | MG_DOWN)
#define MG_FACE (MG_A | MG_B | MG_X | MG_Y)

#ifndef SORA_MG_HOST   // (the driver: KH2's menu sounds through BotW's player, the per-event lines into the driver log)
int sora_sfx_event(const char *name, float gain);   // (sora_totk_sfx.c = BotW's sora_sfx.c)
static int g_mg_log = 1;   // TOTK_SORA_MAGIC_LOG
#define MG_SFX(name) ((void)sora_sfx_event((name), 1.0f))
#define MG_LOG(...) (g_mg_log ? LOG(__VA_ARGS__) : (void)0)
#endif
#ifndef MG_SFX
#define MG_SFX(name) ((void)0)
#endif
#ifndef MG_LOG
#define MG_LOG(...) ((void)0)
#endif

// ---- KH2's spells (sora.c KH_SPELLS; s322 magic2: + Magnet / Reflect, LoK s133 sora_magic2.h, their own state in
// sora_totk_magic2.h; owned only through g_mg_owned: NULL = the four spells exactly as before)
enum { SPELL_FIRE, SPELL_BLIZZARD, SPELL_THUNDER, SPELL_CURE, SPELL_MAGNET, SPELL_REFLECT, NSPELL };
typedef struct { const char *name; int cmd, cost, motion, air_motion, finish; } KhSpell;
static const KhSpell KH_SPELLS[NSPELL] = {
    {"fire", 49, 12, 56, 58, 57},       // 03system.bin@0x9C4 (cost +0x1C), 00battle magc @0x339A8
    {"blizzard", 51, 15, 59, 61, 60},   // @0xA24, @0x33AF8
    {"thunder", 50, 18, 62, 64, 63},    // @0x9F4, @0x33C48
    {"cure", 52, 255, 65, 67, -1},      // @0xA54, @0x33D98 (Cost 255 = all MP; no finisher)
    // (s322 magic2 = LoK sora.c KH_SPELLS rows 4 / 5, s133) cmd 174 Cost 30 @03system.bin@0x1F24, magc @0x33EE8 (ground 68,
    // air 70, no finisher); cmd 177 Cost 10 @0x1FB4, magc @0x34038 (ground 71, finisher 72, air 73)
    {"magnet", 174, 30, 68, 70, -1},
    {"reflect", 177, 10, 71, 73, 72},
};
static const char *const SP_TIER_NAME[NSPELL][3] = {
    {"Fire", "Fira", "Firaga"}, {"Blizzard", "Blizzara", "Blizzaga"}, {"Thunder", "Thundara", "Thundaga"}, {"Cure", "Cura", "Curaga"},
    {"Magnet", "Magnera", "Magnega"}, {"Reflect", "Reflera", "Reflega"}};   // (sys.bar 1300-1305, LoK)
// (s322 magic2, LoK mg_owned / sora_unlock.h ul_spell_owned) Magnet / Reflect owned (TotK temples, sora_totk_magic2.h);
// NULL = neither (the four spells only, exactly the menu before)
static bool (*g_mg_owned)(int sp);
static bool spell_owned(int sp) { return sp >= 0 && sp < NSPELL && (sp < SPELL_MAGNET || (g_mg_owned && g_mg_owned(sp))); }
static int spell_list(int out[NSPELL]) {   // (LoK sora.c spell_list) the Magic page's rows: the owned spells in KH_SPELLS order
    int n = 0;
    for (int sp = 0; sp < NSPELL; sp++)
        if (spell_owned(sp)) out[n++] = sp;
    return n;
}

// ---- MP (sora.c MP: KH2 base 100; charge > 0 = MP Charge). (s321 share3) The rules are LoK's runtime/sora_mp_core.h,
// compiled from SORA_BOTW_SRC through -I (no copy here; recon/s321/S321_HELPER_SHARE3.md); the names below stay for this
// file and the headers that use MP (items, orbs, limit, kbthrow, drive, savept)
#include "sora_mp_core.h"
static MpState MP = {100, 100, 0, 0};
static float g_mp_charge_time = 3000;   // prty MpChargeTime, KH frames (03system.bin@0x17CFC, VERIFIED s320)
static bool mp_charging(void) { return mpc_charging(&MP); }
// re:0x3D3CF0: below 0 -> MP Charge (exactly 0 left: no charge). Returns 1 when the charge started.
static bool (*g_mp_inf)(void);   // (s323 growth: the Debug Menu's Infinite MP, LoK dbm_inf_mp: a spend costs nothing; NULL = as before)
static int mp_change(int delta) { return delta < 0 && g_mp_inf && g_mp_inf() ? 0 : mpc_change(&MP, delta, g_mp_charge_time); }
// re:0x3C0DE0: at 0 the charge ends with full MP. Returns 1 when it ended.
static int mp_tick(float kh) { return mpc_tick(&MP, kh); }
// the cost a cast takes (sora.c: Cure = all MP and one more, so the charge starts)
static int mp_cost_delta(int sp) { return mpc_cost_delta(&MP, KH_SPELLS[sp].cost); }
// KH2 entry state (re:0x401D60): 0 usable, 2 usable below its Cost, 5 greyed
static bool (*g_mg_no_magic)(void);   // (s320 drive, sora_totk_form.h: a form without Magic / the Drive's change; NULL = never)
static int spell_state(int sp) {
    if (mpc_empty(&MP) || sp < 0 || sp >= NSPELL || !spell_owned(sp) || (g_mg_no_magic && g_mg_no_magic())) return 5;
    return mpc_cost_state(&MP, KH_SPELLS[sp].cost);
}
static bool magic_ok(void) { return !mp_charging() && MP.mp > 0 && !(g_mg_no_magic && g_mg_no_magic()); }   // re:0x401D60 Execute 2 / re:0x3C1D10 (LoK: + !fm_no_magic)

// ---- the command menu (sora.c M + menu_tick)
static struct {
    int cursor;       // top page entry (0 Attack .. 3 Drive)
    int sub;          // -1 none, 1 = the Magic page
    int sub_cursor;   // row of the Magic page (spell_list order: the four are Sora's from the start, as LoK; s322 magic2: + the owned Magnet / Reflect)
    bool shortcut;    // L held: the shortcut page
    float dead;       // KH frames the menu is dead after a cast (disable_command_time 8, re:0x3B21D0)
} M = {0, -1, 0, false, 0};
static int g_mg_sc[4] = {SPELL_FIRE, SPELL_BLIZZARD, SPELL_THUNDER, SPELL_CURE};   // X Y B A (LoK SC.sc default)
static int g_mg_l = 1;   // L = the shortcut page (TOTK_SORA_MAGIC_L)
// (s320 abilcmd, sora_totk_abilcmd.h; NULL while TOTK_SORA_ABILCMD is off = the menu exactly as before) the Items slot's
// page (LoK's Slate row): items_open(left) opens it from the top page (left = d-pad Left on any row, LoK slateleft) and
// says whether it did; sub_tick runs that page (M.sub 2) and eats its presses
static bool (*g_mg_items_open)(bool left);
static void (*g_mg_sub_tick)(uint64_t *press);
// (s320 drive, sora_totk_form.h; NULL while TOTK_SORA_DRIVE is off = the Drive slot greyed as before) A / Right on the
// Drive slot: Revert in a form, else the Drive page (M.sub 3); false = greyed (the error below)
static bool (*g_mg_drive_open)(uint64_t *press);
// (s321 forms2, sora_totk_limit.h; NULL = as before) A / Right on the Magic slot when Magic is off (LoK: Limit Form's "Limit"
// page, M.sub 5); false = greyed (the error below)
static bool (*g_mg_magic_open)(uint64_t *press);
// (s321 s1, sora_totk_summon_menu.h; NULL = as before) KH2's second top page (LoK smn_top_tick): true = it ran the top page
// itself (page 2 up, or a summon's pane); and the top page's d-pad Left / Right (LoK smn_toggle: Left = page 2 once a summon
// is owned; Right on Attack = the abilcmd page, LoK's Slate rule): true = handled
static bool (*g_mg_top_tick)(uint64_t *press);
static bool (*g_mg_left)(uint64_t *press);

// The spell to cast (>= 0) or -1; eats the presses it used (sora.c menu_tick, the pages TotK has)
static int menu_tick(uint64_t *press, uint64_t held, float kh) {
    if (M.dead > 0) M.dead -= kh;
    bool sc = g_mg_l && (held & MG_L);   // re:0x3F2470: the shortcut menu while L1 is held
    if (sc != M.shortcut) M.shortcut = sc, MG_SFX("page"), MG_LOG("magic: menu: shortcut %s", sc ? "on" : "off");
    if (M.shortcut) {
        uint64_t face = *press & MG_FACE;
        int slot = (face & MG_X) ? 0 : (face & MG_Y) ? 1 : (face & MG_B) ? 2 : (face & MG_A) ? 3 : -1;
        *press &= ~MG_FACE;
        if (slot < 0 || M.dead > 0) return -1;
        int sp = g_mg_sc[slot];
        if (sp < 0) { MG_SFX("error"); MG_LOG("magic: menu: shortcut %d empty (error)", slot); return -1; }
        if (spell_state(sp) >= 4) { MG_SFX("error"); MG_LOG("magic: menu: shortcut %s greyed (error)", KH_SPELLS[sp].name); return -1; }
        return sp;
    }
    if (g_mg_top_tick && g_mg_top_tick(press)) return -1;   // (s321 s1: page 2)
    if (M.sub < 0) {
        if (*press & MG_UP) M.cursor = (M.cursor + 3) % 4, MG_SFX("cursor"), MG_LOG("magic: menu: cursor %d", M.cursor);
        if (*press & MG_DOWN) M.cursor = (M.cursor + 1) % 4, MG_SFX("cursor"), MG_LOG("magic: menu: cursor %d", M.cursor);
        bool open = (*press & MG_RIGHT) || ((*press & MG_A) && M.cursor != 0);
        if (open && M.cursor == 1 && magic_ok())
            M.sub = 1, M.sub_cursor = 0, *press &= ~MG_A, MG_SFX("submenu"), MG_LOG("magic: menu: Magic open");
        else if (open && M.cursor == 2 && g_mg_items_open && g_mg_items_open(false)) *press &= ~MG_A;   // (s320 abilcmd)
        else if (g_mg_left && g_mg_left(press)) {}   // (s321 s1: LoK smn_toggle, before the slateleft below)
        else if ((*press & MG_LEFT) && g_mg_items_open && g_mg_items_open(true)) {}   // (s320 abilcmd: LoK slateleft)
        else if (open && M.cursor == 3 && g_mg_drive_open && g_mg_drive_open(press)) {}   // (s320 drive: Revert / the Drive page)
        else if (open && M.cursor == 1 && g_mg_magic_open && g_mg_magic_open(press)) {}   // (s321 forms2: Limit Form's Limit page)
        else if (open && M.cursor != 0)   // (Items / Drive: not in TotK yet; Magic with no MP)
            *press &= ~MG_A, MG_SFX("error"), MG_LOG("magic: menu: entry %d greyed (error)", M.cursor);
        return -1;   // (cursor on Attack: A stays TotK's)
    }
    if (M.sub != 1) {   // (s320 abilcmd: the Items slot's page; none without its hook)
        if (g_mg_sub_tick) g_mg_sub_tick(press);
        else M.sub = -1;
        return -1;
    }
    int list[NSPELL], nspl = spell_list(list);   // (s322 magic2: LoK's owned rows; without g_mg_owned = the four, as before)
    if (M.sub_cursor >= nspl) M.sub_cursor = 0;
    if (*press & MG_UP) M.sub_cursor = (M.sub_cursor + nspl - 1) % nspl, MG_SFX("cursor"), MG_LOG("magic: menu: magic cursor %d", M.sub_cursor);
    if (*press & MG_DOWN) M.sub_cursor = (M.sub_cursor + 1) % nspl, MG_SFX("cursor"), MG_LOG("magic: menu: magic cursor %d", M.sub_cursor);
    if (*press & (MG_B | MG_LEFT)) {   // cancel / left: back, top cursor to 0 (re:0x3B11E0, re:0x3B20F0)
        *press &= ~MG_B;
        M.sub = -1, M.cursor = 0;
        MG_SFX("cancel"), MG_LOG("magic: menu: Magic closed");
        return -1;
    }
    if (*press & MG_A) {
        *press &= ~MG_A;
        int sp = list[M.sub_cursor];
        if (M.dead > 0 || spell_state(sp) >= 4) { MG_SFX("error"); MG_LOG("magic: menu: %s greyed (error)", KH_SPELLS[sp].name); return -1; }
        return sp;   // (the page stays open until the cast starts: cast_start closes it)
    }
    return -1;
}
// (TotK) the buttons KH2's menu may use now, blocked from Link (runtime/sora_input.h RULE: before the press)
static uint64_t menu_block(uint64_t held) {
    uint64_t m = MG_DPAD;
    if (g_mg_l) m |= MG_L;
    if (M.sub >= 0 || M.cursor != 0) m |= MG_A;
    if (M.sub >= 0) m |= MG_B;
    if (g_mg_l && (held & MG_L)) m |= MG_FACE;
    return m;
}
// the menu's executed reset (re:0x3B21D0, sora.c at the cast start)
static void menu_executed(void) { M.dead = 8, M.sub = -1, M.cursor = 0, M.sub_cursor = 0; }

// ---- the tiers (sora.c s87c: Fire -> Fira -> Firaga by Sora's LV; 0 / 1 / 2 = KH2 Lv1 / Lv2 / Lv3)
static int g_sp_lv2 = 25, g_sp_lv3 = 50, g_sp_force = 0;   // (LoK's unlock LVs, GUESS)
// (s321 share3) SP_FIRE_R / SP_FIRE_LAST / SP_POW / SP_THU_R / SP_BLIZ_SPD / SP_BLIZ_LIFE / SP_CURE_X2 + the tier rule: LoK's
// sora_mp_core.h; the two rows LoK has inline in its spell_tick (the ring's height, the shard's radius) stay here
static const int SP_FIRE_H[3] = {80, 130, 180}, SP_BLIZ_RAD[3] = {80, 100, 120};
static int spell_tier_of(int lv) { return mpc_spell_tier(lv, g_sp_lv2, g_sp_lv3, g_sp_force); }
// the command-menu label of a spell (cmd.bin 4..7 = Fire Blizzard Thunder Cure; the TotK HUD reads only labels 0..7,
// so Fira .. Curaga (15..22 in LoK's atlas) show their Lv1 names: GUESS until the HUD reads the SKLX trailer)
static int spell_label(int sp) { return 4 + sp; }
// (s322 magic2, LoK sora.c spell_label MG_LABEL_BASE) cmd.bin labels 36..41 = Magnet Magnera Magnega Reflect Reflera Reflega
// (sys.bar 1300-1305; LoK's hud bake has them: D:/SoraBotW/data/hud/cmd.bin SKLX n 75); the first four as spell_label
#define MG_LABEL_BASE 36
static int spell_label_t(int sp, int tier) {
    if (sp < SPELL_MAGNET) return spell_label(sp);
    return MG_LABEL_BASE + (sp - SPELL_MAGNET) * 3 + (tier < 0 ? 0 : tier > 2 ? 2 : tier);
}
// Cure's heal in quarter hearts (sora.c: q x Cura 1.5 / Curaga 2)
static int cure_quarters(int q, int tier) {
    int v = q * SP_CURE_X2[tier < 0 ? 0 : tier > 2 ? 2 : tier] / 2;
    return v < 1 ? 1 : v;
}

// ---- the spells' shapes (sora.c spell_tick; KH cm, enemy feet relative to the spell's point, y up)
static bool fire_in(float dx, float dy, float dz, int tier) {   // the ring on Sora
    float r = (float)SP_FIRE_R[tier], h = (float)SP_FIRE_H[tier];
    return dx * dx + dz * dz < r * r && dy > -h && dy < 2 * h;
}
static bool bliz_in(float dx, float dy, float dz, int tier) {   // the shard
    float r = (float)SP_BLIZ_RAD[tier];
    return dx * dx + dz * dz < r * r && dy > -2 * r && dy < 2 * r;
}
static bool thunder_in(float dx, float dy, float dz, int tier) {   // the burst around the bolt
    float r = (float)SP_THU_R[tier];
    return dx * dx + dz * dz + dy * dy < r * r * 4 && dx * dx + dz * dz < r * r;
}
// Fire's waves: hits at 0 / 18 / 36 KH frames (the last one Power SP_FIRE_LAST). next = the wave not hit yet, t = the
// ring's age before this update: that wave when it is due, else -1 (one wave per update, each once)
static int fire_wave(int next, float t) { return next <= 2 && t >= 18.0f * (float)next ? next : -1; }
// the cast frame: the motion's frame trigger 17 whose parameter is the motion id (sora.c cast_frame); else its first
// trigger 17, else 0. ft = {u16 frame, u8 id, u8 n, i16 p1, i16 p2} x nft (sora_motion.bin)
static float cast_frame_of(const uint8_t *ft, int nft, int motion) {
    float first = -1;
    for (int i = 0; ft && i < nft; i++) {
        uint16_t fr;
        int16_t p1;
        memcpy(&fr, ft + i * 8, 2), memcpy(&p1, ft + i * 8 + 4, 2);
        if (ft[i * 8 + 2] != 17) continue;
        if (p1 == motion) return fr;
        if (first < 0) first = fr;
    }
    return first < 0 ? 0 : first;
}

#ifndef SORA_MG_HOST
// =====================================================================================================================
// The game glue (the driver's state: S, A, g_pad, the enemy list, the fx / sfx / life calls)
#define SP_MAGIC 2   // A.special: a cast plays (sora_totk_combo.h SP_NONE 0 / SP_ATTACK 1)
#define MG_KEY_MAG 1   // Kingdom Key Magic (sora_kb.h KB_TAB, 03system.bin@0x13ED4)
// (s320 menuc, sora_totk_abil.h with TOTK_SORA_ABIL=1: Fire / Blizzard / Thunder Boost, LoK spell_hit; NULL = as before)
static int (*g_spell_dmg_hook)(int spell, int dmg);
static int kbt_key_mag(void);   // (s320 menub, sora_totk_kb.h: the held Keyblade's Mag; TOTK_SORA_KB off = MG_KEY_MAG)
#define MG_SORA_MAG 6  // KH2 Sora LV 1 Magic (kh2_sora_levels.json, VERIFIED)
__declspec(dllimport) int sora_fx_event(const char *name, const float pos[3], float yaw, float scale);   // (runtime/sora_fx.h)

// the exe's (looked up by name: an older totk.exe lacks them, the DLL still loads)
#define sora_hud_set sora_hud_set_exe_side_
#define sora_hud_menu sora_hud_menu_exe_side_
#define sora_hud_off sora_hud_off_exe_side_
#define sora_hud_menu_page sora_hud_menu_page_exe_side_
#include "../../../runtime/sora_hud.h"   // (SoraHudPage)
#undef sora_hud_set
#undef sora_hud_menu
#undef sora_hud_off
#undef sora_hud_menu_page
static struct {
    void (*page)(const SoraHudPage *);
    int (*alive)(int);
    void (*move)(int, const float *, float);
    void (*kill)(int);
    void (*fadeout)(int, float);
} MGX;
static void fx_move(int h, const float p[3], float yaw) { if (MGX.move && h >= 0) MGX.move(h, p, yaw); }
static void fx_kill(int h) { if (MGX.kill && h >= 0) MGX.kill(h); }
static void fx_fadeout(int h, float f) { if (MGX.fadeout && h >= 0) MGX.fadeout(h, f); else fx_kill(h); }
static bool fx_alive(int h) { return MGX.alive && h >= 0 && MGX.alive(h); }

// the levels hook (helper `levels`: sora_totk_levels.h): NULL = LV 1, Mag 6, no EXP credit for spell kills
static int (*g_mg_level)(void);
static int (*g_mg_mag)(void);
static void (*g_mg_on_hit)(const SoraTotkEnemy *e, int after);
// (s323 worldobj, sora_totk_world.h; NULL = nothing) LoK brk_spell + bb_spell: a spell's area vs TotK's world objects (how 0
// Fire wave, 1 Blizzard shard, 2 Thunder burst; centre + radius / below / above in metres); returns the objects hit
static int (*g_mg_world)(int how, const float c[3], float r, float below, float above);
// (s324 hltears, sora_totk_heartless.h with TOTK_SORA_HEARTLESS=1; NULL = as before) LoK hl_spell next to du_spell: kind 0 Fire /
// 1 Blizzard / 2 Thunder with its Power on a cylinder r around c, feet between lo and hi (m; true = one was hit), and
// hl_thunder_aim: a locked Heartless = where the bolt falls (true = aimed)
static bool (*g_mg_extra)(int kind, int power, const float c[3], float r, float lo, float hi);
static bool (*g_mg_aim)(uint64_t target, float at[3]);
// (s332 tfirefar, the co-op driver's sora_totk_netfire.h with TOTK_SORA_NET_FIRE=1; NULL = as before) LoK fire_world's
// net_fire_note: each Fire wave's centre (Sora's feet), last wave, radius / height in metres, to the friends' games
static void (*g_mg_fire_net)(const float c[3], bool last, float r, float h);
// (s337 tfire, sora_totk_fireignite.h with TOTK_SORA_FIRE_IGNITE=1; NULL = as before) LoK fire_world's fire objects: each Fire
// wave lights the campfires / pots / torches within 2.6 m of Sora's feet (c), last = the third wave
static void (*g_mg_fire_ign)(const float c[3], bool last);
static void (*g_mg_on_dg)(int atkp);   // (s320 drive: a spell hit's atkp key for the Drive gauge, sora_totk_drive.h dg_hit)
static int mg_lv(void) { int l = g_mg_level ? g_mg_level() : 1; return l < 1 ? 1 : l > 99 ? 99 : l; }
static int mg_mag(void) { return g_mg_mag ? g_mg_mag() : MG_SORA_MAG; }
// (wired in magic_init: sora_totk_levels.h is included before this file) Sora's LV + KH2 Magic from his level
// (TL_LV = KH2 lvup, VERIFIED there), LV 1 / Mag 6 while TOTK_SORA_LEVELS is off; spell kills credit EXP as blade kills
static int mg_tl_lv(void) { return TL.on ? tl_rule_lv() : 1; }   // (s323 growth: tl_rule_lv = the Debug Sora Level, LoK sl_lv)
static int mg_tl_mag(void) { return TL.on && tl_rule_lv() >= 1 && tl_rule_lv() <= 99 ? TL_LV[tl_rule_lv() - 1].mag : MG_SORA_MAG; }

static int g_mg_on = 1, g_mg_air = 1, g_cure_q = 8, g_bliz_home = 1;  // magic default ON since s320 (check PASS; user: L = KH2 shortcuts, d-pad = command menu)
static float g_bliz_r = 500, g_bliz_turn = 0.07f;   // (LoK s59 assist: cm, rad per KH frame)
static struct {
    bool live;          // magic runs this update (free play, Sora drawn): set by magic_pre, cleared by magic_post
    int verb;
    float kh;
    int pending;        // a spell the menu chose this update (-1 none)
    uint64_t block;     // the menu's buttons (menu_block), sent with the combo's block
    int tier_said;
} MG = {.pending = -1, .tier_said = -1};
static uint64_t (*g_mg_prev_block)(void);
static void (*g_mg_page_hook)(SoraHudPage *pg);   // (s320 abilcmd: the Items slot's state + its page, sora_totk_abilcmd.h)
// (s322 magic2, sora_totk_magic2.h; each NULL = exactly as before) Magnet / Reflect's own state (LoK sora_magic2.h mg_spawn /
// mg_tick / mg_cancel), Magic Lock-On at a cast's start (LoK pab_cast_lock), the test aid's cast (MG.pending, before the cast)
static void (*g_mg2_spawn)(int kind, const float feet[3], float face, uint64_t target, uint32_t target_id);
static void (*g_mg2_tick)(float kh, const float feet[3]);
static void (*g_mg2_cancel)(const char *why);
static void (*g_mg_cast_hook)(int spell);
static int (*g_mg2_test)(int verb);
static unsigned g_casts_n, g_casts_drop, g_spell_hits, g_spell_kills, g_cure_n;   // (summary)

// the playing cast (sora.c C)
static struct { int spell; float cast_at; bool fired; int fx_cast; int tier; } C = {-1, 0, false, -1, 0};
// spell objects (sora.c SpellObj; KH cm and KH frames; pos = TotK metres)
typedef struct {
    bool on;
    int kind, tier, nhit, ticks, fx;
    float t, pos[3], dir[2];
    uint64_t target, home;
    uint32_t target_id;
    uint64_t hit_actor[16];
} SpellObj;
static SpellObj g_spells[4];
static int g_cure_fx[2] = {-1, -1};

static void mg_sfx(const char *name) { sora_sfx_event(name, 1.0f); }

static int spell_tier(void) { return spell_tier_of(mg_lv()); }
// the cast glow's place: the Keyblade tip (KH2 bind 0x4003). GUESS (LoK): 110 cm up, 50 cm ahead of the feet
static void cast_tip(const float feet[3], float out[3]) {
    out[0] = feet[0] + sinf(S.face) * 50 * KH_SCALE, out[1] = feet[1] + 110 * KH_SCALE, out[2] = feet[2] + cosf(S.face) * 50 * KH_SCALE;
}

static void mg_pad_filter(void) {   // (combo.h pad_tick, right after the latch: before the swing's press check)
    if (!MG.live) return;
    if (verb_busy(MG.verb)) {   // (Link's own things: the menu rests, Link has the pad; rev2 N2's rule for Y)
        if (M.shortcut) M.shortcut = false;
        MG.block = 0;
        return;
    }
    int cast = menu_tick(&g_pad.pressed, g_pad_ok ? g_pad.held : 0, MG.kh);
    MG.block = menu_block(g_pad_ok ? g_pad.held : 0);
    if (cast >= 0) MG.pending = cast;
}
static uint64_t mg_block_extra(void) { return (g_mg_prev_block ? g_mg_prev_block() : 0) | (MG.live ? MG.block : 0); }

static void magic_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_MAGIC")) && *e) g_mg_on = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_MAGIC_L")) && *e) g_mg_l = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_MAGIC_AIR")) && *e) g_mg_air = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_MAGIC_LOG")) && *e) g_mg_log = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_CUREQ")) && *e) g_cure_q = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_MP_CHARGE")) && *e) g_mp_charge_time = (float)atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_BLIZ_HOME")) && *e) g_bliz_home = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_SPTIER")) && *e) g_sp_force = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_SPTIER2")) && *e) g_sp_lv2 = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_SPTIER3")) && *e) g_sp_lv3 = atoi(e);
    if (g_cure_q < 1) g_cure_q = 1;
    if (!(g_mp_charge_time > 0)) g_mp_charge_time = 3000;
    mg_face_layout(kh2_layout());   // (s320 layout: KH2's Circle / Cross / Triangle / Square = Y / X / A / B)
    if (!g_mg_on) { LOG("magic off (TOTK_SORA_MAGIC=1 = KH2's Magic: Fire / Blizzard / Thunder / Cure)"); return; }
    if (!g_combo_on) { LOG("magic: off (the combo is off)"); g_mg_on = 0; return; }
    g_mg_level = mg_tl_lv, g_mg_mag = mg_tl_mag, g_mg_on_hit = tl_on_hit;
    HMODULE exe = GetModuleHandleA(NULL);
    MGX.page = (void (*)(const SoraHudPage *))(void *)GetProcAddress(exe, "sora_hud_menu_page");
    MGX.alive = (int (*)(int))(void *)GetProcAddress(exe, "sora_fx_alive");
    MGX.move = (void (*)(int, const float *, float))(void *)GetProcAddress(exe, "sora_fx_move");
    MGX.kill = (void (*)(int))(void *)GetProcAddress(exe, "sora_fx_kill");
    MGX.fadeout = (void (*)(int, float))(void *)GetProcAddress(exe, "sora_fx_fadeout");
    g_mg_prev_block = g_combo_block_extra, g_combo_block_extra = mg_block_extra;
    g_pad_filter = mg_pad_filter;
    char out[480];
    int n = 0;
    for (int s = 0; s < NSPELL; s++) {
        const KhSpell *sp = &KH_SPELLS[s];
        const Mot *m = mot_of(sp->motion), *f = sp->finish >= 0 ? mot_of(sp->finish) : NULL, *a = mot_of(sp->air_motion);
        n += snprintf(out + n, sizeof out - (size_t)n, "%s%s cost %d slot %d (cast frame %.0f) fin %d air %d", s ? ", " : "", sp->name,
                      sp->cost, m ? m->slot : -1, m ? cast_frame_of(m->ft, m->nft, sp->motion) : -1, f ? f->slot : -1, a ? a->slot : -1);
    }
    LOG("magic ON: MP %.0f / %.0f, MP Charge %.0f KH frames, Sora Mag %d + Kingdom Key %d, LV %d -> tier %d%s; shortcut page %s, air casts %s; "
        "exe pages %s, fx handles %s; %s", MP.mp, MP.mp_max, g_mp_charge_time, mg_mag(), MG_KEY_MAG, mg_lv(), spell_tier() + 1,
        TL.on ? "" : " (levels off: LV 1)", g_mg_l ? "ON (L held; L is Sora's)" : "off (L stays TotK's)", g_mg_air ? "on" : "off",
        MGX.page ? "yes" : "NO (old exe: top page only)", MGX.move ? "yes" : "NO (old exe: spell effects stay where they start)", out);
}

// (s321 airhold, sora_totk_airhold.h with TOTK_SORA_AIRHOLD=1; NULL = as before) LoK spell_hit's airhold calls: the flinch
// kind before the damage (Thunder's KH2 pop: no TotK knockback), KH2's blow / hop after it (o->pos = LoK's `from`)
static int (*g_ah_spell_pre)(const SoraTotkEnemy *e, int spell, int kind);
static void (*g_ah_spell_post)(const SoraTotkEnemy *e, const float from[3], int spell, int tier, int power);
// a spell's hit on one enemy (sora.c spell_hit: the damage part; Sora's Magic in KH2's formula, through the game's own
// damage path when TOTK_SORA_FLINCH is on). kind 1 = a big reaction (Thunder's launch, Fire's last wave): GUESS mapping
// of LoK's react 4 / 7 onto the flinch helper's intensity.
static void spell_hit(SpellObj *o, SoraTotkEnemy *e, int power, int kind, const float from[3]) {
    static const char *const HIT_FX[] = {"fire_hit", "blizzard_hit", "thunder_hit"};
    if (o->kind >= 0 && o->kind < 3)
        sora_fx_event(power >= 150 && o->kind == SPELL_FIRE ? "fire_hit_last" : HIT_FX[o->kind], e->pos, 0, KH_SCALE);
    if (o->nhit < 16) o->hit_actor[o->nhit++] = e->actor;
    SlCredit *c = sl_credit(e);
    char why[200] = "no max life: 1";
    int dmg = c->max_life < 1 ? 1 : sl_kh_apply(c, mg_mag() + kbt_key_mag(), power, why, (int)sizeof why);   // (s320 menub: the held Keyblade's Mag)
    float hx = e->pos[0] - from[0], hz = e->pos[2] - from[2];
    if (g_spell_dmg_hook && c->max_life >= 1) dmg = g_spell_dmg_hook(o->kind, dmg);   // (s320 menuc: the element Boosts)
    if (g_ah_spell_pre) kind = g_ah_spell_pre(e, o->kind, kind);   // (s321 airhold: LoK ah_thunder_dmg + ah_f54)
    kind = me_spell_kind(o->kind, kind);   // (s322 magicelem: LoK mgelem_hit, Blizzard Ice / Thunder Electric; key off = kind)
    int before = e->life, after = totk_flinch_damage(e, dmg, hx, hz, kind);
    if (after < 0) {
        g_hits_refused++;
        LOG("magic: HIT %s id %u by %s refused by the world API (gone this update)", e->name, e->id, SP_TIER_NAME[o->kind][o->tier]);
        return;
    }
    e->life = after;
    g_spell_hits++;
    if (g_ah_spell_post) g_ah_spell_post(e, o->pos, o->kind, o->tier, power);   // (s321 airhold: LoK spell_hit's ah_hit)
    LOG("magic: HIT %s id %u: life %d -> %d (damage %d) by %s (power %d, kind %d), %.2f m; Mag: %s", e->name, e->id, before, after, dmg,
        SP_TIER_NAME[o->kind][o->tier], power, kind, sqrtf(hx * hx + hz * hz), why);
    if (after == 0) {
        g_kills_n++, g_spell_kills++;
        LOG("KILL %s id %u by %s (kills %u)", e->name, e->id, SP_TIER_NAME[o->kind][o->tier], g_kills_n);
        kill_watch(e);
    }
    // (s320 drive, LoK sora.c spell_hit: the spells' atkp rows for the Drive gauge; Fira / Firaga = Fire's tier rows)
    if (g_mg_on_dg && o->kind != SPELL_CURE) {
        int dkey = o->kind == SPELL_FIRE ? 502 : o->kind == SPELL_BLIZZARD ? 248 : 250;
        if (o->kind == SPELL_FIRE && o->tier > 0) dkey = 50200 + (o->tier - 1) * 10 + (power >= 150 ? 2 : o->ticks > 0 ? 1 : 0);
        g_mg_on_dg(dkey);
    }
    if (g_mg_on_hit) g_mg_on_hit(e, after);
    if (after == 0) on_kill_hit(e);   // (s320 drive: Drive orbs / Wisdom EXP with levels off)
}
static bool spell_hit_before(const SpellObj *o, uint64_t a) {
    for (int k = 0; k < o->nhit; k++) if (o->hit_actor[k] == a) return true;
    return false;
}

static void spell_spawn(int kind, const float feet[3], float face, uint64_t target, uint32_t target_id) {
    if (kind >= SPELL_MAGNET) {   // (s322 magic2, LoK spell_spawn: their own state, sora_totk_magic2.h)
        if (g_mg2_spawn) g_mg2_spawn(kind, feet, face, target, target_id);
        return;
    }
    SpellObj *o = NULL;
    for (int i = 0; i < 4 && !o; i++) if (!g_spells[i].on) o = &g_spells[i];
    if (!o) o = &g_spells[0], fx_kill(o->fx);
    memset(o, 0, sizeof *o);
    o->on = true, o->kind = kind, o->target = target, o->target_id = target_id, o->tier = C.tier;
    memcpy(o->pos, feet, sizeof o->pos);
    o->dir[0] = sinf(face), o->dir[1] = cosf(face);
    float up[3] = {feet[0], feet[1] + 100 * KH_SCALE, feet[2]}, ctr[3] = {feet[0], feet[1] + 90 * KH_SCALE, feet[2]};
    o->fx = -1;
    if (kind == SPELL_FIRE) o->fx = sora_fx_event("fire_ring", feet, face, KH_SCALE);
    else if (kind == SPELL_BLIZZARD) o->fx = sora_fx_event("blizzard_shard", up, face, KH_SCALE);
    else if (kind == SPELL_CURE) {   // (bind 0x4009 = his body centre, GUESS 90 cm)
        sora_fx_event("cure_ring", feet, face, KH_SCALE);
        g_cure_fx[0] = sora_fx_event("cure_flower", ctr, face, KH_SCALE);
        g_cure_fx[1] = sora_fx_event("cure_sparkle", ctr, face, KH_SCALE);
    }
    LOG("magic: spell %s (%s, tier %d) at %.2f %.2f %.2f facing %.2f, target %s %llx", KH_SPELLS[kind].name, SP_TIER_NAME[kind][o->tier],
        o->tier + 1, feet[0], feet[1], feet[2], face, target ? tgt_name(target) : "none", (unsigned long long)target);
}

// every update in free play (sora.c spell_tick)
static void spell_tick(float kh, const float feet[3]) {
    for (int k = 0; k < 2; k++) {
        float ctr[3] = {feet[0], feet[1] + 90 * KH_SCALE, feet[2]};
        if (g_cure_fx[k] >= 0 && fx_alive(g_cure_fx[k])) fx_move(g_cure_fx[k], ctr, S.face);
        else g_cure_fx[k] = -1;
    }
    SoraTotkEnemy es[32];
    int n = -1;
    for (int si = 0; si < 4; si++) {
        SpellObj *o = &g_spells[si];
        if (!o->on) continue;
        if (n < 0) n = sora_totk_enemies(es, 32, 20.0f);
        float t0 = o->t;
        o->t += kh;
        if (o->kind == SPELL_FIRE) {   // the ring on Sora, 44 frames, waves at 0 / 18 / 36 (the last Power 150)
            memcpy(o->pos, feet, sizeof o->pos);
            fx_move(o->fx, feet, S.face);
            int w = fire_wave(o->ticks, t0);
            if (w >= 0) {
                bool last = w == 2;
                o->ticks = w + 1, o->nhit = 0;   // (each wave hits again)
                int hit = 0;
                for (int i = 0; i < n; i++) {
                    SoraTotkEnemy *e = &es[i];
                    if (e->life == 0) continue;
                    float dx = (e->pos[0] - o->pos[0]) * 100, dy = (e->pos[1] - o->pos[1]) * 100, dz = (e->pos[2] - o->pos[2]) * 100;
                    if (fire_in(dx, dy, dz, o->tier)) spell_hit(o, e, last ? SP_FIRE_LAST[o->tier] : 50, last ? 1 : 0, o->pos), hit++;
                }
                if (g_mg_world)   // (s323 worldobj: LoK brk_spell(BRKHIT_FIRE, pos, r, h, 2 h) + bb_spell, each wave)
                    g_mg_world(0, o->pos, SP_FIRE_R[o->tier] * KH_SCALE, SP_FIRE_H[o->tier] * KH_SCALE, 2 * SP_FIRE_H[o->tier] * KH_SCALE);
                if (g_mg_extra)   // (s324 hltears: LoK hl_spell(kind, power, pos, r, -h, 2 h))
                    g_mg_extra(0, last ? SP_FIRE_LAST[o->tier] : 50, o->pos, SP_FIRE_R[o->tier] * KH_SCALE, -SP_FIRE_H[o->tier] * KH_SCALE, 2 * SP_FIRE_H[o->tier] * KH_SCALE);
                if (g_mg_fire_ign)   // (s337 tfire: LoK fire_world_body's fire objects, each wave)
                    g_mg_fire_ign(o->pos, last);
                if (g_mg_fire_net)   // (s332 tfirefar: LoK fire_world's net_fire_note, after brk_spell / bb_spell)
                    g_mg_fire_net(o->pos, last, SP_FIRE_R[o->tier] * KH_SCALE, SP_FIRE_H[o->tier] * KH_SCALE);
                if (g_mg_log) LOG("magic: fire wave %d at t %.0f: %d enemies near, %d hit (r %d cm)", w, t0, n, hit, SP_FIRE_R[o->tier]);
            }
            if (o->t >= 44) o->on = false, fx_kill(o->fx);   // (KH2 magi FireTime 44 kills the kept ring)
        } else if (o->kind == SPELL_BLIZZARD) {   // one shard along the facing, first hit ends it
            float step = SP_BLIZ_SPD[o->tier] * kh * KH_SCALE;
            int life_f = SP_BLIZ_LIFE[o->tier];
            if (g_bliz_home && o->t - kh < life_f) {   // (LoK s59 assist, not while fading)
                float R = g_bliz_r * KH_SCALE, best = 1e30f;
                int pick = -1;
                for (int i = 0; i < n; i++) {
                    if (es[i].life == 0) continue;
                    float dx = es[i].pos[0] - o->pos[0], dz = es[i].pos[2] - o->pos[2], d2 = dx * dx + dz * dz;
                    if (es[i].actor == o->home && d2 <= 2.25f * R * R) { pick = i; break; }   // (sticky: 1.5 x R)
                }
                if (pick < 0) {
                    o->home = 0;
                    for (int i = 0; i < n; i++) {
                        if (es[i].life == 0) continue;
                        float dx = es[i].pos[0] - o->pos[0], dz = es[i].pos[2] - o->pos[2], d2 = dx * dx + dz * dz;
                        if (d2 > R * R || dx * o->dir[0] + dz * o->dir[1] < 0) continue;   // (ahead only)
                        float k = es[i].actor == o->target ? 0 : d2;   // (the cast's target first)
                        if (k < best) best = k, pick = i;
                    }
                    if (pick >= 0) {
                        o->home = es[pick].actor;
                        if (g_mg_log) LOG("magic: blizzard homes on %s %llx%s", es[pick].name, (unsigned long long)o->home, o->home == o->target ? " (target)" : "");
                    }
                }
                if (pick >= 0) {
                    float yaw = atan2f(o->dir[0], o->dir[1]), want = atan2f(es[pick].pos[0] - o->pos[0], es[pick].pos[2] - o->pos[2]);
                    float d = remainderf(want - yaw, 6.2831853f), lim = g_bliz_turn * kh;
                    yaw += d > lim ? lim : d < -lim ? -lim : d;
                    o->dir[0] = sinf(yaw), o->dir[1] = cosf(yaw);
                }
            }
            int nsub = (int)ceilf(step / (60 * KH_SCALE));   // (s87c review: sub-steps of <= 60 cm)
            if (nsub < 1) nsub = 1;
            for (int ss = 0; ss < nsub && o->on; ss++) {
                o->pos[0] += o->dir[0] * step / nsub, o->pos[2] += o->dir[1] * step / nsub;
                for (int i = 0; i < n && o->on; i++) {
                    SoraTotkEnemy *e = &es[i];
                    if (e->life == 0) continue;
                    float dx = (e->pos[0] - o->pos[0]) * 100, dy = (e->pos[1] - o->pos[1]) * 100, dz = (e->pos[2] - o->pos[2]) * 100;
                    if (bliz_in(dx, dy, dz, o->tier)) spell_hit(o, e, SP_POW[o->tier], 0, feet), o->on = false;
                }
                float wr = SP_BLIZ_RAD[o->tier] * KH_SCALE;   // (s323 worldobj: LoK brk_spell(BRKHIT_ICE, pos, r, 2 r, 2 r): first hit ends it)
                if (o->on && g_mg_world && g_mg_world(1, o->pos, wr, 2 * wr, 2 * wr)) o->on = false;
                if (o->on && g_mg_extra && g_mg_extra(1, SP_POW[o->tier], o->pos, wr, -2 * wr, 2 * wr)) o->on = false;   // (s324 hltears)
            }
            float sp[3] = {o->pos[0], o->pos[1] + 100 * KH_SCALE, o->pos[2]};
            fx_move(o->fx, sp, atan2f(o->dir[0], o->dir[1]));
            if (!o->on) fx_kill(o->fx);
            else if (o->t >= life_f) {
                o->on = false, fx_fadeout(o->fx, 12);   // (KH2 BLIZZARD_FADE 12)
                if (g_mg_log) LOG("magic: blizzard shard faded at %.2f %.2f %.2f (no hit)", o->pos[0], o->pos[1], o->pos[2]);
            }
        } else if (o->kind == SPELL_THUNDER) {   // a bolt at the target (none: 300 cm ahead) after 6 frames
            if (o->t < 6) continue;
            float at[3] = {o->pos[0] + o->dir[0] * 300 * KH_SCALE, o->pos[1], o->pos[2] + o->dir[1] * 300 * KH_SCALE};
            bool on_target = false;
            for (int i = 0; i < n; i++)
                if (es[i].actor == o->target && es[i].id == o->target_id) memcpy(at, es[i].pos, sizeof at), on_target = true;
            if (!on_target && g_mg_aim && g_mg_aim(o->target, at)) on_target = true;   // (s324 hltears: LoK hl_thunder_aim)
            for (int i = 0; i < n; i++) {
                SoraTotkEnemy *e = &es[i];
                if (e->life == 0 || spell_hit_before(o, e->actor)) continue;
                float dx = (e->pos[0] - at[0]) * 100, dy = (e->pos[1] - at[1]) * 100, dz = (e->pos[2] - at[2]) * 100;
                if (thunder_in(dx, dy, dz, o->tier)) spell_hit(o, e, SP_POW[o->tier], 1, feet);
            }
            float wr = SP_THU_R[o->tier] * KH_SCALE;   // (s323 worldobj: LoK brk_spell(BRKHIT_THUNDER, at, r, 2 r, 2 r) + bb_spell)
            if (g_mg_world) g_mg_world(2, at, wr, 2 * wr, 2 * wr);
            if (g_mg_extra) g_mg_extra(2, SP_POW[o->tier], at, wr, -2 * wr, 2 * wr);   // (s324 hltears: LoK hl_spell)
            sora_fx_event("thunder_bolt", at, S.face, KH_SCALE);
            LOG("magic: thunder at %.2f %.2f %.2f (%s): %d hit", at[0], at[1], at[2], on_target ? "the target" : "300 cm ahead", o->nhit);
            o->on = false;
        } else {   // CURE: heal at once (LoK: g_cure_q quarter hearts x the tier)
            int32_t life = 0, mx = 0;
            int q = cure_quarters(g_cure_q, o->tier);
            if (sora_totk_link_life(&life, &mx) == 1) {
                int v = sora_totk_link_set_life(life + q > mx ? mx : life + q);
                g_cure_n++;
                LOG("magic: %s +%d quarter hearts: life %d -> %d (max %d)", SP_TIER_NAME[SPELL_CURE][o->tier], q, life, v, mx);
            } else
                LOG("magic: %s: Link's life not read (no heal)", SP_TIER_NAME[SPELL_CURE][o->tier]);
            o->on = false;
        }
    }
    if (g_mg2_tick) g_mg2_tick(kh, feet);   // (s322 magic2: Magnet's sphere + pull, Reflect's barrier + burst, LoK mg_tick)
}

// cancel every spell + the cast (a rest: event, load, Sora not drawn)
static void mg_cancel(void) {
    for (int i = 0; i < 4; i++)
        if (g_spells[i].on) g_spells[i].on = false, fx_kill(g_spells[i].fx);
    for (int k = 0; k < 2; k++) g_cure_fx[k] = -1;
    if (C.fx_cast >= 0 && !C.fired) fx_kill(C.fx_cast);
    C.fx_cast = -1, C.spell = -1, MG.pending = -1;
    if (g_mg2_cancel) g_mg2_cancel("rest (event / load / not drawn)");   // (s322 magic2: LoK mg_cancel, the pulled enemies let go)
}

// a cast from the menu (sora.c step 3: the cast inside the combo, combo_gate decides; the finisher's FinishMotion at the
// combo's finisher step; the magc AirMotion in the air, no finisher there)
static void cast_start(int cast, int verb, const float feet[3]) {
    const KhSpell *sp = &KH_SPELLS[cast];
    int ph = verb_phase(verb);
    bool air = ph == PH_JUMP || ph == PH_FALL, air_cast = g_mg_air && air;
    if (!swing_ok(verb) || S.hold || hurt_owns() || (air && !air_cast)) {
        g_casts_drop++;
        LOG("magic: cast %s refused (%s), world %.2f s", sp->name, air ? "air casts off" : hurt_owns() ? "hurt" : "Link busy / climbing / gliding",
            sora_totk_world_s());
        return;
    }
    uint32_t bits = A.special ? mot_bits(S.mot, S.clock) : RB_FREE;
    bool is_free = !A.special || (bits & RB_FREE);
    int d74 = A.d74, d75 = A.d75;
    bool in_combo = A.special == SP_ATTACK || A.special == SP_MAGIC;
    if ((A.special && !in_combo) || !combo_gate(bits, is_free)) {
        A.d74 = d74, A.d75 = d75, g_casts_drop++;
        LOG("magic: cast %s dropped (gate, motion %d clock %.1f bits %#x), world %.2f s", sp->name, S.motion, S.clock, bits, sora_totk_world_s());
        return;
    }
    bool fin = !air_cast && in_combo && sp->finish >= 0 && finisher_ok(bits, 0, false) && mot_of(sp->finish) && !cbc_no_finisher();   // (s322 cust, LoK: Berserk = no finishers)
    int motion = air_cast ? sp->air_motion : fin ? sp->finish : sp->motion;
    const Mot *m = mot_of(motion);
    if (!m) {
        A.d74 = d74, A.d75 = d75, g_casts_drop++;
        LOG("magic: cast %s: motion %d not in the bakes", sp->name, motion);
        return;
    }
    int from = S.motion;
    S.motion = motion, S.clock = 0, S.mot = m, S.hold = false, g_gblend = -1;   // (sora.c play(): a cut)
    A.special = SP_MAGIC, A.air = air, A.after = false, A.swing++, A.win_said = 0;
    if (C.fx_cast >= 0 && !C.fired) fx_kill(C.fx_cast);   // (the previous cast cut short)
    // (s322 magic2, LoK s133: Magnet's glow = magnet_cast; Reflect's script starts none)
    static const char *const CAST_FX[NSPELL] = {"fire_cast", "blizzard_cast", "thunder_cast", "cure_cast", "magnet_cast", NULL};
    float tp[3];
    cast_tip(feet, tp);
    C.fx_cast = CAST_FX[cast] ? sora_fx_event(CAST_FX[cast], tp, S.face, KH_SCALE) : -1;
    C.spell = cast, C.fired = false, C.tier = spell_tier();
    C.cast_at = cast_frame_of(m->ft, m->nft, fin ? sp->finish : sp->motion);
    if (fin && C.cast_at <= 0) C.cast_at = cast_frame_of(m->ft, m->nft, sp->motion);
    if (g_mg_cast_hook) g_mg_cast_hook(cast);   // (s322 magic2: Magic Lock-On, LoK pab_cast_lock before turn_to_lock_once = tgt_post)
    menu_executed();
    g_casts_n++;
    sfx_motion(-1, 0);   // (frame-0 triggers of the cast motion, as a swing's)
    LOG("magic: cast %s%s (cmd %d, motion %d slot %d, %d frames, cast frame %.0f, combo step %d, from motion %d) MP %.0f, world %.2f s",
        SP_TIER_NAME[cast][C.tier], fin ? " finisher" : air_cast ? " in the air" : "", sp->cmd, motion, m->slot, m->frames, C.cast_at, A.d74,
        from, MP.mp, sora_totk_world_s());
}

// before combo_tick (free play, Sora drawn): the menu reads this update's pad inside combo_tick's pad_tick
static void magic_pre(int verb, float kh) {
    if (!g_mg_on) return;
    MG.live = true, MG.verb = verb, MG.kh = kh, MG.pending = -1;
}
// after combo_tick, before tgt_post (so a new cast turns to the target like a swing): the cast, its frame, the spells
static void magic_post(int verb, const float feet[3], float kh) {
    if (!g_mg_on || !MG.live) return;
    MG.live = false;
    if (mp_tick(kh)) LOG("magic: MP Charge done: MP %.0f", MP.mp);
    int tier = spell_tier();
    if (tier != MG.tier_said) {
        LOG("magic: spells now tier %d: %s / %s / %s / %s (LV %d; -ra at LV %d, -ga at LV %d)", tier + 1, SP_TIER_NAME[0][tier],
            SP_TIER_NAME[1][tier], SP_TIER_NAME[2][tier], SP_TIER_NAME[3][tier], mg_lv(), g_sp_lv2, g_sp_lv3);
        MG.tier_said = tier;
    }
    if (g_mg2_test && MG.pending < 0) MG.pending = g_mg2_test(verb);   // (s322 magic2: TEST AID only; NULL = as before)
    if (MG.pending >= 0) cast_start(MG.pending, verb, feet), MG.pending = -1;
    if (A.special != SP_MAGIC) C.spell = -1;   // (a hit reaction / the end before the cast frame: no spend, no spell)
    if (C.fx_cast >= 0) {   // the glow follows the tip through the cast; cut short before the shot: gone
        if (A.special != SP_MAGIC) { if (!C.fired) fx_kill(C.fx_cast); C.fx_cast = -1; }
        else { float tp[3]; cast_tip(feet, tp); fx_move(C.fx_cast, tp, S.face); }
    }
    if (A.special == SP_MAGIC && C.spell >= 0 && !C.fired && S.clock >= C.cast_at) {
        C.fired = true;
        const KhSpell *sp = &KH_SPELLS[C.spell];
        float before = MP.mp;
        int charge = mp_change(mp_cost_delta(C.spell));
        LOG("magic: cast %s fires at clock %.1f: MP %.0f -> %.0f%s", SP_TIER_NAME[C.spell][C.tier], S.clock, before, MP.mp,
            charge ? " (MP Charge starts)" : "");
        // (s322 magic2, LoK s133: both cast SEs in sfx.bin; Reflect has no shot element: its barrier starts in its spawn)
        static const char *const CAST_SE[NSPELL] = {"fire_cast", "blizzard_cast", "thunder_cast", "cure_cast", "magnet_cast", "reflect_cast"};
        static const char *const SHOT_FX[NSPELL] = {"fire_shot", "blizzard_shot", "thunder_shot", "cure_shot", "magnet_shot", NULL};
        mg_sfx(CAST_SE[C.spell]);
        float tp[3];
        cast_tip(feet, tp);
        if (SHOT_FX[C.spell]) sora_fx_event(SHOT_FX[C.spell], tp, S.face, KH_SCALE);
        spell_spawn(C.spell, feet, S.face, g_tl.actor, g_tl.id);
        (void)sp;
    }
    spell_tick(kh, feet);
}
// a rest (sora_totk.c: event, load, not drawn, no world): no menu input, the spells end
static void magic_rest(void) {
    if (!g_mg_on) return;
    MG.live = false, MG.block = 0;
    if (M.shortcut) M.shortcut = false;
    mg_cancel();
}

// hud_tick's hook (sora_totk_hud.h): MP (charging = KH2's pink look, -mp = the charge's progress), the cursor, the pages
static bool magic_hud(float *mp, float *mp_max, int *cursor) {
    if (!g_mg_on) return false;
    *mp = mp_charging() ? -(MP.charge_total - MP.charge) / MP.charge_total * MP.mp_max : MP.mp;
    *mp_max = MP.mp_max;
    *cursor = M.cursor;
    if (MGX.page) {
        SoraHudPage pg;
        memset(&pg, 0, sizeof pg);
        pg.size = sizeof pg, pg.sub = M.sub, pg.sub_cursor = M.sub_cursor, pg.shortcut = M.shortcut;
        pg.top_state[0] = 0, pg.top_state[1] = magic_ok() ? 0 : 5, pg.top_state[2] = 5, pg.top_state[3] = 5;   // (Items / Drive: none in TotK yet)
        int list[NSPELL], tier = spell_tier();   // (s322 magic2: LoK's owned rows, Magnet / Reflect labels by tier)
        pg.n_sub = spell_list(list);
        for (int i = 0; i < pg.n_sub; i++) pg.sub_label[i] = (uint8_t)spell_label_t(list[i], tier), pg.sub_state[i] = (uint8_t)spell_state(list[i]);
        for (int i = 0; i < 4; i++) {
            int sp = g_mg_sc[i];
            pg.sc_label[i] = (int8_t)(sp >= 0 ? spell_label_t(sp, tier) : -1), pg.sc_state[i] = (uint8_t)(sp >= 0 ? spell_state(sp) : 5);
        }
        if (g_mg_page_hook) g_mg_page_hook(&pg);
        MGX.page(&pg);
    }
    return true;
}
#endif
