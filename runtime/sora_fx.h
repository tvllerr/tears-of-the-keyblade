// Sora in TotK (Tears of the Keyblade): KH2's own effects for Sora (runtime/sora_fx_win.c, in totk.exe), ported from
// Sora in BotW's runtime/sora_fx.c (D:/SoraBotW/src/sw-a41 @ 6eb6afd7). First part (s319 fx): the Keyblade swing
// ribbon and the hit sparks, what the combo needs; the same player plays every other fx.bin element (spells later).
//
// Data: D:/SoraBotW/data/fx/fx.bin (Sora in BotW's tools/fxbake.py: KH2's effect elements, KH2's HD effect textures,
// KH2's weapon_trail windows per mset slot), memory-mapped, read only. The blade's grip / tip per KH2 frame of each
// swing: D:/SoraBotW/data/sora_hits.bin (sorabake hitbake, the same file the driver's combo reads).
//   TOTK_SORA_FX=<path>|0        fx.bin (default above; 0 = no effects at all: nothing is loaded or drawn)
//   TOTK_SORA_FX_PACKS=1         (s328 fxpack) also load fx_hl_<kind>.bin next to fx.bin (one effect pack per Heartless /
//                                boss kind, runtime/sora_fx_packs.h; their names are found first, ids from 0x4000). Read
//                                once at start; default 0 = fx.bin alone, as before
//   TOTK_SORA_FX_TRAIL=0         no swing ribbon (sparks stay)             (live)
//   TOTK_SORA_FX_SPARKS=0        sora_fx_hit draws nothing                 (live)
//   TOTK_SORA_FX_TRAIL_LIFE=<f>  KH frames a ribbon sample lives (BotW's 9; GUESS, KH2's own is not known) (live)
//   TOTK_SORA_FX_TRAIL_FADE=<n>  0 vertex fade x texture (BotW's default), 1 texture alone, 2 + last quarter (live)
//   TOTK_SORA_FX_TRAIL_SMOOTH=<n> 0 straight quads, 1 adaptive spline (default), 2..8 fixed sub-steps (live)
//   TOTK_SORA_FX_BIAS=<m>        the scene depth hides an effect only this much nearer (0.05 m + 0.2 %) (live)
//   TOTK_SORA_FX_LOG=1           one line per spawn / end
//   TOTK_SORA_FX_TEST_SPARKS=1   (tests, until step 9's hits) a spark at the blade tip at the start of every hit window
//   TOTK_SORA_HITS=<path>        sora_hits.bin (default D:/SoraBotW/data/sora_hits.bin; the driver's key)
//   TOTK_SORA_FX_HDR=0           (s319 fxhdr) HDR10: additive effects in the menu image as s319 fx did (faint over a
//                                bright picture); default 1 = in the game's float picture, as strong as SDR (live)
//   TOTK_SORA_FX_HDR_MAX=<f>     HDR10 float picture: the light's ceiling in picture whites (default 0 = the display's
//                                peak; 1 = SDR's clip at white) (live)
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define SORA_FX_API __declspec(dllexport)   // in totk.dll.a for the driver DLL

// ---- game thread (the driver DLL, its player update; one caller at a time)
// Once per driver update, swinging or not: advances every effect by the world clock since the last call (KH2 60 Hz
// frames; a pause / load stops them) and feeds the swing ribbon. slot = the mset slot of the playing swing (A300 604,
// A302 612 ...), -1 = no swing (the ribbon fades out); clock = its KH frame; face / scale = what the driver gives
// sora_draw_pose (the body stands at Link's feet, sora_totk_link_pos). The ribbon is drawn inside KH2's weapon_trail
// windows of that slot (fx.bin), from the blade's baked grip -> tip (sora_hits.bin, Sora in BotW's blade_world).
SORA_FX_API void sora_fx_swing(int slot, float clock, float face, float scale);
// (s321 polish, Legend of Kairi sora.c blade_hits_one -> kbfx_trail -> sora_fx_trail_ex) sora_fx_swing with the ribbons
// fed by the caller: a Drive Form's own blades. nb blades (0..2; ribbon r = blade r, the other ribbon gets no sample and
// fades out), seg = nb x {grip xyz, tip xyz} in TotK metres (the driver's blade_world of the form's own hit bake), on[r] =
// the window is open (the driver asks sora_fx_trail_open with the form's own window slot, LoK sora_ffx.h
// ffx_trail_win_form). Everything else (the clock, the sparks' face / scale, the tick) as sora_fx_swing. Each ribbon
// has the look sora_fx_trail_style gave it (default the Kingdom Key's kb00_trail). The driver finds these by GetProcAddress:
// an exe before s321 polish has none, and the driver then calls sora_fx_swing as before.
SORA_FX_API void sora_fx_swing_blades(int slot, float clock, float face, float scale, int nb, const float *seg, const int *on);
// KH2's weapon_trail range of fx.bin row `slot` (a form's own rows at slot + 10000 x (form + 1)) covers clock: 1 / 0,
// -1 = no fx.bin (Sora in BotW's sora_fx_trail_window)
SORA_FX_API int sora_fx_trail_open(int slot, float clock);
// (s321 kbribbon, Legend of Kairi sora_kbfx.h kbfx_trail: sora_fx_trail_ex(blade, ..., d->trail, ...)) ribbon r's look from
// now on: style = an fx.bin element id (a Keyblade's "kb<xx>_trail", KH2 W_EX010_<xx>.a.us element 10; the driver finds
// it with sora_fx_find), -1 = the white gradient, < -1 = the Kingdom Key's kb00_trail again (what every ribbon had
// before; a fresh exe starts so). Returns 0, -1 = r is not 0 / 1. sora_fx_swing / sora_fx_swing_blades draw ribbon r with
// it. The driver finds this by GetProcAddress: an exe before s321 kbribbon has none (every ribbon the Kingdom Key's).
SORA_FX_API int sora_fx_trail_style(int r, int style);
// (s321 partyfx, Legend of Kairi sora_fx.c, as sora_party.h pfx_ribbon calls them) the party stand-ins' own swing ribbons:
// sora_fx_trail_slots = how many ribbons the exe has (4: 0 / 1 Sora's, 2 / 3 the party's; s324 tcoop02: 8, the party on 7 / 6, a co-op friend k on 2 + 2k / 3 + 2k); sora_fx_trail_put = LoK's
// sora_fx_trail_ex on ribbon r (2 .. sora_fx_trail_slots() - 1, else -1): one grip / tip sample (TotK metres) when on != 0, style = an fx.bin
// element id for its look (the stand-in's "pfx_<key>_trail"), -1 = the white gradient; flags 1 = texture v 0 at the grip.
// on 0 = no sample (the ribbon fades over its life). Aged and drawn by the next sora_fx_swing / _swing_blades tick.
SORA_FX_API int sora_fx_trail_slots(void);
SORA_FX_API int sora_fx_trail_put(int r, const float grip[3], const float tip[3], int on, int style, int flags);
// fx.bin element id of name, -1 = none / no fx.bin (LoK sora_fx_id: sora_ffx.h asks for "final_fx_20" = the s93 form rows)
SORA_FX_API int sora_fx_find(const char *name);
// A KH2 hit spark (Kingdom Key: W_EX010 element 1 "hit", finisher element 2 "hit_finish") at pos (TotK metres; NULL =
// the blade's tip of the latest sora_fx_swing), kind 0 = a combo hit, else a finisher hit (KH2 window kind 1 / 2).
// Returns the element's handle, -1 = not drawn (no fx.bin, sparks off).
SORA_FX_API int sora_fx_hit(const float pos[3], int kind);
// Any fx.bin element by name at pos facing yaw (rad), KH cm -> metres * scale (0.01 = KH2's size). -1 = unknown / off.
SORA_FX_API int sora_fx_event(const char *name, const float pos[3], float yaw, float scale);
// (s324 tcoop02) sora_fx_event by the fx.bin element id (sora_fx_find's): a co-op friend's effect events carry ids, as in
// Legend of Kairi (sora_net.h net_note_fx). -1 = unknown / off. An exe before s324 tcoop02 has none (the driver: no friend fx).
SORA_FX_API int sora_fx_spawn_id(int id, const float pos[3], float yaw, float scale);
SORA_FX_API void sora_fx_clear(void);   // every element and the ribbon off at once
// (s320 magic) a live element by the handle sora_fx_event returned (Sora in BotW's sora_fx.c names): 1 while it plays;
// its new place + yaw (this frame); off at once; faded out over `frames` KH frames (KH2's fade rate), then off.
// A handle is a slot: once the element ended, the slot may hold a newer one (as in BotW): check alive first.
SORA_FX_API int sora_fx_alive(int h);
SORA_FX_API void sora_fx_move(int h, const float pos[3], float yaw);
// (s324 t013c, LoK sora_fx_orient) m = 3 rows turning the element in model space before its yaw; NULL = no turn
SORA_FX_API void sora_fx_orient(int h, const float m[9]);
SORA_FX_API void sora_fx_kill(int h);
SORA_FX_API void sora_fx_fadeout(int h, float frames);
// (s320 orbs) how many elements are live now, and the spawn serial of the element in slot h (0 = the slot is empty): a caller
// keeping a handle checks the slot still holds ITS element before moving / killing it (Sora in BotW's g_fx_gen / fx_mine)
SORA_FX_API int sora_fx_count(void);
SORA_FX_API uint32_t sora_fx_serial(int h);

// ---- render thread (runtime/sora_draw_win.c sora_draw_present_vk, under gfx_present.c's lock)
#ifdef VK_VERSION_1_0
// Outside any rendering, before Sora's pass: takes the game thread's latest effects (none when older than 250 ms:
// Sora not posed), uploads fx.bin's textures once, fills slot's vertex buffer. Returns how many triangles' vertices
// wait for sora_fx_draw_vk (0 = nothing to draw); origin = the world point the vertices are relative to (metres).
int sora_fx_prepare_vk(VkCommandBuffer cb, unsigned slot, double origin[3]);
// Inside Sora's dynamic rendering, after his bodies (his depth: the effects are hidden behind him, never write it).
typedef struct {
    VkCommandBuffer cb;
    unsigned slot;                 // = sora_fx_prepare_vk's
    VkFormat fmt;                  // the colour target's format
    int layer;                     // 1 = HDR10's RGBA8 menu image (premultiplied coverage), as the body's pipelines
    int srgb;                      // the target encodes sRGB itself (the shader writes linear)
    float white;                   // the picture's white in the target's units (the body's o.z)
    int scene_on;                  // set 1 holds this frame's scene depth (the body's k.z)
    VkDescriptorSetLayout dsl1;    // the body's set 1 layout (scene depth, probe, the per-present uniform block)
    VkDescriptorSet set1;          // ... and this present's set, its dynamic offset
    uint32_t uoff;
    float mvp[16];                 // the body's camera relative to origin (sora_draw_win.c build_mvp), column-major
    float eye[3];                  // the eye relative to origin
    VkViewport vp;
    VkRect2D sc;
    // (s321 amd) non-NULL (sora_draw_win.c, Legend of Kairi's drawperf C4 off, the default): a fresh copy of set1 for one
    // draw from this present's pool; set 0 is then bound first and this fresh set 1 right after it at every set-0 bind
    VkDescriptorSet (*fresh1)(VkDescriptorSet set1);
} SoraFxPass;
void sora_fx_draw_vk(const SoraFxPass *p);
// (s319 fxhdr) HDR10, before vk_hdr_encode (runtime/sora_draw_win.c sora_draw_hdr_fx_vk), outside any rendering:
// sora_fx_hdr_wanted = the key is on and nothing failed; sora_fx_hdr_prepare_vk = sora_fx_prepare_vk for this present,
// kept for its later sora_fx_prepare_vk (the same list in both passes), returns 0 when no additive batch waits;
// sora_fx_hdr_vk draws those into a copy of the float picture's crop (the game's image is only read) and returns
// the copy (RGBA16F crop[2] x crop[3], GENERAL, for vk_hdr_encode in its place), VK_NULL_HANDLE = nothing done.
// That present's sora_fx_draw_vk then adds the additive light in the menu image over his body only.
typedef struct {
    VkCommandBuffer cb;
    unsigned slot;
    VkImage src;                   // the game's float picture (GENERAL, sampled) ...
    VkFormat fmt;                  // ... its format
    int crop[4];                   // the presented part of it {x, y, w, h}
    float white;                   // the picture's white in its units (vk_hdr_support's game / HUD white)
    int scene_on;
    VkDescriptorSetLayout dsl1;    // as SoraFxPass (the uniform block's scene depth values must be this frame's)
    VkDescriptorSet set1;
    uint32_t uoff;
    float zm[4];                   // a crop pixel -> its scene depth texel: xy * zm.xy + zm.zw
    float mvp[16], eye[3];         // as SoraFxPass (the crop's aspect)
    VkDescriptorSet (*fresh1)(VkDescriptorSet set1);   // as SoraFxPass (s321 amd)
} SoraFxHdr;
int sora_fx_hdr_wanted(void);
int sora_fx_hdr_prepare_vk(VkCommandBuffer cb, unsigned slot, double origin[3]);
VkImage sora_fx_hdr_vk(const SoraFxHdr *h);
#endif
