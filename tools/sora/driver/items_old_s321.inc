// (s321 share5) PINNED pre-share Tears item code: sora-totk 3de9236 tools/sora/driver/sora_totk_items.h lines 66-78 (KI),
// 90-98 (ki_pick), 154-163 (the page sizes, IT, EAT), 165-214 (it_eat_save / load declared,
// it_eat_find, it_build), 216-239 (it_unit, it_row_ki,
// it_title), 257-281 (it_sub_tick), 296-297 + 315 (the ITEM motion / task constants, MIT), 422-446 (it_eat_save / load),
// 468-472 (it_untake), 491-509 (it_heal_now), 549-575 (it_item_tick); copied byte for byte by
// sb/s321/share5/tears/mkpins_t.py. The oracle of tools/sora/driver/items_test.c: NEVER edit.
enum { KI_NONE, KI_POTION, KI_HIPOTION, KI_MEGAPOTION, KI_ETHER, KI_MEGAETHER, KI_ELIXIR, KI_MEGALIXIR, KI_DRIVE, KI_HIDRIVE, KI_N };
static const struct { const char *key; int hp_pct, mp_pct, drive; } KI[KI_N] = {   // percents / drive: LoK's GUESS (Hi-Potion 50 = LoK s110)
    {"", 0, 0, 0},
    {"potion", 25, 0, 0},
    {"hipotion", 50, 0, 0},
    {"megapotion", 100, 0, 0},   // KH2: whole party; here Sora only
    {"ether", 0, 25, 0},
    {"megaether", 0, 100, 0},
    {"elixir", 100, 100, 0},
    {"megalixir", 100, 100, 0},
    {"drive", 0, 0, 100},        // (LoK: 100 = +1 bar, -1 = the gauge full; the Drive's hook g_it_drive_add)
    {"hidrive", 0, 0, -1},
};
static int ki_pick(int q, bool eff, int lvl) {
    if (eff && q <= 0) return lvl >= 2 ? KI_MEGAETHER : KI_ETHER;   // an elixir: no heal, only an effect
    if (eff) return lvl >= 2 ? KI_HIDRIVE : KI_DRIVE;               // a food buff (plus its own heal)
    if (q <= 8) return KI_POTION;       // up to 2 hearts
    if (q <= 20) return KI_HIPOTION;    // up to 5 hearts
    if (q <= 39) return KI_MEGAPOTION;  // up to 9.75 hearts
    if (q <= 99) return KI_ELIXIR;
    return KI_MEGALIXIR;                // 25+ hearts
}
#define IT_MAX 48
#define IT_ROWS 6
#define IT_SUB 4   // M.sub of the page (LoK MEAL_SUB; magic's Magic 1, abilcmd 2); drawn with sub 2's look
#define IT_HP 16
static struct {
    int n;
    struct { char name[40]; int count, seen, used, nh; short hp[IT_HP]; uint8_t ki[IT_HP], at[IT_HP]; } e[IT_MAX];   // at = pouch entry
    int cursor, scroll, tick, ncnt, pending;   // pending = a row used this update (-1 none): the glue starts the use
} IT = {.pending = -1};
static struct { int n; struct { char name[40]; int used, seen; } e[IT_MAX]; bool loaded; } EAT;
static void it_eat_save(void);
static void it_eat_load(void);
static int it_eat_find(const char *nm, bool add) {
    for (int k = 0; k < EAT.n; k++) if (!strcmp(EAT.e[k].name, nm)) return k;
    if (!add || EAT.n >= IT_MAX) return -1;
    snprintf(EAT.e[EAT.n].name, sizeof EAT.e[0].name, "%s", nm), EAT.e[EAT.n].used = EAT.e[EAT.n].seen = 0;
    return EAT.n++;
}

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
        int seen = t[j].count, k = it_eat_find(t[j].name, false), used = 0;
        if (k >= 0) {
            if (t[j].count < EAT.e[k].seen) EAT.e[k].used -= EAT.e[k].seen - t[j].count;
            if (EAT.e[k].used < 0) EAT.e[k].used = 0;
            EAT.e[k].seen = seen, used = EAT.e[k].used;
        }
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
static int it_unit(int r) { int u = IT.e[r].used; return u < IT.e[r].nh ? u : IT.e[r].nh ? IT.e[r].nh - 1 : -1; }
static int it_row_ki(int r) { int u = it_unit(r); return g_kh2item && u >= 0 ? IT.e[r].ki[u] : KI_NONE; }

// LoK meal_title: the KH2 item's name ("Potion  x3"; a second row of the same item keeps the dish id), else "Dish C-17"
static void it_title(int r, char *out, int cap) {
    const char *nm = IT.e[r].name;
    int count = IT.e[r].count, ki = it_row_ki(r);
    const char *s = strncmp(nm, "Item_Cook_", 10) == 0 ? nm + 10 : nm;
    char id[24];
    int k = 0;
    for (; s[k] && k < 20; k++) id[k] = s[k] == '_' ? '-' : s[k];
    id[k] = 0;
    if (ki > KI_NONE && g_ki_name[ki][0]) {
        bool dup = false;
        for (int r2 = 0; r2 < IT.n; r2++) if (r2 != r && IT.e[r2].nh && it_row_ki(r2) == ki) dup = true;
        if (dup && count > 1) snprintf(out, (size_t)cap, "%s (%s) x%d", g_ki_name[ki], id, count);
        else if (dup) snprintf(out, (size_t)cap, "%s (%s)", g_ki_name[ki], id);
        else if (count > 1) snprintf(out, (size_t)cap, "%s  x%d", g_ki_name[ki], count);
        else snprintf(out, (size_t)cap, "%s", g_ki_name[ki]);
        return;
    }
    if (count > 1) snprintf(out, (size_t)cap, "Dish %s  x%d", id, count);
    else snprintf(out, (size_t)cap, "Dish %s", id);
}
static void it_sub_tick(uint64_t *press) {
    if (M.sub != IT_SUB) { if (g_it_prev_sub) g_it_prev_sub(press); else M.sub = -1; return; }
    if (!g_it_on || IT.n <= 0) { M.sub = -1, M.cursor = 2; return; }
    if (*press & MG_UP) IT.cursor = (IT.cursor + IT.n - 1) % IT.n, MG_SFX("cursor");
    if (*press & MG_DOWN) IT.cursor = (IT.cursor + 1) % IT.n, MG_SFX("cursor");
    if (IT.cursor < IT.scroll) IT.scroll = IT.cursor;
    if (IT.cursor >= IT.scroll + IT_ROWS) IT.scroll = IT.cursor - IT_ROWS + 1;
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
        if (M.dead > 0 || life == 0 || IT.cursor < 0 || IT.cursor >= IT.n || IT.pending >= 0) {
            MG_SFX("error"), IT_LOG("items: use refused (%s)", life == 0 ? "Link has 0 life" : "the menu is dead after a use");
            return;
        }
        IT.pending = IT.cursor;
        menu_executed();   // (LoK: M.dead 8, M.sub -1, cursor 0; re:0x3B21D0 executed)
    }
}
#define IT_MOTION 9   // KH2 motion id 9 = A110 (ITEM), LoK sora_meals.h
#define IT_TASK_KH 30.0f   // ItemTask timer (LoK MIT_KH)
static struct { int phase; float use_at, timer; int q, ki, at; bool own; char name[40]; int check, check_at; } MIT;
static void it_eat_save(void) {
    char b[2048];
    int o = 0;
    for (int k = 0; k < EAT.n && o < (int)sizeof b - 64; k++)
        if (EAT.e[k].used > 0) o += snprintf(b + o, sizeof b - (size_t)o, "%s:%d:%d;", EAT.e[k].name, EAT.e[k].used, EAT.e[k].seen);
    b[o] = 0;
    SetEnvironmentVariableA("SORA_TOTK_ITEMS_EATEN", o ? b : NULL);
}
static void it_eat_load(void) {
    if (EAT.loaded) return;
    EAT.loaded = true;
    char b[2048];
    DWORD n = GetEnvironmentVariableA("SORA_TOTK_ITEMS_EATEN", b, sizeof b);
    if (!n || n >= sizeof b) return;
    for (char *s = b, *e; *s && (e = strchr(s, ';')); s = e + 1) {
        *e = 0;
        char nm[40];
        int u, sn;
        if (sscanf(s, "%39[^:]:%d:%d", nm, &u, &sn) == 3) {
            int k = it_eat_find(nm, true);
            if (k >= 0) EAT.e[k].used = u, EAT.e[k].seen = sn;
        }
    }
    LOG("items: eaten tally restored: %d dish names", EAT.n);
}
static void it_untake(void) {   // the motion was cut before the use_item frame: the dish was never taken
    int k = it_eat_find(MIT.name, false);
    if (k >= 0 && EAT.e[k].used > 0) EAT.e[k].used--, it_eat_save();
    IT.tick = 0;
}
static void it_heal_now(void) {
    int32_t life = 0, mx = 0;
    if (sora_totk_link_life(&life, &mx) != 1) { LOG("items: %s used: Link's life not read (no heal)", MIT.name); return; }
    int q = MIT.q, id = MIT.ki;
    if (g_kh2item && id > KI_NONE && id < KI_N) {
        if (g_kh2item_hp && KI[id].hp_pct > 0) q = ((mx > 0 ? mx : 12) * KI[id].hp_pct + 99) / 100;
        float mp0 = MP.mp;
        if (KI[id].mp_pct > 0) mp_change(it_boost((int)(MP.mp_max * (float)KI[id].mp_pct / 100.0f + 0.5f), "MP"));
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
static void it_item_tick(float kh) {
    if (MIT.phase == 1) {
        if (A.special != SP_ITEM || S.motion != IT_MOTION) {
            LOG("items: item motion cut before the use_item frame: %s not taken", MIT.name);
            it_untake(), MIT.phase = 0;
            it_scan();
            return;
        }
        if (S.clock < MIT.use_at) return;
        MIT.phase = 2, MIT.timer = IT_TASK_KH;
        LOG("items: use_item frame (clock %.1f): %s taken", S.clock, MIT.name);
        it_take_now();
    }
    if (MIT.phase != 2) return;
    if (MIT.timer >= IT_TASK_KH) {
        int h = sora_sfx_event("item_user", 1.0f);   // (the task's first run: KH2 system element 0's SE)
        MFX_req |= 1;
        static int said;
        if (!said++) LOG("items: first item SE item_user -> %d%s", h, h < 0 ? " (silent: not in sfx.bin / sounds not loaded)" : "");
    }
    MIT.timer -= kh;
    if (MIT.timer > 0) return;
    sora_sfx_event("item_potion", 1.0f), MFX_req |= 2;   // (the item's own element: Potion's, GUESS for a dish)
    it_heal_now();
    MIT.phase = 0;
    it_scan();
}
