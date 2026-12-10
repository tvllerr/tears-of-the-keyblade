// Sora in TotK (Tears of the Keyblade), s320 items: the command menu's Items page = Link's cooked dishes as KH2 items
// (user s320: "i dont want the weapons, shields, materials, and whistle in the items menu of the command menu ... i want
// to do what we did in legend of kairi for items where cooked food becomes potions and the potions show in the item of
// the command menu"). Included once by sora_totk.c after sora_totk_abilcmd.h (it uses magic's command menu M + its hooks,
// MP + mp_change, the combo's motion state S / A, camp's KH2 font). Game thread only.
//
// Ported from Sora in BotW (Legend of Kairi), D:/SoraBotW/src/sw-a41 runtime/sora_meals.h (the Items page: one row per
// dish name with its count, "x%d", 6 rows + scroll, Up / Down, A uses, B / Left back to the Items row, the eaten-here
// tally EAT that outlives a row, meal_use / meal_item_tick: KH2's ITEM motion 9 (A110) on the ground, its use_item frame
// trigger 6 (default 18) takes the dish, the ItemTask timer of 30 KH frames, SEs "item_user" / "item_potion" and the
// same-named fx, the heal at the timer's end, no use at 0 life, M.dead 8 after a use) and runtime/sora_items.h (the dish
// -> KH2 item rule ki_pick and the extras ki_apply). LoK's shipped defaults: meals 1, mealhp 1 (the dish's own heal),
// mealdel 1 (the dish leaves the real pouch), kh2item 1, kh2itemhp 0, mealanim 1, mealfx 1, mealq 8.
// Not ported: mealcure (BotW ActorInfo heal of roasted food: TotK's pouch has a LifeRecover per entry; an entry with no
// heal and no effect falls back to mealq, GUESS), duels, mealfind.
// (s320 fixrev, review #11) Item Boost (LoK sora_abil_use2.h pab_item, g_itemboost 1 = LoK's default since s296): with the
// ability equipped (TOTK_SORA_ABIL=1) an item's HP heal and MP gain x (100 + KH2 sstm ItemUp) %, rounded up; ItemUp read
// from the bake's params/sstm.json (sora_totk_params.h pj_sstm; LoK's compiled 50 only when that is missing, logged).
// TOTK_SORA_ITEMBOOST=0 = no boost (LoK "set itemboost 0").
//
// TotK 1.4.3 (VERIFIED live s320 items, recon/s320/S320_HELPER_ITEMS.md): the Food pouch is GameData struct array
// Pouch.Food.Content (120 entries), members Name (String64Array), StockNum, LifeRecover (quarter hearts), Price,
// Effect.Level, Effect.Time (IntArray), Effect.Type (EnumArray, murmur3 of the effect's name, None = 0xb6eede09) and
// MaterialName (String64Array, 5 per entry). GameDataMgr = [[main+0x395dff0]] (sora_totk_gdm); each type has two
// 0x60-byte tables, the SECOND holds the arrays: Bool +0x68, Int +0x128, Enum +0x2a8, String64 +0x668 (table: count +8,
// entries +0x10, hash map +0x18 (u32 hash, u32 index pairs, linear probe from hash % n), n +0x24). An array entry
// (Int / Bool 0x40 bytes, Enum 0x50, String64 0x90) holds two copies of the values (count + pointer at +0x20 / +0x28 and
// +0x30 / +0x38; String64 at +0x70 .. +0x88), equal after a load; a String64 element is 0x50 bytes {char *p = elem+0xc;
// u32 cap 0x40; char text[64]}. Every guest access goes through the exe's checked sora_totk_mem_read / _write
// (runtime/sora_pouch.h: mem_guest_readable; no write inside main's image).
// Removal (TOTK_SORA_ITEMS_DEL, default 1 as LoK's mealdel): StockNum - 1 in both copies; the last one empties the entry
// and the entries after it move up one (every member, both copies; the freed last entry gets the empty values), so the
// pouch stays packed as TotK keeps it. GUESS: that TotK's own pouch screens read GameData (checked live: report).
//
// KH2 item names: NOT compiled in (Tears ships no KH2 data). TOTK_SORA_ITEMS_FILE = the installer's bake
// sora-data/items/kh2_items.json (tools/sora/kh2bake/items_bake.py, from the player's 03system.bin + sys.bar); without it
// the rows read "Dish A-01" (LoK's kh2item 0 rows). The thresholds / percents below are Legend of Kairi's GUESS rules.
// MP (Ether / Elixir) = magic's MP (mp_change). (s320 fixrev, review #2) Drive Recovery / High Drive Recovery (a dish
// with an effect and a heal) add 1 bar / fill the gauge (LoK ki_apply's dg_add) with TOTK_SORA_DRIVE=1 (sora_totk_form.h
// sets the hook); with the Drive off: their dish's own heal only (logged).
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_ITEMS=1 (default 1 = ON; 0 = OFF: Items greyed as before,
// no reads), TOTK_SORA_ITEMS_FILE=<path> (dev default D:/SoraBotW/data/items/kh2_items.json), TOTK_SORA_ITEMS_DEL=0 (the
// tally only, the pouch not changed), TOTK_SORA_ITEMS_ANIM=0 (instant use, no motion), TOTK_SORA_ITEMS_FX=0,
// TOTK_SORA_ITEMS_KH2=0 (Dish rows, the dish's heal only), TOTK_SORA_ITEMS_HP=1 (the KH2 item's percent of max life),
// TOTK_SORA_ITEMS_Q=<quarter hearts> (8: a dish with no heal read), TOTK_SORA_ITEMS_LOG=1 (every scan),
// TOTK_SORA_ITEMS_RECON=1 (one dump of the pouch's GameData arrays, test aid).
// Needs magic (its command menu), the exe's sora_totk_gdm / sora_totk_mem_read / _write and sora_hud_menu_text.
//
// Host test: tools/sora/hosttest/sora_items_test.c (SORA_IT_HOST: the pure part, an in-memory pouch).
#pragma once
// (s325 tcoop05c) the co-op duel's "Duel" text over page 2's slot 2 while a one-row text page leaves it in view (LoK s289 duelmenu,
// sora_meals.h sub_text_rows -> dum_top_text; sora_totk_netfx.h -> sora_totk_netduelmenu.h). Single player: nothing added
#ifndef DUM_TOP_TEXT
#define DUM_TOP_TEXT(q, n, cap, ns) (n)
#endif
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifdef SORA_IT_HOST
#ifndef IT_LOG
#define IT_LOG(...) ((void)0)
#endif
#else
#define IT_LOG(...) LOG(__VA_ARGS__)
#endif
#ifndef DU_NO_ITEMS
#define DU_NO_ITEMS() false   // (s325 tcoop05b: no items in a co-op duel, LoK du_no_items, sora_totk_netfx.h; single player: never)
#endif

// ---- the KH2 items: LoK's own rules (s321 share5: sw-a41 runtime/sora_items_core.h through -I $SORA_BOTW_SRC/runtime, as
// build_driver.sh): KI (keys + percents; drive 100 = +1 bar, -1 = the gauge full: the Drive's hook g_it_drive_add), kic_pick,
// the item's HP / MP amounts, a row's unit, the eaten-here tally KicEat, the row text, the cursor, the ITEM task step.
// Tears keeps here: the names (from the bake file), the pouch I/O, the dup rule, the own / q rule, the logs, the env name.
#include "sora_items_core.h"
static char g_ki_name[KI_N][40];   // the bake file's names ("" = none read: the rows keep "Dish A-01")
// (s320 fixrev, review #11) LoK's Item Boost (sora_abil_use2.h pab_item_amt): a heal (quarter hearts) or MP gain x pct %,
// rounded up as KH2's FUN_1403c4b80; pct = 100 + sstm ItemUp (LoK's compiled PAB_ITEM_PCT 150 as the fallback)
#define IT_ITEM_BOOST 411         // (KH2 item id of Item Boost, LoK PAB_ITEM_BOOST: a key, as the drive's AB_COMBO_PLUS)
#define IT_ITEM_PCT_LOK 150
static int it_boost_amt(bool gate, bool eq, int pct, int v) { return gate && eq && v > 0 ? (v * pct + 99) / 100 : v; }
static int g_it_boost = 1, g_it_boost_pct = IT_ITEM_PCT_LOK;
static int g_it_on = 1, g_kh2item = 1, g_kh2item_hp = 0, g_it_del = 1, g_it_anim = 1, g_it_fx = 1, g_it_q = 8, g_it_log = 0;
#define IT_NONE_TYPE 0xb6eede09u   // Effect.Type "None" (murmur3, VERIFIED live: an empty entry's value)

// LoK ki_pick: q = quarter hearts (-1 unknown), eff = the dish has an effect, lvl = its level (TotK's Effect.Level)
static int ki_pick(int q, bool eff, int lvl) { return kic_pick(q, eff, lvl >= 2); }

// ---- the pouch, behind an access table (the glue: guest memory; the host test: arrays)
enum { IM_NAME, IM_STOCK, IM_LIFE, IM_PRICE, IM_ETYPE, IM_ELEVEL, IM_ETIME, IM_MAT, IM_N };
#define IT_POUCH 120   // Pouch.Food.Content entries
#define IT_MATS 5      // MaterialName per entry
typedef struct {
    bool (*geti)(int m, int i, int32_t *v);       // int / enum member m of entry i
    bool (*seti)(int m, int i, int32_t v);
    bool (*gets)(int m, int i, char out[64]);     // IM_NAME (entry i) / IM_MAT (element i = entry * 5 + k)
    bool (*sets)(int m, int i, const char *s);
    bool full;                                    // every member bound (else no entry can be emptied)
} ItIO;
typedef struct { char name[64]; int32_t stock, life, level; uint32_t type; } ItSlot;

// the pouch's used entries (TotK keeps them packed: the first empty name ends it)
static int it_read(const ItIO *io, ItSlot *s, int max) {
    int n = 0;
    for (int i = 0; i < IT_POUCH && n < max; i++) {
        ItSlot *e = &s[n];
        int32_t ty = 0;
        if (!io->gets(IM_NAME, i, e->name) || !e->name[0]) break;
        if (!io->geti(IM_STOCK, i, &e->stock)) e->stock = 1;
        if (!io->geti(IM_LIFE, i, &e->life)) e->life = -1;
        if (!io->geti(IM_ELEVEL, i, &e->level)) e->level = -1;
        e->type = io->geti(IM_ETYPE, i, &ty) ? (uint32_t)ty : IT_NONE_TYPE;
        if (e->stock < 1 || e->stock > 999) e->stock = 1;
        n++;
    }
    return n;
}

// one dish leaves the pouch (entry i of n used): 1 = StockNum - 1, 2 = the entry emptied and the later ones moved up,
// 0 = nothing changed (a read / write refused, or the pouch not fully bound for an emptying)
static int it_take(const ItIO *io, int i, int n) {
    int32_t st = 0;
    if (i < 0 || i >= n || n > IT_POUCH || !io->geti(IM_STOCK, i, &st)) return 0;
    if (st > 1) return io->seti(IM_STOCK, i, st - 1) ? 1 : 0;
    if (!io->full) return 0;
    char b[64];
    int32_t v;
    for (int j = i; j + 1 < n; j++) {   // move the later entries up
        if (!io->gets(IM_NAME, j + 1, b) || !io->sets(IM_NAME, j, b)) return 0;
        for (int m = IM_STOCK; m <= IM_ETIME; m++)
            if (!io->geti(m, j + 1, &v) || !io->seti(m, j, v)) return 0;
        for (int k = 0; k < IT_MATS; k++)
            if (!io->gets(IM_MAT, (j + 1) * IT_MATS + k, b) || !io->sets(IM_MAT, j * IT_MATS + k, b)) return 0;
    }
    int l = n - 1;   // the freed last entry: the empty values (the struct's defaults: "", -1, None)
    bool ok = io->sets(IM_NAME, l, "");
    for (int m = IM_STOCK; m <= IM_ETIME; m++) ok = io->seti(m, l, m == IM_ETYPE ? (int32_t)IT_NONE_TYPE : -1) && ok;
    for (int k = 0; k < IT_MATS; k++) ok = io->sets(IM_MAT, l * IT_MATS + k, "") && ok;
    return ok ? 2 : 0;
}

// ---- the page (LoK MEAL / EAT)
#define IT_MAX KIC_MAX
#define IT_ROWS KIC_ROWS
#define IT_SUB KIC_SUB   // M.sub of the page (LoK MEAL_SUB; magic's Magic 1, abilcmd 2); drawn with sub 2's look
#define IT_HP KIC_HP
static struct {
    int n;
    struct { char name[40]; int count, seen, used, nh; short hp[IT_HP]; uint8_t ki[IT_HP], at[IT_HP]; } e[IT_MAX];   // at = pouch entry
    int cursor, scroll, tick, ncnt, pending;   // pending = a row used this update (-1 none): the glue starts the use
} IT = {.pending = -1};
static KicEat EAT;   // (s321 share5: LoK's tally)
static int (*g_it_life)(void);   // Link's life (quarter hearts), < 0 unknown
static void it_eat_save(void);
static void it_eat_load(void);
static int it_eat_find(const char *nm, bool add) { return kic_eat_find(&EAT, nm, add); }

// LoK meal_scan's list from the pouch entries (names in pouch order, a name's units in order with their heal / item)
static void it_build(const ItSlot *s, int ns) {
    static struct { char name[40]; int count, nh; short hp[IT_HP]; uint8_t ki[IT_HP], at[IT_HP]; } t[IT_MAX];
    int nt = 0;
    for (int i = 0; i < ns; i++) {
        const ItSlot *e = &s[i];
        if (strlen(e->name) >= 40) continue;
        int j = 0;
        while (j < nt && strcmp(t[j].name, e->name)) j++;
        if (j == nt) { if (nt >= IT_MAX) continue; strcpy(t[nt].name, e->name), t[nt].count = 0, t[nt].nh = 0, nt++; }
        t[j].count += e->stock;
        bool eff = e->type != IT_NONE_TYPE && e->type != 0;
        for (int u = 0; u < e->stock && t[j].nh < IT_HP; u++) {
            t[j].hp[t[j].nh] = (short)e->life, t[j].at[t[j].nh] = (uint8_t)i;
            t[j].ki[t[j].nh] = (uint8_t)ki_pick(e->life, eff, e->level);
            if (g_it_log && u == 0)
                IT_LOG("items: %s pouch[%d] x%d: %d quarter hearts, effect %#x level %d -> %s", e->name, i, e->stock, e->life, e->type, e->level,
                       KI[t[j].ki[t[j].nh]].key);
            t[j].nh++;
        }
    }
    // the eaten-here tally per name (LoK s98 fix): a drop in the pouch's count takes the same off the tally
    it_eat_load();
    IT.n = 0;
    for (int j = 0; j < nt; j++) {
        int seen = t[j].count, used = kic_tally(&EAT, t[j].name, t[j].count);
        if (t[j].count - used <= 0) continue;
        strcpy(IT.e[IT.n].name, t[j].name);
        IT.e[IT.n].count = t[j].count - used, IT.e[IT.n].seen = seen, IT.e[IT.n].used = used, IT.e[IT.n].nh = t[j].nh;
        memcpy(IT.e[IT.n].hp, t[j].hp, sizeof t[j].hp), memcpy(IT.e[IT.n].ki, t[j].ki, sizeof t[j].ki), memcpy(IT.e[IT.n].at, t[j].at, sizeof t[j].at);
        IT.n++;
    }
    if (g_it_log || IT.ncnt != IT.n) IT_LOG("items: pouch %d entries, %d kinds of dish listed", ns, IT.n);
    IT.ncnt = IT.n;
    if (IT.cursor >= IT.n) IT.cursor = IT.n ? IT.n - 1 : 0;
}
// row r's next unit (the one a use takes): its index into hp / ki / at
static int it_unit(int r) { return kic_unit(IT.e[r].used, IT.e[r].nh); }
static int it_row_ki(int r) { int u = it_unit(r); return g_kh2item && u >= 0 ? IT.e[r].ki[u] : KI_NONE; }

// LoK meal_title: the KH2 item's name ("Potion  x3"; a second row of the same item keeps the dish id), else "Dish C-17"
static void it_title(int r, char *out, int cap) {
    const char *nm = IT.e[r].name;
    int count = IT.e[r].count, ki = it_row_ki(r);
    char id[24];
    kic_dish_id(nm, id);
    bool named = ki > KI_NONE && g_ki_name[ki][0], dup = false;   // (Tears' dup rule: another row's next unit is the same item)
    for (int r2 = 0; named && r2 < IT.n; r2++) if (r2 != r && IT.e[r2].nh && it_row_ki(r2) == ki) dup = true;
    kic_title(out, cap, named ? g_ki_name[ki] : NULL, id, count, dup);
}

// the Items slot: 0 = a dish to use, 5 = greyed (LoK meal_top_state)
static int it_top_state(void) { return g_it_on && IT.n > 0 ? 0 : 5; }

// magic menu_tick, top page (chained before abilcmd's): A / Right on the Items slot opens the page; d-pad Left goes on
// to the previous hook (abilcmd's page, LoK slateleft)
static bool (*g_it_prev_open)(bool left);
static void (*g_it_prev_sub)(uint64_t *press);
static bool it_items_open(bool left) {
    if (left || !g_it_on) return g_it_prev_open ? g_it_prev_open(left) : false;   // (items off: the slot is abilcmd's / greyed as before)
    if (it_top_state() != 0) return false;   // (greyed: magic's error sound)
    IT.cursor = IT.scroll = 0;
    M.sub = IT_SUB, M.sub_cursor = 0, MG_SFX("submenu");
    IT_LOG("items: Items open: %d kinds", IT.n);
    return true;
}
// magic menu_tick, M.sub != 1 (LoK meal_menu_tick): Up / Down, B / Left back to the Items row, A uses
static void it_sub_tick(uint64_t *press) {
    if (M.sub != IT_SUB) { if (g_it_prev_sub) g_it_prev_sub(press); else M.sub = -1; return; }
    if (!g_it_on || IT.n <= 0) { M.sub = -1, M.cursor = 2; return; }
    for (int k = kic_cursor(&IT.cursor, &IT.scroll, IT.n, *press & MG_UP, *press & MG_DOWN); k > 0; k--) MG_SFX("cursor");
    if (*press & (MG_B | MG_LEFT)) {
        *press &= ~MG_B;
        M.sub = -1, M.cursor = 2;
        MG_SFX("cancel"), IT_LOG("items: Items closed");
        return;
    }
    if (*press & MG_A) {
        *press &= ~MG_A;
        // (LoK s93 review: no use at 0 life; the menu is dead for 8 KH frames after a use)
        int life = g_it_life ? g_it_life() : 1;
        if (DU_NO_ITEMS()) { MG_SFX("error"); return; }   // (s325 tcoop05b: LoK sora_meals.h || du_no_items(), its log in netduel.h)
        if (M.dead > 0 || life == 0 || IT.cursor < 0 || IT.cursor >= IT.n || IT.pending >= 0) {
            MG_SFX("error"), IT_LOG("items: use refused (%s)", life == 0 ? "Link has 0 life" : "the menu is dead after a use");
            return;
        }
        IT.pending = IT.cursor;
        menu_executed();   // (LoK: M.dead 8, M.sub -1, cursor 0; re:0x3B21D0 executed)
    }
}

#ifndef SORA_IT_HOST
#include "sora_totk_params.h"   // (s320 fixrev #17: pj_sstm, ItemUp)
// =====================================================================================================================
// The game glue
#ifdef SORA_TOTK_NO_CAMP
static void items_init(void) { LOG("items: not in this driver (no camp font: a Sora in BotW tree without the s320 camp hooks)"); }
static void items_pre(double t) { (void)t; }
static void items_post(int verb, const float feet[3], float kh) { (void)verb, (void)feet, (void)kh; }
static void items_rest(void) {}
static void it_eat_save(void) {}
static void it_eat_load(void) {}
#else
#define SP_ITEM 3   // A.special: KH2's ITEM motion plays (sora_totk_combo.h SP_NONE 0 / SP_ATTACK 1, magic SP_MAGIC 2)
#define IT_MOTION KIC_MOTION   // KH2 motion id 9 = A110 (ITEM), LoK sora_items_core.h
#define IT_TASK_KH KIC_TASK_KH   // ItemTask timer (LoK MIT_KH)
static struct {
    uint64_t (*gdm)(void);
    int (*rd)(uint64_t, void *, uint32_t);
    int (*wr)(uint64_t, const void *, uint32_t);
    void (*text)(const TcQuad *, int);
    int (*fx_alive)(int);
    void (*fx_move)(int, const float *, float);
} ItX;
static int g_it_recon = 0, g_it_copies = 2;
static bool g_it_recon_done, g_it_text_shown, g_it_bound_said, g_it_mot_said;
static CampSeq g_it_seq;
static uint8_t *g_it_seq_buf;
static SoraHudQuad g_it_lok[256];
static TcQuad g_it_tq[256];
static void (*g_it_prev_page)(SoraHudPage *pg);
static unsigned g_it_uses, g_it_takes, g_it_takes_fail;
// the use in progress (LoK MIT): phase 0 idle, 1 motion (waiting for use_item), 2 task (timer running)
static struct { int phase; float use_at, timer; int q, ki, at; bool own; char name[40]; int check, check_at; } MIT;
static int MFX_req, MFX_h[2] = {-1, -1};
static bool MFX_warned[2];

static uint64_t it_q(uint64_t a) { uint64_t v = 0; return ItX.rd && ItX.rd(a, &v, 8) ? v : 0; }
static uint32_t it_d(uint64_t a) { uint32_t v = 0; return ItX.rd && ItX.rd(a, &v, 4) ? v : 0; }

// ---- the pouch in GameData (the layout at the top)
static const struct { uint32_t hash, tab, stride, off; int str, per; const char *name; } IM[IM_N] = {
    [IM_NAME] = {0x7c0f89adu, 0x668, 0x90, 0x70, 1, 1, "Name"},
    [IM_STOCK] = {0x2a952a60u, 0x128, 0x40, 0x20, 0, 1, "StockNum"},
    [IM_LIFE] = {0x9d3b5847u, 0x128, 0x40, 0x20, 0, 1, "LifeRecover"},
    [IM_PRICE] = {0x2e470848u, 0x128, 0x40, 0x20, 0, 1, "Price"},
    [IM_ETYPE] = {0x6f743e98u, 0x2a8, 0x50, 0x20, 0, 1, "Effect.Type"},
    [IM_ELEVEL] = {0x904a7213u, 0x128, 0x40, 0x20, 0, 1, "Effect.Level"},
    [IM_ETIME] = {0xf097cefau, 0x128, 0x40, 0x20, 0, 1, "Effect.Time"},
    [IM_MAT] = {0x919ad411u, 0x668, 0x90, 0x70, 1, IT_MATS, "MaterialName"},
};
static uint64_t g_im_arr[IM_N][2];
static uint64_t g_im_gdm;
static bool g_im_ok[IM_N];

// the array entry of a hash in the table at GameDataMgr + tab (0 = not there)
static uint64_t it_entry(uint64_t g, uint32_t tab, uint32_t stride, uint32_t h) {
    uint64_t b = g + tab, ent = it_q(b + 0x10), map = it_q(b + 0x18);
    uint32_t n = it_d(b + 0x24), cnt = it_d(b + 8);
    if (!ent || !map || !n || n > (1u << 22)) return 0;
    uint32_t i = h % n;
    for (uint32_t s = 0; s < n && s < 4096; s++) {
        uint32_t kv[2] = {0, 0};
        if (!ItX.rd(map + 8ull * i, kv, 8) || !kv[0]) return 0;
        if (kv[0] == h) return kv[1] < cnt ? ent + (uint64_t)kv[1] * stride : 0;
        i = i + 1 < n ? i + 1 : 0;
    }
    return 0;
}
// bind every member's two value arrays (again when GameDataMgr moved); false = the pouch is not readable
static bool it_bind(void) {
    uint64_t g = ItX.gdm ? ItX.gdm() : 0;
    if (!g) return false;
    if (g == g_im_gdm && g_im_ok[IM_NAME] && g_im_ok[IM_STOCK]) return true;
    g_im_gdm = g;
    char miss[400];
    int k = 0;
    miss[0] = 0;
    for (int m = 0; m < IM_N; m++) {
        uint64_t e = it_entry(g, IM[m].tab, IM[m].stride, IM[m].hash);
        uint32_t want = IT_POUCH * (uint32_t)IM[m].per, c0 = e ? it_d(e + IM[m].off) : 0, c1 = e ? it_d(e + IM[m].off + 16) : 0;
        g_im_arr[m][0] = e ? it_q(e + IM[m].off + 8) : 0, g_im_arr[m][1] = e ? it_q(e + IM[m].off + 24) : 0;
        g_im_ok[m] = e && c0 == want && c1 == want && g_im_arr[m][0] && g_im_arr[m][1];
        if (!g_im_ok[m] && k < (int)sizeof miss - 80)
            k += snprintf(miss + k, sizeof miss - (size_t)k, "%s%s NOT bound (entry %#llx, counts %u %u)", k ? ", " : "", IM[m].name, (unsigned long long)e, c0, c1);
    }
    if (!g_it_bound_said || miss[0]) {
        g_it_bound_said = true;
        LOG("items: pouch bound (GameDataMgr %#llx): %s", (unsigned long long)g, miss[0] ? miss : "every member, both copies");
    }
    return g_im_ok[IM_NAME] && g_im_ok[IM_STOCK];
}
static bool gm_geti(int m, int i, int32_t *v) {
    if (!g_im_ok[m] || i < 0 || i >= IT_POUCH * IM[m].per || IM[m].str) return false;
    return ItX.rd(g_im_arr[m][0] + 4ull * (unsigned)i, v, 4) == 1;
}
static bool gm_seti(int m, int i, int32_t v) {
    if (!g_im_ok[m] || i < 0 || i >= IT_POUCH * IM[m].per || IM[m].str) return false;
    bool ok = true;
    for (int c = 0; c < g_it_copies; c++) ok = ItX.wr(g_im_arr[m][c] + 4ull * (unsigned)i, &v, 4) == 1 && ok;
    return ok;
}
// a String64 element: {char *p (= elem + 0xc); u32 cap 0x40; char text[64]}
static uint64_t gm_str_at(int m, int c, int i) {
    if (!g_im_ok[m] || i < 0 || i >= IT_POUCH * IM[m].per || !IM[m].str) return 0;
    uint64_t el = g_im_arr[m][c] + 0x50ull * (unsigned)i, p = it_q(el);
    return p == el + 0xc && it_d(el + 8) == 0x40 ? p : 0;
}
static bool gm_gets(int m, int i, char out[64]) {
    uint64_t p = gm_str_at(m, 0, i);
    if (!p || ItX.rd(p, out, 64) != 1) return false;
    out[63] = 0;
    return true;
}
static bool gm_sets(int m, int i, const char *s) {
    char b[64];
    memset(b, 0, sizeof b);
    snprintf(b, sizeof b, "%s", s);
    bool ok = true;
    for (int c = 0; c < g_it_copies; c++) {
        uint64_t p = gm_str_at(m, c, i);
        ok = p && ItX.wr(p, b, 64) == 1 && ok;
    }
    return ok;
}
static ItIO g_it_io = {gm_geti, gm_seti, gm_gets, gm_sets, false};
static ItSlot g_it_slots[IT_POUCH];

static bool it_io_ready(void) {
    if (!it_bind()) return false;
    g_it_io.full = true;
    for (int m = 0; m < IM_N; m++) g_it_io.full = g_it_io.full && g_im_ok[m];
    return true;
}
static void it_scan(void) {
    if (!it_io_ready()) { if (IT.n || g_it_log) LOG("items: pouch not readable: no dishes listed"); IT.n = IT.ncnt = 0; return; }
    it_build(g_it_slots, it_read(&g_it_io, g_it_slots, IT_POUCH));
}

// (LoK meal_eat_save / load) the tally outlives a hot reload (process environment)
static void it_eat_save(void) {
    char b[2048];
    int o = kic_eat_fmt(&EAT, b, (int)sizeof b);
    SetEnvironmentVariableA("SORA_TOTK_ITEMS_EATEN", o ? b : NULL);
}
static void it_eat_load(void) {
    if (EAT.loaded) return;
    EAT.loaded = true;
    char b[2048];
    DWORD n = GetEnvironmentVariableA("SORA_TOTK_ITEMS_EATEN", b, sizeof b);
    if (!n || n >= sizeof b) return;
    kic_eat_parse(&EAT, b);
    LOG("items: eaten tally restored: %d dish names", EAT.n);
}

// (LoK meal_take) the dish leaves TotK's pouch at the use_item frame (at once without the motion)
static void it_take_now(void) {
    if (!g_it_del) { LOG("items: %s taken: TotK's pouch NOT changed (TOTK_SORA_ITEMS_DEL=0), tally only", MIT.name); return; }
    if (!it_io_ready()) { g_it_takes_fail++; LOG("items: %s taken: TotK's pouch not readable: tally only", MIT.name); return; }
    int n = it_read(&g_it_io, g_it_slots, IT_POUCH), at = MIT.at;
    if (at < 0 || at >= n || strcmp(g_it_slots[at].name, MIT.name)) {   // (the pouch changed since: the first entry of that name)
        at = -1;
        for (int i = 0; i < n && at < 0; i++)
            if (!strcmp(g_it_slots[i].name, MIT.name)) at = i;
    }
    int32_t before = at >= 0 ? g_it_slots[at].stock : -1, after = -1;
    int rc = at >= 0 ? it_take(&g_it_io, at, n) : 0;
    char now[64] = "";
    if (at >= 0) gm_gets(IM_NAME, at, now), gm_geti(IM_STOCK, at, &after);
    if (rc) g_it_takes++; else g_it_takes_fail++;
    LOG("items: %s taken: TotK's pouch %s (pouch[%d] StockNum %d; that entry now \"%s\" x%d; %d entries before)", MIT.name,
        rc == 1 ? "StockNum - 1" : rc == 2 ? "entry emptied, later entries moved up" : "NOT changed (refused): tally only", at, before, now, after, n);
    MIT.check = rc ? 90 : 0, MIT.check_at = at;   // (a re-read 90 updates later: does TotK keep the change?)
    IT.tick = 0;
}
static void it_untake(void) {   // the motion was cut before the use_item frame: the dish was never taken
    int k = it_eat_find(MIT.name, false);
    if (k >= 0 && EAT.e[k].used > 0) EAT.e[k].used--, it_eat_save();
    IT.tick = 0;
}

// (s320 fixrev, review #2) the Drive gauge (sora_totk_form.h drive_init: LoK ki_apply's dg_add); NULL = the Drive is off
static void (*g_it_drive_add)(int drive, const char *why);
// (s320 fixrev, review #11) LoK pab_item: Item Boost equipped (the abilities' masks, TOTK_SORA_ABIL=1)
static bool it_boost_eq(void) {
#ifndef SORA_TOTK_NO_ABIL
    return abt_on() && (abt_all() || ab_on(ABT.m_on, IT_ITEM_BOOST));
#else
    return false;
#endif
}
static int it_boost(int v, const char *what) {
    if (!g_it_boost) return v;
    int r = it_boost_amt(true, it_boost_eq(), g_it_boost_pct, v);
    if (r != v) LOG("items: Item Boost: %s %d -> %d (x%d%%)", what, v, r, g_it_boost_pct);
    return r;
}
// (LoK meal_heal_now + ki_apply) the KH2 item's extras, then the heal
static void it_heal_now(void) {
    int32_t life = 0, mx = 0;
    if (sora_totk_link_life(&life, &mx) != 1) { LOG("items: %s used: Link's life not read (no heal)", MIT.name); return; }
    int q = MIT.q, id = MIT.ki;
    if (g_kh2item && id > KI_NONE && id < KI_N) {
        if (g_kh2item_hp && KI[id].hp_pct > 0) q = kic_item_hp(mx, id);
        float mp0 = MP.mp;
        if (KI[id].mp_pct > 0) mp_change(it_boost(kic_item_mp(MP.mp_max, id), "MP"));
        if (KI[id].drive != 0 && g_it_drive_add) g_it_drive_add(KI[id].drive, "KH2 item");   // (LoK: not boosted)
        LOG("items: KH2 item %s (%s): HP %d quarter hearts, MP +%d%% (%.0f -> %.0f), Drive %s%s", KI[id].key, g_ki_name[id][0] ? g_ki_name[id] : "no name file",
            q, KI[id].mp_pct, mp0, MP.mp, KI[id].drive < 0 ? "full" : KI[id].drive ? "+1 bar" : "-",
            KI[id].drive && !g_it_drive_add ? " (not given: the Drive is off, TOTK_SORA_DRIVE)" : "");
    }
    q = it_boost(q, "HP (quarter hearts)");   // (LoK meal_heal_now: after ki_apply, before the heal)
    int v = life;
    if (q > 0 && life > 0) v = sora_totk_link_set_life(life + q > mx ? mx : life + q);   // (a Link who died on the way gets nothing)
    LOG("items: ate %s: life %d -> %d (max %d, +%d quarter hearts %s), world %.2f s", MIT.name, life, v, mx, q,
        MIT.own ? "= the dish's LifeRecover" : "GUESS TOTK_SORA_ITEMS_Q", sora_totk_world_s());
}

// (LoK meal_use) a row used: the tally, then KH2's ITEM motion on the ground, else the task alone
static void it_use(int r, int verb) {
    if (r < 0 || r >= IT.n) return;
    int u = it_unit(r);
    int hp = u >= 0 ? IT.e[r].hp[u] : -1, kit = it_row_ki(r);
    bool own = hp > 0 || (hp == 0 && (kit == KI_ETHER || kit == KI_MEGAETHER));   // (an elixir heals 0 on purpose)
    if (MIT.phase == 1) it_take_now();   // (LoK s98 review: a second dish mid-use: the first is taken + healed now)
    if (MIT.phase) it_heal_now(), MIT.phase = 0;
    snprintf(MIT.name, sizeof MIT.name, "%s", IT.e[r].name);
    MIT.q = own ? hp : g_it_q, MIT.own = own, MIT.ki = kit, MIT.at = u >= 0 ? IT.e[r].at[u] : -1;
    IT.e[r].used++, IT.e[r].count--;
    int k = it_eat_find(IT.e[r].name, true);
    if (k >= 0) EAT.e[k].used = IT.e[r].used, EAT.e[k].seen = IT.e[r].seen, it_eat_save();
    g_it_uses++;
    LOG("items: %s used as %s (%s), heal %d quarter hearts%s, world %.2f s", MIT.name, MIT.ki ? KI[MIT.ki].key : "a dish",
        MIT.ki && g_ki_name[MIT.ki][0] ? g_ki_name[MIT.ki] : "-", MIT.q, own ? "" : " (none read: GUESS)", sora_totk_world_s());
    if (!g_it_anim) { it_take_now(), it_heal_now(); it_scan(); return; }
    // LoK: the motion only on the ground with nothing else playing (KH2 ITEM motion 9)
    const Mot *m = mot_of(IT_MOTION);
    bool ground = S.ph == PH_GROUND && !A.special && swing_ok(verb) && !hurt_owns() && m;
    if (!m && !g_it_mot_said) g_it_mot_said = true, LOG("items: KH2 ITEM motion %d not in the bakes: every use is the task alone", IT_MOTION);
    if (ground) {
        S.motion = IT_MOTION, S.clock = 0, S.mot = m, S.hold = false, g_gblend = -1;   // (sora.c play(): a cut)
        A.special = SP_ITEM, A.air = false, A.after = false, A.swing++, A.win_said = 0;
        float at = KIC_USE_FRAME;   // trigger 6 = use_item (LoK: slot 38 frame 18)
        for (int i = 0; m->ft && i < m->nft; i++)
            if (m->ft[i * 8 + 2] == KIC_USE_TRIGGER) { uint16_t fr; memcpy(&fr, m->ft + i * 8, 2); at = fr; break; }
        MIT.phase = 1, MIT.use_at = at;
        sfx_motion(-1, 0);   // (frame-0 triggers: the motion's voice row)
        LOG("items: item motion A110 (motion %d slot %d, %d frames), use_item at %.0f", IT_MOTION, m->slot, m->frames, at);
    } else {
        MIT.phase = 2, MIT.timer = IT_TASK_KH;   // the item still works: the task alone
        LOG("items: no item motion (%s): the task alone", !m ? "not baked" : S.ph != PH_GROUND ? "not on the ground" : "busy");
        it_take_now();
    }
}

// (LoK meal_item_tick) after the combo: the use_item frame, the task's timer, the heal
static void it_item_tick(float kh) {   // (s321 share5: LoK's ItemTask step, kic_task_tick; the log / pouch / SE / heal here)
    int ev = kic_task_tick(&MIT.phase, MIT.use_at, &MIT.timer, A.special == SP_ITEM && S.motion == IT_MOTION, S.clock, kh);
    if (ev & KIC_CUT) {
        LOG("items: item motion cut before the use_item frame: %s not taken", MIT.name);
        it_untake();
        it_scan();
        return;
    }
    if (ev & KIC_TAKE) LOG("items: use_item frame (clock %.1f): %s taken", S.clock, MIT.name), it_take_now();
    if (ev & KIC_FIRST) {
        int h = sora_sfx_event("item_user", 1.0f);   // (the task's first run: KH2 system element 0's SE)
        MFX_req |= 1;
        static int said;
        if (!said++) LOG("items: first item SE item_user -> %d%s", h, h < 0 ? " (silent: not in sfx.bin / sounds not loaded)" : "");
    }
    if (ev & KIC_DONE) {
        sora_sfx_event("item_potion", 1.0f), MFX_req |= 2;   // (the item's own element: Potion's, GUESS for a dish)
        it_heal_now();
        it_scan();
    }
}

// (LoK meal_fx_show) KH2's item-use visuals at Sora's centre (90 cm up, GUESS as LoK)
static void it_fx(const float feet[3]) {
    static const char *const nm[2] = {"item_user", "item_potion"};
    float ctr[3] = {feet[0], feet[1] + 0.9f, feet[2]};
    for (int k = 0; k < 2; k++) {
        if (MFX_h[k] >= 0) {
            if (ItX.fx_alive && ItX.fx_alive(MFX_h[k])) { if (ItX.fx_move) ItX.fx_move(MFX_h[k], ctr, S.face); }
            else MFX_h[k] = -1;
        }
        if (!(MFX_req & (1 << k))) continue;
        MFX_req &= ~(1 << k);
        if (!g_it_fx) continue;
        MFX_h[k] = sora_fx_event(nm[k], ctr, S.face, KH_SCALE);
        if (MFX_h[k] < 0 && !MFX_warned[k]) MFX_warned[k] = true, LOG("items: fx \"%s\" not in fx.bin: no item visual", nm[k]);
        else if (MFX_h[k] >= 0) LOG("items: item fx %s spawned (handle %d)", nm[k], MFX_h[k]);
    }
}

static void it_recon_dump(uint64_t g) {
    LOG("items RECON: GameDataMgr %#llx", (unsigned long long)g);
    for (int m = 0; m < IM_N; m++) {
        uint64_t e = it_entry(g, IM[m].tab, IM[m].stride, IM[m].hash);
        for (int c = 0; e && c < 2; c++) {
            uint32_t cnt = it_d(e + IM[m].off + 16 * c);
            uint64_t arr = it_q(e + IM[m].off + 8 + 16 * c);
            char line[600];
            int L = snprintf(line, sizeof line, "items RECON: %s copy %d: entry %#llx count %u at %#llx:", IM[m].name, c, (unsigned long long)e, cnt,
                             (unsigned long long)arr);
            for (int j = 0; j < 8 && (uint32_t)j < cnt && L < 540; j++) {
                if (IM[m].str) {
                    uint64_t sp = it_q(arr + 0x50ull * (unsigned)j);
                    char b[33] = {0};
                    if (sp) ItX.rd(sp, b, 32);
                    b[32] = 0;
                    L += snprintf(line + L, sizeof line - (size_t)L, " '%s'", b);
                } else {
                    int32_t v = (int32_t)it_d(arr + 4ull * (unsigned)j);
                    L += snprintf(line + L, sizeof line - (size_t)L, m == IM_ETYPE ? " %08x" : " %d", v);
                }
            }
            LOG("%s", line);
        }
    }
}

static int it_life_now(void) { int32_t l = 0, mx = 0; return sora_totk_link_life(&l, &mx) == 1 ? l : -1; }

// the bake file (items_bake.py): one row per line {"key": ..., "id": ..., "name": ...}; returns the names read, -1 = no file
static int it_names_load(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    char line[512];
    int n = 0;
    while (fgets(line, sizeof line, f)) {
        char key[32], name[64];
        const char *k = strstr(line, "\"key\": \""), *nm = strstr(line, "\"name\": \"");
        if (!k || !nm || sscanf(k + 8, "%31[^\"]", key) != 1 || sscanf(nm + 9, "%63[^\"]", name) != 1) continue;
        for (int i = 1; i < KI_N; i++)
            if (!strcmp(KI[i].key, key)) snprintf(g_ki_name[i], sizeof g_ki_name[i], "%s", name), n++;
    }
    fclose(f);
    return n;
}

static void it_page(SoraHudPage *pg);
static void items_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_ITEMS_RECON")) && *e) g_it_recon = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ITEMS")) && *e) g_it_on = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ITEMS_DEL")) && *e) g_it_del = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ITEMS_COPIES")) && *e) g_it_copies = *e == '1' ? 1 : 2;   // (test aid: 1 = write the first copy only)
    if ((e = sora_totk_cfg("TOTK_SORA_ITEMS_ANIM")) && *e) g_it_anim = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ITEMS_FX")) && *e) g_it_fx = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ITEMS_KH2")) && *e) g_kh2item = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ITEMS_HP")) && *e) g_kh2item_hp = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ITEMS_Q")) && *e) g_it_q = atoi(e) < 1 ? 1 : atoi(e) > 120 ? 120 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_ITEMS_LOG")) && *e) g_it_log = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ITEMBOOST")) && *e) g_it_boost = *e != '0';
    HMODULE exe = GetModuleHandleA(NULL);
    ItX.gdm = (uint64_t (*)(void))(void *)GetProcAddress(exe, "sora_totk_gdm");
    ItX.rd = (int (*)(uint64_t, void *, uint32_t))(void *)GetProcAddress(exe, "sora_totk_mem_read");
    ItX.wr = (int (*)(uint64_t, const void *, uint32_t))(void *)GetProcAddress(exe, "sora_totk_mem_write");
    ItX.text = (void (*)(const TcQuad *, int))(void *)GetProcAddress(exe, "sora_hud_menu_text");
    ItX.fx_alive = (int (*)(int))(void *)GetProcAddress(exe, "sora_fx_alive");
    ItX.fx_move = (void (*)(int, const float *, float))(void *)GetProcAddress(exe, "sora_fx_move");
    if (!g_it_on) { LOG("items off (TOTK_SORA_ITEMS=1 = the command menu's Items = Link's cooked dishes as KH2 items)%s", g_it_recon ? "; RECON on" : ""); return; }
    if (!g_mg_on) { LOG("items: off (magic is off: no command menu)"); g_it_on = 0; return; }
    if (!ItX.gdm || !ItX.rd || !ItX.wr || !ItX.text || !MGX.page) {
        LOG("items: off: the exe lacks %s%s%s%s%s", ItX.gdm ? "" : "sora_totk_gdm ", ItX.rd ? "" : "sora_totk_mem_read ", ItX.wr ? "" : "sora_totk_mem_write ",
            ItX.text ? "" : "sora_hud_menu_text ", MGX.page ? "" : "sora_hud_menu_page");
        g_it_on = 0;
        return;
    }
    char path[400];
    e = sora_totk_cfg("TOTK_SORA_CAMPSEQ");
    snprintf(path, sizeof path, "%s", e && *e ? e : "D:/SoraBotW/data/hud/camp_seq.bin");
    FILE *f = fopen(path, "rb");
    long n = 0;
    if (f) fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    g_it_seq_buf = f && n > 0 ? malloc((size_t)n) : NULL;
    bool ok = g_it_seq_buf && fread(g_it_seq_buf, 1, (size_t)n, f) == (size_t)n && cs_load(&g_it_seq, g_it_seq_buf, (size_t)n);
    if (f) fclose(f);
    if (!ok) { free(g_it_seq_buf), g_it_seq_buf = NULL; LOG("items: off: %s missing or bad (the KH2 font for the names)", path); g_it_on = 0; return; }
    e = sora_totk_cfg("TOTK_SORA_ITEMS_FILE");
    snprintf(path, sizeof path, "%s", e && *e ? e : "D:/SoraBotW/data/items/kh2_items.json");
    int nn = it_names_load(path);
    // (s320: no sfx lookup here: the sounds load on combo's worker thread, so a check at init raced it and logged a
    //  false "no item_user no item_potion"; the first potion use logs instead, below)
    g_it_life = it_life_now;
    if (g_it_boost) g_it_boost_pct = 100 + (int)(pj_sstm("ItemUp", IT_ITEM_PCT_LOK - 100, "Item Boost") + 0.5);   // (fixrev #17: sstm+0x164)
    g_it_prev_open = g_mg_items_open, g_it_prev_sub = g_mg_sub_tick, g_it_prev_page = g_mg_page_hook;
    g_mg_items_open = it_items_open, g_mg_sub_tick = it_sub_tick, g_mg_page_hook = it_page;
    LOG("items ON: Items slot = Link's cooked dishes as KH2 items (%s), heal = the dish's LifeRecover%s, removal from TotK's pouch %s, "
        "item motion %s, fx %s, d-pad Left %s; KH2 names: %s (%d of %d); Item Boost %s x%d%% (the Drive part: set by the Drive)",
        g_kh2item ? "Potion / Hi-Potion / ... by heal" : "Dish rows", g_kh2item_hp ? " (TOTK_SORA_ITEMS_HP: the KH2 item's percent)" : "",
        g_it_del ? (g_it_copies == 2 ? "ON (both copies)" : "ON (first copy only)") : "OFF (tally only)", g_it_anim ? "on" : "off",
        g_it_fx ? "on" : "off", g_it_prev_open ? "goes on to abilcmd's page" : "nothing", nn > 0 ? path : "NONE (Dish A-01 rows)", nn < 0 ? 0 : nn, KI_N - 1,
        g_it_boost ? "on (with the ability equipped)" : "OFF (TOTK_SORA_ITEMBOOST=0)", g_it_boost_pct);
}

// before magic_pre (free play, Sora drawn): the pouch scan (every 30 updates, not while the page is open), the recon,
// the removal re-check
static void items_pre(double t) {
    if (g_it_recon && !g_it_recon_done && ItX.gdm && t >= 3) {
        uint64_t g = ItX.gdm();
        if (g) g_it_recon_done = true, it_recon_dump(g);
    }
    if (!g_it_on) return;
    if (M.sub != IT_SUB && (IT.tick++ % 30) == 0) it_scan();
    if (MIT.check > 0 && --MIT.check == 0 && it_bind() && g_im_ok[IM_STOCK]) {
        char nm[64] = "";
        int32_t s0 = -1, s1 = -1;
        gm_gets(IM_NAME, MIT.check_at, nm);
        gm_geti(IM_STOCK, MIT.check_at, &s0);
        ItX.rd(g_im_arr[IM_STOCK][1] + 4ull * (unsigned)MIT.check_at, &s1, 4);
        LOG("items: removal check 90 updates later: pouch[%d] \"%s\" StockNum copy 0 %d, copy 1 %d; %d kinds listed, world %.2f s",
            MIT.check_at, nm, s0, s1, IT.n, t);
    }
}
// after magic_post (free play, Sora drawn): a use picked this update starts; the use's frames, the heal, the visuals
static void items_post(int verb, const float feet[3], float kh) {
    if (!g_it_on) return;
    if (IT.pending >= 0) { int r = IT.pending; IT.pending = -1; it_use(r, verb); }
    it_item_tick(kh);
    it_fx(feet);
}
// a rest (event, load, Sora not drawn, KH2's pause menu): the page closes; a use not taken yet is dropped, one taken heals now
static void items_rest(void) {
    if (!g_it_on) return;
    IT.pending = -1;
    if (MIT.phase == 1) LOG("items: rest before the use_item frame: %s not taken", MIT.name), it_untake(), MIT.phase = 0;
    else if (MIT.phase == 2) LOG("items: rest during the item task: %s heals now", MIT.name), it_heal_now(), MIT.phase = 0;
    if (M.sub == IT_SUB) M.sub = -1, M.cursor = 0;
}

// magic_hud's hook (after the previous one: abilcmd's): the Items slot's state; the page with its names (camp's KH2
// font, LoK meal_hud)
static void it_page(SoraHudPage *pg) {
    if (g_it_prev_page) g_it_prev_page(pg);
    if (!g_it_on) return;
    pg->top_state[2] = (uint8_t)it_top_state();
    int n = 0;
    if (M.sub == IT_SUB && IT.n > 0) {
        int ns = IT.n - IT.scroll < IT_ROWS ? IT.n - IT.scroll : IT_ROWS;
        if (ns < 1) ns = 1;
        pg->sub = 2, pg->n_sub = ns, pg->sub_cursor = IT.cursor - IT.scroll;   // (sub 2 = the Drive / Slate look, no title)
        CsOut o = {g_it_lok, 0, 256};
        for (int i = 0; i < ns; i++) {
            pg->sub_label[i] = 255, pg->sub_state[i] = 0;
            int k = IT.scroll + i;
            if (k >= IT.n) continue;
            char t[64];
            uint8_t msg[64];
            it_title(k, t, sizeof t);
            int len = 0;
            for (int c = 0; t[c] && len < 63; c++) {
                uint8_t b = t[c] == ' ' ? 0x01 : cs_ascii(&g_it_seq, t[c]);
                if (b) msg[len++] = b;
            }
            bool sel = i == pg->sub_cursor;
            float y = 410.0f - 22.0f * (float)ns + 22.0f * (float)i, x = 28.0f + 16.0f + (sel ? 8.0f : 0.0f) + 10.0f;
            int q0 = o.n;
            static const float W[4] = {1, 1, 1, 1};
            cs_text(&g_it_seq, &o, msg, len, x, y - 12.0f, 0.8f, W, NULL, NULL);
            uint32_t col = sel ? 0x80E6E6E6u : 0x80B4B4B4u;   // KH2's selected / plain row text
            for (int q = q0; q < o.n; q++)
                for (int c = 0; c < 4; c++) g_it_lok[q].col[c] = col;
        }
        o.n = DUM_TOP_TEXT(g_it_lok, o.n, 256, ns);   // (s325 tcoop05c, LoK sub_text_rows' dum_top_text: page 2's "Duel" while one row leaves slot 2 in view)
        n = o.n;
        for (int i = 0; i < n; i++) tc_quad_from_lok(&g_it_tq[i], &g_it_lok[i]);
        if (!g_it_text_shown) {
            char t0[64];
            it_title(IT.scroll, t0, sizeof t0);
            LOG("items: page text: %d rows, %d glyph quads (first row \"%s\")", ns, n, t0);
        }
    }
    if (n > 0) ItX.text(g_it_tq, n), g_it_text_shown = true;
    else if (g_it_text_shown) {
        if (M.sub != 2) ItX.text(NULL, 0);   // (sub 2 = abilcmd's page: its text was just sent)
        g_it_text_shown = false;
    }
}
#endif
#endif
