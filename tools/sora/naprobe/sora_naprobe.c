// Sora in TotK (s334 tnoauto): does TotK's AutoPlacementMgr flags bit 3 (mgr+0x1a |= 0x08, what the game's own AI node
// OneShotAutoPlacementMgrDisable does, S332_HELPER_TFIREFAR.md section 6) stop the game's auto-placed (wandering) enemies,
// as Legend of Kairi's roomnoauto stops BotW's? A driver DLL with no Sora in it (after tools/sora/npprobe): TEST ONLY.
//   AutoPlacementMgr = scene component 15: scene mgr [main+0x3add238] (no component while [mgr+0x468] bit 5), scene
//   [mgr+0x1e8], components [scene+0x58][i] (i < [scene+0x50]), found by its vtable main+0x36d5a58 (index 15 first).
// Every player update: the game's enemy list (sora_totk_enemies, any distance) and its animals (sora_totk_objects,
// "Animal_*"), each with its placement Hash [[actor+0x370]+0x88] (0 = not placed = spawned, GUESS: auto-placed). A pair
// (actor, id) not seen before is NEW: one line per new actor after the first 8 world seconds (the load's own population).
// Every 5 s one "naprobe: st" line: the mgr, its +0x18 u32 / +0x1a byte, the counts.
// Env (run_game.py --env):
//   TOTK_NAPROBE_SET=a[,b]   from world second a ORs bit 3 into mgr+0x1a every update (interlocked); at b (if given) clears
//                            it again IF this probe set it (it was clear at a). Unset = reads only.
//   TOTK_NAPROBE_WALK=a,b[,lx,ly]  holds the exe's test stick (sora_totk_test_stick, default up) from world second a to b.
//   TOTK_NAPROBE_ALL=1       a line per new actor also before second 8 (the load's population)
// Build: sh tools/sora/naprobe/build.sh [game dir]
#include <intrin.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

typedef struct {   // (runtime/sora_world.h SoraTotkEnemy, copied as tools/sora/worldprobe does)
    uint64_t actor;
    uint32_t id;
    int32_t state;
    float pos[3];
    float dist;
    int32_t life, max_life;
    char name[48];
} SoraTotkEnemy;
__declspec(dllimport) int sora_totk_enemies(SoraTotkEnemy *out, int max, float radius);
__declspec(dllimport) int sora_totk_objects(SoraTotkEnemy *out, int max, float radius);

__declspec(dllimport) void sora_totk_log(const char *msg);
__declspec(dllimport) unsigned sora_totk_updates(void);
__declspec(dllimport) unsigned sora_totk_world_flags(void);
__declspec(dllimport) int sora_totk_link_pos(float xyz[3]);
__declspec(dllimport) double sora_totk_world_s(void);
__declspec(dllimport) int sora_totk_mem_read(uint64_t a, void *out, uint32_t n);
__declspec(dllimport) void sora_totk_test_stick(int32_t lx, int32_t ly, int reads);

#define BASE 0x7000000000ull
#define SCENE_MGR (BASE + 0x3add238ull)
#define VT_APM (BASE + 0x36d5a58ull)
#define APM_IDX 15
#define VT_BAKE (BASE + 0x36d5e40ull)
#define NE 192
#define NSEEN 4096

static void LOG(const char *fmt, ...) {
    char b[900];
    va_list ap;
    va_start(ap, fmt);
    int n = snprintf(b, sizeof b, "naprobe: ");
    vsnprintf(b + n, sizeof b - (size_t)n, fmt, ap);
    va_end(ap);
    sora_totk_log(b);
}
static uint64_t rp(uint64_t a) {
    uint64_t v = 0;
    return a && sora_totk_mem_read(a, &v, 8) == 1 ? v : 0;
}
static int rstr(uint64_t a, char *o, int cap) {
    o[0] = 0;
    char b[64];
    if (!a || cap > (int)sizeof b || sora_totk_mem_read(a, b, (uint32_t)cap) != 1) return 0;
    for (int i = 0; i < cap; i++) {
        if (!b[i]) { memcpy(o, b, (size_t)i + 1); return 1; }
        if ((unsigned char)b[i] < 0x20 || (unsigned char)b[i] > 0x7e) return 0;
    }
    return 0;
}

static struct {
    double set_a, set_b, walk_a, walk_b;
    int has_set, has_setb, has_walk, all, lx, ly;
    int we_set, cleared, set_said, set_writes, set_found_set;
    uint64_t mgr, last_mgr;
    int mgr_idx, comps_n;
    char bake[64];
    ULONGLONG next_st;
    // seen pairs
    uint64_t seen_a[NSEEN];
    uint32_t seen_id[NSEEN];
    int nseen;
    // counters
    unsigned new_spawn_e, new_placed_e, new_spawn_a, new_placed_a;          // after second 8
    unsigned new_spawn_e_set, new_spawn_a_set;                                // while bit 3 was set
    unsigned gone_spawn_e;                                                    // spawned enemies that left the list
    int prev_spawn_e;
} P;

static int seen(uint64_t a, uint32_t id) {
    for (int i = 0; i < P.nseen; i++)
        if (P.seen_a[i] == a && P.seen_id[i] == id) return 1;
    if (P.nseen < NSEEN) P.seen_a[P.nseen] = a, P.seen_id[P.nseen] = id, P.nseen++;
    return 0;
}
static uint64_t hash_of(uint64_t actor) {
    uint64_t p = rp(actor + 0x370);
    return p ? rp(p + 0x88) : 0;
}

// the AutoPlacementMgr (0 = none now)
static uint64_t apm_find(void) {
    uint64_t m = rp(SCENE_MGR);
    uint32_t busy = 0;
    if (!m || sora_totk_mem_read(m + 0x468, &busy, 4) != 1 || (busy & 0x20)) return 0;
    uint64_t sc = rp(m + 0x1e8), comps = 0;
    int32_t n = 0;
    if (!sc || sora_totk_mem_read(sc + 0x50, &n, 4) != 1 || n <= 0 || n > 256 || !(comps = rp(sc + 0x58))) return 0;
    P.comps_n = n;
    uint64_t c = APM_IDX < n ? rp(comps + 8ull * APM_IDX) : 0;
    if (c && rp(c) == VT_APM) { P.mgr_idx = APM_IDX; goto found; }
    for (int i = 0; i < n; i++)
        if ((c = rp(comps + 8ull * (uint64_t)i)) && rp(c) == VT_APM) { P.mgr_idx = i; goto found; }
    return 0;
found:
    for (int i = 0; i < n; i++) {   // (the scene's bake name: where we are)
        uint64_t b = rp(comps + 8ull * (uint64_t)i);
        if (b && rp(b) == VT_BAKE) { rstr(rp(b + 0x18), P.bake, 48); break; }
    }
    return c;
}

static void cfg(void) {
    const char *e = getenv("TOTK_NAPROBE_SET");
    if (e && *e) {
        P.has_set = 1, P.set_a = atof(e);
        const char *c = strchr(e, ',');
        if (c) P.has_setb = 1, P.set_b = atof(c + 1);
    }
    e = getenv("TOTK_NAPROBE_WALK");
    P.lx = 0, P.ly = 32767;
    if (e && *e) {
        P.has_walk = 1, P.walk_a = atof(e);
        const char *c = strchr(e, ',');
        P.walk_b = c ? atof(c + 1) : P.walk_a + 10;
        if (c && (c = strchr(c + 1, ','))) {
            P.lx = atoi(c + 1);
            if ((c = strchr(c + 1, ','))) P.ly = atoi(c + 1);
        }
    }
    e = getenv("TOTK_NAPROBE_ALL");
    P.all = e && *e == '1';
    LOG("start: set %s (a %.0f b %s), walk %s (%.0f..%.0f stick %d,%d), all %d", P.has_set ? "ON" : "off (reads only)", P.set_a,
        P.has_setb ? "given" : "-", P.has_walk ? "on" : "off", P.walk_a, P.walk_b, P.lx, P.ly, P.all);
}

static int is_animal(const char *n) { return !strncmp(n, "Animal_", 7); }

static void apply_set(double ws) {
    if (!P.has_set || !P.mgr) return;
    volatile char *f = (volatile char *)(uintptr_t)(P.mgr + 0x1a);
    uint8_t b = 0;
    if (sora_totk_mem_read(P.mgr + 0x1a, &b, 1) != 1) return;
    bool want = ws >= P.set_a && !(P.has_setb && ws >= P.set_b);
    if (want) {
        if (!P.set_said) {
            P.set_said = 1, P.set_found_set = (b & 8) != 0;
            LOG("SET bit 3 at world %.1f s: mgr %#llx +0x1a was %02x (%s)", ws, (unsigned long long)P.mgr, b,
                b & 8 ? "already set by the game: not ours" : "clear: ours from now");
            if (!(b & 8)) P.we_set = 1;
        }
        if (!(b & 8) && P.we_set) __atomic_fetch_or((volatile uint8_t *)f, (uint8_t)8, __ATOMIC_SEQ_CST), P.set_writes++;
        else if (!(b & 8) && !P.we_set) LOG("the game cleared its own bit 3 (was set at our start): not ours, left alone");
    } else if (P.set_said && P.has_setb && ws >= P.set_b && !P.cleared) {
        P.cleared = 1;
        if (P.we_set && (b & 8)) __atomic_fetch_and((volatile uint8_t *)f, (uint8_t)~8u, __ATOMIC_SEQ_CST);
        LOG("CLEAR at world %.1f s: +0x1a was %02x, %s; re-sets during the hold %d", ws, b,
            P.we_set ? "bit 3 cleared (ours)" : "left alone (the game's)", P.set_writes);
    }
}

__declspec(dllexport) void sora_mod_frame(void) {
    static int inited;
    if (!inited) inited = 1, cfg();
    ULONGLONG now = GetTickCount64();
    double ws = sora_totk_world_s();
    unsigned wf = sora_totk_world_flags();
    float link[3] = {0};
    int have_link = sora_totk_link_pos(link) == 1;
    uint64_t m = apm_find();
    P.mgr = m;
    if (m != P.last_mgr) {
        LOG("mgr %#llx (comp %d of %d, vt %s), scene \"%s\", world %.1f s, flags %u", (unsigned long long)m, P.mgr_idx, P.comps_n,
            m ? "ok" : "-", P.bake, ws, wf);
        P.last_mgr = m;
    }
    if (P.has_walk && !(wf & 2) && ws >= P.walk_a && ws < P.walk_b) sora_totk_test_stick(P.lx, P.ly, 6);
    if (!(wf & 2)) apply_set(ws);
    // the lists
    static SoraTotkEnemy e[NE];
    int ne = (wf & 2) ? 0 : sora_totk_enemies(e, NE, 0);
    int spawn_e = 0, placed_e = 0, near_spawn_e = 0;
    uint8_t fb = 0;
    if (m) sora_totk_mem_read(m + 0x1a, &fb, 1);
    bool held = (fb & 8) != 0;
    for (int i = 0; i < ne; i++) {
        uint64_t h = hash_of(e[i].actor);
        if (h) placed_e++;
        else spawn_e++, near_spawn_e += e[i].dist <= 60.0f;
        if (!seen(e[i].actor, e[i].id) && ws >= 0) {
            bool late = ws >= 8;
            if (late) {
                if (h) P.new_placed_e++;
                else P.new_spawn_e++, P.new_spawn_e_set += held;
            }
            if (late || P.all)
                LOG("NEW enemy %s %s at %.1f m (pos %.0f %.0f %.0f) life %d, world %.1f s, bit3 %d", e[i].name, h ? "PLACED" : "spawned(hash 0)",
                    e[i].dist, e[i].pos[0], e[i].pos[1], e[i].pos[2], e[i].life, ws, held);
        }
    }
    static SoraTotkEnemy o[NE];
    int no = (wf & 2) ? 0 : sora_totk_objects(o, NE, 0);
    int spawn_a = 0, placed_a = 0;
    for (int i = 0; i < no; i++) {
        if (!is_animal(o[i].name)) continue;
        uint64_t h = hash_of(o[i].actor);
        if (h) placed_a++;
        else spawn_a++;
        if (!seen(o[i].actor, o[i].id) && ws >= 0) {
            bool late = ws >= 8;
            if (late) {
                if (h) P.new_placed_a++;
                else P.new_spawn_a++, P.new_spawn_a_set += held;
            }
            if (late || P.all)
                LOG("NEW animal %s %s at %.1f m, world %.1f s, bit3 %d", o[i].name, h ? "PLACED" : "spawned(hash 0)", o[i].dist, ws, held);
        }
    }
    if (!(wf & 2) && ne > 0 && spawn_e < P.prev_spawn_e) P.gone_spawn_e += (unsigned)(P.prev_spawn_e - spawn_e);
    if (!(wf & 2)) P.prev_spawn_e = spawn_e;
    if (now >= P.next_st) {
        P.next_st = now + 5000;
        uint32_t f18 = 0;
        uint64_t p38 = 0;
        int8_t b38 = 0;
        if (m) sora_totk_mem_read(m + 0x18, &f18, 4), p38 = rp(m + 0x38);
        if (p38) sora_totk_mem_read(p38 + 0xb, &b38, 1);
        LOG("st world %.1f s flags %u upd %u: mgr %#llx +0x18 %08x +0x1a %02x (bit3 %d) [+0x38]+0xb %d; enemies %d (spawned %d, near60 %d, placed %d), "
            "animals spawned %d placed %d; NEW after 8 s: spawned enemies %u (while bit3 %u), placed %u, spawned animals %u (while bit3 %u), "
            "placed animals %u; spawned enemies gone %u; link %s %.0f %.0f %.0f; scene \"%s\"",
            ws, wf, sora_totk_updates(), (unsigned long long)m, f18, fb, held, p38 ? b38 : -99, ne, spawn_e, near_spawn_e, placed_e,
            spawn_a, placed_a, P.new_spawn_e, P.new_spawn_e_set, P.new_placed_e, P.new_spawn_a, P.new_spawn_a_set, P.new_placed_a, P.gone_spawn_e,
            have_link ? "ok" : "-", link[0], link[1], link[2], P.bake);
    }
}

__declspec(dllexport) void sora_mod_present(void) {}
__declspec(dllexport) void sora_mod_unload(void) {
    if (P.we_set && !P.cleared && P.mgr) {   // (a probe must leave the game as it found it)
        uint8_t b = 0;
        if (sora_totk_mem_read(P.mgr + 0x1a, &b, 1) == 1 && (b & 8)) __atomic_fetch_and((volatile uint8_t *)(uintptr_t)(P.mgr + 0x1a), (uint8_t)~8u, __ATOMIC_SEQ_CST);
    }
}
