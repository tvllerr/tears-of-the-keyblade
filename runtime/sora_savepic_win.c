// Sora in TotK (s328 savepic): Sora and the party in TotK's save picture (the 256x144 picture of a save slot: the
// "Save progress?" dialog, the Load list, the slot's caption.sav).
//
// Legend of Kairi (sw-a41) draws its actors INTO BotW's scene image (runtime/nvn/vulkan/exec.c ui_boundary_check ->
// sora_draw_scene_pass), so BotW's own blit of the final image into its 256x144 save picture has them, and its paused
// branch keeps the world pose for the first savepicn presents of a pause (runtime/sora.c savepic_hold, s95/s96), because
// BotW takes that picture when the pause starts. Tears draws Sora at the present, onto the swapchain
// (runtime/sora_draw_win.c sora_draw_present_vk), so TotK's picture never had him.
//
// Measured in the dev copy (s328 probe, tk_dl_rito, + -> KH2 menu -> TotK's pause): TotK renders the picture ONCE, in
// the first pass of the frame its pause opens (1 colour target, 256x144, NVN format 0x38, no depth; never seen in ~780
// frames of play before), and copies it into a buffer (OP_COPY_T2B, 256x144 -> the same guest buffer) in each of the
// next 6 frames. The present comes between the two on the same thread (vk_backend.c replay worker: submits and
// presents in queue order; or the game's render thread without the async replay). So:
//   replay (sora_savepic_pass): a pass with exactly that target notes its image (and the frame);
//   the present of that frame (sora_savepic_present_vk, gfx_present.c present_image): draws Sora's body pass into the
//   noted image (sora_draw_win.c sora_draw_thumb_vk: the newest published poses + camera, the scene depth as on the
//   swapchain), before the game's copy of it in the next submission.
//
//   TOTK_SORA_SAVEPIC=1           (start-time, default 0 = exactly the old frame: nothing noted, nothing drawn)
//   TOTK_SORA_SAVEPIC_HOLD_MS=<n> the newest pose counts when published at most this long ago (default 1000: TotK's pause
//                                 stops the player update a few frames before it renders the picture; LoK's savepicn 8)
//   TOTK_SORA_SAVEPIC_PAUSE=0     (s328 savepic2, review328b L2) the shape alone, as at 3760c723. Default 1: a
//                                 picture-shaped pass counts unless the Purah Pad camera's screens are open (s328
//                                 savepic3, measured: that is its album thumbnail; an autosave's picture comes in free
//                                 play; sora_savepic.h sora_savepic_kind); a camera one is logged and left alone
//   TOTK_SORA_SAVEPIC_FAILTEST=1  (tests only, sora_draw_win.c) the picture's pipelines "fail": Sora's normal draw must
//                                 go on (review328b L3)
//   TOTK_SORA_SAVEPIC_PROBE=1     (tests only) logs every new kind of texture copy / render pass, and every copy or pass
//                                 that touches a 256x144 texture (capped): how the picture was found
//   TOTK_SORA_PHOTO=1             (s332 tselfie, start-time, default 0 = the rules above exactly) the Purah Pad camera's
//                                 1280x720 photo (sora_savepic.h sora_savepic_is_photo, only while a camera screen is
//                                 open) and its album thumbnail get Sora too, as in LoK (its photo is the scene image)
//   TOTK_SORA_PHOTO_HOLD_MS=<n>   the CAP of their pose hold (s333 tselfie2: hold = player update age + 1000 ms; default 3600000)
//   TOTK_SORA_PHOTO_DEPTH=0       (s333 tselfie3, tests only) camera pictures without the scene depth (before / after shots)
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "gfx.h"
#include "host.h"
#include "nvn_api.h"
#include "nvn_obj.h"
#include "platform/platform.h"
#include "vk.h"
#include "vk_exec.h"
#include "sora_draw.h"
#include "sora_savepic.h"
#include "sora_world.h"

#define LOG(...) rt_logf(__VA_ARGS__)
#define THUMB_W SORA_SAVEPIC_W
#define THUMB_H SORA_SAVEPIC_H
#define PROBE_KINDS 1024
#define PROBE_REPEAT 4
#define PROBE_THUMB_MAX 400
#define NOTE_LOG_MAX 20
#define SKIP_LOG_MAX 20

static int env_on(const char *k) {
    const char *e = getenv(k);
    return e && *e && *e != '0';
}

int sora_savepic_probe_flag;   // (s334 tphoto2) sora_draw.h: vk_exec_draw.c tex_info calls sora_savepic_sampled while != 0
#define PV_FLAG_PROBE 1   // TOTK_SORA_SAVEPIC_PROBE=1 (tests only)
#define PV_FLAG_ARMED 2   // a shutter frame armed, its preview not decided yet (set + cleared under S.lock)
static uint64_t pv_armed_frame;   // (s334 tphoto3, review334k F2) atomic copy of S.pv.frame for the gate's "later frame" clear

static int probe_on(void) {
    static int on = -1;
    if (on < 0) {
        on = env_on("TOTK_SORA_SAVEPIC_PROBE");
        if (on) LOG("[savepic] probe on (TOTK_SORA_SAVEPIC_PROBE): new copy / pass kinds + every 256x144 target logged; "
                    "(s334 tphoto2) every 1280x720 0x3d / 0x38 pass and what the camera's pictures sample\n");
        if (on) __atomic_fetch_or(&sora_savepic_probe_flag, PV_FLAG_PROBE, __ATOMIC_RELAXED);
    }
    return on;
}

static struct {
    int on;                 // -1 not read yet
    int pause;              // (L2) TOTK_SORA_SAVEPIC_PAUSE, default 1
    uint64_t hold_ns;
    PlatMutex lock;
    VkImage img;            // the noted picture (VK_NULL_HANDLE: none)
    VkFormat fmt;
    uint32_t w, h;
    uint64_t frame;         // gfx_counters.frames at the note
    uint64_t notes, drawn, missed, skipped;
    int photo;              // (s332 tselfie) TOTK_SORA_PHOTO, default 0
    long live_ms;           // (s333 tselfie2) TOTK_SORA_SAVEPIC_HOLD_MS: the slack of a camera picture's hold
    long photo_cap_ms;      // TOTK_SORA_PHOTO_HOLD_MS: its cap (sora_savepic.h sora_photo_note_hold_ms)
    int what;               // the note's kind: SORA_PHOTO_SAVE / _THUMB / _PHOTO (sora_savepic.h sora_photo_take)
    uint64_t note_hold_ns;  // (s333 tselfie2, review332f M1) the note's pose hold, set with the note
    int photo_drawn;        // (review332f S2) a PHOTO draw returned 1 since the last thumbnail note
    uint64_t photo_notes, thumb_notes, thumb_left, cam_lines;   // (review332f N4: own counters per kind)
    SoraPhotoGuard guard;   // (review332f S1) the replay thread's only
    uint64_t again_lines;   // (review333a N4) the replay thread's only
    int photo_depth;        // (s333 tselfie3) TOTK_SORA_PHOTO_DEPTH, default 1 (0 = tests only: no scene depth, as tselfie2)
    int pausecam;           // (s334 tphoto2) the SAVE note is a pause opened from the camera (for the log)
    // (s334 tphoto2) the camera's "Save to album?" preview (sora_savepic.h SoraPreviewArm): TOTK_SORA_PHOTO_PREVIEW
    int preview;            // 1 = on (needs TOTK_SORA_PHOTO=1)
    int pv_color;           // TOTK_SORA_PHOTO_PREVIEW_COLOR (tests only): sora_savepic.h sora_preview_color
    SoraPreviewArm pv;      // under S.lock (armed by the replay thread, sampled under the texture lock, decided at the present)
    SoraPhotoGuard pv_guard;   // its own repeat guard (never the photo's), under S.lock
    uint64_t pv_hold_ns;    // the armed shutter's pose hold
    uint64_t pv_arms, pv_again, pv_drawn, pv_missed, pv_skip;   // log counters (pv_arms / pv_again: replay thread only)
} S = {.on = -1, .lock = PLAT_MUTEX_INIT};

#define SAVEPIC_DEFAULT 1  // (s328: ON after the 5b PASS on the merged tree, run sp5b: "drawn in" + the Load list shows the party; = LoK s96)

static int savepic_on(void) {
    if (S.on < 0) {
        const char *e = getenv("TOTK_SORA_SAVEPIC");
        S.on = (e && *e) ? env_on("TOTK_SORA_SAVEPIC") : SAVEPIC_DEFAULT;
        long ms = sora_savepic_hold_ms(getenv("TOTK_SORA_SAVEPIC_HOLD_MS"));
        S.hold_ns = (uint64_t)ms * 1000000ull;
        const char *p = getenv("TOTK_SORA_SAVEPIC_PAUSE");
        S.pause = !(p && *p == '0');
        LOG("[savepic] Sora in TotK's save picture %s (TOTK_SORA_SAVEPIC%s; pose hold %ld ms; %s)\n",
            S.on ? "ON: drawn into the 256x144 picture at the present after TotK renders it" : "off", S.on ? "" : "=0",
            ms, S.pause ? "saves + autosaves, not the Purah Pad camera's album thumbnail, TOTK_SORA_SAVEPIC_PAUSE=0 = the shape alone"
                        : "the shape alone: TOTK_SORA_SAVEPIC_PAUSE=0");
        // (s332 tselfie) the Purah Pad camera's photo + album thumbnail (sora_savepic.h sora_photo_take); read once
        S.photo = env_on("TOTK_SORA_PHOTO");
        S.live_ms = ms;
        S.photo_cap_ms = sora_photo_hold_ms(getenv("TOTK_SORA_PHOTO_HOLD_MS"));
        const char *pd = getenv("TOTK_SORA_PHOTO_DEPTH");
        S.photo_depth = !(pd && *pd == '0');
        if (S.photo && !S.photo_depth)
            LOG("[savepic] TEST TOTK_SORA_PHOTO_DEPTH=0: camera pictures without the scene depth (as s333 tselfie2)\n");
        // (s334 tphoto2) TOTK_SORA_PHOTO_PREVIEW: a line only when it is set (unset = nothing changes, nothing said)
        const char *pv = getenv("TOTK_SORA_PHOTO_PREVIEW"), *pc = getenv("TOTK_SORA_PHOTO_PREVIEW_COLOR");
        S.pv_color = sora_preview_color(pc);
        if (pv && *pv) {
            S.preview = S.photo && env_on("TOTK_SORA_PHOTO_PREVIEW");
            if (S.preview)
                LOG("[savepic] Sora in the camera's \"Save to album?\" preview ON (TOTK_SORA_PHOTO_PREVIEW): at a shutter "
                    "(CameraShutter_00) the 1920x1080 capture the dialog shows gets him at the present (colour mode %d%s)%s\n",
                    S.pv_color, pc && *pc ? ", TOTK_SORA_PHOTO_PREVIEW_COLOR (tests only)" : "",
                    S.on ? "" : "; but TOTK_SORA_SAVEPIC=0: nothing is drawn");
            else
                LOG("[savepic] TOTK_SORA_PHOTO_PREVIEW=%s ignored: %s\n", pv,
                    S.photo ? "0 = off" : "it acts only with TOTK_SORA_PHOTO=1");
        }
        if (S.photo)
            LOG("[savepic] Sora in TotK's camera photos ON (TOTK_SORA_PHOTO): the Purah Pad camera's 1280x720 photo and its "
                "album thumbnail get Sora at the present after TotK renders them (the party is hidden while the camera is "
                "open, as LoK; pose = the last world "
                "update's: hold = player update age + %ld ms, at most %ld ms)%s%s\n", ms, S.photo_cap_ms,
                S.on ? "" : "; but TOTK_SORA_SAVEPIC=0: nothing is drawn",
                S.pause ? "" : "; TOTK_SORA_SAVEPIC_PAUSE=0 (tests only): the thumbnail is a save picture (1 s hold), mostly not drawn");
    }
    return S.on;
}

static uint64_t frame_now(void) { return __atomic_load_n(&gfx_counters.frames, __ATOMIC_RELAXED); }

// ---- probe

static struct { uint64_t key[PROBE_KINDS]; uint32_t n[PROBE_KINDS]; int count; long thumb; } P;

// 1 + the times this kind was seen before (0 when the table is full)
static uint32_t kind_seen(uint64_t key) {
    for (int i = 0; i < P.count; i++)
        if (P.key[i] == key) return ++P.n[i];
    if (P.count >= PROBE_KINDS) return 0;
    P.key[P.count] = key, P.n[P.count] = 1, P.count++;
    return 1;
}

static uint64_t mix(uint64_t h, uint64_t v) { return (h ^ v) * 0x100000001b3ull; }
static int is_thumb(const tex_t *t) { return t && t->d.width == THUMB_W && t->d.height == THUMB_H; }

void sora_savepic_xfer(VkExec *ex, uint32_t op, const void *payload) {
    if (!probe_on() || ex->chunked || (op != OP_COPY_T2T && op != OP_COPY_T2B)) return;
    const p_copy_t2t *c = payload;
    const tex_t *s = op == OP_COPY_T2T ? c->src : ((const p_copy_b2t *)payload)->tex;
    const tex_t *d = op == OP_COPY_T2T ? c->dst : NULL;
    if (!s) return;
    uint64_t k = mix(mix(mix(mix(mix(mix(0xcbf29ce484222325ull, op), s->d.width), s->d.height), (uint32_t)s->d.format),
                         d ? d->d.width : 0), d ? d->d.height : 0);
    k = mix(k, d ? (uint32_t)d->d.format : 0);
    uint32_t n = kind_seen(k);
    int th = is_thumb(s) || is_thumb(d);
    if (th && P.thumb < PROBE_THUMB_MAX) P.thumb++;
    else if (!(n && n <= PROBE_REPEAT)) return;
    if (op == OP_COPY_T2T)
        LOG("[savepic] probe f%llu copy t2t #%u: src %ux%u fmt %#x (%p reg %d,%d %dx%d) -> dst %ux%u fmt %#x (%p reg %d,%d %dx%d) "
            "flags %#x%s\n",
            (unsigned long long)frame_now(), n, s->d.width, s->d.height, s->d.format, (const void *)s->mem, c->sr.xoffset,
            c->sr.yoffset, c->sr.width, c->sr.height, d ? d->d.width : 0, d ? d->d.height : 0, d ? d->d.format : 0,
            d ? (const void *)d->mem : NULL, c->dr.xoffset, c->dr.yoffset, c->dr.width, c->dr.height, c->flags,
            th ? " THUMB" : "");
    else {
        const p_copy_b2t *b = payload;
        LOG("[savepic] probe f%llu copy t2b #%u: tex %ux%u fmt %#x (%p reg %d,%d %dx%d) -> buffer %#llx%s\n",
            (unsigned long long)frame_now(), n, s->d.width, s->d.height, s->d.format, (const void *)s->mem, b->r.xoffset,
            b->r.yoffset, b->r.width, b->r.height, (unsigned long long)b->src, th ? " THUMB" : "");
    }
}

static void probe_campic(VkExec *ex, const tex_t *c0);   // (s334 tphoto2, below)

static void probe_pass(VkExec *ex) {
    const tex_t *c0 = ex->pass_ncolor ? ex->color[0].tex : NULL;
    const tex_t *z = ex->depth.tex;
    uint64_t k = mix(mix(0x84222325cbf29ce4ull, c0 ? c0->d.width : 0), c0 ? c0->d.height : 0);
    k = mix(mix(mix(k, c0 ? (uint32_t)c0->d.format : 0), ex->pass_ncolor), z ? (uint32_t)z->d.format + 1 : 0);
    k = mix(k, z ? z->d.width : 0);
    uint32_t n = kind_seen(k);
    probe_campic(ex, c0);   // (s334 tphoto2)
    int th = 0;
    for (uint32_t i = 0; i < ex->pass_ncolor && i < 8; i++) th |= is_thumb(ex->color[i].tex);
    if (th && P.thumb < PROBE_THUMB_MAX) P.thumb++;
    else if (!(n && n <= PROBE_REPEAT)) return;
    LOG("[savepic] probe f%llu pass #%u: %u colour, c0 %ux%u fmt %#x (%p level %u vk %ux%u img %p) depth %ux%u fmt %#x%s\n",
        (unsigned long long)frame_now(), n, ex->pass_ncolor, c0 ? c0->d.width : 0, c0 ? c0->d.height : 0,
        c0 ? c0->d.format : 0, c0 ? (const void *)c0->mem : NULL, ex->color[0].level, ex->pass_w, ex->pass_h,
        c0 ? (const void *)ex->color[0].image : NULL, z ? z->d.width : 0, z ? z->d.height : 0, z ? z->d.format : 0,
        th ? " THUMB" : "");
}

// ---- (s334 tphoto2, tests only) what the camera's pictures are made from: the "Save to album?" preview has no Sora
// although the album JPG (made from the 0x38 photo) has him. Every 1280x720 one-colour NVN 0x3d / 0x38 pass is logged
// with its image and the screens (PS.from = the frame of the first one); from then on vk_exec_draw.c tex_info's
// sampled textures of 1280x720, or >= 1280x720 in VkFormat 64 / 43, and everything a 1280x720 0x38 or 256x144 target
// samples, per (target image, sampled image) kind: one line per frame, 6 frames per kind, 600 lines at most.
#define PS_KINDS 1024
#define PS_FRAMES 6
#define PS_LINES 600
#define PS_CAM_LINES 300
static struct {
    uint64_t key[PS_KINDS], last_f[PS_KINDS];
    uint32_t n[PS_KINDS];
    int count;
    long lines, cam_lines;
    uint64_t from;   // (atomic) frame of the first 1280x720 0x3d / 0x38 pass; 0 none yet
    // (pv3) the frame windows around each shutter (shut = its 0x3d pass with CameraShutter_00 open): A = shut .. shut + 3,
    // B = shut + 150 .. shut + 153 (mid "Save to album?"): every pass target and every sampled texture, once per frame
    uint64_t shut;   // (atomic)
    uint64_t wf, wkey[1024];
    int wn;
    long wlines;
} PS;
#define PS_WIN_LINES 6000

static char ps_win(uint64_t f) {
    uint64_t s = __atomic_load_n(&PS.shut, __ATOMIC_RELAXED);
    if (!s || f < s) return 0;
    return f <= s + 3 ? 'A' : f >= s + 150 && f <= s + 153 ? 'B' : 0;
}

// 1 = k not seen yet in frame f (and the line cap not reached): log it. (The replay thread, or under the texture lock.)
static int ps_win_new(uint64_t f, uint64_t k) {
    if (PS.wf != f) PS.wf = f, PS.wn = 0;
    for (int i = 0; i < PS.wn; i++)
        if (PS.wkey[i] == k) return 0;
    if (PS.wn >= 1024 || PS.wlines >= PS_WIN_LINES) return 0;
    PS.wkey[PS.wn++] = k, PS.wlines++;
    return 1;
}

static void probe_campic(VkExec *ex, const tex_t *c0) {
    uint64_t f = frame_now();
    char w = ps_win(f);
    if (w && ex->pass_ncolor) {   // (pv3) every pass target of a window frame
        const tex_t *z = ex->depth.tex;
        uint64_t k = mix(mix(0x7a55ull, (uint64_t)(uintptr_t)ex->color[0].image), ex->pass_ncolor);
        if (ps_win_new(f, k))
            LOG("[savepic] probe f%llu win%c pass: %u colour, c0 %ux%u nvn %#x vk %d (%p img %p) pass %ux%u depth %ux%u\n",
                (unsigned long long)f, w, ex->pass_ncolor, c0 ? c0->d.width : 0, c0 ? c0->d.height : 0, c0 ? c0->d.format : 0,
                (int)ex->color[0].format, c0 ? (const void *)c0->mem : NULL, (const void *)ex->color[0].image, ex->pass_w,
                ex->pass_h, z ? z->d.width : 0, z ? z->d.height : 0);
    }
    // (pv5) the shutter = TotK's 1920x1080 0x3d capture (the frame before the 1280x720 one) with CameraShutter_00 open:
    // window A then holds every pass of the next frame before its 1280x720 0x3d pass
    if (ex->pass_ncolor == 1 && c0 && c0->d.width == 1920 && c0->d.height == 1080 && c0->d.format == 0x3d) {
        char nm[512];
        sora_totk_screens(nm, (int)sizeof nm);
        uint64_t s0 = __atomic_load_n(&PS.shut, __ATOMIC_RELAXED);
        LOG("[savepic] probe f%llu capture pass: c0 1920x1080 nvn 0x3d vk %d (%p img %p); screens: %s\n", (unsigned long long)f,
            (int)ex->color[0].format, (const void *)c0->mem, (const void *)ex->color[0].image, nm[0] ? nm : "-");
        if (sora_savepic_names_have(nm, "CameraShutter") && (!s0 || f > s0 + 160)) {
            __atomic_store_n(&PS.shut, f, __ATOMIC_RELAXED);
            LOG("[savepic] probe f%llu: a shutter (1920x1080 0x3d capture with CameraShutter_00): windows A f%llu-%llu, B "
                "f%llu-%llu\n", (unsigned long long)f, (unsigned long long)f, (unsigned long long)f + 3,
                (unsigned long long)f + 150, (unsigned long long)f + 153);
        }
    }
    if (ex->pass_ncolor != 1 || !c0 || c0->d.width != SORA_PHOTO_W || c0->d.height != SORA_PHOTO_H ||
        (c0->d.format != 0x3d && c0->d.format != SORA_PHOTO_NVNFMT))
        return;
    if (!__atomic_load_n(&PS.from, __ATOMIC_RELAXED)) __atomic_store_n(&PS.from, f ? f : 1, __ATOMIC_RELAXED);
    char names[512];
    sora_totk_screens(names, (int)sizeof names);
    if (PS.cam_lines++ >= PS_CAM_LINES) return;
    LOG("[savepic] probe f%llu campic pass: c0 1280x720 nvn %#x vk %d (%p img %p) depth %s; world flags %#x, player "
        "update %d ms ago; screens: %s\n", (unsigned long long)f, c0->d.format, (int)ex->color[0].format,
        (const void *)c0->mem, (const void *)ex->color[0].image, ex->depth.tex ? "yes" : "no", sora_totk_world_flags(),
        sora_totk_since_update_ms(), names[0] ? names : "-");
}

// (s334 tphoto2, review334g changes 2 + 5) the preview's NOTE: no LOG here (the texture lock is held); lock order =
// texture lock -> S.lock (nothing takes the texture lock under S.lock)
static void pv_sampled(VkExec *ex, const VkTexImage *s) {
    const tex_t *tt = ex->in_pass && ex->pass_ncolor ? ex->color[0].tex : NULL;
    if (!tt || tt->d.format != SORA_PREVIEW_FLOAT_NVNFMT) return;   // (only the float-image pass; the rest unlocked)
    int ok = sora_preview_image_ok(s->width, s->height, (int)s->format, s->type == VK_IMAGE_TYPE_2D, s->levels, s->layers,
                                   s->samples, s->scale, s->gone,
                                   (s->usage & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) && !s->block_views);   // (review334k F1)
    if (!ok) return;
    uint64_t f = frame_now();
    plat_mutex_lock(&S.lock);
    sora_preview_sample(&S.pv, f, tt->d.format, (uint64_t)(uintptr_t)s->image, ok);
    plat_mutex_unlock(&S.lock);
}

void sora_savepic_sampled(VkExec *ex, const void *teximg) {   // (under the texture lock: one caller at a time)
    const VkTexImage *s = teximg;
    if (!s || ex->chunked) return;
    int flags = __atomic_load_n(&sora_savepic_probe_flag, __ATOMIC_RELAXED);
    if (flags & PV_FLAG_ARMED) {
        // (s334 tphoto3, review334k F2) past C+1 no note counts: the gate goes off here too, not only at the deciding
        // present (presents can stop: minimised window, swapchain rebuild). The present still decides (LATE / DRAW / NONE).
        if (sora_preview_gate_stale(__atomic_load_n(&pv_armed_frame, __ATOMIC_RELAXED), frame_now())) {
            plat_mutex_lock(&S.lock);   // (texture lock -> S.lock, as pv_sampled; pv_arm runs on this same replay thread)
            if (sora_preview_gate_stale(S.pv.frame, frame_now()))
                __atomic_fetch_and(&sora_savepic_probe_flag, ~PV_FLAG_ARMED, __ATOMIC_RELAXED);
            plat_mutex_unlock(&S.lock);
        } else {
            pv_sampled(ex, s);
        }
    }
    if (!(flags & PV_FLAG_PROBE)) return;
    const VkExecTarget *t = ex->in_pass && ex->pass_ncolor ? &ex->color[0] : NULL;
    const tex_t *tt = t ? t->tex : NULL;
    int t_pic = tt && ((tt->d.width == SORA_PHOTO_W && tt->d.height == SORA_PHOTO_H && tt->d.format == SORA_PHOTO_NVNFMT) ||
                       is_thumb(tt));
    int s_big = (s->width == SORA_PHOTO_W && s->height == SORA_PHOTO_H) ||
                (s->width >= SORA_PHOTO_W && s->height >= SORA_PHOTO_H &&
                 (s->format == VK_FORMAT_A2B10G10R10_UNORM_PACK32 || s->format == VK_FORMAT_R8G8B8A8_SRGB));
    uint64_t f = frame_now(), from = __atomic_load_n(&PS.from, __ATOMIC_RELAXED);
    if (ps_win(f)) {   // (pv3) every (target, sampled, viewport, scissor) of the frame, once per frame
        uint64_t k = mix(mix(mix(0x51ed27ull, (uint64_t)(uintptr_t)(t ? t->image : VK_NULL_HANDLE)), (uint64_t)(uintptr_t)s->image),
                         ex->has_vp ? (uint64_t)(int64_t)ex->vp[0][2] << 32 ^ (uint64_t)(int64_t)ex->vp[0][3] : 1);
        k = mix(mix(k, ex->has_vp ? (uint64_t)(int64_t)ex->vp[0][0] << 32 ^ (uint64_t)(int64_t)ex->vp[0][1] : 1),
                ex->has_scissor ? (uint64_t)ex->scissor.x << 48 ^ (uint64_t)ex->scissor.y << 32 ^ (uint64_t)ex->scissor.w << 16 ^
                                      (uint64_t)ex->scissor.h : 1);
        if (!ps_win_new(f, k)) return;
        LOG("[savepic] probe f%llu win%c sample: target %ux%u nvn %#x vk %d (%p img %p) pass %ux%u vp %s%.0f,%.0f %.0fx%.0f "
            "sc %s%d,%d %dx%d <- sampled %ux%u vk %d levels %u (addr %#llx img %p)%s\n", (unsigned long long)f,
            ps_win(f), tt ? tt->d.width : 0, tt ? tt->d.height : 0, tt ? tt->d.format : 0, t ? (int)t->format : 0,
            tt ? (const void *)tt->mem : NULL, t ? (const void *)t->image : NULL, ex->pass_w, ex->pass_h,
            ex->has_vp ? "" : "(none) ", ex->vp[0][0], ex->vp[0][1], ex->vp[0][2], ex->vp[0][3], ex->has_scissor ? "" : "(none) ",
            ex->scissor.x, ex->scissor.y, ex->scissor.w, ex->scissor.h, s->width, s->height, (int)s->format, s->levels,
            (unsigned long long)s->addr, (const void *)s->image, t ? "" : " (no pass: a dispatch)");
        return;
    }
    if (!t_pic && !(s_big && from && f >= from)) return;
    uint64_t k = mix(mix(0x9e3779b97f4a7c15ull, (uint64_t)(uintptr_t)(t ? t->image : VK_NULL_HANDLE)),
                     (uint64_t)(uintptr_t)s->image);
    int i = 0;
    for (; i < PS.count && PS.key[i] != k; i++) {}
    if (i == PS.count) {
        if (PS.count >= PS_KINDS) return;
        PS.key[i] = k, PS.n[i] = 0, PS.last_f[i] = 0, PS.count++;
    }
    if (PS.last_f[i] == f || PS.n[i] >= PS_FRAMES || PS.lines >= PS_LINES) return;
    PS.last_f[i] = f, PS.n[i]++, PS.lines++;
    LOG("[savepic] probe f%llu sample #%u: target %ux%u nvn %#x vk %d (%p img %p) pass %ux%u <- sampled %ux%u vk %d "
        "levels %u (addr %#llx img %p)%s\n", (unsigned long long)f, PS.n[i], tt ? tt->d.width : 0, tt ? tt->d.height : 0,
        tt ? tt->d.format : 0, t ? (int)t->format : 0, tt ? (const void *)tt->mem : NULL,
        t ? (const void *)t->image : NULL, ex->pass_w, ex->pass_h, s->width, s->height, (int)s->format, s->levels,
        (unsigned long long)s->addr, (const void *)s->image, t ? "" : " (no pass: a dispatch)");
}

// ---- the picture

// (s334 tphoto2, review334g changes 3 + 7) ARM: a capture-shaped pass (1920x1080 0x3d, past the pass refusals) with
// CameraShutter_00 open. Replay thread.
static void pv_arm(const VkExecTarget *c) {
    char names[512];
    sora_totk_screens(names, (int)sizeof names);
    int shutter = sora_preview_shutter(names);
    if (!shutter) return;   // (the pause from the camera / the title render one too: never armed, nothing said)
    uint64_t f = frame_now(), now_ms = plat_now_ns() / 1000000ull;
    int ms = sora_totk_since_update_ms();
    long hold_ms = sora_photo_note_hold_ms(ms, S.live_ms, S.photo_cap_ms);
    int blocked = 0;
    plat_mutex_lock(&S.lock);
    uint64_t was = S.pv.frame, last = S.pv_guard.last;
    int armed = sora_preview_arm(&S.pv, &S.pv_guard, f, now_ms, (uint64_t)(uintptr_t)c->image, shutter, &blocked);
    int fresh = armed && was != f;
    if (fresh) S.pv_hold_ns = (uint64_t)hold_ms * 1000000ull;
    if (armed) __atomic_store_n(&pv_armed_frame, S.pv.frame, __ATOMIC_RELAXED);   // (review334k F2, before the bit)
    if (armed) __atomic_fetch_or(&sora_savepic_probe_flag, PV_FLAG_ARMED, __ATOMIC_RELAXED);
    int n = S.pv.n;
    plat_mutex_unlock(&S.lock);
    if (fresh && sora_photo_log_this(++S.pv_arms))
        LOG("[savepic] camera shutter in frame %llu: its \"Save to album?\" capture (1920x1080, format %d, img %p) armed "
            "(TOTK_SORA_PHOTO_PREVIEW; pose hold %ld ms, player update %d ms ago; screens: %s) (%llu)\n",
            (unsigned long long)f, (int)c->format, (const void *)c->image, hold_ms, ms, names, (unsigned long long)S.pv_arms);
    else if (armed && !fresh && n > 1 && sora_photo_log_this(++S.pv_again))
        LOG("[savepic] camera shutter frame %llu: one more capture-shaped pass (img %p, %d kept): the one the dialog "
            "samples is the preview (%llu)\n", (unsigned long long)f, (const void *)c->image, n, (unsigned long long)S.pv_again);
    else if (blocked && sora_photo_log_this(++S.pv_again))
        LOG("[savepic] a shutter-capture-shaped pass again in frame %llu (%llu ms after the last): not a shutter; none is "
            "armed while they repeat (TOTK_SORA_PHOTO_PREVIEW) (%llu)\n", (unsigned long long)f,
            (unsigned long long)(now_ms - last), (unsigned long long)S.pv_again);
}

void sora_savepic_pass(VkExec *ex) {
    if (ex->chunked) return;   // (the chunked replay: TOTK_REPLAY_WORKERS > 0, not followed, as sora_scene_win.c)
    if (probe_on()) probe_pass(ex);
    if (!savepic_on()) return;
    const VkExecTarget *c = &ex->color[0];
    if (!ex->pass_ncolor || !c->tex || !c->image || c->blocks || c->scale > 1 || !(c->aspect & VK_IMAGE_ASPECT_COLOR_BIT))
        return;
    int photo = 0;   // (s332 tselfie) the camera's 1280x720 photo: only looked at with TOTK_SORA_PHOTO=1
    if (!sora_savepic_is_picture(ex->pass_ncolor, c->tex->d.width, c->tex->d.height, c->width, c->height, c->level,
                                 c->base_layer, c->layers, c->samples, ex->depth.tex != NULL, c->is3d)) {
        if (S.preview && sora_savepic_is_capture(ex->pass_ncolor, c->tex->d.width, c->tex->d.height, c->width, c->height,
                                                 c->level, c->base_layer, c->layers, c->samples, ex->depth.tex != NULL, c->is3d,
                                                 (int)c->format, (uint32_t)c->tex->d.format)) {
            pv_arm(c);   // (s334 tphoto2) the camera's "Save to album?" capture
            return;
        }
        if (!S.photo ||
            !sora_savepic_is_photo(ex->pass_ncolor, c->tex->d.width, c->tex->d.height, c->width, c->height, c->level,
                                   c->base_layer, c->layers, c->samples, ex->depth.tex != NULL, c->is3d, (int)c->format,
                                   (uint32_t)c->tex->d.format))
            return;
        photo = 1;
    }
    uint64_t f = frame_now();
    // (s328 savepic2, review328b L2) the pause / save check: reads of the exe's world state (any thread, sora_world.h),
    // only for a picture-shaped pass (once per pause today)
    // (s328 savepic3) measured: an autosave renders it in free play, the Purah Pad camera's album thumbnail is the same
    // pass with the player update stopped: the rule is "not while a camera screen is open" (sora_savepic.h sora_savepic_kind)
    char names[512];
    int ms = sora_totk_since_update_ms();
    unsigned fl = sora_totk_world_flags();
    sora_totk_screens(names, (int)sizeof names);
    int autosave = sora_savepic_names_have(names, "SaveLoadIcon");
    int cam = sora_savepic_names_have(names, "Camera");
    int kind = sora_savepic_kind((fl & SORA_WORLD_SCREEN) != 0, ms, autosave, cam, SORA_SAVEPIC_STILL_MS);
    int ok = kind != SORA_SAVEPIC_CAMERA;
    // (s334 tphoto2, review334d R7) a pause opened from the camera = a save picture with key 1 (LoK: its scene image)
    int pausemenu = sora_savepic_names_have(names, "PauseMenu");
    int pausecam = !photo && cam && S.pause && S.photo && pausemenu;
    int what = sora_photo_take(!photo, photo, cam, S.pause, S.photo, pausemenu);   // (s332 tselfie; key 0: SAVE / LEAVE / NONE as s328)
    if (photo) {   // (s333 tselfie2, review332f S1) key 1 only: a photo-shaped pass that repeats is not the photo
        int now_blocked = 0;
        uint64_t last = S.guard.last, now_ms = plat_now_ns() / 1000000ull;   // (review333a S2: the window in ms)
        int may = sora_photo_guard(&S.guard, now_ms, cam, &now_blocked);
        if (now_blocked && sora_photo_log_this(++S.again_lines))   // (review333a N4: capped like the others)
            LOG("[savepic] a camera-photo-shaped pass again in frame %llu (%llu ms after the last): not the photo; none is "
                "noted while they repeat (TOTK_SORA_PHOTO; screens: %s) (%llu)\n", (unsigned long long)f,
                (unsigned long long)(now_ms - last), names[0] ? names : "-", (unsigned long long)S.again_lines);
        if (!may) {   // (also: no camera screen open = not the photo, as SORA_PHOTO_NONE)
            // (review333a S1) a blocked photo: the last photo's flag must not give ITS thumbnail the party
            plat_mutex_lock(&S.lock);
            S.photo_drawn = sora_photo_drawn_after_guard(S.photo_drawn, may, cam);
            plat_mutex_unlock(&S.lock);
            return;
        }
    }
    if (what == SORA_PHOTO_NONE) return;   // (a photo-shaped pass with no camera screen open: not the photo)
    if (what == SORA_PHOTO_THUMB || what == SORA_PHOTO_PHOTO) {
        // (review332f M1) the pose of the last world update: hold = its age now + savepic's slack, capped
        long hold_ms = sora_photo_note_hold_ms(ms, S.live_ms, S.photo_cap_ms);
        plat_mutex_lock(&S.lock);
        int drawn_before = S.photo_drawn;
        // (review332f S2) the album thumbnail only for a photo that was drawn (and once per photo)
        int take = what == SORA_PHOTO_PHOTO || sora_photo_thumb_ok(drawn_before, ms, SORA_SAVEPIC_STILL_MS);
        if (take) {
            S.img = c->image, S.fmt = c->format, S.w = c->width, S.h = c->height, S.frame = f, S.what = what;
            S.note_hold_ns = (uint64_t)hold_ms * 1000000ull;
            S.photo_drawn = 0;
        }
        uint64_t n = what == SORA_PHOTO_PHOTO ? ++S.photo_notes : take ? ++S.thumb_notes : ++S.thumb_left;
        plat_mutex_unlock(&S.lock);
        if (n <= NOTE_LOG_MAX && take)
            LOG("[savepic] TotK's camera %s (%ux%u, format %d) in frame %llu: Sora goes in at its present (TOTK_SORA_PHOTO; "
                "pose hold %ld ms; world flags %#x, player update %d ms ago; %sscreens: %s) (%llu)\n",
                what == SORA_PHOTO_PHOTO ? "photo" : "album thumbnail", c->width, c->height, (int)c->format,
                (unsigned long long)f, hold_ms, fl, ms,
                what == SORA_PHOTO_PHOTO ? "" : drawn_before ? "its photo was drawn; " : "world live; ", names[0] ? names : "-",
                (unsigned long long)n);
        else if (n <= NOTE_LOG_MAX)
            LOG("[savepic] TotK's camera album thumbnail in frame %llu: left alone, no camera photo with Sora drawn since the "
                "last thumbnail (TOTK_SORA_PHOTO; player update %d ms ago; screens: %s) (%llu)\n", (unsigned long long)f, ms,
                names[0] ? names : "-", (unsigned long long)n);
        return;
    }
    if (S.pause && !ok && !pausecam) {
        uint64_t k = __atomic_add_fetch(&S.skipped, 1, __ATOMIC_RELAXED);
        if (k <= SKIP_LOG_MAX)
            LOG("[savepic] a 256x144 picture in frame %llu while the Purah Pad camera is open (its album thumbnail): left "
                "alone (world flags %#x, player update %d ms ago; screens: %s) (%llu)\n", (unsigned long long)f, fl, ms,
                names[0] ? names : "-", (unsigned long long)k);
        return;
    }
    plat_mutex_lock(&S.lock);
    S.img = c->image, S.fmt = c->format, S.w = c->width, S.h = c->height, S.frame = f, S.what = SORA_PHOTO_SAVE;
    S.pausecam = pausecam;
    uint64_t n = ++S.notes;
    plat_mutex_unlock(&S.lock);
    if (n <= NOTE_LOG_MAX)
        LOG("[savepic] TotK rendered its save picture (%ux%u, format %d) in frame %llu: Sora goes in at its present "
            "(%s; world flags %#x, player update %d ms ago, autosave icon %d; screens: %s)\n", c->width, c->height,
            (int)c->format, (unsigned long long)f,
            pausecam ? "a pause opened from the Purah Pad camera: TOTK_SORA_PHOTO, as LoK's pause picture"
            : !ok    ? "the camera's album thumbnail, drawn: TOTK_SORA_SAVEPIC_PAUSE=0"
            : kind == SORA_SAVEPIC_PAUSE ? "a pause / save" : "an autosave in free play", fl,
            ms, autosave, names[0] ? names : "-");
}

// (s334 tphoto2) Sora into the "Save to album?" capture K (present thread; the light from K itself, as the photo's)
static void pv_draw(VkCommandBuffer cb, unsigned slot, VkImage img, uint64_t nf, uint64_t hold_ns) {
    const VkFormat fmt = (VkFormat)SORA_PREVIEW_VKFMT;
    const int all[4] = {0, 0, (int)SORA_PREVIEW_W, (int)SORA_PREVIEW_H};
    sora_draw_probe_vk(cb, img, VK_IMAGE_LAYOUT_GENERAL, fmt, (int)SORA_PREVIEW_W, (int)SORA_PREVIEW_H, all, all, 0, 1.0f);
    int depth = 0;
    int r = sora_draw_preview_vk(cb, slot, img, fmt, SORA_PREVIEW_W, SORA_PREVIEW_H, hold_ns, S.pv_color, &depth);
    uint64_t k = r ? ++S.pv_drawn : ++S.pv_missed;
    if (sora_photo_log_this(k))
        LOG("[savepic] camera \"Save to album?\" preview of frame %llu: Sora %s (img %p; scene depth %s; colour mode "
            "%d; drawn %llu, not %llu)\n", (unsigned long long)nf,
            r ? "drawn in (party hidden in the camera, as LoK)"
              : "NOT drawn (no pose published within the hold, screen mode, no camera, or its pipelines failed: see [sora-draw])",
            (const void *)img,   // (s334 tphoto3, review334k F4: which capture image; check_photo preview checks it)
            depth > 0 ? "on" : depth < 0 ? "off (not the scene's shape: drawn over everything)" : "off (no copy of the last pose)",
            S.pv_color, (unsigned long long)S.pv_drawn, (unsigned long long)S.pv_missed);
}

void sora_savepic_present_vk(VkCommandBuffer cb, unsigned slot, uint64_t frame) {
    if (S.on != 1) return;   // (read by the replay first; off or not yet = nothing)
    plat_mutex_lock(&S.lock);
    VkImage img = S.img;
    VkFormat fmt = S.fmt;
    uint32_t w = S.w, h = S.h;
    uint64_t nf = S.frame;
    int what = S.what, pausecam = S.pausecam;
    uint64_t note_hold = S.note_hold_ns;
    S.img = VK_NULL_HANDLE;
    // (s334 tphoto2, review334g change 6) the preview: another picture due at this present wins
    int pv = S.preview ? sora_preview_decide(&S.pv, frame, img && sora_savepic_due(nf, frame)) : SORA_PREVIEW_IDLE;
    VkImage pv_img = pv == SORA_PREVIEW_DRAW ? (VkImage)(uintptr_t)S.pv.cand : VK_NULL_HANDLE;
    uint64_t pv_frame = S.pv.frame, pv_hold = S.pv_hold_ns;
    if (pv != SORA_PREVIEW_IDLE && pv != SORA_PREVIEW_WAIT) {   // decided: disarmed, tex_info back to one int test
        S.pv.frame = 0, S.pv.n = 0, S.pv.cand = 0, S.pv.cands = 0;
        __atomic_store_n(&pv_armed_frame, 0, __ATOMIC_RELAXED);
        __atomic_fetch_and(&sora_savepic_probe_flag, ~PV_FLAG_ARMED, __ATOMIC_RELAXED);
    }
    plat_mutex_unlock(&S.lock);
    if (pv_img) pv_draw(cb, slot, pv_img, pv_frame, pv_hold);
    else if (pv > SORA_PREVIEW_DRAW && sora_photo_log_this(++S.pv_skip))
        LOG("[savepic] camera \"Save to album?\" preview of frame %llu: NOT drawn: %s (TOTK_SORA_PHOTO_PREVIEW) (%llu)\n",
            (unsigned long long)pv_frame,
            pv == SORA_PREVIEW_NONE    ? "armed, nothing sampled (the dialog's float-image pass never read a capture of it)"
            : pv == SORA_PREVIEW_TWO   ? "two different capture images were sampled: none drawn"
            : pv == SORA_PREVIEW_LATE  ? "its presents went by (late)"
                                       : "another picture is due at this present (it wins)",
            (unsigned long long)S.pv_skip);
    if (!img) return;
    if (!sora_savepic_due(nf, frame)) {
        S.missed++;
        LOG("[savepic] the picture of frame %llu was not drawn: present of frame %llu (not the next one)\n",
            (unsigned long long)nf, (unsigned long long)frame);
        return;
    }
    // (s332 tselfie) a camera picture: the photo hold (s333 tselfie2: set with the note, the last world update's pose)
    int cam = what == SORA_PHOTO_THUMB || what == SORA_PHOTO_PHOTO;
    if (cam) {
        // (s332 run s2) his light from the picture itself, not from this present's screen: from the shutter on the screen
        // is the dimmed "Save to album?" window, and the screen's probe drew him near black. After the screen's own draw
        // of this present (gfx_present.c), so only these pictures take it; the next present that draws Sora sets it back
        // (review332f N2: the only other reader, a save picture with no Sora present in between, is not reachable).
        // (the whole picture = the whole scene: the scene depth's mapping stays the screen's, by fractions)
        const int all[4] = {0, 0, (int)w, (int)h};
        sora_draw_probe_vk(cb, img, VK_IMAGE_LAYOUT_GENERAL, fmt, (int)w, (int)h, all, all, 0, 1.0f);
    }
    // (s333 tselfie3, review333a B1) a camera picture tests Sora against the last pose's scene depth (as LoK's scene image)
    int depth = 0;
    int r = cam && S.photo_depth ? sora_draw_campic_vk(cb, slot, img, fmt, w, h, note_hold, &depth)
                                 : sora_draw_thumb_vk(cb, slot, img, fmt, w, h, cam ? note_hold : S.hold_ns);
    if (r) S.drawn++;
    else S.missed++;
    if (!cam) {   // (the save picture's line as before)
        LOG("[savepic] save picture of frame %llu: Sora %s (drawn %llu, not %llu)\n", (unsigned long long)nf,
            r && pausecam ? "drawn in (a pause opened from the camera: party hidden in the camera, as LoK)"
            : r ? "and the party drawn in" : "NOT drawn (no pose published within the hold, screen mode, no camera, or its pipelines failed: see [sora-draw])",
            (unsigned long long)S.drawn, (unsigned long long)S.missed);
        return;
    }
    if (r && what == SORA_PHOTO_PHOTO) {   // (review332f S2) its album thumbnail may take him
        plat_mutex_lock(&S.lock);
        S.photo_drawn = 1;
        plat_mutex_unlock(&S.lock);
    }
    uint64_t k = ++S.cam_lines;   // (review332f S1: capped, the first 20 then every 100th)
    if (sora_photo_log_this(k))
        LOG("[savepic] %s of frame %llu: Sora %s (scene depth %s; drawn %llu, not %llu) (%llu)\n",
            what == SORA_PHOTO_PHOTO ? "camera photo" : "camera album thumbnail", (unsigned long long)nf,
            // (s334 tphoto, review333c N5) the driver hides Donald + Goofy while the camera is open (LoK's party_other:
            // Sora not driven), so a camera picture has Sora alone
            r ? "drawn in (party hidden in the camera, as LoK)" : "NOT drawn (no pose published within the hold, screen mode, no camera, or its pipelines failed: see [sora-draw])",
            depth > 0 ? "on"
            : depth < 0 ? "off (the picture is not the scene's shape, e.g. ultrawide: drawn over everything)"
            : S.photo_depth ? "off (no copy of the last pose: drawn over everything)"
                                         : "off (TOTK_SORA_PHOTO_DEPTH=0, tests only)", (unsigned long long)S.drawn,
            (unsigned long long)S.missed, (unsigned long long)k);
}
