// Sora in TotK (Tears of the Keyblade): the enemy's own hit REACTION for Sora's Keyblade hits (s319 helper flinch2).
// Included once by sora_totk_hits.h (game thread only).
//
// TOTK_SORA_FLINCH (driver setting, read once, default ON since s320; 0 = OFF): a landed hit is handed to the game's own damage
// path instead of the direct life write. The exe queues it (runtime/sora_hit_win.c sora_totk_hit) and its patch set
// sorahit (exe start switch TOTK_SORA_HIT=1, default 0) adds it to the enemy's damage calculator (addDamage
// main+0x31dbc0) right before the enemy's Life update main+0x4400b0 (the call at main+0x41cd8c in the per-actor calc
// main+0x41bb20). The game then takes the life itself, plays its own reaction and, at 0 life, its own death.
// VERIFIED s319 (flinch2 run w2, Soldier Construct I, Sora off, hits queued by a probe): damage 2 -> life 15 -> 13 and
// the Construct's action verb 0x4 -> 0x97 (small hit reaction) in the same frame; the last hit 2 -> 0 gave verb 0x9f
// (die) and the actor left the world 5.5 s later. Link's own sword hit (run w1) took the same route: damage step
// main+0x300a30 -> addDamage (lr main+0x301590), then main+0x4400b0 writes the life holder.
// Off (or an exe without sora_totk_hit, or the exe set sorahit off: sora_totk_hit_jobs() == 0) = exactly today's
// sora_totk_damage call. The queued hit lands on the enemy's next Life update (this frame or the next), so the life the
// driver logs is the expected one (life - damage, at least 0).
// The hit sent: type 2 SmallWeapon (as Link's one-handed sword, w1), intensity 1 Weak for a normal window (Link's own
// sword hit sends 1, w1) and 3 Strong for a finisher window (KH2 kind 1 / 2: GUESS, a bigger reaction), the hit point =
// the enemy's position (GUESS), the direction = Sora -> enemy.
#pragma once
#include <math.h>
#include <stdint.h>
#include <windows.h>
#include "sora_totk_hitreact.h"   // (s322 hitreact: LoK's reaction size per hit -> TotK's own row; TOTK_SORA_HITREACT)
#include "sora_totk_magicelem.h"  // (s322 magicelem: Blizzard / Thunder hits carry TotK's Ice / Electric element; TOTK_SORA_MAGICELEM)

typedef int (*totk_hit_fn)(uint64_t actor, uint32_t id, int damage, int type, int intensity, const float pos[3],
                           const float dir[3]);
typedef unsigned (*totk_hit_jobs_fn)(void);
static struct {
    int on;   // -1 = not read yet
    totk_hit_fn hit;
    totk_hit_jobs_fn jobs;
    int said_off;
    unsigned sent, direct;
} g_flinch = {.on = -1};

static void flinch_init(void) {
    if (g_flinch.on >= 0) return;
    const char *e = sora_totk_cfg("TOTK_SORA_FLINCH");
    g_flinch.on = !(e && *e == '0');  // default ON since s320 (check PASS: reaction + the game's own death)
    // looked up, not imported: an exe without sora_hit_win.c must still load this driver
    HMODULE exe = GetModuleHandleA(NULL);
    g_flinch.hit = (totk_hit_fn)(void *)GetProcAddress(exe, "sora_totk_hit");
    g_flinch.jobs = (totk_hit_jobs_fn)(void *)GetProcAddress(exe, "sora_totk_hit_jobs");
    if (g_flinch.on)
        LOG("flinch: ON (TOTK_SORA_FLINCH default): hits go through the game's damage path (exe %s)",
            g_flinch.hit && g_flinch.jobs ? "has sora_totk_hit" : "has NO sora_totk_hit: direct life writes instead");
}

// The damage of one landed hit. Returns the enemy's life after it (expected, for the flinch route), or < 0 when the
// world refused the enemy (gone this update), as sora_totk_damage.
// hx, hz = the enemy's ground offset from Sora's feet (the direction of the hit).
static int totk_flinch_damage(const SoraTotkEnemy *e, int dmg, float hx, float hz, int kind) {
    int elem = ME_ELEM_OF(kind);   // (s322 magicelem: only Blizzard / Thunder hits with TOTK_SORA_MAGICELEM on carry one)
    kind &= ~ME_ELEM(0x1f);
    flinch_init();
    if (!g_flinch.on || !g_flinch.hit || !g_flinch.jobs) {
        int r = sora_totk_damage(e->actor, e->id, dmg);
        if (r >= 0) me_after_hit(e, elem);
        return r;
    }
    if (!g_flinch.jobs()) {   // the exe's set sorahit is off (TOTK_SORA_HIT=0): nothing would deliver the hit
        if (!g_flinch.said_off) g_flinch.said_off = 1, LOG("flinch: the exe's set sorahit is off (start with TOTK_SORA_HIT=1): direct life writes");
        g_flinch.direct++;
        int r = sora_totk_damage(e->actor, e->id, dmg);
        if (r >= 0) me_after_hit(e, elem);
        return r;
    }
    int type = 2, intensity = kind ? 3 : 1;
    if (hr_on()) hr_pick(e, kind, &type, &intensity);   // (s322 hitreact; off = the two lines above exactly)
    float d = sqrtf(hx * hx + hz * hz), dir[3] = {d > 1e-4f ? hx / d : 0, 0, d > 1e-4f ? hz / d : 0};
    if (!g_flinch.hit(e->actor, e->id, dmg, type, intensity, e->pos, dir)) return -1;
    g_flinch.sent++;
    me_after_hit(e, elem);   // (s322 magicelem: Blizzard's freeze / Thunder's shock once this hit has landed; key off = returns)
    int after = e->life - dmg;
    return after < 0 ? 0 : after;
}
