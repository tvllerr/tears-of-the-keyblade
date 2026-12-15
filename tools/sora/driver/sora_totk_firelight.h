// Sora in TotK (Tears of the Keyblade), s323 fire (gap audit J1 + J2): the fire light on Sora near a burning fire / a lit
// torch in hand, and the flames drawn back in front of him, ported from Legend of Kairi (D:/SoraBotW/src/sw-a41
// runtime/sora.c firelight_tick + flamefront_tick + ff_shape, the exe's linkpos.c fire_name_ok / fire_note / heldfire_note /
// linkpos_held_fire, sora_draw.c sora_draw_point_light / sora_draw_flame_front + their shader parts; same rules, numbers and
// log words). Included once by sora_totk.c after LOG / qpc_ms / sora_totk_cfg. Game thread (the driver's update).
//
// LoK: the fire-object list = non-enemy actors named like a fire object (FireWood, CookSet, Torch, Candle, Lamp, IvyBurn)
// with a chemical holder within 20 m of Link (linkpos.c FIRE_DIST); "burning" = BotW's chemical state 2.
//   firelight  each frame the nearest BURNING one within FL_SCAN m of Link lights the bodies: the exe's point light at its
//              flame (FL_FLAME_Y above its feet), warm FL_RGB, reach firelightr / 10 m, strength firelightk % with a soft
//              flicker; fades in / out over FL_FADE s (a new fire = fade out, then in). A burning weapon in Link's hand (the
//              held torch, a wooden weapon set alight: linkpos_held_fire) wins over any fire object; its flame at the
//              weapon's origin + FL_TORCH_Y (GUESS: the torch's head).
//   flamefront each frame the two burning ones nearest Link within FF_SCAN m (+ the held one as slot 1) go to the exe as
//              flame discs (centre + radius by the object's kind: ff_shape, GUESSES), strength flamefrontk %, threshold
//              flamefrontt / 100; the body shader puts the flames' own pixels back over him where they are nearer the camera.
// Tears (TotK 1.4.3, all exe bridges already VERIFIED live before s323, see docs/TOTK_HOOKS_MAP.md):
//   the list   a pool walk by name, exe sora_totk_find_actors (runtime/sora_chem_win.c; s322 updraft2 VERIFIED) for each of
//              LoK's six name parts, LoK's enemy names left out (Enemy_*, Animal_* but Animal_Insect_*), each place from
//              sora_totk_actor_mtx, within FIRE_DIST m; every FL_SCAN_EVERY world s (LoK: every frame from its opacity hook;
//              TotK has no such list: a 0.25 s refresh, the fades are 0.35 s)
//   burning    TotK's own chemical state 2, exe sora_totk_chem_state(which 1) (s322 updraft2 VERIFIED live: the Rito lit
//              pot + the Flight Range campfire read 1, unlit FireWood 0). GUESS for torches / lamps / candles / ivy: the
//              same state (never read live on one of those before s323: see the s323 fire report)
//   in hand    Link's EquipmentUser slots (exe sora_totk_link_gear, s321 gear2 VERIFIED) whose actor is a Weapon_*: burning
//              by the same state (GUESS for TotK's torch Weapon_Sword_043 / a fused flame); its place = sora_totk_actor_mtx,
//              which is Sora's hand when the gear rides on him (sora_totk_attach writes that matrix)
//   draw       exe sora_draw_point_light / sora_draw_flame_front (runtime/sora_draw_win.c, s323 fire: LoK's layouts); an exe
//              without them = "NEEDS EXE RELINK", nothing sent
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_; LoK's live keys -> start-time settings here):
//   TOTK_SORA_FIRE_LIGHT=0|1        LoK firelight (default FIRELIGHT_DEFAULT; 0 = nothing sent, no scan: today's look)
//   TOTK_SORA_FIRE_LIGHT_TORCH=0|1  LoK firelighttorch (1): the burning weapon in Link's hand lights him too
//   TOTK_SORA_FIRE_LIGHT_K=<%>      LoK firelightk (100, 0..400)
//   TOTK_SORA_FIRE_LIGHT_R=<tenths of a m> LoK firelightr (60, 5..300)
//   TOTK_SORA_FLAME_FRONT=0|1       LoK flamefront (default FLAMEFRONT_DEFAULT; 0 = nothing sent: no picture copy either)
//   TOTK_SORA_FLAME_FRONT_K=<%>     LoK flamefrontk (100, 0..300)
//   TOTK_SORA_FLAME_FRONT_T=<x100>  LoK flamefrontt (60, 0..100)
//   TOTK_SORA_FIRE_LOG=1            a "[firelight] cand" line per fire object every 2 s (name, TotK's state, metres)
//   TOTK_SORA_FIRE_TEST=<dx>,<dy>,<dz> TEST AID (never for players): one burning "fire" (name TestFireWood) at Link's place of
//                                   the first world update + this offset (m), for pictures / A-B without a real fire
// Log tags "[firelight]" / "[flamefront]" (LoK's). Host test: firelight_test.c (the pure part).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef FIRELIGHT_DEFAULT
#define FIRELIGHT_DEFAULT 1   // (LoK g_firelight 1: ON after its live PASS)
#endif
#ifndef FLAMEFRONT_DEFAULT
#define FLAMEFRONT_DEFAULT 1  // (LoK g_flamefront 1: ON after its live PASS)
#endif

// ---- the pure part (firelight_test.c)
#define FL_SCAN 9.0f          // (LoK sora.c)
#define FL_FLAME_Y 0.6f
#define FL_FADE 0.35f
#define FL_HELD 1ull          // (the held fire's id: never an actor address)
#define FL_TORCH_Y 0.35f      // m above the held weapon's origin (LoK GUESS: the torch head)
#define FF_SCAN 14.0f
#define FIRE_DIST 20.0f       // (LoK linkpos.c FIRE_DIST: the list's reach from Link)
#define FL_MAX 48             // (LoK linkpos_fire_objects(fo, 48))
#define FL_SCAN_EVERY 0.25    // world s between two list refreshes (Tears)
static const float FL_RGB[3] = {1.0f, 0.55f, 0.22f};
static const char *const FL_PARTS[] = {"FireWood", "CookSet", "Torch", "Candle", "Lamp", "IvyBurn"};   // (LoK fire_name_ok)

typedef struct { uint64_t actor; uint32_t id; float pos[3]; char name[48]; } FlFire;

// LoK linkpos.c enemy_name_ok
static bool fl_enemy_name(const char *n) {
    if (!strncmp(n, "Enemy_", 6)) return true;
    return !strncmp(n, "Animal_", 7) && strncmp(n, "Animal_Insect_", 14);
}
// LoK linkpos.c fire_name_ok (+ fire_note's enemy skip)
static bool fl_name_ok(const char *n) {
    if (!n || !*n || fl_enemy_name(n)) return false;
    for (size_t i = 0; i < sizeof FL_PARTS / sizeof *FL_PARTS; i++)
        if (strstr(n, FL_PARTS[i])) return true;
    return false;
}
// LoK sora.c ff_shape, verbatim: the flame's centre above the object's feet, its radius; m
static void ff_shape(const char *n, float *up, float *r) {
    if (strstr(n, "FireWood")) *up = 0.5f, *r = 0.7f;
    else if (strstr(n, "CookSet")) *up = 0.4f, *r = 0.6f;
    else if (strstr(n, "Candle")) *up = 0.15f, *r = 0.15f;
    else *up = 0.6f, *r = 0.35f;  // (torches, lamps, burning ivy)
}
static float fl_d2(const float a[3], const float b[3]) {
    float dx = a[0] - b[0], dy = a[1] - b[1], dz = a[2] - b[2];
    return dx * dx + dy * dy + dz * dz;
}
// (s339 tfirere, the s339 tfire fi_pos rule) a fire object's place from its model's world matrix m (sora_totk_actor_mtx,
// column 3). Some static placed fire objects keep an all-zero model matrix (s339 tfire lab t2: SkyObj_LargeTorch_B_01 read
// 0 0 0 while its chemical read state 0): then own = the actor's own place (actor +0x2b4, TOTK_HOOKS_MAP "Actor base fields",
// VERIFIED live), NULL = no fallback. false = no place (a zero / non-finite / absurd own place).
static bool fl_place(const float m[12], const float *own, float pos[3]) {
    if (m[3] != 0.f || m[7] != 0.f || m[11] != 0.f) {
        pos[0] = m[3], pos[1] = m[7], pos[2] = m[11];
        return true;
    }
    if (!own) return false;
    for (int i = 0; i < 3; i++)
        if (!(own[i] == own[i]) || own[i] > 1e7f || own[i] < -1e7f) return false;
    if (own[0] == 0.f && own[1] == 0.f && own[2] == 0.f) return false;
    pos[0] = own[0], pos[1] = own[1], pos[2] = own[2];
    return true;
}
// LoK firelight_tick's pick: the nearest (all in the list burn) strictly within FL_SCAN; -1 none
static int fl_nearest(const FlFire *f, int n, const float lp[3]) {
    float bd = FL_SCAN * FL_SCAN;
    int best = -1;
    for (int i = 0; i < n; i++) {
        float d = fl_d2(f[i].pos, lp);
        if (d < bd) bd = d, best = i;
    }
    return best;
}
// LoK flamefront_tick's pick: the two nearest within FF_SCAN into out[0..7] (centre + radius each, ff_shape), the held fire
// (held != NULL) in slot 1; returns the flames sent (LoK nf)
static int ff_two(const FlFire *f, int n, const float lp[3], const float *held, float out[8]) {
    float bd[2] = {1e30f, 1e30f};
    memset(out, 0, 8 * sizeof *out);
    for (int i = 0; i < n; i++) {
        float d = fl_d2(f[i].pos, lp);
        if (d > FF_SCAN * FF_SCAN || (d >= bd[0] && d >= bd[1])) continue;
        int k = d < bd[0] ? 0 : 1;
        if (k == 0) bd[1] = bd[0], memcpy(out + 4, out, 4 * sizeof(float));
        float up, r;
        ff_shape(f[i].name, &up, &r);
        bd[k] = d, out[k * 4] = f[i].pos[0], out[k * 4 + 1] = f[i].pos[1] + up, out[k * 4 + 2] = f[i].pos[2], out[k * 4 + 3] = r;
    }
    if (held) out[4] = held[0], out[5] = held[1] + 0.35f, out[6] = held[2], out[7] = 0.3f;  // (the torch in hand: slot 1)
    return (out[3] > 0) + (out[7] > 0);
}
// LoK firelight_tick's fade: the weight goes to 0 before a different fire takes over, so the light never jumps across the
// scene. best 0 = none. Returns 1 = a new fire took over, 2 = went off, 0 = no change of fire.
typedef struct { uint64_t cur; float cur_p[3], w; } FlFade;
static int fl_fade(FlFade *s, uint64_t best, const float bp[3], float dt) {
    float step = dt > 0 ? dt / FL_FADE : 1.0f;
    int ev = 0;
    if (best && (best == s->cur || s->w <= 0)) {
        if (best != s->cur) ev = 1;
        s->cur = best, memcpy(s->cur_p, bp, sizeof s->cur_p);
        s->w = s->w + step > 1 ? 1 : s->w + step;
    } else {
        s->w = s->w - step < 0 ? 0 : s->w - step;
        if (s->w <= 0 && s->cur) ev = 2, s->cur = 0;
    }
    return ev;
}
// LoK's soft flicker (0.76 .. 1.0)
static float fl_flicker(double now) {
    return 0.88f + 0.06f * sinf((float)now * 11.0f) + 0.04f * sinf((float)now * 23.7f + 1.3f) + 0.02f * sinf((float)now * 5.1f);
}
// LoK firelight_tick's block for sora_draw_point_light
static void fl_block(const FlFade *s, double now, int k_pct, int reach10, float out[8]) {
    float k = (float)k_pct / 100.0f * s->w * fl_flicker(now);
    out[0] = s->cur_p[0], out[1] = s->cur_p[1] + FL_FLAME_Y, out[2] = s->cur_p[2], out[3] = (float)reach10 / 10.0f;
    out[4] = FL_RGB[0], out[5] = FL_RGB[1], out[6] = FL_RGB[2], out[7] = k;
}

// (review339n F1: above the host guard so firelight_test checks it)
typedef int (*FlMtxFn)(uint64_t, uint32_t, float[12]);                                // exe sora_totk_actor_mtx
typedef int (*FlReadFn)(uint64_t, void *, uint32_t);                                  // exe sora_totk_mem_read
// (s339 tfirere) a fire object's place: fl_place on its model matrix, else its own place actor +0x2b4 through the exe's
// sora_totk_mem_read (read only after _actor_mtx said the actor is alive). (t337-fire's fireignite.h fi_pos uses it too.)
static bool fl_pos(FlMtxFn mtx, FlReadFn rd, uint64_t a, uint32_t id, float pos[3]) {
    float m[12], own[3];
    if (!mtx || !mtx(a, id, m)) return false;
    if (m[3] != 0.f || m[7] != 0.f || m[11] != 0.f) return fl_place(m, NULL, pos);
    // (review339n F1) the own place only for an actor in the world or paused (BaseProc state +0x24 = 4..6), never one
    // still being built (0..3): its chemical may not be set up yet, and the next step calls into it
    uint32_t st = 0;
    if (!rd || !rd(a + 0x24, &st, sizeof st) || st < 4 || st > 6) return false;
    return rd(a + 0x2b4, own, sizeof own) && fl_place(m, own, pos);
}
#ifndef FIRELIGHT_HOST
// ---- the game side
typedef int (*FlFindsFn)(const char *, uint64_t *, uint32_t *, char (*)[48], int);   // exe sora_totk_find_actors
typedef int (*FlChemFn)(uint64_t, uint32_t, int);                                     // exe sora_totk_chem_state
typedef int (*FlGearFn)(int, uint64_t *, uint32_t *, char *, int);                    // exe sora_totk_link_gear
typedef void (*FlSendFn)(const float *, int);                                         // exe sora_draw_point_light / _flame_front
#define FL_CAND 128   // candidates read per name part a scan
static struct {
    int light, front, torch, k, reach, ff_k, ff_t, log;
    FlFindsFn finds;
    FlChemFn chem;
    FlMtxFn mtx;
    FlReadFn rd;              // (s339 tfirere) the place fallback of fl_pos; NULL (an older exe) = no fallback, as before
    FlGearFn gear;
    FlSendFn pl, ff;
    FlFire fire[FL_MAX];
    int nfire, ncand, said_n, said_cand;
    double scan_t;
    uint64_t held_a;          // the burning weapon in Link's hand (0 none), its id + name
    uint32_t held_id;
    char held_nm[48];
    bool held_said;
    FlFade fade;
    double last;
    bool sent_off;
    int ff_last_n;
    float last_pl[8], last_ff[10];
    bool have_pl, have_ff;    // (the present's resend while TotK is paused)
    bool test;                // TEST AID TOTK_SORA_FIRE_TEST
    float test_off[3], test_pos[3];
    bool test_placed;
    unsigned scans, lit_n, sent_n;
} FL = {.sent_off = true, .ff_last_n = -1, .said_n = -1, .said_cand = -1, .scan_t = -1e9};

static int fl_cfg(const char *k, int def, int lo, int hi) {
    const char *e = sora_totk_cfg(k);
    int v = e && *e ? atoi(e) : def;
    return v < lo ? lo : v > hi ? hi : v;
}
static void fire_init(void) {
    FL.light = fl_cfg("TOTK_SORA_FIRE_LIGHT", FIRELIGHT_DEFAULT, 0, 1), FL.front = fl_cfg("TOTK_SORA_FLAME_FRONT", FLAMEFRONT_DEFAULT, 0, 1);
    FL.torch = fl_cfg("TOTK_SORA_FIRE_LIGHT_TORCH", 1, 0, 1), FL.k = fl_cfg("TOTK_SORA_FIRE_LIGHT_K", 100, 0, 400);
    FL.reach = fl_cfg("TOTK_SORA_FIRE_LIGHT_R", 60, 5, 300), FL.ff_k = fl_cfg("TOTK_SORA_FLAME_FRONT_K", 100, 0, 300);
    FL.ff_t = fl_cfg("TOTK_SORA_FLAME_FRONT_T", 60, 0, 100), FL.log = fl_cfg("TOTK_SORA_FIRE_LOG", 0, 0, 9);
    const char *e = sora_totk_cfg("TOTK_SORA_FIRE_TEST");
    if (e && *e && sscanf(e, "%f,%f,%f", &FL.test_off[0], &FL.test_off[1], &FL.test_off[2]) == 3) FL.test = true;
    if (!FL.light && !FL.front) {
        LOG("[firelight] off (TOTK_SORA_FIRE_LIGHT=1 = LoK's fire light, TOTK_SORA_FLAME_FRONT=1 = LoK's flames in front)");
        return;
    }
    HMODULE exe = GetModuleHandleA(NULL);
    FL.finds = (FlFindsFn)(void *)GetProcAddress(exe, "sora_totk_find_actors");
    FL.chem = (FlChemFn)(void *)GetProcAddress(exe, "sora_totk_chem_state");
    FL.mtx = (FlMtxFn)(void *)GetProcAddress(exe, "sora_totk_actor_mtx");
    FL.rd = (FlReadFn)(void *)GetProcAddress(exe, "sora_totk_mem_read");
    FL.gear = (FlGearFn)(void *)GetProcAddress(exe, "sora_totk_link_gear");
    FL.pl = (FlSendFn)(void *)GetProcAddress(exe, "sora_draw_point_light");
    FL.ff = (FlSendFn)(void *)GetProcAddress(exe, "sora_draw_flame_front");
    bool list = FL.finds && FL.chem && FL.mtx;
    if (FL.light)
        LOG("[firelight] %s (strength %d%%, reach %.1f m, held torch %d)", !FL.pl ? "this exe has no sora_draw_point_light (NEEDS EXE RELINK)"
            : !list ? "no sora_totk_find_actors / _chem_state / _actor_mtx in this exe" : "ready", FL.k, FL.reach / 10.0f, FL.torch);
    if (FL.front)
        LOG("[flamefront] %s%s (strength %d%%, threshold %.2f)", FL.ff ? "ready" : "this exe has no sora_draw_flame_front (NEEDS EXE RELINK)",
            FL.ff && !FL.gear ? " (no sora_totk_link_gear: a torch in hand is not covered)" : "", FL.ff_k, FL.ff_t / 100.0f);
    if (FL.test) LOG("[firelight] TEST AID TOTK_SORA_FIRE_TEST: a burning TestFireWood at Link + %.2f %.2f %.2f m", FL.test_off[0], FL.test_off[1], FL.test_off[2]);
}

// the list (LoK linkpos_fire_objects + linkpos_fire_burning) + the held fire, every FL_SCAN_EVERY world s
static void fire_scan(double t, const float lp[3]) {
    if (t - FL.scan_t < FL_SCAN_EVERY && t >= FL.scan_t) return;
    FL.scan_t = t, FL.scans++;
    int n = 0, cand = 0;
    if (FL.finds && FL.chem && FL.mtx) {
        static uint64_t a[FL_CAND];
        static uint32_t id[FL_CAND];
        static char nm[FL_CAND][48];
        for (size_t p = 0; p < sizeof FL_PARTS / sizeof *FL_PARTS; p++) {
            int k = FL.finds(FL_PARTS[p], a, id, nm, FL_CAND);
            for (int i = 0; i < k && n < FL_MAX; i++) {
                if (!fl_name_ok(nm[i])) continue;
                bool dup = false;
                for (int j = 0; j < n && !dup; j++) dup = FL.fire[j].actor == a[i];
                float pos[3];
                if (dup || !fl_pos(FL.mtx, FL.rd, a[i], id[i], pos)) continue;
                if (fl_d2(pos, lp) > FIRE_DIST * FIRE_DIST) continue;
                cand++;
                int st = FL.chem(a[i], id[i], 1);
                if (FL.log && FL.scans % 8 == 1)   // (every 2 s)
                    LOG("[firelight] cand %s state %d at %.1f %.1f %.1f (%.1f m)", nm[i], st, pos[0], pos[1], pos[2], sqrtf(fl_d2(pos, lp)));
                if (st != 1) continue;
                FlFire *f = &FL.fire[n++];
                f->actor = a[i], f->id = id[i], memcpy(f->pos, pos, sizeof pos);
                snprintf(f->name, sizeof f->name, "%s", nm[i]);
            }
        }
    }
    if (FL.test && n < FL_MAX) {   // (TEST AID)
        if (!FL.test_placed) {
            for (int k = 0; k < 3; k++) FL.test_pos[k] = lp[k] + FL.test_off[k];
            FL.test_placed = true;
            LOG("[firelight] TEST AID: TestFireWood placed at %.2f %.2f %.2f", FL.test_pos[0], FL.test_pos[1], FL.test_pos[2]);
        }
        FlFire *f = &FL.fire[n++];
        f->actor = 2, f->id = 0, memcpy(f->pos, FL.test_pos, sizeof f->pos);
        snprintf(f->name, sizeof f->name, "TestFireWood");
    }
    FL.nfire = n, FL.ncand = cand;
    if (n != FL.said_n || cand != FL.said_cand) {
        int b = -1;
        float bd = 1e30f;
        for (int i = 0; i < n; i++)
            if (fl_d2(FL.fire[i].pos, lp) < bd) bd = fl_d2(FL.fire[i].pos, lp), b = i;
        if (b >= 0) LOG("[firelight] %d fire%s burning within %.0f m (of %d fire objects), nearest %s at %.1f %.1f %.1f (%.1f m)", n, n == 1 ? "" : "s",
                        FIRE_DIST, cand, FL.fire[b].name, FL.fire[b].pos[0], FL.fire[b].pos[1], FL.fire[b].pos[2], sqrtf(bd));
        else LOG("[firelight] no fire burning within %.0f m (%d fire objects)", FIRE_DIST, cand);
        FL.said_n = n, FL.said_cand = cand;
    }
    // (LoK heldfire_note + linkpos_held_fire) a Weapon_* of Link's equipment that burns
    uint64_t was = FL.held_a;
    FL.held_a = 0;
    if (FL.gear && FL.chem && (FL.torch || FL.front))
        for (int eu = 0; eu < 8 && !FL.held_a; eu++) {
            uint64_t a = 0;
            uint32_t id = 0;
            char nm[48];
            if (!FL.gear(eu, &a, &id, nm, sizeof nm) || !a || strncmp(nm, "Weapon_", 7)) continue;
            if (FL.chem(a, id, 1) == 1) FL.held_a = a, FL.held_id = id, snprintf(FL.held_nm, sizeof FL.held_nm, "%s", nm);
        }
    if (FL.held_a != was) LOG("[firelight] %s%s", FL.held_a ? "burning weapon in Link's hand: " : "no burning weapon in Link's hand", FL.held_a ? FL.held_nm : "");
}

// every update while Link is in the world (t = the world clock, lp = Link's place)
static void fire_tick(double t, const float lp[3]) {
    if (!FL.light && !FL.front) return;
    fire_scan(t, lp);
    float hp[3];
    bool held = false;
    if (FL.held_a && FL.mtx) {
        float m[12];
        if (FL.mtx(FL.held_a, FL.held_id, m)) held = true, hp[0] = m[3], hp[1] = m[7], hp[2] = m[11];
    }
    double now = qpc_ms() / 1000.0;
    float dt = FL.last > 0 && now - FL.last < 0.25 ? (float)(now - FL.last) : 0;
    FL.last = now;
    // ---- firelight (LoK firelight_tick)
    if (FL.pl && FL.light) {
        uint64_t best = 0;
        float bp[3] = {0, 0, 0};
        int b = fl_nearest(FL.fire, FL.nfire, lp);
        if (b >= 0) best = FL.fire[b].actor, memcpy(bp, FL.fire[b].pos, sizeof bp);
        if (held && FL.torch) best = FL_HELD, bp[0] = hp[0], bp[1] = hp[1] + FL_TORCH_Y - FL_FLAME_Y, bp[2] = hp[2];
        int ev = fl_fade(&FL.fade, best, bp, dt);
        if (ev == 1) {
            FL.lit_n++;
            LOG("[firelight] lit by a fire %.1f m away%s%s", sqrtf((bp[0] - lp[0]) * (bp[0] - lp[0]) + (bp[2] - lp[2]) * (bp[2] - lp[2])),
                b >= 0 && best != FL_HELD ? ": " : "", b >= 0 && best != FL_HELD ? FL.fire[b].name : "");
            if (best == FL_HELD) LOG("[firelight] lit by the fire in Link's hand (torch)");
        } else if (ev == 2) LOG("[firelight] off (no burning fire within %.0f m)", FL_SCAN);
        if (FL.fade.w <= 0) {
            if (!FL.sent_off) {
                float z[8] = {0};
                FL.pl(z, 8), FL.sent_off = true, FL.have_pl = false;
            }
        } else {
            fl_block(&FL.fade, now, FL.k, FL.reach, FL.last_pl);
            FL.pl(FL.last_pl, 8), FL.sent_off = false, FL.have_pl = true, FL.sent_n++;
        }
    }
    // ---- flamefront (LoK flamefront_tick)
    if (FL.ff && FL.front) {
        float out[10];
        int nf = ff_two(FL.fire, FL.nfire, lp, held ? hp : NULL, out);
        if (nf != FL.ff_last_n)
            LOG("[flamefront] %d flame(s) sent%s", nf, nf ? " (they go back over the bodies where nearer the camera)" : ""), FL.ff_last_n = nf;
        out[8] = (float)FL.ff_k / 100.0f, out[9] = (float)FL.ff_t / 100.0f;
        FL.ff(out, 10), memcpy(FL.last_ff, out, sizeof out), FL.have_ff = true;
    }
}
// sora_mod_present (TotK paused, no update): the last values again, so the exe keeps them (its 0.5 s staleness rule)
static void fire_present(void) {
    if (FL.have_pl && FL.pl && FL.light) FL.pl(FL.last_pl, 8);
    if (FL.have_ff && FL.ff && FL.front) FL.ff(FL.last_ff, 10);
}
static void fire_unload(void) {
    float z[10] = {0};
    if (FL.pl && FL.light) FL.pl(z, 8);
    if (FL.ff && FL.front) FL.ff(z, 10);
    if (FL.light || FL.front) LOG("[firelight] unload: %u scans, lit %u times, %u lights sent", FL.scans, FL.lit_n, FL.sent_n);
}
#endif   // FIRELIGHT_HOST
