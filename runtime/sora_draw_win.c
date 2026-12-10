// Sora in TotK, milestone-1 step 4: Sora's own draw pass, ported from Sora in BotW's runtime/sora_draw.c
// (D:/SoraBotW/src/sw-a41, s54 actors .. s217 depth). KH2 Sora from the offline bake (sorabake: sora_model.bin = mesh +
// textures, sora_pose.bin = bone matrices per motion frame), skinned on the CPU at the slot and clock the driver DLL
// plays, placed at Link's feet, drawn over the game's picture at present (gfx_present.c present_image, before the
// in-game menu) with a depth buffer of his own and TotK's camera (freecam.c's tap, sora_host_win.c sora_totk_camera).
//
// Kept from sora_draw.c (same formats, same maths): the bake load and checks (bake_load), the pose sample (pose_sample),
// the vertex skin (skin_verts), the draw actors and their game-thread API, the opaque + blended group phases (KH2 group
// attr bit 0), the weapon / alt-blade group choice, the tint. Not ported yet (step 7 and later): BotW's scene depth
// (occlusion, leaf modes, slate box, depth debug views; s321: the water ghost is ported, ghost_passes), the light block (sun, ambient, firelight, flamefront),
// the sun-cascade shadow and Sora's cast shadow, the blob shadow's sora.c floor (stored, not used: s319's drop shadow below
// finds the ground in the scene depth instead),
// the KH2 effects (sora_fx.c), the screen mode (KH2 Game Over), the camera override, drawsync's ring, the perf cuts,
// weapon_at's own-bones form (s320 kbthrow ported the hand-pose form), the tracked bone / grip, the HDR float final image. Every one of those reads Savage Wind internals that
// TotK names differently (vk_scene_depth, vk_sun_cascade, the recorder thread ...).
//
// Differences from BotW, all TotK's: the vertices are skinned relative to the feet and the camera is made relative to
// them in double (BotW s217's reason: world coordinates of thousands of metres); the camera is a look-at pose (eye,
// target as doubles, the vertical view angle) instead of sead's view matrix; the commands go straight into the
// present's command buffer (no recorder thread); the shaders are precompiled (runtime/shaders/sora_body_*.{vert,frag},
// tools/build_shaders.py); on an HDR10 swapchain the body goes into vk_hdr.c's RGBA8 menu image (premultiplied, the
// HUD's white), like BotW's s250 layer.
//
//   TOTK_SORA_DRAW=0               no draw pass
//   TOTK_SORA_MODEL=<path>         default D:/SoraBotW/data/sora_model.bin
//   TOTK_SORA_POSE=<path>          default D:/SoraBotW/data/sora_pose.bin
//   TOTK_SORA_SHOT_AT=<s>,<s>...   (tests) the swapchain picture at these world-clock seconds (frame_step_world_us) ...
//   TOTK_SORA_SHOT_DIR=<dir>       ... into <dir>/sora_<s>s.png (default: next to totk.exe)
//
// Threads: the pose calls run on the game's worker threads (the player update, one at a time: sora_host_win.c's busy
// flag), skin into the actor's local buffer and publish it with the camera under g_lock; the present (any host thread,
// under gfx_present.c's lock) copies the latest one out and draws it.
#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "cfg.h"
#include "host.h"
#include "nvn_api.h"
#include "platform/platform.h"
#include "vk.h"
#include "sora_draw.h"
#include "sora_fx.h"
#include "sora_host.h"
#include "sora_crown.h"
#include "sora_savepic.h"   // (s333 tselfie3) sora_scene_depth_ok
#include "sora_body_vs_spv.h"
#include "sora_body_fs_spv.h"
#include "sora_shadow_mask_vs_spv.h"
#include "sora_shadow_mask_fs_spv.h"
#include "sora_shadow_decal_vs_spv.h"
#include "sora_shadow_decal_fs_spv.h"

#define SORA_API __declspec(dllexport)
#define LOG(...) rt_logf(__VA_ARGS__)

#define DEPTH_FORMAT VK_FORMAT_D32_SFLOAT
#define MAX_TEX 80
#define MAX_GROUPS 160
#define KB_CHAIN_BONES 12
#define WEAPON_BONES_MAX 24  // (s320 kbthrow, BotW s58) sora_draw_actor_weapon_at: the weapon's bones (Sora's Keyblade 12)
#define ATTR_WEAPON 0x100
#define ATTR_ALT(a) ((a) >> 24 & 0xBFu)
#define VB_F 8           // floats per vertex: x y z (relative to the feet) u v + the normal nx ny nz (step 7, for the light)
#define VB_SLOTS 4       // vertex buffers in flight: the present's frame slot (FRAMES 2) mod this
#define GRAVE 16         // GPU objects waiting for the presents that may still use them
#define NEAR_M 0.05f     // GUESS: the camera's own near / far are not read yet (freecam.c +0x134 / +0x138); no scene
#define FAR_M 4000.0f    // depth to match, so only Sora's own depth precision depends on them

typedef struct { uint32_t w, h, off, addr; } MTex;
typedef struct { uint32_t tex, attr, first, n; } MGroup;
typedef struct { uint32_t first, n; float u, v; } MVert;
typedef struct { uint32_t bone; float p[4]; } MInfl;
typedef struct { uint16_t slot, poses; uint32_t off; } PDir;

typedef struct { float floor_y, strength, radius, fade_h, min_scale, min_alpha; bool set; } Shadow;   // stored only

typedef struct {
    uint8_t *model, *pose;
    char *mpath, *ppath;
    uint32_t nbones, ngroups, ntex, nverts, ninfl, nidx, nslots;
    const MTex *tex;
    const MGroup *groups;
    const MVert *verts;
    const MInfl *infl;
    const uint32_t *idx;
    const PDir *dir;
    float *local;                      // nverts x VB_F: the game thread's skin buffer
    uint32_t *weld, nweld;             // (step 7, BotW s121) the vertex -> smooth-normal id table, its count
    float *nacc;                       // nweld x 4: the normal accumulators (game thread)
    int last_slot;
    struct { bool ok; int slot; float clock, face, scale; } skinned;   // what snap.vb / gpu.vb hold (pose skins only)
    float last_clock;
    float tint[4], ghost;
    Shadow sh;
    bool hide_weapon;
    uint8_t gchain[MAX_GROUPS], blade[2];
    int wbase;                         // (s320 kbthrow, BotW s58) the weapon groups' first bone (0 = not looked up, -1 = none)
    struct {                           // (s320 kbthrow, BotW s58) the weapon drawn detached (sora_draw_actor_weapon_at)
        bool on;
        float pos[3], yaw, scale;
        bool own;                          // (s321 partyfx, BotW s58) bones given (sora_draw_actor_weapon_at_bones)
        float bones[WEAPON_BONES_MAX * 12];
    } wat;
    struct {                           // g_lock: the latest published frame
        bool valid, fresh;             // fresh: vb is newer than gpu.vb (swapped, not copied)
        float *vb;
        double feet[3];
        float tint[4];
        bool hide_weapon;
        uint8_t blade[2];
        float ghost;                   // (s321 ghost) the alpha of its parts the scene hides (0 = none), as BotW s48
    } snap;
    struct {                           // the render thread's
        bool init, failed;
        VkImage tex[MAX_TEX];
        VmaAllocation tex_mem[MAX_TEX];
        VkImageView view[MAX_TEX];
        VkDescriptorSet set[MAX_TEX];
        VkBuffer ib;
        VmaAllocation ib_mem;
        float *vb;                     // the last snap taken (its buffer swapped with snap.vb)
        double feet[3];
        float tint[4];
        bool hide_weapon, valid;
        uint8_t blade[2];
        bool shadow;                   // (s321 e1) the driver gave it a drop shadow (sora_draw_actor_shadow strength > 0)
        float ghost;                   // (s321 ghost) snap.ghost of the frame drawn
    } gpu;
} DrawActor;

static DrawActor g_act[SORA_DRAW_ACTORS] = {[0] = {.last_slot = -1}};
static int g_nact;      // loaded actors (g_lock for the render thread)
static int g_state;     // Sora's bake: 0 not loaded, 1 ready, -1 off / failed
static int g_body;
static PlatMutex g_lock = PLAT_MUTEX_INIT;
static struct { bool ok; double eye[3], target[3]; float fovy; } g_cam;   // g_lock: the camera of the last publish
// (s321 menus) LoK's screen mode (Sora in BotW sora_draw_screen / sora_draw_screen_mask, used by sora_invsora.h): the body is
// posed under a camera of the driver's own instead of TotK's (eye / target / fovy, same meaning as TotK's: the feet given to
// sora_draw_actor_pose sit in that camera's space), with no scene depth and no drop shadow (the menu's picture is not the
// world), and not drawn inside the mask rectangle (fractions of the game picture, x0 y0 x1 y1; empty = none: LoK islayer,
// Sora seems to stand behind the description panel). on 0 = TotK's camera again. g_lock.
static struct { int on; double eye[3], target[3]; float fovy, mask[4]; } g_scr;
static volatile uint64_t g_pub_ns;   // plat_now_ns() of the last publish: none for STALE_NS = no draw (loading, pause)
#define STALE_NS 250000000ull
static uint64_t g_skin_ns, g_skins;   // g_lock: CPU time of the skins (+ the publish), for the proof line

// ---- why the body is not drawn (sora_draw.c's kairi-diag, trimmed)
static char g_dg_why[200];
static volatile LONG g_dg_has;
static const char *volatile g_dg_skip = "";
static volatile uint64_t g_dg_drawn;
// (s328 savepic2, review328b L3) 1 on the present thread while it draws into TotK's save picture (sora_draw_thumb_vk):
// a failure there is the picture's alone, so it latches no diag here (and no G.failed: pipes_for, body_pass)
static _Thread_local int t_thumb;
// (s333 tselfie3) 1 while sora_draw_campic_vk draws a camera picture: body_pass may take the last pose's scene depth;
// t_scene_on = whether the last body_pass on this thread tested against the scene depth
// (s334 tphoto) t_scene_shape = it did not because the camera picture is not the scene's shape (sora_campic_shape_ok)
static _Thread_local int t_campic, t_scene_on, t_scene_shape;
// (s334 tphoto2) 1 while sora_draw_preview_vk draws the camera's "Save to album?" capture (VkFormat 64): its pipeline
// failure latches only G.preview_off (review334d R6), and t_pv_lin = 1 writes linear values (TOTK_SORA_PHOTO_PREVIEW_COLOR=2)
static _Thread_local int t_preview, t_pv_lin;
static void dg_latch(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void dg_latch(const char *fmt, ...) {
    if (g_dg_has && !t_thumb) return;
    char t[sizeof g_dg_why];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(t, sizeof t, fmt, ap);
    va_end(ap);
    if (t_thumb) {
        static unsigned said;
        if (said++ < 4) LOG("[sora-draw] save picture only: %s (no Sora in that picture; his normal draw goes on)\n", t);
        return;
    }
    if (InterlockedCompareExchange(&g_dg_has, 2, 0) != 0) return;
    memcpy(g_dg_why, t, strlen(t) + 1);
    MemoryBarrier();
    InterlockedExchange(&g_dg_has, 1);
    LOG("[sora-draw] body draw: %s\n", t);
}
SORA_API int sora_draw_diag(char *why, int cap, uint64_t *drawn_frame) {
    if (drawn_frame) *drawn_frame = g_dg_drawn;
    int has = g_dg_has == 1;
    const char *t = has ? g_dg_why : g_dg_skip;
    if (why && cap > 0) snprintf(why, (size_t)cap, "%s", t ? t : "");
    return has;
}

// ---- the bake (game thread): sora_draw.c read_all / bake_load / pose_slot / ready, unchanged but for the log
// (s321 zipfix, LoK 1f161c4a "retry the bake read") why the last read_all failed: g_rd_gone = the file does not exist (else
// it exists but could not be read: antivirus / OneDrive lock, no memory, short read), g_rd_note = errno / GetLastError
// for the log. ready() retries Sora's bake read every ~2 s for ~20 s before the D1 latch (TOTK_SORA_DRAW_RETRY, default 1;
// 0 = one try, as before); a bad file (wrong type / damaged / mismatch) is final at once.
static bool g_rd_gone;
static char g_rd_note[160];
static int g_bake_retry = -1;    // TOTK_SORA_DRAW_RETRY (read once by ready)
static bool g_bake_ioerr;        // the last Sora bake failure was a read failure (retried), not a bad file
static bool g_bake_more;         // ready(): this try is not the last one (no D1 latch on a read failure)
static uint8_t *read_all(const char *path, long *n) {
    g_rd_gone = false, g_rd_note[0] = 0;
    errno = 0;
    FILE *f = fopen(path, "rb");
    if (!f) {
        int e = errno;
        g_rd_gone = e == ENOENT;
        snprintf(g_rd_note, sizeof g_rd_note, "fopen failed: errno %d (%s), GetLastError %lu", e, strerror(e), (unsigned long)GetLastError());
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    *n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *b = *n > 32 ? malloc((size_t)*n) : NULL;
    if (!b) snprintf(g_rd_note, sizeof g_rd_note, *n > 32 ? "malloc of %ld bytes failed" : "file is only %ld bytes", *n);
    else if (fread(b, 1, (size_t)*n, f) != (size_t)*n)
        snprintf(g_rd_note, sizeof g_rd_note, "read failed after open: errno %d (%s)", errno, strerror(errno)), free(b), b = NULL;
    fclose(f);
    return b;
}

// (step 7) Sora in BotW's s121 light, unchanged: KH2 splits a vertex where its uv / group changes, so face normals summed
// per vertex would show the seams. Two vertices with the same influence list always skin to the same spot: they share a
// weld id and get one smooth normal. Game thread, at load.
static uint64_t infl_hash(const DrawActor *a, const MVert *mv) {
    uint64_t h = 1469598103934665603ull ^ mv->n;
    for (uint32_t k = mv->first; k < mv->first + mv->n && k < a->ninfl; k++) {
        const uint32_t *w = (const uint32_t *)&a->infl[k];
        for (int j = 0; j < 5; j++) h = (h ^ w[j]) * 1099511628211ull;
    }
    return h;
}
static bool infl_same(const DrawActor *a, const MVert *x, const MVert *y) {
    if (x->n != y->n) return false;
    if (x->first + x->n > a->ninfl || y->first + y->n > a->ninfl) return x->first == y->first;
    return !memcmp(&a->infl[x->first], &a->infl[y->first], x->n * sizeof(MInfl));
}
static bool weld_build(DrawActor *a) {
    uint32_t cap = 1;
    while (cap < a->nverts * 2u) cap <<= 1;
    uint32_t *slot = calloc(cap, sizeof(uint32_t));   // vertex index + 1 of the slot's first vertex (0 = empty)
    a->weld = malloc(a->nverts * sizeof(uint32_t));
    if (!slot || !a->weld) { free(slot); return false; }
    uint32_t nw = 0;
    for (uint32_t v = 0; v < a->nverts; v++) {
        uint32_t i = (uint32_t)infl_hash(a, &a->verts[v]) & (cap - 1);
        for (;; i = (i + 1) & (cap - 1)) {
            if (!slot[i]) { slot[i] = v + 1, a->weld[v] = nw++; break; }
            uint32_t o = slot[i] - 1;
            if (infl_same(a, &a->verts[o], &a->verts[v])) { a->weld[v] = a->weld[o]; break; }
        }
    }
    free(slot);
    a->nweld = nw;
    a->nacc = calloc((size_t)nw * 4, sizeof(float));   // x y z sum + the sum of the face normals' lengths
    if (!a->nacc) return false;
    LOG("[sora-draw] light: %u verts welded to %u normals\n", a->nverts, nw);
    return true;
}
// Per skin: area-weighted face normals summed per weld id, normalized, written to each vertex (buf[v * VB_F + 5..7]).
// The sign follows the bake's winding (unknown): the fragment shader turns each normal toward the camera's side of its
// triangle. A sum much shorter than its parts (faces that cancel: two-sided cards) = normal 0, lit by its triangle's
// own facing in the shader (BotW s126 lflat). Threshold 0.15 GUESS (BotW's).
static void skin_normals(DrawActor *a, float *buf) {
    if (!a->weld || !a->nacc) return;
    memset(a->nacc, 0, (size_t)a->nweld * 4 * sizeof(float));
    for (uint32_t k = 0; k + 2 < a->nidx; k += 3) {
        uint32_t i0 = a->idx[k], i1 = a->idx[k + 1], i2 = a->idx[k + 2];
        if (i0 >= a->nverts || i1 >= a->nverts || i2 >= a->nverts) continue;
        const float *p0 = buf + i0 * VB_F, *p1 = buf + i1 * VB_F, *p2 = buf + i2 * VB_F;
        float e1[3] = {p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]}, e2[3] = {p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2]};
        float n[3] = {e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
        float *w0 = a->nacc + a->weld[i0] * 4, *w1 = a->nacc + a->weld[i1] * 4, *w2 = a->nacc + a->weld[i2] * 4;
        const float nl = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
        for (int j = 0; j < 3; j++) w0[j] += n[j], w1[j] += n[j], w2[j] += n[j];
        w0[3] += nl, w1[3] += nl, w2[3] += nl;
    }
    for (uint32_t v = 0; v < a->nverts; v++) {
        const float *n = a->nacc + a->weld[v] * 4;
        float l = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]), *o = buf + v * VB_F + 5;
        if (l > 1e-12f && l > 0.15f * n[3]) o[0] = n[0] / l, o[1] = n[1] / l, o[2] = n[2] / l;
        else o[0] = o[1] = o[2] = 0;
    }
}

static bool bake_load(DrawActor *a, int id, const char *mp, const char *pp) {
    long nm = 0, np = 0;
    const char *why = NULL;
    static char rbuf[240];   // (s321 zipfix: LoK's read-failure words for the D1 latch)
    a->model = read_all(mp, &nm);
    bool mgone = g_rd_gone;
    char mnote[160];
    memcpy(mnote, g_rd_note, sizeof mnote);
    a->pose = read_all(pp, &np);
    if (!id && g_bake_retry > 0) {
        g_bake_ioerr = !a->model || !a->pose;
        if (!a->model) snprintf(rbuf, sizeof rbuf, mgone ? "sora_model.bin is missing" : "sora_model.bin exists but could not be read (%s)", mnote);
        else if (!a->pose) snprintf(rbuf, sizeof rbuf, g_rd_gone ? "sora_pose.bin is missing" : "sora_pose.bin exists but could not be read (%s)", g_rd_note);
        if (g_bake_ioerr) LOG("[sora-draw] bake read: %s%s\n", rbuf, g_bake_more ? " (trying again in 2 s)" : "");
    }
    if (!a->model || !a->pose || memcmp(a->model, "SKRG", 4) || memcmp(a->pose, "SKRP", 4)) {
        LOG("[sora-draw] no draw bake (%s %s, %s %s): %s not drawn\n", mp, a->model ? "ok" : "missing", pp,
            a->pose ? "ok" : "missing", id ? "actor" : "Sora");
        why = !id && g_bake_retry > 0 && g_bake_ioerr ? rbuf : "missing or not a bake";
        goto fail;
    }
    const uint32_t *h = (const uint32_t *)a->model;
    a->nbones = h[2], a->ngroups = h[3], a->ntex = h[4], a->nverts = h[5], a->ninfl = h[6], a->nidx = h[7];
    size_t t = 32, gr = t + 16 * (size_t)a->ntex, v = gr + 16 * (size_t)a->ngroups, in = v + 16 * (size_t)a->nverts,
           ix = in + 20 * (size_t)a->ninfl;
    if (a->ntex > MAX_TEX || a->ngroups > MAX_GROUPS || !a->nverts || ix + 4 * (size_t)a->nidx > (size_t)nm) {
        why = "bad model";
        goto fail;
    }
    a->tex = (const MTex *)(a->model + t), a->groups = (const MGroup *)(a->model + gr);
    a->verts = (const MVert *)(a->model + v), a->infl = (const MInfl *)(a->model + in), a->idx = (const uint32_t *)(a->model + ix);
    {   // (BotW s85) each weapon group's chain, by its lowest bone: a second chain = the last KB_CHAIN_BONES bones
        uint32_t lo0 = UINT32_MAX, glo[MAX_GROUPS];
        for (uint32_t g = 0; g < a->ngroups; g++) {
            glo[g] = UINT32_MAX;
            const MGroup *grp = &a->groups[g];
            for (uint32_t k = grp->first; (grp->attr & ATTR_WEAPON) && k < grp->first + grp->n && k < a->nidx; k++) {
                const MVert *mv = a->idx[k] < a->nverts ? &a->verts[a->idx[k]] : NULL;
                if (mv && mv->n && mv->first < a->ninfl && a->infl[mv->first].bone < glo[g]) glo[g] = a->infl[mv->first].bone;
            }
            if (glo[g] < lo0) lo0 = glo[g];
        }
        uint32_t b1 = a->nbones >= KB_CHAIN_BONES ? a->nbones - KB_CHAIN_BONES : 0;
        for (uint32_t g = 0; g < a->ngroups; g++) a->gchain[g] = b1 > lo0 && glo[g] != UINT32_MAX && glo[g] >= b1;
    }
    for (uint32_t i = 0; i < a->ntex; i++)
        if ((size_t)a->tex[i].off + (size_t)a->tex[i].w * a->tex[i].h * 4 > (size_t)nm) { why = "texture past the end"; goto fail; }
    const uint32_t *ph = (const uint32_t *)a->pose;
    a->nslots = ph[2];
    if (ph[3] != a->nbones) { why = "pose bake bone count differs from the model's"; goto fail; }
    if (16 + 8 * (size_t)a->nslots > (size_t)np) { why = "bad pose directory"; goto fail; }
    a->dir = (const PDir *)(a->pose + 16);
    for (uint32_t i = 0; i < a->nslots; i++)
        if ((size_t)a->dir[i].off + (size_t)a->dir[i].poses * a->nbones * 48 > (size_t)np) { why = "pose slot past the end"; goto fail; }
    a->local = calloc(a->nverts, VB_F * sizeof(float));
    a->snap.vb = calloc(a->nverts, VB_F * sizeof(float));
    a->gpu.vb = calloc(a->nverts, VB_F * sizeof(float));
    if (!a->local || !a->snap.vb || !a->gpu.vb) { why = "out of memory"; goto fail; }
    if (!weld_build(a)) {   // (no normals: drawn with the flat normal of each triangle)
        free(a->weld), free(a->nacc), a->weld = NULL, a->nacc = NULL;
        LOG("[sora-draw] light: no weld table (out of memory): flat normals\n");
    }
    a->mpath = _strdup(mp), a->ppath = _strdup(pp);
    LOG("[sora-draw] model %s (actor %d): %u bones, %u groups, %u verts, %u tris, %u textures; poses %s: %u slots\n", mp,
        id, a->nbones, a->ngroups, a->nverts, a->nidx / 3, a->ntex, pp, a->nslots);
    return true;
fail:
    if (why) LOG("[sora-draw] %s: %s (actor %d not drawn)\n", mp, why, id);
    if (!id && !(g_bake_more && g_bake_ioerr)) dg_latch("D1 Sora's model data (%s / %s): %s", mp, pp, why ? why : "?");
    free(a->model), free(a->pose), free(a->local), free(a->snap.vb), free(a->gpu.vb), free(a->weld), free(a->nacc);
    a->model = a->pose = NULL, a->local = a->snap.vb = a->gpu.vb = NULL, a->weld = NULL, a->nacc = NULL;
    a->nbones = a->ngroups = a->ntex = a->nverts = a->ninfl = a->nidx = a->nslots = 0;
    return false;
}

static const PDir *pose_slot(const DrawActor *a, int slot) {
    for (uint32_t i = 0; i < a->nslots; i++)
        if (a->dir[i].slot == slot && a->dir[i].poses) return &a->dir[i];
    return NULL;
}

static bool ready(void) {
    if (!g_state) {
        const char *e = cfg_get("TOTK_SORA_DRAW");
        if (e && *e && !atoi(e)) {
            LOG("[sora-draw] off (TOTK_SORA_DRAW=0)\n");
            dg_latch("D0 drawing is switched off (TOTK_SORA_DRAW=0)");
            g_state = -1;
            return false;
        }
        const char *mp = cfg_get("TOTK_SORA_MODEL"), *pp = cfg_get("TOTK_SORA_POSE");
        if (!mp || !*mp) mp = "D:/SoraBotW/data/sora_model.bin";
        if (!pp || !*pp) pp = "D:/SoraBotW/data/sora_pose.bin";
        if (g_bake_retry < 0) {   // (s321 zipfix: LoK 1f161c4a, a read failure is retried every ~2 s for ~20 s)
            const char *r = cfg_get("TOTK_SORA_DRAW_RETRY");
            g_bake_retry = !(r && *r == '0');
            LOG("[sora-draw] bake read retry %s (TOTK_SORA_DRAW_RETRY, default 1)\n",
                g_bake_retry ? "on: a file that cannot be read is tried again for 20 s" : "OFF: one try");
        }
        if (!g_bake_retry) {
            g_state = bake_load(&g_act[0], 0, mp, pp) ? 1 : -1;
        } else {
            static uint64_t first, next;
            uint64_t now = GetTickCount64();
            if (!first) first = now;
            if (now < next) return false;
            g_bake_more = now - first < 20000;
            if (bake_load(&g_act[0], 0, mp, pp)) g_state = 1;
            else if (g_bake_ioerr && g_bake_more) { next = now + 2000; return false; }
            else g_state = -1;
            if (g_state == 1 && now > first) LOG("[sora-draw] bake read: ok after %.1f s of retries\n", (now - first) / 1000.0);
            g_bake_more = false;
        }
        if (g_state == 1) {
            plat_mutex_lock(&g_lock);
            g_nact = 1;
            plat_mutex_unlock(&g_lock);
        }
    }
    return g_state == 1;
}
static DrawActor *actor(int id) { return ready() && id >= 0 && id < g_nact ? &g_act[id] : NULL; }
// (s321 zipfix) Sora's bake state for the driver: 1 ready, -1 off / failed, 0 a read failure is still being retried
// (TOTK_SORA_DRAW_RETRY): the driver waits with its start-up (its motion / form / party loads ask for the bake) until it is
// 1 or -1. Each call is one ready() try at most (ready() itself paces the retries). Game thread.
SORA_API int sora_draw_state(void) {
    ready();
    return g_state;
}
static DrawActor *actor_set(int id) { return id == 0 ? &g_act[0] : id > 0 && id < g_nact ? &g_act[id] : NULL; }

// ---- the game-thread API
SORA_API int sora_draw_actor_capacity(void) { return SORA_DRAW_ACTORS; }
SORA_API int sora_draw_body(void) { return g_body; }

SORA_API void sora_draw_actor_off(int id) {
    DrawActor *a = g_state == 1 ? actor_set(id) : NULL;
    if (!a || !a->snap.vb) return;
    plat_mutex_lock(&g_lock);
    a->snap.valid = false;
    plat_mutex_unlock(&g_lock);
}
SORA_API void sora_draw_off(void) {
    if (g_state != 1) return;
    plat_mutex_lock(&g_lock);
    for (int i = 0; i < g_nact; i++) g_act[i].snap.valid = false;
    g_scr.on = 0;   // (s321 menus: no screen mode left over from a driver that went)
    plat_mutex_unlock(&g_lock);
}
// (s321 menus) screen mode on / off (g_scr above). eye / target in metres, fovy rad (0.01 .. 3). Game thread / paused tick.
SORA_API void sora_draw_screen(int on, const double eye[3], const double target[3], float fovy) {
    on = on && eye && target && fovy > 0.01f && fovy < 3.0f;
    plat_mutex_lock(&g_lock);
    int was = g_scr.on;
    g_scr.on = on;
    if (on) memcpy(g_scr.eye, eye, sizeof g_scr.eye), memcpy(g_scr.target, target, sizeof g_scr.target), g_scr.fovy = fovy;
    else g_scr.mask[0] = g_scr.mask[1] = g_scr.mask[2] = g_scr.mask[3] = 0;   // (LoK: screen(false) clears the mask)
    plat_mutex_unlock(&g_lock);
    if (on != was) LOG("[sora-draw] screen mode %s\n", on ? "on: the driver's own camera, no scene depth, no drop shadow" : "off: TotK's camera");
}
// (s321 menus) the rectangle Sora is not drawn in while screen mode is on (fractions of the game picture); x1 <= x0 = none
SORA_API void sora_draw_screen_mask(float x0, float y0, float x1, float y1) {
    plat_mutex_lock(&g_lock);
    g_scr.mask[0] = x0, g_scr.mask[1] = y0, g_scr.mask[2] = x1, g_scr.mask[3] = y1;
    plat_mutex_unlock(&g_lock);
}

SORA_API void sora_draw_set_body(int id) {
    DrawActor *to = actor_set(id), *from = actor_set(g_body);
    if (id == g_body) return;
    if (!to || !from) { LOG("[sora-draw] body: actor %d not loaded (stays %d)\n", id, g_body); return; }
    to->sh = from->sh, to->ghost = from->ghost, to->hide_weapon = from->hide_weapon;
    to->blade[0] = from->blade[0], to->blade[1] = from->blade[1];
    memcpy(to->tint, from->tint, sizeof to->tint);
    sora_draw_actor_off(g_body);
    LOG("[sora-draw] body: actor %d -> %d (%u bones)\n", g_body, id, to->nbones);
    g_body = id;
}

SORA_API int sora_draw_actor_load(const char *model_path, const char *pose_path) {
    if (!ready() || !model_path || !pose_path || !*model_path || !*pose_path) return -1;
    for (int i = 0; i < g_nact; i++)
        if (g_act[i].mpath && !strcmp(g_act[i].mpath, model_path) && !strcmp(g_act[i].ppath, pose_path)) return i;
    if (g_nact >= SORA_DRAW_ACTORS) {
        LOG("[sora-draw] %s: all %d draw actors in use\n", model_path, SORA_DRAW_ACTORS);
        return -1;
    }
    int id = g_nact;
    DrawActor *a = &g_act[id];
    memset(a, 0, sizeof *a);
    a->last_slot = -1;
    if (!bake_load(a, id, model_path, pose_path)) return -1;
    plat_mutex_lock(&g_lock);
    g_nact = id + 1;
    plat_mutex_unlock(&g_lock);
    return id;
}

static void pose_sample(const DrawActor *a, const PDir *d, float clock, const float **m0, const float **m1, float *u) {
    if (!(clock >= 0)) clock = 0;
    float maxf = (float)(d->poses - 1);
    if (clock > maxf) clock = maxf;
    int f0 = (int)clock, f1 = f0 + 1 < d->poses ? f0 + 1 : f0;
    *u = clock - (float)f0;
    *m0 = (const float *)(a->pose + d->off + (size_t)f0 * a->nbones * 48);
    *m1 = (const float *)(a->pose + d->off + (size_t)f1 * a->nbones * 48);
}

// (s320 kbthrow, BotW s58 sora_draw.c) 4x3 row-vector affine matrices (the bake's layout: rows r0 r1 r2 = the 3x3, r3 = the
// translation): out = a then b (v' = (v a) b), and the inverse of an invertible one (the identity for a singular one).
static void mtx43_mul(const float a[12], const float b[12], float out[12]) {
    for (int r = 0; r < 4; r++)
        for (int j = 0; j < 3; j++)
            out[r * 3 + j] = a[r * 3] * b[j] + a[r * 3 + 1] * b[3 + j] + a[r * 3 + 2] * b[6 + j] + (r == 3 ? b[9 + j] : 0);
}
static void mtx43_inv(const float m[12], float out[12]) {
    float d = m[0] * (m[4] * m[8] - m[5] * m[7]) - m[1] * (m[3] * m[8] - m[5] * m[6]) + m[2] * (m[3] * m[7] - m[4] * m[6]);
    if (!(fabsf(d) > 1e-12f)) {
        memset(out, 0, 12 * sizeof(float));
        out[0] = out[4] = out[8] = 1;
        return;
    }
    float id = 1 / d;
    out[0] = (m[4] * m[8] - m[5] * m[7]) * id, out[1] = (m[2] * m[7] - m[1] * m[8]) * id, out[2] = (m[1] * m[5] - m[2] * m[4]) * id;
    out[3] = (m[5] * m[6] - m[3] * m[8]) * id, out[4] = (m[0] * m[8] - m[2] * m[6]) * id, out[5] = (m[2] * m[3] - m[0] * m[5]) * id;
    out[6] = (m[3] * m[7] - m[4] * m[6]) * id, out[7] = (m[1] * m[6] - m[0] * m[7]) * id, out[8] = (m[0] * m[4] - m[1] * m[3]) * id;
    for (int j = 0; j < 3; j++) out[9 + j] = -(m[9] * out[j] + m[10] * out[3 + j] + m[11] * out[6 + j]);
}

// (s320 kbthrow, BotW s58 sora_draw.c weapon_base) The weapon groups' first bone: the lowest first-influence bone of their
// vertices, checked so no body vertex sits on it or above (the bake hangs the weapon's bones last: Sora 228..); -1 when
// there is none or a body vertex shares them.
static int weapon_base(const DrawActor *a) {
    uint32_t lo = UINT32_MAX;
    for (uint32_t g = 0; g < a->ngroups; g++) {
        const MGroup *gr = &a->groups[g];
        if (!(gr->attr & ATTR_WEAPON)) continue;
        for (uint32_t k = gr->first; k < gr->first + gr->n && k < a->nidx; k++) {
            const MVert *mv = a->idx[k] < a->nverts ? &a->verts[a->idx[k]] : NULL;
            if (mv && mv->n && mv->first < a->ninfl && a->infl[mv->first].bone < lo) lo = a->infl[mv->first].bone;
        }
    }
    if (lo == UINT32_MAX || lo == 0 || lo >= a->nbones) return -1;
    for (uint32_t g = 0; g < a->ngroups; g++) {   // (a body vertex on the weapon's bones would fly with it)
        const MGroup *gr = &a->groups[g];
        if (gr->attr & ATTR_WEAPON) continue;
        for (uint32_t k = gr->first; k < gr->first + gr->n && k < a->nidx; k++) {
            const MVert *mv = a->idx[k] < a->nverts ? &a->verts[a->idx[k]] : NULL;
            if (mv && mv->n && mv->first < a->ninfl && a->infl[mv->first].bone >= lo) return -1;
        }
    }
    return (int)lo;
}

// The vertex skin of sora_draw.c skin_verts (the old, unblended-bones path): bones m0 + (m1 - m0) * u, the bake's
// row-vector layout, KH model space (+x left, +y up, +z forward, cm) -> RotY(face) * scale, RELATIVE to the feet.
// (s320 kbthrow, BotW s58 sora_draw.c skin_publish + skin_verts) wm != NULL: a detached weapon. Its vertices (first
// influence on a bone >= wbase) are skinned with wm (the hand pose made relative to the first weapon bone, rigid) and
// placed at wat.pos (world) turned by wat.yaw, relative to the feet <lp> like the rest.
static void skin_verts(const DrawActor *a, const float *m0, const float *m1, float u, float c, float s, float scale,
                       const float *wm, const float lp[3]) {
    const float ws = sinf(a->wat.yaw), wc = cosf(a->wat.yaw);
    for (uint32_t v = 0; v < a->nverts; v++) {
        float q[3] = {0, 0, 0};
        const MVert *mv = &a->verts[v];
        if (wm && mv->n && mv->first < a->ninfl && a->infl[mv->first].bone >= (uint32_t)a->wbase) {
            for (uint32_t k = mv->first; k < mv->first + mv->n && k < a->ninfl; k++) {
                const MInfl *in = &a->infl[k];
                if (in->bone < (uint32_t)a->wbase || in->bone >= a->nbones) continue;
                const float *mw = wm + (in->bone - (uint32_t)a->wbase) * 12;
                for (int r = 0; r < 4; r++)
                    for (int j = 0; j < 3; j++) q[j] += in->p[r] * mw[r * 3 + j];
            }
            float *o = a->local + v * VB_F, sc = a->wat.scale;
            o[0] = a->wat.pos[0] - lp[0] + (wc * q[0] + ws * q[2]) * sc;
            o[1] = a->wat.pos[1] - lp[1] + q[1] * sc;
            o[2] = a->wat.pos[2] - lp[2] + (-ws * q[0] + wc * q[2]) * sc;
            o[3] = mv->u, o[4] = mv->v;
            continue;
        }
        for (uint32_t k = mv->first; k < mv->first + mv->n && k < a->ninfl; k++) {
            const MInfl *in = &a->infl[k];
            if (in->bone >= a->nbones) continue;
            const float *ma = m0 + in->bone * 12, *mb = m1 + in->bone * 12;
            for (int r = 0; r < 4; r++)
                for (int j = 0; j < 3; j++) q[j] += in->p[r] * (ma[r * 3 + j] + (mb[r * 3 + j] - ma[r * 3 + j]) * u);
        }
        float *o = a->local + v * VB_F;
        o[0] = (c * q[0] + s * q[2]) * scale;
        o[1] = q[1] * scale;
        o[2] = (-s * q[0] + c * q[2]) * scale;
        o[3] = mv->u, o[4] = mv->v;
    }
}

// (s321 gear2, LoK sora_draw.c g_grip / sora_draw_grip_world, made general for runtime/sora_attach_win.c) The body's posed
// bones of the last publish (model space, the bake's rows), copied only while an attach slot wants them (sora_draw_bones_want;
// off = nothing copied, as before). Seqlock: the attach hook reads them on TotK's worker threads.
#define BW_MAX 512
#define GRIP_BONE_OF(nb) ((nb) == 241u ? 229u : 228u)   // (LoK s137: Roxas' 241-bone bake 229, Sora's 228)
static struct { volatile uint32_t seq; uint32_t nb; float b[BW_MAX * 12], feet[3], face, scale, vel[3]; uint64_t ns; } g_bw;
static volatile int g_bw_want;
void sora_draw_bones_want(int on) { g_bw_want = on; }
static void bw_publish(const DrawActor *a, const float *m0, const float *m1, float u, const float lp[3], float face, float scale) {
    if (!g_bw_want || a != &g_act[g_body] || !a->nbones || a->nbones > BW_MAX) return;
    // (LoK s129) Sora's feet velocity (m/s, smoothed), for the attach lead (linkpos_weapon_lead)
    static float prev[3], vel[3];
    static uint64_t pt;
    uint64_t now = plat_now_ns();
    double dt = pt ? (double)(now - pt) / 1e9 : 0;
    if (pt && dt > 0.004) {
        float d[3] = {lp[0] - prev[0], lp[1] - prev[1], lp[2] - prev[2]};
        bool ok = dt < 0.25 && d[0] * d[0] + d[1] * d[1] + d[2] * d[2] < 4.0f;   // (a warp / load: no lead)
        for (int i = 0; i < 3; i++) vel[i] = ok ? 0.5f * vel[i] + 0.5f * d[i] / (float)dt : 0;
    }
    if (!pt || dt > 0.004) prev[0] = lp[0], prev[1] = lp[1], prev[2] = lp[2], pt = now;
    g_bw.seq++;
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    const uint32_t n = a->nbones * 12;
    for (uint32_t j = 0; j < n; j++) g_bw.b[j] = m0[j] + (m1[j] - m0[j]) * u;
    g_bw.nb = a->nbones, g_bw.face = face, g_bw.scale = scale, g_bw.ns = now;
    memcpy(g_bw.feet, lp, sizeof g_bw.feet), memcpy(g_bw.vel, vel, sizeof vel);
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    g_bw.seq++;
}
// Bone <bone> (-1 = the grip, GRIP_BONE_OF) of the body in the world as LoK's grip publish: column r of out (row-major 3x4)
// = the bake's row r turned by RotY(face), unit length (the KH cm scale taken out); column 3 = feet + RotY(face) x row 3 x
// scale. vel = the feet velocity (m/s). 0 = no fresh publish (none within 100 ms) or no such bone. Any thread.
float sora_draw_bone_face(void) { return g_bw.face; }   // (s321 menus: sora_attach_win.c SORA_ATTACH_POS)
int sora_draw_bone_world(int bone, float out[12], float vel[3]) {
    for (int n = 0; n < 8; n++) {
        uint32_t q0 = g_bw.seq;
        __atomic_thread_fence(__ATOMIC_SEQ_CST);
        uint32_t nb = g_bw.nb, k = bone < 0 ? GRIP_BONE_OF(nb) : (uint32_t)bone;
        if (!nb || k >= nb || nb > BW_MAX) return 0;
        float b[12], ft[3], v[3], face = g_bw.face, scale = g_bw.scale;
        uint64_t ns = g_bw.ns;
        memcpy(b, g_bw.b + k * 12, sizeof b), memcpy(ft, g_bw.feet, sizeof ft), memcpy(v, g_bw.vel, sizeof v);
        __atomic_thread_fence(__ATOMIC_SEQ_CST);
        if ((q0 & 1) || q0 != g_bw.seq) continue;
        if (!q0 || plat_now_ns() - ns > 100000000ull) return 0;
        float s = sinf(face), c = cosf(face);
        for (int r = 0; r < 3; r++) {
            float x = b[r * 3], y = b[r * 3 + 1], z = b[r * 3 + 2];
            float wx = c * x + s * z, wy = y, wz = -s * x + c * z, l = sqrtf(wx * wx + wy * wy + wz * wz);
            if (l < 1e-6f) l = 1, wx = (r == 0), wy = (r == 1), wz = (r == 2);
            out[0 * 4 + r] = wx / l, out[1 * 4 + r] = wy / l, out[2 * 4 + r] = wz / l;
        }
        out[3] = ft[0] + (c * b[9] + s * b[11]) * scale, out[7] = ft[1] + b[10] * scale, out[11] = ft[2] + (-s * b[9] + c * b[11]) * scale;
        if (vel) memcpy(vel, v, sizeof v);
        return 1;
    }
    return 0;
}

// key_slot >= 0: a baked pose (slot, clock): skinned again only when the slot, face or scale changed or the clock moved by
// a whole KH frame (the bake's own 60 poses a second; the player update runs at the frame rate, ~200 a second here, and
// one skin costs ~0.3 ms of the game thread). The feet and the camera are new every call. key_slot < 0: always skinned.
static bool skin_publish(DrawActor *a, const float *m0, const float *m1, float u, const float feet[3], float face, float scale,
                         int key_slot, float key_clock) {
    float lp[3];
    double eye[3], target[3];
    float fovy = 0;
    if (feet) lp[0] = feet[0], lp[1] = feet[1], lp[2] = feet[2];
    else if (!sora_totk_link_pos(lp)) {
        g_dg_skip = "DC Link's position was not found (the body has nowhere to stand)";
        sora_draw_actor_off((int)(a - g_act));
        return false;
    }
    const int scr = g_scr.on;   // (s321 menus: screen mode's camera; set on this thread)
    if (scr) memcpy(eye, g_scr.eye, sizeof eye), memcpy(target, g_scr.target, sizeof target), fovy = g_scr.fovy;
    if ((!scr && !sora_totk_camera(eye, target, &fovy)) || !(fovy > 0.01f && fovy < 3.0f) ||
        !(lp[0] == lp[0] && lp[1] == lp[1] && lp[2] == lp[2])) {
        g_dg_skip = "DD TotK's camera was not seen (set freecam: TOTK_FREECAM_PATCH=1)";
        sora_draw_actor_off((int)(a - g_act));
        return false;
    }
    if (!scr) bw_publish(a, m0, m1, u, lp, face, scale);   // (s321 gear2: the body's bones for the attach bridge; off = returns at once)
                                                          // (s321 menus: not in screen mode: those bones are not in the world)
    uint64_t t0 = plat_now_ns();
    const bool wat = a->wat.on && a->wbase > 0;   // (s320 kbthrow) a detached weapon moves every call: always skinned
    bool skin = key_slot < 0 || wat || !a->skinned.ok || a->skinned.slot != key_slot || a->skinned.face != face ||
                a->skinned.scale != scale || fabsf(key_clock - a->skinned.clock) >= 1.0f;
    if (skin) {
        float wm[WEAPON_BONES_MAX * 12];
        if (wat && a->wat.own) memcpy(wm, a->wat.bones, sizeof(float) * 12 * (a->nbones - (uint32_t)a->wbase));   // (s321 partyfx, BotW s58: its own motion)
        else if (wat) {   // (BotW s58) the hand pose made relative to the first weapon bone: W_b x W_base^-1
            float base[12], inv[12];
            const uint32_t b0 = (uint32_t)a->wbase, nwb = a->nbones - b0;
            for (int j = 0; j < 12; j++) base[j] = m0[b0 * 12 + j] + (m1[b0 * 12 + j] - m0[b0 * 12 + j]) * u;
            mtx43_inv(base, inv);
            for (uint32_t b = 0; b < nwb; b++) {
                float mb[12];
                for (int j = 0; j < 12; j++) mb[j] = m0[(b0 + b) * 12 + j] + (m1[(b0 + b) * 12 + j] - m0[(b0 + b) * 12 + j]) * u;
                mtx43_mul(mb, inv, wm + b * 12);
            }
        }
        skin_verts(a, m0, m1, u, cosf(face), sinf(face), scale, wat ? wm : NULL, lp);
        skin_normals(a, a->local);
        a->skinned.ok = key_slot >= 0, a->skinned.slot = key_slot, a->skinned.clock = key_clock;
        a->skinned.face = face, a->skinned.scale = scale;
    }
    plat_mutex_lock(&g_lock);
    if (skin) {   // the skinned frame becomes the snap; the old snap is the next skin buffer
        float *t = a->snap.vb;
        a->snap.vb = a->local, a->local = t, a->snap.fresh = true;
    }
    for (int i = 0; i < 3; i++) a->snap.feet[i] = lp[i], g_cam.eye[i] = eye[i], g_cam.target[i] = target[i];
    g_cam.fovy = fovy, g_cam.ok = true;
    memcpy(a->snap.tint, a->tint, sizeof a->snap.tint);
    a->snap.hide_weapon = a->hide_weapon && !wat;   // (BotW s58: the detached one always shows)
    a->snap.blade[0] = a->blade[0], a->snap.blade[1] = a->blade[1];
    a->snap.ghost = a->ghost;   // (s321 ghost)
    a->snap.valid = true;
    g_pub_ns = plat_now_ns();
    if (skin) g_skin_ns += g_pub_ns - t0, g_skins++;
    plat_mutex_unlock(&g_lock);
    return true;
}

SORA_API void sora_draw_actor_pose(int id, int slot, float clock, const float feet[3], float face, float scale) {
    DrawActor *a = actor(id);
    if (!a) return;
    const PDir *d = pose_slot(a, slot);
    if (!d) d = pose_slot(a, slot = a->last_slot), clock = a->last_clock;
    if (!d) { sora_draw_actor_off(id); return; }
    a->last_slot = slot, a->last_clock = clock;
    const float *m0, *m1;
    float u;
    pose_sample(a, d, clock, &m0, &m1, &u);
    uint64_t ct = plat_now_ns();   // (s328 costmeter)
    skin_publish(a, m0, m1, u, feet, face, scale, slot, clock);
    sora_cost_game_add(plat_now_ns() - ct);
}
SORA_API void sora_draw_pose(int slot, float clock, float face, float scale) { sora_draw_actor_pose(g_body, slot, clock, NULL, face, scale); }

SORA_API int sora_draw_actor_bone_count(int id) {
    DrawActor *a = actor(id);
    return a ? (int)a->nbones : 0;
}
SORA_API int sora_draw_bone_count(void) { return sora_draw_actor_bone_count(g_body); }
SORA_API int sora_draw_actor_slot_frames(int id, int slot) {
    DrawActor *a = actor(id);
    const PDir *d = a ? pose_slot(a, slot) : NULL;
    return d ? d->poses : 0;
}
SORA_API bool sora_draw_actor_slot_pose(int id, int slot, float clock, float *out) {
    DrawActor *a = actor(id);
    if (!a || !out) return false;
    const PDir *d = pose_slot(a, slot);
    if (!d) return false;
    const float *m0, *m1;
    float u;
    pose_sample(a, d, clock, &m0, &m1, &u);
    size_t n = (size_t)a->nbones * 12;
    for (size_t i = 0; i < n; i++) out[i] = m0[i] + (m1[i] - m0[i]) * u;
    return true;
}
SORA_API bool sora_draw_slot_pose(int slot, float clock, float *out) { return sora_draw_actor_slot_pose(g_body, slot, clock, out); }
SORA_API void sora_draw_actor_world(int id, const float *bones, const float feet[3], float face, float scale) {
    DrawActor *a = actor(id);
    if (!a || !bones) return;
    uint64_t ct = plat_now_ns();   // (s328 costmeter)
    skin_publish(a, bones, bones, 0, feet, face, scale, -1, 0);
    sora_cost_game_add(plat_now_ns() - ct);
}

// (s328 costmeter, sora_draw.h) running totals; each has one writer thread (game: the player update; present / gpu: the present)
static volatile uint64_t g_cost[5];
void sora_cost_game_add(uint64_t ns) { g_cost[0] += ns; }
void sora_cost_present_add(uint64_t ns) { g_cost[1] += ns, g_cost[2]++; }
void sora_cost_gpu_add(uint64_t ns) { g_cost[3] += ns, g_cost[4]++; }
SORA_API void sora_totk_cost_read(uint64_t out[5]) {
    for (int i = 0; i < 5; i++) out[i] = g_cost[i];
}
SORA_API void sora_draw_world(const float *bones, float face, float scale) { sora_draw_actor_world(g_body, bones, NULL, face, scale); }

SORA_API void sora_draw_actor_tint(int id, float r, float g, float b, float amount) {
    DrawActor *a = actor_set(id);
    if (a) a->tint[0] = r, a->tint[1] = g, a->tint[2] = b, a->tint[3] = amount > 1 ? 1 : amount < 0 ? 0 : amount;
}
SORA_API void sora_draw_tint(float r, float g, float b, float amount) { sora_draw_actor_tint(g_body, r, g, b, amount); }
// (s321 light) LoK's sora_draw_light: the 16-float time-of-day block (game thread) -> the next body passes (render thread).
// Two copies + an index: the render thread reads the last whole one. n < 16 or style (p[3]) < 0.5 = off (today's look).
static float g_lt[2][16];
static volatile int g_lt_i = -1;   // the copy to read (-1 = none yet)
static volatile int g_lt_said;
SORA_API void sora_draw_light(const float *p, int n) {
    int w = g_lt_i == 0 ? 1 : 0;
    memset(g_lt[w], 0, sizeof g_lt[w]);
    if (p && n >= 16)
        for (int i = 0; i < 16; i++) g_lt[w][i] = isfinite(p[i]) ? p[i] : 0.0f;
    __atomic_store_n(&g_lt_i, w, __ATOMIC_RELEASE);
}
static void light_block_get(float out[16]) {
    int r = __atomic_load_n(&g_lt_i, __ATOMIC_ACQUIRE);
    if (r < 0) { memset(out, 0, 16 * sizeof *out); return; }
    memcpy(out, g_lt[r], 16 * sizeof *out);
    int on = out[3] > 0.5f;
    if (on != (g_lt_said > 0) || !g_lt_said) {
        g_lt_said = on ? 1 : -1;
        LOG("[sora-draw] light: LoK time-of-day block %s (style %.0f, sun dir %.2f %.2f %.2f rgb %.2f %.2f %.2f, amount %.2f, sat %+.2f)\n",
            on ? "ON" : "off", out[3], out[0], out[1], out[2], out[4], out[5], out[6], out[7], out[15]);
    }
}
// (s323 fire, gap audit J1 / J2) LoK's sora_draw_point_light / sora_draw_flame_front (sw-a41 runtime/sora_draw.c: the same
// layouts and checks). Game thread -> the present under g_lock; a value not sent again within FIRE_STALE_NS is dropped
// (LoK: 30 frames, s288 review: a DLL reloaded mid-fire). Never called = all 0 = today's look and today's work exactly.
#define FIRE_STALE_NS 500000000ull
static float g_plight[8], g_ffire[10];
static uint64_t g_pl_ns, g_ff_ns;   // plat_now_ns() of the last call (0 = never)
SORA_API void sora_draw_point_light(const float *p, int n) {
    static int said;
    if (!p || n < 8) return;
    for (int i = 0; i < 8; i++) if (!isfinite(p[i])) return;
    if (!said++) LOG("[sora-draw] point light (firelight): first call, strength %.2f reach %.1f m\n", p[7], p[3]);
    plat_mutex_lock(&g_lock);
    memcpy(g_plight, p, sizeof g_plight), g_pl_ns = plat_now_ns();
    plat_mutex_unlock(&g_lock);
}
SORA_API void sora_draw_flame_front(const float *p, int n) {
    static int said;
    if (!p || n < 10) return;
    for (int i = 0; i < 10; i++) if (!isfinite(p[i])) return;
    if (!said++) LOG("[sora-draw] flamefront: first call, strength %.2f threshold %.2f\n", p[8], p[9]);
    plat_mutex_lock(&g_lock);
    memcpy(g_ffire, p, sizeof g_ffire), g_ff_ns = plat_now_ns();
    plat_mutex_unlock(&g_lock);
}
// the fresh values (render thread): 1 = the light / the flames are on (strength > 0, sent within FIRE_STALE_NS)
static int fire_get(float pl[8], float ff[10]) {
    uint64_t now = plat_now_ns();
    plat_mutex_lock(&g_lock);
    memcpy(pl, g_plight, 8 * sizeof *pl), memcpy(ff, g_ffire, 10 * sizeof *ff);
    uint64_t pn = g_pl_ns, fn = g_ff_ns;
    plat_mutex_unlock(&g_lock);
    int r = 0;
    if (pn && now - pn < FIRE_STALE_NS && pl[7] > 0) r |= 1;
    else memset(pl, 0, 8 * sizeof *pl);
    if (fn && now - fn < FIRE_STALE_NS && ff[8] > 0 && (ff[3] > 0 || ff[7] > 0)) r |= 2;
    else memset(ff, 0, 10 * sizeof *ff);
    return r;
}
SORA_API void sora_draw_actor_weapon(int id, bool shown) {
    DrawActor *a = actor_set(id);
    if (a) a->hide_weapon = !shown;
}
SORA_API void sora_draw_actor_blade(int id, int chain, int alt) {
    DrawActor *a = actor_set(id);
    if (a && (chain == 0 || chain == 1) && alt >= 0 && alt <= 255) a->blade[chain] = (uint8_t)alt;
}
// (s320 kbthrow, BotW s58 sora_draw.c sora_draw_actor_weapon_at, its bones == NULL case) sora_draw.h has the rules.
SORA_API void sora_draw_actor_weapon_at(int id, const float pos[3], float yaw, float scale) {
    DrawActor *a = actor(id);
    if (!a) return;
    a->skinned.ok = false;   // the next pose call skins again (the weapon leaves or comes back to the hand)
    a->wat.own = false;      // (s321 partyfx: the rigid form; sora_draw_actor_weapon_at_bones sets its own after this)
    if (!pos || !(pos[0] == pos[0] && pos[1] == pos[1] && pos[2] == pos[2])) { a->wat.on = false; return; }
    if (!a->wbase) {
        a->wbase = weapon_base(a);
        LOG("[sora-draw] actor %d: weapon bones %d..%u%s\n", id, a->wbase, a->nbones - 1,
            a->wbase > 0 ? "" : " (none: never drawn detached)");
    }
    int nb = a->wbase > 0 ? (int)a->nbones - a->wbase : 0;
    if (nb <= 0 || nb > WEAPON_BONES_MAX) {
        static int said;
        if (!said++) LOG("[sora-draw] actor %d: weapon_at: its weapon has %d bones: not drawn detached\n", id, nb);
        a->wat.on = false;
        return;
    }
    a->wat.on = true;
    memcpy(a->wat.pos, pos, sizeof a->wat.pos);
    a->wat.yaw = yaw, a->wat.scale = scale;
}
// (s321 partyfx, BotW s58 sora_draw.c sora_draw_actor_weapon_at with bones: Goofy Bash's shield spinning in flight)
// sora_draw.h has the rules. The rigid form's checks first (same place, yaw, scale), then the weapon's own matrices.
SORA_API void sora_draw_actor_weapon_at_bones(int id, const float *bones, int n, const float pos[3], float yaw, float scale) {
    sora_draw_actor_weapon_at(id, pos, yaw, scale);
    DrawActor *a = actor(id);
    if (!a || !a->wat.on || !bones) return;
    int nb = (int)a->nbones - a->wbase;
    // (BotW s58 live: Goofy's 159 bones = 155 body + W_EX030's 4, every shield vertex on the last one -> wbase 158, nb 1,
    // while the flight motion has all 4 weapon bones) more bones given = the weapon skeleton from its root: the mesh's are its last nb
    if (n > nb) bones += (size_t)(n - nb) * 12, n = nb;
    if (n != nb) {
        static int said;
        if (!said++) LOG("[sora-draw] actor %d: weapon_at with %d bones, its weapon has %d: not drawn detached\n", id, n, nb);
        a->wat.on = false;
        return;
    }
    a->wat.own = true;
    memcpy(a->wat.bones, bones, sizeof(float) * 12 * (size_t)nb);
}
// (s321 e1) strength > 0 = this actor gets the drop shadow decal too (LoK's per-actor shadow: party members, summons), with
// Sora's look (TOTK_SORA_SHADOW*: the decal finds the floor itself, so floor_y is stored only; strength is on / off, its
// darkness is not scaled: GUESS-free simplification, LoK's blob strengths 0.30 / 0.55 are not used). 0 = none. The body
// (Sora) always has his, as before. At most SHADOW_MAX actors a present (the body first, then by actor id).
SORA_API void sora_draw_actor_shadow(int id, float floor_y, float strength) {
    DrawActor *a = actor_set(id);
    if (a) a->sh.set = true, a->sh.floor_y = floor_y, a->sh.strength = strength > 1 ? 1 : strength;
}
SORA_API void sora_draw_shadow(float floor_y, float strength) { sora_draw_actor_shadow(g_body, floor_y, strength); }
SORA_API void sora_draw_actor_shadow_shape(int id, float radius, float fade_h, float min_scale, float min_alpha) {
    DrawActor *a = actor_set(id);
    if (!a) return;
    if (radius > 0) a->sh.radius = radius;
    if (fade_h > 0) a->sh.fade_h = fade_h;
    if (min_scale > 0) a->sh.min_scale = min_scale > 1 ? 1 : min_scale;
    if (min_alpha > 0) a->sh.min_alpha = min_alpha > 1 ? 1 : min_alpha;
}
SORA_API void sora_draw_shadow_shape(float radius, float fade_h, float min_scale, float min_alpha) {
    sora_draw_actor_shadow_shape(g_body, radius, fade_h, min_scale, min_alpha);
}
SORA_API void sora_draw_actor_ghost(int id, float alpha) {
    DrawActor *a = actor_set(id);
    if (a) a->ghost = alpha > 1 ? 1 : alpha < 0 ? 0 : alpha;
}
SORA_API void sora_draw_ghost(float alpha) { sora_draw_actor_ghost(g_body, alpha); }

// ================================================================== the GPU side (the present's thread)
// = P of runtime/shaders/sora_body_{vs,fs}. k: alpha cut, blended phase, scene depth on, depth bias (m); t: tint;
// o: target is sRGB, light on, the picture's white in the target's units, the probe holds this frame's picture;
// q: the eye relative to the actor's feet (xyz). (rev2 F3) 128 bytes: Vulkan's guaranteed push constant size (old AMD /
// RADV / Intel drivers have no more; 240 bytes there = D3, Sora never drawn).
typedef struct { float mvp[16], k[4], t[4], o[4], q[4]; } BodyPC;
_Static_assert(sizeof(BodyPC) == 128, "BodyPC must match the GLSL push block");
// = U of the same shaders (set 1 binding 2, a dynamic uniform buffer, one per present slot), the values every actor
// shares: zm: scene texel = gl_FragCoord.xy * zm.xy + zm.zw; zl: SoraScene.lin; cr / cu / cb: the camera's right, up and
// back (world); lp: light exposure, floor, ceiling, probe is sRGB-encoded UNORM; lq: ambient share, key share, the probe
// gradient's pull on the key, the probe's white (its values / it = picture units); zs: the scene's size in the depth
// copy, (s319) the light tint and its limit; s0 .. s4: the drop shadow decal's (sora_shadow_decal_fs.frag).
// (s321 light) l0 .. l3: Legend of Kairi's time-of-day light block from the DLL (sora_draw_light; sora_draw.h has the
// layout), all 0 (style 0) = none: today's look. Only sora_body_fs.frag reads them (the other shaders declare a prefix).
// (s323 fire) pl0 / pl1: LoK's point light (firelight) with pl0.xyz relative to the camera's eye (the shader adds q),
// pl0.w reach, pl1 rgb + strength (0 = none); ff0 / ff1: LoK's flame discs (flamefront), xyz relative to the eye + radius
// (0 = none), ff2: strength (0 = off) + threshold, ff3: the picture's rectangle in the target (to: x, y, w, h), which the
// scene colour copy (set 1 binding 3) covers whole.
typedef struct { float zm[4], zl[4], cr[4], cu[4], cb[4], lp[4], lq[4], zs[4], s0[4], s1[4], s2[4], s3[4], s4[4], l0[4], l1[4], l2[4], l3[4];
                 float pl0[4], pl1[4], ff0[4], ff1[4], ff2[4], ff3[4]; } BodyU;
_Static_assert(sizeof(BodyU) == 368, "BodyU must match the GLSL uniform block");
#define PROBE_W 32       // the probe image: 32x32 RGBA16F, halved down to 2x2 (level PROBE_LEVELS - 1)
#define PROBE_LEVELS 5
#define SCOL_W 1920      // (s323 fire, J2) the flame front's copy of the game's picture (the crop, scaled to it)
#define SCOL_H 1080

// The light and depth knobs (step 7), read again when the settings change. Every value is a GUESS, tuned by eye on
// shots of the prologue cave; the light is the game's picture around Sora (the probe), not TotK's own light values.
//   TOTK_SORA_LIGHT=0              the step-4 look (unlit texture colour)
//   TOTK_SORA_LIGHT_EXPO=<f>       picture brightness around him -> his light (default 3: the world's surfaces are
//                                  taken as ~0.33 albedo)
//   TOTK_SORA_LIGHT_MIN / _MAX     his light's floor / ceiling (0.035 / 1.1)
//   TOTK_SORA_LIGHT_AMB / _KEY     ambient share / key (half-lambert) share (0.5 / 0.7)
//   TOTK_SORA_DEPTH_BIAS=<m>       a scene surface hides him only this much nearer (0.04 m + 1 % of the distance)
//   TOTK_SORA_LIGHT_TINT=<f>       (s319) how much of the picture's average colour around him tints his light (0 = brightness
//                                  only, the step-7 look; default SORA_TINT_DEF)
//   TOTK_SORA_LIGHT_TINT_MAX=<f>   the tint stays within 1 +- this per channel (0.2)
// (s319) His drop shadow (shaders/sora_shadow_decal_fs.frag): a decal on TotK's scene under him, from the scene depth copy,
// so it lies on the ground at his feet (on slopes and steps too), on the ground below him in the air, and things in front
// of it hide it. Needs the scene depth (TOTK_SORA_SCENE_DEPTH, sora_scene_win.c): without a fresh copy, no shadow.
//   TOTK_SORA_SHADOW=<n>           0 none; 1 his shape, straight down (KH2: a pose-following shadow model); 2 a round
//                                  blob (Sora in BotW's disc); 3 both (the blob at BLOB x the darkness). Default SORA_SHADOW_DEF
//   TOTK_SORA_SHADOW_ALPHA=<f>     darkness on the ground at his feet (0.5)
//   TOTK_SORA_SHADOW_FADE=<m>      at this far below his feet the shadow is at its faintest (6 m) ...
//   TOTK_SORA_SHADOW_MIN=<f>       ... MIN x ALPHA (0.3)
//   TOTK_SORA_SHADOW_DROP=<m>      no shadow on surfaces further below his feet than this (30 m)
//   TOTK_SORA_SHADOW_BLUR=<m>      mode 1: soft edge width at his feet (0.06 m) ...
//   TOTK_SORA_SHADOW_BLUR_K=<f>    ... plus this x the drop (0.05: 0.36 m wide at 6 m)
//   TOTK_SORA_SHADOW_RADIUS=<m>    mode 2 / 3: the blob's radius (0.45 m; 35 % of it at FADE)
//   TOTK_SORA_SHADOW_BLOB=<f>      mode 3: the blob's share of the darkness (0.6)
// Every shadow and tint value is a GUESS (KH2's own darkness / softness are not known: see the s319 shadow report).
#ifndef SORA_TINT_DEF
#define SORA_TINT_DEF 0.0f
#endif
#ifndef SORA_SHADOW_DEF
#define SORA_SHADOW_DEF 3   // (s319 shadow: ON after its own shots: flat, steps, jump, grass; fps A/B no loss)
#endif
#define SHADOW_W 128      // (s319) the shadow mask: SHADOW_W square D32F, Sora seen from below over 2 x SHADOW_HALF metres
#define SHADOW_HALF 1.4f  // m: his reach with the Keyblade out (GUESS: KH2 Sora's idle footprint is under 0.5 m)
#define SHADOW_YLO -0.5f  // m relative to his feet: the mask's height range (below the feet .. above his head)
#define SHADOW_YHI 2.5f
#define SHADOW_MAX 8      // (s321 e1) shadowed actors a present: Sora + 2 party members + a summon and its call actor + spare
// (s321 amd) Legend of Kairi's AMD fix (GitHub issue 2: an RX 6700 XT on AMD's Windows driver 26.10.2 drew no bodies, only
// shadows + thin slivers), ported from sw-a41 runtime/sora_draw.c: (1) s227 "sets": the body pass binds set 0 FIRST with
// G.layout, before any set 1 (draw_body_pass's pass start; VUID-vkCmdDrawIndexed-None-08600); (2) s241 b5369c1 PERF_DEFAULT
// 7 = C4 off: set 1 (scene depth + probe + the per-present uniform block, at its dynamic offset) is a FRESH set bound right
// before EVERY draw that reads it (the bodies, the shadow decal, the effects), with a fresh set 0 before it (LoK's
// bind_draw_sets with fset NULL), instead of one cached set 1 bound once per pass. LoK: the AMD player verified it, its cost
// was not measurable, so it is on for every card. TOTK_SORA_DRAWPERF = LoK's "set drawperf N": 15 (bit 8, C4 on) = the
// cached per-pass set 1 again (with (1)'s order kept, as LoK's 15). Read live with the other knobs.
#define PERF_C4 8
#define PERF_DEFAULT 7
static struct {
    unsigned seen;
    int light, shadow;
    float expo, lmin, lmax, amb, key, bias, tint, tint_max;
    float sh_alpha, sh_fade, sh_min, sh_drop, sh_blur, sh_blur_k, sh_radius, sh_blob;
    int crown;  // (s321 padfind) TOTK_SORA_CROWN (sora_crown.h): 1 = P_EX100's head crown group drawn (LoK), 0 = not
    int perf;   // (s321 amd) TOTK_SORA_DRAWPERF, Legend of Kairi's "set drawperf N" (only its bit 8 = C4 means anything here)
} K = {.seen = ~0u, .crown = -1, .perf = -1};
static float knob_f(const char *name, float def) {
    const char *e = cfg_get(name);
    if (!e || !*e) return def;
    float v = (float)atof(e);
    return isfinite(v) ? v : def;
}
static void knobs(void) {
    unsigned v = cfg_version();
    if (v == K.seen) return;
    K.seen = v;
    K.light = knob_f("TOTK_SORA_LIGHT", 1) != 0;
    K.expo = knob_f("TOTK_SORA_LIGHT_EXPO", 3.0f), K.lmin = knob_f("TOTK_SORA_LIGHT_MIN", 0.035f);
    K.lmax = knob_f("TOTK_SORA_LIGHT_MAX", 1.1f), K.amb = knob_f("TOTK_SORA_LIGHT_AMB", 0.5f);
    K.key = knob_f("TOTK_SORA_LIGHT_KEY", 0.7f), K.bias = knob_f("TOTK_SORA_DEPTH_BIAS", 0.04f);
    K.tint = fminf(fmaxf(knob_f("TOTK_SORA_LIGHT_TINT", SORA_TINT_DEF), 0.0f), 1.0f);
    K.tint_max = fminf(fmaxf(knob_f("TOTK_SORA_LIGHT_TINT_MAX", 0.2f), 0.0f), 1.0f);
    K.shadow = (int)knob_f("TOTK_SORA_SHADOW", SORA_SHADOW_DEF);
    if (K.shadow < 0 || K.shadow > 3) K.shadow = 0;
    K.sh_blob = fminf(fmaxf(knob_f("TOTK_SORA_SHADOW_BLOB", 0.6f), 0.0f), 1.0f);
    K.sh_alpha = fminf(fmaxf(knob_f("TOTK_SORA_SHADOW_ALPHA", 0.5f), 0.0f), 1.0f);
    K.sh_fade = fmaxf(knob_f("TOTK_SORA_SHADOW_FADE", 6.0f), 0.1f);
    K.sh_min = fminf(fmaxf(knob_f("TOTK_SORA_SHADOW_MIN", 0.3f), 0.0f), 1.0f);
    K.sh_drop = fminf(fmaxf(knob_f("TOTK_SORA_SHADOW_DROP", 30.0f), 0.5f), 500.0f);
    K.sh_blur = fminf(fmaxf(knob_f("TOTK_SORA_SHADOW_BLUR", 0.06f), 0.0f), 1.0f);
    K.sh_blur_k = fminf(fmaxf(knob_f("TOTK_SORA_SHADOW_BLUR_K", 0.05f), 0.0f), 1.0f);
    K.sh_radius = fminf(fmaxf(knob_f("TOTK_SORA_SHADOW_RADIUS", 0.45f), 0.05f), SHADOW_HALF);
    {   // (s321 padfind) KH2 Sora's head crown group (sora_crown.h)
        const int cr = knob_f("TOTK_SORA_CROWN", SORA_CROWN_DEF) != 0;
        if (cr != K.crown)
            LOG("[sora-draw] crown %d: P_EX100's head crown group (tex 128x64, attr 0x843) %s\n", cr,
                cr ? "drawn (Legend of Kairi's look)" : "not drawn (TOTK_SORA_CROWN=0)");
        K.crown = cr;
    }
    {   // (s321 amd) LoK's "set drawperf N" (see PERF_DEFAULT): C4 off = fresh sets right before every draw
        const int pf = (int)knob_f("TOTK_SORA_DRAWPERF", PERF_DEFAULT) & 15;
        if (pf != K.perf)
            LOG("[sora-draw] drawperf %d: C4 cached descriptor sets %s\n", pf, pf & PERF_C4 ? "on (one set 1 per pass, the old path)"
                : "off (a fresh set 0 + set 1 right before every draw: the AMD fix, Legend of Kairi s241)");
        K.perf = pf;
    }
    LOG("[sora-draw] light %s (expo %.2f, min %.3f, max %.2f, ambient %.2f, key %.2f, tint %.2f within %.2f); scene depth "
        "bias %.3f m\n", K.light ? "on (the picture around him)" : "off (unlit, step 4)", K.expo, K.lmin, K.lmax, K.amb, K.key,
        K.tint, K.tint_max, K.bias);
    LOG("[sora-draw] shadow %s (alpha %.2f, fade %.1f m to %.2f, drop %.0f m, blur %.2f m + %.3f per m, blob radius %.2f m share %.2f)\n",
        K.shadow == 1 ? "1: his shape, straight down" : K.shadow == 2 ? "2: round blob" : K.shadow == 3 ? "3: shape + blob" : "0: off",
        K.sh_alpha, K.sh_fade, K.sh_min, K.sh_drop, K.sh_blur, K.sh_blur_k, K.sh_radius, K.sh_blob);
}

static struct {
    bool init, failed;
    bool thumb_off;   // (s328 savepic2) the save picture's pipelines failed: no Sora in save pictures for this run
    bool preview_off; // (s334 tphoto2) the camera preview's pipelines failed: no Sora in the preview for this run
    VkDescriptorSetLayout dsl;
    VkDescriptorPool pool;
    VkPipelineLayout layout;
    VkSampler sampler;
    VkShaderModule vs, fs;
    // p[0] opaque (depth write), p[1] blended, p[2] shadow decal. (s328 savepic2, review328b L3) 4 slots: swapchain + the
    // HDR10 menu layer + the save picture (format 43) + one spare, so the picture never makes a slot flip at every pause
    struct { VkFormat fmt; int layer; VkPipeline p[3]; } pipes[4];
    VkImage depth;
    VmaAllocation depth_mem;
    VkImageView depth_view;
    VkExtent2D depth_ext;
    struct { VkBuffer buf; VmaAllocation mem; void *ptr; VkDeviceSize size; } vb[VB_SLOTS];
    struct { VkImage img; VmaAllocation mem; VkImageView view; VkBuffer buf; unsigned at; } grave[GRAVE];
    unsigned calls;
    uint64_t drawn;
    unsigned shots_done;
    uint64_t rec_ns;   // CPU time of the drawn presents' recording (the proof line)
    struct { bool ok; double eye[3], target[3]; float fovy; } cam, cam_pre;   // the copy this present draws with
    unsigned cam_held;   // (s319 fxhdr) slot + 1: cam_pre is this present's camera (sora_draw_hdr_fx_vk took it first)
    // (step 7) set 1: the scene depth copy (binding 0) and the probe (binding 1)
    VkDescriptorSetLayout dsl1;
    VkSampler near_samp;
    // (rev2 F1) two sets 1: the dummy depth's (made once in aux_up) and the scene copy's (made again only when the copy's
    // view changes: a new copy image, at a scene size / format change). Before, one cached set flipped between the two
    // at every stale spell and each flip allocated a new set from the pool (never freed): ~119 spells and Sora was gone.
    VkDescriptorSet set1_dummy, set1_scene;
    // (s321 amd) the fresh sets (fresh_set): one pool per present slot, reset when the slot's present starts (its fence
    // was waited, as for vb[s] and the slot's uniform block); fp_s = the slot being filled, fp_hdr = G.calls + 1 when
    // sora_draw_hdr_fx_vk already reset slot fp_hdr_s in this present
    VkDescriptorPool fpool[VB_SLOTS];
    unsigned fp_s, fp_hdr, fp_hdr_s, fp_n, fp_peak;
    uint64_t fp_miss;
    VkBuffer ubo;                    // (rev2 F3) VB_SLOTS x ubo_stride bytes, host-visible: BodyU per present slot
    VmaAllocation ubo_mem;
    void *ubo_ptr;
    VkDeviceSize ubo_stride;
    VkImageView set1_scene_view;     // the depth view set1_scene holds
    VkImage dummy;                   // 1x1 R32F 0: the depth binding before the first copy
    VmaAllocation dummy_mem;
    VkImageView dummy_view;
    VkImage probe;                   // PROBE_W square RGBA16F, PROBE_LEVELS levels, GENERAL
    VmaAllocation probe_mem;
    VkImageView probe_view;
    bool aux_ready, aux_failed;      // the dummy + probe images and set1 exist
    // (s323 fire, J2) the game's picture copied for the flame front (set 1 binding 3; the probe's view until it exists):
    // SCOL_W x SCOL_H RGBA16F GENERAL, made at the first fresh flame front; scol_ok = this present's copy was made
    VkImage scol;
    VmaAllocation scol_mem;
    VkImageView scol_view;
    VkImageView set1_scol;           // the binding 3 view the cached sets 1 hold
    bool scol_ok, scol_failed;
    uint64_t scol_copies;
    bool blit_checked;
    VkFormat blit_ok[4];             // source formats checked for a linear blit (0: none yet)
    int nblit_ok;
    // this present's frame (sora_draw_probe_vk)
    int crop[4], tex_w, tex_h;
    bool probe_ok, probe_srgb;
    float white;
    uint64_t probes, scene_draws, scene_stale;
    // (s319) the drop shadow: the mask (Sora seen from below, D32F, sampled in SHADER_READ_ONLY_OPTIMAL), its set (set 0's
    // layout), its depth-only pipeline and the shaders; the decal pipeline is pipes[].p[2]
    VkShaderModule mvs, mfs, dvs, dfs;
    VkImage smask[SHADOW_MAX];        // (s321 e1) one mask per shadowed actor of a present ([0] = the body's, as before)
    VmaAllocation smask_mem[SHADOW_MAX];
    VkImageView smask_view[SHADOW_MAX];
    VkDescriptorSet smask_set[SHADOW_MAX];
    VkPipeline mask_pipe;
    bool sh_ready, sh_failed;
    uint64_t sh_drawn, sh_extra;      // decals drawn (all actors), of them for actors other than the first
    int sh_last_n;                    // (log) shadowed actors in the last present
} G;

// A GPU object the last few presents may still use: destroyed GRAVE / 2 calls later (each present waits for its slot's
// fence before it records: FRAMES = 2 presents of headroom are enough, 8 is plenty).
static void bury(VkImage img, VmaAllocation mem, VkImageView view, VkBuffer buf) {
    VkCtx *c = vk_ctx();
    for (int i = 0; i < GRAVE; i++)
        if (!G.grave[i].img && !G.grave[i].buf && !G.grave[i].view) {
            G.grave[i].img = img, G.grave[i].mem = mem, G.grave[i].view = view, G.grave[i].buf = buf, G.grave[i].at = G.calls;
            return;
        }
    vk_queue_lock();   // (full: wait for the GPU once, then free it now)
    vkDeviceWaitIdle(c->device);
    vk_queue_unlock();
    if (view) vkDestroyImageView(c->device, view, NULL);
    if (img) vmaDestroyImage(c->vma, img, mem);
    if (buf) vmaDestroyBuffer(c->vma, buf, mem);
}
static void dig(void) {
    VkCtx *c = vk_ctx();
    for (int i = 0; i < GRAVE; i++) {
        if ((!G.grave[i].img && !G.grave[i].buf && !G.grave[i].view) || G.calls - G.grave[i].at < 8) continue;
        if (G.grave[i].view) vkDestroyImageView(c->device, G.grave[i].view, NULL);
        if (G.grave[i].img) vmaDestroyImage(c->vma, G.grave[i].img, G.grave[i].mem);
        if (G.grave[i].buf) vmaDestroyBuffer(c->vma, G.grave[i].buf, G.grave[i].mem);
        memset(&G.grave[i], 0, sizeof G.grave[i]);
    }
}

static void img_barrier(VkCommandBuffer cb, VkImage img, VkImageAspectFlags aspect, VkImageLayout from, VkImageLayout to,
                        VkPipelineStageFlags2 s0, VkAccessFlags2 a0, VkPipelineStageFlags2 s1, VkAccessFlags2 a1) {
    VkImageMemoryBarrier2 b = {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2, .srcStageMask = s0, .srcAccessMask = a0,
                               .dstStageMask = s1, .dstAccessMask = a1, .oldLayout = from, .newLayout = to,
                               .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                               .image = img, .subresourceRange = {aspect, 0, 1, 0, 1}};
    VkDependencyInfo d = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &b};
    vkCmdPipelineBarrier2(cb, &d);
}

static VkShaderModule module_of(const uint32_t *code, size_t bytes) {
    VkShaderModuleCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = bytes, .pCode = code};
    VkShaderModule m = VK_NULL_HANDLE;
    return vkCreateShaderModule(vk_ctx()->device, &ci, NULL, &m) == VK_SUCCESS ? m : VK_NULL_HANDLE;
}

static bool gpu_init(void) {
    VkCtx *c = vk_ctx();
    VkDevice dev = c->device;
    VkDescriptorSetLayoutBinding b = {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL};
    VkDescriptorSetLayoutCreateInfo li = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1,
                                          .pBindings = &b};
    // (step 7: + 64 sets of 2 for set 1, one per depth copy image; a set is never freed, the copy image changes only
    // when the scene grows or changes format)
    VkDescriptorPoolSize psz[2] = {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, SORA_DRAW_ACTORS * 8 + 192},   // (s323 fire: + set 1's binding 3)
                                   {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 64}};   // (rev2 F3: one per set 1)
    VkDescriptorPoolCreateInfo dpi = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
                                      .maxSets = SORA_DRAW_ACTORS * 8 + 64, .poolSizeCount = 2, .pPoolSizes = psz};
    VkDescriptorSetLayoutBinding b1[4] = {{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL},
                                          {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL},
                                          {2, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL},
                                          {3, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL}};   // (s323 fire: the scene colour)
    VkDescriptorSetLayoutCreateInfo li1 = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 4,
                                           .pBindings = b1};
    VkSamplerCreateInfo ni = {.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO, .magFilter = VK_FILTER_NEAREST,
                              .minFilter = VK_FILTER_NEAREST, .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
                              .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                              .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, .maxLod = PROBE_LEVELS};
    if (vkCreateDescriptorSetLayout(dev, &li1, NULL, &G.dsl1) != VK_SUCCESS || vkCreateSampler(dev, &ni, NULL, &G.near_samp) != VK_SUCCESS)
        return false;
    VkPushConstantRange r = {VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(BodyPC)};
    VkSamplerCreateInfo si = {.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO, .magFilter = VK_FILTER_LINEAR,
                              .minFilter = VK_FILTER_LINEAR, .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
                              .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT, .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
                              .addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT, .maxLod = 0};
    if (vkCreateDescriptorSetLayout(dev, &li, NULL, &G.dsl) != VK_SUCCESS ||
        vkCreateDescriptorPool(dev, &dpi, NULL, &G.pool) != VK_SUCCESS || vkCreateSampler(dev, &si, NULL, &G.sampler) != VK_SUCCESS)
        return false;
    if (sizeof(BodyPC) > c->props.limits.maxPushConstantsSize) {
        dg_latch("D3 Sora's push constants (%u bytes) do not fit this GPU's %u", (unsigned)sizeof(BodyPC),
                 c->props.limits.maxPushConstantsSize);
        return false;
    }
    VkDescriptorSetLayout sets[2] = {G.dsl, G.dsl1};
    VkPipelineLayoutCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 2,
                                     .pSetLayouts = sets, .pushConstantRangeCount = 1, .pPushConstantRanges = &r};
    if (vkCreatePipelineLayout(dev, &ci, NULL, &G.layout) != VK_SUCCESS) return false;
    G.vs = module_of(sora_body_vs_spv, sizeof sora_body_vs_spv);
    G.fs = module_of(sora_body_fs_spv, sizeof sora_body_fs_spv);
    if (!G.vs || !G.fs) { dg_latch("D3 Sora's shaders were refused by the GPU driver"); return false; }
    G.mvs = module_of(sora_shadow_mask_vs_spv, sizeof sora_shadow_mask_vs_spv);   // (s319 shadow)
    G.mfs = module_of(sora_shadow_mask_fs_spv, sizeof sora_shadow_mask_fs_spv);
    G.dvs = module_of(sora_shadow_decal_vs_spv, sizeof sora_shadow_decal_vs_spv);
    G.dfs = module_of(sora_shadow_decal_fs_spv, sizeof sora_shadow_decal_fs_spv);
    if (!G.mvs || !G.mfs || !G.dvs || !G.dfs) G.sh_failed = true, LOG("[sora-draw] shadow shaders refused: no shadow\n");
    LOG("[sora-draw] GPU side ready (push constants %u bytes of %u)\n", (unsigned)sizeof(BodyPC),
        c->props.limits.maxPushConstantsSize);
    return true;
}

// sora_draw.c make_pipeline without the light / sun / ghost inputs: pos + uv, the opaque or the blended phase. layer:
// the blended phase's alpha is coverage (premultiplied over, BotW s250's PK_LAYER).
// (s319) kind: PK_BODY Sora's body (as before); PK_DECAL the shadow decal (no vertex input, no depth test, blended like
// the body's blended phase); PK_MASK the shadow mask (pos + uv, depth only: no colour target, fmt and layer unused).
enum { PK_BODY, PK_DECAL, PK_MASK, PK_GHOST };   // (s321 ghost: PK_GHOST = the body's shaders, depth only: BotW's ghost prepass)
static VkPipeline make_pipeline_kind(VkFormat fmt, bool blend, int layer, int kind) {
    VkPipelineShaderStageCreateInfo stages[2] = {
        {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT,
         .module = kind == PK_DECAL ? G.dvs : kind == PK_MASK ? G.mvs : G.vs, .pName = "main"},
        {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
         .module = kind == PK_DECAL ? G.dfs : kind == PK_MASK ? G.mfs : G.fs, .pName = "main"}};
    VkVertexInputBindingDescription bind = {0, VB_F * sizeof(float), VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription attr[3] = {{0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0}, {1, 0, VK_FORMAT_R32G32_SFLOAT, 12},
                                                 {2, 0, VK_FORMAT_R32G32B32_SFLOAT, 20}};   // (step 7: the normal)
    VkPipelineVertexInputStateCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
                                               .vertexBindingDescriptionCount = kind == PK_DECAL ? 0u : 1u,
                                               .pVertexBindingDescriptions = &bind,
                                               .vertexAttributeDescriptionCount = kind == PK_DECAL ? 0u : kind == PK_MASK ? 2u : 3u,
                                               .pVertexAttributeDescriptions = attr};
    VkPipelineInputAssemblyStateCreateInfo ia = {.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
                                                 .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    VkPipelineViewportStateCreateInfo vps = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
                                             .viewportCount = 1, .scissorCount = 1};
    VkPipelineRasterizationStateCreateInfo rs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
                                                 .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .lineWidth = 1};
    VkPipelineMultisampleStateCreateInfo ms = {.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
                                               .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT};
    VkPipelineDepthStencilStateCreateInfo ds = {.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
                                                .depthTestEnable = kind == PK_DECAL ? VK_FALSE : VK_TRUE,
                                                .depthWriteEnable = blend || kind == PK_DECAL ? VK_FALSE : VK_TRUE,
                                                .depthCompareOp = kind == PK_MASK ? VK_COMPARE_OP_LESS : VK_COMPARE_OP_LESS_OR_EQUAL};
    VkPipelineColorBlendAttachmentState cba = {.colorWriteMask = 0xF};
    if (blend)
        cba = (VkPipelineColorBlendAttachmentState){.blendEnable = VK_TRUE, .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
                                                    .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                                                    .colorBlendOp = VK_BLEND_OP_ADD,
                                                    .srcAlphaBlendFactor = layer ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_ZERO,
                                                    .dstAlphaBlendFactor = layer ? VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA : VK_BLEND_FACTOR_ONE,
                                                    .alphaBlendOp = VK_BLEND_OP_ADD, .colorWriteMask = 0xF};
    if (kind == PK_GHOST) cba.colorWriteMask = 0;   // (s321 ghost: depth only; the body's fragment shader keeps the hidden parts)
    VkPipelineColorBlendStateCreateInfo cb = {.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
                                              .attachmentCount = kind == PK_MASK ? 0u : 1u, .pAttachments = &cba};
    VkDynamicState dyn[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dy = {.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
                                           .dynamicStateCount = 2, .pDynamicStates = dyn};
    VkPipelineRenderingCreateInfo ri = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
                                        .colorAttachmentCount = kind == PK_MASK ? 0u : 1u,
                                        .pColorAttachmentFormats = kind == PK_MASK ? NULL : &fmt, .depthAttachmentFormat = DEPTH_FORMAT};
    VkGraphicsPipelineCreateInfo pi = {.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .pNext = &ri, .stageCount = 2,
                                       .pStages = stages, .pVertexInputState = &vi, .pInputAssemblyState = &ia,
                                       .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms,
                                       .pDepthStencilState = &ds, .pColorBlendState = &cb, .pDynamicState = &dy,
                                       .layout = G.layout};
    VkPipeline p = VK_NULL_HANDLE;
    static int failtest = -1;   // (s328 savepic2, tests only) TOTK_SORA_SAVEPIC_FAILTEST=1: the save picture's body pipeline fails
    if (failtest < 0) {
        const char *e = getenv("TOTK_SORA_SAVEPIC_FAILTEST");
        failtest = e && *e && *e != '0';
        if (failtest) LOG("[sora-draw] TEST TOTK_SORA_SAVEPIC_FAILTEST=1: the save picture's body pipelines fail on purpose\n");
    }
    VkResult pr = t_thumb && failtest && kind == PK_BODY ? VK_ERROR_INITIALIZATION_FAILED
                                                         : vkCreateGraphicsPipelines(vk_ctx()->device, VK_NULL_HANDLE, 1, &pi, NULL, &p);
    if (pr != VK_SUCCESS) {
        if (kind == PK_BODY) dg_latch("D4 Vulkan pipeline failed (%d), colour format %d", (int)pr, (int)fmt);
        else if (kind == PK_GHOST) LOG("[sora-draw] ghost pipeline failed (%d), colour format %d: no water ghost\n", (int)pr, (int)fmt);
        else LOG("[sora-draw] shadow %s pipeline failed (%d), colour format %d: no shadow\n", kind == PK_MASK ? "mask" : "decal",
                 (int)pr, (int)fmt);
        return VK_NULL_HANDLE;
    }
    return p;
}
static VkPipeline make_pipeline(VkFormat fmt, bool blend, int layer) { return make_pipeline_kind(fmt, blend, layer, PK_BODY); }

static const VkPipeline *pipes_for(VkFormat fmt, int layer) {
    int n = (int)(sizeof G.pipes / sizeof G.pipes[0]), i = 0;
    for (; i < n; i++)
        if (G.pipes[i].p[0] && G.pipes[i].fmt == fmt && G.pipes[i].layer == layer) return G.pipes[i].p;
    for (i = 0; i < n - 1 && G.pipes[i].p[0]; i++) {}
    if (G.pipes[i].p[0] && t_thumb) {   // (s328 savepic2) the save picture never drops a pair the screen draws with
        static int said;
        if (!said++) LOG("[sora-draw] the save picture's format %d: all %d pipeline slots in use, not drawn\n", fmt, n);
        return NULL;
    }
    if (G.pipes[i].p[0]) LOG("[sora-draw] a new target format %d: the pipelines of format %d are dropped\n", fmt, G.pipes[i].fmt);
    G.pipes[i].fmt = fmt, G.pipes[i].layer = layer;   // (a dropped pair is leaked: earlier presents may still use it)
    G.pipes[i].p[0] = make_pipeline(fmt, false, layer), G.pipes[i].p[1] = make_pipeline(fmt, true, layer);
    G.pipes[i].p[2] = G.dvs && G.dfs ? make_pipeline_kind(fmt, true, layer, PK_DECAL) : VK_NULL_HANDLE;   // (s319 shadow)
    if (!G.pipes[i].p[0] || !G.pipes[i].p[1]) {
        if (t_thumb) {   // (s328 savepic2, review328b L3) the picture's failure: no G.failed, the slot freed, no retry
            VkDevice dev = vk_ctx()->device;
            for (int k = 0; k < 3; k++)
                if (G.pipes[i].p[k]) vkDestroyPipeline(dev, G.pipes[i].p[k], NULL);   // (never used: made just now)
            memset(G.pipes[i].p, 0, sizeof G.pipes[i].p);
            if (t_preview) {   // (s334 tphoto2, review334d R6) the preview's own latch: save pictures + photos go on
                G.preview_off = true;
                LOG("[sora-draw] the camera preview's pipelines failed (format %d): no Sora in the \"Save to album?\" "
                    "preview this run; photos, save pictures and his normal draw go on\n", fmt);
                return NULL;
            }
            G.thumb_off = true;
            LOG("[sora-draw] the save picture's pipelines failed (format %d): no Sora in save pictures this run; his normal "
                "draw goes on\n", fmt);
            return NULL;
        }
        G.failed = true, G.pipes[i].p[0] = VK_NULL_HANDLE;
        LOG("[sora-draw] pipelines failed (format %d)\n", fmt);
        return NULL;
    }
    LOG("[sora-draw] pipelines for colour format %d (%s)\n", fmt,
        t_thumb ? "TotK's save picture" : layer ? "the HDR10 menu image" : "the swapchain image");
    return G.pipes[i].p;
}

// An actor's textures (BGRA8 as baked) and index buffer: staging copies recorded into cb (outside rendering), the
// images then sampled from SHADER_READ_ONLY_OPTIMAL. The staging buffers are buried (freed a few presents later).
static bool actor_gpu_init(VkCommandBuffer cb, DrawActor *a) {
    VkCtx *c = vk_ctx();
    size_t total = 0;
    for (uint32_t i = 0; i < a->ntex; i++) total += (size_t)a->tex[i].w * a->tex[i].h * 4;
    VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = total ? total : 16,
                             .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT};
    VmaAllocationCreateInfo hi = {.usage = VMA_MEMORY_USAGE_AUTO,
                                  .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT};
    VkBuffer st = VK_NULL_HANDLE;
    VmaAllocation st_mem = NULL;
    VmaAllocationInfo sinfo;
    if (vmaCreateBuffer(c->vma, &bi, &hi, &st, &st_mem, &sinfo) != VK_SUCCESS || !sinfo.pMappedData) {
        dg_latch("D7 Sora's texture staging (%zu bytes) could not be made", total);
        return false;
    }
    size_t off = 0;
    uint32_t i = 0;
    for (; i < a->ntex; i++) {
        const MTex *t = &a->tex[i];
        VkImageCreateInfo ic = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D,
                                .format = VK_FORMAT_B8G8R8A8_UNORM, .extent = {t->w, t->h, 1}, .mipLevels = 1, .arrayLayers = 1,
                                .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = VK_IMAGE_TILING_OPTIMAL,
                                .usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT};
        VmaAllocationCreateInfo ai = {.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
        if (vmaCreateImage(c->vma, &ic, &ai, &a->gpu.tex[i], &a->gpu.tex_mem[i], NULL) != VK_SUCCESS) {
            dg_latch("D7 Sora's texture %u (%ux%u) could not be created", i, t->w, t->h);
            break;
        }
        size_t n = (size_t)t->w * t->h * 4;
        memcpy((uint8_t *)sinfo.pMappedData + off, a->model + t->off, n);
        img_barrier(cb, a->gpu.tex[i], VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        VkBufferImageCopy rg = {.bufferOffset = off, .imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1},
                                .imageExtent = {t->w, t->h, 1}};
        vkCmdCopyBufferToImage(cb, st, a->gpu.tex[i], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &rg);
        img_barrier(cb, a->gpu.tex[i], VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        off += n;
        VkImageViewCreateInfo vc = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = a->gpu.tex[i],
                                    .viewType = VK_IMAGE_VIEW_TYPE_2D, .format = VK_FORMAT_B8G8R8A8_UNORM,
                                    .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
        if (vkCreateImageView(c->device, &vc, NULL, &a->gpu.view[i]) != VK_SUCCESS) {
            dg_latch("D7 Sora's texture %u view failed", i);
            bury(a->gpu.tex[i], a->gpu.tex_mem[i], VK_NULL_HANDLE, VK_NULL_HANDLE), a->gpu.tex[i] = VK_NULL_HANDLE;
            break;
        }
        VkDescriptorSetAllocateInfo dai = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = G.pool,
                                           .descriptorSetCount = 1, .pSetLayouts = &G.dsl};
        if (vkAllocateDescriptorSets(c->device, &dai, &a->gpu.set[i]) != VK_SUCCESS) {
            dg_latch("D7 Sora's texture %u: no descriptor set", i);
            bury(a->gpu.tex[i], a->gpu.tex_mem[i], a->gpu.view[i], VK_NULL_HANDLE), a->gpu.tex[i] = VK_NULL_HANDLE;
            break;
        }
        VkDescriptorImageInfo ii = {G.sampler, a->gpu.view[i], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkWriteDescriptorSet w = {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = a->gpu.set[i], .dstBinding = 0,
                                  .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                                  .pImageInfo = &ii};
        vkUpdateDescriptorSets(c->device, 1, &w, 0, NULL);
    }
    bury(VK_NULL_HANDLE, st_mem, VK_NULL_HANDLE, st);
    if (i < a->ntex || !a->ntex) {
        while (i-- > 0) bury(a->gpu.tex[i], a->gpu.tex_mem[i], a->gpu.view[i], VK_NULL_HANDLE);
        memset(a->gpu.tex, 0, sizeof a->gpu.tex), memset(a->gpu.view, 0, sizeof a->gpu.view);
        return false;
    }
    VkBufferCreateInfo ib = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = (VkDeviceSize)a->nidx * 4,
                             .usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT};
    VmaAllocationInfo iinfo;
    if (vmaCreateBuffer(c->vma, &ib, &hi, &a->gpu.ib, &a->gpu.ib_mem, &iinfo) != VK_SUCCESS || !iinfo.pMappedData) {
        dg_latch("D7 Sora's index buffer could not be made");
        return false;
    }
    memcpy(iinfo.pMappedData, a->idx, (size_t)a->nidx * 4);
    vmaFlushAllocation(c->vma, a->gpu.ib_mem, 0, VK_WHOLE_SIZE);
    LOG("[sora-draw] actor %d: %u textures + %u indices on the GPU\n", (int)(a - g_act), a->ntex, a->nidx);
    return true;
}

// Sora's own depth image, at least e (one for every target of e's size or smaller)
static bool depth_for(VkExtent2D e) {
    if (G.depth && G.depth_ext.width >= e.width && G.depth_ext.height >= e.height) return true;
    VkCtx *c = vk_ctx();
    if (G.depth) {
        if (G.depth_ext.width > e.width) e.width = G.depth_ext.width;
        if (G.depth_ext.height > e.height) e.height = G.depth_ext.height;
        bury(G.depth, G.depth_mem, G.depth_view, VK_NULL_HANDLE), G.depth = VK_NULL_HANDLE, G.depth_view = VK_NULL_HANDLE;
    }
    VkImageCreateInfo ic = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = DEPTH_FORMAT,
                            .extent = {e.width, e.height, 1}, .mipLevels = 1, .arrayLayers = 1, .samples = VK_SAMPLE_COUNT_1_BIT,
                            .tiling = VK_IMAGE_TILING_OPTIMAL, .usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT};
    VmaAllocationCreateInfo ai = {.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
    if (vmaCreateImage(c->vma, &ic, &ai, &G.depth, &G.depth_mem, NULL) != VK_SUCCESS) {
        G.depth = VK_NULL_HANDLE;
        dg_latch("D8 Sora's depth image (%ux%u) could not be created", e.width, e.height);
        return false;
    }
    VkImageViewCreateInfo vc = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = G.depth, .viewType = VK_IMAGE_VIEW_TYPE_2D,
                                .format = DEPTH_FORMAT, .subresourceRange = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1}};
    if (vkCreateImageView(c->device, &vc, NULL, &G.depth_view) != VK_SUCCESS) {
        bury(G.depth, G.depth_mem, VK_NULL_HANDLE, VK_NULL_HANDLE), G.depth = VK_NULL_HANDLE;
        return false;
    }
    G.depth_ext = e;
    return true;
}

static bool vb_for(unsigned s, VkDeviceSize need) {
    VkCtx *c = vk_ctx();
    if (G.vb[s].buf && G.vb[s].size >= need) return true;
    if (G.vb[s].buf) bury(VK_NULL_HANDLE, G.vb[s].mem, VK_NULL_HANDLE, G.vb[s].buf), G.vb[s].buf = VK_NULL_HANDLE;
    VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = need, .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT};
    VmaAllocationCreateInfo ai = {.usage = VMA_MEMORY_USAGE_AUTO,
                                  .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT};
    VmaAllocationInfo info;
    if (vmaCreateBuffer(c->vma, &bi, &ai, &G.vb[s].buf, &G.vb[s].mem, &info) != VK_SUCCESS || !info.pMappedData) {
        G.vb[s].buf = VK_NULL_HANDLE;
        dg_latch("D9 Sora's vertex buffer (%llu bytes) could not be made", (unsigned long long)need);
        return false;
    }
    G.vb[s].ptr = info.pMappedData, G.vb[s].size = need;
    return true;
}

// The camera relative to the feet f, column-major for GLSL: Vulkan projection (y down, depth 0..1) * the look-at view
// (GL style: the camera looks down -z), in double. fovy = the vertical view angle (rad), aspect = the picture's w / h.
static void build_mvp(const double eye[3], const double target[3], const double f[3], double fovy, double aspect, float out[16]) {
    double e[3] = {eye[0] - f[0], eye[1] - f[1], eye[2] - f[2]};
    double fw[3] = {target[0] - eye[0], target[1] - eye[1], target[2] - eye[2]};
    double l = sqrt(fw[0] * fw[0] + fw[1] * fw[1] + fw[2] * fw[2]);
    if (!(l > 1e-9)) fw[0] = 0, fw[1] = 0, fw[2] = 1, l = 1;
    for (int i = 0; i < 3; i++) fw[i] /= l;
    double rt[3] = {fw[1] * 0 - fw[2] * 1, fw[2] * 0 - fw[0] * 0, fw[0] * 1 - fw[1] * 0};   // fw x (0, 1, 0)
    l = sqrt(rt[0] * rt[0] + rt[1] * rt[1] + rt[2] * rt[2]);
    if (!(l > 1e-9)) rt[0] = 1, rt[1] = 0, rt[2] = 0, l = 1;   // (looking straight up or down)
    for (int i = 0; i < 3; i++) rt[i] /= l;
    double up[3] = {rt[1] * fw[2] - rt[2] * fw[1], rt[2] * fw[0] - rt[0] * fw[2], rt[0] * fw[1] - rt[1] * fw[0]};
    double V[4][4] = {{rt[0], rt[1], rt[2], -(rt[0] * e[0] + rt[1] * e[1] + rt[2] * e[2])},
                      {up[0], up[1], up[2], -(up[0] * e[0] + up[1] * e[1] + up[2] * e[2])},
                      {-fw[0], -fw[1], -fw[2], fw[0] * e[0] + fw[1] * e[1] + fw[2] * e[2]},
                      {0, 0, 0, 1}};
    double n = NEAR_M, fa = FAR_M, t = 1.0 / tan(fovy * 0.5);
    double P[4][4] = {{t / aspect, 0, 0, 0}, {0, -t, 0, 0}, {0, 0, fa / (n - fa), n * fa / (n - fa)}, {0, 0, -1, 0}};
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++) {
            double s = 0;
            for (int k = 0; k < 4; k++) s += P[r][k] * V[k][c];
            out[c * 4 + r] = (float)s;
        }
}

static bool gpu_up(void) {
    if (!G.init) {
        G.init = true;
        if (!gpu_init()) {
            G.failed = true;
            dg_latch("D2 Sora's draw pass could not be set up");
        }
    }
    return !G.failed;
}

static bool image_make(VkFormat f, uint32_t w, uint32_t h, uint32_t levels, VkImageUsageFlags usage, VkImage *img,
                       VmaAllocation *mem, VkImageView *view) {
    VkCtx *c = vk_ctx();
    VkImageCreateInfo ic = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = f,
                            .extent = {w, h, 1}, .mipLevels = levels, .arrayLayers = 1, .samples = VK_SAMPLE_COUNT_1_BIT,
                            .tiling = VK_IMAGE_TILING_OPTIMAL, .usage = usage};
    VmaAllocationCreateInfo ai = {.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
    if (vmaCreateImage(c->vma, &ic, &ai, img, mem, NULL) != VK_SUCCESS) return *img = VK_NULL_HANDLE, false;
    VkImageViewCreateInfo vc = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = *img, .viewType = VK_IMAGE_VIEW_TYPE_2D,
                                .format = f, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, levels, 0, 1}};
    if (vkCreateImageView(c->device, &vc, NULL, view) != VK_SUCCESS) {
        vmaDestroyImage(c->vma, *img, *mem), *img = VK_NULL_HANDLE;
        return false;
    }
    return true;
}

// Set 1 with the depth view depth (the dummy's: no scene depth) and the probe: the dummy's set, or the scene copy's set,
// made again only for a new copy view (a set a present in flight may use is never written again; the old one stays in
// the pool: a copy image changes only when the scene grows or changes format). NULL: none could be made.
static VkDescriptorSet set1_for(VkImageView depth) {
    VkImageView cv = G.scol_view ? G.scol_view : G.probe_view;   // (s323 fire) binding 3: the scene colour copy, else the probe
    if (cv != G.set1_scol) G.set1_dummy = G.set1_scene = VK_NULL_HANDLE, G.set1_scene_view = VK_NULL_HANDLE, G.set1_scol = cv;
    if (depth == G.dummy_view && G.set1_dummy) return G.set1_dummy;
    if (depth != G.dummy_view && G.set1_scene && G.set1_scene_view == depth) return G.set1_scene;
    VkCtx *c = vk_ctx();
    VkDescriptorSet s = VK_NULL_HANDLE;
    VkDescriptorSetAllocateInfo dai = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = G.pool,
                                       .descriptorSetCount = 1, .pSetLayouts = &G.dsl1};
    if (vkAllocateDescriptorSets(c->device, &dai, &s) != VK_SUCCESS) {
        static int said;
        if (!said++) LOG("[sora-draw] no descriptor set for the scene depth: drawn without it\n");
        return VK_NULL_HANDLE;
    }
    VkDescriptorImageInfo ii[3] = {{G.near_samp, depth, VK_IMAGE_LAYOUT_GENERAL}, {G.near_samp, G.probe_view, VK_IMAGE_LAYOUT_GENERAL},
                                   {G.near_samp, cv, VK_IMAGE_LAYOUT_GENERAL}};
    VkDescriptorBufferInfo bi = {G.ubo, 0, sizeof(BodyU)};
    VkWriteDescriptorSet w[4] = {
        {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = s, .dstBinding = 0, .descriptorCount = 1,
         .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &ii[0]},
        {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = s, .dstBinding = 1, .descriptorCount = 1,
         .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &ii[1]},
        {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = s, .dstBinding = 2, .descriptorCount = 1,
         .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, .pBufferInfo = &bi},
        {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = s, .dstBinding = 3, .descriptorCount = 1,
         .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &ii[2]}};
    vkUpdateDescriptorSets(c->device, 4, w, 0, NULL);
    if (depth == G.dummy_view) G.set1_dummy = s;
    else G.set1_scene = s, G.set1_scene_view = depth;
    return s;
}

// (s321 amd) The fresh sets of LoK's C4-off path (PERF_DEFAULT): slot s's pool is reset at its present's first use
// (sora_draw_hdr_fx_vk or sora_draw_present_vk: the slot's fence was waited, every set in it is done with). A pool
// holds FRESH_SETS sets: 1 per draw for set 0 + 1 for set 1 (Sora alone ~ 60 draws a present).
#define FRESH_SETS 4096
static void fresh_begin(unsigned s) {
    VkCtx *c = vk_ctx();
    G.fp_s = s;
    if (G.fp_n > G.fp_peak) G.fp_peak = G.fp_n;
    G.fp_n = 0;
    if (!G.fpool[s]) {
        VkDescriptorPoolSize psz[2] = {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, FRESH_SETS / 2 * 4},   // (s323 fire: set 1 has 3)
                                       {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, FRESH_SETS / 2}};
        VkDescriptorPoolCreateInfo dpi = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = FRESH_SETS,
                                          .poolSizeCount = 2, .pPoolSizes = psz};
        if (vkCreateDescriptorPool(c->device, &dpi, NULL, &G.fpool[s]) != VK_SUCCESS) {
            G.fpool[s] = VK_NULL_HANDLE;
            static int said;
            if (!said++) LOG("[sora-draw] drawperf: no pool for the fresh sets: the cached sets are bound instead\n");
        }
        return;
    }
    vkResetDescriptorPool(c->device, G.fpool[s], 0);
}
// A fresh copy of set like (layout dsl, bindings 0 .. nb - 1, one descriptor each) from this present's pool, for one draw;
// like itself when none can be had (counted in fp_miss, logged once).
static VkDescriptorSet fresh_set(VkDescriptorSetLayout dsl, VkDescriptorSet like, uint32_t nb) {
    VkCtx *c = vk_ctx();
    VkDescriptorSet s = VK_NULL_HANDLE;
    VkDescriptorSetAllocateInfo dai = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = G.fpool[G.fp_s],
                                       .descriptorSetCount = 1, .pSetLayouts = &dsl};
    if (!like || !G.fpool[G.fp_s] || vkAllocateDescriptorSets(c->device, &dai, &s) != VK_SUCCESS) {
        if (!G.fp_miss++) LOG("[sora-draw] drawperf: a fresh set could not be had (%u this present): the cached set is bound\n", G.fp_n);
        return like;
    }
    VkCopyDescriptorSet cp[4];
    for (uint32_t b = 0; b < nb && b < 4; b++)
        cp[b] = (VkCopyDescriptorSet){.sType = VK_STRUCTURE_TYPE_COPY_DESCRIPTOR_SET, .srcSet = like, .srcBinding = b,
                                      .dstSet = s, .dstBinding = b, .descriptorCount = 1};
    vkUpdateDescriptorSets(c->device, 0, NULL, nb < 4 ? nb : 4, cp);
    G.fp_n++;
    return s;
}
static bool fresh_on(void) { return !((K.perf < 0 ? PERF_DEFAULT : K.perf) & PERF_C4); }
// LoK's bind_draw_sets (C4 off): a fresh set 0 (a copy of s0), THEN a fresh set 1 (a copy of s1, at uoff), both G.layout
static void bind_draw_sets(VkCommandBuffer cb, VkDescriptorSet s0, VkDescriptorSet s1, uint32_t uoff) {
    VkDescriptorSet f0 = fresh_set(G.dsl, s0, 1), f1 = fresh_set(G.dsl1, s1, 4);   // (s323 fire: set 1 has 4 bindings)
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, G.layout, 0, 1, &f0, 0, NULL);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, G.layout, 1, 1, &f1, 1, &uoff);
}
// (sora_fx.h SoraFxPass.fresh1) the effects' fresh set 1: a copy of like from this present's pool
static VkDescriptorSet fx_fresh1(VkDescriptorSet like) { return fresh_set(G.dsl1, like, 4); }

// The dummy depth (1x1 R32F 0) and the probe, both cleared to 0 and kept in GENERAL, and set 1 (cb: outside rendering)
static bool aux_up(VkCommandBuffer cb) {
    if (G.aux_ready || G.aux_failed) return G.aux_ready;
    G.aux_failed = true;
    const VkImageUsageFlags u = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    if (!image_make(VK_FORMAT_R32_SFLOAT, 1, 1, 1, u, &G.dummy, &G.dummy_mem, &G.dummy_view) ||
        !image_make(VK_FORMAT_R16G16B16A16_SFLOAT, PROBE_W, PROBE_W, PROBE_LEVELS, u | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                    &G.probe, &G.probe_mem, &G.probe_view)) {
        LOG("[sora-draw] the light probe / depth dummy images could not be made: drawn unlit, without the scene depth\n");
        return false;
    }
    VkImageMemoryBarrier2 b[2];
    for (int i = 0; i < 2; i++)
        b[i] = (VkImageMemoryBarrier2){.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2, .srcStageMask = VK_PIPELINE_STAGE_2_NONE,
                                       .dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT, .dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
                                       .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, .newLayout = VK_IMAGE_LAYOUT_GENERAL,
                                       .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                                       .image = i ? G.probe : G.dummy,
                                       .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, i ? PROBE_LEVELS : 1, 0, 1}};
    VkDependencyInfo d = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 2, .pImageMemoryBarriers = b};
    vkCmdPipelineBarrier2(cb, &d);
    VkClearColorValue zero = {.float32 = {0, 0, 0, 0}};
    VkImageSubresourceRange r0 = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}, r1 = {VK_IMAGE_ASPECT_COLOR_BIT, 0, PROBE_LEVELS, 0, 1};
    vkCmdClearColorImage(cb, G.dummy, VK_IMAGE_LAYOUT_GENERAL, &zero, 1, &r0);
    vkCmdClearColorImage(cb, G.probe, VK_IMAGE_LAYOUT_GENERAL, &zero, 1, &r1);
    VkMemoryBarrier2 mb = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, .srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
                           .srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
                           .dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                           .dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_SHADER_SAMPLED_READ_BIT};
    VkDependencyInfo d2 = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .memoryBarrierCount = 1, .pMemoryBarriers = &mb};
    vkCmdPipelineBarrier2(cb, &d2);
    {   // (rev2 F3) the per-present uniform buffer: one BodyU per present slot, at the device's offset alignment
        VkDeviceSize al = vk_ctx()->props.limits.minUniformBufferOffsetAlignment;
        if (al < 16) al = 16;
        G.ubo_stride = (sizeof(BodyU) + al - 1) / al * al;
        VkBufferCreateInfo ub = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = G.ubo_stride * VB_SLOTS,
                                 .usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT};
        VmaAllocationCreateInfo ua = {.usage = VMA_MEMORY_USAGE_AUTO,
                                      .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT};
        VmaAllocationInfo uinfo;
        if (vmaCreateBuffer(vk_ctx()->vma, &ub, &ua, &G.ubo, &G.ubo_mem, &uinfo) != VK_SUCCESS || !uinfo.pMappedData) {
            G.ubo = VK_NULL_HANDLE;
            LOG("[sora-draw] the uniform buffer could not be made\n");
            return false;
        }
        G.ubo_ptr = uinfo.pMappedData;
        memset(G.ubo_ptr, 0, (size_t)(G.ubo_stride * VB_SLOTS));
    }
    if (!set1_for(G.dummy_view)) return false;
    G.aux_ready = true, G.aux_failed = false;
    LOG("[sora-draw] light probe %dx%d RGBA16F (%d levels) + scene depth binding ready\n", PROBE_W, PROBE_W, PROBE_LEVELS);
    return true;
}

// src may be blitted from (linear filter) into RGBA16F: checked once per format
static bool blit_from(VkFormat f) {
    for (int i = 0; i < G.nblit_ok; i++)
        if (G.blit_ok[i] == f) return true;
    VkFormatProperties fp;
    vkGetPhysicalDeviceFormatProperties(vk_ctx()->phys, f, &fp);
    const VkFormatFeatureFlags need = VK_FORMAT_FEATURE_BLIT_SRC_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
    bool ok = (fp.optimalTilingFeatures & need) == need;
    LOG("[sora-draw] light probe: the picture's format %d %s\n", (int)f, ok ? "can be averaged (linear blit)" : "cannot be blitted: no probe light");
    if (ok && G.nblit_ok < 4) G.blit_ok[G.nblit_ok++] = f;
    return ok;
}

// Where the camera c (eye, target, fovy) puts the point p (world) relative to feet f in the picture's rectangle to of
// aspect aspect: 1 + *x, *y swapchain pixels; 0 behind the camera
static int project(const double eye[3], const double target[3], float fovy, const double f[3], const float p[3], double aspect,
                   const int to[4], float *x, float *y) {
    float m[16], c[4];
    build_mvp(eye, target, f, fovy, aspect, m);
    for (int r = 0; r < 4; r++) c[r] = m[r] * p[0] + m[4 + r] * p[1] + m[8 + r] * p[2] + m[12 + r];
    if (!(c[3] > 0.05f)) return 0;
    *x = to[0] + (c[0] / c[3] * 0.5f + 0.5f) * to[2], *y = to[1] + (c[1] / c[3] * 0.5f + 0.5f) * to[3];
    return 1;
}

// (s320 lockon) sora_draw.h: this present's body camera (G.cam, set by sora_draw_present_vk, else the newest publish)
int sora_draw_project(const float w[3], const int to[4], float *x, float *y) {
    double eye[3], target[3];
    float fovy;
    bool ok = G.cam.ok;
    if (ok) memcpy(eye, G.cam.eye, sizeof eye), memcpy(target, G.cam.target, sizeof target), fovy = G.cam.fovy;
    else {
        plat_mutex_lock(&g_lock);
        ok = g_cam.ok, fovy = g_cam.fovy;
        memcpy(eye, g_cam.eye, sizeof eye), memcpy(target, g_cam.target, sizeof target);
        plat_mutex_unlock(&g_lock);
    }
    if (!ok || !(fovy > 0.01f && fovy < 3.0f) || to[2] <= 0 || to[3] <= 0) return 0;
    const double f[3] = {w[0], w[1], w[2]};
    const float p[3] = {0, 0, 0};
    return project(eye, target, fovy, f, p, (double)to[2] / (double)to[3], to, x, y);
}

// (s323 fire, J2: LoK's flamefront reads BotW's finished scene colour) the game's picture (the crop of src, the same one the
// probe reads) scaled into G.scol, only while the DLL's flame front is fresh (fire_get bit 2): none sent = no image, no copy
// (today's work). The body shader reads it at its pixel through ff3 (the picture's rectangle in the target).
static void scol_copy(VkCommandBuffer cb, VkImage src, VkImageLayout lay, VkFormat fmt, const int crop[4]) {
    G.scol_ok = false;
    float pl[8], ff[10];
    if (!(fire_get(pl, ff) & 2) || G.scol_failed || g_state != 1 || !src || crop[2] <= 0 || crop[3] <= 0 || !gpu_up() ||
        !aux_up(cb) || !blit_from(fmt))
        return;
    if (!G.scol) {
        if (!image_make(VK_FORMAT_R16G16B16A16_SFLOAT, SCOL_W, SCOL_H, 1, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                        &G.scol, &G.scol_mem, &G.scol_view)) {
            G.scol_failed = true, G.scol = VK_NULL_HANDLE, G.scol_view = VK_NULL_HANDLE;
            LOG("[sora-draw] flamefront: the scene colour copy (%dx%d RGBA16F) could not be made: no flames in front\n", SCOL_W, SCOL_H);
            return;
        }
        img_barrier(cb, G.scol, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_NONE, 0,
                    VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        LOG("[sora-draw] flamefront: scene colour copy %dx%d RGBA16F made (set 1 binding 3)\n", SCOL_W, SCOL_H);
    }
    // the picture's writes and the last presents' reads of the copy before the blit, the blit before the fragment reads
    VkMemoryBarrier2 mb = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, .srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                           .srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT, .dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
                           .dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT};
    VkDependencyInfo d = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .memoryBarrierCount = 1, .pMemoryBarriers = &mb};
    vkCmdPipelineBarrier2(cb, &d);
    VkImageBlit bl = {.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1},
                      .srcOffsets = {{crop[0], crop[1], 0}, {crop[0] + crop[2], crop[1] + crop[3], 1}},
                      .dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, .dstOffsets = {{0, 0, 0}, {SCOL_W, SCOL_H, 1}}};
    vkCmdBlitImage(cb, src, lay, G.scol, VK_IMAGE_LAYOUT_GENERAL, 1, &bl, VK_FILTER_LINEAR);
    mb.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT, mb.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    mb.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, mb.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
    vkCmdPipelineBarrier2(cb, &d);
    G.scol_ok = true;
    if (!G.scol_copies++)
        LOG("[sora-draw] flamefront: first scene colour copy, picture format %d, %dx%d px at %d %d\n", (int)fmt, crop[2], crop[3], crop[0], crop[1]);
}

void sora_draw_probe_vk(VkCommandBuffer cb, VkImage src, VkImageLayout lay, VkFormat fmt, int tex_w, int tex_h,
                        const int crop[4], const int to[4], int hdr, float white) {
    G.probe_ok = false;
    for (int i = 0; i < 4; i++) G.crop[i] = crop[i];
    G.tex_w = tex_w, G.tex_h = tex_h;
    G.white = white > 0.01f ? white : 1.0f;
    G.probe_srgb = fmt == VK_FORMAT_R8G8B8A8_UNORM || fmt == VK_FORMAT_B8G8R8A8_UNORM;   // (vk_hdr.c vk_hdr_encode's rule)
    (void)hdr;
    knobs();
    scol_copy(cb, src, lay, fmt, crop);   // (s323 fire, J2: only while a flame front is fresh)
    if (!K.light || g_state != 1 || !src || crop[2] <= 0 || crop[3] <= 0 || to[2] <= 0 || to[3] <= 0 || !gpu_up() || !aux_up(cb) ||
        !blit_from(fmt))
        return;
    // Sora's place on screen: his feet and 1.5 m above them under the newest camera, as the present will draw him
    double eye[3], target[3], feet[3];
    float fovy;
    plat_mutex_lock(&g_lock);
    const DrawActor *a = &g_act[g_body < g_nact ? g_body : 0];
    bool ok = g_cam.ok && a->snap.valid;
    for (int i = 0; i < 3; i++) eye[i] = g_cam.eye[i], target[i] = g_cam.target[i], feet[i] = a->snap.feet[i];
    fovy = g_cam.fovy;
    plat_mutex_unlock(&g_lock);
    const float p0[3] = {0, 0, 0}, p1[3] = {0, 1.5f, 0};
    float x0, y0, x1, y1;
    double aspect = (double)crop[2] / (double)crop[3];
    if (!ok || !project(eye, target, fovy, feet, p0, aspect, to, &x0, &y0) || !project(eye, target, fovy, feet, p1, aspect, to, &x1, &y1))
        return;
    // the square around him, 1.5 x his height on a side, in the picture's pixels (src), inside the crop
    float sx = (float)crop[2] / (float)to[2], sy = (float)crop[3] / (float)to[3];
    float cx = crop[0] + ((x0 + x1) * 0.5f - to[0]) * sx, cy = crop[1] + ((y0 + y1) * 0.5f - to[1]) * sy;
    float half = 0.75f * sqrtf((x1 - x0) * (x1 - x0) * sx * sx + (y1 - y0) * (y1 - y0) * sy * sy);
    if (half < 8) half = 8;
    int l = (int)floorf(cx - half), t = (int)floorf(cy - half), r = (int)ceilf(cx + half), b = (int)ceilf(cy + half);
    if (l < crop[0]) l = crop[0];
    if (t < crop[1]) t = crop[1];
    if (r > crop[0] + crop[2]) r = crop[0] + crop[2];
    if (b > crop[1] + crop[3]) b = crop[1] + crop[3];
    if (r - l < 4 || b - t < 4) return;
    // the picture's writes and the last present's probe reads before the blits; then level by level down to 2x2
    VkMemoryBarrier2 mb = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, .srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                           .srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT, .dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
                           .dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT};
    VkDependencyInfo d = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .memoryBarrierCount = 1, .pMemoryBarriers = &mb};
    vkCmdPipelineBarrier2(cb, &d);
    VkImageBlit bl = {.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, .srcOffsets = {{l, t, 0}, {r, b, 1}},
                      .dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, .dstOffsets = {{0, 0, 0}, {PROBE_W, PROBE_W, 1}}};
    vkCmdBlitImage(cb, src, lay, G.probe, VK_IMAGE_LAYOUT_GENERAL, 1, &bl, VK_FILTER_LINEAR);
    mb.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT, mb.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    for (uint32_t lv = 1; lv < PROBE_LEVELS; lv++) {
        vkCmdPipelineBarrier2(cb, &d);
        int s0 = PROBE_W >> (lv - 1), s1 = PROBE_W >> lv;
        VkImageBlit h = {.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, lv - 1, 0, 1}, .srcOffsets = {{0, 0, 0}, {s0, s0, 1}},
                         .dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, lv, 0, 1}, .dstOffsets = {{0, 0, 0}, {s1, s1, 1}}};
        vkCmdBlitImage(cb, G.probe, VK_IMAGE_LAYOUT_GENERAL, G.probe, VK_IMAGE_LAYOUT_GENERAL, 1, &h, VK_FILTER_LINEAR);
    }
    mb.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, mb.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
    vkCmdPipelineBarrier2(cb, &d);
    G.probe_ok = true;
    if (!G.probes++)
        LOG("[sora-draw] light probe: first one, picture format %d (%s, white %.3f of the HUD's), %dx%d px around %.0f %.0f of "
            "%dx%d\n", (int)fmt, G.probe_srgb ? "sRGB codes in UNORM" : hdr ? "HDR float, HUD-relative" : "linear", G.white,
            r - l, b - t, cx, cy, tex_w, tex_h);
}

// ================================================================== (s319) the drop shadow
// The mask image (SHADOW_W square D32F), its set 0 (the body's texture layout: one sampler, nearest, clamped) and its
// pipeline; made once, on the first present that wants a shadow. false: no shadow (ever, after a failure).
static bool shadow_up(void) {
    if (G.sh_ready || G.sh_failed) return G.sh_ready;
    G.sh_failed = true;
    VkCtx *c = vk_ctx();
    for (int j = 0; j < SHADOW_MAX; j++) {   // (s321 e1: SHADOW_MAX masks, 64 KB each)
        VkImageCreateInfo ic = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = DEPTH_FORMAT,
                                .extent = {SHADOW_W, SHADOW_W, 1}, .mipLevels = 1, .arrayLayers = 1, .samples = VK_SAMPLE_COUNT_1_BIT,
                                .tiling = VK_IMAGE_TILING_OPTIMAL,
                                .usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT};
        VmaAllocationCreateInfo ai = {.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
        if (vmaCreateImage(c->vma, &ic, &ai, &G.smask[j], &G.smask_mem[j], NULL) != VK_SUCCESS) {
            G.smask[j] = VK_NULL_HANDLE;
            LOG("[sora-draw] shadow mask image %d could not be made: no shadow\n", j);
            return false;
        }
        VkImageViewCreateInfo vc = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = G.smask[j], .viewType = VK_IMAGE_VIEW_TYPE_2D,
                                    .format = DEPTH_FORMAT, .subresourceRange = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1}};
        VkDescriptorSetAllocateInfo dai = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = G.pool,
                                           .descriptorSetCount = 1, .pSetLayouts = &G.dsl};
        if (vkCreateImageView(c->device, &vc, NULL, &G.smask_view[j]) != VK_SUCCESS ||
            vkAllocateDescriptorSets(c->device, &dai, &G.smask_set[j]) != VK_SUCCESS) {
            LOG("[sora-draw] shadow mask view / set %d could not be made: no shadow\n", j);
            return false;   // (the images are kept: freed with the process)
        }
        VkDescriptorImageInfo ii = {G.near_samp, G.smask_view[j], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkWriteDescriptorSet w = {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = G.smask_set[j], .dstBinding = 0,
                                  .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &ii};
        vkUpdateDescriptorSets(c->device, 1, &w, 0, NULL);
    }
    G.mask_pipe = make_pipeline_kind(VK_FORMAT_UNDEFINED, false, 0, PK_MASK);
    if (!G.mask_pipe) return false;
    G.sh_ready = true, G.sh_failed = false;
    LOG("[sora-draw] shadow ready: %d masks %dx%d D32F over %.1f m, height %.1f .. %.1f m\n", SHADOW_MAX, SHADOW_W, SHADOW_W,
        2 * SHADOW_HALF, SHADOW_YLO, SHADOW_YHI);
    return true;
}

// Is a group of actor a drawn this frame (the body pass's own choice: weapon shown, the picked alt blade)?
static bool group_drawn(const DrawActor *a, uint32_t g) {
    const MGroup *gr = &a->groups[g];
    if (gr->tex >= a->ntex || gr->first + gr->n > a->nidx) return false;
    if (a->gpu.hide_weapon && (gr->attr & ATTR_WEAPON)) return false;
    if (!K.crown && sora_crown_group(gr->attr, a->tex[gr->tex].w, a->tex[gr->tex].h)) return false;   // (s321 padfind)
    if ((gr->attr & ATTR_WEAPON) && ATTR_ALT(gr->attr)) {
        uint32_t ch = a->gchain[g], want = a->gpu.blade[ch] ? a->gpu.blade[ch] : ch + 1;
        if (ATTR_ALT(gr->attr) != want) return false;
    }
    return true;
}

// Pass 1 (outside any rendering): actor a seen from below into the mask (sora_shadow_mask_vs.vert), every drawn group,
// alpha-tested at 0.5; leaves the mask readable by the decal's fragment shader. (s321 e1) j = the mask (0..SHADOW_MAX-1).
static void shadow_mask(VkCommandBuffer cb, const DrawActor *a, VkBuffer vb, VkDeviceSize vo, const BodyPC *base, int j) {
    img_barrier(cb, G.smask[j], VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0,   // (WAR: the last present's decal reads)
                VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);
    VkRenderingAttachmentInfo da = {.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = G.smask_view[j],
                                    .imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                                    .storeOp = VK_ATTACHMENT_STORE_OP_STORE, .clearValue = {.depthStencil = {1.0f, 0}}};
    VkRenderingInfo ri = {.sType = VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = {{0, 0}, {SHADOW_W, SHADOW_W}},
                          .layerCount = 1, .pDepthAttachment = &da};
    vkCmdBeginRendering(cb, &ri);
    VkViewport vp = {0, 0, SHADOW_W, SHADOW_W, 0, 1};
    VkRect2D sc = {{0, 0}, {SHADOW_W, SHADOW_W}};
    vkCmdSetViewport(cb, 0, 1, &vp);
    vkCmdSetScissor(cb, 0, 1, &sc);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, G.mask_pipe);
    BodyPC pc = *base;
    memset(pc.mvp, 0, sizeof pc.mvp);
    pc.mvp[0] = 1.0f / SHADOW_HALF, pc.mvp[1] = SHADOW_YLO, pc.mvp[2] = 1.0f / (SHADOW_YHI - SHADOW_YLO);
    pc.k[0] = 0.5f;
    vkCmdPushConstants(cb, G.layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof pc, &pc);
    vkCmdBindVertexBuffers(cb, 0, 1, &vb, &vo);
    vkCmdBindIndexBuffer(cb, a->gpu.ib, 0, VK_INDEX_TYPE_UINT32);
    for (uint32_t g = 0; g < a->ngroups; g++) {
        if (!group_drawn(a, g)) continue;
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, G.layout, 0, 1, &a->gpu.set[a->groups[g].tex], 0, NULL);
        vkCmdDrawIndexed(cb, a->groups[g].n, 1, a->groups[g].first, 0, 0);
    }
    vkCmdEndRendering(cb);
    img_barrier(cb, G.smask[j], VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
}

// The decal's scissor: the window rectangle of its box (x, z within SHADOW_HALF of the feet, from DROP below them to
// SHADOW_YHI above) under the present's camera, inside to; the whole of to when a corner is behind the camera.
static VkRect2D shadow_rect(const double feet[3], double aspect, const int to[4]) {
    VkRect2D all = {{to[0], to[1]}, {(uint32_t)to[2], (uint32_t)to[3]}};
    float lo[2] = {1e30f, 1e30f}, hi[2] = {-1e30f, -1e30f};
    for (int i = 0; i < 8; i++) {
        float p[3] = {i & 1 ? SHADOW_HALF : -SHADOW_HALF, i & 2 ? SHADOW_YHI : -K.sh_drop, i & 4 ? SHADOW_HALF : -SHADOW_HALF}, x, y;
        if (!project(G.cam.eye, G.cam.target, G.cam.fovy, feet, p, aspect, to, &x, &y)) return all;
        lo[0] = fminf(lo[0], x), lo[1] = fminf(lo[1], y), hi[0] = fmaxf(hi[0], x), hi[1] = fmaxf(hi[1], y);
    }
    int l = (int)fmaxf(floorf(lo[0]) - 2, (float)to[0]), t = (int)fmaxf(floorf(lo[1]) - 2, (float)to[1]);
    int r = (int)fminf(ceilf(hi[0]) + 2, (float)(to[0] + to[2])), b = (int)fminf(ceilf(hi[1]) + 2, (float)(to[1] + to[3]));
    if (r <= l || b <= t) return (VkRect2D){{to[0], to[1]}, {0, 0}};
    return (VkRect2D){{l, t}, {(uint32_t)(r - l), (uint32_t)(b - t)}};
}

int sora_draw_scene_wanted(void) { return g_state == 1 && !G.failed && plat_now_ns() - g_pub_ns < STALE_NS; }

int sora_draw_present_want(void) {
    // (no world yet = no draw: before a save's first world frame the player sits at the origin under a default camera)
    if (g_state != 1 || G.failed || plat_now_ns() - g_pub_ns > STALE_NS || frame_step_world_us() < 0) return 0;
    int want = 0;
    plat_mutex_lock(&g_lock);
    for (int i = 0; i < g_nact && !want; i++) want = g_act[i].snap.valid && g_cam.ok;
    plat_mutex_unlock(&g_lock);
    return want;
}

const char *sora_draw_shot_due(void) {
    static int init;
    static double at[16];
    static unsigned n;
    static char dir[MAX_PATH], path[MAX_PATH + 64];
    if (!init) {
        init = 1;
        const char *e = cfg_get("TOTK_SORA_SHOT_AT"), *d = cfg_get("TOTK_SORA_SHOT_DIR");
        for (const char *p = e; p && *p && n < 16;) {
            char *end;
            double s = strtod(p, &end);
            if (end == p) break;
            at[n++] = s;
            p = *end == ',' ? end + 1 : end;
        }
        snprintf(dir, sizeof dir, "%s", d && *d ? d : ".");
        if (n) LOG("[sora-draw] %u test shots at world clock %s s, into %s\n", n, e, dir);
    }
    int64_t w = frame_step_world_us();
    if (G.shots_done >= n || !G.drawn || w < 0) return NULL;
    double t = (double)w / 1e6;
    if (t < at[G.shots_done]) return NULL;
    snprintf(path, sizeof path, "%s/sora_w%gs.png", dir, at[G.shots_done]);
    G.shots_done++;
    LOG("[sora-draw] test shot %s at world %.2f s, drawn frame %llu\n", path, t, (unsigned long long)G.drawn);
    return path;
}

// ---- (s321 ghost) BotW s48's water ghost (Sora in BotW runtime/sora_draw.c passes 2 + 3): an actor with a ghost alpha
// (sora_draw_actor_ghost, the driver's: while he wades or swims) is drawn twice more where the scene hides it: first
// depth only (PK_GHOST: the body shader keeps ONLY the hidden fragments, k.y >= 2), then colour at its ghost alpha with
// the blended pipeline (depth test LESS_OR_EQUAL against that prepass: only the nearest hidden surface, no X-ray of his
// own inner layers). Every group in both passes (BotW: no opaque / blended split), alpha cut 0.5 as BotW's. Only with
// this frame's scene depth and never in screen mode (BotW: depth mode > 0). No actor with a ghost = no call, no pipeline.
static struct { VkFormat fmt; int layer; VkPipeline p; } g_ghp[3];
static uint64_t g_gh_draws;   // presents that drew a ghost (the diag line)
static float g_gh_logged = -1;
static VkPipeline ghost_pipe(VkFormat fmt, int layer) {
    int n = (int)(sizeof g_ghp / sizeof g_ghp[0]), i = 0;
    for (; i < n; i++)
        if (g_ghp[i].p && g_ghp[i].fmt == fmt && g_ghp[i].layer == layer) return g_ghp[i].p;
    for (i = 0; i < n - 1 && g_ghp[i].p; i++) {}
    g_ghp[i].fmt = fmt, g_ghp[i].layer = layer;   // (a dropped one is leaked, as pipes_for)
    g_ghp[i].p = make_pipeline_kind(fmt, false, layer, PK_GHOST);
    if (g_ghp[i].p) LOG("[sora-draw] ghost pipeline for colour format %d\n", fmt);
    return g_ghp[i].p;
}
static void ghost_passes(VkCommandBuffer cb, VkFormat fmt, int layer, VkPipeline blended, int nact, BodyPC *pc, VkBuffer vb,
                         const VkDeviceSize *vo, bool fresh, VkDescriptorSet set1, uint32_t uoff) {
    float first = 0;
    for (int i = 0; i < nact && !(first > 0.004f); i++)
        if (g_act[i].gpu.valid && g_act[i].gpu.ghost > 0.004f) first = g_act[i].gpu.ghost;
    if (!(first > 0.004f) || !blended) {
        if (g_gh_logged > 0) LOG("[sora-draw] ghost: off\n"), g_gh_logged = 0;
        return;
    }
    VkPipeline pre = ghost_pipe(fmt, layer);
    if (!pre) return;
    if (g_gh_logged != first) LOG("[sora-draw] ghost: on, alpha %.2f (parts the scene hides)\n", first), g_gh_logged = first;
    g_gh_draws++;
    for (int pass = 2; pass < 4; pass++) {
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pass == 2 ? pre : blended);
        for (int i = 0; i < nact; i++) {
            const DrawActor *a = &g_act[i];
            if (!a->gpu.valid || !(a->gpu.ghost > 0.004f)) continue;
            BodyPC q = pc[i];
            q.k[0] = 0.5f, q.k[1] = 2.0f + a->gpu.ghost;   // (the shader: k.y >= 2 = a ghost pass, its alpha k.y - 2)
            vkCmdPushConstants(cb, G.layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(BodyPC), &q);
            vkCmdBindVertexBuffers(cb, 0, 1, &vb, &vo[i]);
            vkCmdBindIndexBuffer(cb, a->gpu.ib, 0, VK_INDEX_TYPE_UINT32);
            for (uint32_t g = 0; g < a->ngroups; g++) {
                const MGroup *gr = &a->groups[g];
                if (!group_drawn(a, g)) continue;
                if (fresh) bind_draw_sets(cb, a->gpu.set[gr->tex], set1, uoff);
                else vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, G.layout, 0, 1, &a->gpu.set[gr->tex], 0, NULL);
                vkCmdDrawIndexed(cb, gr->n, 1, gr->first, 0, 0);
            }
        }
    }
}

// (s328 savepic) thumb = 1: the same body pass into TotK's save picture (sora_draw_thumb_vk): no drop shadow, no ghost,
// no KH2 effects, not counted as a drawn present (G.drawn, the proof line); the caller gives a slot of its own.
static int body_pass(VkCommandBuffer cb, unsigned slot, VkImageView target, VkFormat fmt, VkExtent2D ext, const int to[4],
                     int pic_w, int pic_h, int layer, int clear, int thumb);
int sora_draw_present_vk(VkCommandBuffer cb, unsigned slot, VkImageView target, VkFormat fmt, VkExtent2D ext,
                         const int to[4], int pic_w, int pic_h, int layer, int clear) {
    return body_pass(cb, slot, target, fmt, ext, to, pic_w, pic_h, layer, clear, 0);
}
static int body_pass(VkCommandBuffer cb, unsigned slot, VkImageView target, VkFormat fmt, VkExtent2D ext, const int to[4],
                     int pic_w, int pic_h, int layer, int clear, int thumb) {
    uint64_t t0 = plat_now_ns();
    G.calls++;
    dig();
    if (G.failed || g_state != 1 || !target || to[2] <= 0 || to[3] <= 0 || pic_w <= 0 || pic_h <= 0) return 0;
    // the newest published frame of every actor, and the camera it was skinned with
    plat_mutex_lock(&g_lock);
    int nact = g_nact, any = 0;
    for (int i = 0; i < nact; i++) {
        DrawActor *a = &g_act[i];
        a->gpu.valid = a->snap.valid;
        if (!a->snap.valid) continue;
        if (a->snap.fresh) {
            float *t = a->gpu.vb;
            a->gpu.vb = a->snap.vb, a->snap.vb = t, a->snap.fresh = false;
        }
        memcpy(a->gpu.feet, a->snap.feet, sizeof a->gpu.feet);
        memcpy(a->gpu.tint, a->snap.tint, sizeof a->gpu.tint);
        a->gpu.hide_weapon = a->snap.hide_weapon;
        a->gpu.blade[0] = a->snap.blade[0], a->gpu.blade[1] = a->snap.blade[1];
        a->gpu.ghost = a->snap.ghost;   // (s321 ghost)
        a->gpu.shadow = a->sh.set && a->sh.strength > 0;   // (s321 e1: game thread value, a torn read = one frame)
        any = 1;
    }
    uint64_t skin_ns = g_skin_ns, skins = g_skins;
    G.cam.ok = g_cam.ok, G.cam.fovy = g_cam.fovy;
    memcpy(G.cam.eye, g_cam.eye, sizeof G.cam.eye), memcpy(G.cam.target, g_cam.target, sizeof G.cam.target);
    const int scr = g_scr.on;   // (s321 menus: screen mode, its mask)
    float smask[4];
    memcpy(smask, g_scr.mask, sizeof smask);
    plat_mutex_unlock(&g_lock);
    if (G.cam_held == slot % VB_SLOTS + 1 && !scr) G.cam = G.cam_pre;   // (s319 fxhdr: the float picture's camera, sora_draw_hdr_fx_vk)
    G.cam_held = 0;
    if (!any || !G.cam.ok) return 0;
    // (s328 savepic2, review328b L3) the save picture sets nothing up: only after the screen's draw did (else a failure
    // there would latch G.failed and the diag for his normal draw)
    if (thumb && (!G.init || G.failed || !G.aux_ready)) return 0;
    if (!gpu_up()) return 0;
    if (!aux_up(cb)) {
        G.failed = true;
        dg_latch("D2 Sora's light probe / scene depth binding could not be set up");
        return 0;
    }
    knobs();
    // (s321 amd) this slot's fresh-set pool: reset here unless sora_draw_hdr_fx_vk already did in this present
    if (!(G.fp_hdr == G.calls && G.fp_hdr_s == slot % VB_SLOTS)) fresh_begin(slot % VB_SLOTS);
    G.fp_hdr = 0;
    // (step 7) the scene depth: the replay's latest copy, when it is this frame's or the one before (the present's
    // frame count at most 3 past the copy's) and its camera was read. (s333 tselfie3) A camera picture: also the last
    // copy when it was made for the last pose (sora_savepic.h sora_scene_depth_ok; t_campic only, the screen as before)
    SoraScene scn;
    int scene_on = 0;
    VkImageView dview = G.dummy_view;
    t_scene_on = 0, t_scene_shape = 0;
    if (!scr && sora_scene_get(&scn)) {   // (s321 menus: none in screen mode: the menu's picture is not the world)
        uint64_t f = __atomic_load_n(&gfx_counters.frames, __ATOMIC_RELAXED);
        // (s334 tphoto, review333c S1) a camera picture of another shape than the scene (ultrawide: the middle 16:9 of
        // the view, run uw2) would sample the depth at the wrong place: none (t_campic only; the screen as before)
        if (t_campic && G.tex_w > 0 && G.tex_h > 0 && !sora_campic_shape_ok(scn.w, scn.h, (uint32_t)G.tex_w, (uint32_t)G.tex_h))
            t_scene_shape = 1;
        if (!t_scene_shape && scn.lin_ok && scn.w && scn.h && G.tex_w > 0 && G.tex_h > 0 &&
            (t_campic ? sora_scene_depth_ok(f - scn.frame, 1, scn.ns, g_pub_ns) : f - scn.frame <= 3))
            dview = scn.view, scene_on = 1;
        else G.scene_stale++;
    }
    VkDescriptorSet set1 = set1_for(dview);
    if (!set1 && scene_on) set1 = set1_for(G.dummy_view), scene_on = 0;
    if (!set1) return 0;
    t_scene_on = scene_on;
    VkDeviceSize need = 0;
    for (int i = 0; i < nact; i++) {
        DrawActor *a = &g_act[i];
        if (!a->gpu.valid) continue;
        if (thumb && !a->gpu.init) { a->gpu.valid = false; continue; }   // (s328 savepic2: the screen's draw makes its textures)
        if (!a->gpu.init) a->gpu.init = true, a->gpu.failed = !actor_gpu_init(cb, a);
        if (a->gpu.failed) a->gpu.valid = false;
        else need += (VkDeviceSize)a->nverts * VB_F * sizeof(float);
    }
    const VkPipeline *P = need ? pipes_for(fmt, layer) : NULL;
    unsigned s = slot % VB_SLOTS;
    if (!P || !depth_for(ext) || !vb_for(s, need)) return 0;
    VkDeviceSize vo[SORA_DRAW_ACTORS], at = 0;
    for (int i = 0; i < nact; i++) {
        DrawActor *a = &g_act[i];
        if (!a->gpu.valid) continue;
        vo[i] = at;
        memcpy((uint8_t *)G.vb[s].ptr + at, a->gpu.vb, (size_t)a->nverts * VB_F * sizeof(float));
        at += (VkDeviceSize)a->nverts * VB_F * sizeof(float);
    }
    vmaFlushAllocation(vk_ctx()->vma, G.vb[s].mem, 0, at);
    double fx_o[3];   // (s319 fx) KH2's effects (sora_fx_win.c): their textures + this slot's vertices, outside the rendering
    const int fx_n = thumb ? 0 : sora_fx_prepare_vk(cb, s, fx_o);   // (s328 savepic: none in the save picture)
    {   // (step 7) the replay's depth copy (an earlier submission) and the probe's blits, before the fragment reads
        VkMemoryBarrier2 mb = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, .srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                               .srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT, .dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                               .dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT};
        VkDependencyInfo d = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .memoryBarrierCount = 1, .pMemoryBarriers = &mb};
        vkCmdPipelineBarrier2(cb, &d);
    }

    // (s319) the drop shadow's actor: the body (Sora), else the first drawn actor; drawn only with this frame's scene depth
    int sb = g_body < nact && g_act[g_body].gpu.valid ? g_body : -1;
    for (int i = 0; i < nact && sb < 0; i++)
        if (g_act[i].gpu.valid) sb = i;
    // (s321 e1, LoK's per-actor shadow) + every other drawn actor the driver gave one (sora_draw_actor_shadow strength > 0),
    // by actor id, at most SHADOW_MAX in all; none given = exactly the body's alone, as before
    int shl[SHADOW_MAX], nsh = 0;
    if (sb >= 0) shl[nsh++] = sb;
    for (int i = 0; i < nact && sb >= 0 && nsh < SHADOW_MAX; i++)
        if (i != sb && g_act[i].gpu.valid && g_act[i].gpu.shadow) shl[nsh++] = i;
    const bool shadow = !thumb && K.shadow && scene_on && !scr && sb >= 0 && P[2] && shadow_up();
    if (shadow && nsh != G.sh_last_n) {
        char ids[96];
        int o = 0;
        for (int j = 0; j < nsh && o < (int)sizeof ids - 16; j++)
            o += snprintf(ids + o, sizeof ids - (size_t)o, "%s%d%s", j ? ", " : "", shl[j], shl[j] == g_body ? " body" : "");
        ids[o] = 0;
        LOG("[sora-draw] drop shadows: %d actor%s (%s)\n", nsh, nsh == 1 ? "" : "s", ids);
        G.sh_last_n = nsh;
    }
    img_barrier(cb, G.depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);
    BodyPC pc[SORA_DRAW_ACTORS];
    const bool srgb = fmt == VK_FORMAT_B8G8R8A8_SRGB || fmt == VK_FORMAT_R8G8B8A8_SRGB || fmt == VK_FORMAT_A8B8G8R8_SRGB_PACK32 ||
                      t_pv_lin;   // (s334 tphoto2: the preview's linear mode writes linear values, as into an sRGB target)
    const double aspect = (double)pic_w / (double)pic_h;
    // (step 7) the camera's axes in the world (build_mvp's), for the light's direction and the normals' facing
    double fw[3] = {G.cam.target[0] - G.cam.eye[0], G.cam.target[1] - G.cam.eye[1], G.cam.target[2] - G.cam.eye[2]};
    double fl = sqrt(fw[0] * fw[0] + fw[1] * fw[1] + fw[2] * fw[2]);
    if (!(fl > 1e-9)) fw[0] = 0, fw[1] = 0, fw[2] = 1, fl = 1;
    for (int k = 0; k < 3; k++) fw[k] /= fl;
    double rt[3] = {-fw[2], 0, fw[0]}, rl = sqrt(rt[0] * rt[0] + rt[2] * rt[2]);
    if (!(rl > 1e-9)) rt[0] = 1, rt[2] = 0, rl = 1;
    rt[0] /= rl, rt[2] /= rl;
    double up[3] = {rt[1] * fw[2] - rt[2] * fw[1], rt[2] * fw[0] - rt[0] * fw[2], rt[0] * fw[1] - rt[1] * fw[0]};
    // the scene texel of a window pixel: through the crop into the window texture, scaled to the scene's size
    float zm[4] = {0, 0, 0, 0};
    if (scene_on) {
        double kx = (double)G.crop[2] / to[2], ky = (double)G.crop[3] / to[3];
        double tx = (double)scn.w / G.tex_w, ty = (double)scn.h / G.tex_h;
        zm[0] = (float)(kx * tx), zm[1] = (float)(ky * ty);
        zm[2] = (float)((G.crop[0] - to[0] * kx) * tx), zm[3] = (float)((G.crop[1] - to[1] * ky) * ty);
    }
    for (int i = 0; i < nact; i++) {
        const DrawActor *a = &g_act[i];
        if (!a->gpu.valid) continue;
        memset(&pc[i], 0, sizeof pc[i]);
        build_mvp(G.cam.eye, G.cam.target, a->gpu.feet, G.cam.fovy, aspect, pc[i].mvp);
        memcpy(pc[i].t, a->gpu.tint, sizeof pc[i].t);
        pc[i].o[0] = srgb ? 1.0f : 0.0f;
        pc[i].o[1] = K.light ? 1.0f : 0.0f, pc[i].o[2] = G.white, pc[i].o[3] = G.probe_ok ? 1.0f : 0.0f;
        pc[i].k[2] = (float)scene_on, pc[i].k[3] = K.bias;
        for (int k = 0; k < 3; k++) pc[i].q[k] = (float)(G.cam.eye[k] - a->gpu.feet[k]);
    }
    // (rev2 F3) what every actor shares: the uniform block of this present slot (its fence was waited, like the slot's
    // vertex buffer)
    BodyU *U = (BodyU *)((uint8_t *)G.ubo_ptr + G.ubo_stride * s);
    memset(U, 0, sizeof *U);
    memcpy(U->zm, zm, sizeof zm);
    if (scene_on) memcpy(U->zl, scn.lin, sizeof U->zl), U->zs[0] = (float)scn.w, U->zs[1] = (float)scn.h;
    U->zs[2] = K.tint, U->zs[3] = K.tint_max;   // (s319) the light's colour
    for (int k = 0; k < 3; k++) U->cr[k] = (float)rt[k], U->cu[k] = (float)up[k], U->cb[k] = (float)-fw[k];
    U->lp[0] = K.expo, U->lp[1] = K.lmin, U->lp[2] = K.lmax, U->lp[3] = G.probe_srgb ? 1.0f : 0.0f;
    U->lq[0] = K.amb, U->lq[1] = K.key, U->lq[2] = 1.5f, U->lq[3] = G.white;   // (gradient pull 1.5: GUESS)
    {   // (s321 light) the DLL's time-of-day block (style 0 = none)
        float lb[16];
        light_block_get(lb);
        memcpy(U->l0, lb, sizeof U->l0), memcpy(U->l1, lb + 4, sizeof U->l1);
        memcpy(U->l2, lb + 8, sizeof U->l2), memcpy(U->l3, lb + 12, sizeof U->l3);
    }
    if (!scr) {   // (s323 fire) LoK's firelight + flamefront (not the screen mode's camera, as LoK's Game Over camera); none = all 0
        float pl[8], ff[10];
        const int fr = fire_get(pl, ff);
        if (fr & 1) {
            for (int k = 0; k < 3; k++) U->pl0[k] = (float)((double)pl[k] - G.cam.eye[k]);
            U->pl0[3] = pl[3], memcpy(U->pl1, pl + 4, sizeof U->pl1);
        }
        if ((fr & 2) && G.scol_ok && scene_on) {   // (LoK: strength 0 without the scene colour; LoK's shader also needs the scene depth)
            for (int j = 0; j < 2; j++) {
                if (!(ff[j * 4 + 3] > 0)) continue;
                float *o = j ? U->ff1 : U->ff0;
                for (int k = 0; k < 3; k++) o[k] = (float)((double)ff[j * 4 + k] - G.cam.eye[k]);
                o[3] = ff[j * 4 + 3];
            }
            U->ff2[0] = ff[8], U->ff2[1] = ff[9];
            for (int k = 0; k < 4; k++) U->ff3[k] = (float)to[k];
        }
        static int said_fire = -1;
        const int now_fire = (fr & 1) | ((fr & 2) && U->ff2[0] > 0 ? 2 : 0);
        if (now_fire != said_fire) {
            said_fire = now_fire;
            LOG("[sora-draw] fire: point light %s, flame front %s%s\n", now_fire & 1 ? "on" : "off", now_fire & 2 ? "on" : "off",
                (fr & 2) && !(now_fire & 2) ? (!G.scol_ok ? " (no scene colour copy this present)" : " (no scene depth this present)") : "");
        }
    }
    const uint32_t uoff = (uint32_t)(G.ubo_stride * s);
    // (s319) the shadow: pass 1 now (outside the rendering), its decal push block for pass 2; (s321 e1) one mask + decal per
    // shadowed actor (shl[]), the uniform block's shadow values are shared (Sora's look)
    BodyPC spc[SHADOW_MAX];
    VkRect2D srect[SHADOW_MAX];
    memset(srect, 0, sizeof srect);
    if (shadow) {
        for (int j = 0; j < nsh; j++) {
            const DrawActor *a = &g_act[shl[j]];
            shadow_mask(cb, a, G.vb[s].buf, vo[shl[j]], &pc[shl[j]], j);
            spc[j] = pc[shl[j]];   // (its q: the eye relative to the shadow actor's feet)
            srect[j] = shadow_rect(a->gpu.feet, aspect, to);
        }
        float ty = tanf(G.cam.fovy * 0.5f);
        U->s0[0] = ty * (float)aspect, U->s0[1] = ty, U->s0[2] = (float)to[0], U->s0[3] = (float)to[1];
        U->s1[0] = (float)to[2], U->s1[1] = (float)to[3], U->s1[2] = SHADOW_HALF, U->s1[3] = SHADOW_YLO;
        U->s2[0] = SHADOW_YHI, U->s2[1] = K.sh_alpha, U->s2[2] = K.sh_fade, U->s2[3] = K.sh_min;
        U->s3[0] = K.sh_drop, U->s3[1] = K.sh_blur, U->s3[2] = K.sh_blur_k, U->s3[3] = (float)K.shadow;
        U->s4[0] = K.sh_radius, U->s4[1] = 0.35f, U->s4[2] = K.sh_blob;   // (the blob's min_scale: Sora in BotW's)
    }
    vmaFlushAllocation(vk_ctx()->vma, G.ubo_mem, G.ubo_stride * s, G.ubo_stride);
    VkRenderingAttachmentInfo ca = {.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = target,
                                    .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                                    .loadOp = clear ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD,
                                    .storeOp = VK_ATTACHMENT_STORE_OP_STORE};
    VkRenderingAttachmentInfo da = {.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = G.depth_view,
                                    .imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                                    .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, .storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
                                    .clearValue = {.depthStencil = {1.0f, 0}}};
    VkRenderingInfo ri = {.sType = VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = {{0, 0}, ext}, .layerCount = 1,
                          .colorAttachmentCount = 1, .pColorAttachments = &ca, .pDepthAttachment = &da};
    vkCmdBeginRendering(cb, &ri);
    VkViewport vp = {(float)to[0], (float)to[1], (float)to[2], (float)to[3], 0, 1};
    VkRect2D sc = {{to[0], to[1]}, {(uint32_t)to[2], (uint32_t)to[3]}};
    vkCmdSetViewport(cb, 0, 1, &vp);
    vkCmdSetScissor(cb, 0, 1, &sc);
    if (scene_on) G.scene_draws++;
    // (s321 amd, LoK s227 sets) set 0 FIRST, with G.layout, then set 1: a set-0 bind over a set bound with an incompatible
    // layout disturbs every higher set (Vulkan "Pipeline Layout Compatibility"; VUID-vkCmdDrawIndexed-None-08600, AMD
    // issue 2). C4 off (default, LoK s241): fresh copies, as LoK's bind_draw_sets with no per-pass set.
    const bool fresh = fresh_on();
    {
        const DrawActor *fa = NULL;   // (the first drawn actor: need > 0 here)
        for (int i = 0; i < nact && !fa; i++)
            if (g_act[i].gpu.valid) fa = &g_act[i];
        if (fresh) bind_draw_sets(cb, fa->gpu.set[0], set1, uoff);
        else {
            VkDescriptorSet s01[2] = {fa->gpu.set[0], set1};
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, G.layout, 0, 2, s01, 1, &uoff);
        }
    }
    for (int j = 0; shadow && j < nsh; j++) {   // (s319) pass 2: the decals, under the bodies (s321 e1: one per shadowed actor)
        if (!srect[j].extent.width || !srect[j].extent.height) continue;
        vkCmdSetScissor(cb, 0, 1, &srect[j]);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, P[2]);
        if (fresh) bind_draw_sets(cb, G.smask_set[j], set1, uoff);   // (s321 amd: the decal reads set 1 too)
        else vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, G.layout, 0, 1, &G.smask_set[j], 0, NULL);
        vkCmdPushConstants(cb, G.layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof spc[j], &spc[j]);
        vkCmdDraw(cb, 3, 1, 0, 0);
        vkCmdSetScissor(cb, 0, 1, &sc);
        G.sh_drawn++;
        if (j) G.sh_extra++;
    }
    // (s321 menus, LoK islayer) screen mode with a mask: the body is drawn in up to 4 scissor rectangles around it
    VkRect2D rects[4];
    int nrect = 0;
    if (scr && smask[2] > smask[0] && smask[3] > smask[1]) {
        int mx0 = to[0] + (int)(smask[0] * to[2]), my0 = to[1] + (int)(smask[1] * to[3]);
        int mx1 = to[0] + (int)(smask[2] * to[2] + 0.5f), my1 = to[1] + (int)(smask[3] * to[3] + 0.5f);
        int ax0 = to[0], ay0 = to[1], ax1 = to[0] + to[2], ay1 = to[1] + to[3];
        mx0 = mx0 < ax0 ? ax0 : mx0 > ax1 ? ax1 : mx0, mx1 = mx1 < ax0 ? ax0 : mx1 > ax1 ? ax1 : mx1;
        my0 = my0 < ay0 ? ay0 : my0 > ay1 ? ay1 : my0, my1 = my1 < ay0 ? ay0 : my1 > ay1 ? ay1 : my1;
        const int rr[4][4] = {{ax0, ay0, ax1, my0}, {ax0, my1, ax1, ay1}, {ax0, my0, mx0, my1}, {mx1, my0, ax1, my1}};
        for (int r = 0; r < 4; r++)
            if (rr[r][2] > rr[r][0] && rr[r][3] > rr[r][1])
                rects[nrect++] = (VkRect2D){{rr[r][0], rr[r][1]}, {(uint32_t)(rr[r][2] - rr[r][0]), (uint32_t)(rr[r][3] - rr[r][1])}};
        if (!nrect) rects[nrect++] = (VkRect2D){{0, 0}, {0, 0}};   // (the mask covers everything)
    } else rects[nrect++] = sc;
    // the opaque groups, then the alpha phase (KH2 group attribute bit 0), as sora_draw.c's draw pass
    for (int ri = 0; ri < nrect; ri++) {
    if (!rects[ri].extent.width || !rects[ri].extent.height) continue;
    vkCmdSetScissor(cb, 0, 1, &rects[ri]);
    for (int pass = 0; pass < 2; pass++) {
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, P[pass]);
        for (int i = 0; i < nact; i++) {
            const DrawActor *a = &g_act[i];
            if (!a->gpu.valid) continue;
            pc[i].k[0] = pass == 1 ? 0.02f : 0.5f, pc[i].k[1] = (float)pass;
            vkCmdPushConstants(cb, G.layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(BodyPC), &pc[i]);
            vkCmdBindVertexBuffers(cb, 0, 1, &G.vb[s].buf, &vo[i]);
            vkCmdBindIndexBuffer(cb, a->gpu.ib, 0, VK_INDEX_TYPE_UINT32);
            for (uint32_t g = 0; g < a->ngroups; g++) {
                const MGroup *gr = &a->groups[g];
                // (the weapon shown, BotW s85's alt-blade bake: only the picked blade per chain)
                if ((int)(gr->attr & 1) != pass || !group_drawn(a, g)) continue;
                if (fresh) bind_draw_sets(cb, a->gpu.set[gr->tex], set1, uoff);   // (s321 amd: LoK C4 off)
                else vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, G.layout, 0, 1, &a->gpu.set[gr->tex], 0, NULL);
                vkCmdDrawIndexed(cb, gr->n, 1, gr->first, 0, 0);
            }
        }
    }
    }
    vkCmdSetScissor(cb, 0, 1, &sc);
    if (scene_on && !scr && !thumb) ghost_passes(cb, fmt, layer, P[1], nact, pc, G.vb[s].buf, vo, fresh, set1, uoff);   // (s321 ghost)
    if (fx_n) {   // (s319 fx) the swing ribbon + hit sparks over the bodies, in their depth, with their scene depth + camera
        SoraFxPass fp = {.cb = cb, .slot = s, .fmt = fmt, .layer = layer, .srgb = srgb, .white = G.white, .scene_on = scene_on,
                         .dsl1 = G.dsl1, .set1 = set1, .uoff = uoff, .vp = vp, .sc = sc, .fresh1 = fresh ? fx_fresh1 : NULL};
        build_mvp(G.cam.eye, G.cam.target, fx_o, G.cam.fovy, aspect, fp.mvp);
        for (int k = 0; k < 3; k++) fp.eye[k] = (float)(G.cam.eye[k] - fx_o[k]);
        sora_fx_draw_vk(&fp);
    }
    vkCmdEndRendering(cb);
    VkMemoryBarrier2 mb = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                           .srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                           .dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                           .dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT};
    VkDependencyInfo dep = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .memoryBarrierCount = 1, .pMemoryBarriers = &mb};
    vkCmdPipelineBarrier2(cb, &dep);
    if (thumb) return 1;   // (s328 savepic)

    G.drawn++;
    g_dg_drawn = G.drawn, g_dg_skip = "";
    if (!scr) {   // (s321 e1) the draw-actor budget at the first world present (outfits keep TOTK_SORA_OUTFIT_RESERVE of them free)
        static int said;
        if (!said) {
            int nv = 0;
            for (int i = 0; i < nact; i++) nv += g_act[i].gpu.valid;
            said = 1, LOG("[sora-draw] draw actors at the first world present: %d loaded of %d, %d drawn\n", nact, SORA_DRAW_ACTORS, nv);
        }
    }
    G.rec_ns += plat_now_ns() - t0;
    if (G.drawn == 1 || G.drawn % 600 == 0) {   // the proof line: where the feet and the head land in the window
        const DrawActor *a = &g_act[g_act[g_body].gpu.valid ? g_body : 0];
        const float *m = pc[(int)(a - g_act)].mvp;
        float sx[2] = {-1, -1}, sy[2] = {-1, -1};
        for (int k = 0; k < 2; k++) {
            float y = k ? 1.5f : 0.0f, c[4];
            for (int r = 0; r < 4; r++) c[r] = m[4 + r] * y + m[12 + r];
            if (c[3] > 0.01f) sx[k] = to[0] + (c[0] / c[3] * 0.5f + 0.5f) * to[2], sy[k] = to[1] + (c[1] / c[3] * 0.5f + 0.5f) * to[3];
        }
        LOG("[sora-draw] drawn frame %llu (%s, format %d, %ux%u): feet %.2f %.2f %.2f -> px %.0f %.0f, head -> px %.0f %.0f; "
            "camera eye %.2f %.2f %.2f target %.2f %.2f %.2f fovy %.3f aspect %.3f; cpu: skin %.3f ms x %llu, record %.3f ms\n",
            (unsigned long long)G.drawn, layer ? "HDR10 menu image" : "swapchain", (int)fmt, ext.width, ext.height,
            a->gpu.feet[0], a->gpu.feet[1], a->gpu.feet[2], sx[0], sy[0], sx[1], sy[1], G.cam.eye[0], G.cam.eye[1],
            G.cam.eye[2], G.cam.target[0], G.cam.target[1], G.cam.target[2], G.cam.fovy, aspect,
            skins ? (double)skin_ns / (double)skins / 1e6 : 0.0, (unsigned long long)skins, (double)G.rec_ns / (double)G.drawn / 1e6);
        LOG("[sora-draw]   step 7: scene depth %s (drawn with it %llu of %llu, stale or no camera %llu; copy %ux%u, crop %d %d "
            "%dx%d of %dx%d); light %s, probes %llu (this frame %s), white %.3f; shadow %d drawn %llu (other actors %llu, this "
            "frame %d actors), tint %.2f\n", scene_on ? "ON" : "off",
            (unsigned long long)G.scene_draws, (unsigned long long)G.drawn, (unsigned long long)G.scene_stale,
            scene_on ? scn.w : 0, scene_on ? scn.h : 0, G.crop[0], G.crop[1], G.crop[2], G.crop[3], G.tex_w, G.tex_h,
            K.light ? "on" : "off", (unsigned long long)G.probes, G.probe_ok ? "ok" : "none", G.white, K.shadow,
            (unsigned long long)G.sh_drawn, (unsigned long long)G.sh_extra, shadow ? nsh : 0, K.tint);
        LOG("[sora-draw]   drawperf %d: %s; fresh sets this present %u (peak %u of %d), misses %llu\n", K.perf,
            fresh ? "fresh set 0 + set 1 before every draw" : "cached per-pass set 1", G.fp_n, G.fp_peak > G.fp_n ? G.fp_peak : G.fp_n,
            FRESH_SETS, (unsigned long long)G.fp_miss);
        if (g_gh_draws) LOG("[sora-draw]   ghost: drawn in %llu presents\n", (unsigned long long)g_gh_draws);   // (s321 ghost)
    }
    return 1;
}

// (s328 savepic) sora_draw.h. The body pass into img (TotK's save picture, GENERAL, colour, level 0 layer 0, w x h,
// the whole game picture), with the newest published poses when the last publish is under hold_ns old: TotK renders
// that picture at the pause's start, when the player update (and so the publishing) may already have stopped. Not in
// screen mode (the menu Sora's camera is not the world's). Its own slot (VB_SLOTS 4 = the present's FRAMES 2 + 2): slot
// + 2's vertex buffer, uniform block and fresh-set pool are no present's, and the next present with this fence slot
// waits for this one. The view is buried (dig: 8 calls later). Leaves img in GENERAL, its writes visible to every
// later command (the game's copy of it into its buffer, in a later submission).
int sora_draw_thumb_vk(VkCommandBuffer cb, unsigned slot, VkImage img, VkFormat fmt, uint32_t w, uint32_t h, uint64_t hold_ns) {
    if (!img || !w || !h || G.failed || (t_preview ? G.preview_off : G.thumb_off) || g_state != 1 ||
        plat_now_ns() - g_pub_ns > hold_ns)
        return 0;
    int scr, any = 0;
    plat_mutex_lock(&g_lock);
    scr = g_scr.on;
    for (int i = 0; i < g_nact && !any; i++) any = g_act[i].snap.valid && g_cam.ok;
    plat_mutex_unlock(&g_lock);
    if (scr || !any) return 0;
    VkImageViewCreateInfo vc = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = img, .viewType = VK_IMAGE_VIEW_TYPE_2D,
                                .format = fmt, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    VkImageView v = VK_NULL_HANDLE;
    if (vkCreateImageView(vk_ctx()->device, &vc, NULL, &v) != VK_SUCCESS) return 0;
    img_barrier(cb, img, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    const int to[4] = {0, 0, (int)w, (int)h};
    t_thumb = 1;   // (s328 savepic2, review328b L3) its failures latch nothing for the screen's draw
    int r = body_pass(cb, slot + 2, v, fmt, (VkExtent2D){w, h}, to, (int)w, (int)h, 0, 0, 1);
    t_thumb = 0;
    img_barrier(cb, img, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL,
                VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT);
    bury(VK_NULL_HANDLE, VK_NULL_HANDLE, v, VK_NULL_HANDLE);
    return r;
}

// (s333 tselfie3) sora_draw.h: sora_draw_thumb_vk for a camera picture (TOTK_SORA_PHOTO, runtime/sora_savepic_win.c)
int sora_draw_campic_vk(VkCommandBuffer cb, unsigned slot, VkImage img, VkFormat fmt, uint32_t w, uint32_t h, uint64_t hold_ns,
                        int *depth) {
    t_campic = 1, t_scene_on = 0, t_scene_shape = 0;
    int r = sora_draw_thumb_vk(cb, slot, img, fmt, w, h, hold_ns);
    t_campic = 0;
    if (depth) *depth = r && t_scene_on ? 1 : r && t_scene_shape ? -1 : 0;   // (s334 tphoto: -1 = off, not the scene's shape)
    return r;
}

// (s334 tphoto2) sora_draw.h: the camera's "Save to album?" capture (TOTK_SORA_PHOTO_PREVIEW, runtime/sora_savepic_win.c)
int sora_draw_preview_vk(VkCommandBuffer cb, unsigned slot, VkImage img, VkFormat fmt, uint32_t w, uint32_t h, uint64_t hold_ns,
                         int color, int *depth) {
    if (color == 1) G.probe_srgb = true;   // (codes: the light probe of this picture reads sRGB codes; set back by the
                                           // next present's sora_draw_probe_vk)
    t_preview = 1, t_pv_lin = color == 2;
    int r = sora_draw_campic_vk(cb, slot, img, fmt, w, h, hold_ns, depth);
    t_preview = 0, t_pv_lin = 0;
    return r;
}

// (s319 fxhdr) HDR10: KH2's additive effects into a copy of the game's float picture, before vk_hdr_encode
// (sora_fx_win.c sora_fx_hdr_vk); this present's camera and effect list are kept for its sora_draw_present_vk.
VkImage sora_draw_hdr_fx_vk(VkCommandBuffer cb, unsigned slot, VkImage src, VkFormat fmt, int tex_w, int tex_h, const int crop[4]) {
    G.cam_held = 0;
    if (g_state != 1 || G.failed || !sora_fx_hdr_wanted() || crop[2] <= 0 || crop[3] <= 0 || tex_w <= 0 || tex_h <= 0) return VK_NULL_HANDLE;
    if (fmt != VK_FORMAT_R16G16B16A16_SFLOAT && fmt != VK_FORMAT_B10G11R11_UFLOAT_PACK32 && fmt != VK_FORMAT_R32G32B32A32_SFLOAT)
        return VK_NULL_HANDLE;   // (menus, movies: the 8-bit window texture, as the probe's hdr_pic)
    plat_mutex_lock(&g_lock);
    G.cam_pre.ok = g_cam.ok, G.cam_pre.fovy = g_cam.fovy;
    memcpy(G.cam_pre.eye, g_cam.eye, sizeof G.cam_pre.eye), memcpy(G.cam_pre.target, g_cam.target, sizeof G.cam_pre.target);
    plat_mutex_unlock(&g_lock);
    if (!G.cam_pre.ok || !gpu_up() || !aux_up(cb)) return VK_NULL_HANDLE;
    knobs();
    fresh_begin(slot % VB_SLOTS), G.fp_hdr = G.calls + 1, G.fp_hdr_s = slot % VB_SLOTS;   // (s321 amd: this present's pool)
    G.cam_held = slot % VB_SLOTS + 1;
    double o[3] = {0, 0, 0};
    if (!sora_fx_hdr_prepare_vk(cb, slot, o)) return VK_NULL_HANDLE;
    // the scene depth as sora_draw_present_vk takes it; a crop pixel -> its texel in the copy
    SoraScene scn;
    int scene_on = 0;
    VkImageView dview = G.dummy_view;
    if (sora_scene_get(&scn) && scn.lin_ok && scn.w && scn.h &&
        __atomic_load_n(&gfx_counters.frames, __ATOMIC_RELAXED) - scn.frame <= 3)
        dview = scn.view, scene_on = 1;
    VkDescriptorSet set1 = set1_for(dview);
    if (!set1 && scene_on) set1 = set1_for(G.dummy_view), scene_on = 0;
    if (!set1) return VK_NULL_HANDLE;
    const unsigned s = slot % VB_SLOTS;
    BodyU *U = (BodyU *)((uint8_t *)G.ubo_ptr + G.ubo_stride * s);   // (the body's pass fills the same values again)
    if (scene_on) memcpy(U->zl, scn.lin, sizeof U->zl), U->zs[0] = (float)scn.w, U->zs[1] = (float)scn.h;
    vmaFlushAllocation(vk_ctx()->vma, G.ubo_mem, G.ubo_stride * s, G.ubo_stride);
    {   // the replay's depth copy (an earlier submission) before the fragment reads
        VkMemoryBarrier2 mb = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, .srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                               .srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT, .dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                               .dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT};
        VkDependencyInfo d = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .memoryBarrierCount = 1, .pMemoryBarriers = &mb};
        vkCmdPipelineBarrier2(cb, &d);
    }
    float hs[4] = {1, 1, 0, 0};
    vk_hdr_support(hs);
    SoraFxHdr h = {.cb = cb, .slot = slot, .src = src, .fmt = fmt, .crop = {crop[0], crop[1], crop[2], crop[3]}, .white = hs[0],
                   .scene_on = scene_on, .dsl1 = G.dsl1, .set1 = set1, .uoff = (uint32_t)(G.ubo_stride * s),
                   .fresh1 = fresh_on() ? fx_fresh1 : NULL};
    if (scene_on) {
        float tx = (float)scn.w / (float)tex_w, ty = (float)scn.h / (float)tex_h;
        h.zm[0] = tx, h.zm[1] = ty, h.zm[2] = (float)crop[0] * tx, h.zm[3] = (float)crop[1] * ty;
    }
    build_mvp(G.cam_pre.eye, G.cam_pre.target, o, G.cam_pre.fovy, (double)crop[2] / (double)crop[3], h.mvp);
    for (int k = 0; k < 3; k++) h.eye[k] = (float)(G.cam_pre.eye[k] - o[k]);
    return sora_fx_hdr_vk(&h);
}
