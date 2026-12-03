// (s321 share2) PINNED pre-share copy of tools/sora/driver/sora_totk_kbgyro.h at sora-totk e9aecf5, the oracle of kbgyro_test.c (Tears
// behaviour unchanged by sharing LoK's core). Never edit; never include outside that test.
// Sora in TotK (Tears of the Keyblade), s320 kbthrow: Legend of Kairi's gyro aim for the Keyblade throw, ported from Sora in
// BotW (D:/SoraBotW/src/sw-a41 runtime/sora_kbgyro.h, s263, LoK default 1: "gyro aim now works"; s288 the right stick
// takes over, "batch 3 all works"). NOT KH2: the mod's own (user s262: "gyro aim for the Keyblade throw like the botw throw
// weapons"). Included by sora_totk_kbthrow.h's users through sora_totk.c, after it. Game thread only.
//
// LoK's way, unchanged: while the throw is aimed without a lock target (sora_totk_kbthrow.h KT_AIM, not locked), each update
// the pad's new six-axis samples (turns a second on the controller's axes, its world axes in dir) -> degrees: left / right
// about the world's up, up / down about the controller's right axis laid level -> MOUSE counts for the exe's own mouse
// camera, so the camera (and the 3D aim that follows it) turns with the pad.
// Tears' calls (s320 kbthrow exe exports, runtime/sora_input.h, looked up with GetProcAddress: an older exe = no gyro aim,
// one log line): sora_totk_six_axis (the exe's six-axis reader, LoK: the HLE of GetSixAxisSensorStates), sora_totk_mouse_deg
// (the camera's degrees a count = 0.08 x TOTK_MOUSE_SENS; LoK: 0.022 x Mouse sensitivity), sora_totk_mouse_add (raw counts as
// an input script's MOUSE line; LoK pushed SDL mouse-motion events in pieces of < 4 counts because BotW's exe flips its button
// pictures on a bigger one: Tears takes the counts directly, no pieces).
// NEEDS: TOTK_MOUSE_SENS > 0 (the mouse camera on; 0 = no gyro aim, logged), a pad with a gyroscope.
// Tears has no separate vertical mouse sensitivity / invert: both axes alike (GUESS: the signs: mouse right = +x, up = -y,
// as LoK; the user's hand list checks them).
// The right stick (LoK kbthrowstick, default 1): an update whose right stick is past TOTK_SORA_KBGYRO_STICKDZ (25) % sends no
// gyro motion (the game's own stick camera turns the aim; that update's samples are used up, no jump on letting go).
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_KBGYRO=1 (default 0 until the user tried it in Tears;
// LoK kbthrowgyro)   _SENS=<%> (100, negative = the other way)   _SENSY=<%> (100)   _STICK=0 (1)   _STICKDZ=<%> (25)   _LOG=0 (1)
#pragma once

typedef struct {   // runtime/input.h MotionState = nn::hid::SixAxisSensorState (LoK KgState), 0x60 bytes
    int64_t delta_ns, sampling;
    float acc[3], gyro[3], angle[3];   // gyro: turns a second, the controller's axes (X right, Y forward, Z up out of its face)
    float dir[3][3];                   // the controller's X, Y, Z axes in a world whose Z is up
    uint32_t attributes, reserved;
} KgState;
_Static_assert(sizeof(KgState) == 0x60, "nn::hid::SixAxisSensorState");

static int g_kg_on = 0, g_kg_sens = 100, g_kg_sensy = 100, g_kg_log = 1, g_kg_stick = 1, g_kg_dead = 25;
static struct {
    bool tried, was, warned;
    int (*read)(KgState *, int);
    void (*add)(int32_t, int32_t);
    float (*deg)(void);
    int64_t last;               // the newest sample already used
    double yaw, pitch, cam0;    // this aim: degrees asked (left + / up +), the camera's heading at its start
    float fx, fy;               // counts not sent yet (under one)
    int frames, sends, samples;
    bool was_stick;
} KG;

static float kg_cam_yaw(void) {
    double eye[3], tg[3];
    if (!sora_totk_camera(eye, tg, NULL)) return 0;
    return atan2f((float)(tg[0] - eye[0]), (float)(tg[2] - eye[2])) * 57.29578f;
}

static void kg_init(void) {
    const char *v;
    if ((v = sora_totk_cfg("TOTK_SORA_KBGYRO")) && *v) g_kg_on = *v != '0';
    if ((v = sora_totk_cfg("TOTK_SORA_KBGYRO_SENS")) && *v) g_kg_sens = atoi(v) < -1000 ? -1000 : atoi(v) > 1000 ? 1000 : atoi(v);
    if ((v = sora_totk_cfg("TOTK_SORA_KBGYRO_SENSY")) && *v) g_kg_sensy = atoi(v) < -1000 ? -1000 : atoi(v) > 1000 ? 1000 : atoi(v);
    if ((v = sora_totk_cfg("TOTK_SORA_KBGYRO_STICK")) && *v) g_kg_stick = *v != '0';
    if ((v = sora_totk_cfg("TOTK_SORA_KBGYRO_STICKDZ")) && *v) g_kg_dead = atoi(v) < 1 ? 1 : atoi(v) > 90 ? 90 : atoi(v);
    if ((v = sora_totk_cfg("TOTK_SORA_KBGYRO_LOG")) && *v) g_kg_log = *v != '0';
    memset(&KG, 0, sizeof KG);
}

// sora_totk_kbthrow.h kbthrow_post / kbthrow_rest. aim: the throw is aimed and follows the camera (no lock target)
static void kg_tick(bool aim) {
    if (!g_kg_on || !aim) {
        if (KG.was) {
            KG.was = false;
            float d = kg_cam_yaw() - (float)KG.cam0;
            d -= 360.0f * floorf((d + 180.0f) / 360.0f);
            if (g_kg_log)
                LOG("[kbgyro] aim over: %d updates, %d samples, asked %.1f deg left / %.1f deg up in %d sends; the camera turned %.1f deg "
                    "(the right stick turns it too)", KG.frames, KG.samples, KG.yaw, KG.pitch, KG.sends, d);
        }
        return;
    }
    if (!KG.tried) {
        KG.tried = true;
        HMODULE exe = GetModuleHandleA(NULL);
        KG.read = (int (*)(KgState *, int))(void *)GetProcAddress(exe, "sora_totk_six_axis");
        KG.add = (void (*)(int32_t, int32_t))(void *)GetProcAddress(exe, "sora_totk_mouse_add");
        KG.deg = (float (*)(void))(void *)GetProcAddress(exe, "sora_totk_mouse_deg");
        LOG("[kbgyro] six-axis reader %s, mouse add %s, mouse deg %s", KG.read ? "found" : "NOT in this exe", KG.add ? "found" : "NOT in this exe",
            KG.deg ? "found" : "NOT in this exe (no gyro aim in this build)");
    }
    if (!KG.read || !KG.add || !KG.deg) return;
    static KgState st[16];
    int n = KG.read(st, 16);
    if (n <= 0 || n > 16) return;
    float per = KG.deg();
    if (!KG.was) {   // the aim's first update: from this sample on
        KG.was = true, KG.last = st[0].sampling;
        KG.yaw = KG.pitch = 0, KG.fx = KG.fy = 0, KG.frames = KG.sends = KG.samples = 0, KG.cam0 = kg_cam_yaw();
        if (!(per > 0) && !KG.warned) KG.warned = true, LOG("[kbgyro] TOTK_MOUSE_SENS is 0: the mouse camera is off, so no gyro aim (set it above 0)");
        if (g_kg_log) LOG("[kbgyro] aim on: sample %lld, %.4f deg a count, gyro sens %d / %d %%", (long long)KG.last, per, g_kg_sens, g_kg_sensy);
        return;
    }
    // the turn since the last update, on the world's axes (LoK, unchanged)
    double yaw = 0, pitch = 0;
    for (int i = 0; i < n && st[i].sampling > KG.last; i++) {
        const KgState *s = &st[i];
        double dt = s->delta_ns > 0 && s->delta_ns < 100000000 ? (double)s->delta_ns / 1e9 : 0.005, w[3];
        for (int j = 0; j < 3; j++) w[j] = s->gyro[0] * s->dir[0][j] + s->gyro[1] * s->dir[1][j] + s->gyro[2] * s->dir[2][j];
        double hx = s->dir[0][0], hy = s->dir[0][1], hl = sqrt(hx * hx + hy * hy);
        yaw += w[2] * 360.0 * dt;
        pitch += (hl > 0.2 ? (w[0] * hx + w[1] * hy) / hl : s->gyro[0]) * 360.0 * dt;
        KG.samples++;
    }
    KG.last = st[0].sampling;
    KG.frames++;
    yaw *= g_kg_sens / 100.0, pitch *= g_kg_sensy / 100.0;
    if (g_kg_stick) {   // (LoK kbthrowstick) the stick pushed: this update is the stick's
        int32_t dz = (int32_t)(32767 * g_kg_dead / 100), rx = g_pad_ok ? g_pad.rx : 0, ry = g_pad_ok ? g_pad.ry : 0;
        bool stick = rx > dz || rx < -dz || ry > dz || ry < -dz;
        if (stick != KG.was_stick && g_kg_log) LOG("[kbgyro] right stick %s", stick ? "pushed: it aims (no gyro motion while it is)" : "let go: the gyro aims again");
        KG.was_stick = stick;
        if (stick) return;
    }
    if ((yaw == 0 && pitch == 0) || !(per > 0)) return;
    KG.yaw += yaw, KG.pitch += pitch;
    // degrees -> counts (mouse right = +x, mouse up = -y; the pad turned left = +yaw, its front up = +pitch); the fraction carries
    KG.fx += (float)(-yaw / per), KG.fy += (float)(-pitch / per);
    int32_t dx = (int32_t)KG.fx, dy = (int32_t)KG.fy;
    KG.fx -= (float)dx, KG.fy -= (float)dy;
    if (dx || dy) KG.add(dx, dy), KG.sends++;
}
