// Sora in TotK (Tears of the Keyblade), s323 worldobj (gap audit rows F1-F4): the Keyblade, Blizzard, Fire and Thunder on
// TotK's world objects, Legend of Kairi's rules exactly. Included once by sora_totk.c after sora_totk_seek.h (it uses the
// combo's A + SoraTotkHit, the hits' sweep + Str, the magic's spell spots and the seek's list hook). Game thread only.
// Research: D:/SoraBotW/recon/s323/S323_HELPER_WORLDRECON.md; report D:/SoraBotW/recon/s323/S323_HELPER_WORLDOBJ.md.
//
// Ported from Sora in BotW, D:/SoraBotW/src/sw-a41 runtime/sora.c (same names where the code is the same):
//   F1 breakables  brk_strike / brk_blade / brk_spell / brk_burns (:1045-1159): n = ceil(max life x min(1, rate x k)) taken
//                  off the life, rate by Sora's attack: swing = SmallWeapon, finisher = max(SmallWeapon, LargeWeapon),
//                  Blizzard = Arrow, Fire = 100 when the name holds one of LoK's burn words, Thunder = 100 when the object
//                  takes lightning (BotW LightningAffect = TotK's "Lightning" rate > 0); rate 0 = nothing. A box = a
//                  cylinder r 0.45 / h 1.0 m at its feet for the blade; a spell's own area (LoK's brk_spell cylinders).
//   F2 trees       world_blade (:1625-1720): one blade hit = Sora's KH2 Str x the window's power / 100 (x treek %, a
//                  finisher x treefin %) off the tree's life; the last hit fells it away from Sora. logchop (:1640-1760):
//                  a felled trunk (settled 1.5 s) is chopped into wood by one hit anywhere along its 8 m axis (r 1 m).
//                  (s324 worldobj2 VERIFIED live: one swing takes the trunk's 12 life, TotK removes it and spawns its own
//                  Obj_FireWoodBundle.) (s324 t013) LoK's logchop_at (:1802, called by repel_try :1559): a wall-repel
//                  contact within the trunk's r + 0.4 m of a settled trunk's axis (along within 8 m) = a chop, no repel:
//                  wo_logchop_at below, called by sora_totk_repel.h; key TOTK_SORA_LOGCHOP_AT (with TOTK_SORA_LOGCHOP).
//                  (s324 t013, LoK s128 wpn: sw-a41 sora.c:1722 + :1733 + :1771) with Link's TotK weapon in Sora's hand the
//                  tree's Str is the weapon's Attack (LoK g_wpn_cur.def->power + atk_up; Tears GS.wpn.value, the Attack
//                  the enemy hits use, fused + up included), and each landed tree hit / log chop wears it 1 (LoK
//                  wpn_wear(1); Tears g_gr_hits, worn by sora_totk_gear.h gear_hand as an enemy hit is). Key TOTK_SORA_WO_WPN.
//   F3 barrels     sora_bbomb.h: ONE Keyblade hit, Fire (each wave) or Thunder takes an explosive barrel's whole life and
//                  the game explodes it; Blizzard does not. Cylinder r 0.5 / h 1.0 m. (s324 worldobj2: through TotK's
//                  damage path, see wo_barrel; no barrel near any test save: not run live.)
//   F4 switches    swh_blade (:1113-1149): a blade hit on a hit switch (r 0.8 / h 3.0 m) = one attack on it, once per
//                  swing window; the switch's own AI flips it. Blade only (LoK: no spell flips one).
// The TotK side: which actor is which kind + its life and rates = the installer's table (tools/sora/installer/worldobj.py,
// the player's own romfs -> sora-data/world/totk_worldobj.txt, "TKWO 1"); the objects near Link = the exe's
// sora_totk_objects (runtime/sora_world_win.c, one pool walk an update while a window or a spell needs it). A breakable's
// and a barrel's life is written down with sora_totk_damage (VERIFIED on enemies s319; on objects: this job's probe);
// trees, trunks, signboards (TotK's rule NullifyDamageOutsideSettings: only Sharp + Sweep low hits, TreeCut, bombs hurt
// them) and hit switches take a queued hit through TotK's own damage path, sora_totk_hit2 (runtime/sora_hit_win.c) with
// the DamageAttributes a sword cut carries (Sharp | Sweep | TreeCut), so TotK fells / chops / flips them itself.
// No LoK answer (left out, questions in the report): Ultrahand building parts, TotK's timed barrel, arrow targets, levers.
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_; defaults below, ON after their live PASS):
//   TOTK_SORA_BRK=0|1 (F1), TOTK_SORA_TREE=0|1 (F2 trees), TOTK_SORA_LOGCHOP=0|1 (F2 trunks), TOTK_SORA_BARREL=0|1 (F3),
//   TOTK_SORA_SWHIT=0|1 (F4); off = no list, no call, exactly the driver before it. (s324 worldobj2: LOGCHOP ON after its
//   live PASS; BARREL / SWHIT stay 0: no barrel or hit switch is loaded near any test save.)
//   TOTK_SORA_WO_WAKE=0|1 (s324 wake): before each hit / life write on a world object, sora_totk_wake (TotK's own
//   "clear sleep reasons" main+0x1b4884 on a sleeping, state 5, object; D:/SoraBotW/recon/s324/S324_HELPER_WAKE.md);
//   0 = no call, exactly the driver before it.
//   TOTK_SORA_LOGCHOP_AT=0|1 (s324 t013, LoK logchop_at): the wall repel's blade contact near a settled trunk = a chop and
//   no repel (default WO_LOGCHOP_AT_DEFAULT; needs TOTK_SORA_LOGCHOP; 0 = the repel exactly as before).
//   TOTK_SORA_BRK_HIT2=0|1 (s324 t013b): a breakable without TotK's nullify rule (pots, crates, ore, barrels) takes LoK's
//   n through TotK's own damage path (sora_totk_hit2, wo_brk_hit_dmg) instead of the bare life write (default
//   WO_BRK_HIT2_DEFAULT; 0 = exactly the driver before it).
//   TOTK_SORA_WO_WPN=0|1 (s324 t013, LoK s128 wpn): Link's weapon in Sora's hand = the tree's Str is its Attack + each
//   tree hit / log chop wears it 1 (default WO_WPN_DEFAULT; 0 = exactly the driver before it: Sora's KH2 Str, no wear).
//   TOTK_SORA_BRKK=<pct> (LoK brkk: k, 100), TOTK_SORA_BRKLTN=0 (LoK brkltn: Thunder breaks nothing), TOTK_SORA_TREEK=<pct>
//   (100), TOTK_SORA_TREEFIN=<pct> (200), TOTK_SORA_WORLDOBJ_FILE=<path> (else <exe dir>/sora-data/world/totk_worldobj.txt,
//   then the dev D:/SoraBotW/data/world/totk_worldobj.txt), TOTK_SORA_WORLDOBJ_LOG=1 (a census of the table's objects
//   within 40 m every 5 s + a line per miss; s324 worldobj2: after a breakable / log / barrel / switch hit, that object's
//   life and leaving for 4 s + the loaded Obj_FireWoodBundle count), TOTK_SORA_WORLDOBJ_LOG_R=<m> (TEST AID, with _LOG:
//   every 5 s the loaded BarrelBomb / SwitchHit / _Trunk / FireWoodBundle actors by name, count + nearest: finds a test
//   spot), TOTK_SORA_WO_TEST=<kind>:<how>[@<s>] (TEST AID, never for players: s seconds into free play (default 8), the
//   nearest object of that kind within 60 m takes one call, its life is logged for 6 s;
//   how = dmg (sora_totk_damage of its whole life), set0 (sora_totk_set_life 0), hit2 / hit2t (sora_totk_hit2 type 2, its
//   whole life, attrs 0 / Sharp | Sweep | TreeCut), hit (sora_totk_hit2 type 2, 1 damage, attrs 0), wake (s324: only
//   sora_totk_wake); a trailing z (s324) = sora_totk_wake first, a trailing w = the "take damage" request bit after),
//   TOTK_SORA_TEST_SEEK_OBJ=1 (TEST AID: the seek walks to + swings at the table's objects instead of enemies).
//
// Host test: tools/sora/driver/world_test.c (WO_HOST: the pure part only).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef WO_BRK_DEFAULT
#define WO_BRK_DEFAULT 1      // s324: ON after the wake + sorafull lab PASS (x2, x5/x7)
#endif
#ifndef WO_TREE_DEFAULT
#define WO_TREE_DEFAULT 1     // s324: ON after the wake + sorafull lab PASS (x1, x3)
#endif
#ifndef WO_LOGCHOP_DEFAULT
#define WO_LOGCHOP_DEFAULT 1  // s324 worldobj2: ON after the live PASS (L1 placed trunk, L3 felled tree -> trunk -> wood)
#endif
#ifndef WO_BARREL_DEFAULT
#define WO_BARREL_DEFAULT 0
#endif
#ifndef WO_SWHIT_DEFAULT
#define WO_SWHIT_DEFAULT 0
#endif
#ifndef WO_WAKE_DEFAULT
#define WO_WAKE_DEFAULT 1     // s324: ON (x2 live PASS; no-op on awake objects)
#endif
#ifndef WO_LOGCHOP_AT_DEFAULT
#define WO_LOGCHOP_AT_DEFAULT 0   // s324 t013: new key, OFF until a live repel-on-a-trunk PASS (LoK: part of logchop, on)
#endif
#ifndef WO_BRK_HIT2_DEFAULT
#define WO_BRK_HIT2_DEFAULT 1 // s328: ON, the user verified pots / crates in his s327 play-test (s324 t013b: a pot / crate breaks through TotK's damage path)
#endif
#ifndef WO_WPN_DEFAULT
#define WO_WPN_DEFAULT 1      // s324 t013: ON after its live PASS (tk_gear_1202: Str 21 from the weapon, wear 1/hit; LoK s128: on, no key)
#endif

// ---- pure part (host-tested)
enum { WR_SMALL, WR_LARGE, WR_ARROW, WR_FIRE, WR_ELEC, WR_LTN, WR_BOMB, WR_N };
enum { WOH_SWING, WOH_FINISH, WOH_FIRE, WOH_ICE, WOH_THUNDER };   // (LoK BRKHIT_BLADE / FINISH / FIRE / ICE / THUNDER)
static const char *const WOH_NAME[] = {"swing", "finisher", "fire", "blizzard", "thunder"};
#define WO_NAME 48
typedef struct {
    char name[WO_NAME];   // the actor name, cut at 47 (as the exe's lists give it)
    char kind;            // b breakable, t tree, k trunk, x explosive barrel, s hit switch
    int32_t life;         // MaxLife (0 = none: the switches)
    int32_t rate[WR_N];   // TotK DamageRates x1000, -1 = not in the actor's params
    char mat[24];         // ChemicalMaterial (log text)
    uint8_t nullify;      // TotK's rule NullifyDamageOutsideSettings
} WoRow;

// one "O" line of the table (tab-separated, see worldobj.py) -> 1, else 0
static int wo_parse_line(const char *s, WoRow *r) {
    if (s[0] != 'O' || s[1] != '\t') return 0;
    memset(r, 0, sizeof *r);
    const char *p = s + 2, *e = strchr(p, '\t');
    if (!e || e == p) return 0;
    size_t n = (size_t)(e - p) < WO_NAME - 1 ? (size_t)(e - p) : WO_NAME - 1;
    memcpy(r->name, p, n);
    p = e + 1;
    if (!strchr("btkxs", *p) || p[1] != '\t') return 0;
    r->kind = *p;
    p += 2;
    char *end;
    r->life = (int32_t)strtol(p, &end, 10);
    if (end == p || *end != '\t') return 0;
    for (int i = 0; i < WR_N; i++) {
        p = end + 1;
        r->rate[i] = (int32_t)strtol(p, &end, 10);
        if (end == p || *end != '\t') return 0;
    }
    p = end + 1;
    e = strchr(p, '\t');
    if (!e) return 0;
    n = (size_t)(e - p) < sizeof r->mat - 1 ? (size_t)(e - p) : sizeof r->mat - 1;
    memcpy(r->mat, p, n);
    r->nullify = e[1] == '1';
    return 1;
}
static int wo_cmp(const char *a, const char *b) { return strncmp(a, b, WO_NAME - 1); }
// the row of an actor name (the table is sorted, strcmp order) or NULL
static const WoRow *wo_find(const WoRow *t, int n, const char *name) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2, c = wo_cmp(name, t[mid].name);
        if (!c) return &t[mid];
        if (c < 0) hi = mid - 1; else lo = mid + 1;
    }
    return NULL;
}
// LoK brk_burns, verbatim ([GUESS] in LoK: chem "wood*" / ivy / cloth / nests)
static bool wo_burns(const char *name) {
    static const char *const W[] = {"Kibako", "Barrel", "Wood", "Board", "Fence", "Ivy", "Balloon", "Nest", "Logs", "FlyShield"};
    for (size_t i = 0; i < sizeof W / sizeof *W; i++) if (strstr(name, W[i])) return true;
    return false;
}
static float wo_r(const WoRow *r, int i) { return r->rate[i] > 0 ? (float)r->rate[i] / 1000.0f : 0.0f; }
// LoK brk_strike's rate by Sora's attack (ltn = LoK brkltn)
static float wo_rate(const WoRow *r, int how, int ltn) {
    switch (how) {
    case WOH_SWING: return wo_r(r, WR_SMALL);
    case WOH_FINISH: return fmaxf(wo_r(r, WR_SMALL), wo_r(r, WR_LARGE));
    case WOH_ICE: return wo_r(r, WR_ARROW);
    case WOH_FIRE: return wo_burns(r->name) ? 100.0f : 0.0f;
    case WOH_THUNDER: return ltn && r->rate[WR_LTN] > 0 ? 100.0f : 0.0f;
    }
    return 0;
}
// LoK brk_strike's hits-to-break: n = ceil(max life x min(1, rate x k)), at least 1; -1 = no effect (rate x k <= 0)
static int wo_brk_n(int32_t life_max, float rate, int k_pct) {
    float f = rate * (float)k_pct / 100.0f;
    if (f <= 0) return -1;
    int n = (int)ceilf((float)life_max * (f > 1 ? 1 : f));
    return n < 1 ? 1 : n;
}
// LoK world_blade's tree damage: Str x power / 100 x treek / 100 (x treefin / 100 for a finisher), rounded, at least 1
static int wo_tree_dmg(int str, int power, int treek, int treefin, bool fin) {
    float pw = (float)str * (float)power / 100.0f * (float)treek / 100.0f * (fin ? (float)treefin / 100.0f : 1.0f);
    int d = (int)lroundf(pw);
    return d < 1 ? 1 : d;
}
// (s324 t013) LoK world_blade's tree Str (sw-a41 sora.c:1722): Link's weapon in Sora's hand = its Attack, else Sora's KH2 Str
static int wo_tree_str(int sora_str, bool wpn_in_hand, int wpn_attack) { return wpn_in_hand ? wpn_attack : sora_str; }
// (s324 t013) LoK logchop_at's test (sw-a41 sora.c:1802): contact c vs a trunk at pos with unit axis ax: |along| <= len and
// the distance off the axis <= r + pad (LoK LOGCHOP_PAD 0.4). along / off out for the log line.
#define WO_LOGCHOP_PAD 0.4f
static bool wo_axis_near(const float c[3], const float pos[3], const float ax[3], float len, float r, float *along, float *off) {
    float v[3] = {c[0] - pos[0], c[1] - pos[1], c[2] - pos[2]};
    float a = v[0] * ax[0] + v[1] * ax[1] + v[2] * ax[2];
    float px = v[0] - a * ax[0], py = v[1] - a * ax[1], pz = v[2] - a * ax[2];
    *along = a, *off = sqrtf(px * px + py * py + pz * pz);
    return a >= -len && a <= len && *off <= r + WO_LOGCHOP_PAD;
}
// (s324 worldobj2) the damage a queued hit needs so that TotK's rate (x1000; <= 0 or >= 1000 = taken as 1.0) still takes the
// whole life: ceil(life / rate)
static int wo_whole_dmg(int32_t life, int32_t rate_x1000) {
    if (rate_x1000 <= 0 || rate_x1000 >= 1000) return life;
    return (int)(((int64_t)life * 1000 + rate_x1000 - 1) / rate_x1000);
}
// (s324 t013b, TOTK_SORA_BRK_HIT2) LoK brk_strike's n through TotK's damage path: the AttackType whose TotK rate carries it
// (a finisher: the larger of SmallWeapon / LargeWeapon, LoK's max(); a swing and a spell: SmallWeapon, LargeWeapon when the
// small rate is 0) and the damage that rate turns into n (wo_whole_dmg: TotK scales a hit by the type's DamageRate, GUESS as
// for the barrels). 0 = neither type takes damage (the caller falls back to LoK's life write).
static int wo_brk_hit_dmg(int32_t small_x1000, int32_t large_x1000, bool fin, int n, int *type) {
    bool lg = fin ? large_x1000 > small_x1000 : small_x1000 <= 0;
    int32_t r = lg ? large_x1000 : small_x1000;
    if (r <= 0 || n < 1) return 0;
    *type = lg ? 3 : 2;   // (WO_TYPE_LARGE / WO_TYPE_SMALL below)
    return wo_whole_dmg(n, r);
}
// a point vs LoK's spell cylinder (brk_spell / bb_in_cyl): radius r at c, from c.y - below to c.y + above
static bool wo_in_cyl(const float pos[3], const float c[3], float r, float below, float above) {
    float dx = pos[0] - c[0], dz = pos[2] - c[2], dy = pos[1] - c[1];
    return dx * dx + dz * dz < r * r && dy > -below && dy < above;
}
// TotK DamageAttributes bits (enum text main+0x3665d80, VERIFIED static s323 worldrecon)
#define WO_ATTR_SHARP (1ull << 19)
#define WO_ATTR_SWEEP (1ull << 20)
#define WO_ATTR_TREECUT (1ull << 22)
#define WO_ATTR_CUT (WO_ATTR_SHARP | WO_ATTR_SWEEP | WO_ATTR_TREECUT)
#define WO_TYPE_SMALL 2   // AttackType SmallWeapon (main+0x3647b1d)
#define WO_TYPE_LARGE 3

#ifndef WO_HOST
// ---- the driver part
typedef int (*WoObjectsFn)(SoraTotkEnemy *out, int max, float radius);
typedef int (*WoHit2Fn)(uint64_t actor, uint32_t id, int damage, int type, int intensity, uint64_t attrs, uint32_t elem,
                        const float pos[3], const float dir[3]);
typedef int (*WoMemReadFn)(uint64_t a, void *out, uint32_t n);
typedef int (*WoWakeFn)(uint64_t actor, uint32_t id);              // (s324 wake) sora_totk_wake
typedef int (*WoWordsFn)(uint64_t actor, uint32_t out[6]);         // (s324 wake) sora_totk_proc_words (test aid)
typedef int (*WoFindsFn)(const char *sub, uint64_t *actors, uint32_t *ids, char (*names)[48], int max);   // sora_totk_find_actors
typedef struct {
    SoraTotkEnemy e;
    const WoRow *row;
} WoObj;
#define WO_MAXO 64
#define WO_TRUNK_SETTLE_S 1.5   // (LoK TRUNK_SETTLE_MS)
#define WO_TRUNK_STEP 0.75f     // (LoK TRUNK_STEP)
static struct {
    int inited, ready, brk, tree, logchop, barrel, swhit, ltn, log, seek_obj, wake_on, wpn, logchop_at, brk_hit2;
    int brkk, treek, treefin;
    float brk_r, brk_h, tree_r, tree_h, trunk_len, trunk_r, sw_r, sw_h, bb_r, bb_h, log_r;
    WoRow *t;
    int n;
    WoObjectsFn objects;
    WoHit2Fn hit2;
    WoMemReadFn mem;
    WoWakeFn wake;     // (s324 wake) NULL on an exe before s324 wake = no wake, as before
    WoWordsFn words;
    WoFindsFn finds;   // (s324 worldobj2) sora_totk_find_actors: the census by name part + the wood count after a chop (log only)
    unsigned list_at;   // sora_totk_updates() of the list below
    float list_r;
    int no;
    WoObj o[WO_MAXO];
    int hit_swing, hit_win, nhit;   // (LoK S.nhit / S.hit_actor: one try per object per swing window)
    uint64_t hit_actor[32];
    struct { uint64_t actor; uint32_t id; double seen; } trunk[16];   // (LoK linkpos_trunks' age: first seen)
    unsigned n_brk, n_tree, n_chop, n_barrel, n_sw, n_wear, n_chop_at;
    char test_kind, test_how[8];
    double test_at, test_t0;
    int test_state;
    uint64_t test_actor;
    uint32_t test_id;
    int32_t test_life;
    char test_name[WO_NAME];
} WO = {.brk = WO_BRK_DEFAULT, .tree = WO_TREE_DEFAULT, .logchop = WO_LOGCHOP_DEFAULT, .barrel = WO_BARREL_DEFAULT,
        .swhit = WO_SWHIT_DEFAULT, .wake_on = WO_WAKE_DEFAULT, .wpn = WO_WPN_DEFAULT, .logchop_at = WO_LOGCHOP_AT_DEFAULT, .brk_hit2 = WO_BRK_HIT2_DEFAULT, .ltn = 1, .brkk = 100, .treek = 100, .treefin = 200, .brk_r = 0.45f, .brk_h = 1.0f,
        .tree_r = 0.9f, .tree_h = 3.0f, .trunk_len = 8.0f, .trunk_r = 1.0f, .sw_r = 0.8f, .sw_h = 3.0f, .bb_r = 0.5f,
        .bb_h = 1.0f, .hit_swing = -1, .list_at = ~0u};

static int wo_load(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    char line[512];
    int cap = 0, n = 0, bad = 0;
    WoRow *t = NULL;
    if (!fgets(line, sizeof line, f) || strncmp(line, "# TKWO 1", 8)) { fclose(f); LOG("[world] %s: not a TKWO 1 table", path); return 0; }
    while (fgets(line, sizeof line, f)) {
        if (line[0] == '#') continue;
        if (n == cap) {
            WoRow *nt = (WoRow *)realloc(t, sizeof *t * (size_t)(cap = cap ? cap * 2 : 256));
            if (!nt) break;
            t = nt;
        }
        if (wo_parse_line(line, &t[n])) n++; else bad++;
    }
    fclose(f);
    for (int i = 1; i < n; i++)   // (the file is sorted; a hand-edited one is refused rather than searched wrongly)
        if (wo_cmp(t[i - 1].name, t[i].name) >= 0) { LOG("[world] %s: rows out of order at %s", path, t[i].name); free(t); return 0; }
    WO.t = t, WO.n = n;
    int c[5] = {0};
    for (int i = 0; i < n; i++) c[strchr("btkxs", t[i].kind) - "btkxs"]++;
    LOG("[world] table %s: %d rows (%d breakables, %d trees, %d trunks, %d explosive barrels, %d hit switches)%s", path, n, c[0], c[1],
        c[2], c[3], c[4], bad ? " + bad lines" : "");
    return n > 0;
}

static int wo_list_fill(float radius);
static int wo_seek_list(SoraTotkEnemy *l, int max, float radius);
static void world_init(void) {
    if (WO.inited) return;
    WO.inited = 1;
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_BRK")) && *e) WO.brk = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_TREE")) && *e) WO.tree = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_LOGCHOP")) && *e) WO.logchop = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_BARREL")) && *e) WO.barrel = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_SWHIT")) && *e) WO.swhit = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_BRKLTN")) && *e) WO.ltn = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_BRKK")) && *e) WO.brkk = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_TREEK")) && *e) WO.treek = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_TREEFIN")) && *e) WO.treefin = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_WORLDOBJ_LOG")) && *e) WO.log = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_WORLDOBJ_LOG_R")) && *e) WO.log_r = (float)atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_WO_WAKE")) && *e) WO.wake_on = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_WO_WPN")) && *e) WO.wpn = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_LOGCHOP_AT")) && *e) WO.logchop_at = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_BRK_HIT2")) && *e) WO.brk_hit2 = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_WO_TEST")) && *e && e[1] == ':') {
        WO.test_kind = e[0], WO.test_at = 8;
        snprintf(WO.test_how, sizeof WO.test_how, "%.*s", (int)strcspn(e + 2, "@"), e + 2);
        const char *at = strchr(e, '@');
        if (at) WO.test_at = atof(at + 1);
    }
    if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_OBJ")) && *e) WO.seek_obj = *e == '1';
    bool any = WO.brk || WO.tree || WO.logchop || WO.barrel || WO.swhit || WO.test_kind || WO.seek_obj || WO.log;
    if (!any) { LOG("[world] world objects off (TOTK_SORA_BRK / TREE / LOGCHOP / BARREL / SWHIT all 0)"); return; }
    HMODULE exe = GetModuleHandleW(NULL);
    WO.objects = (WoObjectsFn)(void *)GetProcAddress(exe, "sora_totk_objects");
    WO.hit2 = (WoHit2Fn)(void *)GetProcAddress(exe, "sora_totk_hit2");
    WO.mem = (WoMemReadFn)(void *)GetProcAddress(exe, "sora_totk_mem_read");
    WO.wake = (WoWakeFn)(void *)GetProcAddress(exe, "sora_totk_wake");
    WO.words = (WoWordsFn)(void *)GetProcAddress(exe, "sora_totk_proc_words");
    WO.finds = (WoFindsFn)(void *)GetProcAddress(exe, "sora_totk_find_actors");
    LOG("[world] wake of sleeping objects before a hit: %s (TOTK_SORA_WO_WAKE)", !WO.wake_on ? "off" : WO.wake ? "on" : "on, but this totk.exe has no sora_totk_wake");
    if (!WO.objects || !WO.hit2) {
        LOG("[world] this totk.exe has no sora_totk_objects / sora_totk_hit2 (an exe before s323 worldobj): world objects OFF");
        return;
    }
    char cand[3][MAX_PATH];
    int nc = 0;
    if ((e = sora_totk_cfg("TOTK_SORA_WORLDOBJ_FILE")) && *e) snprintf(cand[nc++], MAX_PATH, "%s", e);
    char exe_dir[MAX_PATH];
    if (GetModuleFileNameA(NULL, exe_dir, MAX_PATH)) {
        char *s = strrchr(exe_dir, '\\');
        if (s) *s = 0, snprintf(cand[nc++], MAX_PATH, "%s/sora-data/world/totk_worldobj.txt", exe_dir);
    }
    snprintf(cand[nc++], MAX_PATH, "D:/SoraBotW/data/world/totk_worldobj.txt");
    int ok = 0;
    for (int i = 0; i < nc && !ok; i++) ok = wo_load(cand[i]);
    if (!ok) {
        LOG("[world] no world-object table (the install's worldobj step: sora-data/world/totk_worldobj.txt; TOTK_SORA_WORLDOBJ_FILE): "
            "world objects OFF");
        return;
    }
    WO.ready = 1;
    if (WO.seek_obj) g_sk_list = wo_seek_list;
    LOG("[world] world objects: breakables %s (k %d%%, thunder %s, %s), trees %s (k %d%%, finisher %d%%), log chop %s, explosive barrels %s, "
        "hit switches %s; Link's weapon on trees / logs %s; a wall-repel contact on a trunk %s%s", WO.brk ? "on" : "off", WO.brkk,
        WO.ltn ? "by TotK's lightning rate" : "off",
        WO.brk_hit2 ? "through TotK's damage path: TOTK_SORA_BRK_HIT2" : "a life write: TOTK_SORA_BRK_HIT2=0", WO.tree ? "on" : "off", WO.treek, WO.treefin, WO.logchop ? "on" : "off",
        WO.barrel ? "on" : "off", WO.swhit ? "on" : "off",
        WO.wpn ? "on (its Attack = the tree's Str, 1 wear per tree hit / chop, LoK s128; TOTK_SORA_WO_WPN)" : "off (TOTK_SORA_WO_WPN=0: Sora's Str, no wear)",
        WO.logchop_at && WO.logchop ? "= a chop, no repel (LoK logchop_at; TOTK_SORA_LOGCHOP_AT)" : "repels as a wall (TOTK_SORA_LOGCHOP_AT=0)",
        WO.seek_obj ? "; TEST AID: the seek walks to world objects (TOTK_SORA_TEST_SEEK_OBJ)" : "");
}

static double wo_trunk_age(const SoraTotkEnemy *e, double t);
// the table's objects within radius of Link (one exe pool walk an update; a larger radius asked later re-reads); a trunk
// listed starts its settle age here (s324 worldobj2: LoK's exe list ages a trunk from when it first lists it)
static int wo_list_fill(float radius) {
    unsigned up = sora_totk_updates();
    if (WO.list_at == up && WO.list_r >= radius) return WO.no;
    SoraTotkEnemy l[128];
    int n = WO.objects(l, 128, radius), k = 0;
    for (int i = 0; i < n && k < WO_MAXO; i++) {
        const WoRow *r = wo_find(WO.t, WO.n, l[i].name);
        if (!r) continue;
        WO.o[k].e = l[i], WO.o[k].row = r, k++;
        if (r->kind == 'k' && WO.logchop) wo_trunk_age(&l[i], sora_totk_world_s());
    }
    WO.list_at = up, WO.list_r = radius, WO.no = k;
    return k;
}
// (TEST AID, TOTK_SORA_TEST_SEEK_OBJ=1: sora_totk_seek.h's list) the objects the keys on can hit, life 1 for the ones TotK
// keeps at 0 (switches) so the seek takes them
static int wo_seek_list(SoraTotkEnemy *l, int max, float radius) {
    if (!WO.ready) return 0;
    int n = wo_list_fill(radius > 60 ? 60 : radius), k = 0;
    for (int i = 0; i < n && k < max; i++) {
        char kd = WO.o[i].row->kind;
        bool on = (kd == 'b' && WO.brk) || (kd == 't' && WO.tree) || (kd == 'k' && WO.logchop) || (kd == 'x' && WO.barrel) ||
                  (kd == 's' && WO.swhit);
        if (!on) continue;
        l[k] = WO.o[i].e;
        if (kd == 's' && l[k].life <= 0) l[k].life = 1;
        k++;
    }
    return k;
}

static void wo_watch_add(const WoObj *o);
static bool wo_seen(uint64_t actor) {   // (LoK world_seen: already tried in this window; else counts it)
    for (int k = 0; k < WO.nhit; k++) if (WO.hit_actor[k] == actor) return true;
    if (WO.nhit < 32) WO.hit_actor[WO.nhit++] = actor;
    return false;
}
static void wo_dir(const float from[3], const float to[3], float face, float d[3]) {
    float dx = to[0] - from[0], dz = to[2] - from[2], l = sqrtf(dx * dx + dz * dz);
    if (l < 1e-3f) dx = sinf(face), dz = cosf(face), l = 1;   // [GUESS] on top of it: Sora's facing (LoK's Stasis rule)
    d[0] = dx / l, d[1] = 0, d[2] = dz / l;
}

// (s324 wake) a world object asleep in TotK (BaseProc state 5: out of every calc job list) never takes a queued hit
// and never acts on a life write: sora_totk_wake asks the game to wake it first (it lands within ~2 frames; the hit
// waits up to 30 player updates). Key off / an older exe = no call, as before.
static void wo_wake_if(uint64_t actor, uint32_t id) {
    if (!WO.wake_on || !WO.wake) return;
    int r = WO.wake(actor, id);
    if (WO.log && r) LOG("[world] wake id %u: %d (1 queued, -1 not live, -2 not asleep in state 5, -3 queue full)", id, r);
}
static int wo_hit2(uint64_t actor, uint32_t id, int damage, int type, int intensity, uint64_t attrs, uint32_t elem,
                   const float pos[3], const float dir[3]) {
    wo_wake_if(actor, id);
    return WO.hit2(actor, id, damage, type, intensity, attrs, elem, pos, dir);
}
// F1: one breakable struck (LoK brk_strike): the life after, -1 = no effect / refused.
// (s324 t013b) TOTK_SORA_BRK_HIT2=1: the same n through TotK's own damage path (sora_totk_hit2, as trees / trunks / barrels:
// the queued hit runs the object's full calc, s324 wake sorafull; a bare life write left a reduced-calc object standing at
// life 0, s324 wake w4b); from = Sora's feet / the spell's centre, at = the hit point. An exe whose queue refuses it: the life
// write below, as before. 0 (default WO_BRK_HIT2_DEFAULT) = exactly the driver before it.
static int wo_brk(WoObj *o, int how, const float from[3], const float at[3]) {
    float rate = wo_rate(o->row, how, WO.ltn);
    int32_t lm = o->e.max_life > 0 ? o->e.max_life : o->row->life;
    int n = wo_brk_n(lm, rate, WO.brkk);
    if (n < 0) {
        if (WO.log) LOG("[world] BREAK %s by %s: rate %.2f = no effect", o->e.name, WOH_NAME[how], rate);
        return -1;
    }
    int32_t before = o->e.life;
    if (WO.brk_hit2) {
        int ty = 0, dmg = wo_brk_hit_dmg(o->row->rate[WR_SMALL], o->row->rate[WR_LARGE], how == WOH_FINISH, n, &ty);
        float dir[3];
        wo_dir(from, o->e.pos, 0, dir);
        if (dmg > 0 && wo_hit2(o->e.actor, o->e.id, dmg, ty, 1, 0, 0, at, dir) == 1) {
            int after = before > n ? before - n : 0;
            WO.n_brk++;
            LOG("[world] BREAK hit %s id %u by %s: rate %.2f -> %d of %d life: %d damage queued (%s, TotK rate %.2f: through TotK's "
                "damage path), life %d -> %d expected%s", o->e.name, o->e.id, WOH_NAME[how], rate, n, lm, dmg,
                ty == WO_TYPE_LARGE ? "LargeWeapon" : "SmallWeapon", o->row->rate[ty == WO_TYPE_LARGE ? WR_LARGE : WR_SMALL] / 1000.0f,
                before, after, after == 0 ? " (breaks)" : "");
            o->e.life = after;
            return after;
        }
        if (WO.log) LOG("[world] BREAK %s by %s: %s: the life write as before", o->e.name, WOH_NAME[how],
                        dmg > 0 ? "queue refused" : "no SmallWeapon / LargeWeapon rate");
    }
    wo_wake_if(o->e.actor, o->e.id);
    int after = sora_totk_damage(o->e.actor, o->e.id, n);
    WO.n_brk += after >= 0;
    LOG("[world] BREAK hit %s id %u by %s: rate %.2f -> %d of %d life: %d -> %d%s", o->e.name, o->e.id, WOH_NAME[how], rate, n, lm,
        before, after, after == 0 ? " (breaks)" : after < 0 ? " (refused)" : "");
    if (after >= 0) o->e.life = after;
    return after;
}
// F3: one explosive barrel (LoK bb_strike: one hit takes its whole life, the game explodes it); -1 = refused / spent.
// (s324 worldobj2) Through TotK's own damage path (sora_totk_hit2: a queued hit runs the object's full calc, s324 wake
// sorafull) with enough damage that its SmallWeapon rate (0.25 for TotK's barrels) still takes the whole life: the s324
// wake runs showed a bare life write (sora_totk_damage) leaves a reduced-calc object standing at life 0 (the Rito sign,
// w4b). [GUESS, no barrel near any test save] that the damage step's life 0 sets it off as BotW's BarrelBomb calc does.
// An exe whose queue refuses it: LoK's life write, as before. from = Sora's feet / the spell's centre (the hit direction).
static int wo_barrel(WoObj *o, int how, bool quiet_spent, const float from[3]) {
    if (o->e.life < 1) {
        if (WO.log && !quiet_spent) LOG("[world] barrel %s by %s: life already %d", o->e.name, WOH_NAME[how], o->e.life);
        return -1;
    }
    int32_t before = o->e.life;
    int rs = o->row->rate[WR_SMALL], dmg = wo_whole_dmg(before, rs);
    float dir[3], p[3] = {o->e.pos[0], o->e.pos[1] + 0.5f, o->e.pos[2]};
    wo_dir(from, o->e.pos, 0, dir);
    if (wo_hit2(o->e.actor, o->e.id, dmg, WO_TYPE_SMALL, 1, 0, 0, p, dir) == 1) {
        WO.n_barrel++;
        LOG("[world] BARREL hit %s id %u by %s: %d damage queued (life %d, SmallWeapon rate %.2f: its whole life through TotK's damage "
            "path; the game explodes it)", o->e.name, o->e.id, WOH_NAME[how], dmg, before, rs / 1000.0f);
        o->e.life = 0;
        return 0;
    }
    int after = sora_totk_damage(o->e.actor, o->e.id, before);
    WO.n_barrel += after >= 0;
    LOG("[world] BARREL hit %s id %u by %s: queue refused, life write %d -> %d%s", o->e.name, o->e.id, WOH_NAME[how], before, after,
        after == 0 ? " (the game explodes it)" : " (refused)");
    if (after >= 0) o->e.life = after;
    return after;
}
// a trunk's age since this driver first saw it (LoK linkpos_trunks age_ms); -1 = table full (treated as settled)
static double wo_trunk_age(const SoraTotkEnemy *e, double t) {
    int free_i = -1;
    for (int i = 0; i < 16; i++) {
        if (WO.trunk[i].actor == e->actor && WO.trunk[i].id == e->id) return t - WO.trunk[i].seen;
        if (free_i < 0 && (!WO.trunk[i].actor || t - WO.trunk[i].seen > 120)) free_i = i;
    }
    if (free_i < 0) return -1;
    WO.trunk[free_i].actor = e->actor, WO.trunk[free_i].id = e->id, WO.trunk[free_i].seen = t;
    return 0;
}
// a trunk's long axis: [GUESS] the actor rotation's local up (column 1 of the row-major 3x3 at +0x2c0, docs/TOTK_HOOKS_MAP.md)
// = the standing tree's up, lying along the log once felled; 0 = not read
static int wo_trunk_axis(const SoraTotkEnemy *e, float ax[3]) {
    float m[9];
    if (!WO.mem || WO.mem(e->actor + 0x2c0, m, sizeof m) != 1) return 0;
    ax[0] = m[1], ax[1] = m[4], ax[2] = m[7];
    float l = sqrtf(ax[0] * ax[0] + ax[1] * ax[1] + ax[2] * ax[2]);
    if (!(l > 0.5f && l < 2.0f)) return 0;
    ax[0] /= l, ax[1] /= l, ax[2] /= l;
    return 1;
}

// sora_totk_hits.h g_hit_world: the blade vs the world objects this update, before the wall repel (LoK blade_hits_one:
// brk_blade, swh_blade, bb_blade, world_blade in that order). Returns the hits (> 0 = connected, A.hit set for the repel).
static int wo_blade(const SoraTotkHit *c, const float prev[6], const float now[6]) {
    if (!WO.ready || !(WO.brk || WO.tree || WO.logchop || WO.barrel || WO.swhit)) return 0;
    if (WO.hit_swing != c->swing || WO.hit_win != c->window) WO.hit_swing = c->swing, WO.hit_win = c->window, WO.nhit = 0;
    int n = wo_list_fill(14.0f), hits = 0;
    const HitWin *win = c->win;
    bool fin = win->kind != 0;
    double t = sora_totk_world_s();
    for (int i = 0; i < n; i++) {
        WoObj *o = &WO.o[i];
        char kd = o->row->kind;
        float dx = o->e.pos[0] - c->feet[0], dz = o->e.pos[2] - c->feet[2];
        bool hit = false;
        float at[3] = {now[3], now[4], now[5]}, dir[3];
        if (kd == 'b' && WO.brk) {
            if (o->e.life <= 0 || !sweep_hits_rh(prev, now, o->e.pos, WO.brk_r, WO.brk_h) || wo_seen(o->e.actor)) continue;
            if (o->row->nullify) {   // (TotK's own rule decides: a sword cut through its damage path)
                int lm = o->e.max_life > 0 ? o->e.max_life : o->row->life, nn = wo_brk_n(lm, wo_rate(o->row, fin ? WOH_FINISH : WOH_SWING, 1), WO.brkk);
                if (nn < 0) continue;
                wo_dir(c->feet, o->e.pos, c->face, dir);
                hit = wo_hit2(o->e.actor, o->e.id, nn, fin ? WO_TYPE_LARGE : WO_TYPE_SMALL, 1, WO_ATTR_CUT, 0, at, dir) == 1;
                LOG("[world] BREAK hit %s id %u by %s: %d of %d life through TotK's damage path (its rule NullifyDamageOutsideSettings)%s",
                    o->e.name, o->e.id, fin ? "finisher" : "swing", nn, lm, hit ? "" : " (refused)");
                WO.n_brk += hit;
            } else
                hit = wo_brk(o, fin ? WOH_FINISH : WOH_SWING, c->feet, at) >= 0;
        } else if (kd == 's' && WO.swhit) {
            if (!sweep_hits_rh(prev, now, o->e.pos, WO.sw_r, WO.sw_h) || wo_seen(o->e.actor)) continue;
            wo_dir(c->feet, o->e.pos, c->face, dir);
            hit = wo_hit2(o->e.actor, o->e.id, 1, WO_TYPE_SMALL, 1, 0, 0, at, dir) == 1;
            WO.n_sw += hit;
            LOG("[world] SWITCH hit %s id %u by %s (motion %d clock %.1f): %s", o->e.name, o->e.id, fin ? "finisher" : "swing",
                c->motion, c->clock, hit ? "one attack queued (TotK's damage path)" : "refused by the exe");
        } else if (kd == 'x' && WO.barrel) {
            if (!sweep_hits_rh(prev, now, o->e.pos, WO.bb_r, WO.bb_h) || wo_seen(o->e.actor)) continue;
            hit = wo_barrel(o, fin ? WOH_FINISH : WOH_SWING, false, c->feet) >= 0;
        } else if (kd == 't' && WO.tree) {
            if (dx * dx + dz * dz > 36 || o->e.life <= 0 || !sweep_hits_rh(prev, now, o->e.pos, WO.tree_r, WO.tree_h) ||
                wo_seen(o->e.actor))
                continue;
            bool wb = WO.wpn && gr_wpn_active();   // (s324 t013, LoK s128: g_wpn_cur.def = Link's weapon in Sora's hand)
            int st = wo_tree_str(tl_sora_str() + kbt_key_str() + (g_hit_str_hook ? g_hit_str_hook() : 0), wb, wb ? GS.wpn.value : 0);
            int dmg = wo_tree_dmg(st, win->power, WO.treek, WO.treefin, fin);
            wo_dir(c->feet, o->e.pos, c->face, dir);
            float p[3] = {o->e.pos[0] - dir[0] * WO.tree_r, o->e.pos[1] + 1.0f, o->e.pos[2] - dir[2] * WO.tree_r};   // (below TotK's 2.3 m)
            hit = wo_hit2(o->e.actor, o->e.id, dmg, WO_TYPE_SMALL, 1, WO_ATTR_CUT, 0, p, dir) == 1;
            WO.n_tree += hit;
            if (hit && wb) g_gr_hits++, WO.n_wear++;   // (LoK wpn_wear(1): "a tree hit wears the weapon too")
            LOG("[world] TREE hit %s id %u by %s: Str %d%s x power %d -> %d of %d life (life now %d)%s", o->e.name, o->e.id,
                fin ? "finisher" : "swing", st, wb ? " (Link's weapon's Attack, wear 1)" : "", win->power, dmg, o->e.max_life, o->e.life,
                !hit ? " (refused)" : dmg >= o->e.life ? " (FELLS: TotK's own fall away from Sora)" : "");
            if (hit) memcpy(at, p, sizeof at);
        } else if (kd == 'k' && WO.logchop) {
            double age = wo_trunk_age(&o->e, t);
            if (o->e.life <= 0 || (age >= 0 && age < WO_TRUNK_SETTLE_S)) continue;
            bool already = false;
            for (int k = 0; k < WO.nhit; k++) already |= WO.hit_actor[k] == o->e.actor;   // (LoK world_hit_already)
            if (already) continue;
            float ax[3] = {0, 1, 0};
            int axok = wo_trunk_axis(&o->e, ax);
            bool sw = false;
            float cp[3] = {0};
            for (float d = -WO.trunk_len; d <= WO.trunk_len && !sw; d += WO_TRUNK_STEP) {
                cp[0] = o->e.pos[0] + ax[0] * d, cp[1] = o->e.pos[1] + ax[1] * d - WO.trunk_r, cp[2] = o->e.pos[2] + ax[2] * d;
                float ex = cp[0] - c->feet[0], ez = cp[2] - c->feet[2];
                if (ex * ex + ez * ez > 36) continue;
                sw = sweep_hits_rh(prev, now, cp, WO.trunk_r, 2 * WO.trunk_r);
            }
            if (!sw) continue;
            wo_seen(o->e.actor);   // (counted now: one chop per window)
            wo_dir(c->feet, cp, c->face, dir);
            hit = wo_hit2(o->e.actor, o->e.id, o->e.life, WO_TYPE_SMALL, 1, WO_ATTR_CUT, 0, at, dir) == 1;
            WO.n_chop += hit;
            bool wb = hit && WO.wpn && gr_wpn_active();   // (s324 t013: LoK logchop's wpn_wear(1), sora.c:1771)
            if (wb) g_gr_hits++, WO.n_wear++;
            LOG("[world] LOG hit %s id %u by %s (axis %.2f %.2f %.2f%s): %s%s", o->e.name, o->e.id, fin ? "finisher" : "swing", ax[0],
                ax[1], ax[2], axok ? "" : " not read: up", hit ? "chop (its whole life through TotK's damage path)" : "refused",
                wb ? "; Link's weapon wears 1" : "");
        }
        if (!hit) continue;
        if (kd != 't') wo_watch_add(o);   // (s324 worldobj2: log only)
        if (g_kbfx_hit) g_kbfx_hit(now + 3, o->e.pos, win->kind, win->atkp, c->window >= 32);   // (LoK: the Keyblade's spark + hit sound)
        else sora_fx_hit(now + 3, win->kind != 0);
        hits++;
    }
    if (hits) A.hit = true;   // (LoK S.hit: counts for the combo; the wall repel skips a swing that hit)
    return hits;
}

// (s324 t013) LoK logchop_at (sw-a41 sora.c:1802), called by sora_totk_repel.h repel_try after its enemy-shell test (LoK
// :1559): the blade's wall contact cp within the trunk's r + 0.4 m of a settled trunk's axis = a log hit (its whole life
// through TotK's damage path, as the sweep's chop), counted for the window, the Keyblade's spark at the contact + its hit
// sound, A.hit; true = chopped (the caller then does NOT repel). Key off / log chop off / no table = false (the repel as before).
static bool wo_logchop_at(const SoraTotkHit *c, const float cp[3], const float now[6]) {
    if (!WO.logchop_at || !WO.logchop || !WO.ready) return false;
    const HitWin *win = c->win;
    bool fin = win->kind != 0;
    int n = wo_list_fill(14.0f);
    double t = sora_totk_world_s();
    for (int i = 0; i < n; i++) {
        WoObj *o = &WO.o[i];
        if (o->row->kind != 'k' || o->e.life <= 0) continue;
        double age = wo_trunk_age(&o->e, t);
        if (age >= 0 && age < WO_TRUNK_SETTLE_S) continue;
        bool already = false;
        for (int k = 0; k < WO.nhit; k++) already |= WO.hit_actor[k] == o->e.actor;   // (LoK world_hit_already)
        if (already) continue;
        float ax[3] = {0, 1, 0}, along, off, dir[3];
        int axok = wo_trunk_axis(&o->e, ax);
        if (!wo_axis_near(cp, o->e.pos, ax, WO.trunk_len, WO.trunk_r, &along, &off)) continue;
        wo_seen(o->e.actor);   // (LoK world_seen: counted now, one chop per window)
        wo_dir(c->feet, cp, c->face, dir);
        bool hit = wo_hit2(o->e.actor, o->e.id, o->e.life, WO_TYPE_SMALL, 1, WO_ATTR_CUT, 0, cp, dir) == 1;
        bool wb = hit && WO.wpn && gr_wpn_active();   // (LoK logchop_at's wpn_wear(1), with TOTK_SORA_WO_WPN)
        if (wb) g_gr_hits++, WO.n_wear++;
        WO.n_chop += hit, WO.n_chop_at += hit;
        LOG("[world] LOG hit %s id %u by %s (wall contact %.2f along, %.2f off the axis%s; LoK logchop_at): %s%s", o->e.name, o->e.id,
            fin ? "finisher" : "swing", along, off, axok ? "" : ", axis not read: up", hit ? "chop, no repel" : "refused",
            wb ? "; Link's weapon wears 1" : "");
        if (!hit) return false;   // (LoK: r <= 0 -> the repel goes on)
        wo_watch_add(o);
        if (g_kbfx_hit) g_kbfx_hit(cp, now + 3, win->kind, win->atkp, c->window >= 32);   // (LoK: the spark at the contact, the hit sound at the tip)
        else sora_fx_hit(cp, fin);
        A.hit = true;   // (LoK S.hit)
        return true;
    }
    return false;
}

// sora_totk_magic.h g_mg_world: a spell's area vs the world objects (LoK brk_spell + bb_spell). how 0 Fire (each wave),
// 1 Blizzard (the shard: > 0 ends it), 2 Thunder (the bolt's burst). c = the area's centre, r / below / above in metres.
static int wo_spell(int how, const float c[3], float r, float below, float above) {
    if (!WO.ready || !(WO.brk || WO.barrel)) return 0;
    int wh = how == 0 ? WOH_FIRE : how == 1 ? WOH_ICE : WOH_THUNDER;
    int n = wo_list_fill(20.0f), hits = 0;
    for (int i = 0; i < n; i++) {
        WoObj *o = &WO.o[i];
        if (!wo_in_cyl(o->e.pos, c, r, below, above)) continue;
        if (o->row->kind == 'b' && WO.brk && o->e.life > 0 && wo_brk(o, wh, c, o->e.pos) >= 0) hits++;
        else if (o->row->kind == 'x' && WO.barrel && wh != WOH_ICE && wo_barrel(o, wh, true, c) >= 0)   // (Blizzard never)
            hits++, wo_watch_add(o);
    }
    return hits;
}

// [GUESS, probe] the damage step's "take damage" request (runtime/sora_hit_win.c deliver's tail, main+0x3014ec): the
// component [[actor+0x228]+0xb0] word +0x90 = (v & ~6) | 4. 1 = written (*was / *now the word), 0 = not read / written
typedef int (*WoMemWriteFn)(uint64_t a, const void *in, uint32_t n);
static int wo_dmg_req(uint64_t actor, uint32_t *was, uint32_t *now_v) {
    static WoMemWriteFn mw;
    if (!mw) mw = (WoMemWriteFn)(void *)GetProcAddress(GetModuleHandleW(NULL), "sora_totk_mem_write");
    uint64_t comps = 0, rq = 0;
    uint32_t v = 0;
    if (!WO.mem || !mw || WO.mem(actor + 0x228, &comps, 8) != 1 || !comps || WO.mem(comps + 0xb0, &rq, 8) != 1 || !rq ||
        WO.mem(rq + 0x90, &v, 4) != 1)
        return 0;
    *was = v, *now_v = (v & ~6u) | 4u;
    return mw(rq + 0x90, now_v, 4) == 1;
}
// TEST AID: an actor's calc fields (s323 worldobj probe: the vtable (main offset), the generic calc's skip words +0x3fc /
// +0x5ac and its last-calc frame +0x5b4, s318 ghidra REPORT 2), for an object and a creature that runs the hit site
static void wo_calc_diag(const char *tag, uint64_t a) {
    uint64_t vt = 0;
    uint32_t w3fc = 0, w5ac = 0, w5b4 = 0;
    if (!WO.mem || !a) return;
    int ok = WO.mem(a, &vt, 8) == 1 && WO.mem(a + 0x3fc, &w3fc, 4) == 1 && WO.mem(a + 0x5ac, &w5ac, 4) == 1 && WO.mem(a + 0x5b4, &w5b4, 4) == 1;
    uint32_t pw[6] = {0};   // (s324 wake) the BaseProc words: state +0x24, request flags +0x28, +0x2c, +0x444
    bool pok = WO.words && WO.words(a, pw) == 1;
    LOG("[world] TEST calc %s actor 0x%llx: %s vt main+0x%llx, +0x3fc %#x, +0x5ac %#x, +0x5b4 %u; state %d flags %#x +0x2c %#x +0x444 %#x%s",
        tag, (unsigned long long)a, ok ? "read" : "NOT readable", (unsigned long long)(vt - 0x7000000000ull), w3fc, w5ac, w5b4,
        pok ? (int)pw[0] : -1, pw[1], pw[2], pw[3], pok ? "" : " (no sora_totk_proc_words)");
}
static uint64_t wo_creature(void) {
    SoraTotkEnemy l[4];
    int n = sora_totk_enemies(l, 4, 60.0f);
    return n > 0 ? l[0].actor : 0;
}
// TEST AID (TOTK_SORA_WO_TEST): one call on the nearest object of a kind, then its life for 6 s
static void wo_test_tick(double t) {
    if (!WO.test_kind || WO.test_state == 3) return;
    if (WO.test_state == 0) {
        if (WO.test_t0 <= 0) WO.test_t0 = t;
        if (t - WO.test_t0 < WO.test_at) return;
        int n = wo_list_fill(60.0f);
        WoObj *o = NULL;
        for (int i = 0; i < n && !o; i++) if (WO.o[i].row->kind == WO.test_kind) o = &WO.o[i];
        if (!o) { LOG("[world] TEST no '%c' object within 60 m", WO.test_kind); WO.test_state = 3; return; }
        float lp[3], dir[3];
        sora_totk_link_pos(lp);
        wo_dir(lp, o->e.pos, 0, dir);
        float p[3] = {o->e.pos[0], o->e.pos[1] + 1.0f, o->e.pos[2]};
        int r = -9, lf = o->e.life > 0 ? o->e.life : 1;
        size_t hl = strlen(WO.test_how);
        bool wake = hl > 1 && WO.test_how[hl - 1] == 'w';   // (a trailing w: + the "take damage" request bit, wo_dmg_req)
        if (wake) WO.test_how[hl - 1] = 0, hl--;
        // (s324 wake) a trailing z: sora_totk_wake first (whatever TOTK_SORA_WO_WAKE says); how "wake" = only that
        bool bwake = hl > 1 && WO.test_how[hl - 1] == 'z';
        if (bwake) WO.test_how[hl - 1] = 0;
        wo_calc_diag("object before the call", o->e.actor);
        int wr = -9;
        if (bwake || !strcmp(WO.test_how, "wake")) {
            wr = WO.wake ? WO.wake(o->e.actor, o->e.id) : -8;
            LOG("[world] TEST sora_totk_wake on %s id %u: %d (1 queued, 0 nothing to do, -1 not live, -2 not state 5, -3 full, -8 no export)",
                o->e.name, o->e.id, wr);
        }
        if (!strcmp(WO.test_how, "wake")) r = wr;
        if (!strcmp(WO.test_how, "dmg")) r = sora_totk_damage(o->e.actor, o->e.id, lf);
        else if (!strcmp(WO.test_how, "set0")) {
            int (*set_life)(uint64_t, uint32_t, int32_t) =
                (int (*)(uint64_t, uint32_t, int32_t))(void *)GetProcAddress(GetModuleHandleW(NULL), "sora_totk_set_life");
            r = set_life ? set_life(o->e.actor, o->e.id, 0) : -8;
        }
        else if (!strcmp(WO.test_how, "hit2")) r = WO.hit2(o->e.actor, o->e.id, lf, WO_TYPE_SMALL, 1, 0, 0, p, dir);
        else if (!strcmp(WO.test_how, "hit2t")) r = WO.hit2(o->e.actor, o->e.id, lf, WO_TYPE_SMALL, 1, WO_ATTR_CUT, 0, p, dir);
        else if (!strcmp(WO.test_how, "hit")) r = WO.hit2(o->e.actor, o->e.id, 1, WO_TYPE_SMALL, 1, 0, 0, p, dir);
        if (wake) {
            uint32_t was = 0, now_v = 0;
            int w = wo_dmg_req(o->e.actor, &was, &now_v);
            LOG("[world] TEST + wake: request word %#x -> %#x (%d)", was, now_v, w);
            snprintf(WO.test_how + strlen(WO.test_how), sizeof WO.test_how - strlen(WO.test_how), "w");
        }
        if (bwake) snprintf(WO.test_how + strlen(WO.test_how), sizeof WO.test_how - strlen(WO.test_how), "z");
        WO.test_actor = o->e.actor, WO.test_id = o->e.id, WO.test_life = o->e.life, WO.test_t0 = t, WO.test_state = 1;
        wo_calc_diag("object at the call", o->e.actor);
        wo_calc_diag("creature at the call", wo_creature());
        snprintf(WO.test_name, sizeof WO.test_name, "%s", o->e.name);
        LOG("[world] TEST %s on %s id %u ('%c', %.1f m, at %.2f %.2f %.2f, life %d / %d): returned %d", WO.test_how, o->e.name, o->e.id,
            WO.test_kind, o->e.dist, o->e.pos[0], o->e.pos[1], o->e.pos[2], o->e.life, o->e.max_life, r);
        return;
    }
    int32_t life = -1, mx = -1;
    int r = sora_totk_enemy_life(WO.test_actor, WO.test_id, &life, &mx);
    if (r < 0) {
        LOG("[world] TEST %s: %s left the world / is going away %.2f s after the call", WO.test_how, WO.test_name, t - WO.test_t0);
        WO.test_state = 3;
        return;
    }
    if (life != WO.test_life) LOG("[world] TEST %s: %s life %d -> %d (max %d) at %.2f s", WO.test_how, WO.test_name, WO.test_life, life, mx, t - WO.test_t0), WO.test_life = life;
    if (WO.test_state == 1 && t - WO.test_t0 > 1) {
        wo_calc_diag("object 1 s later", WO.test_actor);
        wo_calc_diag("creature 1 s later", wo_creature());
        WO.test_state = 2;
    }
    if (t - WO.test_t0 > 6) {
        LOG("[world] TEST %s: %s still in the world after 6 s, life %d / %d", WO.test_how, WO.test_name, life, mx);
        WO.test_state = 3;
    }
}

// (s324 worldobj2, log only: TOTK_SORA_WORLDOBJ_LOG=1) after a breakable / log / barrel / switch hit, that object for 4 s: its life,
// its leaving the world, and after a chop the loaded Obj_FireWoodBundle count (TotK's Bundle of Wood) before vs now
static struct { uint64_t actor; uint32_t id; char kind; double t0; int32_t life; int wood0, gone; char name[WO_NAME]; } WOW[4];
static int wo_wood_count(void) { return WO.finds ? WO.finds("FireWoodBundle", NULL, NULL, NULL, 64) : -1; }
static void wo_watch_add(const WoObj *o) {
    if (!WO.log) return;
    int pick = 0;
    for (int i = 0; i < 4; i++) {
        if (WOW[i].actor == o->e.actor) { pick = i; break; }
        if (!WOW[i].actor || WOW[i].t0 < WOW[pick].t0) pick = i;
    }
    WOW[pick].actor = o->e.actor, WOW[pick].id = o->e.id, WOW[pick].kind = o->row->kind, WOW[pick].t0 = sora_totk_world_s();
    WOW[pick].life = o->e.life, WOW[pick].gone = 0, WOW[pick].wood0 = wo_wood_count();
    snprintf(WOW[pick].name, sizeof WOW[pick].name, "%s", o->e.name);
}
static void wo_watch_tick(double t) {
    for (int i = 0; i < 4; i++) {
        if (!WOW[i].actor) continue;
        int32_t life = -1, mx = -1;
        if (!WOW[i].gone) {
            if (sora_totk_enemy_life(WOW[i].actor, WOW[i].id, &life, &mx) < 0)
                WOW[i].gone = 1, LOG("[world] watch: %c %s id %u left the world / is going away %.2f s after the hit", WOW[i].kind,
                                     WOW[i].name, WOW[i].id, t - WOW[i].t0);
            else if (life != WOW[i].life)
                LOG("[world] watch: %c %s id %u life %d -> %d (max %d) %.2f s after the hit", WOW[i].kind, WOW[i].name, WOW[i].id,
                    WOW[i].life, life, mx, t - WOW[i].t0), WOW[i].life = life;
        }
        if (t - WOW[i].t0 > 4) {
            LOG("[world] watch: %c %s id %u after 4 s: %s, life %d; Obj_FireWoodBundle loaded %d -> %d", WOW[i].kind, WOW[i].name,
                WOW[i].id, WOW[i].gone ? "gone" : "still in the world", WOW[i].life, WOW[i].wood0, wo_wood_count());
            WOW[i].actor = 0;
        }
    }
}

// every update in free play (sora_totk.c, after seek_tick): the lazy start, the test aid, the census
static void world_tick(unsigned wf, double t) {
    if (!WO.inited) {
        world_init();
        if (WO.ready) g_hit_world = wo_blade, g_mg_world = wo_spell;
    }
    if (!WO.ready || wf) return;
    wo_test_tick(t);
    wo_watch_tick(t);
    // (s324 worldobj2) LoK linkpos_trunks lists trunks every frame (their settle age): here one 14 m read every 0.5 s
    static double next_trunks;
    static unsigned tr_n;
    static double tr_us, tr_max;   // (log only: what that read costs)
    if (WO.logchop && t >= next_trunks) {
        LARGE_INTEGER f, a, b;
        QueryPerformanceFrequency(&f), QueryPerformanceCounter(&a);
        next_trunks = t + 0.5, wo_list_fill(14.0f);
        QueryPerformanceCounter(&b);
        double us = (double)(b.QuadPart - a.QuadPart) * 1e6 / (double)f.QuadPart;
        tr_n++, tr_us += us, tr_max = us > tr_max ? us : tr_max;
    }
    static double next;
    if (!WO.log || t < next) return;
    next = t + 5;
    int n = wo_list_fill(40.0f);
    char out[900];
    int k = snprintf(out, sizeof out, "[world] census %.1f s: %d table objects within 40 m", t, n);
    for (int i = 0; i < n && i < 14 && k < (int)sizeof out - 90; i++)
        k += snprintf(out + k, sizeof out - (size_t)k, "; %c %s %.1f m life %d/%d", WO.o[i].row->kind, WO.o[i].e.name, WO.o[i].e.dist,
                      WO.o[i].e.life, WO.o[i].e.max_life);
    LOG("%s", out);
    // (s324 worldobj2, TOTK_SORA_WORLDOBJ_LOG_R) every loaded barrel / switch / trunk / wood bundle
    if (WO.log_r > 0 && WO.finds && WO.mem) {
        static const char *const PART[] = {"BarrelBomb", "SwitchHit", "_Trunk", "FireWoodBundle"};
        float lp[3];
        sora_totk_link_pos(lp);
        k = snprintf(out, sizeof out, "[world] census %.1f s, loaded actors by name part (nearest; within %.0f m):", t, WO.log_r);
        for (int p = 0; p < 4; p++) {
            uint64_t a[64];
            uint32_t ids[64];
            char nm[64][48];
            int m = WO.finds(PART[p], a, ids, nm, 64), in_r = 0, best = -1;
            float bd = 1e30f;
            for (int i = 0; i < m; i++) {
                float q[3];
                if (WO.mem(a[i] + 0x2b4, q, sizeof q) != 1) continue;   // (exe ACT_POS, runtime/sora_world_win.c)
                float dd = sqrtf((q[0] - lp[0]) * (q[0] - lp[0]) + (q[1] - lp[1]) * (q[1] - lp[1]) + (q[2] - lp[2]) * (q[2] - lp[2]));
                in_r += dd <= WO.log_r;
                if (dd < bd) bd = dd, best = i;
            }
            k += snprintf(out + k, sizeof out - (size_t)k, " %s %d (%d near)%s%s%s", PART[p], m, in_r, best >= 0 ? " " : "",
                          best >= 0 ? nm[best] : "", best >= 0 ? "" : ";");
            if (best >= 0) k += snprintf(out + k, sizeof out - (size_t)k, " %.1f m;", bd);
        }
        LOG("%s", out);
    }
    LOG("[world] so far: %u breakable, %u tree, %u log (%u at a wall contact), %u barrel, %u switch hits (%u wore Link's weapon); trunk "
        "reads %u, mean %.0f us, max %.0f us", WO.n_brk, WO.n_tree, WO.n_chop, WO.n_chop_at, WO.n_barrel, WO.n_sw, WO.n_wear, tr_n,
        tr_n ? tr_us / tr_n : 0.0, tr_max);
}
#endif   // WO_HOST
