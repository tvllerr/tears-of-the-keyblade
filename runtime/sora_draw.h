// Sora in TotK: Sora's own draw pass (runtime/sora_draw_win.c, in totk.exe), ported from Sora in BotW's
// runtime/sora_draw.c / sora_draw.h (D:/SoraBotW/src/sw-a41). Windows only for now, like the driver DLL loader.
// The DLL calls the game-thread half through totk.dll.a (each is __declspec(dllexport)); the present (gfx_present.c
// present_image) calls the render-thread half.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define SORA_DRAW_API __declspec(dllexport)   // in totk.dll.a for the driver DLL

// ---- game thread (the driver DLL, from the player update): what to draw. Same meaning as Sora in BotW's sora_draw.h.
// Pose of mset slot <slot> at <clock> KH frames (between baked frames: blended), the body at Link's feet (the Player
// actor's position, sora_totk_link_pos) facing <face> (rad, direction (sin, cos) in world x, z), KH cm -> metres *
// <scale> (0.01 = KH2's own size). Unknown slot: the last pose stays.
SORA_DRAW_API void sora_draw_pose(int slot, float clock, float face, float scale);
SORA_DRAW_API void sora_draw_off(void);   // nothing drawn until the next pose (every actor)
SORA_DRAW_API int sora_draw_bone_count(void);
SORA_DRAW_API bool sora_draw_slot_pose(int slot, float clock, float *out);
SORA_DRAW_API void sora_draw_world(const float *bones, float face, float scale);
SORA_DRAW_API void sora_draw_tint(float r, float g, float b, float amount);
// (s321 menus, LoK sora_draw_screen / sora_draw_screen_mask) screen mode: the next poses use the camera eye / target / fovy
// (metres, rad) given here instead of TotK's, the body is drawn without the scene depth and the drop shadow, and not inside
// the mask rectangle (fractions of the game picture x0 y0 x1 y1; x1 <= x0 = none). on 0 = TotK's camera (and no mask).
SORA_DRAW_API void sora_draw_screen(int on, const double eye[3], const double target[3], float fovy);
SORA_DRAW_API void sora_draw_screen_mask(float x0, float y0, float x1, float y1);
// (s321 light) Legend of Kairi's sora_draw_light: n = 16 floats, L0 = the sun's direction (world, toward the sun) + style
// (0 = off: today's look; 1 KH2 soft, 2 toon, 3 BotW soft), L1 = the sun's rgb + amount (0..1), L2 = the ambient top rgb +
// floor, L3 = the ambient bottom rgb + the saturation change (0 = none). Tears keeps the probe's brightness; the block
// gives the key light's direction and the key / shade hue (sora_body_fs.frag). Last call wins; all 0 = off.
SORA_DRAW_API void sora_draw_light(const float *p, int n);
// (s323 fire, gap audit J1) Legend of Kairi's sora_draw_point_light (sw-a41 runtime/sora_draw.h): one point light on the
// bodies, p = {world x, y, z, reach (m), r, g, b, strength}; strength 0 = none. n >= 8. A light not sent again within
// 0.5 s is dropped (LoK: 30 frames, for a DLL reloaded mid-fire).
SORA_DRAW_API void sora_draw_point_light(const float *p, int n);
// (s323 fire, J2) LoK's sora_draw_flame_front: up to two burning fires whose flames go back over the bodies where they are
// nearer the camera: p = {fire 0 x, y, z, radius, fire 1 x, y, z, radius, strength (0 off), threshold}; radius 0 = no
// fire. n >= 10. While one is fresh (strength > 0, a fire) the present copies the game's picture for the body shader.
SORA_DRAW_API void sora_draw_flame_front(const float *p, int n);

// Draw actors: one bake pair each (sorabake 'SKRG' model + 'SKRP' pose), Sora = actor 0.
#define SORA_DRAW_ACTORS 48
SORA_DRAW_API int sora_draw_actor_load(const char *model_path, const char *pose_path);
SORA_DRAW_API int sora_draw_actor_capacity(void);
SORA_DRAW_API void sora_draw_set_body(int id);
SORA_DRAW_API int sora_draw_body(void);
SORA_DRAW_API void sora_draw_actor_pose(int id, int slot, float clock, const float feet[3], float face, float scale);
SORA_DRAW_API void sora_draw_actor_world(int id, const float *bones, const float feet[3], float face, float scale);
SORA_DRAW_API int sora_draw_actor_bone_count(int id);
SORA_DRAW_API bool sora_draw_actor_slot_pose(int id, int slot, float clock, float *out);
SORA_DRAW_API int sora_draw_actor_slot_frames(int id, int slot);   // (TotK) baked frames of the slot, 0 = no such slot
SORA_DRAW_API void sora_draw_actor_off(int id);
SORA_DRAW_API void sora_draw_actor_tint(int id, float r, float g, float b, float amount);
SORA_DRAW_API void sora_draw_actor_weapon(int id, bool shown);
SORA_DRAW_API void sora_draw_actor_blade(int id, int chain, int alt);
// (s320 kbthrow, Sora in BotW s58's sora_draw_actor_weapon_at without its <bones> form) The weapon groups drawn DETACHED
// from the hand: the bake's weapon bones (the last ones, hung on the hand: Sora's Keyblade 12; found from the ATTR_WEAPON
// groups) with their current hand pose made relative to the first weapon bone (rigid), placed at world <pos> (metres)
// turned by <yaw> (rad, as face), KH cm -> m * <scale>. Drawn even while sora_draw_actor_weapon(id, false) hides the hand
// one. pos NULL = back on the hand. Rides with the next pose / world draw, stays until changed.
SORA_DRAW_API void sora_draw_actor_weapon_at(int id, const float pos[3], float yaw, float scale);
// (s321 partyfx, Sora in BotW s58's sora_draw_actor_weapon_at WITH its <bones> form: Goofy Bash's shield spinning in flight)
// As sora_draw_actor_weapon_at, plus <bones> = n 3x4 matrices of the weapon's own motion (its own space, KH cm: LoK's
// goofy_weapon_flight.bin, W_EX030 motion 201) used instead of the rigid hand pose. More bones than the mesh's weapon
// bones = the weapon skeleton from its root: its last ones are used (LoK s58: Goofy's shield mesh sits on 1 of its 4).
// bones NULL = exactly sora_draw_actor_weapon_at. A count that still does not match = not drawn detached (one line).
SORA_DRAW_API void sora_draw_actor_weapon_at_bones(int id, const float *bones, int n, const float pos[3], float yaw, float scale);
// Kept so Sora in BotW's sora.c links; the values are stored, not used: TotK's drop shadow (s319, sora_draw_win.c,
// TOTK_SORA_SHADOW) finds the ground under him in the scene depth below, not at sora.c's floor height.
SORA_DRAW_API void sora_draw_shadow(float floor_y, float strength);
SORA_DRAW_API void sora_draw_shadow_shape(float radius, float fade_h, float min_scale, float min_alpha);
SORA_DRAW_API void sora_draw_ghost(float alpha);
SORA_DRAW_API void sora_draw_actor_shadow(int id, float floor_y, float strength);
SORA_DRAW_API void sora_draw_actor_shadow_shape(int id, float radius, float fade_h, float min_scale, float min_alpha);
SORA_DRAW_API void sora_draw_actor_ghost(int id, float alpha);
// Why the body is not on screen: 1 + the first latched failure, else 0 + the latest skip reason; *drawn_frame = the
// present count of the last frame a body was drawn (0 = never). Any thread.
SORA_DRAW_API int sora_draw_diag(char *why, int cap, uint64_t *drawn_frame);

// ---- render thread (gfx_present.c present_image, under its lock)
// 1 when a pose is waiting to be drawn (the present then sets up a target for sora_draw_present_vk).
int sora_draw_present_want(void);
// TOTK_SORA_SHOT_AT=<s>,<s>,... (world-clock seconds) + TOTK_SORA_SHOT_DIR=<dir>: the path of the
// swapchain picture to save at this present (gfx_present.c's capture, the menu test shot's), else NULL.
const char *sora_draw_shot_due(void);
// (s320 lockon) Where the camera of this present's body draw (sora_draw_present_vk's, the newest published one) puts the
// world point w (metres) in the picture rectangle to {x, y, w, h}: 1 + *x, *y target pixels; 0 behind the camera or no
// camera yet. For the HUD's lock-on icon (sora_hud_win.c, Sora in BotW's sora_draw_project). Render thread.
int sora_draw_project(const float w[3], const int to[4], float *x, float *y);
#ifdef VK_VERSION_1_0
// Records Sora's pass into cb (outside any rendering; its own dynamic rendering with a depth image of its own, tested
// against the scene depth of sora_scene_get in the fragment shader): target = a view in COLOR_ATTACHMENT_OPTIMAL of ext's size, fmt its format; to = where the game's picture
// lies in it {x, y, w, h}; pic_w / pic_h = the game picture's size (its aspect ratio is the camera's); layer = the target
// is HDR10's RGBA8 menu image (premultiplied over a clear 0, vk_hdr_ui_compose); clear = clear the target to 0 first.
// slot = the present's frame slot (its fence was waited: that slot's vertex buffer is free). Leaves a colour-attachment
// write -> colour-attachment read/write memory barrier behind. 1 when a body was drawn.
int sora_draw_present_vk(VkCommandBuffer cb, unsigned slot, VkImageView target, VkFormat fmt, VkExtent2D ext,
                         const int to[4], int pic_w, int pic_h, int layer, int clear);
// (step 7) Before sora_draw_present_vk, outside any rendering: the game's picture src (layout lay, format fmt, tex_w x
// tex_h; crop = the part presented {x, y, w, h}, to = where it lies in the swapchain image) around Sora's place is
// averaged into a small image of his (the light he is drawn with: the world's brightness around him), and the crop is
// noted for the scene depth's mapping. hdr: src is vk_hdr.c's float picture (HUD-relative), white = the picture's
// white against the HUD's (vk_hdr_support). Leaves a transfer -> fragment-read barrier behind.
void sora_draw_probe_vk(VkCommandBuffer cb, VkImage src, VkImageLayout lay, VkFormat fmt, int tex_w, int tex_h,
                        const int crop[4], const int to[4], int hdr, float white);
// (s319 fxhdr) HDR10, before vk_hdr_encode, outside any rendering: KH2's additive effects (sora_fx_win.c) into a copy
// of the game's float picture src (GENERAL, fmt, tex_w x tex_h; crop = the presented part). Returns that copy
// (RGBA16F crop[2] x crop[3], GENERAL: encode it with the rectangle {0, 0, crop[2], crop[3]}) or VK_NULL_HANDLE
// (nothing to add, TOTK_SORA_FX_HDR=0, an 8-bit picture: encode src as before). Keeps the camera and the effect list
// for this present's sora_draw_present_vk.
VkImage sora_draw_hdr_fx_vk(VkCommandBuffer cb, unsigned slot, VkImage src, VkFormat fmt, int tex_w, int tex_h, const int crop[4]);

// (step 7) The scene depth (runtime/sora_scene_win.c): the replay copies TotK's 3D-scene depth at the bloom chain's
// first pass; the present samples the copy (GENERAL, a depth-aspect view) to hide Sora behind the world.
typedef struct {
    VkImageView view;        // the copy (VK_NULL_HANDLE: none yet)
    uint32_t w, h;           // the scene's size in it (from texel 0, 0)
    float lin[4];            // distance along the view axis t = (lin0 + lin1 d) / (lin2 + lin3 d) of a depth value d
    int lin_ok;              // the scene camera was read (lin is valid)
    uint64_t frame;          // gfx_counters.frames at the copy
    uint64_t copies;
    uint64_t ns;             // (s333 tselfie3) plat_now_ns() at the copy: camera pictures take the last pose's copy
} SoraScene;
struct VkExec;
void sora_scene_pass(struct VkExec *ex);   // vk_exec.c vk_exec_pass_begin (sequential replay, replay thread)
int sora_scene_get(SoraScene *out);        // the present: the latest copy; 0 none
// (s328 savepic, runtime/sora_savepic_win.c) TotK's save picture: vk_exec.c vk_exec_pass_begin + vk_exec_xfer.c
// vk_exec_op_xfer (sequential replay, replay thread)
void sora_savepic_pass(struct VkExec *ex);
void sora_savepic_xfer(struct VkExec *ex, uint32_t op, const void *payload);
// (s334 tphoto2) vk_exec_draw.c tex_info calls sora_savepic_sampled (teximg = the bound slot's const VkTexImage *, under
// the texture lock) only while sora_savepic_probe_flag is nonzero: bit 1 = TOTK_SORA_SAVEPIC_PROBE=1 (tests only: what the
// camera's pictures are made from), bit 2 = a camera shutter frame is armed and its "Save to album?" capture not decided
// yet (TOTK_SORA_PHOTO_PREVIEW=1, review334g change 4). 0 = the replay's calls exactly as before.
extern int sora_savepic_probe_flag;
void sora_savepic_sampled(struct VkExec *ex, const void *teximg);
// the present (gfx_present.c present_image, after Sora's pass, outside any rendering): Sora into the picture the replay
// noted, when it is this present's frame's (TOTK_SORA_SAVEPIC=1)
void sora_savepic_present_vk(VkCommandBuffer cb, unsigned slot, uint64_t frame);
// (sora_draw_win.c) Sora's body pass into img (GENERAL, colour, w x h = the whole game picture; left GENERAL) with the
// newest poses when published within hold_ns; slot = the present's (FRAMES 2: the pass takes slot + 2). 1 = drawn.
int sora_draw_thumb_vk(VkCommandBuffer cb, unsigned slot, VkImage img, VkFormat fmt, uint32_t w, uint32_t h, uint64_t hold_ns);
// (s333 tselfie3) the same, for a camera picture (TOTK_SORA_PHOTO): the scene depth may be the last pose's copy
// (sora_savepic.h sora_scene_depth_ok); *depth = 1 when the body was tested against the scene depth, -1 (s334 tphoto)
// when it was not because the picture is not the scene's shape (sora_campic_shape_ok), else 0
int sora_draw_campic_vk(VkCommandBuffer cb, unsigned slot, VkImage img, VkFormat fmt, uint32_t w, uint32_t h, uint64_t hold_ns,
                        int *depth);
// (s334 tphoto2) the same, for the camera's "Save to album?" capture (TOTK_SORA_PHOTO_PREVIEW): its own pipeline latch;
// color (TOTK_SORA_PHOTO_PREVIEW_COLOR, tests only) 0 = sRGB codes out + the light probe read as linear (the photo path's
// rule for a UNORM picture), 1 = codes out + probe read as codes, 2 = linear out + probe linear (the default: measured)
int sora_draw_preview_vk(VkCommandBuffer cb, unsigned slot, VkImage img, VkFormat fmt, uint32_t w, uint32_t h, uint64_t hold_ns,
                         int color, int *depth);
#endif
// (step 7) 1 while a body was posed lately (the replay copies the scene depth only then). Any thread, no lock.
int sora_draw_scene_wanted(void);
// (s328 costmeter, sora_draw_win.c) the mod cost meter's exe half: running ns totals the driver reads (sora_totk_cost_read,
// tools/sora/driver/sora_totk_cost.h). game = the game thread's skin publish (sora_draw_actor_pose / _world) + the KH2 effects
// tick (sora_fx_swing*); present = the present's mod passes (gfx_present.c: HDR effects copy, probe, body, HUD, save picture,
// KH2 menu); gpu = those passes' GPU time (timestamps only with TOTK_SORA_COSTGPU=1, default 0: the command stream unchanged).
// Counting only: no behaviour. out[0] game ns, [1] present ns, [2] presents counted, [3] gpu ns, [4] gpu samples.
void sora_cost_game_add(uint64_t ns);
void sora_cost_present_add(uint64_t ns);
void sora_cost_gpu_add(uint64_t ns);
__declspec(dllexport) void sora_totk_cost_read(uint64_t out[5]);
