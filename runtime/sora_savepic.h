// Sora in TotK (s328 savepic): the pure half of runtime/sora_savepic_win.c (host test: tools/sora/hosttest/sora_savepic_test.c).
#pragma once
#include <stdint.h>

#define SORA_SAVEPIC_W 256u   // TotK's save picture (caption.sav's JPEG, the "Save progress?" / Load list picture)
#define SORA_SAVEPIC_H 144u

// TotK's save picture pass (measured s328 in the dev copy): one colour target, 256x144 in the game's texture (gw x gh)
// and in ours (vw x vh: not scaled), level 0, layer 0 of one, one sample, not 3D, no depth target.
// (s328 savepic2, review328b L2) + base_layer 0 and one sample (the thumb's view always takes layer 0, single sampled).
static inline int sora_savepic_is_picture(uint32_t ncolor, uint32_t gw, uint32_t gh, uint32_t vw, uint32_t vh,
                                          uint32_t level, uint32_t base_layer, uint32_t layers, uint32_t samples,
                                          int has_depth, int is3d) {
    return ncolor == 1 && gw == SORA_SAVEPIC_W && gh == SORA_SAVEPIC_H && vw == SORA_SAVEPIC_W && vh == SORA_SAVEPIC_H &&
           level == 0 && base_layer == 0 && layers == 1 && samples <= 1 && !has_depth && !is3d;
}

// (s328 savepic2, review328b L2) the shape alone could also match another 256x144 picture (GUESS: the Purah Pad
// camera's album thumbnail, or a screen that renders one every frame). (s328 savepic3: now only the log's reason; the
// rule is sora_savepic_kind below.) The save picture comes with a pause or a save:
// a menu screen of runtime/sora_world_screens.h is open (menu = SORA_WORLD_SCREEN of sora_totk_world_flags), the
// player update has stood still for longer than still_ms (sora_totk_since_update_ms: TotK's pause stops it a few
// frames before it renders the picture), or the autosave icon is up (GUESS: an autosave's picture). since_ms < 0 = no
// player update yet (title / load): counts as still.
#define SORA_SAVEPIC_STILL_MS 100   // = SORA_PRESENT_IDLE_MS (runtime/sora_present.h): the world stands still
static inline int sora_savepic_in_pause(int menu, int since_ms, int autosave, int still_ms) {
    return menu || autosave || since_ms < 0 || since_ms > still_ms;
}

// (s328 savepic3) MEASURED in the dev copy, both GUESSES above were wrong:
//  - an AUTOSAVE (run qs1: tk_dl_rito, quicksave.c's request = the game's own AutoSaveMgr request) renders its picture in
//    FREE PLAY: world flags 0, player update 3 ms ago, SaveLoadIcon_00 NOT open yet. sora_savepic_in_pause said no, so
//    the autosave's caption.sav / Load-list picture had no party.
//  - the Purah Pad CAMERA (run cam1: tk_dl_100, Camera picked from the abilcmd page, A = shutter, A = save to the album)
//    renders the album thumbnail (album/NNN_Thumb.jpg) through the SAME pass shape, with the player update stopped
//    (6549 ms ago) and the screens CameraPointer_00 CameraSystemWindow_00 open: sora_savepic_in_pause said YES. Only the
//    pose hold kept Sora out of that thumbnail; the 1280x720 photo never has him (he is drawn at the present).
// So the picture counts unless a camera screen (a "Camera..." layout, sora_savepic_names_have) is open. Kinds, for the log:
#define SORA_SAVEPIC_CAMERA 0     // the Purah Pad camera's album thumbnail: left alone
#define SORA_SAVEPIC_PAUSE 1      // a pause / save menu (sora_savepic_in_pause)
#define SORA_SAVEPIC_AUTOSAVE 2   // free play: an autosave (qs1)
static inline int sora_savepic_kind(int menu, int since_ms, int autosave, int camera, int still_ms) {
    if (camera) return SORA_SAVEPIC_CAMERA;
    return sora_savepic_in_pause(menu, since_ms, autosave, still_ms) ? SORA_SAVEPIC_PAUSE : SORA_SAVEPIC_AUTOSAVE;
}

// 1 when the space-separated layout names (sora_totk_screens) hold one that starts with prefix ("SaveLoadIcon")
static inline int sora_savepic_names_have(const char *names, const char *prefix) {
    if (!names || !prefix || !*prefix) return 0;
    for (const char *w = names; *w;) {
        while (*w == ' ') w++;
        if (!*w) break;
        const char *a = w, *b = prefix;
        while (*b && *a == *b) a++, b++;
        if (!*b) return 1;
        while (*w && *w != ' ') w++;
    }
    return 0;
}

// 1 when the picture noted while gfx_counters.frames was note_frame belongs to the present counted as present_frame
// (the present counts its frame before it records): the very next present, not a later one.
static inline int sora_savepic_due(uint64_t note_frame, uint64_t present_frame) { return note_frame + 1 == present_frame; }

// ---- (s332 tselfie) the Purah Pad camera's photo: TOTK_SORA_PHOTO=1 (start-time, default 0 = exactly the old rules)
// Measured in the dev copy (s332 tselfie runs a1 + p2, tk_dl_100, FULL, 1280x720 and 2560x1440 HDR10): at the shutter
// TotK draws the scene picture (render size, float) into a 1280x720 NVN 0x3d texture (VkFormat 64), two frames later
// that one into the PHOTO: one colour target, 1280x720 in the game's texture and in ours, NVN 0x38 = VkFormat 43
// (R8G8B8A8_SRGB), no depth, with the camera's screens open (CameraPointer_00 CameraSystemWindow_00). "Save to album"
// copies the photo out (OP_COPY_T2B, album/NNN_Photo.jpg + picturebook/temp_Detail.jpg) ~6 s later, then renders the
// 256x144 album thumbnail (the save picture's shape, camera kind) from the same 0x3d texture into the photo's memory.
// LoK has every picture of the scene image with the party in it (exec.c ui_boundary_check -> sora_draw_scene_pass):
// with the key on Tears draws Sora into the photo AND into the camera-kind thumbnail.
#define SORA_PHOTO_W 1280u
#define SORA_PHOTO_H 720u
#define SORA_PHOTO_VKFMT 43     // VK_FORMAT_R8G8B8A8_SRGB (the 0x3d one before it is VkFormat 64: not ours)
#define SORA_PHOTO_NVNFMT 0x38  // the game's texture format. NEEDED (s332 run s1): at a 1280x720 output the game's own
                                // per-frame 1280x720 picture is a one-colour VkFormat 43 pass too (not NVN 0x38), every
                                // frame the camera is open: by the Vulkan shape alone Sora went into the screen 1988 times
static inline int sora_savepic_is_photo(uint32_t ncolor, uint32_t gw, uint32_t gh, uint32_t vw, uint32_t vh, uint32_t level,
                                        uint32_t base_layer, uint32_t layers, uint32_t samples, int has_depth, int is3d,
                                        int vkfmt, uint32_t nvnfmt) {
    return ncolor == 1 && gw == SORA_PHOTO_W && gh == SORA_PHOTO_H && vw == SORA_PHOTO_W && vh == SORA_PHOTO_H && level == 0 &&
           base_layer == 0 && layers == 1 && samples <= 1 && !has_depth && !is3d && vkfmt == SORA_PHOTO_VKFMT &&
           nvnfmt == SORA_PHOTO_NVNFMT;
}

// What the replay does with a pass: thumb = the save picture's shape (sora_savepic_is_picture), photo = the photo's
// (sora_savepic_is_photo), camera = a "Camera..." screen is open, pause = TOTK_SORA_SAVEPIC_PAUSE (default 1), key =
// TOTK_SORA_PHOTO. Key 0 = the s328 rules exactly (a photo-shaped pass is never looked at).
#define SORA_PHOTO_NONE 0    // not a picture of ours
#define SORA_PHOTO_SAVE 1    // a save picture (pause / save / autosave; or a camera one with TOTK_SORA_SAVEPIC_PAUSE=0)
#define SORA_PHOTO_LEAVE 2   // the camera's album thumbnail, key 0: left alone (as s328)
#define SORA_PHOTO_THUMB 3   // the camera's album thumbnail, key 1: Sora goes in (photo hold)
#define SORA_PHOTO_PHOTO 4   // the camera's photo, key 1: Sora goes in (photo hold)
// (s334 tphoto2, review334d R7) pausemenu = a "PauseMenu" screen is open (sora_savepic_names_have). MEASURED (s334 tphoto
// pz2, tphoto2 pv2 / pv4 / pv5): + in the viewfinder opens TotK's pause over the camera (CameraPointer_00 PauseMenuBG_00
// Pouch_00 PauseMenuOverlay_00 ...) and its 256x144 save picture is made from a fresh 1280x720 0x3d of the live view; the
// album thumbnail never has a PauseMenu screen open. LoK's pause picture is its scene image, which has Sora whenever the
// viewfinder had him: key 1 = that picture is a normal SAVE picture (Sora in, the party hidden in the camera). Key 0 = LEAVE
// as before. pausemenu acts only inside the key-1 camera-thumbnail branch.
static inline int sora_photo_take(int thumb, int photo, int camera, int pause, int key, int pausemenu) {
    if (thumb) return !camera || !pause ? SORA_PHOTO_SAVE : !key ? SORA_PHOTO_LEAVE : pausemenu ? SORA_PHOTO_SAVE : SORA_PHOTO_THUMB;
    return photo && key && camera ? SORA_PHOTO_PHOTO : SORA_PHOTO_NONE;
}

// TOTK_SORA_PHOTO_HOLD_MS: (s333 tselfie2, review332f M1) only the CAP of a camera picture's pose hold now; the hold
// itself is sora_photo_note_hold_ms below. Unset / empty = 3600000 (the clamp's top), clamped to 0..3600000.
#define SORA_PHOTO_HOLD_DEFAULT 3600000L
static inline long sora_photo_hold_ms(const char *e) {
    long ms = SORA_PHOTO_HOLD_DEFAULT;
    if (e && *e) {
        ms = 0;
        for (const char *p = e; *p >= '0' && *p <= '9'; p++) ms = ms > 100000000L ? ms : ms * 10 + (*p - '0');
    }
    return ms < 0 ? 0 : ms > 3600000L ? 3600000L : ms;
}

// (s333 tselfie2, review332f M1) the pose a camera picture may use = the one of the LAST WORLD UPDATE, plus savepic's
// normal slack: hold = since_update_ms (sora_totk_since_update_ms at the note) + live_ms (TOTK_SORA_SAVEPIC_HOLD_MS,
// 1000), capped by cap_ms (TOTK_SORA_PHOTO_HOLD_MS). The world stands still from the shutter to the album save, so the
// newest pose IS the shutter's however long the player waits at "Save to album?"; a pose older than the world's stop
// (the driver silent while the world runs) is refused as savepic's 1 s rule. since_update_ms < 0 (no world update
// yet) = 0 = never. (LoK needs no hold: its photo is the scene image of the shutter frame; this gives the same party.)
static inline long sora_photo_note_hold_ms(int since_update_ms, long live_ms, long cap_ms) {
    if (since_update_ms < 0) return 0;
    long long ms = (long long)since_update_ms + (live_ms < 0 ? 0 : live_ms);   // (long is 32 bits on Windows)
    return ms > cap_ms ? cap_ms : (long)ms;
}

// (s333 tselfie3, review333a B1) the scene depth a picture may test Sora against (runtime/sora_draw_win.c body_pass;
// LoK draws him INTO the scene image against BotW's own depth, so a party member behind a tree is hidden in its photos).
// The screen: the replay's copy (sora_scene_win.c) of this frame or one at most 3 presents older (frames_since_copy).
// A camera picture (camera = 1): the photo comes ~300 ms after the world stopped, the album thumbnail seconds later,
// and copies are only made while the pose is fresh, so the 3-frame rule never held (tselfie2: "off" 6 of 6). It takes
// the LAST copy when that copy was made for the last pose: copy_ns (plat_now_ns at the copy) no earlier than
// SORA_PHOTO_DEPTH_SLACK_NS before pub_ns (the last publish). The world stands still from the shutter on, so that copy
// is the shutter's view. copy_ns / pub_ns 0 = none. A pose published long after the copy (the scene copy stopped while
// the world ran: no bloom pass, a menu) = no depth, as today.
#define SORA_PHOTO_DEPTH_SLACK_NS 100000000ull   // 100 ms (a copy is made at most a frame or two before its publish)
static inline int sora_scene_depth_ok(uint64_t frames_since_copy, int camera, uint64_t copy_ns, uint64_t pub_ns) {
    if (frames_since_copy <= 3) return 1;
    return camera && copy_ns && pub_ns && copy_ns + SORA_PHOTO_DEPTH_SLACK_NS >= pub_ns;
}

// (s334 tphoto, review333c S1) body_pass maps a picture pixel to the scene depth by fractions of the width and height,
// which is right only while the picture shows the whole scene. MEASURED (run uw2, 2560x1080 output with its
// romfs-patches-2560x1080 layout): TotK's 1280x720 photo is NOT the 21:9 view squeezed, it is its middle 16:9 (same
// height, the rock as wide as on screen), made from a 1920x1080 capture of the 2560x1080 frame. So a camera picture whose
// shape differs from the scene's by more than SORA_PHOTO_SHAPE_TOL (5 percent, as sora_scene_win.c bloom_start) gets no
// scene depth: Sora is drawn over everything there (= tselfie2), never cut at the wrong place. 1 = same shape. A size 0
// = not judged here (body_pass refuses those itself).
#define SORA_PHOTO_SHAPE_TOL 0.05
static inline int sora_campic_shape_ok(uint32_t scene_w, uint32_t scene_h, uint32_t pic_w, uint32_t pic_h) {
    if (!scene_w || !scene_h || !pic_w || !pic_h) return 1;
    double a = (double)scene_w * pic_h, b = (double)scene_h * pic_w;   // the two ratios, cross-multiplied
    return a <= b * (1 + SORA_PHOTO_SHAPE_TOL) && b <= a * (1 + SORA_PHOTO_SHAPE_TOL);
}

// (s333 tselfie2, review332f S1) a photo-shaped pass that REPEATS is not the photo (run s1: the game's own per-frame
// picture matched by the Vulkan shape alone). Real shutters are a "Save to album?" window apart. Every photo-shaped
// pass (key on) goes through here with its time (now_ms, plat_now_ns / 1e6) and whether a camera screen is open:
// returns 1 = it may be noted. A second one within SORA_PHOTO_REPEAT_MS of the last = blocked (*blocked_now = 1
// the first time), and blocked stays while they keep coming that close; a gap past the window or one with no camera
// screen open lifts it. The first pass of a stream is noted (one frame), the rest never.
// (s333 tselfie3, review333a S2) the window is in ms, not presents (was 30 presents = 0.5 s at 60 fps, 1 s at 30, but
// 2 s at 15 fps): MEASURED quickest real re-shoot (run r2: A pressed every 150 ms through shutter / OK / shutter ...)
// = 108 presents at 60 fps = 1.8 s between photo passes, every time (6 photos). 400 ms is 4.5x below that at ANY
// frame rate, and still catches a pass that repeats every frame down to 2.5 fps.
#define SORA_PHOTO_REPEAT_MS 400
typedef struct { uint64_t last; int seen, blocked; } SoraPhotoGuard;
static inline int sora_photo_guard(SoraPhotoGuard *g, uint64_t now_ms, int camera, int *blocked_now) {
    int close_by = g->seen && now_ms >= g->last && now_ms - g->last <= SORA_PHOTO_REPEAT_MS;
    g->last = now_ms, g->seen = 1;
    if (blocked_now) *blocked_now = 0;
    if (!camera) { g->blocked = 0; return 0; }   // (not the photo: sora_photo_take says NONE)
    if (close_by) {
        if (!g->blocked && blocked_now) *blocked_now = 1;
        g->blocked = 1;
        return 0;
    }
    g->blocked = 0;
    return 1;
}

// (s333 tselfie2, review332f S2) the camera's album thumbnail is drawn only for a photo that was drawn: photo_drawn =
// a PHOTO draw returned 1 since the last thumbnail note (set at the present, cleared by a new PHOTO note and by the
// thumbnail note that uses it). A camera thumbnail with the world live (since_update_ms <= still_ms) is drawn
// anyway (not the album save's: the world stops at the shutter). 1 = draw.
static inline int sora_photo_thumb_ok(int photo_drawn, int since_update_ms, int still_ms) {
    return photo_drawn || (since_update_ms >= 0 && since_update_ms <= still_ms);
}

// (s333 tselfie3, review333a S1) photo_drawn after a photo-shaped pass the guard looked at (may = sora_photo_guard's
// answer): a photo the guard BLOCKED with a camera screen open clears it (that photo has no Sora, so its thumbnail must
// not take the party on an older photo's flag); a noted photo clears it at its note; anything else leaves it.
static inline int sora_photo_drawn_after_guard(int photo_drawn, int may, int camera) {
    return !may && camera ? 0 : photo_drawn;
}

// log cap of the camera kinds' lines: the first 20, then every 100th
static inline int sora_photo_log_this(uint64_t n) { return n <= 20 || n % 100 == 0; }

// TOTK_SORA_SAVEPIC_HOLD_MS: unset / empty = 1000, clamped to 0..10000
static inline long sora_savepic_hold_ms(const char *e) {
    long ms = 1000;
    if (e && *e) {
        ms = 0;
        for (const char *p = e; *p >= '0' && *p <= '9'; p++) ms = ms > 100000 ? ms : ms * 10 + (*p - '0');
    }
    return ms < 0 ? 0 : ms > 10000 ? 10000 : ms;
}

// ---- (s334 tphoto2) the "Save to album?" preview: TOTK_SORA_PHOTO_PREVIEW=1 (start-time, default 0, acts only with
// TOTK_SORA_PHOTO=1). MEASURED (runs pv1-pv6, tk_dl_100, probe TOTK_SORA_SAVEPIC_PROBE=1): in the shutter frame C (screens
// CameraShutter_00 + CameraPointer_00 ...) TotK renders a 1920x1080 NVN 0x3d (VkFormat 64) "capture" K of the frame (at
// every output size; 21:9 = its middle 16:9) and a 480x270 blur of it; every "Save to album?" frame is then one UI pass
// into the game's final float image (NVN 0x3f, VkFormat 122) that samples K (the box) + the blur (the background), with no
// 3D render. The photo, its album thumbnail and the pause picture come from another chain (C+1's fresh 3D render ->
// the 1280x720 0x3d -> the 0x38 photo), so drawing Sora into K puts him in the box only, once. LoK: its preview is its
// scene image, which has him. At a 1280x720 output frame C also renders a scratch 1920x1080 0x3d T twice (the pool base),
// same shape and screens as K: the tell is that only K is sampled by the float-image pass (review334g changes 1-2).
#define SORA_PREVIEW_W 1920u
#define SORA_PREVIEW_H 1080u
#define SORA_PREVIEW_VKFMT 64         // VK_FORMAT_A2B10G10R10_UNORM_PACK32
#define SORA_PREVIEW_NVNFMT 0x3d
#define SORA_PREVIEW_FLOAT_NVNFMT 0x3f   // the float image the dialog's UI pass renders into
#define SORA_PREVIEW_MAX 4               // capture-shaped passes kept per armed frame (3 measured at 1280x720)
static inline int sora_savepic_is_capture(uint32_t ncolor, uint32_t gw, uint32_t gh, uint32_t vw, uint32_t vh, uint32_t level,
                                          uint32_t base_layer, uint32_t layers, uint32_t samples, int has_depth, int is3d,
                                          int vkfmt, uint32_t nvnfmt) {
    return ncolor == 1 && gw == SORA_PREVIEW_W && gh == SORA_PREVIEW_H && vw == SORA_PREVIEW_W && vh == SORA_PREVIEW_H &&
           level == 0 && base_layer == 0 && layers == 1 && samples <= 1 && !has_depth && !is3d && vkfmt == SORA_PREVIEW_VKFMT &&
           nvnfmt == SORA_PREVIEW_NVNFMT;
}
// The arm rule's screens: CameraShutter_00 open (review334g change 7: never just "Camera"; the pause from the camera
// renders a 1920x1080 0x3d with CameraPointer_00 open, pv5 f2641, and the title one has none, f305)
static inline int sora_preview_shutter(const char *names) { return sora_savepic_names_have(names, "CameraShutter"); }

// The sampled image's own shape (VkTexImage): 1920x1080, VkFormat 64, 2D, 1 level, 1 layer, 1 sample, scale 1, not dropped,
// and (s334 tphoto3, review334k F1) attachable = created with COLOR_ATTACHMENT usage and no BC block views (the caller's
// `(usage & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) && !block_views`): the list matches by VkImage handle, and vk.h says a
// dropped image's handle can come back for another texture; only a real colour target may take the preview's views.
static inline int sora_preview_image_ok(uint32_t w, uint32_t h, int vkfmt, int is2d, uint32_t levels, uint32_t layers,
                                        uint32_t samples, uint32_t scale, int gone, int attachable) {
    return w == SORA_PREVIEW_W && h == SORA_PREVIEW_H && vkfmt == SORA_PREVIEW_VKFMT && is2d && levels == 1 && layers == 1 &&
           samples <= 1 && scale <= 1 && !gone && attachable;
}

typedef struct {
    uint64_t frame;                     // the armed frame C (0 = none)
    uint64_t img[SORA_PREVIEW_MAX];     // the VkImages of C's capture-shaped passes
    int n;
    uint64_t cand;                      // the qualifying sampled image of C .. C+1
    int cands;                          // 0 none, 1 one, 2 two different ones (= none drawn)
} SoraPreviewArm;

// ARM (replay thread, each capture-shaped pass that passed the pass path's refusals): img = its VkImage, shutter =
// sora_preview_shutter. 1 = frame f is armed. A later pass of the armed frame only joins the list (no guard: the 3
// passes of one frame come in the same ms, review334g change 3); a new frame goes through the preview's own 400 ms guard
// (a pass that repeats is not the shutter, as the photo's); a blocked one never un-arms and never touches the photo's guard.
static inline int sora_preview_arm(SoraPreviewArm *a, SoraPhotoGuard *g, uint64_t f, uint64_t now_ms, uint64_t img, int shutter,
                                   int *blocked_now) {
    if (blocked_now) *blocked_now = 0;
    if (!shutter || !img) return 0;
    if (a->frame && a->frame == f) {
        int i = 0;
        for (; i < a->n && a->img[i] != img; i++) {}
        if (i == a->n && a->n < SORA_PREVIEW_MAX) a->img[a->n++] = img;
        return 1;
    }
    if (!sora_photo_guard(g, now_ms, 1, blocked_now)) return 0;
    a->frame = f, a->n = 0, a->img[a->n++] = img, a->cand = 0, a->cands = 0;
    return 1;
}

// NOTE (replay thread, the texture lock held): in frame f a pass whose colour target has NVN format target_nvn samples img
// (image_ok = sora_preview_image_ok). Counts in C and C+1 (review334g change 1: GUESS whether his settings sample K in C).
// Only an image of the armed list, only by the float-image pass. A second, different image = cands 2.
static inline void sora_preview_sample(SoraPreviewArm *a, uint64_t f, uint32_t target_nvn, uint64_t img, int image_ok) {
    if (!a->frame || f < a->frame || f > a->frame + 1 || target_nvn != SORA_PREVIEW_FLOAT_NVNFMT || !image_ok || !img) return;
    int in = 0;
    for (int i = 0; i < a->n; i++) in |= a->img[i] == img;
    if (!in) return;
    if (!a->cands) a->cand = img, a->cands = 1;
    else if (a->cand != img) a->cands = 2;
}

// (s334 tphoto3, review334k F2; tphoto2 change 4) the tex_info gate's "later frame" clear: notes count only in C .. C+1
// (sora_preview_sample), so once the replay is in a frame past C+1 the gate is dead weight (every sampled texture takes the
// texture lock + a slot lookup) until a present decides, and presents can stop (minimised window, swapchain rebuild).
// armed_frame = C (0 = nothing armed); f = the replay's frame. The present still decides (LATE / DRAW / NONE).
static inline int sora_preview_gate_stale(uint64_t armed_frame, uint64_t f) { return armed_frame && f > armed_frame + 1; }

// DECIDE (the present; present_frame = gfx_counters.frames at it: the present of frame f counts f + 1, sora_savepic_due).
// other_live = another kind's picture is due at this present (review334g change 6: the preview never replaces one, and
// one noted later in C replaces it: either way the other wins).
#define SORA_PREVIEW_IDLE 0    // nothing armed
#define SORA_PREVIEW_WAIT 1    // armed, nothing sampled yet at C's present: C+1 may still sample K
#define SORA_PREVIEW_DRAW 2    // exactly one image: draw Sora into it
#define SORA_PREVIEW_NONE 3    // armed, nothing sampled in C and C+1
#define SORA_PREVIEW_TWO 4     // two different images qualified: none
#define SORA_PREVIEW_LATE 5    // a present past C + 1's: none
#define SORA_PREVIEW_OTHER 6   // another picture is due at this present: none
static inline int sora_preview_decide(const SoraPreviewArm *a, uint64_t present_frame, int other_live) {
    if (!a->frame) return SORA_PREVIEW_IDLE;
    if (present_frame < a->frame + 1) return SORA_PREVIEW_WAIT;   // (an earlier frame's present: C's own is first)
    if (present_frame > a->frame + 2) return SORA_PREVIEW_LATE;
    if (a->cands >= 2) return SORA_PREVIEW_TWO;
    if (a->cands == 1) return other_live ? SORA_PREVIEW_OTHER : SORA_PREVIEW_DRAW;
    return present_frame <= a->frame + 1 ? SORA_PREVIEW_WAIT : SORA_PREVIEW_NONE;
}

// TOTK_SORA_PHOTO_PREVIEW_COLOR (tests only, review334d R4): 0 = sRGB codes out + the light probe read as linear (the
// photo path's rule for a UNORM picture), 1 = codes out + probe read as codes, 2 = linear out + probe linear. Unset /
// anything else = SORA_PREVIEW_COLOR_DEFAULT.
// MEASURED (s334 tphoto2 pvc0 / pvc1 / pvc2b, 1920x1080 SDR, dialog window shots vs the album photo, look/colour_sora.png):
// K holds LINEAR values: modes 0 and 1 draw him washed out (grey jacket, pale skin), mode 2 matches the album photo.
#define SORA_PREVIEW_COLOR_DEFAULT 2
static inline int sora_preview_color(const char *e) {
    return e && (e[0] == '0' || e[0] == '1' || e[0] == '2') && !e[1] ? e[0] - '0' : SORA_PREVIEW_COLOR_DEFAULT;
}
