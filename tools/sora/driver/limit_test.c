// Host test of tools/sora/driver/sora_totk_limit.h + sora_totk_kbthrow.h (Limit Form's commands + effects, LoK's aimed Keyblade
// throw) after they started compiling LoK's own rules (sw-a41 runtime/sora_limit_core.h + sora_kbthrow_core.h, s321 share4),
// no game. DIFFERENTIAL: the pinned pre-share Tears files (limit_old_s321.inc + kbthrow_old_s321.inc, sora-totk c43f0a9) and
// today's files run side by side in two copies of a stub world (Sora's motion / form / MP / menu / pad, enemies that move,
// take the damage a frame later and come back, a lock target, the camera, fx / SE handles, settings from a made-up cmd.json /
// atkp.json): every update every call out (each log line, fx / SE / damage / hit / weapon-draw call with exact %a floats) and
// the whole state (LM, the 32 flights, LF + its fx, KT, the thrown blade, the menu, the page, the hooks, counters) must match.
// Build + run: sh tools/sora/driver/limit_test.sh [out dir] [scenarios]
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
#pragma clang diagnostic ignored "-Wunused-but-set-variable"
#undef __declspec
#define __declspec(x)
typedef void *HMODULE;
static void *stub_proc(const char *name);
#define GetModuleHandleA(x) ((HMODULE)0)
#define GetProcAddress(m, n) stub_proc(n)

// ---------------------------------------------------------------- the types the driver gives these files
#define KH_SCALE 0.01f
#define POSE_BUF_BONES 256
#define PAD_Y (1ull << 3)
enum { SP_NONE, SP_ATTACK, SP_MAGIC, SP_ITEM, SP_DRIVE };
#define SP_LIMIT 6
enum { PH_GROUND, PH_AIR };
enum { FM_BASE, FM_CHANGE, FM_FORM };
enum { FORM_VALOR, FORM_WISDOM, FORM_LIMIT, FORM_MASTER, FORM_FINAL, FORM_N };
static uint64_t g_mg_face[4] = {1ull << 0, 1ull << 1, 1ull << 2, 1ull << 3};
#define MG_A (g_mg_face[0])
#define MG_B (g_mg_face[1])
#define MG_X (g_mg_face[2])
#define MG_Y (g_mg_face[3])
#define MG_LEFT (1ull << 12)
#define MG_UP (1ull << 13)
#define MG_RIGHT (1ull << 14)
#define MG_DOWN (1ull << 15)
typedef struct { uint16_t slot, frames, nft, key; const uint8_t *ft; } Mot;
typedef struct SoraTotkEnemy {
    uint64_t actor;
    uint32_t id;
    int32_t state;
    float pos[3];
    float dist;
    int32_t life, max_life;
    char name[48];
} SoraTotkEnemy;
typedef struct SoraHudPage {
    uint32_t size;
    int32_t sub, sub_cursor, n_sub;
    uint8_t sub_label[8], sub_state[8], top_state[4];
    int32_t shortcut;
    int8_t sc_label[4];
    uint8_t sc_state[4];
} SoraHudPage;
typedef struct { uint64_t actor; uint32_t id; float d[2], dy, hd, radius, height; int32_t life; } Target;
typedef struct { bool own; float face, link_at; } TgtFace;
typedef struct { int ok; } PjTab;
typedef struct { SoraTotkEnemy e; int pending; int dead_for; } En;

typedef struct {
    struct { int motion, ph; float clock, face; const Mot *mot; bool hold; } S_;
    struct { int special, d74, d75; bool hit, air, air_done, after; int swing; uint64_t win_said; } A_;
    struct { int cursor, sub, sub_cursor; bool shortcut; float dead; } M_;
    struct { float mp, mp_max, charge, charge_total; } MP_;
    struct { int st, form, actor[FORM_N]; } FM_;
    struct { const char *dir; int c_power; } DV_;
    struct { bool hand; } GH_;
    struct { uint32_t size; uint64_t held, pressed; } g_pad_;
    bool g_pad_ok_;
    void (*g_pad_filter_)(void);
    void (*g_mg_sub_tick_)(uint64_t *press);
    void (*g_mg_page_hook_)(SoraHudPage *pg);
    bool (*g_mg_magic_open_)(uint64_t *press);
    uint64_t (*g_combo_block_extra_)(void);
    float g_gblend_;
    struct { uint64_t actor; } g_tl_;
    Target g_tg_[32];
    int g_ntg_;
    TgtFace g_tf_;
    struct { uint64_t actor; uint32_t id; double at; int said; char name[48]; } g_dead_[8];
    unsigned g_hits_n_, g_kills_n_, g_hits_refused_;
    void (*g_on_blade_hit_)(int atkp);
    int (*g_ah_pre_)(const SoraTotkEnemy *e, int kind, int atkp, int *react, int *kb1, int *kb2);
    void (*g_ah_post_)(const SoraTotkEnemy *e, const float from[3], int react, int kb1, int kb2, const char *what);
    int g_kt_pose_actor_, g_combo_on_;
    float g_mp_charge_time_;
    // the stub world
    En en[8];
    int nen;
    float feet[3], link_face, cam[3];
    double t;
    uint32_t rng;
    int fxn, sen;
    bool hurt, roll, guard, swing_ok, cam_ok;
    char log[1 << 17];
    size_t logn;
} World;
static World g_w[2];
static int g_side;   // 0 = the pinned old files, 1 = today's
#define S (g_w[g_side].S_)
#define A (g_w[g_side].A_)
#define M (g_w[g_side].M_)
#define MP (g_w[g_side].MP_)
#define FM (g_w[g_side].FM_)
#define DV (g_w[g_side].DV_)
#define GH (g_w[g_side].GH_)
#define g_pad (g_w[g_side].g_pad_)
#define g_pad_ok (g_w[g_side].g_pad_ok_)
#define g_pad_filter (g_w[g_side].g_pad_filter_)
#define g_mg_sub_tick (g_w[g_side].g_mg_sub_tick_)
#define g_mg_page_hook (g_w[g_side].g_mg_page_hook_)
#define g_mg_magic_open (g_w[g_side].g_mg_magic_open_)
#define g_combo_block_extra (g_w[g_side].g_combo_block_extra_)
#define g_gblend (g_w[g_side].g_gblend_)
#define g_tl (g_w[g_side].g_tl_)
#define g_tg (g_w[g_side].g_tg_)
#define g_ntg (g_w[g_side].g_ntg_)
#define g_tf (g_w[g_side].g_tf_)
#define g_dead (g_w[g_side].g_dead_)
#define g_hits_n (g_w[g_side].g_hits_n_)
#define g_kills_n (g_w[g_side].g_kills_n_)
#define g_hits_refused (g_w[g_side].g_hits_refused_)
#define g_on_blade_hit (g_w[g_side].g_on_blade_hit_)
#define g_ah_pre (g_w[g_side].g_ah_pre_)
#define g_ah_post (g_w[g_side].g_ah_post_)
#define g_kt_pose_actor (g_w[g_side].g_kt_pose_actor_)
#define g_combo_on (g_w[g_side].g_combo_on_)
#define g_mp_charge_time (g_w[g_side].g_mp_charge_time_)
#define W (g_w[g_side])

__attribute__((format(printf, 1, 2))) static void side_log(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    size_t room = sizeof W.log - W.logn;
    int n = vsnprintf(W.log + W.logn, room, fmt, a);
    va_end(a);
    if (n > 0) W.logn += (size_t)n < room ? (size_t)n : room - 1;
    if (W.logn + 1 < sizeof W.log) W.log[W.logn++] = '\n', W.log[W.logn] = 0;
}
#define LOG(...) side_log(__VA_ARGS__)
static uint32_t side_rand(void) { W.rng = W.rng * 1103515245u + 12345u; return (W.rng >> 8) & 0x7fff; }
#define rand() ((int)side_rand())

// ---------------------------------------------------------------- the scenario (one for both sides)
static struct {
    char cfg[16][2][80];
    int ncfg;
    uint64_t mot_missing;   // bit (id - 200): mot_of NULL
    uint32_t kt_missing;    // bit (id - 231) * 4 + var: not in limit_motion.bin
    uint32_t slot_missing;  // bit (id - 231): the Limit actor has no frames for that motion
    int kt_nmots_zero, actor_load_fail, pose_ok, bones, pj_ok, cost_col, procs_missing;
    int cost[4], pow[3];
    int fx_missing_el;      // limit_fx_<el> with this el: no fx
    int se_missing;         // sora_sfx_id: < 0 for names with this length parity
} SC;
static const char *sora_totk_cfg(const char *k) {
    for (int i = 0; i < SC.ncfg; i++)
        if (!strcmp(SC.cfg[i][0], k)) return SC.cfg[i][1];
    return NULL;
}

// the motions: Limit's chains + 231..234 + a swing + idle; frame-trigger rows (u16 frame, u8 id, u8 0, i16 param, u16 0)
#define ROW(f, id, p) (uint8_t)((f) & 255), (uint8_t)((f) >> 8), (uint8_t)(id), 0, (uint8_t)((p) & 255), (uint8_t)(((p) >> 8) & 255), 0, 0
static const uint8_t FT_A[] = {ROW(0, 1, 21), ROW(3, 1, 26), ROW(5, 2, 7), ROW(9, 9, 0), ROW(12, 1, 33), ROW(14, 1, 99), ROW(20, 1, 55)};
static const uint8_t FT_B[] = {ROW(0, 1, 41), ROW(2, 7, 0), ROW(4, 1, 48), ROW(6, 1, 52), ROW(8, 9, 0), ROW(9, 1, 57), ROW(30, 1, 58)};
static const uint8_t FT_C[] = {ROW(1, 9, 0), ROW(1, 1, 38), ROW(7, 1, 49), ROW(11, 7, 0), ROW(13, 1, 50), ROW(16, 1, 47), ROW(27, 9, 0)};
static const uint8_t FT_D[] = {ROW(0, 9, 0), ROW(6, 1, 29), ROW(10, 1, 22), ROW(18, 9, 0), ROW(19, 1, 54)};
static Mot g_mots[48];   // index id - 200 (0..47)
static Mot g_idle = {1, 40, 0, 0, NULL}, g_swing = {50, 24, 3, 0, FT_A};
static const Mot *mot_of(int id) {
    if (id < 200 || id >= 248 || (SC.mot_missing >> (id - 200) & 1) || !g_mots[id - 200].frames) return NULL;
    return &g_mots[id - 200];
}
static void mots_build(uint32_t seed) {
    static const int ids[] = {211, 212, 213, 221, 222, 223, 224, 225, 226, 227, 231, 232, 233, 234, 241, 242, 243, 244, 245, 246, 247};
    memset(g_mots, 0, sizeof g_mots);
    for (size_t i = 0; i < sizeof ids / sizeof *ids; i++) {
        int id = ids[i];
        Mot *m = &g_mots[id - 200];
        seed = seed * 1664525u + 1013904223u;
        m->slot = (uint16_t)(id == 241 ? 984 : 900 + id - 200);
        m->frames = (uint16_t)(14 + (seed >> 20) % 30);
        static const uint8_t *fts[] = {FT_A, FT_B, FT_C, FT_D};
        static const int nfts[] = {7, 7, 7, 5};
        int k = (int)((seed >> 12) % 5);
        m->ft = k < 4 ? fts[k] : NULL, m->nft = (uint16_t)(k < 4 ? nfts[k] : 0);
    }
}
static const Mot *mot_find(const Mot *t, int n, int key) {
    for (int i = 0; i < n; i++)
        if (t[i].key == key) return &t[i];
    return NULL;
}
static int mot_file_load(const char *path, Mot *out, int max) {
    if (SC.kt_nmots_zero) return 0;
    int n = 0;
    for (int id = 231; id <= 234; id++)
        for (int var = 0; var < 4 && n < max; var++) {
            if (SC.kt_missing >> ((id - 231) * 4 + var) & 1) continue;
            const Mot *g = &g_mots[id - 200];
            out[n] = *g, out[n].key = (uint16_t)(id * 4 + var), out[n].slot = (uint16_t)(g->slot + 40 * var), n++;
        }
    return n;
}
int sora_draw_actor_load(const char *model_path, const char *pose_path) { return SC.actor_load_fail ? -1 : 7; }
static int sora_draw_actor_slot_frames(int id, int slot) {
    for (int k = 0; k < 4; k++)
        if ((SC.slot_missing >> k & 1) && (slot - (900 + 31 + k)) % 40 == 0 && slot >= 931) return 0;
    return 30;
}
static int sora_draw_bone_count(void) { return SC.bones; }
static bool sora_draw_slot_pose(int slot, float clock, float *out) {
    if (!SC.pose_ok || slot % 3 == 0) return false;
    for (int b = 0; b < POSE_BUF_BONES; b++)
        for (int c = 0; c < 12; c++) out[b * 12 + c] = (float)((b * 7 + c * 3 + slot) % 50) * 0.5f + clock * 0.25f - 10.0f;
    return true;
}
static double sora_totk_world_s(void) { return W.t; }
static int sora_totk_camera(double eye[3], double target[3], float *fovy) {
    if (!W.cam_ok) return 0;
    for (int c = 0; c < 3; c++) eye[c] = W.feet[c], target[c] = W.feet[c] + W.cam[c];
    return 1;
}
static int sora_totk_enemies(SoraTotkEnemy *out, int max, float radius) {
    int n = 0;
    for (int i = 0; i < W.nen && n < max; i++) {
        En *e = &W.en[i];
        if (e->dead_for > 0 && e->dead_for <= 8) continue;   // (a dead enemy stays listed, life 0, for its first frames: the game's dying)
        float dx = e->e.pos[0] - W.feet[0], dy = e->e.pos[1] - W.feet[1], dz = e->e.pos[2] - W.feet[2], d = sqrtf(dx * dx + dy * dy + dz * dz);
        if (d > radius) continue;
        out[n] = e->e, out[n].dist = d, n++;
    }
    return n;
}
static En *en_of(uint64_t actor, uint32_t id) {
    for (int i = 0; i < W.nen; i++)
        if (W.en[i].e.actor == actor && W.en[i].e.id == id) return &W.en[i];
    return NULL;
}

// ---- the calls out (each logged with exact floats)
static int sora_fx_event(const char *name, const float pos[3], float yaw, float scale) {
    int h = -1;
    if (!(SC.fx_missing_el && !strncmp(name, "limit_fx_", 9) && atoi(name + 9) == SC.fx_missing_el)) h = ++W.fxn;
    LOG("stub fx_event %s %a %a %a yaw %a scale %a -> %d", name, pos[0], pos[1], pos[2], yaw, scale, h);
    return h;
}
static bool dv_fx_alive(int h) { bool a = h >= 0 && (h % 5 != 0 || W.fxn - h < 40); LOG("stub fx_alive %d -> %d", h, a); return a; }
static void dv_fx_move(int h, const float p[3], float yaw) { if (h >= 0) LOG("stub fx_move %d %a %a %a %a", h, p[0], p[1], p[2], yaw); }
static void dv_fx_kill(int h) { if (h >= 0) LOG("stub fx_kill %d", h); }
static void dv_fx_fadeout(int h, float f) { if (h >= 0) LOG("stub fx_fadeout %d %a", h, f); }
static int sora_sfx_id(const char *name) { return (int)(strlen(name) % 2) == SC.se_missing ? -1 : (int)strlen(name); }
static int sora_sfx_event(const char *name, float gain) {
    int v = sora_sfx_id(name) >= 0 || !strcmp(name, "error") ? ++W.sen : -1;
    LOG("stub sfx_event %s %a -> %d", name, gain, v);
    return v;
}
int sora_sfx_hit(int atkp_row, float gain, const float pos[3]) {
    LOG("stub sfx_hit %d %a %a %a %a", atkp_row, gain, pos[0], pos[1], pos[2]);
    return 1;
}
#define MG_SFX(name) ((void)sora_sfx_event((name), 1.0f))
static void sfx_motion(float prev, float clock) { LOG("stub sfx_motion %a %a (motion %d slot %d)", prev, clock, S.motion, S.mot ? S.mot->slot : -1); }
static void ll_finish(const char *what) { LOG("stub ll_finish %s", what); }
static void menu_executed(void) { M.dead = 8, M.sub = -1, M.cursor = 0, M.sub_cursor = 0; }
static bool mp_charging(void) { return MP.charge_total > 0; }
static int mp_change(int delta) {
    if (mp_charging()) {
        if (delta > 0) MP.charge -= (float)delta * 12.0f;
        if (MP.charge <= 0) MP.charge_total = 0, MP.mp = MP.mp_max;
        return 0;
    }
    float v = MP.mp + (float)delta;
    if (v < 0) {
        MP.mp = 0, MP.charge = MP.charge_total = g_mp_charge_time;
        return 1;
    }
    MP.mp = v > MP.mp_max ? MP.mp_max : v;
    return 0;
}
static void cast_tip(const float feet[3], float out[3]) {
    out[0] = feet[0] + sinf(S.face) * 50 * KH_SCALE, out[1] = feet[1] + 110 * KH_SCALE, out[2] = feet[2] + cosf(S.face) * 50 * KH_SCALE;
}
static bool hurt_owns(void) { return W.hurt; }
static bool roll_owns(void) { return W.roll; }
static bool guard_owns(void) { return W.guard; }
static bool swing_ok(int v) { return W.swing_ok && v != 3; }
static bool fm_in_form(void) { return FM.st != FM_BASE; }
static const Target *target_of(const Target *t, int n, uint64_t actor) {
    for (int i = 0; i < n; i++)
        if (t[i].actor == actor) return &t[i];
    return NULL;
}
static const Target *target_auto(const Target *t, int n, float face, float range) {
    LOG("stub target_auto face %a range %a", face, range);
    const Target *b = NULL;
    for (int i = 0; i < n; i++) {
        if (t[i].life <= 0 || t[i].hd > range) continue;
        if (t[i].d[0] * sinf(face) + t[i].d[1] * cosf(face) < 0) continue;
        if (!b || t[i].hd < b->hd) b = &t[i];
    }
    return b;
}
static int sl_hit(const SoraTotkEnemy *e, int power, char *why, int n) {
    int dmg = power * (3 + (int)(e->id % 4)) / 4;
    snprintf(why, (size_t)n, "stub sl_hit power %d id %u", power, e->id);
    LOG("stub sl_hit %s %u power %d -> %d", e->name, e->id, power, dmg);
    return dmg;
}
static int totk_flinch_damage(const SoraTotkEnemy *e, int dmg, float hx, float hz, int kind) {
    LOG("stub flinch %u dmg %d %a %a kind %d", e->id, dmg, hx, hz, kind);
    if (side_rand() % 50 == 0) return -1;
    int after = e->life - dmg < 0 ? 0 : e->life - dmg;
    En *w = en_of(e->actor, e->id);
    if (w) w->pending = after;   // (the game takes it a frame later)
    return after;
}
static void kill_watch(const SoraTotkEnemy *e) {
    for (int i = 0; i < 8; i++)
        if (!g_dead[i].actor) { g_dead[i].actor = e->actor, g_dead[i].id = e->id, g_dead[i].at = W.t; break; }
    LOG("stub kill_watch %u", e->id);
}
static void tl_on_hit(const SoraTotkEnemy *e, int after) { LOG("stub tl_on_hit %u %d", e->id, after); }
static void on_kill_hit(const SoraTotkEnemy *e) { LOG("stub on_kill_hit %u", e->id); }
static void totk_on_hit(uint64_t actor, uint32_t id, int dmg, const float dir[3], int kind, int atkp) {
    LOG("stub totk_on_hit %llx %u %d %a %a %a %d %d", (unsigned long long)actor, id, dmg, dir[0], dir[1], dir[2], kind, atkp);
}
static void stub_blade_hit(int atkp) { LOG("stub on_blade_hit %d", atkp); }
static int stub_ah_pre(const SoraTotkEnemy *e, int kind, int atkp, int *react, int *kb1, int *kb2) {
    LOG("stub ah_pre %u %d %d %d %d %d", e->id, kind, atkp, *react, *kb1, *kb2);
    *react = 5 + kind, *kb1 = atkp % 100;
    return kind + (int)(e->id % 2);
}
static void stub_ah_post(const SoraTotkEnemy *e, const float from[3], int react, int kb1, int kb2, const char *what) {
    LOG("stub ah_post %u %a %a %a %d %d %d %s", e->id, from[0], from[1], from[2], react, kb1, kb2, what);
}
// cmd.json / atkp.json through the params reader (made-up numbers)
static bool pj_load_table(const char *dir, const char *name, PjTab *t, char *why, size_t wn) {
    LOG("stub pj_load_table %s %s", dir, name);
    t->ok = SC.pj_ok;
    if (!SC.pj_ok) snprintf(why, wn, "stub: no %s", name);
    return SC.pj_ok;
}
static int pj_col(const PjTab *t, const char *name) { return !strcmp(name, "Id") ? 0 : !strcmp(name, "Cost") ? SC.cost_col : -1; }
static int pj_find(const PjTab *t, int a, double va, int b, double vb, int nth) {
    static const int cmds[4] = {698, 701, 704, 683};
    for (int i = 0; i < 4; i++)
        if (va == cmds[i]) return i;
    return -1;
}
static double pj_at(const PjTab *t, int row, int col) { return row < 0 || SC.cost[row] < 0 ? NAN : SC.cost[row]; }
static void pj_free(PjTab *t) { t->ok = 0; }
static int dv_atkp(int id, int sub, int nth, int col) { return id == 1866 ? SC.pow[0] : id == 1867 ? SC.pow[1] : id == 1862 ? SC.pow[2] : -1; }
// the exe's exports (by name)
static void stub_weapon_at(int actor, const float *pos, float spin, float scale) {
    if (pos) LOG("stub weapon_at %d %a %a %a spin %a scale %a", actor, pos[0], pos[1], pos[2], spin, scale);
    else LOG("stub weapon_at %d hand", actor);
}
static int stub_body(void) { return 3 + (int)(W.t * 0.7) % 2; }
static void stub_test_press(uint64_t b, int n) { LOG("stub test_press %llx %d", (unsigned long long)b, n); g_pad.held = b, g_pad.pressed |= b; }
static int stub_fx_alive(int h) { return h % 3 != 0; }
static void stub_fx_move(int h, const float *p, float yaw) { LOG("stub X fx_move %d %a %a %a %a", h, p[0], p[1], p[2], yaw); }
static void stub_fx_kill(int h) { LOG("stub X fx_kill %d", h); }
static void *stub_proc(const char *n) {
    static const struct { const char *n; void *f; } T[] = {{"sora_draw_actor_weapon_at", (void *)stub_weapon_at}, {"sora_draw_body", (void *)stub_body},
        {"sora_fx_alive", (void *)stub_fx_alive}, {"sora_fx_move", (void *)stub_fx_move}, {"sora_fx_kill", (void *)stub_fx_kill},
        {"sora_totk_test_press", (void *)stub_test_press}};
    for (int i = 0; i < 6; i++)
        if (!strcmp(T[i].n, n)) return (SC.procs_missing >> i & 1) ? NULL : T[i].f;
    return NULL;
}
// the earlier hooks (magic.h's filter / sub page / page) the Limit chains onto
static void stub_mg_filter(void) { LOG("stub mg_filter pressed %llx", (unsigned long long)g_pad.pressed); }
static void stub_mg_sub(uint64_t *press) { LOG("stub mg_sub %d %llx", M.sub, (unsigned long long)*press); M.sub = -1; }
static void stub_mg_page(SoraHudPage *pg) { pg->top_state[0] = 0, pg->top_state[1] = 5, pg->top_state[2] = 2; }
static uint64_t stub_block(void) { return 1ull << 20; }

// ---------------------------------------------------------------- the pinned pre-share files, every name with o_
#define KT o_KT
#define KTT o_KTT
#define KTX o_KTX
#define KT_AIM o_KT_AIM
#define KT_CATCH o_KT_CATCH
#define KT_OFF o_KT_OFF
#define KT_THROW o_KT_THROW
#define KtShot o_KtShot
#define LF o_LF
#define LF_EL o_LF_EL
#define LM o_LM
#define LMA_JUDGMENT o_LMA_JUDGMENT
#define LMA_NONE o_LMA_NONE
#define LMA_RAID o_LMA_RAID
#define LMA_SHOTS o_LMA_SHOTS
#define LM_ATKP o_LM_ATKP
#define LM_CMDS o_LM_CMDS
#define LmCmd o_LmCmd
#define LmShot o_LmShot
#define LmStep o_LmStep
#define g_kt_aim3d o_g_kt_aim3d
#define g_kt_cone o_g_kt_cone
#define g_kt_hits o_g_kt_hits
#define g_kt_log o_g_kt_log
#define g_kt_mots o_g_kt_mots
#define g_kt_mp o_g_kt_mp
#define g_kt_nmots o_g_kt_nmots
#define g_kt_on o_g_kt_on
#define g_kt_out o_g_kt_out
#define g_kt_pct o_g_kt_pct
#define g_kt_power o_g_kt_power
#define g_kt_prev_block o_g_kt_prev_block
#define g_kt_prev_filter o_g_kt_prev_filter
#define g_kt_refused o_g_kt_refused
#define g_kt_shot o_g_kt_shot
#define g_kt_test o_g_kt_test
#define g_kt_throws o_g_kt_throws
#define g_lf o_g_lf
#define g_lf_pose o_g_lf_pose
#define g_lf_said_fx o_g_lf_said_fx
#define g_lf_said_se o_g_lf_said_se
#define g_lm_auto o_g_lm_auto
#define g_lm_cost o_g_lm_cost
#define g_lm_fin o_g_lm_fin
#define g_lm_hits o_g_lm_hits
#define g_lm_log o_g_lm_log
#define g_lm_ok o_g_lm_ok
#define g_lm_pow o_g_lm_pow
#define g_lm_prev_filter o_g_lm_prev_filter
#define g_lm_prev_page o_g_lm_prev_page
#define g_lm_prev_sub o_g_lm_prev_sub
#define g_lm_raid_pct o_g_lm_raid_pct
#define g_lm_runs o_g_lm_runs
#define g_lm_shot_pct o_g_lm_shot_pct
#define g_lm_test o_g_lm_test
#define g_lm_test_at o_g_lm_test_at
#define g_lm_test_i o_g_lm_test_i
#define g_lm_weapon_at o_g_lm_weapon_at
#define g_lm_weapon_tried o_g_lm_weapon_tried
#define g_lms o_g_lms
#define kbthrow_chain o_kbthrow_chain
#define kbthrow_init o_kbthrow_init
#define kbthrow_post o_kbthrow_post
#define kbthrow_pre o_kbthrow_pre
#define kbthrow_rest o_kbthrow_rest
#define kbthrow_unload o_kbthrow_unload
#define kg_init o_kg_init
#define kg_tick o_kg_tick
#define kt_after o_kt_after
#define kt_atkp_value o_kt_atkp_value
#define kt_blade_hand o_kt_blade_hand
#define kt_block_extra o_kt_block_extra
#define kt_cam_fwd o_kt_cam_fwd
#define kt_chain o_kt_chain
#define kt_col_index o_kt_col_index
#define kt_cone_keep o_kt_cone_keep
#define kt_dead o_kt_dead
#define kt_end o_kt_end
#define kt_first_hit o_kt_first_hit
#define kt_flight o_kt_flight
#define kt_fly o_kt_fly
#define kt_frame_trigger o_kt_frame_trigger
#define kt_hit o_kt_hit
#define kt_home o_kt_home
#define kt_mot o_kt_mot
#define kt_pad_filter o_kt_pad_filter
#define kt_play o_kt_play
#define kt_power o_kt_power
#define kt_read_file o_kt_read_file
#define kt_shot_kill o_kt_shot_kill
#define kt_spawn o_kt_spawn
#define kt_test_tick o_kt_test_tick
#define kt_touch o_kt_touch
#define lf_drop o_lf_drop
#define lf_pos o_lf_pos
#define lf_spawn_el o_lf_spawn_el
#define lf_tick o_lf_tick
#define limit_init o_limit_init
#define limit_pre o_limit_pre
#define limit_rest o_limit_rest
#define limit_tick o_limit_tick
#define lm_abort o_lm_abort
#define lm_blade_hand o_lm_blade_hand
#define lm_chain o_lm_chain
#define lm_dead o_lm_dead
#define lm_end o_lm_end
#define lm_frame o_lm_frame
#define lm_frame_trigger o_lm_frame_trigger
#define lm_hit o_lm_hit
#define lm_in_limit o_lm_in_limit
#define lm_magic_open o_lm_magic_open
#define lm_pad_filter o_lm_pad_filter
#define lm_page o_lm_page
#define lm_play_step o_lm_play_step
#define lm_request o_lm_request
#define lm_row_state o_lm_row_state
#define lm_shot_new o_lm_shot_new
#define lm_shots_kill o_lm_shots_kill
#define lm_spawn o_lm_spawn
#define lm_sub_tick o_lm_sub_tick
#define lm_test_tick o_lm_test_tick
#define lm_top_label o_lm_top_label
#define lm_top_state o_lm_top_state
#include "limit_old_s321.inc"
#include "kbthrow_old_s321.inc"
#undef KT
#undef KTT
#undef KTX
#undef KT_AIM
#undef KT_CATCH
#undef KT_OFF
#undef KT_THROW
#undef KtShot
#undef LF
#undef LF_EL
#undef LM
#undef LMA_JUDGMENT
#undef LMA_NONE
#undef LMA_RAID
#undef LMA_SHOTS
#undef LM_ATKP
#undef LM_CMDS
#undef LmCmd
#undef LmShot
#undef LmStep
#undef g_kt_aim3d
#undef g_kt_cone
#undef g_kt_hits
#undef g_kt_log
#undef g_kt_mots
#undef g_kt_mp
#undef g_kt_nmots
#undef g_kt_on
#undef g_kt_out
#undef g_kt_pct
#undef g_kt_power
#undef g_kt_prev_block
#undef g_kt_prev_filter
#undef g_kt_refused
#undef g_kt_shot
#undef g_kt_test
#undef g_kt_throws
#undef g_lf
#undef g_lf_pose
#undef g_lf_said_fx
#undef g_lf_said_se
#undef g_lm_auto
#undef g_lm_cost
#undef g_lm_fin
#undef g_lm_hits
#undef g_lm_log
#undef g_lm_ok
#undef g_lm_pow
#undef g_lm_prev_filter
#undef g_lm_prev_page
#undef g_lm_prev_sub
#undef g_lm_raid_pct
#undef g_lm_runs
#undef g_lm_shot_pct
#undef g_lm_test
#undef g_lm_test_at
#undef g_lm_test_i
#undef g_lm_weapon_at
#undef g_lm_weapon_tried
#undef g_lms
#undef kbthrow_chain
#undef kbthrow_init
#undef kbthrow_post
#undef kbthrow_pre
#undef kbthrow_rest
#undef kbthrow_unload
#undef kg_init
#undef kg_tick
#undef kt_after
#undef kt_atkp_value
#undef kt_blade_hand
#undef kt_block_extra
#undef kt_cam_fwd
#undef kt_chain
#undef kt_col_index
#undef kt_cone_keep
#undef kt_dead
#undef kt_end
#undef kt_first_hit
#undef kt_flight
#undef kt_fly
#undef kt_frame_trigger
#undef kt_hit
#undef kt_home
#undef kt_mot
#undef kt_pad_filter
#undef kt_play
#undef kt_power
#undef kt_read_file
#undef kt_shot_kill
#undef kt_spawn
#undef kt_test_tick
#undef kt_touch
#undef lf_drop
#undef lf_pos
#undef lf_spawn_el
#undef lf_tick
#undef limit_init
#undef limit_pre
#undef limit_rest
#undef limit_tick
#undef lm_abort
#undef lm_blade_hand
#undef lm_chain
#undef lm_dead
#undef lm_end
#undef lm_frame
#undef lm_frame_trigger
#undef lm_hit
#undef lm_in_limit
#undef lm_magic_open
#undef lm_pad_filter
#undef lm_page
#undef lm_play_step
#undef lm_request
#undef lm_row_state
#undef lm_shot_new
#undef lm_shots_kill
#undef lm_spawn
#undef lm_sub_tick
#undef lm_test_tick
#undef lm_top_label
#undef lm_top_state
// ---------------------------------------------------------------- today's files (+ LoK's cores through -I)
#include "sora_totk_limit.h"
#include "sora_totk_kbthrow.h"
static void o_kg_init(void) { LOG("stub kg_init"); }
static void o_kg_tick(bool aim) { LOG("stub kg_tick %d", aim); }
static void kg_init(void) { LOG("stub kg_init"); }
static void kg_tick(bool aim) { LOG("stub kg_tick %d", aim); }

#define CALL(fn, ...) (g_side ? fn(__VA_ARGS__) : o_##fn(__VA_ARGS__))
#define CALL0(fn) (g_side ? fn() : o_##fn())

// ---------------------------------------------------------------- the state digest (P = o_ or nothing)
static char g_dg[2][1 << 15];
static size_t g_dgn;
__attribute__((format(printf, 1, 2))) static void dg(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    size_t room = sizeof g_dg[0] - g_dgn;
    int n = vsnprintf(g_dg[g_side] + g_dgn, room, fmt, a);
    va_end(a);
    if (n > 0) g_dgn += (size_t)n < room ? (size_t)n : room - 1;
}
static const char *fn_name(void *f) {
#define FN(x) if (f == (void *)x || f == (void *)o_##x) return #x;
    FN(lm_pad_filter) FN(kt_pad_filter) FN(lm_sub_tick) FN(lm_page) FN(lm_magic_open) FN(kt_block_extra)
#undef FN
    if (f == (void *)stub_mg_filter) return "mg_filter";
    if (f == (void *)stub_mg_sub) return "mg_sub";
    if (f == (void *)stub_mg_page) return "mg_page";
    if (f == (void *)stub_block) return "block";
    return f ? "?" : "-";
}
#define SHOT_COMMON(o) \
    dg(" %d%d a%d p%d %d n%d fx%d t%a l%a s%a u%a r%a sp%a %a %a %a d%a %a %a T%llx %u", o.on, o.back, o.atkp, o.power, o.pct, o.nhit, \
       o.fx, o.t, o.life, o.speed, o.turn, o.r, o.spin, o.pos[0], o.pos[1], o.pos[2], o.dir[0], o.dir[1], o.dir[2], \
       (unsigned long long)o.target, o.target_id); \
    for (int h = 0; h < o.nhit && h < 16; h++) dg(" h%llx", (unsigned long long)o.hit[h]);
#define DIG(P) do { \
    dg("LM %d%d%d%d%d c%d s%d r%d T%llx %u\n", P##LM.on, P##LM.queued, P##LM.spawned, P##LM.face, P##LM.live, P##LM.cmd, P##LM.step, P##LM.req, \
       (unsigned long long)P##LM.target, P##LM.target_id); \
    for (int i = 0; i < 32; i++) { dg("S%d k%d", i, P##g_lms[i].kind); SHOT_COMMON(P##g_lms[i]) dg("\n"); } \
    dg("LF %d %d %a %a %d %d %u fx%d se%d\n", P##LF.slot, P##LF.swing, P##LF.clock, P##LF.frames, P##LF.act, P##LF.logged, P##LF.spawned, \
       P##g_lf_said_fx, P##g_lf_said_se); \
    for (int i = 0; i < 24; i++) dg(" %d/%d", P##g_lf[i].h, P##g_lf[i].bone); \
    dg("\nlm %u %u %u ok%d c%d %d %d %d p%d %d %d a%d %d %d %d [%s] %d %a\n", P##g_lm_runs, P##g_lm_hits, P##g_lm_fin, P##g_lm_ok, P##g_lm_cost[0], \
       P##g_lm_cost[1], P##g_lm_cost[2], P##g_lm_cost[3], P##g_lm_pow[0], P##g_lm_pow[1], P##g_lm_pow[2], P##g_lm_auto, P##g_lm_shot_pct, \
       P##g_lm_raid_pct, P##g_lm_log, P##g_lm_test, P##g_lm_test_i, P##g_lm_test_at); \
    dg("KT %d %d%d%d%d T%llx %u d%a %a %a f%a %d v%d\n", P##KT.ph, P##KT.rel, P##KT.spawned, P##KT.armed, P##KT.locked, \
       (unsigned long long)P##KT.target, P##KT.target_id, P##KT.dir[0], P##KT.dir[1], P##KT.dir[2], P##KT.face, P##KT.live, P##KT.verb); \
    dg("KB"); SHOT_COMMON(P##g_kt_shot) dg(" out%d\n", P##g_kt_shot.out); \
    dg("kt %d %d %d %d %d %d %d %d pw%d n%d %u %u %u KTT %d %a %u body%d\n", P##g_kt_on, P##g_kt_mp, P##g_kt_pct, P##g_kt_out, P##g_kt_log, \
       P##g_kt_aim3d, P##g_kt_cone, P##g_kt_test, P##g_kt_power, P##g_kt_nmots, P##g_kt_throws, P##g_kt_hits, P##g_kt_refused, P##KTT.ph, \
       P##KTT.at, P##KTT.updates, P##KTX.blade_body); \
    dg("hooks %s %s %s %s %s %s %s %s\n", fn_name((void *)g_pad_filter), fn_name((void *)g_mg_sub_tick), fn_name((void *)g_mg_page_hook), \
       fn_name((void *)g_mg_magic_open), fn_name((void *)g_combo_block_extra), fn_name((void *)P##g_lm_prev_filter), \
       fn_name((void *)P##g_kt_prev_filter), fn_name((void *)P##g_kt_prev_block)); \
} while (0)
static void digest(void) {
    g_dgn = 0;
    g_dg[g_side][0] = 0;
    dg("S %d %d %a %a mot %d/%d/%d/%d %d A %d %d%d%d %d %llx M %d %d %d %a MP %a %a %a FM %d %d pad %llx %llx tf %d %a bl %a pa %d\n", S.motion, S.ph, S.clock,
       S.face, S.mot ? S.mot->slot : -1, S.mot ? S.mot->frames : -1, S.mot ? S.mot->key : -1, S.mot ? S.mot->nft : -1, S.hold, A.special, A.air, A.after, A.hit, A.swing, (unsigned long long)A.win_said, M.cursor, M.sub,
       M.sub_cursor, M.dead, MP.mp, MP.charge, MP.charge_total, FM.st, FM.form, (unsigned long long)g_pad.pressed,
       (unsigned long long)g_pad.held, g_tf.own, g_tf.face, g_gblend, g_kt_pose_actor);
    for (int i = 0; i < W.nen; i++) dg(" e%u %d %d %d", W.en[i].e.id, W.en[i].e.life, W.en[i].pending, W.en[i].dead_for);
    for (int i = 0; i < 8; i++) dg(" D%u", g_dead[i].id);
    dg(" n%u %u %u\n", g_hits_n, g_kills_n, g_hits_refused);
    if (g_side) DIG();
    else DIG(o_);
}

// ---------------------------------------------------------------- one update (sora_totk.c's order, simplified)
typedef struct {
    float kh, face_d, move[3], cam[3], en_move[8][3];
    uint64_t pressed, held;
    bool pad_ok, rest, unload, hit, revert, enter, air, hold, tf_clear, cam_ok, driven, refill, hurt, roll, guard, swing_ok, gh;
    int form, verb, lock, kill;
} In;
static void side_update(const In *in) {
    W.logn = 0, W.log[0] = 0;
    W.t += in->kh / 60.0;
    for (int i = 0; i < 8; i++) g_dead[i].actor = 0, g_dead[i].id = 0;
    for (int i = 0; i < W.nen; i++) {   // the world: last update's damage, the moves, a respawn
        En *e = &W.en[i];
        if (e->pending >= 0) e->e.life = e->pending, e->pending = -1;
        if (e->dead_for > 0 && --e->dead_for == 0) e->e.life = 40 + (int)(e->e.id % 7) * 20, e->e.id += 100;
        else if (e->e.life <= 0 && !e->dead_for) e->dead_for = 25;
        for (int c = 0; c < 3; c++) e->e.pos[c] += in->en_move[i][c];
        if (in->kill == i && !e->dead_for && e->e.life > 0) e->e.life = 0, e->dead_for = 25;   // (another kill: Link's, a fall, a bomb)
    }
    for (int c = 0; c < 3; c++) W.feet[c] += in->move[c], W.cam[c] = in->cam[c];
    W.link_face += in->face_d, W.cam_ok = in->cam_ok, W.hurt = in->hurt, W.roll = in->roll, W.guard = in->guard, W.swing_ok = in->swing_ok;
    GH.hand = in->gh, S.ph = in->air ? PH_AIR : PH_GROUND, S.hold = in->hold;
    if (in->refill) MP.mp = MP.mp_max, MP.charge = MP.charge_total = 0;
    if (MP.charge_total > 0 && (MP.charge -= in->kh) <= 0) MP.charge = MP.charge_total = 0, MP.mp = MP.mp_max;
    if (in->revert && FM.st == FM_FORM) {
        bool lim = FM.form == FORM_LIMIT;
        FM.st = FM_BASE;
        if (lim) CALL(limit_rest, "reverted");
    } else if (in->enter && FM.st == FM_BASE) FM.st = FM_FORM, FM.form = in->form;
    g_ntg = 0;
    for (int i = 0; i < W.nen && g_ntg < 32; i++) {
        En *e = &W.en[i];
        if (e->dead_for > 0 && e->dead_for <= 8) continue;
        Target *t = &g_tg[g_ntg++];
        memset(t, 0, sizeof *t);
        t->actor = e->e.actor, t->id = e->e.id, t->life = e->e.life;
        t->d[0] = (e->e.pos[0] - W.feet[0]) / KH_SCALE, t->d[1] = (e->e.pos[2] - W.feet[2]) / KH_SCALE;
        t->dy = -(e->e.pos[1] - W.feet[1]) / KH_SCALE - 90, t->hd = sqrtf(t->d[0] * t->d[0] + t->d[1] * t->d[1]);
    }
    g_tl.actor = in->lock >= 0 && in->lock < W.nen ? W.en[in->lock].e.actor : 0;
    if (in->tf_clear) g_tf.own = false;
    g_pad.pressed = in->pressed, g_pad.held = in->held, g_pad_ok = in->pad_ok;
    float clock_old = S.clock;
    if (in->rest) {
        CALL0(kbthrow_rest);
        CALL(limit_rest, "rest");
    } else {
        S.face = g_tf.own ? g_tf.face : W.link_face;
        CALL(kbthrow_pre, in->verb);
        CALL0(limit_pre);
        // combo_tick: the pad latch + its filters, the menu, a swing, the end check, the clock
        if (g_pad_filter) g_pad_filter();
        uint64_t *press = &g_pad.pressed;
        if (M.dead > 0) M.dead -= in->kh;
        if (M.sub >= 0) {
            if (g_mg_sub_tick) g_mg_sub_tick(press);
        } else {
            if (*press & MG_UP) M.cursor = (M.cursor + 3) % 4;
            if (*press & MG_DOWN) M.cursor = (M.cursor + 1) % 4;
            if ((*press & (MG_A | MG_RIGHT)) && M.cursor == 1 && g_mg_magic_open && !g_mg_magic_open(press)) LOG("stub: magic greyed");
        }
        SoraHudPage pg;
        memset(&pg, 0, sizeof pg);
        pg.sub = -1;
        if (g_mg_page_hook) g_mg_page_hook(&pg);
        LOG("stub page %d %d %d %d/%d/%d/%d %d/%d/%d/%d top %d %d %d %d label %d", pg.sub, pg.n_sub, pg.sub_cursor, pg.sub_label[0], pg.sub_label[1],
            pg.sub_label[2], pg.sub_label[3], pg.sub_state[0], pg.sub_state[1], pg.sub_state[2], pg.sub_state[3], pg.top_state[0], pg.top_state[1],
            pg.top_state[2], pg.top_state[3], CALL0(lm_top_label));
        if (g_combo_block_extra) LOG("stub block %llx", (unsigned long long)g_combo_block_extra());
        if ((*press & PAD_Y) && !A.special && swing_ok(in->verb) && S.ph == PH_GROUND)
            A.special = SP_ATTACK, S.motion = 100, S.mot = &g_swing, S.clock = 0, A.swing++, LOG("stub swing");
        if (A.special && S.mot && S.clock >= S.mot->frames) A.special = SP_NONE, A.after = true, LOG("stub attack_end motion %d", S.motion);
        if (in->hit && A.special) A.special = SP_NONE, S.motion = 1, S.mot = &g_idle, S.clock = 0, LOG("stub hurt");
        if (S.mot && !S.hold) S.clock += in->kh;
        if (!A.special && (!S.mot || S.clock >= S.mot->frames)) S.motion = 1, S.mot = &g_idle, S.clock = 0;
        if (g_tf.own) S.face = g_tf.face;
        CALL(kbthrow_post, W.feet, in->kh, W.t);
    }
    if (in->unload) CALL0(kbthrow_unload);
    CALL(limit_tick, in->kh, W.feet, W.t, in->driven);
    (void)clock_old;
}

// ---------------------------------------------------------------- the scenarios
static uint32_t g_r;
static uint32_t rr(void) { g_r ^= g_r << 13, g_r ^= g_r >> 17, g_r ^= g_r << 5; return g_r; }
static float rf(float a, float b) { return a + (b - a) * (float)(rr() % 100000) / 100000.0f; }
static bool rp(float p) { return (float)(rr() % 100000) < p * 100000.0f; }
static char g_params[600];
static unsigned g_stat_lim, g_stat_hits, g_stat_throws, g_stat_kt_hits, g_stat_shots, g_stat_catch, g_stat_fx, g_stat_frames;

static void scenario_setup(int sc) {
    memset(&SC, 0, sizeof SC);
    mots_build(rr());
    SC.mot_missing = rp(0.15f) ? (1ull << (11 + rr() % 37)) : 0;
    SC.kt_missing = rp(0.3f) ? rr() & 0x5555 : 0;
    SC.slot_missing = rp(0.1f) ? 1u << (rr() % 4) : 0;
    SC.kt_nmots_zero = rp(0.05f), SC.actor_load_fail = rp(0.05f), SC.pose_ok = rp(0.8f), SC.bones = rp(0.85f) ? 200 : 300;
    SC.pj_ok = !rp(0.04f), SC.cost_col = rp(0.03f) ? -1 : 1, SC.procs_missing = rp(0.2f) ? (int)(rr() % 64) : 0;
    for (int i = 0; i < 4; i++) SC.cost[i] = rp(0.02f) ? -1 : 20 + (int)(rr() % 7) * 10;
    for (int i = 0; i < 3; i++) SC.pow[i] = rp(0.02f) ? -1 : 5 + (int)(rr() % 40);
    SC.fx_missing_el = rp(0.5f) ? (int)(21 + rr() % 38) : 0, SC.se_missing = (int)(rr() % 3);
    static const char *tests[] = {"0123", "3", "2", "0", "33", "32", "x", "3323"};
    bool inf = rp(0.3f);   // (Infinity scenarios: the whole chain, again and again: its 17 shots + their targets)
    const char *kv[][2] = {
        {"TOTK_SORA_LMAUTO", inf || rp(0.5f) ? "1" : "0"}, {"TOTK_SORA_LMLOG", rp(0.85f) ? "1" : "0"}, {"TOTK_SORA_LMTEST", inf ? "3" : tests[rr() % 8]},
        {"TOTK_SORA_KBTHROW", rp(0.85f) ? "1" : "0"}, {"TOTK_SORA_KBTHROW_LOG", rp(0.8f) ? "1" : "0"}, {"TOTK_SORA_KBTHROW_AIM", rp(0.7f) ? "1" : "0"},
        {"TOTK_SORA_PARAMS_DIR", rp(0.93f) ? g_params : "D:/nowhere/s321share4"}, {"TOTK_SORA_FORMS_DIR", "D:/nowhere/forms"},
    };
    SC.ncfg = 0;
    for (size_t i = 0; i < sizeof kv / sizeof *kv; i++) snprintf(SC.cfg[SC.ncfg][0], 80, "%s", kv[i][0]), snprintf(SC.cfg[SC.ncfg][1], 80, "%s", kv[i][1]), SC.ncfg++;
    char v[5][16];
    snprintf(v[0], 16, "%d", rp(0.3f) ? (int)(rr() % 450) : 40), snprintf(v[1], 16, "%d", rp(0.3f) ? (int)(rr() % 450) : 100);
    snprintf(v[2], 16, "%d", rp(0.3f) ? (int)(rr() % 120) : 10), snprintf(v[3], 16, "%d", rp(0.3f) ? (int)(rr() % 450) : 50);
    snprintf(v[4], 16, "%d", rp(0.3f) ? (int)(rr() % 60) : 24);
    const char *kv2[][2] = {{"TOTK_SORA_LMSHOTDMG", v[0]}, {"TOTK_SORA_LMRAIDDMG", v[1]}, {"TOTK_SORA_KBTHROW_MP", v[2]}, {"TOTK_SORA_KBTHROW_DMG", v[3]},
        {"TOTK_SORA_KBTHROW_OUT", v[4]}, {"TOTK_SORA_KBTHROW_CONE", rp(0.3f) ? (rp(0.5f) ? "0" : "60") : "30"},
        {"TOTK_SORA_KBTHROW_TEST", rp(0.4f) ? "50" : "0"}};
    for (size_t i = 0; i < sizeof kv2 / sizeof *kv2; i++) snprintf(SC.cfg[SC.ncfg][0], 80, "%s", kv2[i][0]), snprintf(SC.cfg[SC.ncfg][1], 80, "%s", kv2[i][1]), SC.ncfg++;
    // the worlds (the same for both sides)
    World w0;
    memset(&w0, 0, sizeof w0);
    w0.S_.motion = 1, w0.S_.mot = &g_idle, w0.M_.sub = -1, w0.MP_.mp = w0.MP_.mp_max = 100, w0.g_mp_charge_time_ = 120 + (float)(rr() % 200);
    w0.FM_.actor[FORM_LIMIT] = rp(0.9f) ? 5 : 0, w0.DV_.dir = "D:/nowhere/params", w0.DV_.c_power = 2, w0.g_combo_on_ = !rp(0.03f), w0.g_kt_pose_actor_ = -1;
    w0.g_on_blade_hit_ = rp(0.7f) ? stub_blade_hit : NULL;
    if (rp(0.6f)) w0.g_ah_pre_ = stub_ah_pre, w0.g_ah_post_ = stub_ah_post;
    w0.feet[0] = rf(-100, 100), w0.feet[1] = rf(0, 50), w0.feet[2] = rf(-100, 100), w0.link_face = rf(-3.1f, 3.1f), w0.rng = rr();
    w0.nen = (int)(rr() % 7);
    for (int i = 0; i < w0.nen; i++) {
        En *e = &w0.en[i];
        e->e.actor = 0x10000ull * (uint64_t)(i + 1) + (rr() % 7), e->e.id = 1 + (uint32_t)i * 3, e->e.state = 4, e->pending = -1;
        float a = rf(-3.1f, 3.1f), d = rp(0.2f) ? rf(9, 14) : rf(0.5f, 8);
        e->e.pos[0] = w0.feet[0] + sinf(a) * d, e->e.pos[1] = w0.feet[1] + rf(-1.5f, 2.5f), e->e.pos[2] = w0.feet[2] + cosf(a) * d;
        e->e.life = e->e.max_life = 20 + (int)(rr() % 180);
        snprintf(e->e.name, sizeof e->e.name, "%s", rp(0.15f) ? "Enemy_Keese" : rp(0.5f) ? "Enemy_Bokoblin" : "Enemy_Moblin");
    }
    for (g_side = 0; g_side < 2; g_side++) {
        memcpy(&g_w[g_side], &w0, sizeof w0);
        g_pad_filter = stub_mg_filter, g_mg_sub_tick = stub_mg_sub, g_mg_page_hook = stub_mg_page, g_mg_magic_open = NULL, g_combo_block_extra = stub_block;
        CALL0(limit_init);   // (drive_init's place: after magic_init, before kbthrow_chain)
        CALL0(kbthrow_init);
        CALL0(kbthrow_chain);
    }
}
static int g_mis;
static bool compare(int sc, int f, const char *what) {
    if (!strcmp(g_w[0].log, g_w[1].log) && !strcmp(g_dg[0], g_dg[1])) return true;
    if (g_mis++ < 3) {
        printf("MISMATCH scenario %d frame %d (%s)\n", sc, f, what);
        const char *a = g_w[0].log, *b = g_w[1].log;
        if (strcmp(a, b)) {
            while (*a && *a == *b) a++, b++;
            printf("  log old: ...%.300s\n  log new: ...%.300s\n", a, b);
        }
        a = g_dg[0], b = g_dg[1];
        if (strcmp(a, b)) {
            const char *a0 = a;
            while (*a && *a == *b) a++, b++;
            while (a > a0 && a[-1] != '\n') a--, b--;
            printf("  state old: %.300s\n  state new: %.300s\n", a, b);
        }
    }
    return false;
}

int main(int argc, char **argv) {
    const char *out = argc > 1 ? argv[1] : ".";
    int nsc = argc > 2 ? atoi(argv[2]) : 300, nf = 900;
    snprintf(g_params, sizeof g_params, "%s/limit_test_params", out);
    char p[700];
    snprintf(p, sizeof p, "mkdir \"%s\" 2>nul", g_params);
    for (char *c = p; *c; c++)
        if (*c == '/') *c = '\\';
    if (system(p)) {}
    snprintf(p, sizeof p, "%s/atkp.json", g_params);
    FILE *fp = fopen(p, "wb");
    if (!fp) { printf("limit_test: cannot write %s\n", p); return 2; }
    fputs("{\"cols\": [\"Id\", \"Sub\", \"Power\"], \"rows\": [[1862, 0, 9], [1866, 0, 27], [1867, 0, 33]]}", fp);   // (MADE-UP numbers)
    fclose(fp);
    unsigned frames_same = 0, frames = 0;
    for (int sc = 0; sc < nsc; sc++) {
        g_r = 0x9e3779b9u ^ (uint32_t)(sc * 2654435761u);
        scenario_setup(sc);
        for (g_side = 0; g_side < 2; g_side++) digest();
        frames++, frames_same += compare(sc, -1, "init");
        bool limit_style = rp(0.6f);
        for (int f = 0; f < nf; f++) {
            In in;
            memset(&in, 0, sizeof in);
            in.kh = rp(0.85f) ? 1.0f : rf(0.3f, 2.6f);
            in.pad_ok = !rp(0.02f), in.verb = rp(0.05f) ? 3 : 1, in.lock = rp(0.4f) ? (int)(rr() % 7) : -1;
            in.face_d = rp(0.1f) ? rf(-0.4f, 0.4f) : 0;
            for (int c = 0; c < 3; c += 2) in.move[c] = rp(0.3f) ? rf(-0.05f, 0.05f) : 0;
            in.cam_ok = !rp(0.1f), in.cam[0] = rf(-1, 1), in.cam[1] = rp(0.5f) ? rf(-0.5f, 0.5f) : 0, in.cam[2] = rf(-1, 1);
            for (int i = 0; i < 8; i++)
                for (int c = 0; c < 3; c++) in.en_move[i][c] = rp(0.2f) ? rf(-0.08f, 0.08f) : 0;
            uint64_t pr = 0;
            if (rp(limit_style ? 0.12f : 0.05f)) pr |= PAD_Y;
            if (rp(0.06f)) pr |= MG_A;
            if (rp(0.02f)) pr |= MG_B;
            if (rp(0.02f)) pr |= MG_X;
            if (rp(0.02f)) pr |= MG_RIGHT;
            if (rp(0.03f)) pr |= rp(0.5f) ? MG_UP : MG_DOWN;
            if (rp(0.005f)) pr |= MG_LEFT;
            static uint64_t held;
            if (f == 0) held = 0;
            if (rp(0.04f)) held ^= (1ull << 7);   // R
            if (rp(0.04f)) held ^= MG_X;
            in.pressed = pr | (rp(0.3f) ? held : 0), in.held = held;
            float calm = limit_style ? 0.25f : 1.0f;   // (Limit scenarios: fewer cuts, so whole chains + their flights play)
            in.rest = rp(0.004f * calm), in.unload = rp(0.001f * calm), in.hit = rp(0.006f * calm), in.air = rp(0.03f * calm), in.hold = rp(0.01f * calm);
            in.revert = rp(limit_style ? 0.0008f : 0.01f), in.enter = rp(limit_style ? 0.05f : 0.01f);
            in.form = rp(0.8f) ? FORM_LIMIT : (int)(rr() % FORM_N);
            in.tf_clear = rp(0.05f), in.driven = !rp(0.03f), in.refill = rp(0.01f), in.hurt = rp(0.01f), in.roll = rp(0.01f), in.guard = rp(0.01f);
            in.swing_ok = !rp(0.05f), in.gh = rp(0.03f), in.kill = rp(0.02f) ? (int)(rr() % 7) : -1;
            for (g_side = 0; g_side < 2; g_side++) side_update(&in), digest();
            frames++;
            if (compare(sc, f, "update")) frames_same++;
            g_side = 1;
            g_stat_lim += strstr(W.log, "[limit] LIMIT ") != NULL, g_stat_throws += strstr(W.log, "[kbthrow] the Keyblade flies") != NULL;
            g_stat_hits += strstr(W.log, "[limit] HIT ") != NULL, g_stat_kt_hits += strstr(W.log, "[kbthrow] HIT ") != NULL;
            g_stat_shots += strstr(W.log, "[limit] Infinity: ") != NULL, g_stat_catch += strstr(W.log, "is caught") != NULL;
            g_stat_fx += strstr(W.log, "[limit] limfx: limit_") != NULL || strstr(W.log, "fx_event limit_fx_") != NULL;
            for (int i = 0; i < 32; i++) g_stat_frames += g_lms[i].on;
        }
    }
    printf("limit_test (Tears, pinned c43f0a9 vs today): %u/%u updates identical; updates with: %u Limit starts, %u Limit hits, %u Infinity volleys, "
           "%u catches, %u limfx, %u throws, %u throw hits; %u flight-frames\n",
           frames_same, frames, g_stat_lim, g_stat_hits, g_stat_shots, g_stat_catch, g_stat_fx, g_stat_throws, g_stat_kt_hits, g_stat_frames);
    return frames_same == frames ? 0 : 1;
}
