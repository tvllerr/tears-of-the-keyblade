// Sora in TotK: the world API of Sora's driver DLL (declared in sora_world.h, exported into totk.dll.a): enemies near
// Link, their life, damage, Link's life, and the event / load / menu state. TotK 1.4.3 (main = MOD_MAIN_BASE); every
// address below was read live in the dev copy by the s319 research probe (branch t319-enemy,
// tools/sora/enemy/enemy_probe.c; report D:/SoraBotW/recon/s319/S319_HELPER_ENEMY.md) unless marked GUESS.
//
// Safety rules: every guest pointer is checked with mem_guest_readable before it is read (no VirtualQuery: one per
// read made a pool walk take 4.7 s), nothing is ever scanned blindly, and an (actor, id) pair handed back by the driver
// is checked again (vtable in main, [actor + 0x10] == id, not dying) before each use. All calls but the three "any
// thread" ones of sora_world.h run on the game thread inside the player update (sora_player_hook -> sora_mod_frame),
// where no actor is freed under them; sora_player_hook's busy flag keeps that to one thread at a time.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

#include "host.h"
#include "layout.h"
#include "sora_host.h"
#include "sora_world.h"
#include "sora_world_screens.h"

#define SORA_API __declspec(dllexport)

// ---- addresses (main + X)
#define UNIT_POOL_BASE 0x3ad6db8ull   // u64: the BaseProcUnit pool (FUN main+0xbaa5b8 walks it), 0x60 B per unit
#define UNIT_POOL_COUNT 0x3ad6db0ull  // u32: its unit count (2510 live in the prologue cave)
#define EVENT_MGR 0x395dff8ull        // [[main + X]] = EventMgr; +0x58 != 0 while an event runs (main+0xf24054 skips
                                      // the player's input on it)
#define SCREEN_MGR 0x3acf960ull       // [main + X] = eui::ScreenMgr (as runtime/menu_cursor.c screen_mgr)
#define LIFE_VT 0x36756a0ull          // the Life component's vtable (Player and Keese: the same one)
// pool unit: +0x40 the proc (actor), +0x48 its id (-1 = free unit)
enum { UNIT_SIZE = 0x60, UNIT_PROC = 0x40, UNIT_ID = 0x48 };
// actor: +0x10 id, +0x24 state (7..11 = going away; the game's own check main+0x1b2f20), +0x218 name, +0x228
// components, +0x2b4 position. Seen live: 4 = in the world (Keese, Constructs), 5 GameSystemActor, 3 = not in the world
// yet (Sky Island save: 12 Keese stacked on one point whose life never updates: neither a 0 nor a set-life message
// killed them). GUESS: 0..3 = still being built; every call refuses them like a dying actor.
enum { ACT_IN_WORLD = 4, ACT_ID = 0x10, ACT_STATE = 0x24, ACT_NAME = 0x218, ACT_COMPS = 0x228, ACT_POS = 0x2b4,
       ACT_SIZE = 0x2c0 };
// components +0x2f8 = the Life component (getter main+0x4f8d78); its holders: +0x1830 life, +0x1838 max (each an object
// with its value s32 at +8; Life update main+0x89f418). +0x1840 / +0x1848 two more (GUESS: extra hearts / gloom).
enum { COMP_LIFE = 0x2f8, LC_LIFE = 0x1830, LC_MAX = 0x1838, LC_SIZE = 0x1850, HOLDER_VAL = 8 };
// screens: count s32 +0x8, array +0x10; a screen is open when its byte +0x16e == 2; its name [[scr + 0x28] + 0x30]
enum { SM_COUNT = 0x8, SM_SCREENS = 0x10, SCR_LAYOUT = 0x28, SCR_STATE = 0x16e, SCR_REQUEST = 0x175, SCR_OPENED = 2,
       LYT_NAME = 0x30 };

static int ok(uint64_t a, uint64_t n) { return a >= 0x10000 && a < (1ull << 47) && mem_guest_readable(a, n); }
static uint64_t q(uint64_t a) { return ok(a, 8) ? *(volatile const uint64_t *)(uintptr_t)a : 0; }
static uint32_t d(uint64_t a) { return ok(a, 4) ? *(volatile const uint32_t *)(uintptr_t)a : 0; }
static int in_main(uint64_t v) { return v >= MOD_MAIN_BASE && v < MOD_MAIN_BASE + MOD_MAIN_SIZE; }
// a game object: readable for n bytes, 8-aligned, its vtable in main's image
static int game_object(uint64_t p, uint64_t n) { return !(p & 7) && ok(p, n) && in_main(q(p)); }

// ---- the player update (sora_host_win.c sora_player_hook calls this first, every update)
static uint64_t g_player;
static LARGE_INTEGER g_qpf;
static volatile LONG64 g_last_tick, g_gap_ticks = -1;

void sora_world_note_update(uint64_t player_actor) {
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (!g_qpf.QuadPart) QueryPerformanceFrequency(&g_qpf);
    LONG64 last = g_last_tick;
    if (last) g_gap_ticks = now.QuadPart - last;
    g_last_tick = now.QuadPart;
    g_player = player_actor;
}
uint64_t sora_world_player(void) { return g_player; }   // (s321 bstance: sora_equip_win.c, the game thread)
static int ticks_ms(LONG64 t) { return t < 0 || !g_qpf.QuadPart ? -1 : (int)(t * 1000 / g_qpf.QuadPart); }
SORA_API int sora_totk_since_update_ms(void) {
    LONG64 last = g_last_tick;
    if (!last) return -1;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return ticks_ms(now.QuadPart - last);
}
SORA_API int sora_totk_update_gap_ms(void) { return ticks_ms(g_gap_ticks); }

// ---- actors
// the actor of an (actor, id) pair, in the world and not going away: 1, else 0
static int actor_ok(uint64_t actor, uint32_t id) {
    if (!game_object(actor, ACT_SIZE) || id == 0xffffffffu) return 0;
    if (*(volatile const uint32_t *)(uintptr_t)(actor + ACT_ID) != id) return 0;
    uint32_t st = *(volatile const uint32_t *)(uintptr_t)(actor + ACT_STATE);
    return st >= ACT_IN_WORLD && st - 7u >= 5u;
}
// the Life component of a checked actor: its vtable is the Life vtable and both holders are game objects; 0 = none
static uint64_t life_comp(uint64_t actor) {
    uint64_t comps = q(actor + ACT_COMPS), lc = comps ? q(comps + COMP_LIFE) : 0;
    if (!game_object(lc, LC_SIZE) || q(lc) != MOD_MAIN_BASE + LIFE_VT) return 0;
    if (!game_object(q(lc + LC_LIFE), 0x10) || !game_object(q(lc + LC_MAX), 0x10)) return 0;
    return lc;
}
static int32_t *holder_val(uint64_t lc, uint64_t off) { return (int32_t *)(uintptr_t)(q(lc + off) + HOLDER_VAL); }
static int lc_read(uint64_t lc, int32_t *life, int32_t *max) {
    if (life) *life = __atomic_load_n(holder_val(lc, LC_LIFE), __ATOMIC_RELAXED);
    if (max) *max = __atomic_load_n(holder_val(lc, LC_MAX), __ATOMIC_RELAXED);
    return 1;
}
static int link_pos(float p[3]) {
    if (!g_player || !ok(g_player + ACT_POS, 12)) return 0;
    memcpy(p, (const void *)(uintptr_t)(g_player + ACT_POS), 12);
    return 1;
}
static void copy_name(uint64_t s, char *out, int n) {
    int i = 0;
    if (ok(s, 1))
        for (; i < n - 1 && ok(s + i, 1); i++) {
            char c = *(volatile const char *)(uintptr_t)(s + i);
            if (c < 32 || c > 126) break;
            out[i] = c;
        }
    out[i] = 0;
}

SORA_API int sora_totk_enemies(SoraTotkEnemy *out, int max, float radius) {
    float lp[3];
    if (!out || max <= 0 || !link_pos(lp)) return 0;
    uint64_t base = q(MOD_MAIN_BASE + UNIT_POOL_BASE);
    uint32_t n = d(MOD_MAIN_BASE + UNIT_POOL_COUNT);
    if (!base || !n || n > 100000 || !ok(base, (uint64_t)n * UNIT_SIZE)) return 0;
    float r2 = radius > 0 ? radius * radius : 3.4e38f;
    int got = 0;
    for (uint32_t i = 0; i < n; i++) {
        uint64_t u = base + (uint64_t)i * UNIT_SIZE;
        uint32_t id = *(volatile const uint32_t *)(uintptr_t)(u + UNIT_ID);
        uint64_t pr = *(volatile const uint64_t *)(uintptr_t)(u + UNIT_PROC);
        if (id == 0xffffffffu || !pr || !actor_ok(pr, id)) continue;
        uint64_t nm = q(pr + ACT_NAME);
        if (!ok(nm, 6) || memcmp((const void *)(uintptr_t)nm, "Enemy_", 6)) continue;
        const float *p = (const float *)(uintptr_t)(pr + ACT_POS);
        float dx = p[0] - lp[0], dy = p[1] - lp[1], dz = p[2] - lp[2], d2 = dx * dx + dy * dy + dz * dz;
        if (!(d2 <= r2)) continue;
        // insert sorted by distance into the first max entries
        int at = got;
        while (at > 0 && out[at - 1].dist * out[at - 1].dist > d2) at--;
        if (at >= max) continue;
        int last = got < max ? got : max - 1;
        memmove(&out[at + 1], &out[at], (size_t)(last - at) * sizeof *out);
        if (got < max) got++;
        SoraTotkEnemy *e = &out[at];
        e->actor = pr, e->id = id, e->state = (int32_t)d(pr + ACT_STATE);
        memcpy(e->pos, p, 12);
        e->dist = __builtin_sqrtf(d2);
        e->life = e->max_life = -1;
        uint64_t lc = life_comp(pr);
        if (lc) lc_read(lc, &e->life, &e->max_life);
        copy_name(nm, e->name, sizeof e->name);
    }
    return got;
}

// (s320 world) the nearest "TBox_" actor (sora_world.h): the same pool walk as sora_totk_enemies
SORA_API float sora_totk_tbox_near(float pos[3], char *name, int n) {
    float lp[3], best = -1;
    if (name && n > 0) name[0] = 0;
    if (!link_pos(lp)) return -1;
    uint64_t base = q(MOD_MAIN_BASE + UNIT_POOL_BASE);
    uint32_t cnt = d(MOD_MAIN_BASE + UNIT_POOL_COUNT);
    if (!base || !cnt || cnt > 100000 || !ok(base, (uint64_t)cnt * UNIT_SIZE)) return -1;
    for (uint32_t i = 0; i < cnt; i++) {
        uint64_t u = base + (uint64_t)i * UNIT_SIZE;
        uint32_t id = *(volatile const uint32_t *)(uintptr_t)(u + UNIT_ID);
        uint64_t pr = *(volatile const uint64_t *)(uintptr_t)(u + UNIT_PROC);
        if (id == 0xffffffffu || !pr || !actor_ok(pr, id)) continue;
        uint64_t nm = q(pr + ACT_NAME);
        if (!ok(nm, 5) || memcmp((const void *)(uintptr_t)nm, "TBox_", 5)) continue;
        const float *p = (const float *)(uintptr_t)(pr + ACT_POS);
        float dx = p[0] - lp[0], dy = p[1] - lp[1], dz = p[2] - lp[2], dd = __builtin_sqrtf(dx * dx + dy * dy + dz * dz);
        if (best >= 0 && !(dd < best)) continue;
        best = dd;
        if (pos) memcpy(pos, p, 12);
        if (name && n > 0) copy_name(nm, name, n);
    }
    return best;
}

// (s323 worldobj) the world objects near Link: sora_totk_enemies' walk with the name test turned round (not "Enemy_")
// and a Life component required (a name read only for the ones that pass the distance test)
SORA_API int sora_totk_objects(SoraTotkEnemy *out, int max, float radius) {
    float lp[3];
    if (!out || max <= 0 || !link_pos(lp)) return 0;
    uint64_t base = q(MOD_MAIN_BASE + UNIT_POOL_BASE);
    uint32_t n = d(MOD_MAIN_BASE + UNIT_POOL_COUNT);
    if (!base || !n || n > 100000 || !ok(base, (uint64_t)n * UNIT_SIZE)) return 0;
    float r2 = radius > 0 ? radius * radius : 3.4e38f;
    int got = 0;
    for (uint32_t i = 0; i < n; i++) {
        uint64_t u = base + (uint64_t)i * UNIT_SIZE;
        uint32_t id = *(volatile const uint32_t *)(uintptr_t)(u + UNIT_ID);
        uint64_t pr = *(volatile const uint64_t *)(uintptr_t)(u + UNIT_PROC);
        if (id == 0xffffffffu || !pr || pr == g_player || !actor_ok(pr, id)) continue;
        const float *p = (const float *)(uintptr_t)(pr + ACT_POS);
        float dx = p[0] - lp[0], dy = p[1] - lp[1], dz = p[2] - lp[2], d2 = dx * dx + dy * dy + dz * dz;
        if (!(d2 <= r2)) continue;
        int at = got;
        while (at > 0 && out[at - 1].dist * out[at - 1].dist > d2) at--;
        if (at >= max) continue;
        uint64_t nm = q(pr + ACT_NAME);
        if (!ok(nm, 6) || !memcmp((const void *)(uintptr_t)nm, "Enemy_", 6)) continue;
        uint64_t lc = life_comp(pr);
        if (!lc) continue;
        int last = got < max ? got : max - 1;
        memmove(&out[at + 1], &out[at], (size_t)(last - at) * sizeof *out);
        if (got < max) got++;
        SoraTotkEnemy *e = &out[at];
        e->actor = pr, e->id = id, e->state = (int32_t)d(pr + ACT_STATE);
        memcpy(e->pos, p, 12);
        e->dist = __builtin_sqrtf(d2);
        e->life = e->max_life = -1;
        lc_read(lc, &e->life, &e->max_life);
        copy_name(nm, e->name, sizeof e->name);
    }
    return got;
}

SORA_API int sora_totk_enemy_life(uint64_t actor, uint32_t id, int32_t *life, int32_t *max) {
    uint64_t lc = actor_ok(actor, id) ? life_comp(actor) : 0;
    return lc ? lc_read(lc, life, max) : -1;
}

// life := clamp(life - amount, 0, max) as one interlocked step (the game's own writes are ldxr/stxr)
static int life_sub(uint64_t lc, int32_t amount) {
    int32_t *v = holder_val(lc, LC_LIFE), max = __atomic_load_n(holder_val(lc, LC_MAX), __ATOMIC_RELAXED);
    int32_t old = __atomic_load_n(v, __ATOMIC_RELAXED), nv;
    do {
        int64_t w = (int64_t)old - amount;
        if (max > 0 && w > max) w = max;
        nv = w < 0 ? 0 : (int32_t)w;
    } while (!__atomic_compare_exchange_n(v, &old, nv, 0, __ATOMIC_SEQ_CST, __ATOMIC_RELAXED));
    return nv;
}
SORA_API int sora_totk_damage(uint64_t actor, uint32_t id, int32_t amount) {
    uint64_t lc = actor_ok(actor, id) ? life_comp(actor) : 0;
    return lc ? life_sub(lc, amount) : -1;
}
// (s326 hpscale) life := life while it holds cur (no clamp to max), max >= 0 = the max holder too (sora_world.h)
SORA_API int sora_totk_enemy_life_write(uint64_t actor, uint32_t id, int32_t cur, int32_t life, int32_t max) {
    uint64_t lc = actor_ok(actor, id) ? life_comp(actor) : 0;
    if (!lc || life < 1) return -1;
    // the max first (s326 lab: TotK's Life update clamps life to max: a life above the old max came back as an 8 damage)
    int32_t old = cur, omax = max >= 0 ? __atomic_exchange_n(holder_val(lc, LC_MAX), max, __ATOMIC_SEQ_CST) : 0;
    if (__atomic_compare_exchange_n(holder_val(lc, LC_LIFE), &old, life, 0, __ATOMIC_SEQ_CST, __ATOMIC_RELAXED)) return 1;
    if (max >= 0) __atomic_store_n(holder_val(lc, LC_MAX), omax, __ATOMIC_SEQ_CST);   // (not written: the old max back)
    return 0;
}

// The game's "set life" message, as OneShotSetLifeAndMaxLife (main+0x2584d34) sends it: Life vt+0x90
// (main+0x1ba0d98)(lc, msg), msg = {s32 -1, u32 0x46030000, s32 -1, s32 0, u64 payload*}, payload = {s32 life, s32 max,
// s32 extra, s32 gloom, u16 flags}, flags bit0 = set life (the other parts untouched with their bits clear). Called on
// this thread's Cpu: its registers are saved and put back around the call, and sp is lowered below a scratch area that
// holds the message, so the callee cannot overwrite it.
static uint8_t g_cpu_save[sizeof(Cpu)];   // game thread only
SORA_API int sora_totk_set_life(uint64_t actor, uint32_t id, int32_t life) {
    uint64_t lc = actor_ok(actor, id) ? life_comp(actor) : 0;
    Cpu *c = kern_cpu();
    if (!lc || !c) return -1;
    uint64_t fn = q(q(lc) + 0x90);
    if (!in_main(fn)) return -1;
    memcpy(g_cpu_save, c, sizeof(Cpu));
    uint64_t s = (c->sp - 0x400) & ~15ull;
    if (!ok(s - 0x100, 0x200)) return -1;
    memset((void *)(uintptr_t)s, 0, 0x80);
    int32_t *m = (int32_t *)(uintptr_t)s;
    m[0] = -1, m[1] = 0x46030000, m[2] = -1;
    *(uint64_t *)(uintptr_t)(s + 0x10) = s + 0x40;
    *(int32_t *)(uintptr_t)(s + 0x40) = life;
    *(uint16_t *)(uintptr_t)(s + 0x50) = 1;
    c->sp = s - 0x100;
    uint64_t r = rt_call(c, fn, 2, lc, s);
    memcpy(c, g_cpu_save, sizeof(Cpu));
    return (int)(r & 1);
}

// ---- Link: the Player actor's Life holders (the GameData PlayerStatus.Life / MaxLife follow them; a GameData write
// is undone by the game within a frame)
SORA_API int sora_totk_link_life(int32_t *life, int32_t *max) {
    uint64_t lc = game_object(g_player, ACT_SIZE) ? life_comp(g_player) : 0;
    return lc ? lc_read(lc, life, max) : 0;
}
SORA_API int sora_totk_link_set_life(int32_t life) {
    uint64_t lc = game_object(g_player, ACT_SIZE) ? life_comp(g_player) : 0;
    if (!lc) return -1;
    int32_t max = __atomic_load_n(holder_val(lc, LC_MAX), __ATOMIC_RELAXED);
    if (max > 0 && life > max) life = max;
    if (life < 0) life = 0;
    __atomic_store_n(holder_val(lc, LC_LIFE), life, __ATOMIC_SEQ_CST);
    return life;
}

// ---- (s320 moves) Link's stamina: the block at player component + 0x1390 (sora_world.h SoraTotkStamina; Ghidra:
// main+0x31d1e8 its update, main+0x194f72c the player component getter = comps + 0x3a8, main+0x258b2c4 OneShotSetStamina)
enum { COMP_PLAYER = 0x3a8, PC_STAMINA = 0x1390, ST_SIZE = 0x80, ST_DELTA = 0x18, ST_WAIT = 0x40, ST_RELOAD = 0x44,
       ST_WAIT_K = 0x48, ST_REGEN = 0x50, ST_SCALE = 0x54, ST_FLAGS = 0x58, ST_CUR = 0x74, ST_EXTRA = 0x78,
       ST_MILLI = 0x7c };
static uint64_t stamina_block(void) {
    if (!game_object(g_player, ACT_SIZE)) return 0;
    uint64_t comps = q(g_player + ACT_COMPS), pc = comps ? q(comps + COMP_PLAYER) : 0;
    if (!game_object(pc, PC_STAMINA + ST_SIZE) || q(pc + 0x18) != g_player || !in_main(q(pc + PC_STAMINA))) return 0;
    return pc + PC_STAMINA;
}
static float fld(uint64_t a) { return *(volatile const float *)(uintptr_t)a; }
SORA_API int sora_totk_stamina(SoraTotkStamina *out) {
    uint64_t s = stamina_block();
    if (!s || !out) return 0;
    out->cur = fld(s + ST_CUR), out->extra = fld(s + ST_EXTRA), out->wait = fld(s + ST_WAIT), out->wait_reload = fld(s + ST_RELOAD);
    out->flags = *(volatile const uint8_t *)(uintptr_t)(s + ST_FLAGS);
    out->delta = *(volatile const int32_t *)(uintptr_t)(s + ST_DELTA), out->delta_milli = *(volatile const int32_t *)(uintptr_t)(s + ST_MILLI);
    out->regen = fld(s + ST_REGEN), out->scale = fld(s + ST_SCALE);
    return 1;
}
SORA_API float sora_totk_stamina_pay(float cost, float hold_wait) {
    uint64_t s = stamina_block();
    if (!s) return -1;
    float *cur = (float *)(uintptr_t)(s + ST_CUR), *extra = (float *)(uintptr_t)(s + ST_EXTRA), paid = 0;
    if (cost > 0) {
        float c = *cur, x = *extra, v = c - cost;
        if (!(c >= 0)) c = 0;   // (a NaN / negative read is never paid from)
        if (!(x >= 0)) x = 0;
        if (v < 0) {
            float rest = -v;
            v = 0;
            paid = c + (rest < x ? rest : x);
            x = rest < x ? x - rest : 0;
        } else paid = cost;
        *cur = v, *extra = x;
    }
    float *wait = (float *)(uintptr_t)(s + ST_WAIT);
    if (hold_wait > 0 && !(*wait >= hold_wait)) {
        *wait = hold_wait;
        *(float *)(uintptr_t)(s + ST_RELOAD) = hold_wait;
        *(float *)(uintptr_t)(s + ST_WAIT_K) = -1.0f;
    }
    return paid;
}

// ---- event / load / menu
// (s320 rev3 F2) a screen sets SORA_WORLD_SCREEN only when it is on the deny list of sora_world_screens.h (menus, title,
// save / load, event fade ...); every other open screen is free-play HUD (was: an allow list of the prologue's 9)
static void layout_name(uint64_t scr, char *out, int n) {
    uint64_t lyt = q(scr + SCR_LAYOUT), nm = ok(lyt, LYT_NAME + 8) ? q(lyt + LYT_NAME) : 0;
    copy_name(nm, out, n);
}
// open screens: names into out (may be NULL), flags of SORA_WORLD_LOADING / SORA_WORLD_SCREEN into *fl
static int screens_scan(char *out, int n, unsigned *fl) {
    uint64_t sm = q(MOD_MAIN_BASE + SCREEN_MGR);
    int at = 0, open = 0;
    if (out && n > 0) out[0] = 0;
    if (!game_object(sm, SM_SCREENS + 8)) return 0;
    int32_t cnt = (int32_t)d(sm + SM_COUNT);
    uint64_t arr = q(sm + SM_SCREENS);
    if (cnt <= 0 || cnt > 1024 || !ok(arr, 8ull * (uint64_t)cnt)) return 0;
    for (int32_t i = 0; i < cnt; i++) {
        uint64_t scr = q(arr + 8ull * (uint64_t)i);
        if (!game_object(scr, SCR_REQUEST + 1) || *(volatile const uint8_t *)(uintptr_t)(scr + SCR_STATE) != SCR_OPENED)
            continue;
        char nm[48];
        layout_name(scr, nm, sizeof nm);
        open++;
        if (out && n - at > 2) at += snprintf(out + at, (size_t)(n - at), "%s%s", at ? " " : "", nm);
        if (!strcmp(nm, "LoadingFade_00")) { *fl |= SORA_WORLD_LOADING; continue; }
        if (sora_screen_is_menu(nm)) *fl |= SORA_WORLD_SCREEN;
    }
    if (out && n > 0 && at >= n) out[n - 1] = 0;
    return open;
}
SORA_API int sora_totk_screens(char *out, int n) {
    unsigned fl = 0;
    return screens_scan(out, n, &fl);
}
SORA_API unsigned sora_totk_world_flags(void) {
    unsigned fl = 0;
    uint64_t em = q(q(MOD_MAIN_BASE + EVENT_MGR));
    if (em && ok(em + 0x58, 8) && q(em + 0x58)) fl |= SORA_WORLD_EVENT;
    screens_scan(NULL, 0, &fl);
    return fl;
}

// ---- (s320 target) TotK's own lock-on, read only. Found in the s318 Ghidra project (sb/s320/target/ghidra):
// - the camera: AI query QueryGenericIsGameCameraLockOn's execute (main+0x2645a38) reads [main+0x3a4dfc0] -> u16 +0x1b0,
//   bit 0x1000 = the game camera is locked on
// - the marker: UIAttentionLockOnScreen (vtable main+0x3724060, set by its constructor / destructor main+0x2137648) keeps
//   the marked actor in a link at +0x1d8: +0x1e0 its BaseProcUnit (the pool of the enemy walk), +0x1e8 the id (-1 none).
//   Its update main+0x213710c checks it the game's way (main+0x1b2f20: [unit + 0x48] == id, [unit + 0x40] = the actor,
//   actor state not 7..11) before it draws the name T_Name_00.
//   LIVE s320 (run 2): the screen named AttentionLockOn_00 has vtable main+0x3723d28 (a sibling of 0x3724060, GUESS: the
//   class in this build) and the same link: +0x1e8 = 0x20b = the Construct's id 523 in the same run's HIT line, state 1.
//   So the screen is matched by its layout name, the vtable is only logged.
// Every read: the pool unit must be one of the pool's own (inside it, on a unit boundary), then actor_ok.
#define CAM_LOCK_GLOBAL 0x3a4dfc0ull
#define CAM_LOCK_FLAGS 0x1b0
#define CAM_LOCK_BIT 0x1000u
#define LOCK_SCREEN_VT 0x3724060ull
enum { LS_UNIT = 0x1e0, LS_ID = 0x1e8 };
SORA_API int sora_totk_lock_target(uint64_t *actor, uint32_t *id, unsigned *flags) {
    unsigned fl = 0;
    uint64_t got = 0;
    uint32_t gid = 0xffffffffu;
    uint64_t cam = q(MOD_MAIN_BASE + CAM_LOCK_GLOBAL);
    if (game_object(cam, CAM_LOCK_FLAGS + 2) && (*(volatile const uint16_t *)(uintptr_t)(cam + CAM_LOCK_FLAGS) & CAM_LOCK_BIT))
        fl |= SORA_LOCK_CAMERA;
    uint64_t sm = q(MOD_MAIN_BASE + SCREEN_MGR);
    int32_t cnt = game_object(sm, SM_SCREENS + 8) ? (int32_t)d(sm + SM_COUNT) : 0;
    uint64_t arr = cnt > 0 && cnt <= 1024 ? q(sm + SM_SCREENS) : 0;
    if (arr && ok(arr, 8ull * (uint64_t)cnt))
        for (int32_t i = 0; i < cnt; i++) {
            uint64_t scr = q(arr + 8ull * (uint64_t)i);
            if (!game_object(scr, LS_ID + 4)) continue;
            char nm[48];
            layout_name(scr, nm, sizeof nm);
            if (strcmp(nm, "AttentionLockOn_00")) continue;
            // (s320 research log: once per new vtable / link value, what the named screen holds)
            static uint64_t said_vt, said_unit;
            uint64_t vt = q(scr), u0 = q(scr + LS_UNIT);
            if (vt != said_vt || u0 != said_unit)
                said_vt = vt, said_unit = u0,
                rt_logf("[sora-world] lock screen %s: vtable main+0x%llx%s, state %u, +0x1d8 %llx +0x1e0 %llx +0x1e8 %08x\n", nm,
                        (unsigned long long)(vt - MOD_MAIN_BASE), vt == MOD_MAIN_BASE + LOCK_SCREEN_VT ? " (UIAttentionLockOnScreen)" : " (NOT the expected one)",
                        *(volatile const uint8_t *)(uintptr_t)(scr + SCR_STATE), (unsigned long long)q(scr + 0x1d8), (unsigned long long)u0, d(scr + LS_ID));
            uint8_t st = *(volatile const uint8_t *)(uintptr_t)(scr + SCR_STATE);
            if (st == 1 || st == SCR_OPENED) fl |= SORA_LOCK_SCREEN;   // (1 seen live with the link set; GUESS = shown)
            uint64_t unit = q(scr + LS_UNIT);
            uint32_t uid = d(scr + LS_ID);
            if (!unit || uid == 0xffffffffu) break;
            fl |= SORA_LOCK_LINK;
            uint64_t base = q(MOD_MAIN_BASE + UNIT_POOL_BASE);
            uint32_t n = d(MOD_MAIN_BASE + UNIT_POOL_COUNT);
            if (!base || !n || n > 100000 || unit < base || unit >= base + (uint64_t)n * UNIT_SIZE || (unit - base) % UNIT_SIZE ||
                !ok(unit, UNIT_SIZE) || d(unit + UNIT_ID) != uid)
                break;
            uint64_t pr = q(unit + UNIT_PROC);
            if (pr && actor_ok(pr, uid)) got = pr, gid = uid;
            break;
        }
    if (actor) *actor = got;
    if (id) *id = gid;
    if (flags) *flags = fl;
    return got != 0;
}
