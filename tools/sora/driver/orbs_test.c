// Host test of tools/sora/driver/sora_totk_orbs.h's pure part (LoK sora_orbs.h's counts, values, movement, slots, munny),
// no game. Build + run: sh tools/sora/driver/orbs_test.sh
#include <stdio.h>
#define SORA_ORBS_HOST
#include "sora_totk_orbs.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static float ref_rnd(uint32_t *r) {   // LoK's xorshift, written out again
    *r ^= *r << 13, *r ^= *r >> 17, *r ^= *r << 5;
    return (float)(*r & 0xFFFFFF) / 16777216.0f;
}
// (s321 share) PINNED: Tears' own orb_move before the core split (sora_totk_orbs.h @ b990f4a), the oracle for LoK's core
static int ref_move_s320(Orb *o, const float tgt[3], float mag, float dt, int life_s, float *dist) {
    o->t += dt;
    float dx = tgt[0] - o->pos[0], dy = tgt[1] - o->pos[1], dz = tgt[2] - o->pos[2], d = sqrtf(dx * dx + dy * dy + dz * dz);
    *dist = d;
    if (d > 150.0f) return ORB_MV_FAR;
    if (o->t > (float)life_s + 3.0f) return ORB_MV_EXPIRED;
    if (d < 0.9f && o->t > 0.35f) return ORB_MV_PICK;
    if (o->landed || o->t > 0.6f) {
        if (d < mag && o->t > 0.5f) {
            o->sp += 22.0f * dt;
            float k = o->sp * dt / (d > 0.01f ? d : 0.01f);
            if (k > 1.0f) k = 1.0f;
            o->pos[0] += dx * k, o->pos[1] += dy * k, o->pos[2] += dz * k;
            o->landed = false, o->vel[0] = o->vel[1] = o->vel[2] = 0;
            return ORB_MV_KEEP;
        } else o->sp = 0;
    }
    if (!o->landed) {
        o->vel[1] -= 14.0f * dt;
        o->pos[0] += o->vel[0] * dt, o->pos[1] += o->vel[1] * dt, o->pos[2] += o->vel[2] * dt;
        if (o->vel[1] < 0 && o->pos[1] <= o->y0 + 0.35f) o->pos[1] = o->y0 + 0.3f, o->landed = true;
        if (o->landed) o->vel[0] = o->vel[1] = o->vel[2] = 0;
    } else {
        o->pos[1] += sinf(o->t * 3.0f) * 0.15f * dt;
    }
    return ORB_MV_KEEP;
}
static int g_rays;
static int fake_ray_step(const float a[3], const float b[3], float h[3], float n[3]) {   // a level floor at y 4
    g_rays++;
    if (!(a[1] >= 4.0f && b[1] <= 4.0f)) return 0;
    h[0] = a[0], h[1] = 4.0f, h[2] = a[2], n[0] = 0, n[1] = 1, n[2] = 0;
    return 1;
}
static int fake_ray_none(const float a[3], const float b[3], float h[3], float n[3]) { (void)a, (void)b, (void)h, (void)n; return 0; }
static int run_until(Orb *o, const float tgt[3], float mag, int life, float secs, float *t_at, float *d) {
    for (float t = 0; t < secs; t += 0.016f) {
        int r = orb_move(o, tgt, mag, 0.016f, life, d);
        if (r != ORB_MV_KEEP) { *t_at = o->t; return r; }
    }
    *t_at = o->t;
    return ORB_MV_KEEP;
}

int main(void) {
    // ---- the tiers (LoK orb_kill): every Tears credit row is HP % 100, flags 0 -> tier 0
    CHECK(orb_tier(100, 0) == 0, "Tears' every kill: tier 0");
    CHECK(orb_tier(101, 0) == 1 && orb_tier(150, 0) == 1, "HP %% 101..150: tier 1");
    CHECK(orb_tier(151, 0) == 2 && orb_tier(50, 1) == 2, "HP %% > 150 or a boss: tier 2");
    // ---- Jackpot (KH2 ceilf(count x 1.5))
    CHECK(orb_jackpot_n(true, 1) == 2 && orb_jackpot_n(true, 2) == 3 && orb_jackpot_n(true, 4) == 6, "x1.5 rounded up");
    CHECK(orb_jackpot_n(false, 2) == 2 && orb_jackpot_n(true, 0) == 0, "not equipped / none: unchanged");
    // (s320 fixrev #17) the rate is the bake's (1 + sstm PrizeUp), read at orbs_init: another value counts through
    g_orb_jackpot = 2.0f;
    CHECK(orb_jackpot_n(true, 1) == 2 && orb_jackpot_n(true, 3) == 6, "rate x2 (a made-up PrizeUp 1.0)");
    g_orb_jackpot = PAB_JACKPOT_RATE;
    // ---- the counts, LoK's defaults (no HP, no munny): one roll (MP) per kill from LoK's seed
    uint32_t ref = 0x9E3779B1u;
    ORB.rng = 0x9E3779B1u, ORB.hp_drop = 0, ORB.munny_mode = 0;
    int n[ORB_KINDS];
    for (int k = 0; k < 20; k++) {
        orb_counts(0, false, n);
        int mp = ref_rnd(&ref) * 100.0f < 50.0f ? 1 : 0;
        CHECK(n[ORB_DRIVE] == 2 && n[ORB_HP] == 0 && n[ORB_MUNNY] == 0 && n[ORB_MP] == mp, "kill %d: Drive 2, MP %d (got %d %d %d %d)", k,
              mp, n[0], n[1], n[2], n[3]);
    }
    CHECK(ORB.rng == ref, "exactly one roll per kill with HP off");
    {   // the rates over many kills: MP 50 %, HP 60 % with orbhpdrop 1, munny 1 per kill in mode 1
        int mp = 0, hp = 0, mu = 0;
        ORB.hp_drop = 1, ORB.munny_mode = 1;
        for (int k = 0; k < 20000; k++) orb_counts(0, false, n), mp += n[ORB_MP], hp += n[ORB_HP], mu += n[ORB_MUNNY];
        CHECK(mp > 9600 && mp < 10400, "MP orbs ~50 %% (%d / 20000)", mp);
        CHECK(hp > 11600 && hp < 12400, "HP orbs ~60 %% (%d / 20000)", hp);
        CHECK(mu == 20000, "munny: 1 a kill at tier 0 (%d)", mu);
        orb_counts(2, true, n);
        CHECK(n[ORB_DRIVE] == 6 && n[ORB_MP] == 3 && n[ORB_HP] == 3 && n[ORB_MUNNY] == 5, "tier 2 + Jackpot: 4->6, 2->3, 2->3, 3->5");
        ORB.hp_drop = 0, ORB.munny_mode = 0;
    }
    CHECK(orb_big(ORB_DRIVE, 0) == 0 && orb_big(ORB_MP, 1) == 1 && orb_big(ORB_MUNNY, 2) == 2, "sizes by tier");
    for (int k = 0; k < 100; k++) {
        int a0 = orb_munny_amt(0), a2 = orb_munny_amt(2);
        if (a0 < 5 || a0 > 9 || a2 < 25 || a2 > 49) { CHECK(0, "munny amounts out of range: %d %d", a0, a2); break; }
    }
    // ---- pickup values
    CHECK(orb_hp_q(0, 100) == 1 && orb_hp_q(1, 100) == 3 && orb_hp_q(1, 50) == 2 && orb_hp_q(0, 0) == 0, "HP quarter hearts");
    CHECK(orb_mp_v(0, 100) == 6 && orb_mp_v(1, 100) == 18 && orb_mp_v(0, 200) == 12, "MP values");
    CHECK(orb_drive_pts(0) == 1.0f && orb_drive_pts(1) == 3.0f, "Drive points (VERIFIED small 1, big 3)");
    // ---- the movement
    Orb o;
    float at[3] = {10, 5, 10}, far_tgt[3] = {10, 5.8f, 13}, t_at, d;
    ORB.rng = 1234;
    orb_spawn_at(&o, ORB_MP, 0, 0, at);
    CHECK(o.used && o.fx == -1 && o.pos[1] == 5.7f && o.y0 == 5 && o.vel[1] >= 4 && o.vel[1] <= 6, "spawn: 0.7 m up, popping up");
    int r = run_until(&o, far_tgt, 0, 15, 3.0f, &t_at, &d);   // (magnet 0: it stays where it lands)
    CHECK(r == ORB_MV_KEEP && o.landed && fabsf(o.pos[1] - 5.3f) < 0.11f, "no ray: lands at the spawn height + 0.3 (+ the float) (%.3f, landed %d)", o.pos[1], o.landed);
    for (int k = 0; k < 50; k++) {   // 3 m away, magnet 8 m (the pop may carry it ~2.7 m)
        orb_spawn_at(&o, ORB_MP, 0, 0, at);
        r = run_until(&o, far_tgt, 8.0f, 15, 5.0f, &t_at, &d);
        if (!(r == ORB_MV_PICK && t_at > 0.5f && t_at < 2.5f)) { CHECK(0, "magnet: drop %d picked at %.2f s (r %d)", k, t_at, r); break; }
    }
    {   // the landing is quick (well before LoK's 2 s fallback): never far below the spawn height
        float lo = 99;
        orb_spawn_at(&o, ORB_MP, 0, 0, at);
        for (int k = 0; k < 120; k++) { orb_move(&o, far_tgt, 0, 0.016f, 15, &d); if (o.pos[1] < lo) lo = o.pos[1]; }
        CHECK(o.landed && lo >= 5.0f, "landed within 2 s, lowest %.2f", lo);
    }
    orb_spawn_at(&o, ORB_MP, 0, 0, at);
    r = run_until(&o, at, 4.0f, 15, 1.0f, &t_at, &d);
    CHECK(r == ORB_MV_PICK && t_at > 0.35f, "at the feet: not before 0.35 s (%.2f)", t_at);
    orb_spawn_at(&o, ORB_DRIVE, 0, 0, at);
    float away[3] = {200, 5, 10};
    CHECK(orb_move(&o, away, 4, 0.016f, 15, &d) == ORB_MV_FAR, "beyond 150 m: out of reach");
    orb_spawn_at(&o, ORB_MP, 0, 0, at);
    r = run_until(&o, far_tgt, 0, 1, 6.0f, &t_at, &d);
    CHECK(r == ORB_MV_EXPIRED && t_at > 4.0f && t_at < 4.1f, "life 1 s + 3 s blink: gone at %.2f s", t_at);
    // ---- the slots (LoK orb_slot): free first, then the oldest non-Drive, else the oldest
    memset(ORB.o, 0, sizeof ORB.o);
    CHECK(orb_slot_pick() == &ORB.o[0], "a free slot");
    for (int i = 0; i < ORB_MAX; i++) ORB.o[i].used = true, ORB.o[i].kind = ORB_DRIVE, ORB.o[i].t = (float)i;
    ORB.o[3].kind = ORB_MP, ORB.o[5].kind = ORB_MP;
    CHECK(orb_slot_pick() == &ORB.o[5], "full: the oldest non-Drive orb gives way");
    ORB.o[3].kind = ORB.o[5].kind = ORB_DRIVE;
    CHECK(orb_slot_pick() == &ORB.o[ORB_MAX - 1], "all Drive: the oldest");
    // ---- munny (sidecar member, the menu row)
    CHECK(orb_munny_parse("{\"v\":1,\"exp\":3,\"munny\":123}") == 123, "sidecar munny");
    CHECK(orb_munny_parse("{\"v\":1}") == -1 && orb_munny_parse(NULL) == -1, "no member: -1");
    CHECK(orb_munny_parse(",\"munny\":5000000") == ORB_MUNNY_CAP && orb_munny_parse(",\"munny\":-4") == 0, "clamped");
    ORB.on = 0, ORB.munny_mode = 1, ORB.munny = 77;
    CHECK(orb_menu_munny(1, 250) == 250, "orbs off: the rupees");
    CHECK(orb_menu_munny(0, 250) == -1, "rupees not read: --");
    ORB.on = 1;
    CHECK(orb_menu_munny(1, 250) == 77 && orb_menu_munny(0, 0) == 77, "mode 1: the munny counter");
    ORB.munny_mode = 2;
    CHECK(orb_menu_munny(1, 250) == 250, "mode 2: counter kept, the row shows the rupees");
    ORB.munny_mode = 0;
    CHECK(orb_menu_munny(1, 250) == 250, "mode 0 (LoK default): the rupees");
    orb_munny_set(ORB_MUNNY_CAP + 5);
    CHECK(ORB.munny == ORB_MUNNY_CAP, "counter cap");
    {   // (s321 share) the movement through LoK's core (orbc_step + Tears' flat orbc_floor) = Tears' own orb_move before s321
        // (pinned below as ref_move_s320): every orb's state after every step, bit for bit, over random pops / targets / steps
        uint32_t g = 99;
        int bad = 0, steps = 0, landings = 0;
        for (int k = 0; k < 3000 && !bad; k++) {
            Orb a, b;
            float at2[3] = {ref_rnd(&g) * 40 - 20, ref_rnd(&g) * 10, ref_rnd(&g) * 40 - 20}, tgt[3], da, db;
            ORB.rng = g ^ 0x5bd1e995u;
            orb_spawn_at(&a, k % ORB_KINDS, k & 1, 0, at2);
            b = a;
            for (int j = 0; j < 3; j++) tgt[j] = at2[j] + (ref_rnd(&g) * 12 - 6);
            float mag = ref_rnd(&g) < 0.3f ? 0 : ref_rnd(&g) * 8, life = 1 + (int)(ref_rnd(&g) * 15);
            for (int s = 0; s < 1500; s++) {
                float dt = ref_rnd(&g) < 0.1f ? 0.05f : ref_rnd(&g) * 0.04f;
                bool was = a.landed;
                int ra = orb_move(&a, tgt, mag, dt, life, &da), rb = ref_move_s320(&b, tgt, mag, dt, life, &db);
                steps++, landings += !was && a.landed;
                if (ra != rb || da != db || memcmp(&a, &b, sizeof a)) { bad++; printf("drop %d step %d: r %d / %d, y %.7f / %.7f\n", k, s, ra, rb, a.pos[1], b.pos[1]); break; }
                if (ra != ORB_MV_KEEP) break;
            }
        }
        CHECK(!bad && landings > 1000, "LoK's core = Tears' s320 movement: %d steps, %d landings, %d mismatch", steps, landings, bad);
    }
    {   // (s321 share) TOTK_SORA_ORB_RAY=1: LoK's floor rule through the exe's ray (g_orb_ray); a fake ray here
        float at3[3] = {0, 5, 0}, tgt3[3] = {0, 5.8f, 40}, d3;
        g_orb_ray = fake_ray_step;   // a floor at y 4 (1 m below the spawn point)
        orb_spawn_at(&o, ORB_MP, 0, 0, at3);
        for (int k = 0; k < 200 && !o.landed; k++) orb_move(&o, tgt3, 0, 0.016f, 15, &d3);
        CHECK(o.landed && fabsf(o.pos[1] - 4.3f) < 1e-4f && g_rays > 0, "ray on: lands on the ray's floor + 0.3 (%.3f, %d rays)", o.pos[1], g_rays);
        g_orb_ray = fake_ray_none;   // no hit (water / thin air): LoK's 2 s fallback at the spawn height + 0.3
        orb_spawn_at(&o, ORB_MP, 0, 0, at3);
        float tl = 0;
        for (int k = 0; k < 400 && !o.landed; k++) orb_move(&o, tgt3, 0, 0.016f, 15, &d3), tl = o.t;
        CHECK(o.landed && o.pos[1] == 5.3f && tl > 2.0f, "ray, no hit: lands after 2 s at the spawn height + 0.3 (%.2f s)", tl);
        g_orb_ray = NULL;
    }
    printf("orbs_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
