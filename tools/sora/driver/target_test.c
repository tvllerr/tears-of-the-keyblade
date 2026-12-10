// Host test of tools/sora/driver/sora_totk_target.h's pure part (KH2's target rules; since s321 share7 LoK's
// runtime/sora_target_core.h through -I $SORA_BOTW_SRC/runtime), no game. The differential: tgtcore_test.c.
// Build + run: sh tools/sora/driver/target_test.sh
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "sora_params.h"
#define SORA_TGT_HOST
#include "sora_totk_target.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define NEAR(a, b, eps) (fabsf((a) - (b)) <= (eps))

// a target at angle ang (rad, 0 = +z, +pi/2 = +x) and horizontal centre distance hd cm, centre dy cm (KH y down)
static Target T(uint64_t a, float ang, float hd, float dy) {
    Target t;
    memset(&t, 0, sizeof t);
    t.actor = a, t.id = (uint32_t)a, t.d[0] = sinf(ang) * hd, t.d[1] = cosf(ang) * hd, t.hd = hd, t.dy = dy;
    t.radius = 50, t.height = 80, t.life = 10;
    return t;
}

// the combo's eligibility, simplified: no abilities, air matches, finisher entries only when want_fin, no ground jumps
// (the core pulls in sora_combo_core.h for cbc_pick / cbc_index; its host API is the combo's, unused here)
static int cbc_lim(int which) { (void)which; abort(); }
static bool cbc_ability_ok(const KhPtya *e) { (void)e; abort(); }
static bool cbc_no_finisher(void) { abort(); }
static bool g_want_fin;
static bool tgc_eligible(const KhPtya *e, uint32_t bits, bool air) {   // (sora_target_core.h's host API: the driver's tgt_eligible)
    (void)bits;
    if (!e->motion || e->ability) return false;
    if (air != ((e->flag & PTYA_AIR) != 0)) return false;
    if (!air && e->jump > 0) return false;
    return (e->flag & PTYA_FINISHER) ? g_want_fin : !g_want_fin;
}
#define NP ((int)(sizeof kh_ptya / sizeof *kh_ptya))
static int pick_motion(const Target *t, int n, const Target *lock, float face, bool air) {
    const KhPtya *e = ptya_select_t(NP, kh_ptya, 0, air, t, n, lock, face, -1);   // (no motion playing: the first marked entry)
    return e ? e->motion : -1;
}

int main(void) {
    float D = TGT_PI / 180;
    // ---- auto target: ahead at 250 beats behind at 150 (score x0.25 ahead, x1 behind); past 300 + r never
    Target t[4] = {T(1, 0, 250, -80), T(2, TGT_PI, 150, -80), T(3, 0, 400, -80)};
    const Target *a = target_auto(t, 3, 0, KH_AUTO_RANGE);
    CHECK(a && a->actor == 1, "auto picks the one ahead (got %llu)", a ? (unsigned long long)a->actor : 0ull);
    a = target_auto(t + 2, 1, 0, KH_AUTO_RANGE);
    CHECK(!a, "400 cm (350 of surface) is past AutoLockonRange 300");
    Target hi = T(4, 0, 100, -600);
    CHECK(!target_auto(&hi, 1, 0, KH_AUTO_RANGE), "a part 600 cm above is past AutoLockonMinHeight");
    Target lo = T(5, 0, 100, 100);
    CHECK(target_auto(&lo, 1, 0, KH_AUTO_RANGE) != NULL, "100 cm below: inside 50 + height 80");
    // ---- lock: nearest surface within 1200; switch right = the smaller clockwise angle
    Target l[4] = {T(10, 0, 500, -80), T(11, 60 * D, 300, -80), T(12, -60 * D, 700, -80), T(13, 0, 2000, -80)};
    const Target *lk = target_lock(l, 4);
    CHECK(lk && lk->actor == 11, "lock = nearest surface (got %llu)", lk ? (unsigned long long)lk->actor : 0ull);
    CHECK(target_surface(&l[0]) > 440 && target_surface(&l[0]) < 460, "surface of a 500 cm part: %.1f", target_surface(&l[0]));
    const Target *sw = target_switch(l, 4, &l[0], -1);
    CHECK(sw && sw->actor == 12, "a right flick (sign -1) goes to the -60 deg one (got %llu)", sw ? (unsigned long long)sw->actor : 0ull);
    sw = target_switch(l, 4, &l[0], 1);
    CHECK(sw && sw->actor == 11, "a left flick goes to the +60 deg one");
    sw = target_switch(l, 4, &l[1], 1);
    CHECK(!sw, "left from the leftmost: none (KH2 wraps the angle to +-180 first, re:0x3BD460 / sora.c)");
    // ---- the pick (KH2's base Sora entries, no abilities)
    Target ahead = T(20, 0, 120, -80), side = T(21, 45 * D, 120, -80), mid = T(22, 0, 280, -80);
    g_want_fin = false;
    CHECK(pick_motion(NULL, 0, NULL, 0, false) == 151, "no targets: A300 (motion 151)");
    CHECK(pick_motion(&ahead, 1, &ahead, 0, false) == 151, "enemy straight ahead, close: A300");
    CHECK(pick_motion(&side, 1, NULL, 0, false) == 152, "enemy 45 deg off within 180 cm: A301 (motion 152)");
    CHECK(pick_motion(&mid, 1, &mid, 0, false) == 153, "block target 230 cm of surface ahead: A302 (motion 153)");
    g_want_fin = true;
    CHECK(pick_motion(&ahead, 1, &ahead, 0, false) == 155, "finisher, enemy ahead: A304");
    CHECK(pick_motion(&side, 1, NULL, 0, false) == 154, "finisher, enemy to the side: A303");
    g_want_fin = false;
    CHECK(pick_motion(NULL, 0, NULL, 0, true) == 181, "air, no target: A330");
    // the dir is the line to the block's target: the side enemy that IS the block target is straight ahead of that line
    CHECK(pick_motion(&side, 1, &side, 0, false) == 151, "block target to the side: measured along its own line -> A300");
    // ---- turn_to_lock: A300 slot 604 window 0-12 at 15 deg -> 30 deg a KH frame
    Target right = T(30, 90 * D, 200, -80), close = T(31, 90 * D, 40, -80);
    float f = 0;
    CHECK(turn_to_lock(&f, RB_TURN_TO_LOCK, 604, 5, 1, &right) && NEAR(f, 30 * D, 1e-4f), "one KH frame: 30 deg (got %.2f deg)", f / D);
    f = 0;
    turn_to_lock(&f, RB_TURN_TO_LOCK, 604, 5, 2.5f, &right);
    CHECK(NEAR(f, 75 * D, 1e-4f), "2.5 KH frames: 75 deg (got %.2f)", f / D);
    turn_to_lock(&f, RB_TURN_TO_LOCK, 604, 7, 2, &right);
    CHECK(NEAR(f, 90 * D, 1e-4f), "then capped at the target (got %.2f)", f / D);
    f = 0;
    CHECK(!turn_to_lock(&f, RB_TURN_TO_LOCK, 604, 5, 1, &close) && f == 0, "within 50 cm: no turn");
    CHECK(!turn_to_lock(&f, 0, 604, 5, 1, &right) && f == 0, "no TURN_TO_LOCK bit: no turn");
    f = 0;
    turn_to_lock(&f, RB_TURN_TO_LOCK, 620, 2, 1, &right);
    CHECK(NEAR(f, 90 * D, 1e-4f), "A304 window 0-4 at 45 deg: 90 deg a frame (got %.2f)", f / D);
    int deg = 0;
    CHECK(turn_window_deg(612, 40, &deg) && deg == 15 && !turn_window_deg(612, 20, &deg), "A302's two windows 0-12 and 32-44");
    // frame trigger 21 at frame 0 (A332 param 360: a snap)
    uint8_t ft[16] = {0};
    ft[2] = 21, ft[4] = 0x68, ft[5] = 0x01;   // frame 0, id 21, p1 360
    f = 0;
    CHECK(turn_to_lock_once(&f, ft, 1, &right) && NEAR(f, 90 * D, 1e-4f), "trigger 21 p1 360: snap (got %.2f)", f / D);
    ft[0] = 3;
    f = 0;
    CHECK(!turn_to_lock_once(&f, ft, 1, &right), "trigger 21 at frame 3: not the frame-0 case");
    // ---- the puppet's own facing
    TgtFace F = {0};
    CHECK(tgt_face_tick(&F, 0.3f, false, false, 1) == 0.3f, "not own: Link's yaw");
    tgt_face_take(&F, 0.3f, 0.3f);
    F.face = 1.5f;   // (turned by the swing)
    CHECK(tgt_face_tick(&F, 0.3f, true, true, 1) == 1.5f, "swinging: own facing");
    CHECK(tgt_face_tick(&F, 0.32f, false, false, 1) == 1.5f, "after: held while Link stands with his yaw");
    float g = tgt_face_tick(&F, 0.3f, false, true, 1);
    CHECK(NEAR(g, 1.5f - KH_TURN, 1e-4f), "Link moves: back at KH2's TurnSpeed (got %.3f)", g);
    for (int i = 0; i < 10 && F.own; i++) g = tgt_face_tick(&F, 0.3f, false, true, 1);
    CHECK(!F.own && g == 0.3f, "then Link's yaw again (own %d face %.3f)", F.own, g);
    // ---- the AUTO block: kept while the hold runs, else the best part again
    TgtLock L = {0};
    Target b[2] = {T(40, 0, 200, -80), T(41, 10 * D, 120, -80)};
    lock_auto_tick(&L, b, 1, 1, false, 0);
    CHECK(L.actor == 40, "auto = the only one");
    lock_auto_tick(&L, b, 1, 1, true, 0);   // a turn window ran: hold 60
    lock_auto_tick(&L, b, 2, 30, false, 0);
    CHECK(L.actor == 40, "hold: kept although 41 scores better");
    lock_auto_tick(&L, b, 2, 31, false, 0);
    lock_auto_tick(&L, b, 2, 1, false, 0);
    CHECK(L.actor == 41, "hold over: the better part");
    const Target *p = lock_press(&L, b, 2);
    CHECK(p && L.locked && L.actor == 41, "ZL locks the auto target");
    lock_auto_tick(&L, b, 1, 1, false, 0);
    CHECK(!L.locked && L.actor == 40, "locked target gone: released, auto again (actor %llu)", (unsigned long long)L.actor);
    lock_press(&L, b, 2);
    lock_press(&L, b, 2);
    CHECK(!L.locked, "a second ZL releases");
    // ---- flick edges
    int st = 0;
    CHECK(tgt_flick(&st, 0.7f, 0) == 1 && tgt_flick(&st, 0.9f, 0) == 0 && tgt_flick(&st, 0.4f, 0) == 0 &&
          tgt_flick(&st, 0.1f, 0) == 0 && tgt_flick(&st, -0.8f, 0.1f) == -1, "flick: one edge per push, back below 0.3 to re-arm");
    // ---- (s320 lockon) cam_classify on TotK's look-at camera (eye at the origin looking +z, 50 deg fovy, 16:9)
    double eye[3] = {0, 0, 0}, tg[3] = {0, 0, 10};
    float fov = 50 * D, as = 16.0f / 9;
    float w0[3] = {0, 0, 5}, wl[3] = {8, 0, 5}, wr[3] = {-8, 0, 5}, wb[3] = {0, 0, -3}, wu[3] = {0, 5, 5}, wd[3] = {0, -5, 5};
    CHECK(cam_classify_la(eye, tg, fov, as, w0) == 0, "straight ahead: on screen");
    CHECK(cam_classify_la(eye, tg, fov, as, wl) == 4, "+x while looking +z = the camera's LEFT (right = (-fz, fx)): got 0x%x", cam_classify_la(eye, tg, fov, as, wl));
    CHECK(cam_classify_la(eye, tg, fov, as, wr) == 8, "-x = right: got 0x%x", cam_classify_la(eye, tg, fov, as, wr));
    CHECK(cam_classify_la(eye, tg, fov, as, wb) == 0x10, "behind the camera");
    CHECK(cam_classify_la(eye, tg, fov, as, wu) == 1 && cam_classify_la(eye, tg, fov, as, wd) == 2, "above / below");
    CHECK(cam_classify_la(eye, eye, fov, as, w0) == -1, "no camera (eye = target): -1");
    // ---- lockcam_step: off screen left -> want = target yaw + 20 deg; the stick turns the yaw toward it (sora.c sign: +x
    // turns the yaw down, so a wanted yaw above = a negative stick); done within 2 deg at rest; the follow past 3 deg
    TgtCamParams cp = {2.5f, 4, 1.0f, 3, true};
    TgtCam c = {0};
    int ev = 0;
    float a1 = lockcam_step(&c, &cp, 4, 0, 0, 60 * D, 0, true, 1 / 60.0f, &ev);
    CHECK(ev == 1 && c.on && NEAR(c.want, 80 * D, 1e-4f) && a1 == -1, "swing: want 80 deg, full stick to the + yaw side (got want %.1f stick %.2f)", c.want / D, a1);
    float a2 = lockcam_step(&c, &cp, 0, 0, 70 * D, 60 * D, 0, true, 10 / 60.0f, &ev);
    CHECK(c.on && a2 > 0, "a fast turn (70 deg in 1/6 s = 14 deg per 1/30 s): the lead sees the overshoot and brakes (stick %.2f)", a2);
    lockcam_step(&c, &cp, 0, 0, 79.5f * D, 60 * D, 0, true, 1 / 60.0f, &ev);
    lockcam_step(&c, &cp, 0, 0, 79.5f * D, 60 * D, 0, true, 1 / 60.0f, &ev);
    CHECK(!c.on && ev == 2, "at rest within 2 deg: done");
    TgtCam f2 = {0};
    float a3 = lockcam_step(&f2, &cp, 0, 0, 0, 10 * D, 0, true, 1 / 60.0f, &ev);
    CHECK(!f2.on && NEAR(a3, -10 * D * 1.0f, 1e-3f), "follow: 10 deg off -> stick -fe x fgain (got %.4f)", a3);
    float a4 = lockcam_step(&f2, &cp, 0, 0, 0, 2 * D, 0, true, 1 / 60.0f, &ev);
    CHECK(a4 == 0, "follow dead zone 3 deg");
    float a5 = lockcam_step(&f2, &cp, 0, 0, 0, 10 * D, 0.5f, false, 1 / 60.0f, &ev);
    CHECK(a5 == 0, "his own stick past 0.2 (not eaten): no follow");
    {   // (s324 t013c lockpt) LoK's lockpt_icon test: a real point within 30 m of the feet, else the old placement
        volatile float zero = 0.0f;
        float feet[3] = {10, 100, -5}, up[3] = {10, 101.4f, -5}, far[3] = {10, 131, -5}, edge[3] = {40, 100, -5}, nan_[3] = {10, 0, -5};
        nan_[1] = zero / zero;   // (a NaN without math.h's NAN)
        CHECK(tgt_lockpt_ok(up, feet), "a point 1.4 m over the feet = the icon there");
        CHECK(tgt_lockpt_ok(edge, feet), "30 m away = still taken (LoK's <=)");
        CHECK(!tgt_lockpt_ok(far, feet), "31 m away = not a real attention point: the old placement");
        CHECK(!tgt_lockpt_ok(nan_, feet), "NaN (TotK's own getter refuses it) = the old placement");
    }
    printf("target_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
