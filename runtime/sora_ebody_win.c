// Sora in TotK: the enemy body-velocity bridge (s321 helper `airhold`, D:/SoraBotW/recon/s321/S321_HELPER_AIRHOLD.md),
// the Tears side of Legend of Kairi's KH2 air hit reactions (sw-a41 runtime/sora_airhold.h + runtime/linkpos.c
// linkpos_enemy_vel). Declared in sora_ebody.h. TotK 1.4.3, main = MOD_MAIN_BASE.
//
// Two ways to move a hit enemy, as LoK has two:
//  - the controller lift (LoK linkpos_enemy_vel: "the game's gravity replaced"): an actor that walks with a character
//    controller (Cct) gets its velocity from the Cct velocity step main+0x560ab0 (an indirect call: sora_host_win.c
//    reroutes it for Link's KH2 movement, cct_step_hook; cct = [[x3 + 0x58] + 8], x2 = the step's velocity out, the
//    mode at x0 + 0x50: 0 on the ground, 1 in the air, 2+ other; s320 probe t5). For a lifted Cct the step runs as
//    the game's, then its own share is replaced by ours: out = out before the step + v. Same Cct reach as Link's
//    (sora_host_win.c link_cct): holder = [[[actor + 0x228] + 0x50] + 0x20] + 0x10, cct = [holder + 8] (RECON2 R3, the
//    getter main+0x502b54).
//  - one setLinearVelocity on the actor's main rigid body (LoK ah_body_vel on ragdoll bodies): main+0x567750(body, &v,
//    0) (RECON2 R4, VERIFIED static: NaN check, clamp to the body's max speed, writes the motion +0x44, flag 0x80 at
//    motion +0xd4), body = [[[actor + 0x228] + 0x50] + 0x20] + 0x150 (main+0x98b050).
// Nothing runs until the driver asks: no lift = cct_step_hook's call here returns at its first test (an atomic count).
#include <math.h>
#include <stdatomic.h>
#include <stdint.h>
#include <string.h>
#include <windows.h>

#include "dispatch.h"
#include "host.h"
#include "layout.h"
#include "sora_ebody.h"

#define SORA_API __declspec(dllexport)
#define EB_MAX 8
#define EB_HOLD_UPDATES 2          // a lift lapses this many player updates after the driver's last renewal
#define EB_SET_LINVEL 0x567750ull  // main+: RigidBody::setLinearVelocity(body, const Vec3f *v, 0)

unsigned sora_totk_updates(void);  // sora_host_win.c

static int readable(uint64_t a, uint64_t n) { return a && mem_guest_readable(a, n); }
static uint64_t q64(uint64_t a) { return readable(a, 8) ? *(const uint64_t *)(uintptr_t)a : 0; }
static uint32_t q32(uint64_t a) { return readable(a, 4) ? *(const uint32_t *)(uintptr_t)a : 0; }

typedef struct {
    uint64_t actor, cct;
    uint32_t id;
    float v[3];
    unsigned at;               // sora_totk_updates() at the last renewal
    int keep;                  // (s324 tcoop03d) on = 2: the row is kept (facing) but the velocity is the game's own
    unsigned steps, lifted, other;
    int mode;
    float game_v[3], our_v[3];
    float ymax, y0;
    float yaw;                 // (s324 tcoop03d) the facing asked (sora_totk_enemy_face), NaN = none
    unsigned yaw_at, faced;    //   renewed at; apply steps turned
    float face_w;              //   the last turn rate written (rad/s, log)
} Lift;
static Lift g_l[EB_MAX];
static SRWLOCK g_lock = SRWLOCK_INIT;
static atomic_int g_n;         // lifts on (the step's first test, read without the lock)
static atomic_uint g_steps_all;

// a live actor (as sora_hit_win.c sora_totk_hit's check: id, not going away)
static int actor_ok(uint64_t actor, uint32_t id) {
    return readable(actor + 0x10, 0x18) && q32(actor + 0x10) == id && q32(actor + 0x24) - 7u >= 5u;
}
static uint64_t phys_of(uint64_t actor) { return q64(q64(q64(actor + 0x228) + 0x50) + 0x20); }
static uint64_t cct_of(uint64_t actor) {
    uint64_t h = q64(phys_of(actor) + 0x10), c = h ? q64(h + 8) : 0;
    return c && readable(c, 0x20) && q64(c) ? c : 0;
}
static uint64_t body_of(uint64_t actor) {
    uint64_t b = q64(phys_of(actor) + 0x150);
    return b && readable(b, 0x180) ? b : 0;
}
// the body's next / last linear velocity, as setLinearVelocity reads it (motion +0x44 while its flag 0x80 is set,
// else the body's own +0xf8)
static void body_vel_read(uint64_t b, float out[3]) {
    out[0] = out[1] = out[2] = 0;
    if (!b) return;
    uint64_t m = q64(b + 0x60);
    const float *v = (const float *)(uintptr_t)(b + 0xf8);
    if (m && readable(m + 0x44, 0x94) && (q32(m + 0xd4) >> 7 & 1)) v = (const float *)(uintptr_t)(m + 0x44);
    memcpy(out, v, 12);
}

static void lift_off(int i, const char *why) {   // (lock held)
    Lift *l = &g_l[i];
    rt_logf("[sora-ebody] lift off %llx (%s): %u Cct steps, %u lifted, %u left to the game (mode 2+), last mode %d, rose %+.2f m\n",
            (unsigned long long)l->actor, why, l->steps, l->lifted, l->other, l->mode, l->ymax);
    if (l->faced) rt_logf("[sora-ebody]   (s324 tcoop03d) facing: %u apply steps turned, last %.2f rad/s\n", l->faced, l->face_w);
    memset(l, 0, sizeof *l);
    atomic_fetch_sub(&g_n, 1);
}

SORA_API int sora_totk_enemy_vel(uint64_t actor, uint32_t id, int on, float vx, float vy, float vz) {
    int k = -1, free_i = -1, ret;
    AcquireSRWLockExclusive(&g_lock);
    unsigned now = sora_totk_updates();
    for (int i = 0; i < EB_MAX; i++) {   // (stale lifts go first: a driver that stopped renewing)
        if (g_l[i].actor && now - g_l[i].at > EB_HOLD_UPDATES) lift_off(i, "not renewed");
        if (g_l[i].actor == actor && g_l[i].id == id && actor) k = i;
        else if (!g_l[i].actor && free_i < 0) free_i = i;
    }
    if (!on) {
        if (k >= 0) lift_off(k, "the driver let go");
        ret = k >= 0;
    } else if (!actor_ok(actor, id) || !(vx == vx && vy == vy && vz == vz)) {
        if (k >= 0) lift_off(k, "the actor is gone");
        ret = -1;
    } else {
        uint64_t cct = cct_of(actor);
        if (!cct) ret = 0;
        else if (k < 0 && free_i < 0) ret = -1;
        else if (!sora_host_cct_hook()) ret = -1;
        else {
            if (k < 0) {
                k = free_i;
                memset(&g_l[k], 0, sizeof g_l[k]);
                g_l[k].actor = actor, g_l[k].id = id, g_l[k].mode = -1, g_l[k].yaw = NAN;
                g_l[k].y0 = readable(actor + 0x2b4, 12) ? ((const float *)(uintptr_t)(actor + 0x2b4))[1] : 0;
                atomic_fetch_add(&g_n, 1);
                rt_logf("[sora-ebody] lift on %llx id %u: cct %llx (vt main+%#llx), body %llx\n", (unsigned long long)actor, id,
                        (unsigned long long)cct, (unsigned long long)(q64(cct) - MOD_MAIN_BASE), (unsigned long long)body_of(actor));
            }
            Lift *l = &g_l[k];
            l->cct = cct, l->v[0] = vx, l->v[1] = vy, l->v[2] = vz, l->at = now, l->keep = on == 2;
            if (readable(actor + 0x2b4, 12)) {
                float y = ((const float *)(uintptr_t)(actor + 0x2b4))[1] - l->y0;
                if (y > l->ymax) l->ymax = y;
            }
            ret = 1;
        }
    }
    ReleaseSRWLockExclusive(&g_lock);
    return ret;
}

// (sora_host_win.c cct_step_hook, any thread that steps physics) every non-Link Cct step
int sora_ebody_step(Cpu *c, uint64_t cct, void (*orig)(Cpu *)) {
    if (!atomic_load_explicit(&g_n, memory_order_acquire)) return 0;
    float v[3];
    int k = -1, keep = 0;
    unsigned now = sora_totk_updates();
    AcquireSRWLockShared(&g_lock);
    for (int i = 0; i < EB_MAX; i++)
        if (g_l[i].actor && g_l[i].cct == cct && now - g_l[i].at <= EB_HOLD_UPDATES) { k = i, keep = g_l[i].keep, memcpy(v, g_l[i].v, 12); break; }
    ReleaseSRWLockShared(&g_lock);
    if (k < 0 || keep) return 0;   // (s324 tcoop03d: on = 2 keeps the game's own step)
    atomic_fetch_add_explicit(&g_steps_all, 1, memory_order_relaxed);
    uint32_t mode = readable(c->x[0] + 0x50, 4) ? *(const uint32_t *)(uintptr_t)(c->x[0] + 0x50) : 9;
    uint64_t out = c->x[2];
    Lift *l = &g_l[k];   // (counters: only this actor's own steps write them; a torn log number is harmless)
    l->steps++, l->mode = (int)mode;
    if (mode > 1 || !readable(out, 12)) { l->other++; return 0; }
    float o0[3];
    memcpy(o0, (const void *)(uintptr_t)out, 12);
    orig(c);
    float *o = (float *)(uintptr_t)out;
    for (int j = 0; j < 3; j++) l->game_v[j] = o[j] - o0[j], o[j] = o0[j] + v[j], l->our_v[j] = v[j];
    l->lifted++;
    return 1;
}

// (s324 tcoop03d) the facing: see sora_ebody.h. As sora_host_win.c cct_face_hook for Link: the apply module's x2 block
// +0xc = the angular velocity it queues on the body (world rad/s), dt = the step context [x3 + 0x44], the body pose
// [cct + 0x18] + 0x98 (3x4, row 0 = (cos, 0, sin) at a yaw).
SORA_API int sora_totk_enemy_face(uint64_t actor, uint32_t id, float yaw) {
    if (yaw == yaw && !sora_host_face_hook()) return -1;
    int ret = 0;
    AcquireSRWLockExclusive(&g_lock);
    unsigned now = sora_totk_updates();
    for (int i = 0; i < EB_MAX; i++)
        if (actor && g_l[i].actor == actor && g_l[i].id == id && now - g_l[i].at <= EB_HOLD_UPDATES) {
            g_l[i].yaw = yaw, g_l[i].yaw_at = now, ret = 1;
            break;
        }
    ReleaseSRWLockExclusive(&g_lock);
    return ret;
}
int sora_ebody_face(Cpu *c, uint64_t cct) {
    if (!atomic_load_explicit(&g_n, memory_order_acquire)) return 0;
    float yaw = NAN;
    int k = -1;
    unsigned now = sora_totk_updates();
    AcquireSRWLockShared(&g_lock);
    for (int i = 0; i < EB_MAX; i++)
        if (g_l[i].actor && g_l[i].cct == cct && now - g_l[i].at <= EB_HOLD_UPDATES && now - g_l[i].yaw_at <= EB_HOLD_UPDATES) {
            k = i, yaw = g_l[i].yaw;
            break;
        }
    ReleaseSRWLockShared(&g_lock);
    if (k < 0 || !(yaw == yaw)) return 0;
    uint64_t bd = q64(cct + 0x18), out = c->x[2];
    float dt = readable(c->x[3] + 0x44, 4) ? *(const float *)(uintptr_t)(c->x[3] + 0x44) : 0;
    if (!bd || !readable(bd + 0x98, 0x30) || !readable(out, 0x18) || !(dt > 1e-4f && dt < 0.25f)) return 0;
    const float *b = (const float *)(uintptr_t)(bd + 0x98);
    if (!(b[2] * b[2] + b[10] * b[10] > 0.25f)) return 0;
    float d = remainderf(yaw - atan2f(b[2], b[10]), 6.2831853f);
    float *o = (float *)(uintptr_t)out;
    o[3] = 0, o[4] = d / dt, o[5] = 0;
    g_l[k].faced++, g_l[k].face_w = o[4];   // (counters: only this actor's own steps write them, as sora_ebody_step's)
    return 1;
}

static uint8_t g_cpu_save[sizeof(Cpu)];
SORA_API int sora_totk_body_vel(uint64_t actor, uint32_t id, const float v[3]) {
    if (!v || !actor_ok(actor, id) || !(v[0] == v[0] && v[1] == v[1] && v[2] == v[2])) return -1;
    uint64_t b = body_of(actor), fn = MOD_MAIN_BASE + EB_SET_LINVEL;
    if (!b) return 0;
    Cpu *c = kern_cpu();
    if (!c || !rt_dispatch_lookup(fn)) return -1;
    uint64_t buf = (c->sp - 0x400) & ~15ull;
    if (!readable(buf - 0x200, 0x210)) return -1;
    memcpy(g_cpu_save, c, sizeof(Cpu));
    float *g = (float *)(uintptr_t)buf;
    g[0] = v[0], g[1] = v[1], g[2] = v[2], g[3] = 0;
    c->sp = buf - 0x200;
    rt_call(c, fn, 3, b, buf, (uint64_t)0);
    memcpy(c, g_cpu_save, sizeof(Cpu));
    static int said;
    if (!said++) rt_logf("[sora-ebody] first body velocity call: actor %llx body %llx v %.2f %.2f %.2f\n", (unsigned long long)actor,
                         (unsigned long long)b, v[0], v[1], v[2]);
    return 1;
}

SORA_API int sora_totk_enemy_body(uint64_t actor, uint32_t id, SoraTotkEBody *out) {
    if (!out || !actor_ok(actor, id)) return 0;
    memset(out, 0, sizeof *out);
    out->cct = cct_of(actor), out->body = body_of(actor), out->mode = -1;
    body_vel_read(out->body, out->body_v);
    AcquireSRWLockShared(&g_lock);
    for (int i = 0; i < EB_MAX; i++)
        if (g_l[i].actor == actor && g_l[i].id == id) {
            out->mode = g_l[i].mode, out->steps = g_l[i].steps, out->lifted = g_l[i].lifted;
            memcpy(out->game_v, g_l[i].game_v, 12), memcpy(out->our_v, g_l[i].our_v, 12);
        }
    ReleaseSRWLockShared(&g_lock);
    return 1;
}
