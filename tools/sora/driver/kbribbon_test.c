// Host test of tools/sora/driver/sora_totk_kbribbon.h's pure part (s321 kbribbon: each Keyblade's own ribbon look), no game.
// DIFFERENTIAL: Legend of Kairi's own runtime/sora_kbfx.h (SORA_BOTW_SRC, only read) is compiled in the same program with
// the stand-ins its own test gives it (runtime/test/kbfx_test.c), and for every Keyblade id in its table (+ ids it has no row
// for), every fx.bin name list (the real dev fx.bin's names when it is there, LoK kbfx_test's packs, no per-Keyblade sets,
// our sets missing) and every blade / form / forced id, Tears' answer must be LoK's: the item (kbfx_item) and the ribbon's
// fx.bin id (kbfx_use(...)->trail, what kbfx_trail hands sora_fx_trail_ex). Plus KR_TAB = KBFX_TAB row for row.
// (s321 kbfx) The same for sora_totk_kbfx.h (the per-Keyblade hit sparks, hit / swing / wall sounds, shed bits): LoK's
// kbfx_name / kbse_id / kbhitse_id / kbse_hit / kbsw_motion / kbwall_id / kbwall_play / kbfx_shed vs Tears' kf_* for every key
// set, Keyblade pair, form, forced id, Anti, blade and TotK weapon in hand, over test packs and the real fx.bin + sfx.bin names
// (the sounds played, the trigger slots asked, every shed spawn's element / place / yaw compared).
// Build + run: sh tools/sora/driver/kbribbon_test.sh [out dir] [fx.bin] [sfx.bin]
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wunused-variable"
#pragma clang diagnostic ignored "-Wmissing-field-initializers"   // (LoK KBFX_TAB rows without alt / se)
typedef void *HMODULE;
#define GetModuleHandleA(x) ((HMODULE)0)
#define GetProcAddress(m, n) ((void *)0)
#include "sora_kb.h"   // (LoK's, with its compiled table: kb_sub_id, KB_SLOTS, kb_default, g_mfkb)

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; if (g_fail < 40) { printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)

// ---- LoK's stand-ins (= runtime/test/kbfx_test.c's)
static void log_(const char *f, ...) { (void)f; }
#define LOG(...) log_(__VA_ARGS__)
static struct { int kb[KB_SLOTS]; } KB;
static int g_fmots_on, g_fform, g_anti, g_mickey;
#define IN_ANTI (g_anti)
#define IN_MICKEY (g_mickey)
// (s321 kbfx) LoK sora_mickey.h mk_kbfx_name: IN_MICKEY + mk_fx_ok (g_mkfx and fx.bin's "mk_hit") -> his sparks, else NULL
static int g_mkfx_ok;
static const char *mk_kbfx_name(const char *kind) {
    if (!IN_MICKEY || !g_mkfx_ok) return NULL;
    return !strcmp(kind, "hit") ? "mk_hit" : !strcmp(kind, "hit_finish") ? "mk_hit_finish" : !strcmp(kind, "hit_guard") ? "mk_hit_guard" : NULL;
}
static const char *const *g_fx;
static int g_nfx, g_finds;
static bool sora_fx_ready(void) { return true; }
static int sora_fx_id(const char *n) { g_finds++; for (int i = 0; i < g_nfx; i++) if (!strcmp(g_fx[i], n)) return i; return -1; }
static void sora_fx_trail(const float g[3], const float t[3], bool on) { (void)g, (void)t, (void)on; }
// (s321 kbfx) recorders shared by LoK's and Tears' calls (each comparison runs one side, reads, then the other)
static uint64_t g_now_ms = 1000;
#define KBSHED_NOW_MS() (g_now_ms)
#define NSPAWN 1024
static int g_spawned, g_spawn_id[NSPAWN], g_alive_all = 1, g_fx_live;
static float g_spawn_v[NSPAWN][5];   // pos xyz, yaw, scale
static int sora_fx_spawn(int id, const float pos[3], float yaw, float scale) {
    if (g_spawned < NSPAWN) g_spawn_id[g_spawned] = id, g_spawn_v[g_spawned][0] = pos[0], g_spawn_v[g_spawned][1] = pos[1],
                            g_spawn_v[g_spawned][2] = pos[2], g_spawn_v[g_spawned][3] = yaw, g_spawn_v[g_spawned][4] = scale;
    return g_spawned++ % 32;
}
static bool sora_fx_alive(int h) { (void)h; return g_alive_all != 0; }
static int sora_fx_count(void) { return g_fx_live; }
static const char *const *g_sfx;
static const int *g_sfx_val;   // (the real pack: each name's sound id; NULL = the list index)
static int g_nsfx;
static bool g_sfx_rdy = true;
static bool sora_sfx_ready(void) { return g_sfx_rdy; }
static int sora_sfx_id(const char *n) {
    for (int i = 0; i < g_nsfx; i++) if (!strncmp(g_sfx[i], n, 31)) return g_sfx_val ? g_sfx_val[i] : i;
    return -1;
}
static int g_played = -9, g_hit_atkp = -9;
static int sora_sfx_play_at(int id, float gain, const float pos[3]) { (void)gain, (void)pos; g_played = id, g_hit_atkp = -1; return 100 + id; }
static int sora_sfx_hit(int atkp, float gain, const float pos[3]) { (void)gain, (void)pos; g_played = -2, g_hit_atkp = atkp; return 7; }
static int g_nmot, g_mot[8], g_mot_ret = 1;
static int sora_sfx_motion(int slot, float prev, float clock, const float pos[3]) {
    (void)prev, (void)clock, (void)pos;
    if (g_nmot < 8) g_mot[g_nmot] = slot;
    g_nmot++;
    return g_mot_ret ? 1 + (int)(((unsigned)slot >> 17) & 1) : 0;
}
static int g_botwsteps, g_stepgain = 100;   // (sora.c kh2steps: kbsw_motion; off here = kbsw_motion0, as in Tears)
static const char *g_step_bank;
#include "sora_kbfx.h"

// ---- Tears'
#define KBRIBBON_HOST
#include "sora_totk_kbribbon.h"
static int tears_find(const char *n) { return sora_fx_id(n); }
// (s321 kbfx) Tears' sparks / sounds / shed (sora_totk_kbfx.h) next to the same stand-ins
#define KBFX_HOST
#include "sora_totk_kbfx.h"
static int tears_spawn(const char *name, const float pos[3], float yaw, float scale) {
    int id = -1;
    for (int i = 0; i < g_nfx; i++) if (!strcmp(g_fx[i], name)) { id = i; break; }
    return sora_fx_spawn(id, pos, yaw, scale);
}
static int tears_alive(int h) { return sora_fx_alive(h); }
static int tears_count(void) { return sora_fx_count(); }
static uint64_t tears_now(void) { return g_now_ms; }

static void fresh(const char *const *fx, int n) {   // a new pack: both caches start over
    g_fx = fx, g_nfx = n;
    memset(g_kbfx_ids, 0, sizeof g_kbfx_ids), memset(g_kbfx_ids_alt, 0, sizeof g_kbfx_ids_alt);
    g_kbfx_pack = -1, g_kbown = 1, g_kbfx = 1, g_kbfx_id = 0, g_fmots_on = 0, g_fform = 0;
    memset(&KRI, 0, sizeof KRI), KRI.pack = -1;
    // (s321 kbfx) the sound / shed caches of both + every key back to LoK's default
    memset(g_kbse_sfx, 0, sizeof g_kbse_sfx), g_kbhitse_pack = -1, g_kbhitse_n = 0, memset(g_kbhitse_used, 0, sizeof g_kbhitse_used);
    g_kbsw_pack = g_kbwl_pack = -1, memset(g_kbsw_set, 0, sizeof g_kbsw_set), memset(g_kbwl_sfx, 0, sizeof g_kbwl_sfx), g_kbwl_base = -2;
    memset(g_kbsw_used, 0, sizeof g_kbsw_used), memset(g_kbwl_used, 0, sizeof g_kbwl_used), g_kbsw_last[0] = g_kbsw_last[1] = -1;
    memset(g_kbshed_live, 0, sizeof g_kbshed_live), g_kbshed_acc[0] = g_kbshed_acc[1] = 0, g_kbshed_seed = 0x2471u;
    g_kbse = 1, g_kbsecg = 0, g_kbhitse = 1, g_kbswingse = 1, g_kbwallse = 1, g_kbshed = 1, g_kbshed_rate = 16, g_kbswlog = 0, g_kbfx_blade = 0;
    g_anti = g_mickey = g_mkfx_ok = 0;
    kf_fresh();
    KF.on = true, KF.kbse = 1, KF.kbsecg = 0, KF.hitse = 1, KF.swingse = 1, KF.wallse = 1, KF.shed = 1, KF.shedrate = 16, KF.swlog = 0;
    KF.blade = 0, KF.force = 0, KF.form = -1, KF.anti = KF.botw = KF.mickey = KF.mkfx = false, KF.ready = true;
    KF.find = tears_find, KF.spawn = tears_spawn, KF.alive = tears_alive, KF.count = tears_count, KF.now_ms = tears_now;
}
static int lok_trail(int item) { const KbfxIds *d = kbfx_use(kbfx_row(item), NULL); return d ? d->trail : -99; }

// the real pack's element names (the SKFX header + its element table only: 690 x 64 bytes)
static char **real_names(const char *path, int *n) {
    FILE *f = fopen(path, "rb");
    uint32_t h[16];
    if (!f || fread(h, 4, 16, f) != 16 || memcmp(h, "SKFX", 4) || h[1] != 1 || !h[3] || h[3] > 100000) { if (f) fclose(f); return NULL; }
    char **v = calloc(h[3], sizeof *v);
    if (fseek(f, (long)h[9], SEEK_SET)) { fclose(f); return NULL; }
    for (uint32_t i = 0; i < h[3]; i++) {
        unsigned char e[64];
        if (fread(e, 1, 64, f) != 64) { fclose(f); return NULL; }
        v[i] = calloc(33, 1), memcpy(v[i], e, 32);
    }
    fclose(f);
    *n = (int)h[3];
    return v;
}

static int g_ids[KR_N + 8], g_nids;
static void one_pack(const char *what, const char *const *fx, int n) {
    int before = g_fail;
    // the ribbon of every item id
    for (int pass = 0; pass < 2; pass++) {   // (pass 1: the caches filled)
        fresh(fx, n);
        for (int k = 0; k < g_nids; k++) {
            int id = g_ids[(k * 7 + pass * 3) % g_nids];   // (a different order per pass: the caches must not matter)
            int lok = lok_trail(id), row = -2;
            const char *set = NULL;
            int tears = kr_trail(id, tears_find, true, &set, &row);
            CHECK(tears == lok, "%s: item 0x%x: Tears ribbon %d (set \"%s\"), LoK %d", what, id, tears, set ? set : "?", lok);
            CHECK(row == kbfx_row(id), "%s: item 0x%x row %d vs LoK %d", what, id, row, kbfx_row(id));
            const char *ls = "";
            kbfx_use(kbfx_row(id), &ls);
            CHECK(set && !strcmp(set, kbfx_row(id) < 0 ? "" : ls), "%s: item 0x%x set \"%s\" vs LoK \"%s\"", what, id, set ? set : "?", ls);
        }
    }
    // the item per blade: every equipped pair (main / Valor / Master / Final slots), base + each form, forced or not
    fresh(fx, n);
    int forms[] = {-1, 0, 1, 2, 3, 4, 5};
    int ks[] = {0x29, 0x1e0, 0x2b, 0x7e01, 0x7e04, 0x220};
    for (int a = 0; a < 6; a++)
        for (int b = 0; b < 6; b++)
            for (int m = 0; m < 3; m++)
                for (int fi = 0; fi < 7; fi++)
                    for (int force = 0; force < 2; force++) {
                        kb_default(KB.kb);
                        KB.kb[KB_MAIN] = ks[a], KB.kb[KB_VALOR] = ks[b];
                        KB.kb[KB_MASTER] = m == 0 ? 0 : ks[(a + b + m) % 6], KB.kb[KB_FINAL] = m == 2 ? ks[(a + 2 * b) % 6] : 0;
                        g_fmots_on = forms[fi] >= 0, g_fform = forms[fi] < 0 ? 0 : forms[fi];
                        g_kbfx_id = force ? 0x2a : 0;
                        g_mfkb = (a + fi) & 1 ? 1 : 0;
                        for (int bl = 0; bl < 2; bl++) {
                            int lok = kbfx_item(bl), tears = kr_item(bl, KB.kb, forms[fi], g_kbfx_id);
                            CHECK(tears == lok, "%s: blade %d form %d force %d mfkb %d: item 0x%x vs LoK 0x%x", what, bl, forms[fi], force, g_mfkb, tears, lok);
                            CHECK(kr_trail(tears, tears_find, true, NULL, NULL) == lok_trail(lok), "%s: blade %d ribbon", what, bl);
                        }
                    }
    g_mfkb = 1, g_kbfx_id = 0;
    printf("  pack %-34s %s\n", what, g_fail == before ? "same as LoK" : "DIFFERS");
}


// ================================================================== (s321 kbfx) sparks / sounds / shed, LoK vs Tears
// One state on both sides: LoK's globals (KB.kb, g_fmots_on / g_fform, g_kbfx_id, g_kbfx_blade, IN_ANTI, the botw argument,
// its live keys) and Tears' KF fields. Each call runs LoK first, reads the recorders, then Tears, and compares.
typedef struct { int kbfx, kbse, kbsecg, hitse, swingse, wallse, shed, rate; } Keys;
static void set_keys(const Keys *k) {
    g_kbfx = k->kbfx, g_kbse = k->kbse, g_kbsecg = k->kbsecg, g_kbhitse = k->hitse, g_kbswingse = k->swingse, g_kbwallse = k->wallse;
    g_kbshed = k->shed, g_kbshed_rate = k->rate;
    KF.on = k->kbfx != 0, KF.kbse = k->kbse, KF.kbsecg = k->kbsecg, KF.hitse = k->hitse, KF.swingse = k->swingse, KF.wallse = k->wallse;
    KF.shed = k->shed, KF.shedrate = k->rate;
}
static void set_state(const int kb[KB_SLOTS], int form, int force, bool anti, int blade) {
    memcpy(KB.kb, kb, sizeof KB.kb), memcpy(KF.kb, kb, sizeof KF.kb);
    g_fmots_on = form >= 0, g_fform = form < 0 ? 0 : form, KF.form = form;
    g_kbfx_id = force, KF.force = force;
    g_anti = anti, KF.anti = anti;
    g_kbfx_blade = blade, KF.blade = blade;
    g_mickey = g_mkfx_ok = 0, KF.mickey = KF.mkfx = false;
}
// (s321 kbfx) Mickey's body out (LoK IN_MICKEY; Tears MK.body), his sparks in fx.bin + TOTK_SORA_MKFX on or not
static void set_mickey(bool fx) { g_mickey = 1, g_mkfx_ok = fx, KF.mickey = true, KF.mkfx = fx; }
static const Keys KEYS[] = {
    {1, 1, 0, 1, 1, 1, 1, 16},   // LoK's defaults
    {0, 1, 0, 1, 1, 1, 1, 16},   // kbfx 0
    {1, 0, 1, 0, 0, 0, 0, 0},    // kbse 0, kbsecg 1, kbhitse 0, kbswingse 0, kbwallse 0, kbshed 0
    {1, 1, 1, 1, 0, 1, 1, 60},   // kbsecg 1, kbswingse 0
    {1, 1, 0, 0, 1, 0, 1, 100},  // kbhitse 0, kbwallse 0, a rate over 60
};
#define NKEYS ((int)(sizeof KEYS / sizeof *KEYS))
static const char *const KINDS[] = {"hit", "hit_finish", "hit_guard", "beam"};
static int g_atkps[32], g_natkp;

static void kbfx_state_checks(const char *what, int ki, bool botw) {
    char ctx[200];
    snprintf(ctx, sizeof ctx, "%s keys %d main 0x%x valor 0x%x form %d force 0x%x anti %d mickey %d/%d blade %d botw %d", what, ki,
             KB.kb[KB_MAIN], KB.kb[KB_VALOR], KF.form, KF.force, KF.anti, KF.mickey, KF.mkfx, KF.blade, botw);
    for (int i = 0; i < 4; i++) {
        const char *l = kbfx_name(KINDS[i]), *t = kf_name(KINDS[i]);
        CHECK(!strcmp(l, t), "%s: spark %s: Tears \"%s\" LoK \"%s\"", ctx, KINDS[i], t, l);
    }
    CHECK(kbse_id() == kf_se_id(), "%s: kbse_id", ctx);
    float p[3] = {1, 2, 3};
    for (int a = 0; a < g_natkp; a++) {
        int at = g_atkps[a];
        CHECK(kbhitse_id(at) == kf_hitse_id(at), "%s: kbhitse_id(%d)", ctx, at);
        g_played = g_hit_atkp = -9;
        int lr = kbse_hit(at, 1, p), lp = g_played, la = g_hit_atkp;
        g_played = g_hit_atkp = -9;
        int tr = kf_hit_sound(at, 1, p);
        CHECK(lr == tr && lp == g_played && la == g_hit_atkp, "%s: hit sound atkp %d: Tears %d (%d, atkp %d) LoK %d (%d, atkp %d)", ctx, at, tr,
              g_played, g_hit_atkp, lr, lp, la);
    }
    static const int SLOTS[] = {-1, 0, 604, 612, 700, 0xffff, 0x10000, KBSW_ALT + 3};
    for (int i = 0; i < (int)(sizeof SLOTS / sizeof *SLOTS); i++) {
        for (int ret = 0; ret < 2; ret++) {
            g_mot_ret = ret;
            g_nmot = 0;
            int lr = kbsw_motion(SLOTS[i], 1, 2, NULL, botw), ln = g_nmot, lm[8], ll[2] = {g_kbsw_last[0], g_kbsw_last[1]};
            memcpy(lm, g_mot, sizeof lm);
            g_nmot = 0, KF.botw = botw;
            int tr = kf_motion(SLOTS[i], 1, 2, NULL);
            bool same = lr == tr && ln == g_nmot && ll[0] == KF.sw_last[0] && ll[1] == KF.sw_last[1];
            for (int k = 0; k < ln && k < 8 && same; k++) same = lm[k] == g_mot[k];
            CHECK(same, "%s: whoosh slot %d (ret %d): Tears %d sounds, %d slots (0x%x 0x%x 0x%x) LoK %d, %d slots (0x%x 0x%x 0x%x)", ctx,
                  SLOTS[i], ret, tr, g_nmot, g_mot[0], g_mot[1], g_mot[2], lr, ln, lm[0], lm[1], lm[2]);
        }
        g_mot_ret = 1;
    }
    CHECK(kbwall_id(botw) == kf_wall_id(botw), "%s: kbwall_id", ctx);
    g_played = g_hit_atkp = -9;
    int lr = kbwall_play(127, p, botw), lp = g_played, la = g_hit_atkp;
    g_played = g_hit_atkp = -9;
    int tr = kf_wall_play(127, p, botw);
    CHECK(lr == tr && lp == g_played && la == g_hit_atkp, "%s: wall clank: Tears %d (%d) LoK %d (%d)", ctx, tr, g_played, lr, lp);
    // (s321 kbfx) the shed's gates (Anti / Mickey / keys): a fresh accumulator each side, one frame, the same drops
    {
        float g[3] = {0, 1, 0}, t[3] = {0.3f, 1.8f, 0};
        g_kbshed_acc[0] = g_kbshed_acc[1] = 0, KF.shed_acc[0] = KF.shed_acc[1] = 0, g_kbshed_seed = KF.seed = 0x2471u;
        memset(g_kbshed_live, 0, sizeof g_kbshed_live), memset(KF.shed_live, 0, sizeof KF.shed_live);
        int ls = kbfx_shed(KF.blade, g, t, true, 0.01f, 9), ts = kf_shed(KF.blade, g, t, true, 0.01f, 9);
        CHECK(ls == ts, "%s: shed gate: Tears %d LoK %d", ctx, ts, ls);
    }
}

static void one_kbfx(const char *what, const char *const *fx, int nfx, const char *const *sfx, const int *sval, int nsfx) {
    int before = g_fail, n0 = g_n;
    fresh(fx, nfx);
    g_sfx = sfx, g_sfx_val = sval, g_nsfx = nsfx;
    static const int ks[] = {0x29, 0x2b, 0x1ea, 0x1f3, 0x7e01, 0x7e02, 0x7e03, 0x7e04, 0x220, 0x50};
    int forms[] = {-1, 0, 1, 2, 3, 4, 5};
    for (int ki = 0; ki < NKEYS; ki++) {
        set_keys(&KEYS[ki]);
        for (int a = 0; a < 10; a++)
            for (int b = 0; b < 10; b += 3)
                for (int fi = 0; fi < 7; fi++)
                    for (int x = 0; x < 9; x++) {   // force / anti / blade / botw / Mickey (6: his sparks, 7: no mk_hit, blade 1, 8: his sparks, blade 1) mixes
                        int kb[KB_SLOTS];
                        kb_default(kb);
                        kb[KB_MAIN] = ks[a], kb[KB_VALOR] = ks[b], kb[KB_MASTER] = ks[(a + b + 1) % 10], kb[KB_FINAL] = ks[(a + 2 * b + 3) % 10];
                        g_mfkb = (a + fi + x) & 1;
                        int force = x == 5 ? 0x7e03 : x == 4 ? 0x1ea : 0;
                        set_state(kb, forms[fi], force, x == 3, x == 8 ? 1 : x & 1);
                        if (x >= 6) set_mickey(x != 7);
                        kbfx_state_checks(what, ki, x == 2 || x == 5);
                    }
    }
    g_mfkb = 1;
    printf("  sparks / sounds %-38s %s (%d checks)\n", what, g_fail == before ? "same as LoK" : "DIFFERS", g_n - n0);
}

// the shed: one scripted run of frames per side, the drops + every spawn (element id, place, yaw, scale) compared
typedef struct { int ret[400]; int n, ids[NSPAWN]; float v[NSPAWN][5]; } ShedRun;
static void shed_run(bool tears, int item0, int item1, int form, ShedRun *out) {
    g_spawned = 0, g_now_ms = 5000, g_alive_all = 1, g_fx_live = 0;
    memset(g_kbshed_live, 0, sizeof g_kbshed_live), g_kbshed_acc[0] = g_kbshed_acc[1] = 0, g_kbshed_seed = 0x2471u;
    memset(KF.shed_live, 0, sizeof KF.shed_live), KF.shed_acc[0] = KF.shed_acc[1] = 0, KF.seed = 0x2471u;
    int kb[KB_SLOTS];
    kb_default(kb);
    kb[KB_MAIN] = item0, kb[KB_VALOR] = item1, kb[KB_MASTER] = item1, kb[KB_FINAL] = item1;
    set_state(kb, form, 0, false, 0);
    static const float KH[] = {1, 2, 0.5f, 0, 9, 1.4f, 4, 0.25f, 3};
    for (int f = 0; f < 200; f++) {
        float kh = KH[f % 9];
        bool on = (f >= 10 && f < 60) || (f >= 90 && f < 150) || (f >= 170 && f < 190);
        g_alive_all = (f / 37) % 3 != 1;
        g_fx_live = f >= 120 && f < 135 ? 25 : f >= 60 && f < 80 ? 20 : 3;
        g_now_ms += (uint64_t)(kh * 16.67f);
        for (int b = 0; b < 2; b++) {
            float grip[3] = {(float)f * 0.01f, 1.0f + (float)b, -2.0f}, tip[3] = {grip[0] + 0.3f, grip[1] + 0.8f, grip[2] + 0.1f * (float)(f % 5)};
            out->ret[f * 2 + b] = tears ? kf_shed(b, grip, tip, on, 0.01f, kh) : kbfx_shed(b, grip, tip, on, 0.01f, kh);
        }
    }
    out->n = g_spawned;
    memcpy(out->ids, g_spawn_id, sizeof out->ids), memcpy(out->v, g_spawn_v, sizeof out->v);
}
static int one_shed(const char *what, const char *const *fx, int nfx) {
    int before = g_fail, n0 = g_n, drops = 0;
    static ShedRun L, T;
    static const int items[][2] = {{0x7e03, 0x7e04}, {0x7e04, 0x7e03}, {0x7e01, 0x7e03}, {0x29, 0x7e04}, {0x2b, 0x1ea}, {0x7e03, 0x7e03}};
    static const int forms[] = {-1, 0, 3, 4};
    for (int ki = 0; ki < NKEYS; ki++)
        for (int i = 0; i < 6; i++)
            for (int fi = 0; fi < 4; fi++) {
                fresh(fx, nfx);
                set_keys(&KEYS[ki]);
                shed_run(false, items[i][0], items[i][1], forms[fi], &L);
                shed_run(true, items[i][0], items[i][1], forms[fi], &T);
                bool same = L.n == T.n && !memcmp(L.ret, T.ret, sizeof L.ret);
                for (int k = 0; k < L.n && k < NSPAWN && same; k++) same = L.ids[k] == T.ids[k] && !memcmp(L.v[k], T.v[k], sizeof L.v[k]);
                CHECK(same, "%s: shed keys %d items 0x%x / 0x%x form %d: Tears %d spawns, LoK %d", what, ki, items[i][0], items[i][1], forms[fi],
                      T.n, L.n);
                drops += L.n;
            }
    printf("  shed %-49s %s (%d checks, %d bits dropped in LoK's runs)\n", what, g_fail == before ? "same as LoK" : "DIFFERS", g_n - n0, drops);
    return drops;
}

// the real sfx.bin's names (SKSF v1: the header + its name table only) and their sound ids
static char **real_sfx(const char *path, int **val, int *n) {
    FILE *f = fopen(path, "rb");
    uint32_t h[12];
    if (!f || fread(h, 4, 12, f) != 12 || memcmp(h, "SKSF", 4) || h[1] != 1) { if (f) fclose(f); return NULL; }
    uint32_t ns = h[2], nt = h[3], nts = h[4], nv = h[5], nc = h[6], nn = h[7];
    long off = 48 + (long)ns * 72 + (long)nt * 28 + (long)nts * 4 + (long)nv * 16 + (long)nc * 8;
    if (nn > 100000 || fseek(f, off, SEEK_SET)) { fclose(f); return NULL; }
    char **v = calloc(nn, sizeof *v);
    *val = calloc(nn, sizeof **val);
    for (uint32_t i = 0; i < nn; i++) {
        unsigned char e[36];
        if (fread(e, 1, 36, f) != 36) { fclose(f); return NULL; }
        v[i] = calloc(33, 1), memcpy(v[i], e, 32), memcpy(&(*val)[i], e + 32, 4);
    }
    fclose(f);
    *n = (int)nn;
    return v;
}

static void kbfx_main(char **rn, int nr, const char *sfx_path) {
    // atkp rows: LoK kbfx_test's + out of range + the real pack's own (every distinct atkp its kbh names carry, a few)
    static const int base[] = {-1, 0, 126, 127, 130, 131, 999, 1857, 0x10000, 0x7fffffff};
    g_natkp = 0;
    for (int i = 0; i < 10; i++) g_atkps[g_natkp++] = base[i];
    // test packs (LoK kbfx_test's names + the s247 / s249 rows)
    static const char *const FX[] = {"hit", "hit_finish", "hit_guard", "kb00_trail", "kb20_hit", "kb20_hit_finish", "kb20_hit_guard", "kb20_trail",
                                     "kbm0_hit", "kbm0_hit_finish", "kbm0_trail", "kb90_hit", "kb90_trail", "kbs1_hit", "kbs1_hit_finish",
                                     "kbs1_hit_guard", "kbs1_trail", "kbp1_hit", "kbp1_hit_finish", "kbp1_trail", "kbp1_shed_0", "kbp1_shed_2",
                                     "kbc1_hit", "kbc1_shed_1", "kbb0_hit", "kbb0_hit_guard"};
    static const char *const SFX[] = {"kbs1_hit", "kbg1_hit", "kbp1_hit", "kbc1_hit", "kbhitse_v1", "kbh20_126", "kbh20_127", "kbhn0_126",
                                      "kbhn0_1857", "kbhy0_126", "kbhm0_131", "kbswingse_v1", "kbsw20", "kbswm0", "kbswb0", "kbwallse_v1",
                                      "kbwl20", "kbwlb0", "wall_hit"};
    static const char *const SFX_OLD[] = {"kbs1_hit", "kbg1_hit", "wall_hit"};
    int nfx = (int)(sizeof FX / sizeof *FX), nsfx = (int)(sizeof SFX / sizeof *SFX);
    one_kbfx("test packs", FX, nfx, SFX, NULL, nsfx);
    one_kbfx("old sfx.bin (no markers)", FX, nfx, SFX_OLD, NULL, 3);
    one_kbfx("no sfx.bin names", FX, nfx, NULL, NULL, 0);
    one_kbfx("fx.bin without sets", (const char *const[]){"hit", "hit_finish", "hit_guard"}, 3, SFX, NULL, nsfx);
    g_sfx_rdy = false;
    one_kbfx("sfx.bin not loaded yet", FX, nfx, SFX, NULL, nsfx);
    g_sfx_rdy = true;
    int sheds = one_shed("test fx.bin", FX, nfx);
    CHECK(sheds > 0, "the test pack's shed runs dropped bits (%d)", sheds);
    one_shed("fx.bin without sets", (const char *const[]){"hit", "kb00_trail"}, 2);
    // the real packs
    int *sv = NULL, ns = 0;
    char **sn = sfx_path ? real_sfx(sfx_path, &sv, &ns) : NULL;
    if (sn) {
        for (int i = 0; i < ns && g_natkp < 32; i++)   // (the real atkp rows of Oathkeeper's bank, kbh10_<atkp>)
            if (!strncmp(sn[i], "kbh10_", 6)) g_atkps[g_natkp++] = atoi(sn[i] + 6);
        if (rn) {
            one_kbfx("the real fx.bin + sfx.bin", (const char *const *)rn, nr, (const char *const *)sn, sv, ns);
            sheds = one_shed("the real fx.bin", (const char *const *)rn, nr);
            CHECK(sheds > 0, "the real pack's shed runs dropped bits (%d)", sheds);
            // the real packs: every KH2 Keyblade has its own sparks + hit sounds + whooshes, ours their own sparks + sound
            fresh((const char *const *)rn, nr);
            g_sfx = (const char *const *)sn, g_sfx_val = sv, g_nsfx = ns;
            int own_hit = 0, own_se = 0, own_sw = 0, own_shed = 0, nkk = 0;   // (s324: nkk = rows on the Kingdom Key's set "")
            for (int r = 0; r < KR_N; r++) nkk += !KR_TAB[r].set[0];
            for (int r = 2; r < KR_N; r++) {
                if (!KR_TAB[r].set[0]) continue;   // (s324 bustertears: the Buster Sword = the Kingdom Key's set, as rows 0 / 1)
                int kb[KB_SLOTS];
                kb_default(kb);
                kb[KB_MAIN] = KR_TAB[r].id;
                set_state(kb, -1, 0, false, 0);
                char want[32];
                snprintf(want, sizeof want, "kb%s_hit", KR_TAB[r].set);
                own_hit += !strcmp(kf_name("hit"), want);
                own_se += kf_se_id() >= 0 || kf_hitse_id(g_atkps[10] > 0 ? g_atkps[10] : 126) >= 0;
                int hs = kf_sw_hand_slot(0, 604, false, NULL);
                own_sw += hs != KF_SW_ALT + (1 << 16) + 604;
                const KrIds *d = kf_use(r, NULL);
                own_shed += d && d->nshed > 0;
            }
            printf("  real packs: %d of %d Keyblade rows their own hit spark, %d own hit sound (Calamity's Gaze: KH2's hit, kbsecg 0), %d own whooshes, %d shed\n",
                   own_hit, KR_N - nkk, own_se, own_sw, own_shed);
            CHECK(nkk == 3, "rows on the Kingdom Key's set: %d (0x029, 0x051, the Buster Sword 0x7e05)", nkk);
            CHECK(own_hit == KR_N - nkk, "real packs: own sparks %d", own_hit);
            CHECK(own_se == KR_N - nkk - 1, "real packs: own hit sounds %d", own_se);
            CHECK(own_sw == 28, "real packs: own whooshes %d (the 28 KH2 sets)", own_sw);
            CHECK(own_shed == 2, "real packs: shed sets %d (p1, c1)", own_shed);
        }
    } else printf("  (no real sfx.bin at %s: skipped)\n", sfx_path ? sfx_path : "-");
    // the Tears glue's defaults
    CHECK(KF_DEFAULT == 0 || KF_DEFAULT == 1, "KF_DEFAULT %d", KF_DEFAULT);
    CHECK(KF_SW_ALT == KBSW_ALT && KF_SHED_CAP == KBSHED_CAP && KF_SHED_FREE == KBSHED_FREE && KF_SHED_LIFE_MS == KBSHED_LIFE_MS &&
              KR_SHED_VAR == KBSHED_VAR && !strcmp(KF_HITSE_MARK, KBHITSE_MARK) && !strcmp(KF_SW_MARK, KBSW_MARK) && !strcmp(KF_WL_MARK, KBWL_MARK),
          "constants = LoK's");
    for (int r = 0; r < KR_N; r++) {
        const char *a = kf_se(r), *b = KBFX_TAB[r].se;
        CHECK((!a && !b) || (a && b && !strcmp(a, b)), "row %d: own hit sound %s vs LoK %s", r, a ? a : "-", b ? b : "-");
    }
}

int main(int argc, char **argv) {
    // ---- the table = LoK's KBFX_TAB, row for row
    CHECK(KR_N == KBFX_N, "rows %d vs LoK %d", KR_N, KBFX_N);
    for (int i = 0; i < KR_N && i < KBFX_N; i++)
        CHECK(KR_TAB[i].id == KBFX_TAB[i].id && !strcmp(KR_TAB[i].set, KBFX_TAB[i].set) && !strcmp(KR_TAB[i].alt, KBFX_TAB[i].alt),
              "row %d: 0x%x \"%s\" \"%s\" vs LoK 0x%x \"%s\" \"%s\"", i, KR_TAB[i].id, KR_TAB[i].set, KR_TAB[i].alt, KBFX_TAB[i].id,
              KBFX_TAB[i].set, KBFX_TAB[i].alt);
    for (int i = 0; i < KR_N; i++) g_ids[g_nids++] = KR_TAB[i].id;
    int extra[] = {0, 0x50, 0x52, 0x7e00, 0x7e06, 0xffff};   // (no row: the Kingdom Key's; s324: 0x7e05 = the Buster Sword row now)
    for (int i = 0; i < 6; i++) g_ids[g_nids++] = extra[i];

    // ---- packs (LoK kbfx_test.c's + variants)
    static const char *const FX_NEW[] = {"hit", "hit_finish", "hit_guard", "kb00_trail", "kb20_hit", "kb20_hit_finish", "kb20_hit_guard",
                                         "kb20_trail", "kbm0_hit", "kbm0_hit_finish", "kbm0_hit_guard", "kbm0_trail", "kb90_hit",
                                         "kb90_hit_finish", "kb90_hit_guard", "kb90_trail", "kbs1_hit", "kbs1_hit_finish", "kbs1_hit_guard",
                                         "kbs1_trail", "kbg1_hit", "kbg1_hit_finish", "kbg1_hit_guard", "kbg1_trail", "kbs1_beam", "kbs1_beam_hit"};
    static const char *const FX_OLD[] = {"hit", "hit_finish", "hit_guard", "kb00_trail", "kb20_hit", "kb20_hit_finish", "kb20_hit_guard",
                                         "kb20_trail", "kbm0_hit", "kbm0_hit_finish", "kbm0_hit_guard", "kbm0_trail", "kb90_hit",
                                         "kb90_hit_finish", "kb90_hit_guard", "kb90_trail"};
    static const char *const FX_S89[] = {"hit", "hit_finish", "hit_guard"};
    static const char *const FX_TRAILS_NO_KK[] = {"kb10_trail", "kb20_trail", "kbs1_hit", "kbs1_trail"};   // (no kb00_trail: no sets)
    static const char *const FX_OWN_TRAIL_NO_HIT[] = {"kb00_trail", "kbs1_trail", "kbm0_trail", "kbc1_hit", "kbc1_trail"};
    one_pack("LoK kbfx_test FX_NEW", FX_NEW, (int)(sizeof FX_NEW / sizeof *FX_NEW));
    one_pack("LoK kbfx_test FX_OLD", FX_OLD, (int)(sizeof FX_OLD / sizeof *FX_OLD));
    one_pack("LoK kbfx_test FX_S89 (no sets)", FX_S89, 3);
    one_pack("sets without kb00_trail", FX_TRAILS_NO_KK, 4);
    one_pack("own trail, no own hit", FX_OWN_TRAIL_NO_HIT, 5);
    one_pack("empty", NULL, 0);

    // ---- the real pack: every Keyblade has its own ribbon (no placeholder), all different
    const char *path = argc > 1 ? argv[1] : "D:/SoraBotW/data/fx/fx.bin";
    int nr = 0;
    char **rn = real_names(path, &nr);
    if (rn) {
        one_pack("the real fx.bin", (const char *const *)rn, nr);
        fresh((const char *const *)rn, nr);
        int seen[KR_N];
        for (int i = 0; i < KR_N; i++) {
            const char *set = "";
            seen[i] = kr_trail(KR_TAB[i].id, tears_find, true, &set, NULL);
            CHECK(seen[i] >= 0 && !strcmp(set, KR_TAB[i].set), "real pack: %s (0x%x) has its own ribbon (%d, set \"%s\")", kb_name(KR_TAB[i].id),
                  KR_TAB[i].id, seen[i], set);
            if (i >= 2 && KR_TAB[i].set[0])   // (rows 0 / 1 are both the Kingdom Key; s324: the Buster Sword row too, set "")
                for (int j = 1; j < i; j++) CHECK(seen[i] != seen[j], "real pack: rows %d and %d share ribbon %d", i, j, seen[i]);
            if (!KR_TAB[i].set[0]) CHECK(seen[i] == seen[0], "real pack: row %d (0x%x, set \"\") = the Kingdom Key's ribbon", i, KR_TAB[i].id);
        }
        printf("  real pack %s: %d elements, all %d Keyblade rows their own kb<set>_trail\n", path, nr, KR_N);
    } else printf("  (no real pack at %s: skipped)\n", path);

    // ---- not loaded yet: ask later, nothing cached
    fresh(FX_NEW, (int)(sizeof FX_NEW / sizeof *FX_NEW));
    CHECK(kr_trail(0x2b, tears_find, false, NULL, NULL) == KR_LATER && KRI.pack == -1, "not ready: KR_LATER, pack not asked");
    CHECK(kr_trail(0x2b, tears_find, true, NULL, NULL) == 7, "then ready: Oblivion's kb20_trail");
    // ---- the cache: a second ask does not search fx.bin again
    // (s321 kbfx: kr_ids now also asks the finisher / guard / shed names, LoK kbfx_ids_set: the first asks of a row search, no later one)
    kr_trail(0x7e01, tears_find, true, NULL, NULL);
    g_finds = 0;
    for (int i = 0; i < 100; i++) kr_trail(0x2b, tears_find, true, NULL, NULL), kr_trail(0x7e01, tears_find, true, NULL, NULL);
    CHECK(g_finds == 0, "cached: %d fx.bin searches for 200 asks", g_finds);
    // ---- the defaults
    CHECK(KR_DEFAULT == 0 || KR_DEFAULT == 1, "KR_DEFAULT %d", KR_DEFAULT);

    // ---- (s321 kbfx) the sparks / sounds / shed (sora_totk_kbfx.h) vs LoK's
    kbfx_main(rn, nr, argc > 2 ? argv[2] : "D:/SoraBotW/data/sfx/sfx.bin");

    printf("kbribbon_test: %d checks, %d failed (KR_DEFAULT %d, KF_DEFAULT %d)\n", g_n, g_fail, KR_DEFAULT, KF_DEFAULT);
    return g_fail != 0;
}
