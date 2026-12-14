// Sora in TotK (s321 gear2): the general attach bridge, runtime/sora_attach.h has the rules. Ported from Legend of Kairi
// (D:/SoraBotW/src/sw-a41 runtime/linkpos.c, s128-s131 "Link's BotW melee weapon in Sora's hand": linkpos_weapon_hand2,
// wpn_hand_actor, wpn_model, linkpos_weapon_shown, linkpos_weapon_lead), one slot per attached actor instead of the one
// weapon. LoK moved the weapon's gsys::Model in BotW's calcWorld hook; TotK's place for it is the generic actor calc
// main+0x245030, where every actor's world matrix goes into its model (set sorattach, recomp/patches-v143.txt, page +0xf20).
#include <math.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

#include "host.h"
#include "sora_attach.h"

#if __has_include("patches.h")
#include "patches.h"
#endif

#ifdef RT_PATCH_PAGE

#define SORA_API __declspec(dllexport)
#define HOST_SORA_ATTACH (RT_PATCH_PAGE + 0xf20)
#define SORA_ATTACH_FRESH 4   // player updates a slot stays live after the driver's last call (LoK WPN_FRESH 4 game frames)
#define M_MTX 0x1f8           // the model's sead::Matrix34f (row-major, column 3 = position), written by main+0x245030

unsigned sora_totk_updates(void);                          // sora_host_win.c
int sora_draw_bone_world(int bone, float out[12], float vel[3]);   // sora_draw_win.c
void sora_draw_bones_want(int on);
float sora_draw_bone_face(void);   // (s321 menus) the face of the last bone publish (rad)

static int readable(uint64_t a, uint64_t n) { return a && mem_guest_readable(a, n); }
static uint64_t q64(uint64_t a) { return readable(a, 8) ? *(const uint64_t *)(uintptr_t)a : 0; }
static uint32_t q32(uint64_t a) { return readable(a, 4) ? *(const uint32_t *)(uintptr_t)a : 0; }

typedef struct {
    uint64_t actor;
    uint32_t id;
    int bone, flags;
    float off[8];
    unsigned upd;                 // sora_totk_updates() at the driver's last call (0 = free)
    volatile unsigned shown_upd;  // ... at the hook's last move (0 = never)
    volatile unsigned moves;
    float game[12];               // (s321 menus) the game's own model matrix at the last move (sora_totk_attach_game)
    volatile unsigned game_upd;   // ... sora_totk_updates() then (0 = none)
    float world[12];              // (s337 tgear) SORA_ATTACH_WORLD: the driver's model matrix (sora_totk_attach_world)
} Slot;
static Slot g_s[SORA_ATTACH_SLOTS];
static SRWLOCK g_lock = SRWLOCK_INIT;
static atomic_int g_live;          // slots in use: 0 = the hook returns at once (every attached actor of the world passes it)
static volatile int g_lead_ms = 17;   // (LoK s130 wlead, tuned live in BotW; GUESS for TotK until measured)
static atomic_uint g_calls, g_misses;

static int slot_fresh(const Slot *s, unsigned now) { return s->upd && now - s->upd <= SORA_ATTACH_FRESH; }

static void name_of(uint64_t actor, char *out, int cap) {
    uint64_t s = q64(actor + 0x218);
    int i = 0;
    for (; i < cap - 1 && readable(s + (uint64_t)i, 1); i++) {
        char ch = *(const char *)(uintptr_t)(s + (uint64_t)i);
        if (ch < 32 || ch > 126) break;
        out[i] = ch;
    }
    out[i] = 0;
}

// (s321 gear2 research, the first 4 attaches only) a model's unit list as main+0x24cc30 walks it: M+0x30 count, M+0x38
// entries (*entry = the unit; entry +0x18 / +0x1a = parent unit / bone, -1 = none; +0x1c; +0x1e flags), unit +0x40 (non-zero:
// the root is NOT taken from M+0x1f8, an identity is used: GUESS a bind to another model; a later user whose actor shows a
// non-zero +0x40 here will not move), unit +0xc / +0x12 (u16 flags). Live s321: Weapon_Sword_002 (fused) and Link = 1 unit,
// no parent, +0x40 0.
int sora_totk_player(uint64_t *state, uint64_t *actor);   // sora_host_win.c
static void model_dump(const char *tag, uint64_t m) {
    if (!readable(m + 0x28, 0x28)) return;
    int n = (int)q32(m + 0x30);
    uint64_t arr = q64(m + 0x38);
    rt_logf("[sora-attach] %s model %llx: %d unit(s), M+0x48 %llx, M+0x240 %02x\n", tag, (unsigned long long)m, n,
            (unsigned long long)q64(m + 0x48), readable(m + 0x240, 1) ? *(const uint8_t *)(uintptr_t)(m + 0x240) : 0xff);
    for (int i = 0; i < n && i < 6; i++) {
        uint64_t e = q64(arr + 8 * (uint64_t)i), u = q64(e);
        if (!readable(e, 0x20) || !readable(u, 0x48)) continue;
        rt_logf("[sora-attach]   unit %d %llx (vt main+%llx): entry parent %d bone %d +1c %u +1e %02x; unit +0x8 %08x +0xc %04x "
                "+0xe %04x +0x10 %04x +0x12 %04x +0x40 %llx +0x48 %llx\n", i, (unsigned long long)u, (unsigned long long)(q64(u) - 0x7000000000ull),
                *(const int16_t *)(uintptr_t)(e + 0x18), *(const int16_t *)(uintptr_t)(e + 0x1a), *(const uint16_t *)(uintptr_t)(e + 0x1c),
                *(const uint8_t *)(uintptr_t)(e + 0x1e), q32(u + 8), *(const uint16_t *)(uintptr_t)(u + 0xc),
                *(const uint16_t *)(uintptr_t)(u + 0xe), *(const uint16_t *)(uintptr_t)(u + 0x10), *(const uint16_t *)(uintptr_t)(u + 0x12),
                (unsigned long long)q64(u + 0x40), (unsigned long long)q64(u + 0x48));
    }
}

SORA_API int sora_totk_attach(int slot, uint64_t actor, uint32_t id, int bone, const float off[8], int flags) {
    if (slot < 0 || slot >= SORA_ATTACH_SLOTS || !readable(actor + 0x10, 0x18) || q32(actor + 0x10) != id) return 0;
    if (bone < SORA_ATTACH_GRIP) return 0;
    unsigned now = sora_totk_updates();
    Slot *s = &g_s[slot];
    int was = slot_fresh(s, now), same = s->actor == actor && s->id == id;
    AcquireSRWLockExclusive(&g_lock);
    if (!same) s->shown_upd = 0, s->moves = 0, s->game_upd = 0;
    s->actor = actor, s->id = id, s->bone = bone, s->flags = flags & ~SORA_ATTACH_WORLD;   // (review337c B8: WORLD only via attach_world)
    for (int i = 0; i < 8; i++) s->off[i] = off ? off[i] : i == 4 ? 1.0f : 0.0f;
    s->upd = now ? now : 1;
    int live = 0;
    for (int i = 0; i < SORA_ATTACH_SLOTS; i++) live += g_s[i].upd != 0;
    atomic_store(&g_live, live);
    ReleaseSRWLockExclusive(&g_lock);
    sora_draw_bones_want(1);
    if (!was || !same) {
        char nm[48];
        name_of(actor, nm, sizeof nm);
        rt_logf("[sora-attach] slot %d: %s actor %llx id %u -> Sora's bone %d (back %.2f m, turn %.0f %.0f %.0f, scale %.2f, "
                "point %.3f %.3f %.3f)%s\n", slot, nm, (unsigned long long)actor, id, bone, s->off[0], s->off[1], s->off[2],
                s->off[3], s->off[4], s->off[5], s->off[6], s->off[7], flags & SORA_ATTACH_SHOW ? ", shown while Link is hidden" : "");
        static int dumps;
        uint64_t link = 0;
        if (dumps++ < 4) {
            model_dump(nm, q64(q64(q64(actor + 0x228) + 8) + 0x28));
            if (sora_totk_player(NULL, &link) && link) model_dump("Link", q64(q64(q64(link + 0x228) + 8) + 0x28));
        }
    }
    return 1;
}

// (s337 tgear) a co-op friend's weapon (an actor the driver made): the driver's own world matrix, no bone of the local Sora
SORA_API int sora_totk_attach_world(int slot, uint64_t actor, uint32_t id, const float mtx[12], int flags) {
    if (slot < 0 || slot >= SORA_ATTACH_SLOTS || !mtx || !readable(actor + 0x10, 0x18) || q32(actor + 0x10) != id) return 0;
    for (int i = 0; i < 12; i++)
        if (!(mtx[i] == mtx[i]) || fabsf(mtx[i]) > 1e7f) return 0;   // (a NaN / a wild number: not written)
    unsigned now = sora_totk_updates();
    Slot *s = &g_s[slot];
    int was = slot_fresh(s, now), same = s->actor == actor && s->id == id;
    AcquireSRWLockExclusive(&g_lock);
    if (!same) s->shown_upd = 0, s->moves = 0, s->game_upd = 0;
    s->actor = actor, s->id = id, s->bone = 0, s->flags = (flags & SORA_ATTACH_SHOW) | SORA_ATTACH_WORLD;
    for (int i = 0; i < 8; i++) s->off[i] = i == 4 ? 1.0f : 0.0f;
    memcpy(s->world, mtx, sizeof s->world);
    s->upd = now ? now : 1;
    int live = 0;
    for (int i = 0; i < SORA_ATTACH_SLOTS; i++) live += g_s[i].upd != 0;
    atomic_store(&g_live, live);
    ReleaseSRWLockExclusive(&g_lock);
    if (!was || !same) {
        char nm[48];
        name_of(actor, nm, sizeof nm);
        rt_logf("[sora-attach] slot %d: %s actor %llx id %u -> a world matrix of the driver's (at %.2f %.2f %.2f)\n", slot, nm,
                (unsigned long long)actor, id, mtx[3], mtx[7], mtx[11]);
    }
    return 1;
}

static void slot_free(int i, const char *why) {
    Slot *s = &g_s[i];
    if (!s->upd) return;
    char nm[48];
    name_of(s->actor, nm, sizeof nm);
    AcquireSRWLockExclusive(&g_lock);
    s->upd = 0, s->actor = 0, s->shown_upd = 0;
    int live = 0;
    for (int k = 0; k < SORA_ATTACH_SLOTS; k++) live += g_s[k].upd != 0;
    atomic_store(&g_live, live);
    ReleaseSRWLockExclusive(&g_lock);
    if (!live) sora_draw_bones_want(0);
    rt_logf("[sora-attach] slot %d: %s let go (%s; %u moves): the game's own place again\n", i, nm[0] ? nm : "?", why, s->moves);
}
SORA_API void sora_totk_detach(int slot) {
    if (slot >= 0 && slot < SORA_ATTACH_SLOTS) slot_free(slot, "detach");
}
SORA_API int sora_totk_attach_shown(int slot) {
    if (slot < 0 || slot >= SORA_ATTACH_SLOTS) return 0;
    unsigned sh = g_s[slot].shown_upd, now = sora_totk_updates();
    return g_s[slot].upd && sh && now - sh <= 2;
}
SORA_API int sora_totk_attach_game(int slot, float out[12]) {
    if (slot < 0 || slot >= SORA_ATTACH_SLOTS || !out) return 0;
    Slot *s = &g_s[slot];
    unsigned gu = s->game_upd, now = sora_totk_updates();
    if (!s->upd || !gu || now - gu > 2) return 0;
    memcpy(out, s->game, sizeof s->game);
    return 1;
}
int sora_attach_show_list(uint64_t actors[SORA_ATTACH_SLOTS], uint32_t ids[SORA_ATTACH_SLOTS]) {
    int n = 0;
    if (!atomic_load(&g_live)) return 0;
    unsigned now = sora_totk_updates();
    for (int i = 0; i < SORA_ATTACH_SLOTS; i++)
        if (g_s[i].actor && (g_s[i].flags & SORA_ATTACH_SHOW) && slot_fresh(&g_s[i], now)) actors[n] = g_s[i].actor, ids[n] = g_s[i].id, n++;
    return n;
}
SORA_API void sora_totk_attach_lead(int ms) { g_lead_ms = ms < -200 ? -200 : ms > 200 ? 200 : ms; }

// (sora_host_win.c, game thread, once per player update after the driver) slots the driver stopped calling let go
void sora_attach_frame(void) {
    if (!atomic_load(&g_live)) return;
    unsigned now = sora_totk_updates();
    for (int i = 0; i < SORA_ATTACH_SLOTS; i++)
        if (g_s[i].upd && !slot_fresh(&g_s[i], now)) slot_free(i, "not asked for lately");
}

int sora_attach_shows(uint64_t actor) {
    if (!actor || !atomic_load(&g_live)) return 0;
    unsigned now = sora_totk_updates();
    for (int i = 0; i < SORA_ATTACH_SLOTS; i++)
        if (g_s[i].actor == actor && (g_s[i].flags & SORA_ATTACH_SHOW) && slot_fresh(&g_s[i], now)) return 1;
    return 0;
}

SORA_API int sora_totk_actor_life(uint64_t actor, uint32_t id, int *life) {
    if (!readable(actor + 0x10, 0x18) || q32(actor + 0x10) != id) return 0;
    uint64_t lc = q64(q64(actor + 0x228) + 0x2f8), h = lc ? q64(lc + 0x1830) : 0;
    if (!lc || q64(lc + 0x18) != actor || !readable(h + 8, 4)) return 0;
    if (life) *life = (int32_t)q32(h + 8);
    return 1;
}

// The set sorattach's site (main+0x245b54 in the generic actor calc main+0x245030, `str q0, [x20, #0x20]` kept, the last of
// the three stores of the actor's world matrix into its model): x13 = the model M, x19 = the actor. Writes no register; for
// an actor in a live slot (its model checked: [[[actor+0x228]+8]+0x28] == M) it writes M+0x1f8 (LoK wpn_model: the
// model's axes from Sora's bone, turned, scaled, its grip point on the bone).
static void sora_attach_hook(Cpu *c) {
    // (every actor of the world passes here each update: a read only, no shared write, until a slot is live)
    if (!atomic_load_explicit(&g_calls, memory_order_relaxed) && !atomic_exchange(&g_calls, 1)) rt_logf("[sora-attach] first actor model update seen (model %llx actor %llx)\n",
        (unsigned long long)c->x[13], (unsigned long long)c->x[19]);
    if (!atomic_load_explicit(&g_live, memory_order_acquire)) return;
    const uint64_t m = c->x[13], actor = c->x[19];
    int any = 0;   // (plain reads first: the lock only for an actor that is in a slot)
    for (int i = 0; i < SORA_ATTACH_SLOTS; i++) any |= *(volatile uint64_t *)&g_s[i].actor == actor;
    if (!any) return;
    unsigned now = sora_totk_updates();
    float off[8], wm[12];
    int bone = 0, k = -1, fl = 0;
    AcquireSRWLockShared(&g_lock);
    for (int i = 0; i < SORA_ATTACH_SLOTS; i++)
        if (g_s[i].actor == actor && slot_fresh(&g_s[i], now)) {
            k = i, bone = g_s[i].bone, fl = g_s[i].flags;
            memcpy(off, g_s[i].off, sizeof off);
            if (fl & SORA_ATTACH_WORLD) memcpy(wm, g_s[i].world, sizeof wm);   // (s337 tgear)
            break;
        }
    uint32_t id = k >= 0 ? g_s[k].id : 0;
    ReleaseSRWLockShared(&g_lock);
    if (k < 0 || q32(actor + 0x10) != id || q64(q64(q64(actor + 0x228) + 8) + 0x28) != m || !readable(m + M_MTX, 0x30)) return;
    memcpy(g_s[k].game, (const void *)(uintptr_t)(m + M_MTX), sizeof g_s[k].game), g_s[k].game_upd = now ? now : 1;   // (s321 menus)
    if (fl & SORA_ATTACH_WORLD) {   // (s337 tgear) the driver's matrix as given (no bone of the local Sora, no lead)
        float *w = (float *)(uintptr_t)(m + M_MTX), bef[3] = {w[3], w[7], w[11]};
        memcpy(w, wm, sizeof wm);
        g_s[k].shown_upd = now ? now : 1;
        unsigned n = g_s[k].moves++;
        if (n < 3 || n % 3600 == 0)
            rt_logf("[sora-attach] slot %d: move #%u model %llx %.2f %.2f %.2f -> %.2f %.2f %.2f (world matrix)\n", k, n + 1,
                    (unsigned long long)m, bef[0], bef[1], bef[2], w[3], w[7], w[11]);
        return;
    }
    if (fl & SORA_ATTACH_KEEP) { g_s[k].shown_upd = now ? now : 1, g_s[k].moves++; return; }   // (the game's own place)
    float g[12], vel[3];
    if (!sora_draw_bone_world(bone, g, vel)) {
        if (!atomic_fetch_add(&g_misses, 1)) rt_logf("[sora-attach] slot %d: no fresh body pose of Sora: left where the game put it\n", k);
        return;
    }
    {   // (LoK s129) lead by his feet velocity x g_lead_ms
        float t = (float)g_lead_ms / 1000.0f;
        g[3] += vel[0] * t, g[7] += vel[1] * t, g[11] += vel[2] * t;
    }
    float *w = (float *)(uintptr_t)(m + M_MTX), bef[3] = {w[3], w[7], w[11]}, out[12];
    if (fl & SORA_ATTACH_POS) {   // (s321 menus, LoK sh_model_place with shkeep 1: translation only, the game's rotation stays)
        float fc = sora_draw_bone_face(), sn = sinf(fc), cs = cosf(fc);
        memcpy(out, w, sizeof out);
        out[3] = g[3] + cs * off[5] + sn * off[7], out[7] = g[7] + off[6], out[11] = g[11] - sn * off[5] + cs * off[7];
    } else sora_attach_mtx(g, off, out);
    memcpy(w, out, sizeof out);
    g_s[k].shown_upd = now ? now : 1;
    unsigned n = g_s[k].moves++;
    if (n < 3 || n % 3600 == 0)
        rt_logf("[sora-attach] slot %d: move #%u model %llx %.2f %.2f %.2f -> %.2f %.2f %.2f (bone %d, lead %d ms)\n", k, n + 1,
                (unsigned long long)m, bef[0], bef[1], bef[2], w[3], w[7], w[11], bone, g_lead_ms);
}

__attribute__((constructor)) static void sora_attach_register(void) {
    if (rt_game_version == 143) rt_register_host(HOST_SORA_ATTACH, sora_attach_hook);
}

#endif
