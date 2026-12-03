// Sora in TotK, s321 s2: Chicken Little's summon Limit "FPS Mode" (KH2 cmd 529; the pane's commands 530 Balls / 531 Firecracker /
// 532 End), a port of Legend of Kairi (sw-a41) runtime/sora_summon_fps.h. Included from sora_totk_sumlimit.h.
// KH2 truth (LoK's notes, recon/S137_HELPER_FPS.md; re-checked there against KH2's own files):
//   VERIFIED in KH2FM.exe: kn::ChickenLittle start_limit rva 1CB6C0, think 1CB830, end_limit 1CB180, the FPS camera (field cam
//   mode 9) 178760 / 178810 / 1784A0 / 178580 / 1787E0; eye height 100.0, yaw step 0.05236 rad / frame, screen margin 0.17453,
//   pitch limits -0.5236 / +1.2217, look-at distance 100, no-target shoot point = eye + view z x 300, the pane's button table.
//   VERIFIED in KH2's P_EX350.mdlx script data: Balls cooldown 10 f, Firecracker cooldown 60 f, ball life 24 f, speed 50 -0.5 / f
//   to 30, homing 0.087266 -0.008727 / f to 0.017453, stop within 50 cm, wait 6 f, fade 8, pick box 120 x 60, intro aim 200
//   ahead / 160 up, firecracker count 3 + rand(6), gap rand(4..12) f. Intro = Sora's 253 + Chicken Little's 241 (66 f each).
//   From the bake (Q-C): cmd 529 Cost / Time (cmd.json), Balls = atkp 1444, Firecracker = atkp 1261 (Power, EnemyReaction,
//   Interval: atkp.json), gauge cost = Cost x sstm ChangeTimeAddRate.
// Tears: the camera = the exe's sora_totk_camera_set (job e1; state 2 = the write is confirmed). With TOTK_SORA_CAMSET=0 in the
// exe (or an exe without it) the state never reaches 2: after 60 updates TotK's camera stays, Sora + Chicken Little stay drawn
// and the aim follows TotK's view (LoK's fpscam fallback, one line). (s322 lokgaps) LoK's camera-relative walk in the FPS view
// (sm_fps_view -> move.h g_mv_view) and the right stick kept from TotK's camera (sm_fps_eat_rs): fp_view / fp_eat_rs, TOTK_SORA_FPSVIEW.
#pragma once

#define FP_BALLS_COOL 10.0f
#define FP_FIRE_COOL 60.0f
#define FP_INTRO_FRAMES 66.0f
#define FP_BALL_LIFE 24.0f
#define FP_BALL_SPEED 50.0f
#define FP_BALL_ACCEL (-0.5f)
#define FP_BALL_MIN 30.0f
#define FP_BALL_HOMING 0.087266f
#define FP_BALL_HOMING_D (-0.008727f)
#define FP_BALL_HOMING_MIN 0.017453f
#define FP_BALL_STOP_CM 50.0f
#define FP_BALL_WAIT 6.0f
#define FP_BALL_FADE 8.0f
#define FP_BALL_FREE_AFTER 4.0f
#define FP_BALL_RADIUS_CM 40.0f   // LoK: trap_attack_set_radius(atk, 40) (GUESS-ish)
#define FP_PICK_X 120.0f
#define FP_PICK_Y 60.0f
#define FP_FOCAL 343.5f           // 320 / tan(1.5 / 2): KH2's screen units for the pick box
#define FP_FIRE_REACH_CM 240.0f
#define FP_FIRE_BLAST 40.0f
#define FP_FIRE_AHEAD 200.0f
#define FP_FIRE_SPREAD 0.436332f
#define FP_GRAV 0.40816327929496765f
#define FP_FALL_MAX 16.0f
#define FP_EYE_DEF 100.0f
#define FP_TURN 0.05235987901687622f
#define FP_MARGIN 0.1745329201221466f
#define FP_PITCH_MIN (-0.5235987901687622f)
#define FP_PITCH_MAX 1.2217304706573486f
#define FP_LOOK_CM 100.0f
#define FP_SHOOT_AHEAD_CM 300.0f
#define FP_NBALL 8
#define FP_NFIRE 16
#define FP_SEEN 32
#define FP_CAM_WAIT 60            // (Tears) updates the camera write may take to be confirmed (state 2) before the fallback

typedef struct { bool on, homing, atk, hit; float p[3], d[3], speed, rate, wait, life, fade, free_in; uint64_t tgt; int fx, steps; uint32_t g; } FpBall;
typedef struct {
    bool on, landed;
    float p[3], face, speed, accel, life, base, jh, air, tapex, apex;   // cm
    float blast;                                                          // -1 = not burst, else frames left
    int fx, bfx;
    uint32_t g, bg;
} FpFire;
static struct {
    int log, cam, retic, yawdir, pitchdir;
    float fov_h, eye_cm;
    int st;                         // 0 off, 1 intro, 2 FPS
    int req, cmd_req;
    bool end_req;
    float time, cool_b, cool_f, ic, acc, gauge_spent;
    float yaw, pitch;
    bool cam_on, retic_on, cam_failed;
    int cam_wait;
    uint64_t tgt;
    uint64_t seen[FP_SEEN];
    int nseen;
    float shoot[3];
    int n_balls, n_fire_spawned, n_hits;
    int fire_left;
    float fire_gap;
    FpBall ball[FP_NBALL];
    FpFire fc[FP_NFIRE];
    float fc_last[64];
    uint64_t fc_act[64];
} FP = {.cam = 1, .retic = 1, .yawdir = 1, .pitchdir = 1, .fov_h = 1.5f, .eye_cm = FP_EYE_DEF};
static int g_fp_react = 1, g_fp_showcl = 1;   // (LoK fpsreact / fpscl defaults)
static float g_fp_clock;
#define FLOG(...) do { if (FP.log) LOG(__VA_ARGS__); } while (0)

static int fp_st(void) { return FP.st; }
static bool fp_cam_live(void) { return FP.cam_on && !FP.cam_failed && SL.camstate && SL.camstate() == 2; }
static bool fp_hide_sora(void) { return FP.st == 2 && fp_cam_live(); }   // KH2 draws Sora + Chicken at alpha 0 in FPS Mode
// (s322 lokgaps) LoK sm_fps_eat_rs + sm_fps_view (review M1 / S4 there), with TOTK_SORA_FPSVIEW (FP_VIEW_DEF; 0 = neither, the s321
// port): while the first-person view is live the right stick is the FPS camera's alone (blocked from TotK's camera: sl_block_extra;
// the driver still reads it from the tap, SL.rsx / rsy) and Sora walks relative to the FPS view (move.h g_mv_view). TotK's pause
// stops the player update, so the block lapses there as LoK's PAUSE_STATE check.
#ifndef FP_VIEW_DEF
#define FP_VIEW_DEF 1   // (s322 lokgaps: ON after the live PASS fv3 / fw1 vs fw0)
#endif
static int g_fp_view = FP_VIEW_DEF;
static bool fp_eat_rs(void) { return g_fp_view && FP.st == 2 && fp_cam_live(); }
static bool fp_view(float cf[2]) {
    if (!g_fp_view || FP.st != 2 || !fp_cam_live()) return false;
    cf[0] = sinf(FP.yaw), cf[1] = cosf(FP.yaw);
    return true;
}
static float fp_wrap(float a) { while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f; return a; }
static float fp_len3(const float *a) { return sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); }
static void fp_norm3(float *a) { float l = fp_len3(a); if (l > 1e-6f) a[0] /= l, a[1] /= l, a[2] /= l; }
static float fp_uptime(float h) { return sqrtf(fabsf(2.0f * h / FP_GRAV)); }
static int fp_fx(const char *nm, const float pos[3], float yaw, uint32_t *g) { return smt_spawn(nm, pos, yaw, g); }

// ---- the camera (KH2 field camera mode 9): in the world frame, cm -> world by u
static void fp_fwd(float f[3]) { float cp = cosf(FP.pitch); f[0] = cp * sinf(FP.yaw), f[1] = sinf(FP.pitch), f[2] = cp * cosf(FP.yaw); }
static void fp_basis(float fwd[3], float right[3], float up[3]) {
    fp_fwd(fwd);
    float wu[3] = {0, 1, 0};
    right[0] = fwd[1] * wu[2] - fwd[2] * wu[1], right[1] = fwd[2] * wu[0] - fwd[0] * wu[2], right[2] = fwd[0] * wu[1] - fwd[1] * wu[0];   // (LoK GUESS: = the right)
    fp_norm3(right);
    up[0] = right[1] * fwd[2] - right[2] * fwd[1], up[1] = right[2] * fwd[0] - right[0] * fwd[2], up[2] = right[0] * fwd[1] - right[1] * fwd[0];
}
static void fp_eye(const float feet[3], float u, float e[3]) { e[0] = feet[0], e[1] = feet[1] + FP.eye_cm * u, e[2] = feet[2]; }
static void fp_aim_at(const float eye[3], const float p[3]) {   // 1784A0
    float dx = p[0] - eye[0], dy = p[1] - eye[1], dz = p[2] - eye[2];
    FP.yaw = atan2f(dx, dz), FP.pitch = atan2f(dy, hypotf(dx, dz));
}
static void fp_clamp_to(const float eye[3], const float p[3]) {   // 178580: the target stays on screen
    float dx = p[0] - eye[0], dy = p[1] - eye[1], dz = p[2] - eye[2];
    float ty = atan2f(dx, dz), tp = atan2f(dy, hypotf(dx, dz));
    float lim = FP.fov_h * 0.5f - FP_MARGIN, d = fp_wrap(FP.yaw - ty);
    if (d < -lim) FP.yaw = fp_wrap(ty - lim);
    else if (d > lim) FP.yaw = fp_wrap(ty + lim);
    float limv = atanf(240.0f / FP_FOCAL) - FP_MARGIN;   // (LoK GUESS: KH2's 640 x 480 view)
    d = fp_wrap(FP.pitch - tp);
    if (d < -limv) FP.pitch = fp_wrap(tp - limv);
    else if (d > limv) FP.pitch = fp_wrap(tp + limv);
}
static void fp_cam_off(void) {
    if (FP.cam_on && SL.camset) SL.camset(0, NULL, NULL, 0);
    FP.cam_on = false;
}
static void fp_cam_apply(const float feet[3], float u) {
    if (!FP.cam || !SL.camset || !SL.camstate || FP.cam_failed) {
        static bool said;
        if (FP.cam && !SL.camset && !said) said = true, LOG("[summon] fps: the exe has no sora_totk_camera_set: TotK's camera is kept");
        if (FP.cam_on) fp_cam_off();
        return;
    }
    if (FP.cam_on && SL.camstate() != 2 && ++FP.cam_wait > FP_CAM_WAIT) {   // (LoK review M4: the write did not take -> the game camera, once)
        FP.cam_failed = true;
        fp_cam_off();
        LOG("[summon] fps: the camera write was not confirmed after %d updates (state %d: start the exe with TOTK_SORA_CAMSET=1): TotK's camera "
            "fallback, Sora + Chicken Little stay drawn, the aim follows TotK's view", FP_CAM_WAIT, SL.camstate());
        return;
    }
    if (FP.cam_on && SL.camstate() == 2 && FP.cam_wait >= 0) LOG("[summon] fps: KH2's first-person camera confirmed (after %d updates)", FP.cam_wait), FP.cam_wait = -1;
    float e[3], f[3], r[3], up[3];
    fp_eye(feet, u, e);
    fp_basis(f, r, up);
    float k = FP_LOOK_CM * u;
    double eye[3] = {e[0], e[1], e[2]}, at[3] = {e[0] + f[0] * k, e[1] + f[1] * k, e[2] + f[2] * k};
    SL.camset(1, eye, at, 0);
    if (!FP.cam_on) FP.cam_wait = 0;
    FP.cam_on = true;
}
static bool fp_screen(const float eye[3], const float p[3], float *sx, float *sy) {   // rva 1CB360: view x, y * focal / z
    float f[3], r[3], u[3];
    fp_basis(f, r, u);
    float d[3] = {p[0] - eye[0], p[1] - eye[1], p[2] - eye[2]};
    float z = d[0] * f[0] + d[1] * f[1] + d[2] * f[2];
    if (z < 1e-4f) return false;
    *sx = (d[0] * r[0] + d[1] * r[1] + d[2] * r[2]) / z * FP_FOCAL, *sy = (d[0] * u[0] + d[1] * u[1] + d[2] * u[2]) / z * FP_FOCAL;
    return true;
}
static bool fp_on_screen(const float eye[3], const float p[3]) { float sx, sy; return fp_screen(eye, p, &sx, &sy) && fabsf(sx) <= 320.0f && fabsf(sy) <= 240.0f; }
static void fp_center(const SoraTotkEnemy *e, float u, float c[3]) { c[0] = e->pos[0], c[1] = e->pos[1] + 90.0f * u, c[2] = e->pos[2]; }   // (LoK GUESS: chest 90 cm)

// ---- ZL (KH2 R1): target cycling (rva 1CB830)
static int fp_find(const SoraTotkEnemy *en, int n, uint64_t a) { for (int k = 0; k < n; k++) if (a && en[k].actor == a && en[k].life > 0) return k; return -1; }
static int fp_seen_idx(uint64_t a) { for (int i = 0; i < FP.nseen; i++) if (FP.seen[i] == a) return i; return -1; }
static void fp_seen_add(uint64_t a, const SoraTotkEnemy *en, int n) {
    int w = 0;
    for (int i = 0; i < FP.nseen; i++) if (FP.seen[i] != a && fp_find(en, n, FP.seen[i]) >= 0) FP.seen[w++] = FP.seen[i];
    FP.nseen = w;
    if (FP.nseen == FP_SEEN) memmove(FP.seen, FP.seen + 1, sizeof(uint64_t) * (FP_SEEN - 1)), FP.nseen--;
    FP.seen[FP.nseen++] = a;
}
static void fp_r1(const SoraTotkEnemy *en, int n, const float eye[3], float u) {
    uint64_t old = FP.tgt, nt = 0;
    for (int k = 0; k < n && !nt; k++) {
        float c[3];
        if (en[k].life <= 0) continue;
        fp_center(&en[k], u, c);
        if (fp_on_screen(eye, c) && fp_seen_idx(en[k].actor) < 0) nt = en[k].actor, fp_seen_add(nt, en, n);
    }
    if (!nt) {
        int start = 0, cnt = FP.nseen;
        if (old) { int i = fp_seen_idx(old); start = i < 0 ? 0 : i + 1; }
        for (int k = start; k < start + cnt && cnt > 0; k++) {
            uint64_t a = FP.seen[((k % cnt) + cnt) % cnt];
            if (fp_find(en, n, a) >= 0) { nt = a; break; }
        }
    }
    FP.tgt = nt;
    sora_sfx_event("cursor", 1.0f);   // (LoK GUESS: the system cursor sound)
    FLOG("[summon] fps R1: target %llx (seen %d)", (unsigned long long)nt, FP.nseen);
}
static uint64_t fp_pick(const SoraTotkEnemy *en, int n, const float eye[3], const float shoot[3], float u) {   // rva 1CB360
    float sx, sy, best = FP_PICK_X * FP_PICK_X + FP_PICK_Y * FP_PICK_Y;
    uint64_t b = 0;
    if (!fp_screen(eye, shoot, &sx, &sy)) return 0;
    for (int k = 0; k < n; k++) {
        float c[3], x, y;
        if (en[k].life <= 0) continue;
        fp_center(&en[k], u, c);
        if (!fp_screen(eye, c, &x, &y)) continue;
        float dx = x - sx, dy = y - sy;
        if (fabsf(dx) > FP_PICK_X || fabsf(dy) > FP_PICK_Y) continue;
        float d2 = dx * dx + dy * dy;
        if (!b || d2 < best) b = en[k].actor, best = d2;
    }
    return b;
}

// ---- shots
static void fp_hit_enemy(SoraTotkEnemy *e, int atkp, const char *what, float u, const float from_cm[3]) {
    const SlRow *R = sl_row(atkp);
    if (!R) return;
    float from[3] = {from_cm[0] * u, from_cm[1] * u, from_cm[2] * u};
    // (LoK: the row's reaction, the sstm knock-back default 0x7fff / 0, ah_atkp's own override; fpsreact 0 = damage only)
    int react = g_fp_react ? R->react : 0, kb1 = 0x7fff, kb2 = 0;
    if (g_fp_react) ah_atkp(atkp, &react, &kb1, &kb2);
    if (slm_hit(e, R->power, react, kb1, kb2, from, what) >= 0) FP.n_hits++;
}
static void fp_w(const float cm[3], float u, float w[3]) { w[0] = cm[0] * u, w[1] = cm[1] * u, w[2] = cm[2] * u; }
static FpBall *fp_ball_new(void) {
    for (int i = 0; i < FP_NBALL; i++) if (!FP.ball[i].on) return &FP.ball[i];
    return &FP.ball[0];
}
static void fp_ball_end(FpBall *b) {
    if (smt_own(&b->fx, b->g) && SM.fx_kill) SM.fx_kill(b->fx);
    b->on = false, b->fx = -1;
}
static void fp_fire_balls(const float feet[3], const SoraTotkEnemy *en, int n, float u) {
    float eye[3];
    fp_eye(feet, u, eye);
    FpBall *b = fp_ball_new();
    if (b->on) fp_ball_end(b);
    memset(b, 0, sizeof *b);
    b->on = true, b->atk = true, b->speed = FP_BALL_SPEED, b->rate = FP_BALL_HOMING, b->wait = FP_BALL_WAIT, b->life = FP_BALL_LIFE, b->fx = -1;
    // from Chicken Little = Sora's feet (attached 0x4000, VERIFIED); with TotK's camera the visible chicken's chest (LoK GUESS 90 cm)
    float p[3] = {feet[0], feet[1] + (fp_cam_live() ? 0.0f : 90.0f * u), feet[2]};
    for (int c = 0; c < 3; c++) b->p[c] = p[c] / u;
    float d[3] = {FP.shoot[0] - p[0], FP.shoot[1] - p[1], FP.shoot[2] - p[2]};
    fp_norm3(d);
    memcpy(b->d, d, sizeof d);
    b->tgt = fp_pick(en, n, eye, FP.shoot, u);
    int el = sl_rnd() < 0.5f ? 0 : 2;   // VERIFIED: random_getf(1) < 0.5 -> element 0 else 2
    char nm[16];
    snprintf(nm, sizeof nm, "cl_fx_%d", el);
    b->fx = fp_fx(nm, p, atan2f(d[0], d[2]), &b->g);
    int v = (int)(sl_rnd() * 5.0f);   // obj_voice(friend, random_get(5) + 0)
    snprintf(nm, sizeof nm, "cl_v%d", v);
    int vid = sora_sfx_id(nm);
    if (vid >= 0) sora_sfx_play_at(vid, 1.0f, feet);
    FP.n_balls++;
    LOG("[summon] fps BALLS #%d: element %d (%s), voice cl_v%d, target %llx, shoot %.2f %.2f %.2f", FP.n_balls, el, b->fx >= 0 ? "fx ok" : "fx NOT in the pack", v,
        (unsigned long long)b->tgt, FP.shoot[0], FP.shoot[1], FP.shoot[2]);
}
static void fp_ball_step(FpBall *b, SoraTotkEnemy *en, int n, float u) {
    if (b->atk && b->hit) { fp_ball_end(b); return; }
    if (b->homing) {
        int k = fp_find(en, n, b->tgt);
        if (k < 0) b->homing = false;
        else {
            float c[3], pw[3];
            fp_center(&en[k], u, c);
            fp_w(b->p, u, pw);
            float to[3] = {c[0] - pw[0], c[1] - pw[1], c[2] - pw[2]};
            float dist = fp_len3(to) / u;
            if (dist - 80.0f - FP_BALL_STOP_CM < 0) b->homing = false;   // (LoK fpsrad 80: the enemy's radius)
            else {
                fp_norm3(to);
                float dot = b->d[0] * to[0] + b->d[1] * to[1] + b->d[2] * to[2];
                dot = dot > 1 ? 1 : dot < -1 ? -1 : dot;
                float ang = acosf(dot);
                if (ang > 1e-5f) {
                    float t = ang <= b->rate ? 1.0f : b->rate / ang;
                    for (int c2 = 0; c2 < 3; c2++) b->d[c2] += (to[c2] - b->d[c2]) * t;
                    fp_norm3(b->d);
                }
                b->rate = fmaxf(b->rate + FP_BALL_HOMING_D, FP_BALL_HOMING_MIN);
            }
        }
    } else if (b->wait > 0) {
        b->wait -= 1.0f;
        if (b->wait <= 0) b->homing = b->tgt != 0;
    }
    float prev[3] = {b->p[0], b->p[1], b->p[2]};
    for (int c = 0; c < 3; c++) b->p[c] += b->d[c] * b->speed;
    if (smt_own(&b->fx, b->g) && SM.fx_move) { float w[3]; fp_w(b->p, u, w); SM.fx_move(b->fx, w, atan2f(b->d[0], b->d[2])); }
    if (b->atk) {
        float a[3], z[3], h[3], nn[3];
        fp_w(prev, u, a), fp_w(b->p, u, z);
        if (b->steps++ > 0 && SM.ray && SM.ray(a, z, h, nn) == 1) { b->hit = true; FLOG("[summon] fps ball hit the background"); }
        for (int k = 0; k < n && !b->hit; k++) {
            if (en[k].life <= 0) continue;
            float c[3];
            fp_center(&en[k], u, c);
            float ce[3] = {c[0] / u, c[1] / u, c[2] / u}, s[3] = {b->p[0] - prev[0], b->p[1] - prev[1], b->p[2] - prev[2]};
            float l2 = s[0] * s[0] + s[1] * s[1] + s[2] * s[2], t = 0;
            if (l2 > 1e-6f) t = ((ce[0] - prev[0]) * s[0] + (ce[1] - prev[1]) * s[1] + (ce[2] - prev[2]) * s[2]) / l2, t = t < 0 ? 0 : t > 1 ? 1 : t;
            float q[3] = {prev[0] + s[0] * t - ce[0], prev[1] + s[1] * t - ce[1], prev[2] + s[2] * t - ce[2]};
            if (fp_len3(q) <= FP_BALL_RADIUS_CM + 80.0f) { fp_hit_enemy(&en[k], 1444, "fps balls", u, prev); b->hit = true; }
        }
    }
    b->speed = fmaxf(b->speed + FP_BALL_ACCEL, FP_BALL_MIN);
    if (b->free_in > 0) { b->free_in -= 1.0f; if (b->free_in <= 0) b->atk = false; }
    if (b->life > 0) {
        b->life -= 1.0f;
        if (b->life <= 0) {
            b->fade = FP_BALL_FADE, b->free_in = FP_BALL_FREE_AFTER;
            if (smt_own(&b->fx, b->g)) sl_fadeout(b->fx, FP_BALL_FADE);
        }
    } else if (b->fade > 0) {
        b->fade -= 1.0f;
        if (b->fade <= 0) fp_ball_end(b);
    }
}
// Firecracker (P_EX360): toward Sora + facing x 200 cm, turned by rand(+-0.436), jump rand(70..100), life rand(30..60)
static void fp_fire_throw(const float feet[3], float u) {
    int slot = -1;
    for (int i = 0; i < FP_NFIRE; i++) if (!FP.fc[i].on) { slot = i; break; }
    if (slot < 0) return;
    FpFire *f = &FP.fc[slot];
    memset(f, 0, sizeof *f);
    f->on = true, f->fx = f->bfx = -1, f->blast = -1.0f;
    float st[3] = {feet[0] / u, feet[1] / u + (fp_cam_live() ? 0.0f : 90.0f), feet[2] / u};
    float fx = sinf(S.face), fz = cosf(S.face);
    float dest[3] = {feet[0] / u + fx * FP_FIRE_AHEAD, feet[1] / u, feet[2] / u + fz * FP_FIRE_AHEAD};
    float dx = dest[0] - st[0], dz = dest[2] - st[2], a = sl_rr(-FP_FIRE_SPREAD, FP_FIRE_SPREAD), c = cosf(a), s = sinf(a);
    float rx = dx * c - dz * s, rz = dx * s + dz * c;
    memcpy(f->p, st, sizeof st);
    f->face = (rx != 0 || rz != 0) ? atan2f(rx, rz) : S.face;
    f->life = sl_rr(30.0f, 60.0f), f->jh = sl_rr(70.0f, 100.0f);
    float d3 = sqrtf(rx * rx + (dest[1] - st[1]) * (dest[1] - st[1]) + rz * rz);
    float apex = st[1] + f->jh, fall = apex - dest[1], t = fp_uptime(f->jh);
    if (fall > 0) t += fp_uptime(fall);
    float k = -0.01f, v = t > 0 ? d3 / (t + 0.5f * k * t * t) : 0;
    while (v < 0) k *= 0.7f, v = d3 / (t + 0.5f * k * t * t);
    f->speed = v, f->accel = v * k, f->apex = apex, f->base = st[1], f->air = 0, f->tapex = fp_uptime(f->jh);
    int fuse = (int)(sl_rnd() * 4.0f);
    char nm[16];
    snprintf(nm, sizeof nm, "clf_fx_%d", fuse);
    float w[3] = {f->p[0] * u, (f->p[1] + 15.0f) * u, f->p[2] * u};
    f->fx = fp_fx(nm, w, f->face, &f->g);
    FP.n_fire_spawned++;
    FLOG("[summon] fps FIRECRACKER #%d: life %.0f f, jump %.0f cm, speed %.2f, fuse fx %d (%s)", FP.n_fire_spawned, f->life, f->jh, v, fuse, f->fx >= 0 ? "ok" : "NOT in the pack");
}
static void fp_fire_end(FpFire *f) {
    if (smt_own(&f->fx, f->g) && SM.fx_kill) SM.fx_kill(f->fx);
    if (smt_own(&f->bfx, f->bg) && SM.fx_kill) SM.fx_kill(f->bfx);
    f->on = false;
}
static float *fp_fc_timer(uint64_t a) {
    int free_i = -1;
    for (int i = 0; i < 64; i++) {
        if (FP.fc_act[i] == a) return &FP.fc_last[i];
        if (!FP.fc_act[i] && free_i < 0) free_i = i;
    }
    if (free_i < 0) return NULL;
    FP.fc_act[free_i] = a, FP.fc_last[free_i] = -1e9f;
    return &FP.fc_last[free_i];
}
static void fp_fire_step(FpFire *f, SoraTotkEnemy *en, int n, float u) {
    float w[3];
    if (f->blast >= 0) {   // 40 frames of strikes while the burst lasts, atkp 1261's Interval as one timer per enemy
        const SlRow *R = sl_row(1261);
        for (int k = 0; k < n && R; k++) {
            if (en[k].life <= 0) continue;
            float d[3] = {en[k].pos[0] / u - f->p[0], en[k].pos[1] / u - f->p[1], en[k].pos[2] / u - f->p[2]};
            if (fp_len3(d) > FP_FIRE_REACH_CM) continue;
            float *t = fp_fc_timer(en[k].actor);
            if (!t || g_fp_clock - *t < (float)R->intv) continue;
            *t = g_fp_clock;
            fp_hit_enemy(&en[k], 1261, "fps firecracker", u, f->p);
        }
        f->blast -= 1.0f;
        if (f->blast <= 0) fp_fire_end(f);
        return;
    }
    if (!f->landed && f->life > 0) {
        f->p[0] += sinf(f->face) * f->speed, f->p[2] += cosf(f->face) * f->speed;
        f->speed = fmaxf(f->speed + f->accel, 0.0f);
        f->air += 1.0f;
        float tgt;
        if (f->tapex <= f->air) { float t = f->air - f->tapex; tgt = f->base + f->jh - FP_GRAV * t * t * 0.5f; }
        else { float kk = f->tapex ? f->air / f->tapex : 1.0f; tgt = f->base + f->jh * sinf(sinf(kk * 1.5707963f) * 1.5707963f); }
        float dz = tgt - f->p[1];
        if (dz < -FP_FALL_MAX) dz = -FP_FALL_MAX;
        float ny = f->p[1] + dz;
        bool landed = false;
        if (dz < 0 && SM.ray) {
            float a[3] = {f->p[0] * u, (f->p[1] + 8.0f) * u, f->p[2] * u}, z[3] = {f->p[0] * u, (ny - 2.0f) * u, f->p[2] * u}, h[3], nn[3];
            if (SM.ray(a, z, h, nn) == 1 && nn[1] > 0.3f) {
                float gy = h[1] / u;
                f->p[1] = gy;
                float bounce = (f->apex - gy) * 0.3f;
                if (bounce > 4.0f) f->base = gy, f->jh = bounce, f->air = 0, f->tapex = fp_uptime(bounce), f->speed *= 0.97f, f->apex = gy + bounce;
                else f->landed = true;
                landed = true;
            }
        }
        if (!landed) f->p[1] = ny;
        f->life -= 1.0f;
        w[0] = f->p[0] * u, w[1] = (f->p[1] + 15.0f) * u, w[2] = f->p[2] * u;
        if (smt_own(&f->fx, f->g) && SM.fx_move) SM.fx_move(f->fx, w, f->face);
        return;
    }
    if (smt_own(&f->fx, f->g) && SM.fx_kill) SM.fx_kill(f->fx);
    f->fx = -1;
    char nm[16];
    snprintf(nm, sizeof nm, "clf_fx_%d", f->landed ? 5 : 4);
    w[0] = f->p[0] * u, w[1] = (f->p[1] + 15.0f) * u, w[2] = f->p[2] * u;
    f->bfx = fp_fx(nm, w, f->face, &f->bg);
    f->blast = FP_FIRE_BLAST;
    FLOG("[summon] fps firecracker bursts (%s)", f->landed ? "landed" : "in the air");
}

// ---- the commands (530 / 531 / 532) and their greying; Ohana! / Never Land answer through the same call (LoK)
static bool oh_cmd_ok(int cmd);
static bool nl_cmd_ok(int cmd);
static bool sm_fps_cmd_ok(int cmd) {
    if (SMD()->ohana) return oh_cmd_ok(cmd);
    if (SMD()->neverland) return nl_cmd_ok(cmd);
    if (FP.st != 2) return false;
    if (cmd == 530) return FP.cool_b <= 0;
    if (cmd == 531) return FP.cool_f <= 0;
    return cmd == 532;
}
static void fp_cmd_run(int cmd, const float feet[3], const SoraTotkEnemy *en, int n, float u) {
    if (!sm_fps_cmd_ok(cmd)) { FLOG("[summon] fps cmd %d refused (%s)", cmd, FP.st != 2 ? "not in FPS Mode" : "cooling down"); return; }
    if (cmd == 530) { fp_fire_balls(feet, en, n, u); FP.cool_b = FP_BALLS_COOL; }
    else if (cmd == 531) {
        int v = 4 + (int)(sl_rnd() * 2.0f);   // obj_voice(friend, random_get(2) + 4)
        char nm[16];
        snprintf(nm, sizeof nm, "cl_v%d", v);
        int vid = sora_sfx_id(nm);
        if (vid >= 0) sora_sfx_play_at(vid, 1.0f, feet);
        FP.fire_left = 3 + (int)(sl_rnd() * 6.0f), FP.fire_gap = sl_rr(4.0f, 12.0f), FP.cool_f = FP_FIRE_COOL;
        LOG("[summon] fps FIRECRACKER command: %d objects, voice cl_v%d", FP.fire_left, v);
    } else {
        FP.end_req = true;
        LOG("[summon] fps END command");
    }
}
// (LoK review M3) the reticle = the KH2 lock-on sprite at the shoot point: 1 the AUTO icon aiming free, 2 the LOCK icon on a target
static void fp_retic(bool have_tgt) {
    if (!FP.retic || FP.st != 2 || !SL.hudtgt) return;
    SL.hudtgt(have_tgt ? 2 : 1, FP.shoot);
    FP.retic_on = true;
}
static void fp_retic_off(void) {
    static const float z[3] = {0, 0, 0};
    if (FP.retic_on && SL.hudtgt) SL.hudtgt(0, z);
    FP.retic_on = false;
}
static void fp_clear_shots(void) {
    for (int i = 0; i < FP_NBALL; i++) if (FP.ball[i].on) fp_ball_end(&FP.ball[i]);
    for (int i = 0; i < FP_NFIRE; i++) if (FP.fc[i].on) fp_fire_end(&FP.fc[i]);
    FP.fire_left = 0;
}
static void fp_abort(const char *why) {
    if (FP.st || FP.cam_on) LOG("[summon] fps abort/end (%s)", why);
    FP.st = 0, FP.req = 0, FP.cmd_req = 0, FP.end_req = false;
    fp_cam_off();
    fp_retic_off();
    fp_clear_shots();
}

// ---- the gate + start
static const char *fp_gate(void) {
    if (!SMD()->fps) return "this summon's Limit is not FPS Mode";
    if (SL.loaded < 0) return "the bake was not read (cmd.json / atkp.json / sstm.json)";
    if (SM.st != SM_ACTIVE) return "Chicken Little is not out and ready";
    if (FP.st) return "FPS Mode is already running";
    if (SM.hold || SM.call_on || SM.hidden) return "Sora is in the call / hidden";
    if (!(SM.t > 0)) return "the summon gauge is empty (KH2: the Limit is offered while the gauge > 0)";
    if (!SL.ground) return "Sora is not free on the ground";
    if (sl_plimit()) return "a party Limit is running";
    return NULL;
}
static bool fp_can(void) { sl_load(); return fp_gate() == NULL; }
static void fp_request(void) { FP.req = 1; }
static void fp_start(const float feet[3], float u) {
    float before, cost = sl_pay(529, &before);
    FP.gauge_spent = before - SM.t;
    FP.st = 1, FP.ic = 0, FP.end_req = false, FP.time = (float)sl_time(529), FP.cool_b = FP.cool_f = 0, FP.tgt = 0, FP.nseen = 0, FP.fire_left = 0;
    FP.cam_failed = false, FP.n_balls = FP.n_fire_spawned = FP.n_hits = 0;
    g_fp_clock = 0;
    memset(FP.fc_act, 0, sizeof FP.fc_act), memset(FP.fc_last, 0, sizeof FP.fc_last);
    if (g_tl.locked) LOG("target: lock-on released (FPS Mode)"), sora_sfx_event("lock_off", 1);   // (LoK lock_release: KH2's start_limit puts the lock in mode 3)
    memset(&g_tl, 0, sizeof g_tl);
    // the intro: Sora's 253 on the call actor (the generic call hold + cues), Chicken Little's 241 attached to Sora (0x4002)
    SM.hold = SM.call_on = true, SM.cslot = SMS_CALL_END, SM.cclock = 0;
    SM.atk = false;
    sm_hold_start();
    sm_play(241);
    SM.clock = 0, SM.blend = -1;
    float fx = sinf(S.face), fz = cosf(S.face), e[3];
    fp_eye(feet, u, e);
    float aim[3] = {feet[0] + fx * 200.0f * u, feet[1] + 160.0f * u, feet[2] + fz * 200.0f * u};
    fp_aim_at(e, aim);
    LOG("[summon] fps START: gauge %.0f -> %.0f frames (cost %d x %.0f = %.0f, spent %.0f), Limit time %.0f f, intro 253 / 241 (%.0f f), camera %s",
        before, SM.t, sl_cost(529), SU.add_rate, cost, FP.gauge_spent, FP.time, FP_INTRO_FRAMES,
        FP.cam && SL.camset ? "KH2 first person (sora_totk_camera_set)" : FP.cam ? "TotK's (the exe has no sora_totk_camera_set)" : "TotK's (TOTK_SORA_FPSCAM=0)");
}
static void fp_end(const char *why, const float feet[3]) {
    LOG("[summon] fps END (%s): %.0f of %d Limit frames left, %d Balls, %d firecrackers, %d hits, gauge now %.0f", why, FP.time, sl_time(529), FP.n_balls,
        FP.n_fire_spawned, FP.n_hits, SM.t);
    FP.st = 0;
    fp_cam_off();
    fp_retic_off();
    // friend_end_limit: his effect 4 (cl_fx_4, a 600 f loop; LoK GUESS: fades out over 40 f)
    uint32_t g;
    int h = fp_fx("cl_fx_4", feet, S.face, &g);
    if (h >= 0) sl_fadeout(h, 40.0f);
    SM.slot = -1;
    sm_place_beside(feet, "FPS Mode ended");
    sm_play(SMS_IDLE);
    SM.band = SM_PBAND_STAND, SM.pause = 30;
}

// every driven update (sm_late's hook). true = Chicken Little's draw is handled here (the intro / hidden)
static bool sm_fps_late_fp(float kh, float u) {
    float feet[3];
    if (SM.st == SM_OFF) {
        if (FP.st || FP.cam_on) fp_abort("summon gone");
        if (FP.req) FP.req = 0, LOG("[summon] fps refused: no summon is out");
        return false;
    }
    bool has_feet = sm_feet(feet);
    if (FP.req) {
        FP.req = 0;
        sl_load();
        const char *why = has_feet ? fp_gate() : "no Link position";
        if (why) { LOG("[summon] fps refused: %s", why); sora_sfx_event("error", 1.0f); }
        else fp_start(feet, u);
    }
    if (!FP.st) {
        bool shots = FP.fire_left > 0;
        for (int i = 0; i < FP_NBALL; i++) shots |= FP.ball[i].on;
        for (int i = 0; i < FP_NFIRE; i++) shots |= FP.fc[i].on;
        if (!shots || !has_feet) return false;
    }
    if (!has_feet) return false;
    g_fp_clock += kh;
    static SoraTotkEnemy en[32];
    int n = sora_totk_enemies(en, 32, 40.0f);
    if (n < 0) n = 0;
    bool handled = false;
    float eye[3];
    fp_eye(feet, u, eye);
    if (FP.st == 1) {   // the intro: Chicken Little's 241 attached (Sora's frame: his feet - Sora's root T(t) + Chicken's root T(t))
        FP.ic += kh;
        M.dead = 8, M.sub = -1;
        const Mot *cm = sm_cmot(SMS_CALL_END), *ch = sm_mot(241);
        float ts[3], tg[3];
        sm_mot_root(cm, SM.cclock, ts), sm_mot_root(ch, FP.ic, tg);
        float rx = tg[0] - ts[0], ry = tg[1] - ts[1], rz = tg[2] - ts[2], fx = sinf(S.face), fz = cosf(S.face);
        SM.pos[0] = feet[0] + (fz * rx + fx * rz) * u, SM.pos[1] = feet[1] + ry * u, SM.pos[2] = feet[2] + (-fx * rx + fz * rz) * u;
        SM.floor_s = feet[1], SM.face = S.face;
        float c0 = SM.clock, fr = sm_frames(241, FP_INTRO_FRAMES);
        SM.clock = FP.ic > fr ? fr : FP.ic;
        sm_cues(SMC_SUMMON, ch, c0, SM.clock, SM.pos);
        if (SM.ach > 0 && SM.pose && !SM.hidden) {
            if (SM.shadow) SM.shadow(SM.ach, feet[1], 1.0f);
            SM.pose(SM.ach, 241, SM.clock, SM.pos, SM.face, u);
        }
        handled = true;
        if (!SM.call_on) {   // Sora's 253 is over (or a hit cut it short); (LoK review M5) the FPS camera starts after it
            FP.st = 2;
            if (SM.acall > 0 && SM.off) SM.off(SM.acall);
            LOG("[summon] fps: intro over after %.0f f, FPS Mode (Limit time %.0f f)", FP.ic, FP.time);
        }
    }
    if (FP.st == 2) {
        M.dead = 8, M.sub = -1;   // the command menu is the Limit's
        FP.cool_b = fmaxf(FP.cool_b - kh, 0), FP.cool_f = fmaxf(FP.cool_f - kh, 0);
        FP.time -= kh;
        uint64_t pr = SL.pr;
        if (pr & MG_Y) FP.cmd_req = 532;
        else if (pr & MG_X) FP.cmd_req = 531;
        else if (pr & MG_A) FP.cmd_req = 530;
        bool r1 = (pr & PAD_ZL) != 0, r3 = (pr & (1ull << 5)) != 0;
        int sh_tgt = fp_find(en, n, FP.tgt);
        if (FP.tgt && sh_tgt < 0) FP.tgt = 0;
        if (r1) fp_r1(en, n, eye, u), sh_tgt = fp_find(en, n, FP.tgt);
        bool look = fabsf(SL.rsx) > 0.45f || fabsf(SL.rsy) > 0.45f;   // (LoK GUESS: the camera-stick bits past ~45 %)
        if (!r1 && look && FP.tgt) FP.tgt = 0, sh_tgt = -1;
        float tp[3];
        if (sh_tgt >= 0) fp_center(&en[sh_tgt], u, tp);
        bool own_cam = FP.cam && SL.camset && SL.camstate && !FP.cam_failed;
        if (!own_cam) {   // TotK's camera stays: the aim follows ITS view (LoK GUESS: 300 cm beyond Sora's eye along the view axis)
            double ce[3], ct[3];
            if (sora_totk_camera(ce, ct, NULL)) {
                float fw[3] = {(float)(ct[0] - ce[0]), (float)(ct[1] - ce[1]), (float)(ct[2] - ce[2])}, cp[3] = {(float)ce[0], (float)ce[1], (float)ce[2]};
                fp_norm3(fw);
                FP.yaw = atan2f(fw[0], fw[2]), FP.pitch = asinf(fw[1] > 1 ? 1 : fw[1] < -1 ? -1 : fw[1]);
                float dc = hypotf(hypotf(cp[0] - eye[0], cp[1] - eye[1]), cp[2] - eye[2]);
                if (sh_tgt < 0) for (int c = 0; c < 3; c++) FP.shoot[c] = cp[c] + fw[c] * (dc + FP_SHOOT_AHEAD_CM * u);
            }
        } else if (r3 || r1) {
            if (sh_tgt >= 0) fp_aim_at(eye, tp);
            else if (r3) { float a[3] = {feet[0] + sinf(S.face) * 200.0f * u, feet[1] + 160.0f * u, feet[2] + cosf(S.face) * 200.0f * u}; fp_aim_at(eye, a); }
        } else {   // 178810: yaw by the left / right bit at 0.05236 rad / f, pitch by |stick y| x 0.05236
            float step = FP_TURN * kh;
            if (fabsf(SL.rsx) > 0.45f) FP.yaw = fp_wrap(FP.yaw - (SL.rsx > 0 ? 1.0f : -1.0f) * (float)FP.yawdir * step);
            if (fabsf(SL.rsy) > 0.45f) FP.pitch = fp_wrap(FP.pitch + (SL.rsy > 0 ? 1.0f : -1.0f) * (float)FP.pitchdir * fabsf(SL.rsy) * step);
        }
        if (own_cam) {
            if (sh_tgt >= 0) fp_clamp_to(eye, tp);
            if (FP.pitch > FP_PITCH_MAX) FP.pitch = FP_PITCH_MAX;
            if (FP.pitch < FP_PITCH_MIN) FP.pitch = FP_PITCH_MIN;
        }
        if (sh_tgt >= 0) memcpy(FP.shoot, tp, sizeof tp);
        else if (own_cam) { float f[3]; fp_fwd(f); for (int c = 0; c < 3; c++) FP.shoot[c] = eye[c] + f[c] * FP_SHOOT_AHEAD_CM * u; }
        fp_cam_apply(feet, u);
        fp_retic(sh_tgt >= 0);
        if (FP.cmd_req) { int c = FP.cmd_req; FP.cmd_req = 0; fp_cmd_run(c, feet, en, n, u); }
        if (FP.end_req) fp_end("End command", feet);
        else if (FP.time <= 0) fp_end("Limit time over", feet);
        else if (fp_cam_live() && !g_fp_showcl) {   // KH2: Chicken Little at alpha 0 (LoK fpscl 0)
            if (SM.ach > 0 && SM.off) SM.off(SM.ach);
            handled = true;
        }
        if (FP.st != 2) handled = false;
    }
    // the shots fly on after the Limit ended too (the script threads / objects live on)
    FP.acc += kh;
    int steps = 0;
    while (FP.acc >= 1.0f && steps++ < 4) {
        FP.acc -= 1.0f;
        for (int i = 0; i < FP_NBALL; i++) if (FP.ball[i].on) fp_ball_step(&FP.ball[i], en, n, u);
        for (int i = 0; i < FP_NFIRE; i++) if (FP.fc[i].on) fp_fire_step(&FP.fc[i], en, n, u);
        if (FP.fire_left > 0 && (FP.fire_gap -= 1.0f) <= 0) {   // one object every rand(4..12) frames
            fp_fire_throw(feet, u);
            FP.fire_left--;
            FP.fire_gap = sl_rr(4.0f, 12.0f);
        }
    }
    if (FP.acc > 4.0f) FP.acc = 0;
    return handled;
}
