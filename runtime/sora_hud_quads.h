// Sora in TotK (s320 menu slice A1): KH2's pause-menu ("camp") quad layer in totk.exe (runtime/sora_camp_win.c), the
// port of Sora in BotW's sora_hud.c camp layer (D:/SoraBotW/src/sw-a41/runtime/sora_hud.c: sora_hud_quads, camp_load,
// itempic_load, make_camp_pipeline, camp_draw). The driver DLL queues quads through totk.dll.a; the present draws them.
//
// Coordinates: KH2's PS2 virtual frame, 512 x 416 px, laid on the game picture as sora_hud.c camp_draw does: scale
// s_y = picture height / 416, s_x = s_y * 416 / 384 (KH2's pixel aspect), x 256 at the picture's centre (16:9 shows
// x -85..597), y 0 at the picture's top.
//
// Texture ids (tex):
//   0 = camp sheet   D:/SoraBotW/data/hud/camp.bin image 0 (1024 x 1024 RGBA8, u / v in texels of its LOGICAL 256 x 256)
//   1 = sys font     camp.bin image 1 (1024 x 512, u / v in texels of its logical 512 x 256)
//   2 = solid colour (no texture; the same as flags bit0)
//   3 = Keyblade pictures  D:/SoraBotW/data/hud/itempic.bin ('SKIP', 1536 x 1280 atlas, u / v in ATLAS texels; the cell
//       grid is in its header, the DLL's sora_camp_pic.h knows it). Skipped when itempic.bin is missing
//       (sora_hud_itempic_ready() = 0).
//   (LoK's tex 4, a BotW pouch picture, does not exist in TotK: such quads are skipped.)
// Colours: 0xAABBGGRR, KH2's scale (0x80 = 1.0; multiplied with the texel, then clamped to 1).
// blend: 0 normal (premultiplied over), 1 add (dst + src), 2 subtract (dst - src, VK_BLEND_OP_REVERSE_SUBTRACT).
//   (HDR10: the quads go into vk_hdr.c's RGBA8 menu layer: add / subtract then act on what the layer already holds,
//   i.e. the menu's own quads drawn before them, not on TotK's picture; as LoK's HDR layer, s250.)
#pragma once
#include <stdint.h>

#ifndef SORA_HUD_API
#define SORA_HUD_API __declspec(dllexport)   // in totk.dll.a for the driver DLL
#endif

#define SORA_HUD_Q_SOLID 1u     // flags bit0: solid colour, no texture (tex ignored)
#define SORA_HUD_Q_WRAP 2u      // flags bit1: UV repeat inside wrap[] (OpenKH's UV scroll)
#define SORA_HUD_Q_CORNERS 4u   // flags bit2 (ADDED s320 A1): the 4-corner form below instead of x .. rgba

// The brief's fixed fields first; the fields after `flags` were ADDED at the end (s320 A1) because KH2's camp quads
// (LoK sora_camp_seq.h) are 4-corner sprites (rotation / skew / mirror), have 4 corner colours (KH2's gradients) and a
// UV wrap REGION, which one rectangle + one colour cannot carry. A quad that leaves them 0 is the plain form.
struct SoraTkQuad {
    float x, y, w, h;          // top-left + size in KH2 px (w or h < 0 mirrors)
    float u0, v0, u1, v1;      // texels (see the ids above) at the top-left / bottom-right corners
    uint32_t rgba;             // 0xAABBGGRR, 0x80 = 1.0
    uint16_t tex;              // texture id (above)
    uint8_t blend;             // 0 normal, 1 add, 2 subtract (others = 0)
    uint8_t flags;             // SORA_HUD_Q_*
    // ---- ADDED (s320 A1)
    float wrap[4];             // SORA_HUD_Q_WRAP: repeat region in texels l, r, t, b (r > l repeats u; b > t repeats v;
                               //   all 0 = the whole texture)
    float cx[4], cy[4];        // SORA_HUD_Q_CORNERS: corner positions, KH2 px, TL TR BL BR (OpenKH Vec0..3)
    float cu[4], cv[4];        //   their texels
    uint32_t ccol[4];          //   their colours (0xAABBGGRR, 0x80 = 1.0)
};
// sora_camp_seq.h (LoK's camp, included by the driver unchanged) defines its OWN SoraHudQuad (x[4], y[4], ...) under
// SORA_HUD_QUAD_DEFINED. Include it FIRST and use `struct SoraTkQuad` here; without it SoraHudQuad = this struct.
#ifndef SORA_HUD_QUAD_DEFINED
#define SORA_HUD_QUAD_DEFINED
typedef struct SoraTkQuad SoraHudQuad;
#endif

// One LoK camp quad (sora_camp_seq.h's SoraHudQuad: x[4] y[4] u[4] v[4] col[4] wrap[4] tex blend) into a SoraTkQuad:
// same texture ids, same texels, same KH2 px, so the driver passes cp_tick's quads through unchanged.
#define SORA_TKQUAD_FROM_CS(d, s)                                                                                     \
    do {                                                                                                              \
        struct SoraTkQuad *d_ = (d);                                                                                  \
        float mnx_ = (s)->x[0], mny_ = (s)->y[0], mxx_ = (s)->x[0], mxy_ = (s)->y[0];                                 \
        for (int k_ = 0; k_ < 4; k_++) {                                                                              \
            d_->cx[k_] = (s)->x[k_], d_->cy[k_] = (s)->y[k_], d_->cu[k_] = (s)->u[k_], d_->cv[k_] = (s)->v[k_];       \
            d_->ccol[k_] = (s)->col[k_], d_->wrap[k_] = (s)->wrap[k_];                                                \
            if ((s)->x[k_] < mnx_) mnx_ = (s)->x[k_];                                                                 \
            if ((s)->x[k_] > mxx_) mxx_ = (s)->x[k_];                                                                 \
            if ((s)->y[k_] < mny_) mny_ = (s)->y[k_];                                                                 \
            if ((s)->y[k_] > mxy_) mxy_ = (s)->y[k_];                                                                 \
        }                                                                                                             \
        d_->x = mnx_, d_->y = mny_, d_->w = mxx_ - mnx_, d_->h = mxy_ - mny_;                                         \
        d_->u0 = (s)->u[0], d_->v0 = (s)->v[0], d_->u1 = (s)->u[3], d_->v1 = (s)->v[3], d_->rgba = (s)->col[0];       \
        d_->tex = (s)->tex, d_->blend = (s)->blend;                                                                   \
        d_->flags = (uint8_t)(SORA_HUD_Q_CORNERS | ((s)->tex == 2 ? SORA_HUD_Q_SOLID : 0) |                           \
                              ((s)->wrap[1] > (s)->wrap[0] || (s)->wrap[3] > (s)->wrap[2] ? SORA_HUD_Q_WRAP : 0));    \
    } while (0)

// ---- game thread or the present thread (the driver DLL; any thread, under a lock)
// Queue n quads (copied, drawn in order, <= 2048: more are clipped, logged once) for the next presents. They show until
// 3 presents pass without a call (TOTK_SORA_QUADS_STALE=<n> presents), so a caller resends every frame; n <= 0 or
// q == NULL hides them now. While they show, KH2's HUD (sora_hud_win.c) draws nothing: the menu owns the screen.
// The stale rule counts presents, not time or player updates: TotK's pause stops the player update, the present runs on.
SORA_HUD_API void sora_hud_quads(const struct SoraTkQuad *q, int n);
// (s323 screens, Legend of Kairi's sora_hud_notice, s183 kairi-diag) One small text notice (the "Sora can't be drawn" line):
// quads in the same KH2 512 x 416 frame as sora_hud_quads (texture ids above), drawn LAST, over the menu and its text,
// whether or not a menu shows; it does not hide KH2's HUD. Copied (<= 512, more are dropped); gone 3 presents after the last
// call (TOTK_SORA_QUADS_STALE), so a caller resends every frame; n <= 0 or q == NULL hides it now. Looked up by name.
SORA_HUD_API void sora_hud_notice(const struct SoraTkQuad *q, int n);
// 1 = itempic.bin is loaded (tex 3 quads draw); 0 = not (yet): it loads on the first present that draws quads, so ask
// again later; -1 = missing / bad / TOTK_SORA_ITEMPIC=0 (tex 3 never draws).
SORA_HUD_API int sora_hud_itempic_ready(void);
// 1 = the quads were drawn at the last present.
SORA_HUD_API int sora_hud_quads_shown(void);
// (s324 tcoop01, Legend of Kairi's sora_hud_label_slot: Sora in BotW runtime/sora_hud.c, mp Task 7 / mp4) a co-op friend's
// name plate: slot 0..3 (one per friend), n quads in KH2 px built around 0, 0 = the plate's anchor (LoK sora_net_plate.h
// plate_quads: centred on x 0, bottom on y 0), anchored at world (TotK metres), projected at each present with the camera
// of the body draw (sora_draw_project). Drawn over KH2's HUD (they do not hide it), not while the menu's quads own the
// screen, not behind the camera. Copied (<= 64 per slot); gone 3 presents after the slot's last call (TOTK_SORA_QUADS_STALE),
// so a caller resends every frame; n <= 0, q NULL or world NULL hides that slot now. sora_hud_label = slot 0. Looked up by
// name (the co-op driver; an exe without them = no plate, logged once there). No caller = nothing drawn, nothing loaded.
SORA_HUD_API void sora_hud_label_slot(int slot, const float world[3], const struct SoraTkQuad *q, int n);
SORA_HUD_API void sora_hud_label(const float world[3], const struct SoraTkQuad *q, int n);

// ---- render thread (gfx_present.c present_image, under its lock)
// Once per present, before the draw: advances the present count; 1 = quads are fresh (draw them this present).
// Also the test path: TOTK_SORA_QUADTEST=1 (start env, default 0) queues a test set of camp.bin pieces each present.
int sora_camp_want(void);
// 1 = quads are fresh at this present (sora_hud_win.c: the HUD steps aside).
int sora_camp_shown_now(void);
#ifdef VK_VERSION_1_0
// Records the quads after Sora's pass and before the in-game menu overlay. SDR (hdr 0): into dst / dst_view (the
// swapchain image), moving it to COLOR_ATTACHMENT_OPTIMAL from *last (updated with *stage / *write). HDR10 (hdr 1): into
// layer when Sora's pass already holds vk_hdr.c's menu layer, else into a fresh vk_hdr_ui_target cleared here.
// Returns the HDR10 layer that now holds the frame's UI (layer, or the new one when quads were drawn into it; the caller
// composes it as Sora's), else layer unchanged.
VkImageView sora_camp_present_vk(VkCommandBuffer cb, unsigned slot, VkImage dst, VkImageView dst_view, VkFormat fmt,
                                 VkExtent2D ext, const int to[4], int hdr, VkImageView layer, VkImageLayout *last,
                                 VkPipelineStageFlags2 *stage, VkAccessFlags2 *write);
#endif
