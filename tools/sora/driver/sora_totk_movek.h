// Sora in TotK (Tears of the Keyblade), s320 move: the pure math of Legend of Kairi's KH2 movement (sw-a41
// runtime/sora.c section 5.2: kh_axis + the round stick, the TurnSpeed turn, ACTION_JUMP's arc, the air control, the
// landing / ceiling / walk-off tests, cm per KH frame -> m/s). No game, no globals: sora_totk_move.h uses it, and the
// host test tools/sora/driver/move_test.c checks it. Units: KH cm, KH frames (60 a second), rad.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#define MVK_PI 3.14159265358979f
#define MVK_FPS 60.0f
// LoK's own rules (sora.c 312-316), not KH2 numbers
#define MV_LAND_GOT 0.5f          // a fall that moved less than this part of its request was stopped: landed
#define MV_LAND_MIN_REQ 0.5f      // (cm: near the apex the requests are too small to tell)
#define MV_WALKOFF_DROP 3.0f      // cm the body may drop beyond 1.2 x its horizontal move (a slope) on the ground

static float mvk_wrap(float a) {
    while (a > MVK_PI) a -= 2 * MVK_PI;
    while (a < -MVK_PI) a += 2 * MVK_PI;
    return a;
}
// the stick (LoK s65 round dead zone, default on): (lx, ly) of +-32767 -> the world direction under the camera's
// forward (cfx, cfz) (up = forward, right = (-fz, fx)) and KH2's two speeds: RunSpeed from run_stick of the push, else
// WalkSpeed; 0 inside the dead zone (dz of 127.5). Returns the push 0..1.
static float mvk_stick(int32_t lx, int32_t ly, float dz, float run_stick, float walk, float run, float cfx, float cfz, float dir[2], float *speed) {
    float rx = (float)lx / 32767.0f * 127.5f, ry = (float)ly / 32767.0f * 127.5f, r = sqrtf(rx * rx + ry * ry);
    float mag = r <= dz ? 0 : (r - dz) / (127.5f - dz);
    if (mag > 1) mag = 1;
    float sx = mag > 0 ? rx / r * mag : 0, sy = mag > 0 ? ry / r * mag : 0;
    dir[0] = cfx * sy - cfz * sx, dir[1] = cfz * sy + cfx * sx;
    float dl = sqrtf(dir[0] * dir[0] + dir[1] * dir[1]);
    *speed = mag <= 0 ? 0 : mag >= run_stick ? run : walk;
    if (dl > 1e-4f) dir[0] /= dl, dir[1] /= dl;
    else *speed = 0, dir[0] = dir[1] = 0;
    return mag;
}
// KH2's facing turn (prty TurnSpeed rad per KH frame) toward the world direction (dx, dz)
static float mvk_turn(float face, float dx, float dz, float turn, float kh) {
    float step = turn * kh, d = mvk_wrap(atan2f(dx, dz) - face);
    return mvk_wrap(face + (d > step ? step : d < -step ? -step : d));
}
// ACTION_JUMP's arc (re:0x3CBB00 / 0x3CB360): the apex frame of height h, and the height at air frames
static float mvk_apex(float h, float g) { return sqrtf(2 * h / g); }
static float mvk_arc_at(float base, float jh, float apex, float g, float air) {
    if (apex <= air) {
        float t = air - apex;
        return base + jh - g * t * t * 0.5f;
    }
    float f = apex > 0 ? air / apex : air;
    return base + jh * sinf(sinf(f * MVK_PI * 0.5f) * MVK_PI * 0.5f);
}
// the short hop (re:0x3CB680): the jump let go after hop_min and before the apex's early Fall
static bool mvk_short_hop(bool released, float air, float apex, float hop_min, float apex_early) {
    return released && hop_min < air && air < apex - apex_early;
}
// the air control (re:0x3B7AD0): keep / brake per physics step (ratio = kh / PHYS_STEP)
static void mvk_air(float vel[2], const float dir[2], float speed, float keep, float brake, float ratio) {
    float k = powf(keep, ratio), b = powf(brake, ratio);
    if (speed > 0)
        for (int i = 0; i < 2; i++) vel[i] = k * vel[i] + (1 - k) * dir[i] * speed;
    else vel[0] *= b, vel[1] *= b;
}
// the ground velocity: instant (base Sora, Acceleration 0), or Wisdom / Final's momentum (LoK s72 / s89, GUESS shape)
static void mvk_ground(float vel[2], const float dir[2], float sp, float accel, float brake, float kh) {
    if (accel > 0) {
        float k = powf(sp > 0 ? accel : brake, kh);
        vel[0] = k * vel[0] + (1 - k) * dir[0] * sp, vel[1] = k * vel[1] + (1 - k) * dir[1] * sp;
    } else vel[0] = dir[0] * sp, vel[1] = dir[1] * sp;
}
// last step's collision results (LoK step 1): a stopped fall = landed; a rise cut short = the ceiling
static bool mvk_landed(float req, float got) { return req < -MV_LAND_MIN_REQ && got > req * MV_LAND_GOT; }
static bool mvk_ceiling(float req, float got, float stop) { return req > 0 && got / req < stop; }
// the walk-off test (LoK sora.c 9517): the ground under him dropped by more than WALKOFF_DROP + 1.2 x the move
static bool mvk_dropping(float ground_z, float z, float shove) { return ground_z - z > MV_WALKOFF_DROP + 1.2f * shove; }
// cm per KH frame over kh frames -> m/s (1 TotK unit = 1 m)
static float mvk_ms(float cm, float kh) { return kh > 0 ? cm / kh * MVK_FPS * 0.01f : 0; }
// (s320 move2) a motion's baked root (sora_motion.bin: frames + 1 rows of x y z yaw, cm, entity frame) at clock t,
// linear between the baked frames (LoK sora.c mot_root)
static void mvk_root_at(const float *root, int frames, float t, float r[3]) {
    r[0] = r[1] = r[2] = 0;
    if (!root || frames <= 0) return;
    if (t < 0) t = 0;
    if (t > frames) t = (float)frames;
    int i = (int)t;
    if (i >= frames) i = frames - 1;
    float u = t - (float)i;
    for (int c = 0; c < 3; c++) r[c] = root[i * 4 + c] + (root[(i + 1) * 4 + c] - root[i * 4 + c]) * u;
}
// the root move (entity frame: +z forward, +x left) added to a world move (x, z) by the facing (LoK sora.c step 5:
// left = (fz, -fx))
static void mvk_root_world(const float root[3], float face, float move[2]) {
    float fx = sinf(face), fz = cosf(face);
    move[0] += root[2] * fx + root[0] * fz, move[1] += root[2] * fz - root[0] * fx;
}

// ---- (s321 kh2glide) Legend of Kairi's KH2 glide (sw-a41 runtime/sora.c, the S32 glide port: KH_GLIDE_ROWS, glide_start,
// glide_end, section 1's glide landing, section 4's hover / glide / bank pick, section 5's glide physics). One fmab Glide
// record (03system.bin pref fmab, row = Glide level - 1; baked: params fmab.json, never compiled here). KH cm, KH frames, rad.
typedef struct {
    float speed;          // GlideSpeed, cm a KH frame
    float accel;          // GlideAcceleration: sp = (1 - acc) * GlideSpeed + |vel| * acc per physics step
    float fall_ratio;     // GlideFallRatio: sink = (h - FallHeight) * ratio, cm a KH frame
    float fall_height;    // GlideFallHeight: no sink until he is higher than this above the floor (cm)
    float fall_max;       // GlideFallMax: the sink's cap, cm a KH frame
    float start_height;   // GlideStartHeight: the floor further than this below him -> the glide may start (cm)
    float end_height;     // GlideEndHeight: the floor nearer than this -> Fall (cm)
    float turn;           // GlideTurnSpeed, rad a KH frame (replaces prty TurnSpeed while gliding, re:0x423B90)
} MvkGlideRow;
#define MVK_GLIDE_HOVER_BRAKE 0.9f    // KH2 exe fact (LoK KH_GLIDE_HOVER_BRAKE, re:0x5AAA40 re:0x423650): per physics step
#define MVK_GLIDE_FLOOR_FAR 1000.0f   // LoK GLIDE_FLOOR_FAR (cm): "height above the floor" when no floor is known
#define MVK_GLIDE_LAND_FRAMES 3       // LoK GLIDE_LAND_FRAMES: updates in a row his sink was stopped = landed
#define MVK_GLIDE_HOVER 17            // KH2 ACTION ids (LoK ACT_GLIDE_HOVER / ACT_GLIDE, re:0x750D30)
#define MVK_GLIDE 18
// re:0x3A81F0 (LoK glide_start's height test): the floor further below than GlideStartHeight
static inline bool mvk_glide_can_start(const MvkGlideRow *r, float h) { return h > r->start_height; }
// re:0x4235B0 (LoK glide_end): stays while the button is held and the floor is not nearer than GlideEndHeight
static inline bool mvk_glide_ends(const MvkGlideRow *r, bool held, float h) { return !(held && r->end_height <= h); }
// re:0x423650 / 0x423920 (LoK section 5): the sink in cm a KH frame at height h above the floor
static inline float mvk_glide_sink(const MvkGlideRow *r, float h) {
    float d = h - r->fall_height, sink = d > 0 ? d * r->fall_ratio : 0;
    return sink > r->fall_max ? r->fall_max : sink;
}
// LoK section 5: the horizontal velocity (cm a KH frame) after one update of ratio = kh / PhysStep physics steps; hover =
// ACTION 17 (brakes what he came in with), else 18 (GlideSpeed along his facing, eased from the speed he had)
static inline void mvk_glide_vel(const MvkGlideRow *r, bool hover, float face, float ratio, float vel[2]) {
    if (hover) {
        float brake = powf(MVK_GLIDE_HOVER_BRAKE, ratio);
        vel[0] *= brake, vel[1] *= brake;
    } else {
        float acc = powf(r->accel, ratio), sp = (1 - acc) * r->speed + hypotf(vel[0], vel[1]) * acc;
        vel[0] = sinf(face) * sp, vel[1] = cosf(face) * sp;
    }
}
// LoK section 4 (re:0x423840 / 0x423A70): the ACTION after this update's stick (hover stays hover only with no stick) and
// its motion: 208 hover, 205 glide, 206 / 207 bank left / right when the stick is more than acos 0.98 off his facing
static inline int mvk_glide_pick(int *act, float sspeed, const float sdir[2], float face) {
    if (*act == MVK_GLIDE_HOVER && sspeed <= 0) return 208;
    *act = MVK_GLIDE;
    if (sspeed > 0) {
        float fx = sinf(face), fz = cosf(face);
        if (fx * sdir[0] + fz * sdir[1] < 0.98f) return fz * sdir[0] - fx * sdir[1] > 0 ? 206 : 207;
    }
    return 205;
}
// LoK glidestam_tick: BotW's paraglider stamina, PlayerParashawlGlide EnergyGlide 28 a 30 fps frame / 30 after the
// NoEnergyTime grace of 30 frames: the cost of dt seconds of gliding that began `in` seconds ago (before this update)
static inline float mvk_glide_stam(float in, float dt) {
    const float rate = 28.0f, grace = 1.0f;   // (28 / 30 * 30 frames a second; 30 frames = 1 s)
    float paid_from = in > grace ? in : grace, end = in + dt;
    return end > paid_from ? (end - paid_from) * rate : 0;
}
