// Host test of runtime/sora_savepic.h (s328 savepic): which render pass is TotK's save picture (the measured s328 pass
// and its near misses: the 1280x720 / 640x360 passes of the same frame, a scaled copy, a depth target, a second colour
// target, a mip level), which present draws Sora into it, and TOTK_SORA_SAVEPIC_HOLD_MS.
// Built + run by tools/sora/hosttest/test_savepic.sh.
#include <stdio.h>

#include "sora_savepic.h"

static int g_fail, g_pass;
static int sora_totk_ms_max(void) { return 2147483647; }
#define CHECK(c, ...) do { if (c) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
    // the s328 probe's pass: 1 colour, c0 256x144 fmt 0x38, vk 256x144, level 0, no depth
    CHECK(sora_savepic_is_picture(1, 256, 144, 256, 144, 0, 0, 1, 1, 0, 0), "the measured picture pass");
    // the same frame's other passes (s328 probe p1, frame 781) and near misses
    CHECK(!sora_savepic_is_picture(1, 1280, 720, 1280, 720, 0, 0, 1, 1, 0, 0), "1280x720 one colour");
    CHECK(!sora_savepic_is_picture(8, 1280, 720, 1280, 720, 0, 0, 1, 1, 1, 0), "the G-buffer");
    CHECK(!sora_savepic_is_picture(1, 320, 180, 320, 180, 0, 0, 1, 1, 1, 0), "320x180 with depth");
    CHECK(!sora_savepic_is_picture(1, 200, 192, 200, 192, 0, 0, 1, 1, 0, 0), "200x192");
    CHECK(!sora_savepic_is_picture(2, 256, 144, 256, 144, 0, 0, 1, 1, 0, 0), "two colour targets");
    CHECK(!sora_savepic_is_picture(1, 256, 144, 256, 144, 0, 0, 1, 1, 1, 0), "with a depth target");
    CHECK(!sora_savepic_is_picture(1, 256, 144, 512, 288, 0, 0, 1, 1, 0, 0), "scaled by the render scale");
    CHECK(!sora_savepic_is_picture(1, 512, 288, 256, 144, 1, 0, 1, 1, 0, 0), "level 1 of a 512x288 texture");
    CHECK(!sora_savepic_is_picture(1, 256, 144, 256, 144, 0, 0, 2, 1, 0, 0), "two layers");
    CHECK(!sora_savepic_is_picture(1, 256, 144, 256, 144, 0, 0, 1, 1, 0, 1), "a 3D image");
    CHECK(!sora_savepic_is_picture(0, 256, 144, 256, 144, 0, 0, 1, 1, 0, 0), "no colour");
    CHECK(!sora_savepic_is_picture(1, 144, 256, 144, 256, 0, 0, 1, 1, 0, 0), "turned");
    // (s328 savepic2, review328b L2) layer 0 of one, one sample
    CHECK(!sora_savepic_is_picture(1, 256, 144, 256, 144, 0, 1, 1, 1, 0, 0), "layer 1 of an array");
    CHECK(!sora_savepic_is_picture(1, 256, 144, 256, 144, 0, 3, 1, 1, 0, 0), "layer 3 of an array");
    CHECK(!sora_savepic_is_picture(1, 256, 144, 256, 144, 0, 0, 1, 4, 0, 0), "4x multisampled");
    CHECK(!sora_savepic_is_picture(1, 256, 144, 256, 144, 0, 0, 1, 2, 0, 0), "2x multisampled");
    CHECK(sora_savepic_is_picture(1, 256, 144, 256, 144, 0, 0, 1, 0, 0, 0), "samples 0 (not filled in) = one");
    // (L2) the pause / save check: a menu screen open, the player update still > 100 ms, or the autosave icon
    CHECK(sora_savepic_in_pause(1, 5, 0, SORA_SAVEPIC_STILL_MS), "pause menu screen open");
    CHECK(sora_savepic_in_pause(0, 150, 0, SORA_SAVEPIC_STILL_MS), "player update stopped 150 ms ago");
    CHECK(sora_savepic_in_pause(0, 5, 1, SORA_SAVEPIC_STILL_MS), "autosave icon up");
    CHECK(sora_savepic_in_pause(0, -1, 0, SORA_SAVEPIC_STILL_MS), "no player update yet");
    CHECK(!sora_savepic_in_pause(0, 5, 0, SORA_SAVEPIC_STILL_MS), "free play: update 5 ms ago, no menu (camera / every-frame pass)");
    CHECK(!sora_savepic_in_pause(0, 100, 0, SORA_SAVEPIC_STILL_MS), "exactly the threshold = still running");
    CHECK(sora_savepic_in_pause(0, 101, 0, SORA_SAVEPIC_STILL_MS), "just past the threshold");
    CHECK(sora_savepic_names_have("PlayerStatus_00 SaveLoadIcon_00 Location_00", "SaveLoadIcon"), "icon in the middle");
    CHECK(sora_savepic_names_have("SaveLoadIcon_00", "SaveLoadIcon"), "icon alone");
    CHECK(sora_savepic_names_have("  Location_00   SaveLoadIcon_00", "SaveLoadIcon"), "extra spaces");
    CHECK(!sora_savepic_names_have("PlayerStatus_00 Location_00", "SaveLoadIcon"), "no icon");
    CHECK(!sora_savepic_names_have("XSaveLoadIcon_00", "SaveLoadIcon"), "not at a word start");
    CHECK(!sora_savepic_names_have("SaveLoad_00", "SaveLoadIcon"), "a shorter name");
    CHECK(!sora_savepic_names_have("", "SaveLoadIcon"), "empty");
    CHECK(!sora_savepic_names_have(NULL, "SaveLoadIcon"), "NULL");
    CHECK(!sora_savepic_names_have("SaveLoadIcon_00", ""), "empty prefix");
    // (s328 savepic3) the measured cases: the rule is "not while a camera screen is open"
    {
        const char *qs1 = "BalloonMessage_00 EnemyInfo_00 PlayerStatus3D_00 EnvironmentInfo_00 Location_00 AppMap_00 PlayerStatus_00";
        const char *cam1 = "BalloonMessage_00 EnemyInfo_00 CameraPointer_00 CameraSystemWindow_00 AppMenuOverlay_00 PlayerStatus_00";
        const char *pause = "BalloonMessage_00 EnemyInfo_00 PauseMenuBG_00 Pouch_00 PauseMenuOverlay_00 BoxCursor_00";
        CHECK(!sora_savepic_names_have(qs1, "Camera"), "qs1 autosave: no camera screen");
        CHECK(sora_savepic_names_have(cam1, "Camera"), "cam1: camera screens");
        CHECK(!sora_savepic_names_have(pause, "Camera"), "pause: no camera screen");
        CHECK(sora_savepic_kind(0, 3, 0, sora_savepic_names_have(qs1, "Camera"), SORA_SAVEPIC_STILL_MS) == SORA_SAVEPIC_AUTOSAVE,
              "qs1: autosave in free play (flags 0, update 3 ms ago, no icon) counts");
        CHECK(sora_savepic_kind(0, 6549, 0, sora_savepic_names_have(cam1, "Camera"), SORA_SAVEPIC_STILL_MS) == SORA_SAVEPIC_CAMERA,
              "cam1: camera thumbnail (update 6549 ms ago) left alone");
        CHECK(sora_savepic_kind(0, 5, 0, 1, SORA_SAVEPIC_STILL_MS) == SORA_SAVEPIC_CAMERA, "camera, fresh update: left alone");
        CHECK(sora_savepic_kind(1, 1000, 1, 1, SORA_SAVEPIC_STILL_MS) == SORA_SAVEPIC_CAMERA, "camera wins over menu / icon");
        CHECK(sora_savepic_kind(1, 58, 0, sora_savepic_names_have(pause, "Camera"), SORA_SAVEPIC_STILL_MS) == SORA_SAVEPIC_PAUSE,
              "pause save (sp2a / qs1 f1965): counts as a pause");
        CHECK(sora_savepic_kind(0, 5, 1, 0, SORA_SAVEPIC_STILL_MS) == SORA_SAVEPIC_PAUSE, "autosave icon up: a save");
        CHECK(sora_savepic_kind(0, -1, 0, 0, SORA_SAVEPIC_STILL_MS) == SORA_SAVEPIC_PAUSE, "no update yet: still");
        CHECK(!sora_savepic_names_have("PurahPadCameraX_00", "Camera"), "Camera not at a word start");
    }
    // the present right after the replay's note: frame 781's pass, present counted as 782 (vk_backend.c: the present
    // adds 1 before present_image); a later present is too late (the game copied it in frame 782's submission)
    CHECK(sora_savepic_due(781, 782), "the next present");
    CHECK(!sora_savepic_due(781, 781), "the same count");
    CHECK(!sora_savepic_due(781, 783), "a later present");
    CHECK(!sora_savepic_due(0, 0), "never");
    CHECK(sora_savepic_due(0xfffffffffffffffeull, 0xffffffffffffffffull), "near the top");
    // TOTK_SORA_SAVEPIC_HOLD_MS
    CHECK(sora_savepic_hold_ms(NULL) == 1000, "unset");
    CHECK(sora_savepic_hold_ms("") == 1000, "empty");
    CHECK(sora_savepic_hold_ms("250") == 250, "250");
    CHECK(sora_savepic_hold_ms("0") == 0, "0");
    CHECK(sora_savepic_hold_ms("99999") == 10000, "clamped high");
    CHECK(sora_savepic_hold_ms("99999999999999999999999") == 10000, "huge");
    CHECK(sora_savepic_hold_ms("-5") == 0, "negative");
    CHECK(sora_savepic_hold_ms("abc") == 0, "not a number");
    // (s332 tselfie) the camera's photo: the p2 probe's pass f2158 (1 colour, 1280x720 NVN 0x38 = VkFormat 43, no depth)
    CHECK(sora_savepic_is_photo(1, 1280, 720, 1280, 720, 0, 0, 1, 1, 0, 0, 43, 0x38), "the measured photo pass");
    CHECK(!sora_savepic_is_photo(1, 1280, 720, 1280, 720, 0, 0, 1, 1, 0, 0, 64, 0x3d), "the 0x3d pass before it (VkFormat 64)");
    CHECK(!sora_savepic_is_photo(1, 1280, 720, 1280, 720, 0, 0, 1, 1, 0, 0, 43, 0x25),
          "run s1: the game's own 1280x720 picture at a 1280x720 output (VkFormat 43, not NVN 0x38)");
    CHECK(!sora_savepic_is_photo(1, 256, 144, 256, 144, 0, 0, 1, 1, 0, 0, 43, 0x38), "the thumbnail shape is not the photo");
    CHECK(!sora_savepic_is_photo(1, 1920, 1080, 1920, 1080, 0, 0, 1, 1, 0, 0, 43, 0x38), "1920x1080");
    CHECK(!sora_savepic_is_photo(1, 2560, 1440, 2560, 1440, 0, 0, 1, 1, 0, 0, 43, 0x38), "2560x1440 (the scene at his output)");
    CHECK(!sora_savepic_is_photo(1, 1280, 720, 1280, 720, 0, 0, 1, 1, 1, 0, 43, 0x38), "with depth");
    CHECK(!sora_savepic_is_photo(2, 1280, 720, 1280, 720, 0, 0, 1, 1, 0, 0, 43, 0x38), "two colour targets");
    CHECK(!sora_savepic_is_photo(1, 1280, 720, 2560, 1440, 0, 0, 1, 1, 0, 0, 43, 0x38), "scaled by the render scale");
    CHECK(!sora_savepic_is_photo(1, 2560, 1440, 1280, 720, 1, 0, 1, 1, 0, 0, 43, 0x38), "level 1 of a 2560x1440 texture");
    CHECK(!sora_savepic_is_photo(1, 1280, 720, 1280, 720, 0, 1, 1, 1, 0, 0, 43, 0x38), "layer 1");
    CHECK(!sora_savepic_is_photo(1, 1280, 720, 1280, 720, 0, 0, 2, 1, 0, 0, 43, 0x38), "two layers");
    CHECK(!sora_savepic_is_photo(1, 1280, 720, 1280, 720, 0, 0, 1, 4, 0, 0, 43, 0x38), "4x multisampled");
    CHECK(!sora_savepic_is_photo(1, 1280, 720, 1280, 720, 0, 0, 1, 1, 0, 1, 43, 0x38), "3D");
    CHECK(!sora_savepic_is_photo(0, 1280, 720, 1280, 720, 0, 0, 1, 1, 0, 0, 43, 0x38), "no colour");
    CHECK(!sora_savepic_is_photo(1, 720, 1280, 720, 1280, 0, 0, 1, 1, 0, 0, 43, 0x38), "turned");
    CHECK(!sora_savepic_is_picture(1, 1280, 720, 1280, 720, 0, 0, 1, 1, 0, 0), "the photo is not a save picture");
    // sora_photo_take(thumb, photo, camera, pause, key, pausemenu): key 0 = the s328 rules (SAVE / LEAVE, a photo never looked at)
    CHECK(sora_photo_take(1, 0, 0, 1, 0, 0) == SORA_PHOTO_SAVE, "key 0: a pause / autosave picture");
    CHECK(sora_photo_take(1, 0, 1, 1, 0, 0) == SORA_PHOTO_LEAVE, "key 0: the camera thumbnail left alone (as s328)");
    CHECK(sora_photo_take(1, 0, 1, 0, 0, 0) == SORA_PHOTO_SAVE, "key 0, PAUSE=0: the shape alone (as s328)");
    CHECK(sora_photo_take(0, 1, 1, 1, 0, 0) == SORA_PHOTO_NONE, "key 0: the photo is not ours");
    CHECK(sora_photo_take(0, 0, 1, 1, 0, 0) == SORA_PHOTO_NONE, "key 0: another pass");
    CHECK(sora_photo_take(1, 0, 0, 1, 1, 0) == SORA_PHOTO_SAVE, "key 1: a pause / autosave picture is still a save picture");
    CHECK(sora_photo_take(1, 0, 1, 1, 1, 0) == SORA_PHOTO_THUMB, "key 1: the camera thumbnail gets Sora");
    CHECK(sora_photo_take(1, 0, 1, 0, 1, 0) == SORA_PHOTO_SAVE, "key 1, PAUSE=0: the shape alone wins (save hold, as s328)");
    CHECK(sora_photo_take(0, 1, 1, 1, 1, 0) == SORA_PHOTO_PHOTO, "key 1: the camera photo gets Sora");
    CHECK(sora_photo_take(0, 1, 1, 0, 1, 0) == SORA_PHOTO_PHOTO, "key 1, PAUSE=0: the photo too");
    CHECK(sora_photo_take(0, 1, 0, 1, 1, 0) == SORA_PHOTO_NONE, "key 1: a photo-shaped pass with no camera screen: not ours");
    CHECK(sora_photo_take(0, 0, 1, 1, 1, 0) == SORA_PHOTO_NONE, "key 1: another pass");
    // (s334 tphoto2, review334d R7) pausemenu: a pause opened from the camera. pausemenu 0 = the old rule for every input
    for (int i = 0; i < 32; i++) {
        int th = i & 1, ph = i >> 1 & 1, cm = i >> 2 & 1, pa = i >> 3 & 1, ky = i >> 4 & 1;
        int old = th ? (!cm || !pa ? SORA_PHOTO_SAVE : ky ? SORA_PHOTO_THUMB : SORA_PHOTO_LEAVE)
                     : ph && ky && cm ? SORA_PHOTO_PHOTO : SORA_PHOTO_NONE;
        CHECK(sora_photo_take(th, ph, cm, pa, ky, 0) == old, "pausemenu 0 = the old rule (input %d)", i);
        if (!ky) CHECK(sora_photo_take(th, ph, cm, pa, ky, 1) == old, "key 0: pausemenu changes nothing (input %d)", i);
        if (!th) CHECK(sora_photo_take(th, ph, cm, pa, ky, 1) == old, "not a thumbnail: pausemenu changes nothing (input %d)", i);
    }
    CHECK(sora_photo_take(1, 0, 1, 1, 1, 1) == SORA_PHOTO_SAVE, "key 1: a pause from the camera = a save picture (LoK)");
    CHECK(sora_photo_take(1, 0, 1, 1, 0, 1) == SORA_PHOTO_LEAVE, "key 0: a pause from the camera left alone (as today)");
    CHECK(sora_photo_take(1, 0, 1, 1, 1, 0) == SORA_PHOTO_THUMB, "key 1: the album thumbnail (no PauseMenu) stays THUMB");
    {   // the real screen lists (pz2 / pv2): the pause from the camera has PauseMenu, the album thumbnail does not
        const char *pz = "BalloonMessage_00 EnemyInfo_00 CameraPointer_00 PauseMenuBG_00 AppMenuOverlay_00 Pouch_00 PauseMenuOverlay_00 BoxCursor_00";
        const char *al = "BalloonMessage_00 EnemyInfo_00 CameraPointer_00 CameraSystemWindow_00 AppMenuOverlay_00 PlayerStatus_00";
        CHECK(sora_savepic_names_have(pz, "PauseMenu") && sora_savepic_names_have(pz, "Camera"), "pz2: camera + PauseMenu");
        CHECK(!sora_savepic_names_have(al, "PauseMenu"), "album thumbnail: no PauseMenu");
    }
    // (review332f N6) other formats at 1280x720 are not the photo
    CHECK(!sora_savepic_is_photo(1, 1280, 720, 1280, 720, 0, 0, 1, 1, 0, 0, 43, 0xa), "NVN 0xa at 1280x720");
    CHECK(!sora_savepic_is_photo(1, 1280, 720, 1280, 720, 0, 0, 1, 1, 0, 0, 43, 0x3f), "NVN 0x3f at 1280x720");
    // TOTK_SORA_PHOTO_HOLD_MS (s333 tselfie2: only the cap now, default 3600000)
    CHECK(sora_photo_hold_ms(NULL) == 3600000, "photo hold cap unset");
    CHECK(sora_photo_hold_ms("") == 3600000, "photo hold cap empty");
    // (s333 tselfie2, review332f M1) the camera picture's hold = the last world update's pose + savepic's 1000 ms, capped
    CHECK(sora_photo_note_hold_ms(-1, 1000, 3600000) == 0, "no world update yet: never");
    CHECK(sora_photo_note_hold_ms(280, 1000, 3600000) == 1280, "photo note at 280 ms (s2/s3 measured ~300): 1280");
    CHECK(sora_photo_note_hold_ms(6532, 1000, 3600000) == 7532, "thumbnail at 6532 ms (measured): 7532");
    CHECK(sora_photo_note_hold_ms(25000, 1000, 3600000) == 26000, "a 20 s wait at Save to album?: 26000");
    CHECK(sora_photo_note_hold_ms(0, 1000, 3600000) == 1000, "world live: savepic's 1 s (an old pose refused)");
    CHECK(sora_photo_note_hold_ms(6532, 1000, 5000) == 5000, "the cap wins");
    CHECK(sora_photo_note_hold_ms(4000000, 1000, 3600000) == 3600000, "past the default cap");
    CHECK(sora_photo_note_hold_ms(280, 0, 3600000) == 280, "slack 0");
    CHECK(sora_photo_note_hold_ms(280, -5, 3600000) == 280, "negative slack = 0");
    CHECK(sora_photo_note_hold_ms(6532, 1000, 0) == 0, "cap 0 = never");
    CHECK(sora_photo_note_hold_ms(sora_totk_ms_max(), 10000, 3600000) == 3600000, "INT_MAX age: no overflow, cap");
    // (review332f S1) a repeating photo-shaped pass
    {
        // (s333 tselfie3: the window in ms; times = the s3 / r2 frames at 60 fps, 16.7 ms each)
        SoraPhotoGuard g = {0};
        int b = -1;
        CHECK(sora_photo_guard(&g, 34950, 1, &b) == 1 && b == 0, "the first shutter (s3 frame 2097): noted");
        CHECK(sora_photo_guard(&g, 48967, 1, &b) == 1 && b == 0, "the second shutter 14 s later: noted");
        CHECK(sora_photo_guard(&g, 48984, 1, &b) == 0 && b == 1, "again next frame: blocked, logged once");
        CHECK(sora_photo_guard(&g, 49000, 1, &b) == 0 && b == 0, "and the next: still blocked, no new line");
        CHECK(sora_photo_guard(&g, 49400, 1, &b) == 0 && b == 0, "400 ms later: still repeating");
        CHECK(sora_photo_guard(&g, 49801, 1, &b) == 1 && b == 0, "a gap of 401 ms: the stream stopped, noted");
        CHECK(sora_photo_guard(&g, 49818, 1, &b) == 0 && b == 1, "a new stream: blocked again");
        CHECK(sora_photo_guard(&g, 49835, 0, &b) == 0 && b == 0, "no camera screen: not the photo, block lifted");
        CHECK(!g.blocked, "lifted");
        CHECK(sora_photo_guard(&g, 66700, 1, &b) == 1, "a later shutter: noted");
        SoraPhotoGuard h = {0};
        CHECK(sora_photo_guard(&h, 0, 1, NULL) == 1, "time 0, NULL out: noted");
        CHECK(sora_photo_guard(&h, 83, 1, NULL) == 0 && h.blocked, "83 ms: blocked");
        // run s1's stream: 1988 frames, at 60 fps and at 15 fps: one note either way
        for (int fps = 60; fps >= 15; fps -= 45) {
            SoraPhotoGuard r1 = {0};
            int notes = 0;
            for (int fr = 0; fr < 1988; fr++) notes += sora_photo_guard(&r1, 27600 + (uint64_t)fr * 1000 / fps, 1, NULL);
            CHECK(notes == 1, "run s1's stream at %d fps: one note, not 1988 (%d)", fps, notes);
        }
        // (review333a S2) the quickest REAL re-shoot (run r2: photo passes 108 presents = 1800 ms apart, 6 times):
        // every one noted at 60, 30, 20 and 15 fps (the old 30-present window blocked them below ~17 fps)
        SoraPhotoGuard q = {0};
        int got = 0;
        for (int k = 0; k < 6; k++) got += sora_photo_guard(&q, 34083 + (uint64_t)k * 1800, 1, NULL);
        CHECK(got == 6, "r2's 6 re-shoots 1.8 s apart: all noted (%d)", got);
        SoraPhotoGuard q2 = {0};
        CHECK(sora_photo_guard(&q2, 1000, 1, NULL) && sora_photo_guard(&q2, 1401, 1, NULL), "two real photos 401 ms apart: both");
    }
    // (review332f S2) the thumbnail only for a drawn photo
    CHECK(sora_photo_thumb_ok(1, 6532, SORA_SAVEPIC_STILL_MS), "photo drawn: its thumbnail");
    CHECK(!sora_photo_thumb_ok(0, 6532, SORA_SAVEPIC_STILL_MS), "photo not drawn, world stopped: left alone");
    CHECK(!sora_photo_thumb_ok(0, 25000, SORA_SAVEPIC_STILL_MS), "pause from the camera with no photo: left alone");
    CHECK(sora_photo_thumb_ok(0, 5, SORA_SAVEPIC_STILL_MS), "world live: drawn");
    CHECK(!sora_photo_thumb_ok(0, -1, SORA_SAVEPIC_STILL_MS), "no world update yet, no photo: left alone");
    // log cap
    CHECK(sora_photo_log_this(1) && sora_photo_log_this(20) && !sora_photo_log_this(21) && !sora_photo_log_this(99) &&
              sora_photo_log_this(100) && !sora_photo_log_this(101) && sora_photo_log_this(200), "first 20, then every 100th");
    CHECK(sora_photo_hold_ms("1000") == 1000, "photo hold 1000");
    CHECK(sora_photo_hold_ms("0") == 0, "photo hold 0");
    CHECK(sora_photo_hold_ms("9999999") == 3600000, "photo hold clamped high");
    CHECK(sora_photo_hold_ms("99999999999999999999999") == 3600000, "photo hold huge");
    CHECK(sora_photo_hold_ms("-5") == 0, "photo hold negative");
    // (s333 tselfie3, review333a B1) the scene depth a picture may use
    {
        const uint64_t MS = 1000000ull, pub = 5000 * MS;
        CHECK(sora_scene_depth_ok(0, 0, 0, 0), "the screen: this frame's copy");
        CHECK(sora_scene_depth_ok(3, 0, 0, 0), "the screen: 3 presents old");
        CHECK(!sora_scene_depth_ok(4, 0, pub, pub), "the screen: 4 presents old = off (as before, camera 0)");
        CHECK(sora_scene_depth_ok(2, 1, 0, 0), "a camera picture with a fresh copy (world live)");
        CHECK(sora_scene_depth_ok(18, 1, pub + 16 * MS, pub), "the photo: the last copy made after the last publish (m1: ~300 ms later)");
        CHECK(sora_scene_depth_ok(400, 1, pub + 240 * MS, pub), "the thumbnail 6.5 s later: the same last copy");
        CHECK(sora_scene_depth_ok(400, 1, pub - 100 * MS, pub), "the copy 100 ms before the publish: still the last pose's");
        CHECK(!sora_scene_depth_ok(400, 1, pub - 101 * MS, pub), "a copy older than the last pose by > 100 ms: off");
        CHECK(!sora_scene_depth_ok(400, 1, pub - 3000 * MS, pub), "the copies stopped while the world ran: off");
        CHECK(!sora_scene_depth_ok(400, 1, 0, pub), "no copy yet: off");
        CHECK(!sora_scene_depth_ok(400, 1, pub, 0), "no publish yet: off");
        CHECK(!sora_scene_depth_ok(400, 0, pub + 16 * MS, pub), "the same copy for the screen / a save picture: off (camera only)");
        CHECK(!sora_scene_depth_ok((uint64_t)0 - 5, 0, 0, 0), "a copy counted after the present (wrap): not 'fresh'");
    }
    // (s334 tphoto, review333c S1) the scene depth only for a camera picture of the scene's shape (run uw2: TotK's photo
    // at a 2560x1080 output is the middle 16:9 of the view)
    CHECK(sora_campic_shape_ok(1920, 1080, 1280, 720), "1080p scene, 1280x720 photo: same shape");
    CHECK(sora_campic_shape_ok(2560, 1440, 1280, 720), "his 1440p: same shape");
    CHECK(sora_campic_shape_ok(1280, 720, 256, 144), "the album thumbnail: same shape");
    CHECK(sora_campic_shape_ok(1366, 768, 1280, 720), "1366x768 (0.1 pct off): same shape");
    CHECK(sora_campic_shape_ok(1920, 1046, 1280, 720), "3.3 pct off: still inside 5 pct");
    CHECK(!sora_campic_shape_ok(2560, 1080, 1280, 720), "21:9 scene, 16:9 photo (uw2): no depth");
    CHECK(!sora_campic_shape_ok(3440, 1440, 1280, 720), "3440x1440: no depth");
    CHECK(!sora_campic_shape_ok(5120, 1440, 1280, 720), "32:9: no depth");
    CHECK(!sora_campic_shape_ok(1280, 800, 1280, 720), "16:10 (Deck): no depth");
    CHECK(!sora_campic_shape_ok(1920, 1000, 1280, 720), "8 pct off: no depth");
    CHECK(sora_campic_shape_ok(0, 1080, 1280, 720) && sora_campic_shape_ok(1920, 1080, 0, 0), "a size 0: not judged here");
    CHECK(!sora_campic_shape_ok(4000000000u, 1, 1, 4000000000u), "huge sizes: no overflow (double)");
    // (s333 tselfie3, review333a S1) a photo the guard blocked clears the thumbnail flag
    CHECK(sora_photo_drawn_after_guard(1, 0, 1) == 0, "photo A drawn, photo B blocked (camera open): flag cleared");
    CHECK(sora_photo_drawn_after_guard(1, 0, 0) == 1, "a photo-shaped pass with no camera screen: flag kept");
    CHECK(sora_photo_drawn_after_guard(1, 1, 1) == 1, "a pass the guard lets through: left to the note");
    CHECK(sora_photo_drawn_after_guard(0, 0, 1) == 0, "nothing set: stays clear");
    {   // the review's case end to end: A drawn, No at Save to album?, B shot at once and blocked, B saved
        SoraPhotoGuard g = {0};
        int flag = 0;
        if (sora_photo_guard(&g, 34950, 1, NULL)) flag = 0;   // A noted (the note clears the flag) ...
        flag = 1;                                            // ... and drawn at its present
        int may = sora_photo_guard(&g, 35167, 1, NULL);      // B 217 ms later: blocked
        flag = sora_photo_drawn_after_guard(flag, may, 1);
        CHECK(!may && !sora_photo_thumb_ok(flag, 6532, SORA_SAVEPIC_STILL_MS), "B's thumbnail left alone (B has no Sora)");
    }
    // ---- (s334 tphoto2) the "Save to album?" preview (TOTK_SORA_PHOTO_PREVIEW)
    CHECK(sora_savepic_is_capture(1, 1920, 1080, 1920, 1080, 0, 0, 1, 1, 0, 0, 64, 0x3d), "the measured capture pass");
    CHECK(!sora_savepic_is_capture(1, 1920, 1080, 1920, 1080, 0, 0, 1, 1, 0, 0, 122, 0x3f), "the float image is not it");
    CHECK(!sora_savepic_is_capture(1, 1280, 720, 1280, 720, 0, 0, 1, 1, 0, 0, 64, 0x3d), "the 1280x720 0x3d is not it");
    CHECK(!sora_savepic_is_capture(1, 480, 270, 480, 270, 0, 0, 1, 1, 0, 0, 64, 0x3d), "the blur is not it");
    CHECK(!sora_savepic_is_capture(2, 1920, 1080, 1920, 1080, 0, 0, 1, 1, 0, 0, 64, 0x3d), "two colours");
    CHECK(!sora_savepic_is_capture(1, 1920, 1080, 1920, 1080, 0, 0, 1, 1, 1, 0, 64, 0x3d), "with depth");
    CHECK(!sora_savepic_is_capture(1, 3840, 2160, 1920, 1080, 1, 0, 1, 1, 0, 0, 64, 0x3d), "level 1 of a bigger one");
    CHECK(!sora_savepic_is_capture(1, 1920, 1080, 1920, 1080, 0, 1, 1, 1, 0, 0, 64, 0x3d), "layer 1");
    CHECK(!sora_savepic_is_capture(1, 1920, 1080, 1920, 1080, 0, 0, 1, 4, 0, 0, 64, 0x3d), "multisampled");
    CHECK(!sora_savepic_is_capture(1, 1920, 1080, 1920, 1080, 0, 0, 1, 1, 0, 1, 64, 0x3d), "3D");
    CHECK(!sora_savepic_is_capture(1, 1920, 1080, 1920, 1080, 0, 0, 1, 1, 0, 0, 64, 0x38), "another NVN format");
    CHECK(!sora_savepic_is_photo(1, 1920, 1080, 1920, 1080, 0, 0, 1, 1, 0, 0, 64, 0x3d), "the capture is not the photo");
    CHECK(!sora_savepic_is_picture(1, 1920, 1080, 1920, 1080, 0, 0, 1, 1, 0, 0), "the capture is not a save picture");
    {   // change 7: ARM needs CameraShutter_00, never just Camera (pv5 f2641 pause from the camera, f305 the title)
        CHECK(sora_preview_shutter("BalloonMessage_00 EnemyInfo_00 CameraPointer_00 CameraSystemWindow_00 CameraShutter_00"),
              "pv6 f2100 screens: a shutter");
        CHECK(!sora_preview_shutter("BalloonMessage_00 EnemyInfo_00 CameraPointer_00 PauseMenuBG_00 Pouch_00 PauseMenuOverlay_00"),
              "the pause from the camera: not a shutter");
        CHECK(!sora_preview_shutter("CameraPointer_00 CameraSystemWindow_00"), "the viewfinder alone: not a shutter");
        CHECK(!sora_preview_shutter(""), "the title (no screens): not a shutter");
    }
    CHECK(sora_preview_image_ok(1920, 1080, 64, 1, 1, 1, 1, 1, 0, 1), "K's own shape");
    CHECK(sora_preview_image_ok(1920, 1080, 64, 1, 1, 1, 0, 0, 0, 1), "samples / scale 0 (not filled in) = one");
    CHECK(!sora_preview_image_ok(1920, 1080, 64, 1, 1, 1, 1, 1, 1, 1), "a dropped image");
    CHECK(!sora_preview_image_ok(1920, 1080, 64, 0, 1, 1, 1, 1, 0, 1), "not 2D");
    CHECK(!sora_preview_image_ok(1920, 1080, 64, 1, 2, 1, 1, 1, 0, 1), "2 levels");
    CHECK(!sora_preview_image_ok(1920, 1080, 64, 1, 1, 2, 1, 1, 0, 1), "2 layers");
    CHECK(!sora_preview_image_ok(1920, 1080, 64, 1, 1, 1, 4, 1, 0, 1), "4 samples");
    CHECK(!sora_preview_image_ok(1920, 1080, 64, 1, 1, 1, 1, 2, 0, 1), "a shadow-scaled image");
    CHECK(!sora_preview_image_ok(480, 270, 64, 1, 1, 1, 1, 1, 0, 1), "the blur");
    CHECK(!sora_preview_image_ok(1920, 1080, 122, 1, 1, 1, 1, 1, 0, 1), "a float 1920x1080");
    // (s334 tphoto3, review334k F1) not attachable (no COLOR_ATTACHMENT usage, or BC block views) = never the preview's
    CHECK(!sora_preview_image_ok(1920, 1080, 64, 1, 1, 1, 1, 1, 0, 0), "F1: K's shape, but not a colour target");
    {   // F1 scenario: T's handle is dropped and handed to a sampled-only 1920x1080 64 texture; it is still in C's list
        const uint64_t T = 0x1111, K = 0x2222, C = 4000;
        SoraPreviewArm a = {0};
        SoraPhotoGuard g = {0};
        sora_preview_arm(&a, &g, C, 90000, T, 1, NULL);
        sora_preview_arm(&a, &g, C, 90000, K, 1, NULL);
        int reused = sora_preview_image_ok(1920, 1080, 64, 1, 1, 1, 1, 1, 0, 0);   // same handle as T, sampled only
        sora_preview_sample(&a, C, 0x3f, T, reused);
        CHECK(a.cands == 0, "F1: a reused handle of a listed image that is not a colour target: not counted");
        sora_preview_sample(&a, C, 0x3f, K, sora_preview_image_ok(1920, 1080, 64, 1, 1, 1, 1, 1, 0, 1));
        CHECK(sora_preview_decide(&a, C + 1, 0) == SORA_PREVIEW_DRAW && a.cand == K, "F1: K still drawn");
    }
    // (s334 tphoto3, review334k F2) the tex_info gate goes off once the replay is past C+1, even with no present
    CHECK(!sora_preview_gate_stale(0, 5000), "F2: nothing armed: not stale (the bit is not ours)");
    CHECK(!sora_preview_gate_stale(100, 99), "F2: an earlier frame: not stale");
    CHECK(!sora_preview_gate_stale(100, 100), "F2: C: not stale");
    CHECK(!sora_preview_gate_stale(100, 101), "F2: C+1 (the fallback frame): not stale");
    CHECK(sora_preview_gate_stale(100, 102), "F2: C+2: stale, gate off (the present still says LATE / decides)");
    CHECK(sora_preview_gate_stale(100, 100000), "F2: long after (no presents): stale");
    {   // change 2: pv5's chain at a 1280x720 output (frame C = 2055): T <- float, K <- T, T again; the float pass samples
        // K + the blur in C and every later frame; C+1's 1280x720 0x3d samples the float image. K is drawn, never T.
        const uint64_t T = 0x1111, K = 0x2222, BLUR = 0x3333, C = 2055;
        SoraPreviewArm a = {0};
        SoraPhotoGuard pg = {0}, g = {0};
        int b = 9;
        CHECK(sora_preview_arm(&a, &g, C, 69000, T, 1, &b) && !b, "C: T armed");
        CHECK(sora_preview_arm(&a, &g, C, 69000, K, 1, &b) && !b, "C: K joins (same frame, no guard)");
        CHECK(sora_preview_arm(&a, &g, C, 69001, T, 1, &b) && !b && a.n == 2, "C: T again: kept once");
        CHECK(!pg.seen, "the photo's guard is never touched");
        sora_preview_sample(&a, C, 0x3d, T, 1);      // K's pass samples T: not the float image
        sora_preview_sample(&a, C, 0x3d, 0x4444, 0); // T's pass samples the float image
        sora_preview_sample(&a, C, 0x3f, K, 1);      // the dialog: the box
        sora_preview_sample(&a, C, 0x3f, BLUR, 0);   // the dialog: the background
        CHECK(sora_preview_decide(&a, C + 1, 0) == SORA_PREVIEW_DRAW && a.cand == K, "C's present: K drawn, never T");
        sora_preview_sample(&a, C + 1, 0x3f, K, 1);
        sora_preview_sample(&a, C + 1, 0x3d, 0x4444, 0);
        CHECK(sora_preview_decide(&a, C + 1, 0) == SORA_PREVIEW_DRAW && a.cand == K, "C+1 samples K again: still one");
        sora_preview_sample(&a, C + 2, 0x3f, T, 1);   // past C+1: not counted
        CHECK(a.cands == 1 && a.cand == K, "C+2 not counted");
    }
    {   // a second qualifying image = none (review334g change 2)
        SoraPreviewArm a = {0};
        SoraPhotoGuard g = {0};
        sora_preview_arm(&a, &g, 100, 1000, 0xa, 1, NULL);
        sora_preview_arm(&a, &g, 100, 1000, 0xb, 1, NULL);
        sora_preview_sample(&a, 100, 0x3f, 0xa, 1);
        sora_preview_sample(&a, 100, 0x3f, 0xb, 1);
        CHECK(sora_preview_decide(&a, 101, 0) == SORA_PREVIEW_TWO, "two armed images both sampled: none");
        SoraPreviewArm a2 = {0};
        sora_preview_arm(&a2, &g, 900, 5000, 0xa, 1, NULL);
        sora_preview_sample(&a2, 900, 0x3f, 0xc, 1);   // a 1920x1080 64 that is not one of C's passes
        CHECK(sora_preview_decide(&a2, 901, 0) == SORA_PREVIEW_WAIT, "an image not armed: not counted (wait)");
        CHECK(sora_preview_decide(&a2, 902, 0) == SORA_PREVIEW_NONE, "nothing at C+1 either: none (check_photo FAILs)");
        CHECK(sora_preview_decide(&a2, 903, 0) == SORA_PREVIEW_LATE, "later: late");
        CHECK(sora_preview_decide(&a2, 900, 0) == SORA_PREVIEW_WAIT, "an earlier frame's present: wait");
    }
    {   // change 1 fallback: nothing in C, K sampled in C+1 = drawn at C+1's present
        SoraPreviewArm a = {0};
        SoraPhotoGuard g = {0};
        sora_preview_arm(&a, &g, 50, 1000, 0xa, 1, NULL);
        CHECK(sora_preview_decide(&a, 51, 0) == SORA_PREVIEW_WAIT, "C's present, nothing sampled: wait");
        sora_preview_sample(&a, 51, 0x3f, 0xa, 1);
        CHECK(sora_preview_decide(&a, 52, 0) == SORA_PREVIEW_DRAW, "C+1's present: drawn");
    }
    {   // change 3: the guard: a new frame within 400 ms is blocked, never un-arms; the arm frame's own passes pass
        SoraPreviewArm a = {0};
        SoraPhotoGuard g = {0};
        int b = 0;
        CHECK(sora_preview_arm(&a, &g, 10, 1000, 0xa, 1, &b), "first shutter armed");
        CHECK(!sora_preview_arm(&a, &g, 11, 1016, 0xa, 1, &b) && b, "a repeat 16 ms later: blocked, said once");
        CHECK(a.frame == 10 && a.n == 1, "the blocked repeat never un-arms");
        CHECK(!sora_preview_arm(&a, &g, 12, 1033, 0xa, 1, &b) && !b, "still repeating: blocked, not said again");
        CHECK(sora_preview_arm(&a, &g, 400, 9000, 0xd, 1, &b) && a.frame == 400 && a.n == 1 && !a.cands, "a later shutter: new arm");
        CHECK(!sora_preview_arm(&a, &g, 401, 9100, 0xd, 0, &b) && a.frame == 400, "no CameraShutter: nothing, still armed");
        CHECK(!sora_preview_arm(&a, &g, 401, 9100, 0, 1, &b), "no image: nothing");
        SoraPreviewArm f = {0};
        for (int i = 0; i < 6; i++) sora_preview_arm(&f, &g, 2000, 20000, 0x100 + (uint64_t)i, 1, NULL);
        CHECK(f.n == SORA_PREVIEW_MAX, "at most 4 passes kept");
    }
    {   // change 6: another picture due at the same present wins, whichever was noted first
        SoraPreviewArm a = {0};
        SoraPhotoGuard g = {0};
        sora_preview_arm(&a, &g, 70, 1000, 0xa, 1, NULL);   // preview armed first, the other noted later in C
        sora_preview_sample(&a, 70, 0x3f, 0xa, 1);
        CHECK(sora_preview_decide(&a, 71, 1) == SORA_PREVIEW_OTHER, "preview first, another later: the other wins");
        SoraPreviewArm b2 = {0};
        int other_noted = 1;                                 // the other noted first in C, then the preview armed
        sora_preview_arm(&b2, &g, 80, 5000, 0xa, 1, NULL);
        sora_preview_sample(&b2, 80, 0x3f, 0xa, 1);
        CHECK(sora_preview_decide(&b2, 81, other_noted) == SORA_PREVIEW_OTHER, "another first, preview later: the other wins");
        CHECK(sora_preview_decide(&b2, 81, 0) == SORA_PREVIEW_DRAW, "nothing else due: drawn");
    }
    CHECK(sora_preview_color(NULL) == SORA_PREVIEW_COLOR_DEFAULT && sora_preview_color("") == SORA_PREVIEW_COLOR_DEFAULT,
          "colour mode unset: default");
    CHECK(sora_preview_color("0") == 0 && sora_preview_color("1") == 1 && sora_preview_color("2") == 2, "colour modes");
    CHECK(sora_preview_color("3") == SORA_PREVIEW_COLOR_DEFAULT && sora_preview_color("12") == SORA_PREVIEW_COLOR_DEFAULT,
          "colour mode junk: default");
    printf("sora_savepic_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
