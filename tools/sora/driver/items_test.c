// Host test of tools/sora/driver/sora_totk_items.h's KH2 item rules after they started compiling LoK's own (sw-a41
// runtime/sora_items_core.h, s321 share5; the pouch I/O, the bake names, the dup rule, the own / q rule, the logs stay
// Tears'), no game. Three parts:
//  1. the core in Tears' setup (TotK's Effect.Level: 2+ = the "hi" items);
//  2. DIFFERENTIAL: the pinned pre-share code (items_old_s321.inc, sora-totk 3de9236, names renamed) and today's side by
//     side on random scripts: pouch scans (random entries incl. a name split over entries, effects, levels, drops eaten in
//     TotK's own menu), hot reloads through the environment text, the page's presses (Up / Down / A / B / Left, dead menu,
//     0 life, a use pending), uses (the tally + MIT), the ITEM motion cut / reaching use_item / the task timer with random
//     steps, heals (kh2item / kh2itemhp, the life max, MP max, the Drive hook on / off), untakes, row titles (bake names on /
//     off), ki_pick on random heals / levels; every setting flipped: after every step IT, EAT, MIT, the menu, MP, the fx
//     requests, the environment text (memcmp) and every log line + call out must match;
//  3. the glue check: today's sora_totk_items.h (read in at compile time with #embed) still holds each mirrored function
//     (its pure part is compiled here as it is, SORA_IT_HOST).
// Build + run: sh tools/sora/driver/items_test.sh [out dir] [scenarios]
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wunused-variable"
#pragma clang diagnostic ignored "-Wc23-extensions"

static int fails, runs;
#define CHECK(c) do { runs++; if (!(c)) { fails++; printf("  FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

// ---------------------------------------------------------------- the world both sides see (stubs)
static int g_side;               // 0 = the pinned old functions, 1 = today's
static char g_ev[2][8192];
static size_t g_evn[2];
static void ev_log(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    size_t room = sizeof g_ev[0] - g_evn[g_side];
    int n = vsnprintf(g_ev[g_side] + g_evn[g_side], room, fmt, a);
    va_end(a);
    if (n > 0) g_evn[g_side] += (size_t)n < room ? (size_t)n : room - 1;
}
#define LOG(...) (ev_log(__VA_ARGS__), ev_log("\n"))   // (Tears' LOG adds the line end)
#define IT_LOG(...) LOG(__VA_ARGS__)
typedef unsigned long DWORD;
static char g_env[2][2048];
static bool g_env_set[2];
static int SetEnvironmentVariableA(const char *k, const char *v) {
    ev_log("env %s = %s\n", k, v ? v : "(none)");
    g_env_set[g_side] = v != NULL;
    snprintf(g_env[g_side], sizeof g_env[0], "%s", v ? v : "");
    return 1;
}
static DWORD GetEnvironmentVariableA(const char *k, char *b, DWORD n) {
    if (!g_env_set[g_side]) return 0;
    DWORD l = (DWORD)strlen(g_env[g_side]);
    if (l >= n) return l + 1;
    memcpy(b, g_env[g_side], l + 1);
    return l;
}
#define MG_UP 0x1ull
#define MG_DOWN 0x2ull
#define MG_A 0x4ull
#define MG_B 0x8ull
#define MG_LEFT 0x10ull
#define MG_RIGHT 0x20ull
#define MG_SFX(name) ev_log("sfx %s\n", (name))
typedef struct { int cursor, sub, sub_cursor, dead; bool shortcut; } MState;
static MState O_M, M;
static void menu_executed(void) { MState *m = g_side ? &M : &O_M; ev_log("executed\n"); m->dead = 8, m->sub = -1, m->cursor = 0; }
typedef struct { float mp, mp_max; } MpS;
static MpS O_MP, MP;
static void mp_change(int d) { MpS *m = g_side ? &MP : &O_MP; ev_log("mp_change %d\n", d); m->mp = fminf(m->mp_max, fmaxf(0, m->mp + (float)d)); }
static struct { int special; } A;
static struct { int motion; float clock; } S;
static int32_t g_life = 40, g_life_max = 80;
static int g_life_ok = 1;
static int sora_totk_link_life(int32_t *l, int32_t *mx) { if (g_life_ok != 1) return g_life_ok; *l = g_life, *mx = g_life_max; return 1; }
static int32_t sora_totk_link_set_life(int32_t v) { ev_log("set_life %d\n", v); return v; }
static double sora_totk_world_s(void) { return 12.5; }
static int g_boost;
static int it_boost(int v, const char *what) { int r = g_boost && v > 0 ? (v * 150 + 99) / 100 : v; ev_log("boost %s %d -> %d\n", what, v, r); return r; }
static int g_sfx_h = 3;
static int sora_sfx_event(const char *nm, float v) { ev_log("sfx_event %s %g\n", nm, v); return g_sfx_h; }
static void it_scan(void) { ev_log("it_scan\n"); }
static int O_MFX_req, MFX_req;
#define SP_ITEM 3                                              // (= sora_totk_items.h's glue)
static void (*g_it_drive_add)(int drive, const char *why);   // (= sora_totk_items.h's glue)

// ---------------------------------------------------------------- side 1 (pure part): today's sora_totk_items.h as it is
#define SORA_IT_HOST
#include "sora_totk_items.h"

// ---------------------------------------------------------------- side 0: the pinned pre-share code, renamed
#define KI_NONE O_KI_NONE
#define KI_POTION O_KI_POTION
#define KI_HIPOTION O_KI_HIPOTION
#define KI_MEGAPOTION O_KI_MEGAPOTION
#define KI_ETHER O_KI_ETHER
#define KI_MEGAETHER O_KI_MEGAETHER
#define KI_ELIXIR O_KI_ELIXIR
#define KI_MEGALIXIR O_KI_MEGALIXIR
#define KI_DRIVE O_KI_DRIVE
#define KI_HIDRIVE O_KI_HIDRIVE
#define KI_N O_KI_N
#define KI O_KI
#define ki_pick o_ki_pick
#define IT O_IT
#define EAT O_EAT
#define MIT O_MIT
#define M O_M
#define MP O_MP
#define MFX_req O_MFX_req
#define it_eat_save o_it_eat_save
#define it_eat_load o_it_eat_load
#define it_eat_find o_it_eat_find
#define it_build o_it_build
#define it_unit o_it_unit
#define it_row_ki o_it_row_ki
#define it_title o_it_title
#define it_sub_tick o_it_sub_tick
#define it_untake o_it_untake
#define it_heal_now o_it_heal_now
#define it_item_tick o_it_item_tick
#define it_take_now o_it_take_now
static void o_it_take_now(void);
#undef IT_MAX
#undef IT_ROWS
#undef IT_SUB
#undef IT_HP
#include "items_old_s321.inc"
static void o_it_take_now(void) { ev_log("take %s at %d\n", O_MIT.name, O_MIT.at); }
#undef KI_NONE
#undef KI_POTION
#undef KI_HIPOTION
#undef KI_MEGAPOTION
#undef KI_ETHER
#undef KI_MEGAETHER
#undef KI_ELIXIR
#undef KI_MEGALIXIR
#undef KI_DRIVE
#undef KI_HIDRIVE
#undef KI_N
#undef KI
#undef ki_pick
#undef IT
#undef EAT
#undef MIT
#undef M
#undef MP
#undef MFX_req
#undef it_eat_save
#undef it_eat_load
#undef it_eat_find
#undef it_build
#undef it_unit
#undef it_row_ki
#undef it_title
#undef it_sub_tick
#undef it_untake
#undef it_heal_now
#undef it_item_tick
#undef it_take_now
#undef IT_MOTION
#undef IT_TASK_KH

// ---------------------------------------------------------------- side 1 (glue): today's game-side functions, mirrored
static const char *g_glue[16];
static int g_nglue;
#define GLUE(name, ...)                                         \
    __VA_ARGS__                                                 \
    static const char name##_glue[] = #__VA_ARGS__;             \
    __attribute__((constructor)) static void name##_reg(void) { g_glue[g_nglue++] = name##_glue; }
#define IT_MOTION KIC_MOTION
#define IT_TASK_KH KIC_TASK_KH
static void it_take_now(void);
GLUE(g_mit,
static struct { int phase; float use_at, timer; int q, ki, at; bool own; char name[40]; int check, check_at; } MIT;)
GLUE(g_save,
static void it_eat_save(void) {
    char b[2048];
    int o = kic_eat_fmt(&EAT, b, (int)sizeof b);
    SetEnvironmentVariableA("SORA_TOTK_ITEMS_EATEN", o ? b : NULL);
})
GLUE(g_load,
static void it_eat_load(void) {
    if (EAT.loaded) return;
    EAT.loaded = true;
    char b[2048];
    DWORD n = GetEnvironmentVariableA("SORA_TOTK_ITEMS_EATEN", b, sizeof b);
    if (!n || n >= sizeof b) return;
    kic_eat_parse(&EAT, b);
    LOG("items: eaten tally restored: %d dish names", EAT.n);
})
GLUE(g_untake,
static void it_untake(void) {   // the motion was cut before the use_item frame: the dish was never taken
    int k = it_eat_find(MIT.name, false);
    if (k >= 0 && EAT.e[k].used > 0) EAT.e[k].used--, it_eat_save();
    IT.tick = 0;
})
GLUE(g_heal,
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
})
GLUE(g_tick,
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
})
static void it_take_now(void) { ev_log("take %s at %d\n", MIT.name, MIT.at); }
static const char *const GLUE_LINES[] = {
    "#include \"sora_items_core.h\"", "#define IT_MAX KIC_MAX", "#define IT_ROWS KIC_ROWS", "#define IT_SUB KIC_SUB", "#define IT_HP KIC_HP",
    "static KicEat EAT;", "#define SP_ITEM 3", "#define IT_MOTION KIC_MOTION", "#define IT_TASK_KH KIC_TASK_KH",
    "static void (*g_it_drive_add)(int drive, const char *why);",
};
static const char ITEMS_H[] = {
#embed "sora_totk_items.h"
    , 0};

// ---------------------------------------------------------------- part 1
static void core_tests(void) {
    CHECK(KI_N == O_KI_N && KI_NONE == O_KI_NONE && KI_POTION == O_KI_POTION && KI_MEGAETHER == O_KI_MEGAETHER && KI_HIDRIVE == O_KI_HIDRIVE);
    for (int i = 0; i < KI_N; i++)
        CHECK(!strcmp(KI[i].key, O_KI[i].key) && KI[i].hp_pct == O_KI[i].hp_pct && KI[i].mp_pct == O_KI[i].mp_pct && KI[i].drive == O_KI[i].drive);
    CHECK(sizeof IT == sizeof O_IT && sizeof EAT == sizeof O_EAT && sizeof MIT == sizeof O_MIT);   // (memcmp below)
    CHECK(ki_pick(0, true, 1) == KI_ETHER && ki_pick(0, true, 2) == KI_MEGAETHER && ki_pick(12, true, 1) == KI_DRIVE && ki_pick(12, true, 7) == KI_HIDRIVE);
    CHECK(ki_pick(-1, false, -1) == KI_POTION && ki_pick(20, false, -1) == KI_HIPOTION && ki_pick(100, false, -1) == KI_MEGALIXIR);
}

// ---------------------------------------------------------------- part 2
static uint64_t g_rng = 0x5321556;
static uint32_t rr(void) { g_rng ^= g_rng << 13, g_rng ^= g_rng >> 7, g_rng ^= g_rng << 17; return (uint32_t)(g_rng >> 16); }
static int pick(int lo, int hi) { return lo + (int)(rr() % (uint32_t)(hi - lo + 1)); }
static const char *const NAMES[] = {"Item_Cook_A_01", "Item_Cook_C_17_StaminaRecover", "Item_Cook_B_02", "Item_Roast_03", "Item_Cook_D_01", "Item_Cook_E_01",
                                    "Item_Boiled_01", "Item_Cook_K_09", "Item_Cook_A_very_long_name_of_a_dish_xyz", "Item_Cook_P_01", "X"};
#define NN ((int)(sizeof NAMES / sizeof *NAMES))
static ItSlot g_sl[IT_POUCH];
static int g_ns;
static void rnd_pouch(void) {
    g_ns = pick(0, 12);
    for (int i = 0; i < g_ns; i++) {
        ItSlot *e = &g_sl[i];
        memset(e, 0, sizeof *e);
        snprintf(e->name, sizeof e->name, "%s", NAMES[pick(0, NN - 1)]);
        e->stock = rr() % 5 ? pick(1, 6) : pick(1, 20);
        e->life = rr() % 6 ? pick(-1, 120) : 0;
        bool fx = rr() % 3 == 0;
        e->type = fx ? (rr() % 2 ? 0xa9384c6cu : 0xe9a30056u) : rr() % 8 ? IT_NONE_TYPE : 0;
        e->level = fx ? pick(-1, 3) : -1;
    }
}
static void names(bool on) {
    static const char *const N[KI_N] = {"", "Potion", "Hi-Potion", "Mega-Potion", "Ether", "Mega-Ether", "Elixir", "Megalixir", "Drive Recovery", "High Drive Recovery"};
    for (int i = 0; i < KI_N; i++) snprintf(g_ki_name[i], sizeof g_ki_name[i], "%s", on || rr() % 4 == 0 ? N[i] : "");
}
static int life_fn(void) { return g_life; }
static void drive_add(int d, const char *why) { ev_log("drive_add %d %s\n", d, why); }
static int g_bad;
static void same(int sc, int st, const char *what) {
    runs++;
    bool ok = !memcmp(&O_IT, &IT, sizeof IT) && !memcmp(&O_EAT, &EAT, sizeof EAT) && !memcmp(&O_MIT, &MIT, sizeof MIT) && !memcmp(&O_M, &M, sizeof M) &&
              !memcmp(&O_MP, &MP, sizeof MP) && O_MFX_req == MFX_req && g_env_set[0] == g_env_set[1] && !strcmp(g_env[0], g_env[1]) &&
              g_evn[0] == g_evn[1] && !memcmp(g_ev[0], g_ev[1], g_evn[0]);
    if (!ok) {
        fails++;
        if (g_bad++ < 8)
            printf("  FAIL differential: scenario %d step %d (%s): IT %d EAT %d MIT %d M %d MP %d fx %d/%d env '%s'/'%s'\n--- old:\n%.*s--- new:\n%.*s", sc, st, what,
                   !!memcmp(&O_IT, &IT, sizeof IT), !!memcmp(&O_EAT, &EAT, sizeof EAT), !!memcmp(&O_MIT, &MIT, sizeof MIT), !!memcmp(&O_M, &M, sizeof M),
                   !!memcmp(&O_MP, &MP, sizeof MP), O_MFX_req, MFX_req, g_env[0], g_env[1], (int)g_evn[0], g_ev[0], (int)g_evn[1], g_ev[1]);
    }
    g_evn[0] = g_evn[1] = 0;
}
#define BOTH(call0, call1) do { g_side = 0; call0; g_side = 1; call1; } while (0)
static void differential(int scenarios) {
    long scans = 0, reloads = 0, presses = 0, uses = 0, cuts = 0, takes = 0, dones = 0, titles = 0, dups = 0, picks = 0, heals = 0, untakes = 0;
    for (int sc = 0; sc < scenarios; sc++) {
        memset(&O_IT, 0, sizeof O_IT), memset(&IT, 0, sizeof IT), O_IT.pending = IT.pending = -1;
        memset(&O_EAT, 0, sizeof O_EAT), memset(&EAT, 0, sizeof EAT), memset(&O_MIT, 0, sizeof O_MIT), memset(&MIT, 0, sizeof MIT);
        memset(&O_M, 0, sizeof O_M), memset(&M, 0, sizeof M), O_M.sub = M.sub = -1, O_MP.mp = MP.mp = 50, O_MP.mp_max = MP.mp_max = 100;
        O_MFX_req = MFX_req = 0, g_env_set[0] = g_env_set[1] = false, g_env[0][0] = g_env[1][0] = 0;
        g_it_on = 1, g_kh2item = 1, g_kh2item_hp = 0, g_it_log = rr() % 4 == 0, g_it_q = 8, g_it_life = NULL, g_it_drive_add = rr() % 2 ? drive_add : NULL;
        A.special = 0, S.motion = 0, S.clock = 0;
        names(rr() % 3 != 0);
        rnd_pouch();
        BOTH(o_it_build(g_sl, g_ns), it_build(g_sl, g_ns));
        same(sc, -1, "first scan");
        for (int st = 0; st < 300; st++) {
            int op = (int)(rr() % 100);
            const char *what = "?";
            if (op < 10) {   // a scan; entries may have dropped (eaten in TotK's own menu) or grown, or a new pouch
                for (int i = 0; i < g_ns; i++) if (rr() % 4 == 0) g_sl[i].stock = rr() % 3 ? g_sl[i].stock - pick(0, 2) : g_sl[i].stock + pick(0, 3);
                int k = 0;
                for (int i = 0; i < g_ns; i++) if (g_sl[i].stock > 0) g_sl[k++] = g_sl[i];
                g_ns = k;
                if (rr() % 10 == 0) rnd_pouch();
                BOTH(o_it_build(g_sl, g_ns), it_build(g_sl, g_ns));
                scans++, what = "scan";
            } else if (op < 14) {   // a hot reload: the tally back from the environment text
                O_EAT.n = EAT.n = 0, O_EAT.loaded = EAT.loaded = false;
                if (rr() % 3 == 0) {
                    g_env_set[0] = g_env_set[1] = true;
                    snprintf(g_env[0], 2048, "%s", rr() % 2 ? "Item_Cook_C_17_StaminaRecover:2:5;bad;Item_Roast_03:1:1;half:4;x:y:z;" : "Item_Cook_A_01:9:9;");
                    strcpy(g_env[1], g_env[0]);
                }
                BOTH(o_it_eat_load(), it_eat_load());
                reloads++, what = "reload";
            } else if (op < 40) {   // the page's presses
                uint64_t pr0 = 0;
                for (int b = 0; b < 6; b++) if (rr() % 3 == 0) pr0 |= 1ull << b;
                uint64_t pr1 = pr0;
                O_M.sub = M.sub = rr() % 6 ? IT_SUB : pick(-1, 3), O_M.dead = M.dead = rr() % 5 ? 0 : pick(1, 8);
                if (rr() % 4 == 0) O_IT.pending = IT.pending = rr() % 3 ? -1 : pick(0, 3);
                g_life = rr() % 8 ? pick(1, 80) : 0, g_it_life = rr() % 6 ? life_fn : NULL;
                if (rr() % 6 == 0) g_it_on = rr() % 3 != 0;
                BOTH(o_it_sub_tick(&pr0), it_sub_tick(&pr1));
                runs++;
                if (pr0 != pr1) fails++, g_bad++ < 8 ? printf("  FAIL differential: press %llx/%llx\n", (unsigned long long)pr0, (unsigned long long)pr1) : 0;
                presses++, what = "menu";
                g_it_on = 1;
            } else if (op < 50) {   // a use of a row (it_use's tally + MIT lines, the same on both sides) or a pending row
                if (O_IT.n > 0) {
                    int r = pick(0, O_IT.n - 1), u0 = o_it_unit(r), u1 = it_unit(r), k0 = o_it_row_ki(r), k1 = it_row_ki(r);
                    runs++;
                    if (u0 != u1 || k0 != k1) fails++, g_bad++ < 8 ? printf("  FAIL differential: unit %d/%d ki %d/%d\n", u0, u1, k0, k1) : 0;
                    int hp = u0 >= 0 ? O_IT.e[r].hp[u0] : -1, ph = rr() % 5 ? 1 : rr() % 2 ? 2 : 0;
                    bool own = hp > 0;
                    float use_at = rr() % 4 ? 18 : (float)pick(-1, 40);
                    g_side = 0;
                    snprintf(O_MIT.name, sizeof O_MIT.name, "%s", O_IT.e[r].name);
                    O_MIT.q = own ? hp : g_it_q, O_MIT.own = own, O_MIT.ki = k0, O_MIT.at = u0 >= 0 ? O_IT.e[r].at[u0] : -1, O_MIT.phase = ph, O_MIT.use_at = use_at;
                    O_MIT.timer = ph == 2 ? 30 : O_MIT.timer;
                    O_IT.e[r].used++, O_IT.e[r].count--;
                    int k = o_it_eat_find(O_IT.e[r].name, true);
                    if (k >= 0) O_EAT.e[k].used = O_IT.e[r].used, O_EAT.e[k].seen = O_IT.e[r].seen, o_it_eat_save();
                    g_side = 1;
                    snprintf(MIT.name, sizeof MIT.name, "%s", IT.e[r].name);
                    MIT.q = own ? hp : g_it_q, MIT.own = own, MIT.ki = k1, MIT.at = u1 >= 0 ? IT.e[r].at[u1] : -1, MIT.phase = ph, MIT.use_at = use_at;
                    MIT.timer = ph == 2 ? 30 : MIT.timer;
                    IT.e[r].used++, IT.e[r].count--;
                    k = it_eat_find(IT.e[r].name, true);
                    if (k >= 0) EAT.e[k].used = IT.e[r].used, EAT.e[k].seen = IT.e[r].seen, it_eat_save();
                    A.special = ph == 1 ? SP_ITEM : 0, S.motion = ph == 1 ? IT_MOTION : 0, S.clock = 0;
                    uses++, what = "use";
                }
            } else if (op < 72) {   // a frame: the ITEM motion runs on (or something cut it), the task timer
                float kh = rr() % 4 ? (float)pick(0, 30) / (rr() % 2 ? 10.0f : 1.0f) : (float)pick(0, 4000) / 37.0f;
                if (rr() % 12 == 0) A.special = 1;
                if (rr() % 15 == 0) S.motion = pick(0, 12);
                S.clock += kh;
                g_sfx_h = rr() % 6 ? 3 : -1;
                int ph = O_MIT.phase;
                BOTH(o_it_item_tick(kh), it_item_tick(kh));
                cuts += ph == 1 && O_MIT.phase == 0 && S.clock < O_MIT.use_at, takes += ph == 1 && O_MIT.phase == 2, dones += ph == 2 && O_MIT.phase == 0;
                what = "tick";
            } else if (op < 78) {   // a heal (a second use mid-use / the instant use): kh2item, kh2itemhp, life, MP
                O_MIT.ki = MIT.ki = pick(-1, 11) % KI_N, O_MIT.q = MIT.q = pick(-1, 60);
                g_life = rr() % 6 ? pick(0, 80) : -1, g_life_max = rr() % 5 ? pick(12, 120) : pick(-3, 0), g_life_ok = rr() % 10 ? 1 : 0;
                O_MP.mp_max = MP.mp_max = rr() % 3 ? 100 : (float)pick(0, 400) / 3.0f, g_boost = rr() % 2;
                BOTH(o_it_heal_now(), it_heal_now());
                g_life_ok = 1, heals++, what = "heal";
            } else if (op < 82) {
                BOTH(o_it_untake(), it_untake());
                untakes++, what = "untake";
            } else if (op < 92) {   // the row titles
                for (int k = 0; k < 4 && O_IT.n > 0; k++) {
                    char t0[64], t1[64];
                    int r = pick(0, O_IT.n - 1), cap = rr() % 6 ? 64 : pick(1, 64);
                    memset(t0, 0x5a, sizeof t0), memset(t1, 0x5a, sizeof t1);
                    BOTH(o_it_title(r, t0, cap), it_title(r, t1, cap));
                    runs++;
                    if (memcmp(t0, t1, sizeof t0)) fails++, g_bad++ < 8 ? printf("  FAIL differential: title '%s' / '%s'\n", t0, t1) : 0;
                    titles++, dups += strchr(t0, '(') != NULL;
                }
                what = "title";
            } else if (op < 96) {   // ki_pick on any heal / effect / level
                for (int k = 0; k < 8; k++) {
                    int q = rr() % 3 ? pick(-1, 130) : pick(-1000, 1000), lv = rr() % 4 ? pick(-1, 4) : pick(-100000, 100000);
                    bool fx = rr() % 2;
                    int a0 = o_ki_pick(q, fx, lv), a1 = ki_pick(q, fx, lv);
                    runs++;
                    if (a0 != a1) fails++, g_bad++ < 8 ? printf("  FAIL differential: ki_pick(%d, %d, %d) %d/%d\n", q, fx, lv, a0, a1) : 0;
                    picks++;
                }
                what = "ki_pick";
            } else {   // the settings
                g_kh2item = rr() % 4 != 0, g_kh2item_hp = rr() % 3 == 0, g_it_q = rr() % 3 ? 8 : pick(-2, 40), g_boost = rr() % 2;
                g_it_drive_add = rr() % 2 ? drive_add : NULL, g_it_log = rr() % 4 == 0;
                names(rr() % 3 != 0);
                what = "settings";
            }
            same(sc, st, what);
        }
    }
    printf("  differential: %d scenarios x 300 steps: %ld scans, %ld hot reloads, %ld page presses, %ld uses, %ld motion cuts, %ld use_item frames, "
           "%ld task ends, %ld heals, %ld untakes, %ld titles (%ld with the dish id), %ld ki_pick; %d mismatches\n",
           scenarios, scans, reloads, presses, uses, cuts, takes, dones, heals, untakes, titles, dups, picks, g_bad);
    CHECK(cuts > scenarios / 4 && takes > scenarios && dones > scenarios && dups > scenarios && reloads > scenarios);
}

// ---------------------------------------------------------------- part 3
static size_t norm(const char *s, char *o, size_t cap) {   // comments -> a space, white space folded (strings kept)
    size_t n = 0;
    bool sp = false;
    for (const char *p = s; *p && n + 2 < cap;) {
        if (*p == '"' || *p == '\'') {
            char q = *p;
            if (sp && n) o[n++] = ' ';
            sp = false;
            o[n++] = *p++;
            while (*p && *p != q && n + 2 < cap) { if (*p == '\\' && p[1]) o[n++] = *p++; o[n++] = *p++; }
            if (*p) o[n++] = *p++;
            continue;
        }
        if (p[0] == '/' && p[1] == '/') { while (*p && *p != '\n') p++; sp = true; continue; }
        if (p[0] == '/' && p[1] == '*') { p += 2; while (*p && !(p[0] == '*' && p[1] == '/')) p++; if (*p) p += 2; sp = true; continue; }
        if (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') { sp = true, p++; continue; }
        if (sp && n) o[n++] = ' ';
        sp = false;
        o[n++] = *p++;
    }
    o[n] = 0;
    return n;
}
static void glue_check(void) {
    static char src[sizeof ITEMS_H + 16], g[16384];
    norm(ITEMS_H, src, sizeof src);
    int miss = 0;
    for (int i = 0; i < g_nglue; i++) {
        norm(g_glue[i], g, sizeof g);
        if (!strstr(src, g)) miss++, printf("  FAIL glue: sora_totk_items.h no longer has: %.300s\n", g);
    }
    for (size_t i = 0; i < sizeof GLUE_LINES / sizeof *GLUE_LINES; i++)
        if (!strstr(ITEMS_H, GLUE_LINES[i])) miss++, printf("  FAIL glue: sora_totk_items.h no longer has: %s\n", GLUE_LINES[i]);
    runs++, fails += miss != 0 || g_nglue != 6;
    int all = g_nglue + (int)(sizeof GLUE_LINES / sizeof *GLUE_LINES);
    printf("  glue: %d of %d glue blocks / lines found in today's sora_totk_items.h\n", all - miss, all);
}

int main(int argc, char **argv) {
    core_tests();
    differential(argc > 1 ? atoi(argv[1]) : 300);
    glue_check();
    printf("items_test: %d/%d passed\n", runs - fails, runs);
    return fails ? 1 : 0;
}
