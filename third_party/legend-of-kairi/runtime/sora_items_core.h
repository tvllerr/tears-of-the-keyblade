// sora_items_core.h (s321 share5): Legend of Kairi's KH2 item rules for the Items page, pure (no LOG, no game calls,
// no globals but const tables). Shared with Tears of the Keyblade (D:/SoraTotK tools/sora/driver/sora_totk_items.h
// compiles this file through -I $SORA_BOTW_SRC/runtime; recon/s321/S321_HELPER_SHARE5.md).
// BotW's glue: sora_items.h (the KH2 item extras, CookEffect1) + sora_meals.h (the page, the pouch, the ITEM motion).
//   * the KH2 items: keys + percents (the names are each game's: LoK compiles KH2's names in sora_items.h KI_NAME,
//     Tears reads them from the player's own KH2 files). Percents / thresholds: LoK's GUESS (Hi-Potion 50 = s110 ruling).
//   * kic_pick: a dish -> a KH2 item (q = quarter hearts healed, -1 unknown; fx = it has an effect; hi = effect level 2+)
//   * kic_item_hp / kic_item_mp: the KH2 item's own HP (kh2itemhp) / MP amounts
//   * kic_unit: which of a row's units the next use takes (past the kept ones: the last kept)
//   * KicEat: the eaten-here tally per dish name (s98 fix: it outlives a row), its text form for a hot reload, and the
//     scan's rule (a drop in the game's own count takes the same off the tally)
//   * kic_dish_id / kic_title: a row's text ("Potion  x3", "Hi-Potion (C-17)", "Dish C-17")
//   * kic_cursor: the page's Up / Down + scroll
//   * kic_task_tick: KH2's ITEM use (motion 9 = A110, its frame trigger 6 = use_item takes the item, then the ItemTask
//     timer of 30 KH frames: first run = the user's SE, the run that reaches 0 = the item's SE + the heal)
#pragma once
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { KI_NONE, KI_POTION, KI_HIPOTION, KI_MEGAPOTION, KI_ETHER, KI_MEGAETHER, KI_ELIXIR, KI_MEGALIXIR, KI_DRIVE, KI_HIDRIVE, KI_N };
static const struct { const char *key; int hp_pct, mp_pct, drive; } KI[KI_N] = {   // percents / drive: GUESS (Hi-Potion 50 = s110)
    {"", 0, 0, 0},
    {"potion", 25, 0, 0},
    {"hipotion", 50, 0, 0},
    {"megapotion", 100, 0, 0},   // KH2: whole party; here Sora only (party HP not touched)
    {"ether", 0, 25, 0},
    {"megaether", 0, 100, 0},    // KH2: whole party; Sora only
    {"elixir", 100, 100, 0},
    {"megalixir", 100, 100, 0},  // KH2: whole party; Sora only
    {"drive", 0, 0, 100},        // 1 bar (GUESS)
    {"hidrive", 0, 0, -1},       // -1 = fill the gauge
};

#define KIC_MAX 48        // dish names listed / kept in the tally (LoK MEAL_MAX)
#define KIC_ROWS 6        // rows on the page (LoK MEAL_ROWS)
#define KIC_SUB 4         // the command menu's M.sub of the page (LoK MEAL_SUB)
#define KIC_HP 16         // per-dish heal values kept per name (dishes of one name can differ by ingredients)
#define KIC_MOTION 9      // KH2 motion id 9 = A110 (ITEM)
#define KIC_USE_TRIGGER 6 // its frame trigger 6 = use_item (P_EX100.mset slot 38: frame 18)
#define KIC_USE_FRAME 18
#define KIC_TASK_KH 30.0f // the ItemTask timer (KH re:0x3F6790)

// q = quarter hearts (-1 unknown), fx = the dish has an effect, hi = its level is 2 or more
static int kic_pick(int q, bool fx, bool hi) {
    if (fx && q <= 0) return hi ? KI_MEGAETHER : KI_ETHER;  // an elixir: no heal, only an effect
    if (fx) return hi ? KI_HIDRIVE : KI_DRIVE;              // a food buff: Drive Recovery (plus its own heal)
    if (q <= 8) return KI_POTION;       // up to 2 hearts
    if (q <= 20) return KI_HIPOTION;    // up to 5 hearts
    if (q <= 39) return KI_MEGAPOTION;  // up to 9.75 hearts
    if (q <= 99) return KI_ELIXIR;
    return KI_MEGALIXIR;                // 25+ hearts (a full heal)
}
// the KH2 item's own heal (quarter hearts) for a max life of mx quarter hearts (<= 0 unknown: 12 = 3 hearts)
static int kic_item_hp(int mx, int id) { return ((mx > 0 ? mx : 12) * KI[id].hp_pct + 99) / 100; }
// its MP gain for a max MP of mp_max
static int kic_item_mp(float mp_max, int id) { return (int)(mp_max * (float)KI[id].mp_pct / 100.0f + 0.5f); }
// the unit a row's next use takes: used (the count used here) if kept, else the last kept one; -1 = none kept
static int kic_unit(int used, int nh) { return used < nh ? used : nh ? nh - 1 : -1; }

// ---- the eaten-here tally
typedef struct { int n; struct { char name[40]; int used, seen; } e[KIC_MAX]; bool loaded; } KicEat;
static int kic_eat_find(KicEat *t, const char *nm, bool add) {
    for (int k = 0; k < t->n; k++) if (!strcmp(t->e[k].name, nm)) return k;
    if (!add || t->n >= KIC_MAX) return -1;
    snprintf(t->e[t->n].name, sizeof t->e[0].name, "%s", nm), t->e[t->n].used = t->e[t->n].seen = 0;
    return t->n++;
}
// "name:used:seen;" for every name used here (the text a hot reload keeps in the process environment); returns its length
static int kic_eat_fmt(const KicEat *t, char *b, int cap) {
    int o = 0;
    for (int k = 0; k < t->n && o < cap - 64; k++)
        if (t->e[k].used > 0) o += snprintf(b + o, (size_t)(cap - o), "%s:%d:%d;", t->e[k].name, t->e[k].used, t->e[k].seen);
    b[o] = 0;
    return o;
}
// that text back into the tally (b is cut up)
static void kic_eat_parse(KicEat *t, char *b) {
    for (char *s = b, *e; *s && (e = strchr(s, ';')); s = e + 1) {
        *e = 0;
        char nm[40];
        int u, sn;
        if (sscanf(s, "%39[^:]:%d:%d", nm, &u, &sn) == 3) {
            int k = kic_eat_find(t, nm, true);
            if (k >= 0) t->e[k].used = u, t->e[k].seen = sn;
        }
    }
}
// a scan saw `count` of dish nm in the game's pouch: a drop since the last scan (eaten / dropped in the game's own menu)
// takes the same off the tally; returns the count still used here (the row lists count - that, none at 0)
static int kic_tally(KicEat *t, const char *nm, int count) {
    int k = kic_eat_find(t, nm, false), used = 0;
    if (k >= 0) {
        if (count < t->e[k].seen) t->e[k].used -= t->e[k].seen - count;
        if (t->e[k].used < 0) t->e[k].used = 0;
        t->e[k].seen = count, used = t->e[k].used;
    }
    return used;
}

// "Item_Cook_C_17" -> "C-17" (other names: their first 20 characters, '_' -> '-')
static void kic_dish_id(const char *nm, char id[24]) {
    const char *s = strncmp(nm, "Item_Cook_", 10) == 0 ? nm + 10 : nm;
    int k = 0;
    for (; s[k] && k < 20; k++) id[k] = s[k] == '_' ? '-' : s[k];
    id[k] = 0;
}
// a row's text: the KH2 item's name (kname; NULL / "" = none: "Dish C-17"), the dish id when another row shows the same
// item (dup), the count past 1
static void kic_title(char *out, int cap, const char *kname, const char *id, int count, bool dup) {
    if (kname && kname[0]) {
        if (dup && count > 1) snprintf(out, (size_t)cap, "%s (%s) x%d", kname, id, count);
        else if (dup) snprintf(out, (size_t)cap, "%s (%s)", kname, id);
        else if (count > 1) snprintf(out, (size_t)cap, "%s  x%d", kname, count);
        else snprintf(out, (size_t)cap, "%s", kname);
        return;
    }
    if (count > 1) snprintf(out, (size_t)cap, "Dish %s  x%d", id, count);
    else snprintf(out, (size_t)cap, "Dish %s", id);
}

// the page's Up / Down (wrapping) and the scroll that keeps the cursor in view; returns the moves made (one cursor SE each)
static int kic_cursor(int *cursor, int *scroll, int n, bool up, bool down) {
    int moves = 0;
    if (up) *cursor = (*cursor + n - 1) % n, moves++;
    if (down) *cursor = (*cursor + 1) % n, moves++;
    if (*cursor < *scroll) *scroll = *cursor;
    if (*cursor >= *scroll + KIC_ROWS) *scroll = *cursor - KIC_ROWS + 1;
    return moves;
}

// KH2's ITEM use, one update. phase 0 idle, 1 = the ITEM motion plays (motion_on: it still does; the use_item frame at
// use_at), 2 = the ItemTask timer runs. Returns what happened, in this order: KIC_CUT (the motion was cut before the
// use_item frame: the item was never taken; phase 0), KIC_TAKE (the use_item frame: the item is taken, the timer
// starts), KIC_FIRST (the task's first run: the user's SE), KIC_DONE (the timer reached 0: the item's SE + the heal;
// phase 0)
enum { KIC_CUT = 1, KIC_TAKE = 2, KIC_FIRST = 4, KIC_DONE = 8 };
static int kic_task_tick(int *phase, float use_at, float *timer, bool motion_on, float clock, float kh) {
    int ev = 0;
    if (*phase == 1) {
        if (!motion_on) { *phase = 0; return KIC_CUT; }
        if (clock < use_at) return 0;
        *phase = 2, *timer = KIC_TASK_KH, ev |= KIC_TAKE;
    }
    if (*phase != 2) return ev;
    if (*timer >= KIC_TASK_KH) ev |= KIC_FIRST;
    *timer -= kh;
    if (*timer > 0) return ev;
    *phase = 0;
    return ev | KIC_DONE;
}
