// Sora in TotK (s320 mimic): Link's bone world matrices for the driver DLL (declared in runtime/sora_bones.h, exported
// into totk.dll.a). TotK 1.4.3, main = MOD_MAIN_BASE. Found with Ghidra headless (s320 helper "mimic", report
// D:/SoraBotW/recon/s320/S320_HELPER_MIMIC.md) in the gear attach of FUN main+0x3205b0 (it puts a weapon on its owner's
// bone: the owner's model, a bone found by name in one of its units, that unit's bone world matrix):
//   holder  = [comps + 8] (comps = [actor + 0x228]); its vt+0xf0 (default main+0xb2d7c0 = ldr x0, [x0, #0x28]) gives the
//             model M = [holder + 0x28]
//   M       + 0x20 s32 unit count, + 0x28 array of unit handles: unit i = [[array + i * 8]]
//   unit    vt+0x40 = find a bone by name (default main+0x8273d0): the name table (nn::util::ResDic) =
//             [[[[[unit + 0xd8] + 0x60] + 0x10] + 0x18] + 8] (ResModel -> ResSkeleton -> bone dictionary): s32 count +4,
//             node k (0 = root) at +8 + k * 0x10 {s32 ref bit, u16 child[2], +8 name: u16 length + the characters};
//             bone index = node - 1
//           vt+0x78 = the bone's world matrix (default main+0xabec): [[unit + 0x110] + 0x20] + bone * 0x40, 16 floats,
//             column-major (axes x, y, z, then the position); when u16 [unit + 0x2fc] bit 8 is set, the floats at
//             unit + 0x2e0 / 0x2e4 / 0x2e8 are added to the position (an origin shift)
// Only the defaults are read (a unit with another vt+0x78 is skipped: no guest call from here). Every pointer is
// checked with mem_guest_readable first, objects must have their vtable in main, nothing is scanned.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

#include "host.h"
#include "layout.h"
#include "sora_bones.h"

#define SORA_API __declspec(dllexport)
SORA_API int sora_totk_player(uint64_t *state, uint64_t *actor);   // (sora_host_win.c)

#define HOLDER_MODEL_FN 0xb2d7c0ull   // [comps + 8] vt+0xf0 default
#define UNIT_FIND_FN 0x8273d0ull      // unit vt+0x40 default (the name table path below is its own)
#define UNIT_MTX_FN 0xabecull         // unit vt+0x78 default (the matrix read below is its own)
enum { ACT_COMPS = 0x228, COMPS_HOLDER = 8, HOLDER_MODEL = 0x28, M_UNITS_N = 0x20, M_UNITS = 0x28, UNIT_RES = 0xd8,
       UNIT_MTX = 0x110, MTX_ARRAY = 0x20, UNIT_ORIGIN = 0x2e0, UNIT_FLAGS = 0x2fc, UNIT_SIZE = 0x300, BONE_STRIDE = 0x40,
       MAX_UNITS = 32, MAX_BONES = 1024 };

static int ok(uint64_t a, uint64_t n) { return a >= 0x10000 && a < (1ull << 47) && mem_guest_readable(a, n); }
static uint64_t q(uint64_t a) { return ok(a, 8) ? *(volatile const uint64_t *)(uintptr_t)a : 0; }
static uint32_t d(uint64_t a) { return ok(a, 4) ? *(volatile const uint32_t *)(uintptr_t)a : 0; }
static int in_main(uint64_t v) { return v >= MOD_MAIN_BASE && v < MOD_MAIN_BASE + MOD_MAIN_SIZE; }
static int game_object(uint64_t p, uint64_t n) { return !(p & 7) && ok(p, n) && in_main(q(p)); }
static uint64_t vfn(uint64_t obj, uint64_t slot) { return q(q(obj) + slot); }

// node k's name (k >= 1: bone k - 1) into out; its length, -1 when unreadable
static int node_name(uint64_t dict, int k, char *out, int cap) {
    uint64_t s = q(dict + 8 + (uint64_t)k * 0x10 + 8);
    if (!ok(s, 2)) return -1;
    unsigned len = *(volatile const uint16_t *)(uintptr_t)s;
    if (len > 127 || !ok(s + 2, len)) return -1;
    int n = 0;
    for (unsigned i = 0; i < len && n < cap - 1; i++) out[n++] = *(volatile const char *)(uintptr_t)(s + 2 + i);
    if (cap > 0) out[n < cap ? n : cap - 1] = 0;
    return (int)len;
}
static int dict_find(uint64_t dict, int n, const char *name) {
    char nm[128];
    for (int k = 1; k <= n; k++)
        if (node_name(dict, k, nm, sizeof nm) >= 0 && !strcmp(nm, name)) return k - 1;
    return -1;
}

typedef struct {
    uint64_t unit, dict, mtx;
    int n, skl, index, units;
    int shifted;
    float origin[3];
} Skel;
static struct { uint64_t dict; int skl; } g_cache = {0, -1};
static uint64_t g_said_unit;
static int g_said_names, g_said_holder;

static int link_skel(Skel *s) {
    uint64_t actor = 0;
    if (!sora_totk_player(NULL, &actor) || !game_object(actor, 0x2c0)) return 0;
    uint64_t comps = q(actor + ACT_COMPS), holder = comps ? q(comps + COMPS_HOLDER) : 0;
    if (!game_object(holder, HOLDER_MODEL + 8)) return 0;
    uint64_t fn = vfn(holder, 0xf0);
    if (fn != MOD_MAIN_BASE + HOLDER_MODEL_FN) {
        if (!g_said_holder++) rt_logf("[sora-bones] Link's model holder %llx: vt+0xf0 is main+%llx, not the plain getter: no bones\n",
                                      (unsigned long long)holder, (unsigned long long)(fn - MOD_MAIN_BASE));
        return 0;
    }
    uint64_t m = q(holder + HOLDER_MODEL);
    if (!ok(m, M_UNITS + 8)) return 0;
    int nu = (int)d(m + M_UNITS_N);
    uint64_t arr = q(m + M_UNITS);
    if (nu <= 0 || nu > MAX_UNITS || !ok(arr, (uint64_t)nu * 8)) return 0;
    for (int i = 0; i < nu; i++) {
        uint64_t unit = q(q(arr + (uint64_t)i * 8));
        if (!game_object(unit, UNIT_SIZE) || vfn(unit, 0x78) != MOD_MAIN_BASE + UNIT_MTX_FN) continue;
        uint64_t dict = q(q(q(q(q(unit + UNIT_RES) + 0x60) + 0x10) + 0x18) + 8);
        int n = ok(dict, 8) ? (int)d(dict + 4) : 0;
        if (n <= 0 || n > MAX_BONES || !ok(dict + 8, (uint64_t)(n + 1) * 0x10)) continue;
        int skl = dict == g_cache.dict ? g_cache.skl : dict_find(dict, n, "Skl_Root");
        g_cache.dict = dict, g_cache.skl = skl;
        if (skl < 0) continue;
        uint64_t mtx = q(q(unit + UNIT_MTX) + MTX_ARRAY);
        if (!ok(mtx, (uint64_t)n * BONE_STRIDE)) continue;
        s->unit = unit, s->dict = dict, s->mtx = mtx, s->n = n, s->skl = skl, s->index = i, s->units = nu;
        s->shifted = (*(volatile const uint16_t *)(uintptr_t)(unit + UNIT_FLAGS) >> 8) & 1;
        memcpy(s->origin, (const void *)(uintptr_t)(unit + UNIT_ORIGIN), sizeof s->origin);
        if (unit != g_said_unit) {
            g_said_unit = unit;
            rt_logf("[sora-bones] Link's skeleton: unit %d of %d (%llx, find vt+0x40 %s), %d bones, Skl_Root = bone %d, matrices %llx, "
                    "origin shift %s (%.2f %.2f %.2f)\n", i, nu, (unsigned long long)unit,
                    vfn(unit, 0x40) == MOD_MAIN_BASE + UNIT_FIND_FN ? "plain" : "OTHER", n, skl, (unsigned long long)mtx,
                    s->shifted ? "on" : "off", s->origin[0], s->origin[1], s->origin[2]);
            if (!g_said_names++) {   // (once a run: the whole name table, for the report's bone map)
                char line[600], nm[128];
                int len = 0;
                for (int k = 1; k <= n; k++) {
                    if (node_name(dict, k, nm, sizeof nm) < 0) snprintf(nm, sizeof nm, "?");
                    len += snprintf(line + len, sizeof line - (size_t)len, "%s%d %s", len ? ", " : "", k - 1, nm);
                    if (len > 480 || k == n) rt_logf("[sora-bones]   names: %s\n", line), len = 0;
                }
            }
        }
        return 1;
    }
    return 0;
}

SORA_API int sora_totk_link_bones(float *out, int max) {
    Skel s;
    if (!link_skel(&s)) return 0;
    int k = out && max > 0 ? (max < s.n ? max : s.n) : 0;
    if (k) {
        memcpy(out, (const void *)(uintptr_t)s.mtx, (size_t)k * BONE_STRIDE);
        if (s.shifted)
            for (int b = 0; b < k; b++)
                for (int j = 0; j < 3; j++) out[b * 16 + 12 + j] += s.origin[j];
    }
    return s.n;
}
SORA_API int sora_totk_link_bone_index(const char *name) {
    Skel s;
    if (!name || !link_skel(&s)) return -1;
    return dict_find(s.dict, s.n, name);
}
SORA_API int sora_totk_link_bone_name(int i, char *out, int cap) {
    Skel s;
    if (cap > 0 && out) out[0] = 0;
    if (!out || cap <= 0 || !link_skel(&s) || i < 0 || i >= s.n) return -1;
    return node_name(s.dict, i + 1, out, cap);
}
