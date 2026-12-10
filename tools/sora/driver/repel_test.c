// Host test of tools/sora/driver/sora_totk_repel.h (s323 wall: LoK repel_try / blade_in_wall / contact_in_enemy / the push /
// wall_hides) and sora_totk_kbspan.h (LoK kbspan_seg + rootyaw), no game: the driver's state they read is stubbed here
// with the same names. Build + run: sh tools/sora/driver/repel_test.sh
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

static int g_fail, g_n, g_logs;
static char g_last_log[600];
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define LOG(...) (g_logs++, snprintf(g_last_log, sizeof g_last_log, __VA_ARGS__))
#define KH_SCALE 0.01f

// ---- the driver's state (sora_totk.c / combo.h / hits.h / move.h / kbfx.h / kb.h), the parts the two headers use
typedef struct { uint16_t start, end, atkp, group, power, kind; uint8_t reaction, effect, pad[2]; } HitWin;
typedef struct { uint16_t slot, nwin, nseg; const HitWin *win; const float *seg; } HitSlot;
typedef struct Mot { uint16_t slot, frames, loop, flags, nft, start; const float *root; const uint32_t *bits; const uint8_t *ft; } Mot;
typedef struct SoraTotkEnemy { uint64_t actor; uint32_t id; int32_t state; float pos[3]; float dist; int32_t life, max_life; char name[48]; } SoraTotkEnemy;
typedef struct { int slot, motion, window, swing, d74, d75; const HitWin *win; const HitSlot *h; float clock_old, clock, face; float feet[3]; } SoraTotkHit;
enum { SP_NONE, SP_ATTACK };
static struct { int motion; float clock; const Mot *mot; float face; int ph; bool hold; } S = {.motion = -1};
static struct { int special, d74, d75; bool hit, air, air_done, after; int swing; uint64_t win_said; } A;
static float g_gblend;
static float g_hit_r = 0.5f;
static struct { int n; SoraTotkEnemy e[32]; } H;
static struct { float dir[2], pos[3], cmd[2]; int n; bool on; } MW;
static int g_move_on = 1, g_move_edge = 1;
static bool move_drives(void) { return true; }
static bool sora_totk_link_pos(float p[3]) { p[0] = p[1] = p[2] = 0; return true; }
static bool (*g_hit_repel)(const SoraTotkHit *, const float *, const float *);
static bool (*g_hit_wall_hides)(const SoraTotkEnemy *);
static bool (*g_mv_push)(float move[2], float kh, float face);
static void enemy_body(const char *nm, float *r, float *h) { *r = g_hit_r, *h = 1.6f; if (!strncmp(nm, "Enemy_Golem", 11)) *r = 1.8f, *h = 4.0f; }
static int atk_name(int motion) { return motion >= 191 ? 340 + motion - 191 : 310 + motion - 161; }
static Mot g_m41 = {164, 60, 0, 0, 0, 0, NULL, NULL, NULL}, g_m43 = {172, 40, 0, 0, 0, 0, NULL, NULL, NULL};
static bool g_have_mots = true;
static const Mot *mot_of(int id) { return !g_have_mots ? NULL : id == 41 ? &g_m41 : id == 43 ? &g_m43 : NULL; }
static int g_sfx_calls;
static void sfx_motion(float a, float b) { (void)a, (void)b; g_sfx_calls++; }
static struct { bool on, mickey, botw; int blade; } KF = {.on = true};
static int g_item[2] = {0x29, 0x1e0}, g_kf_refresh;
static void kf_refresh(void) { g_kf_refresh++; }
static int kf_item(int b) { return g_item[b & 1]; }
static const char *kf_name(const char *k) { return KF.blade ? "kb30_hit_guard" : k; }
static int g_wall_calls, g_wall_blade;
static float g_wall_pos[3];
static int kf_wall_play(int atkp, const float pos[3], bool botw) { (void)atkp, (void)botw; g_wall_calls++, g_wall_blade = KF.blade; memcpy(g_wall_pos, pos, 12); return 7; }
static int g_fx_calls;
static char g_fx_name[40];
static int sora_fx_event(const char *nm, const float p[3], float y, float s) { (void)p, (void)y, (void)s; g_fx_calls++; snprintf(g_fx_name, sizeof g_fx_name, "%s", nm); return 3; }
// kb.h's rows (the bake's "tip")
#define KB_CAP 32
typedef struct { uint16_t id; const char *name; int str, mag, ab; } KbRow;
static KbRow KB_TAB[KB_CAP] = {{0x29, "Kingdom Key", 3, 1, 0}, {0x1e0, "Star Seeker", 3, 1, 0}, {0x2b, "Oblivion", 6, 2, 0}, {0x7e01, "Sealing Blade", 5, 2, 0}};
static int g_kb_n = 4;
static const int g_tip[] = {78, 98, 103, 0};
static int kbt_tip_cm(int id) { for (int i = 0; i < g_kb_n; i++) if (KB_TAB[i].id == id) return g_tip[i]; return 0; }
static const char *kb_name(int id) { for (int i = 0; i < g_kb_n; i++) if (KB_TAB[i].id == id) return KB_TAB[i].name; return "?"; }
static bool g_anti;
static bool fm_in_anti(void) { return g_anti; }
static HitSlot g_hs;
static const HitSlot *hit_slot(int slot) { return slot == g_hs.slot ? &g_hs : NULL; }
static void blade_world(const HitSlot *h, float t, const float feet[3], float face, float to_u, float out[6]) {   // (frame 0, the RotY as hits.h)
    (void)t;
    float s = sinf(face), c = cosf(face);
    for (int k = 0; k < 2; k++) {
        const float *q = h->seg + k * 3;
        out[k * 3 + 0] = feet[0] + (c * q[0] + s * q[2]) * to_u, out[k * 3 + 1] = feet[1] + q[1] * to_u, out[k * 3 + 2] = feet[2] + (-s * q[0] + c * q[2]) * to_u;
    }
}
// the exe's world ray: one wall plane x = g_wall_x (normal -x) or a floor
static float g_wall_x = 1.0f;
static int g_ray_mode = 1;   // 1 wall, 2 floor normal, 0 nothing
static int g_ray_calls;
static int fake_ray(const float *a, const float *b, float *h, float *n) {
    g_ray_calls++;
    if (!g_ray_mode) return 0;
    if (g_ray_mode == 2) { if (b[1] > 0.2f) return 0; memcpy(h, b, 12); n[0] = 0, n[1] = 1, n[2] = 0; return 1; }
    if ((a[0] - g_wall_x) * (b[0] - g_wall_x) > 0) return 0;
    float t = (g_wall_x - a[0]) / (b[0] - a[0]);
    for (int k = 0; k < 3; k++) h[k] = a[k] + (b[k] - a[k]) * t;
    n[0] = -1, n[1] = 0, n[2] = 0;
    return 1;
}
// (s324 t013) sora_totk_world.h's LoK logchop_at (not included here): stubbed; g_chop_at = what it answers (a trunk at the contact)
static int g_chop_at, g_chop_calls;
static float g_chop_pos[3];
static bool wo_logchop_at(const SoraTotkHit *c, const float cp[3], const float now[6]) {
    (void)c, (void)now;
    g_chop_calls++, memcpy(g_chop_pos, cp, 12);
    if (g_chop_at) A.hit = true;   // (as the real one: LoK S.hit)
    return g_chop_at != 0;
}
#include "sora_totk_repel.h"
#include "sora_totk_kbspan.h"

static SoraTotkHit hit_at(int atkp, int swing, int window) {
    static HitWin w;
    memset(&w, 0, sizeof w), w.atkp = (uint16_t)atkp, w.power = 100;
    SoraTotkHit c;
    memset(&c, 0, sizeof c);
    c.win = &w, c.swing = swing, c.window = window, c.motion = 151, c.clock = 18;
    return c;
}

int main(void) {
    // ---- defaults OFF until the live PASS (sora-helper: new behaviour = a key that defaults OFF)
    printf("REPEL_DEFAULT %d WALLHIDE_DEFAULT %d KBSPAN_DEFAULT %d ROOTYAW_DEFAULT %d\n", REPEL_DEFAULT, WALLHIDE_DEFAULT, KBSPAN_DEFAULT, ROOTYAW_DEFAULT);
    // ---- repel_row = base Sora's BGHit atkp rows (LoK)
    CHECK(repel_row(126) && repel_row(128) && repel_row(131) && !repel_row(127) && !repel_row(130) && !repel_row(0), "BGHit rows 126 / 128 / 131 only");

    // ---- init with the key on: hooks set, ray looked up (no exe here: NULL -> the fake below)
    _putenv("TOTK_SORA_REPEL=1"), _putenv("TOTK_SORA_WALLHIDE=1");
    repel_init();
    CHECK(g_hit_repel == repel_try && g_hit_wall_hides == repel_wall_hides && g_mv_push == repel_push, "keys on: the three hooks");
    RP.ray = fake_ray;
    // the blade: grip at 0.6 m in front, tip 0.78 m further (x = forward with face pi/2), Sora at the origin, wall at x 1.0
    float prev[6] = {0.3f, 1.0f, -0.3f, 0.9f, 1.2f, -0.6f}, now[6] = {0.6f, 1.0f, 0.0f, 1.38f, 1.0f, 0.0f};
    S.face = (float)M_PI / 2, S.motion = 151, S.clock = 18, A.special = SP_ATTACK, A.swing = 5, A.d74 = 2, A.air = false;
    SoraTotkHit c = hit_at(126, 5, 0);
    int ray0 = g_ray_calls;
    CHECK(repel_try(&c, prev, now), "the tip crosses the wall: repel");
    CHECK(g_ray_calls == ray0 + 1, "grip -> tip ray first (one call)");
    CHECK(A.special == SP_REPEL && S.motion == 41 && S.mot == &g_m41 && S.clock == 0 && g_gblend == -1, "cut to motion 41 (slot 164)");
    CHECK(A.swing == 6 && RP.swing == 6 && A.hit && A.d74 == 1, "a new swing (latch), connected, d74-- (LoK)");
    CHECK(RP.push == 5.0f && g_sfx_calls == 1, "push 5 cm per KH frame, frame-0 sounds");
    CHECK(g_wall_calls == 1 && fabsf(g_wall_pos[0] - 1.0f) < 1e-4f && g_fx_calls == 1 && !strcmp(g_fx_name, "hit_guard"), "clank + hit_guard spark at the contact");
    CHECK(strstr(g_last_log, "[repel] repel at") != NULL, "LoK's repel line: %s", g_last_log);
    CHECK(repel_try(&c, prev, now) && g_wall_calls == 1, "a later window of the same update: no hits, no second repel");
    // the repel's own swing never repels again (the latch), a new attack swing may
    A.special = SP_ATTACK, A.hit = false;
    c = hit_at(126, 6, 0);
    CHECK(!repel_try(&c, prev, now), "latch: the swing number the repel took");
    c = hit_at(128, 7, 1), A.swing = 7;
    CHECK(repel_try(&c, prev, now) && g_wall_calls == 2, "the next swing (A302's row 128) repels");
    // finishers / other rows go through walls; a swing that hit an enemy skips the test
    A.special = SP_ATTACK, A.hit = false, A.swing = 9;
    c = hit_at(130, 9, 0);
    CHECK(!repel_try(&c, prev, now), "atkp 130 (a finisher row): through the wall");
    A.hit = true, c = hit_at(126, 9, 1);
    ray0 = g_ray_calls;
    CHECK(!repel_try(&c, prev, now) && g_ray_calls == ray0, "this swing hit an enemy: no wall test (re:0x3D0BB0)");
    A.hit = false;
    // a floor (n.y 1) is not a wall; nothing met = no repel
    g_ray_mode = 2;
    float low[6] = {0.6f, 0.5f, 0, 1.2f, 0.1f, 0}, lowp[6] = {0.6f, 0.5f, 0, 1.2f, 0.3f, 0};
    CHECK(!repel_try(&c, lowp, low), "floor normal: no repel");
    g_ray_mode = 0;
    CHECK(!repel_try(&c, prev, now), "no ray hit: no repel");
    // the tip's own path since the last update (a fast swing): grip -> tip misses, prev tip -> tip crosses
    g_ray_mode = 1, g_wall_x = 1.1f;
    float n2[6] = {0.6f, 1.0f, 0.0f, 1.05f, 1.0f, 0.0f}, p2[6] = {0.6f, 1.0f, 0.0f, 1.3f, 1.0f, 0.5f};
    CHECK(repel_try(&c, p2, n2) && RP.rc.ray, "prev tip -> tip crossing: repel (LoK's second ray)");
    // a big enemy's shell at the contact: no repel (LoK s87)
    A.special = SP_ATTACK, A.swing = 11, A.hit = false, g_wall_x = 1.0f;
    c = hit_at(126, 11, 0);
    memset(&H, 0, sizeof H);
    H.n = 1, H.e[0].life = 10, H.e[0].pos[0] = 1.8f, H.e[0].pos[1] = 0, snprintf(H.e[0].name, 48, "Enemy_Golem_Junior");
    CHECK(!repel_try(&c, prev, now), "contact inside a Talus' body: no repel");
    snprintf(H.e[0].name, 48, "Enemy_Bokoblin");
    CHECK(repel_try(&c, prev, now), "a small enemy there: the wall still repels (LoK)");
    H.n = 0;
    // (s324 t013) LoK logchop_at: asked with the contact after the enemy-shell test; a chop = no repel, else the repel as before
    A.special = SP_ATTACK, A.swing = 20, A.hit = false;
    c = hit_at(126, 20, 0);
    int ch0 = g_chop_calls, wc0 = g_wall_calls;
    g_chop_at = 1;
    CHECK(!repel_try(&c, prev, now) && g_chop_calls == ch0 + 1 && fabsf(g_chop_pos[0] - 1.0f) < 1e-4f, "a trunk at the contact: chopped, no repel (LoK :1559)");
    CHECK(A.special == SP_ATTACK && g_wall_calls == wc0 && RP.swing != A.swing + 1 && A.hit, "no repel motion / clank, the swing connected");
    g_chop_at = 0, A.hit = false;
    CHECK(repel_try(&c, prev, now) && g_chop_calls == ch0 + 2 && g_wall_calls == wc0 + 1, "no trunk there: the repel exactly as before");
    // air: motion 43; not baked: the swing drops, the push still runs
    A.special = SP_ATTACK, A.swing = 13, A.hit = false, A.air = true;
    c = hit_at(131, 13, 0);
    CHECK(repel_try(&c, prev, now) && S.motion == 43 && S.mot == &g_m43, "air: motion 43 (slot 172)");
    A.special = SP_ATTACK, A.swing = 15, A.hit = false, A.air = false, g_have_mots = false;
    c = hit_at(126, 15, 0);
    CHECK(repel_try(&c, prev, now) && A.special == SP_NONE && A.after && RP.push == 5.0f, "no motion: swing dropped, push runs");
    g_have_mots = true;
    // the second blade (Valor's left, window >= 32): its own Keyblade's clank + spark
    A.special = SP_ATTACK, A.swing = 17, A.hit = false;
    c = hit_at(126, 17, 33);
    CHECK(repel_try(&c, prev, now) && g_wall_blade == 1 && !strcmp(g_fx_name, "kb30_hit_guard") && KF.blade == 0, "blade 1's clank + spark, KF.blade reset");

    // ---- the push (LoK section 5): -facing, 5 cm per KH frame x0.9 until under 1
    RP.push = 5.0f;
    float tot = 0;
    int frames = 0;
    while (1) {
        float mv[2] = {0, 0};
        if (!repel_push(mv, 1.0f, 0)) break;
        CHECK(mv[0] == 0 && mv[1] < 0, "push along -facing (face 0 = +z)");
        tot -= mv[1], frames++;
        if (frames > 100) break;
    }
    CHECK(frames == 16 && fabsf(tot - 40.73f) < 0.1f, "16 KH frames, %.2f cm (LoK: ~15 frames / ~35 cm in its comment)", tot);
    RP.push = 5.0f, tot = 0;
    for (int i = 0; i < 8; i++) { float mv[2] = {0, 0}; if (repel_push(mv, 2.0f, 0)) tot -= mv[1]; }
    CHECK(fabsf(tot - 40.73f) < 4.0f, "pace: 30 fps (kh 2) travels about as far, LoK's step (%.2f cm)", tot);

    // ---- wall_hides (LoK): past the walked-into plane by more than 0.45 m, not 0.8 m above
    SoraTotkEnemy e;
    memset(&e, 0, sizeof e), e.actor = 1, snprintf(e.name, 48, "Enemy_Bokoblin");
    MW.on = true, MW.dir[0] = 1, MW.dir[1] = 0, MW.pos[0] = 0, MW.pos[1] = 0, MW.pos[2] = 0;
    e.pos[0] = 1.0f;
    CHECK(repel_wall_hides(&e), "1 m past the plane: hidden");
    e.pos[0] = 0.4f;
    CHECK(!repel_wall_hides(&e), "0.4 m: in front of the wall face (his body + gap)");
    e.pos[0] = 1.0f, e.pos[1] = 0.9f;
    CHECK(!repel_wall_hides(&e), "on top of a low wall (0.9 m up): A330's hop reaches it");
    e.pos[1] = 0, MW.on = false;
    CHECK(!repel_wall_hides(&e), "no walked-into wall: nothing hidden (LoK: not a ray)");

    // ---- key off: no hooks (today's calls exactly)
    _putenv("TOTK_SORA_REPEL=0"), _putenv("TOTK_SORA_WALLHIDE=0");
    repel_init();
    CHECK(!g_hit_repel && !g_hit_wall_hides && !g_mv_push, "keys off: no hooks");

    // ---- kbspan (LoK sora_kbspan.h)
    _putenv("TOTK_SORA_KBSPAN=1"), _putenv("TOTK_SORA_ROOTYAW=1");
    kbspan_init();
    float seg[6] = {0, 1, 0, 0, 1, 0.78f};   // a baked main-hand segment (78 cm along +z)
    g_item[0] = 0x29;
    CHECK(kbspan_seg(0, seg) == 1.0f && seg[5] == 0.78f, "Kingdom Key: 78 / 78 = 1 (LoK): the s319 ribbon exactly");
    g_item[0] = 0x2b;
    float f = kbspan_seg(0, seg);
    CHECK(fabsf(f - 103 / 78.0f) < 1e-5f && fabsf(seg[5] - 1.03f) < 1e-4f && seg[2] == 0, "Oblivion: the tip at 103 cm, the grip stays");
    CHECK(strstr(g_last_log, "ribbon reaches its own tip: 103 cm") != NULL, "LoK's first-use line: %s", g_last_log);
    float sl[6] = {0, 1, 0, 0, 1, 1.0364f};
    g_item[1] = 0x1e0;
    CHECK(fabsf(kbspan_seg(1, sl) - 98 / 103.64f) < 1e-5f && fabsf(sl[5] - 0.98f) < 1e-4f, "left hand Star Seeker: 98 of the baked 103.64");
    g_item[0] = 0x7e01, seg[5] = 0.78f;
    CHECK(kbspan_seg(0, seg) == 1.0f && seg[5] == 0.78f, "our own Keyblade (no tip): as baked");
    g_item[0] = 0x2b, KF.botw = true;
    CHECK(kbspan_seg(0, seg) == 1.0f && kbspan_seg(1, sl) != 1.0f, "a TotK weapon in the main hand: main as baked, the 2nd blade still its own");
    KF.botw = false, KF.mickey = true;
    CHECK(kbspan_seg(0, seg) == 1.0f, "Mickey: as baked");
    KF.mickey = false, KF.on = false;
    CHECK(kbspan_seg(0, seg) == 1.0f, "TOTK_SORA_KBFX=0 (LoK g_kbfx 0): as baked");
    KF.on = true;
    _putenv("TOTK_SORA_KBSPAN=0");
    kbspan_init();
    g_item[0] = 0x2b;
    CHECK(kbspan_seg(0, seg) == 1.0f, "key off: as baked");
    _putenv("TOTK_SORA_KBSPAN=1");
    kbspan_init();

    // ---- base Sora's ribbon: kbspan_swing feeds the stretched segment, or hands back to the s319 call
    static const float segs[6] = {0, 100, 20, 0, 100, 97.96f};
    g_hs.slot = 604, g_hs.nseg = 1, g_hs.seg = segs;
    static Mot m604 = {604, 48, 0, 2, 0, 0, NULL, NULL, NULL};
    S.mot = &m604, A.special = SP_ATTACK, S.face = 0;
    KS.swing = NULL;
    float feet[3] = {0, 0, 0};
    g_item[0] = 0x2b;
    CHECK(!kbspan_swing(feet), "an exe without sora_fx_swing_blades: the s319 call");
    // (with the exe's export: covered by the live run's "[kbspan]" lines)
    g_anti = true;
    CHECK(!kbspan_swing(feet), "Anti: no ribbon (LoK)");
    g_anti = false;

    // ---- rootyaw (LoK mot_root_yaw: flags & 6 == 6, linear between frames)
    static float root[5 * 4] = {0, 0, 0, 0, 0, 0, 0, -1.0f, 0, 0, 0, -2.0f, 0, 0, 0, -3.0f, 0, 0, 0, -6.2831853f};
    static Mot m620 = {620, 4, 0, 6, 0, 0, root, NULL, NULL}, m612 = {612, 4, 0, 2, 0, 0, root, NULL, NULL};
    CHECK(fabsf(mot_root_yaw(&m620, 1.5f) + 1.5f) < 1e-5f, "linear between frames 1 and 2");
    CHECK(fabsf(mot_root_yaw(&m620, 4.0f) + 6.2831853f) < 1e-5f && fabsf(mot_root_yaw(&m620, 9.0f) + 6.2831853f) < 1e-5f, "end = the last frame (clamped)");
    CHECK(mot_root_yaw(&m612, 2.0f) == 0, "flags 2 (root, no yaw): 0");
    S.mot = &m620, A.special = SP_ATTACK, A.swing = 40;
    CHECK(fabsf(rootyaw_at(2.0f) + 2.0f) < 1e-5f, "in a swing: the yaw");
    A.special = SP_NONE;
    CHECK(rootyaw_at(2.0f) == 0, "no special: 0 (LoK S.special)");
    A.special = SP_ATTACK, KS.rootyaw = 0;
    CHECK(rootyaw_at(2.0f) == 0, "key off: 0");
    // real data: A304 (slot 620) turns a full -360 degrees in sora_motion.bin (if this PC has the bake)
    FILE *fp = fopen("D:/SoraBotW/data/sora_motion.bin", "rb");
    if (fp) {
        static uint8_t b[1 << 20];
        size_t n = fread(b, 1, sizeof b, fp);
        fclose(fp);
        uint32_t cnt;
        memcpy(&cnt, b + 8, 4);
        int found = 0;
        for (uint32_t i = 0; i < cnt && 16 + (i + 1) * 24 <= n; i++) {
            const uint8_t *d = b + 16 + i * 24;
            Mot m;
            uint32_t off[3];
            memcpy(&m.slot, d, 8), memcpy(off, d + 8, 12);
            m.root = off[0] ? (const float *)(b + off[0]) : NULL;
            if (m.slot == 620 || m.slot == 616) {
                found++;
                float y = mot_root_yaw(&m, m.frames);
                CHECK(m.flags == 6 && fabsf(y + 6.2831853f) < 1e-3f, "slot %d: flags %d, yaw at the end %.4f (-2 pi)", m.slot, m.flags, y);
            }
            if (m.slot == 164 || m.slot == 172) { found += 10; CHECK(m.frames == (m.slot == 164 ? 60 : 40), "repel slot %d baked, %d frames", m.slot, m.frames); }
        }
        CHECK(found == 22, "slots 616 / 620 / 164 / 172 in the bake (%d)", found);
    } else printf("  (no D:/SoraBotW/data/sora_motion.bin: real-data checks skipped)\n");

    printf("repel_test: %d checks, %d failed (%d log lines, %d kbfx refreshes)\n", g_n, g_fail, g_logs, g_kf_refresh);
    return g_fail != 0;
}
