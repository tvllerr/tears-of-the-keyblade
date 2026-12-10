// Sora in TotK (Tears of the Keyblade), s321 ghost: Legend of Kairi's water ghost (sw-a41 runtime/sora.c s48 + sora_party.h
// s87c): while Sora wades or swims, the part of his body under the water surface still shows as a faint see-through ghost
// (the exe draws his parts the scene hides at that alpha: runtime/sora_draw_win.c ghost_passes, NEEDS the s321 ghost exe;
// an older exe stores the alpha and draws no ghost). Donald + Goofy the same while they stand in Link's water.
// Included once by sora_totk.c after sora_totk_mimic.h (mimic_verb_class) and before sora_totk_party.h (it calls
// ghost_party_member). Game thread only.
//
// LoK (sw-a41, by name):
//   sora.c        wet = swim_at || link_water_depth() > 0.02 (swimming or wading: the water surface hides his body);
//                 sora_draw_ghost(wet ? g_swim_ghost / 100 : 0) every frame, g_swim_ghost = 35 (live "set ghost <x100>")
//   sora_party.h  (s87c) wet = g_party_wet && feet y < sy - 0.02 && feet y > sy - 3 (sy = Link's water surface,
//                 link_water_surface: -10000 while Link's depth <= 0.02 = no ghost); PD.ghost(id, wet ? ghost / 100 : 0);
//                 one "[party] member %d in / out of the water (feet y)" line per change (live "set pwet 0" = off)
// Tears: swim = Link's verb in mimic's swim class (Swim, WaterDive, Dive, QuickDive, InterruptDrown), LoK's swim latch.
// Link's water (VERIFIED s321 ghost, wprobe run wp1 on the prologue save, Beneath Hyrule Castle pool, 160 snapshots of
// Link's Cct: dry -> wading 0.02 .. 1.30 m -> dry -> wading, every wet sample surface - feet y = depth within 0.001):
//   cct = [[[[[actor + 0x228] + 0x50] + 0x20] + 0x10] + 8] (Link's Cct, runtime/sora_host_win.c link_cct, VERIFIED s320)
//   cct + 0x398 = the water depth at his feet (m; 0 on dry land)         (LoK: actor +0x6f4)
//   cct + 0x364 = the water surface y (m; 0 on dry land)                  (LoK: actor +0x6f0)
// Read through the exe's sora_totk_mem_read (mem_guest_readable; any exe since s320 items), 6 checked reads an update.
//
// Settings (sora_totk_cfg: env, else totk.ini without "TOTK_"; read once): TOTK_SORA_GHOST=<alpha x100> (LoK "ghost", LoK 35;
// default GHOST_DEFAULT; 0 = off: no read, no call, exactly the driver before s321 ghost), TOTK_SORA_PARTY_WET=0|1 (LoK
// "pwet", default 1: Donald + Goofy too), TOTK_SORA_GHOST_LOG=0 (no "ghost: Sora in / out of the water" lines).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#ifndef GHOST_DEFAULT
#define GHOST_DEFAULT 35   // (LoK's 35) s324 ghostcrash: ON again - the nvgpucomp64 crash building ghost_pipe was the exe's body
                           // shader (960c4e7 flame_front `continue`s), fixed in runtime/shaders/sora_body_fs.frag (2806c7f); ships with that exe
#endif
#define GH_WET_DEPTH 0.02f   // LoK: link_water_depth() > 0.02 = wading
#define GH_PARTY_BELOW 3.0f  // LoK s87c review: more than 3 u under Link's surface = ground below a bank, not his water
#define GH_CCT_DEPTH 0x398
#define GH_CCT_SURF 0x364

// ---- the pure part (ghost_test.c)
// Sora's ghost alpha (0..1) for LoK's rule: key = alpha x100 (0 = off), swim = Link swims, depth = Link's water depth (m)
static float gh_sora_alpha(int key, bool swim, float depth) {
    if (key <= 0) return 0;
    bool wet = swim || depth > GH_WET_DEPTH;
    return wet ? (key > 100 ? 100 : key) / 100.0f : 0.0f;
}
// Link's water surface y for the party, LoK link_water_surface: -10000 unless his depth > 0.02 and the surface is a number
static float gh_surface(float depth, float surf) {
    return depth > GH_WET_DEPTH && surf == surf ? surf : -10000.0f;
}
// a member in Link's water: LoK s87c's test on his feet y
static bool gh_party_wet(bool pwet, float feet_y, float sy) {
    return pwet && feet_y < sy - GH_WET_DEPTH && feet_y > sy - GH_PARTY_BELOW;
}

#ifndef SORA_GHOST_HOST
typedef int (*gh_read_fn)(uint64_t a, void *out, uint32_t n);
static struct {
    bool init, log, pwet;
    int key;                  // alpha x100, 0 = off
    gh_read_fn rd;            // the exe's sora_totk_mem_read (NULL: no water read, swim only)
    void (*ghost)(float);     // sora_draw_ghost (the exe's body)
    void (*actor_ghost)(int, float);   // sora_draw_actor_ghost (the party)
    float depth, surf;        // this update's Link water (0 / -10000 when dry or unread)
    bool wet;
    unsigned reads_bad;
} WGH;

static void ghost_init(void) {
    WGH.init = true;
    const char *e = sora_totk_cfg("TOTK_SORA_GHOST");
    WGH.key = e && *e ? atoi(e) : GHOST_DEFAULT;
    if (WGH.key < 0) WGH.key = 0;
    e = sora_totk_cfg("TOTK_SORA_PARTY_WET");
    WGH.pwet = !(e && *e && atoi(e) == 0);
    e = sora_totk_cfg("TOTK_SORA_GHOST_LOG");
    WGH.log = !(e && *e && atoi(e) == 0);
    WGH.surf = -10000.0f;
    if (!WGH.key) { LOG("ghost: off (TOTK_SORA_GHOST 0; LoK ghost 35)"); return; }
    HMODULE exe = GetModuleHandleA(NULL);
    WGH.rd = (gh_read_fn)(void *)GetProcAddress(exe, "sora_totk_mem_read");
    WGH.ghost = (void (*)(float))(void *)GetProcAddress(exe, "sora_draw_ghost");
    WGH.actor_ghost = (void (*)(int, float))(void *)GetProcAddress(exe, "sora_draw_actor_ghost");
    LOG("ghost: water ghost alpha %.2f (TOTK_SORA_GHOST %d, LoK set ghost), party %s; Link's water %s%s", gh_sora_alpha(WGH.key, true, 1),
        WGH.key, WGH.pwet ? "too (pwet 1)" : "off (pwet 0)", WGH.rd ? "from his Cct (+0x398 depth, +0x364 surface)" : "NOT read (no sora_totk_mem_read: swim only)",
        WGH.ghost ? "" : "; no sora_draw_ghost in this exe: nothing drawn");
}

static uint64_t gh_q(uint64_t a) {
    uint64_t v = 0;
    return a && WGH.rd(a, &v, 8) ? v : 0;
}
// Link's water depth + surface from his Cct (0 / 0 when dry, unread or junk)
static void ghost_water(float *depth, float *surf) {
    *depth = 0, *surf = 0;
    uint64_t st = 0, actor = 0;
    if (!WGH.rd || sora_totk_player(&st, &actor) != 1 || !actor) return;
    uint64_t cct = gh_q(gh_q(gh_q(gh_q(gh_q(actor + 0x228) + 0x50) + 0x20) + 0x10) + 8);
    float d = 0, s = 0;
    if (!cct || !WGH.rd(cct + GH_CCT_DEPTH, &d, 4) || !WGH.rd(cct + GH_CCT_SURF, &s, 4)) return;
    if (!(d > -10 && d < 100) || !(s == s)) {   // (junk: a different object at this chain; counted, never used)
        if (!WGH.reads_bad++) LOG("ghost: Link's water read gave junk (depth %g, surface %g): treated as dry", d, s);
        return;
    }
    *depth = d > 0 ? d : 0, *surf = s;   // (g35a: -0.0066 at the water's edge, feet a hair over the surface = dry)
}

// per update (sora_totk.c, before party_update): Sora's ghost from Link's swim verb + water depth
static void ghost_tick(int verb) {
    if (!WGH.init) ghost_init();
    if (!WGH.key) return;   // (off: no read, no call)
    float d, s;
    ghost_water(&d, &s);
    bool swim = mimic_verb_class(verb) == MC_SWIM;
    float a = gh_sora_alpha(WGH.key, swim, d);
    WGH.depth = d, WGH.surf = gh_surface(d, s);
    bool wet = a > 0;
    if (wet != WGH.wet && WGH.log)
        LOG("ghost: Sora %s the water (depth %.2f m, surface y %.2f, %s): ghost %.2f", wet ? "in" : "out of", d, s,
            swim ? "swimming" : "wading", a);
    WGH.wet = wet;
    if (WGH.ghost) WGH.ghost(a);
}

// (party.h party_draw_member) member i (draw actor id) at feet y: LoK s87c's ghost; off / no exe call = nothing
static void ghost_party_member(int i, int id, float feet_y) {
    static bool wet_was[4];
    if (!WGH.key || !WGH.actor_ghost || id <= 0 || i < 0 || i >= 4) return;
    bool wet = gh_party_wet(WGH.pwet, feet_y, WGH.surf);
    if (wet != wet_was[i]) LOG("[party] member %d %s the water (feet y %.2f)", i, wet ? "in" : "out of", feet_y);
    wet_was[i] = wet;
    WGH.actor_ghost(id, wet ? gh_sora_alpha(WGH.key, true, 1) : 0.0f);
}
#endif
