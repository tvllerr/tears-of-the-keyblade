// Sora in TotK (Tears of the Keyblade), s319 fx: KH2's own effects for Sora, ported from Sora in BotW's
// runtime/sora_fx.c (D:/SoraBotW/src/sw-a41 @ 6eb6afd7; recon D:/SoraBotW/recon/S35_HELPER_X_FX.md). API + keys:
// runtime/sora_fx.h. First part: the Keyblade swing ribbon and the hit sparks the combo needs.
//
// Copied from sora_fx.c with the same names (its lines 59-572, its game-free half): the fx.bin pack (pack_load,
// map_all, fx_prefetch, sora_fx_id), the live elements (sora_fx_spawn, sora_fx_tick: KH2 re:0x2BD190's frame step), the
// owner pose ring (PHF2 age), emit_inst (KH2 effect space -> sorabake model space -> the world; camera-space offsets
// turned by the camera), the ribbon (sora_fx_trail_ex, the centripetal Catmull-Rom of s97 b11-trail, the s247 life /
// fade, the s89 per-Keyblade look from "kb00_trail" = KH2 W_EX010 element 10), sora_fx_trail_window. Sora in BotW's
// blade_world (sora.c, with s247 bladeslerp) is ported here too: the ribbon's grip / tip come from sora_hits.bin.
// Left out for now (no caller in TotK yet): (s324 t013c: sora_fx_orient is ported) _move / _fadeout / _kill (spells, the Keyblade appear
// flash), the remote ribbons (TRAIL_N 8 -> 2: s321 polish's 2nd blade), the per-Keyblade sets other than the Kingdom Key (sora_kbfx.h; s321 kbribbon: the ribbons' look is per Keyblade,
// sora_fx_trail_style, the sparks are still the Kingdom Key's),
// kbspan (the Kingdom Key's factor is 1), the finisher's root yaw (TotK's draw has none either).
//
// What differs from BotW (TotK's): the effects are drawn in Sora's own pass at present (sora_draw_win.c, after his
// bodies, inside his dynamic rendering, his depth, test LEQUAL, no write) with precompiled shaders
// (runtime/shaders/sora_fx_{vs,fs}), the body's set 1 (TotK's scene depth copy, sora_scene_win.c) and the body's
// 128-byte push block layout (rev2 F3); the commands go straight into the present's command buffer; the vertices are
// relative to an origin near Sora (world coordinates of thousands of metres, as the body's); the camera for the
// camera-space offsets is sora_totk_camera (freecam's tap); the clock is TotK's world clock (frame_step_world_us).
// On an HDR10 swapchain the effects go into the menu image with the body (premultiplied coverage, the HUD's white);
// (s319 fxhdr) the additive ones into the game's float picture instead (sora_fx_hdr_vk, TOTK_SORA_FX_HDR).
//
// Threads: sora_fx_swing / _hit / _event run on the driver's thread (TotK's player update, one at a time), build the
// frame's triangles and publish them under g_lock; the present copies the latest list out (sora_fx_prepare_vk).
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "cfg.h"
#include "host.h"
#include "platform/platform.h"
#include "vk.h"
#include "sora_fx.h"
#include "sora_host.h"
#include "sora_fx_vs_spv.h"
#include "sora_fx_fs_spv.h"
#include "sora_fx_hdr_fs_spv.h"   // (s319 fxhdr)
#include "hdr_fullscreen_spv.h"   // (s319 fxhdr: vk_hdr.c's one-triangle vertex shader)

#define LOG(...) rt_logf(__VA_ARGS__)

#define FX_SLOTS 32
#define FX_RING 64          // owner poses kept per element (PHF2 age: frames since the pose a vertex follows)
#define FX_MAX_DRAWS 512
#define FX_MAX_VERTS 65536  // per frame, all elements (fire_1.2's biggest frame is 840 verts; cure_1.3's 1038)
#define TRAIL_SAMPLES 64    // (TotK: the driver runs ~200 updates a second; 9 KH frames = 0.15 s = ~30 samples)
#define TRAIL_LIFE 9.0f     // KH frames a ribbon sample lives (GUESS, BotW's default; KH2's own is in element 10's data)
#define FX_ALPHA_REF 0.002f // KH2's alpha test (PHF2 sampler.alphaRef of every chosen batch)
#define KH_FPS 60.0f
#define STALE_NS 250000000ull  // no new list for this long = Sora is not posed: nothing drawn
#define VB_SLOTS 4             // = sora_draw_win.c's (the present's slot mod this)

// ------------------------------------------------------------------ the pack
#include "sora_fx_packs.h"  // (s328 fxpack, = Legend of Kairi's runtime/sora_fx_packs.h) records + pack table: fx.bin = pack 0, fx_hl_<kind>.bin = 1..

static uint8_t *g_pack;
static bool g_mapped;  // g_pack is a file view (map_all), not a malloc
static uint32_t g_ntex, g_neff, g_nframes, g_nbatch, g_nvert, g_ntrail;
static const FTex *g_tex;
static const FEff *g_eff;
static const FFrame *g_frame;
static const FBatch *g_batch;
static const FVert *g_vert;
static const FTrail *g_trail;
static int g_state;  // 0 not loaded, 1 ready, -1 off
static bool g_log, g_trail_on = true, g_sparks_on = true, g_test_sparks;
static int g_trail_smooth = 1;  // ribbon smoothing: 0 straight quads, 1 adaptive spline, 2..8 fixed sub-steps
static float g_bias = 0.05f;
// (s328 fxpack, LoK sora_fx.c) every loaded pack: pk[0] = fx.bin (the g_* above point into it), pk[1..] = the Heartless / boss kind
// packs next to it (data/fx/fx_hl_<kind>.bin), start-time key TOTK_SORA_FX_PACKS=1 (default OFF = fx.bin alone, exactly as before)
static FxPacks g_fxp;
static float g_trail_life = TRAIL_LIFE;
static int g_trail_fade;
static unsigned g_cfg_seen = ~0u;
// (s319 fxhdr) HDR10: the additive batches go into the game's float picture (sora_fx_hdr_vk) instead of the menu image
#ifndef SORA_FX_HDR_DEF
#define SORA_FX_HDR_DEF 1
#endif
static volatile int g_hdr = SORA_FX_HDR_DEF;
static volatile float g_hdr_max;   // the light's ceiling in picture whites (0 = the display's peak)

static int g_hdr_said;
static float knob_f(const char *name, float def) {
    const char *e = cfg_get(name);
    if (!e || !*e) return def;
    float v = (float)atof(e);
    return isfinite(v) ? v : def;
}
void sora_fx_trail_smooth(int n);
void sora_fx_trail_life(float kh_frames);
void sora_fx_trail_fade(int mode);
// the live keys, again when the settings change (cfg_version)
static void knobs(void) {
    unsigned v = cfg_version();
    if (v == g_cfg_seen) return;
    g_cfg_seen = v;
    g_trail_on = knob_f("TOTK_SORA_FX_TRAIL", 1) != 0;
    g_sparks_on = knob_f("TOTK_SORA_FX_SPARKS", 1) != 0;
    g_test_sparks = knob_f("TOTK_SORA_FX_TEST_SPARKS", 0) != 0;
    g_bias = knob_f("TOTK_SORA_FX_BIAS", 0.05f);
    sora_fx_trail_life(knob_f("TOTK_SORA_FX_TRAIL_LIFE", TRAIL_LIFE));
    sora_fx_trail_fade((int)knob_f("TOTK_SORA_FX_TRAIL_FADE", 0));
    sora_fx_trail_smooth((int)knob_f("TOTK_SORA_FX_TRAIL_SMOOTH", 1));
    g_log = knob_f("TOTK_SORA_FX_LOG", 0) != 0;
    int hdr = knob_f("TOTK_SORA_FX_HDR", SORA_FX_HDR_DEF) != 0;
    float hmax = knob_f("TOTK_SORA_FX_HDR_MAX", 0);
    if (!g_hdr_said || hdr != g_hdr || hmax != g_hdr_max) {   // (one line when a key changes)
        g_hdr_said = 1;
        LOG("[sora-fx] HDR10: additive effects %s, light ceiling %.2f picture whites (0 = the display's peak)\n",
            hdr ? "into the float picture (TOTK_SORA_FX_HDR=1)" : "into the menu image, the s319 fx way (TOTK_SORA_FX_HDR=0)", hmax);
    }
    g_hdr = hdr, g_hdr_max = hmax;
    LOG("[sora-fx] ribbon %s (life %.1f KH frames, fade %d, smooth %d), sparks %s%s, scene depth bias %.3f m\n",
        g_trail_on ? "on" : "off (TOTK_SORA_FX_TRAIL=0)", g_trail_life, g_trail_fade, g_trail_smooth,
        g_sparks_on ? "on" : "off (TOTK_SORA_FX_SPARKS=0)", g_test_sparks ? " + test sparks at every hit window" : "", g_bias);
}

// fx.bin is MAPPED (Sora in BotW s136); Windows pages in only what is drawn. (s320 rev3 N3) a READ-ONLY view: nothing
// writes into the pack, and a copy-on-write view of 1.97 GB is charged in full against the commit limit
static uint8_t *map_all(const char *path, size_t *n) {
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return NULL;
    LARGE_INTEGER sz;
    uint8_t *b = NULL;
    if (GetFileSizeEx(f, &sz) && sz.QuadPart > 64) {
        HANDLE m = CreateFileMappingA(f, NULL, PAGE_READONLY, 0, 0, NULL);
        if (m) {
            b = (uint8_t *)MapViewOfFile(m, FILE_MAP_READ, 0, 0, 0);
            CloseHandle(m);  // (the view keeps the mapping alive)
        }
        if (b) *n = (size_t)sz.QuadPart;
    }
    CloseHandle(f);
    return b;
}

static void fx_prefetch(int id) {
    typedef struct { void *va; size_t n; } Range;  // = WIN32_MEMORY_RANGE_ENTRY
    typedef BOOL(WINAPI * PrefetchFn)(HANDLE, ULONG_PTR, Range *, ULONG);
    static PrefetchFn fn;
    static int looked;
    if (!looked) looked = 1, fn = (PrefetchFn)(void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "PrefetchVirtualMemory");
    uint32_t l;
    const FxPack *pk = fxp_of(&g_fxp, id, &l);  // (s328 fxpack: the element's own pack)
    if (!fn || !pk || !pk->mapped) return;
    const FEff *e = &pk->eff[l];
    if (!e->frames || e->first_frame + e->frames > pk->nframes) return;
    const FFrame *f0 = &pk->frame[e->first_frame], *f1 = &pk->frame[e->first_frame + e->frames - 1];
    if (!f0->n || !f1->n || f0->first_batch >= pk->nbatch || f1->first_batch + f1->n > pk->nbatch) return;
    uint32_t v0 = pk->batch[f0->first_batch].first;
    const FBatch *bl = &pk->batch[f1->first_batch + f1->n - 1];
    uint64_t v1 = (uint64_t)bl->first + bl->n;
    if (v1 <= v0 || v1 > pk->nvert) return;  // (not laid out in order: no hint)
    Range r = {(void *)(pk->vert + v0), (size_t)(v1 - v0) * sizeof(FVert)};
    fn(GetCurrentProcess(), 1, &r, 0);
}

// (s328 fxpack, LoK sora_fx.c packs_load) the kind packs next to fx.bin (sora_fx_packs.h), mapped read-only like fx.bin. Start-time
// key TOTK_SORA_FX_PACKS=1 (default OFF: fx.bin alone, as before). A bad pack is skipped with one line; the others load.
static void packs_load(const char *fxbin) {
    if (knob_f("TOTK_SORA_FX_PACKS", 0) == 0) return;
    char dir[1024], names[FXP_MAX - 1][FXP_NAME];
    fxp_dir_of(fxbin, dir, sizeof dir);
    int nn = fxp_list(dir, names, FXP_MAX - 1), got = 0;
    for (int i = 0; i < nn; i++) {
        char path[1200], why[160] = "";
        snprintf(path, sizeof path, "%s/%s", dir, names[i]);
        size_t n = 0;
        uint8_t *m = map_all(path, &n);
        FxPack p;
        if (!m || !fxp_parse(&p, m, n, why, sizeof why) || !fxp_add(&g_fxp, &p, why, sizeof why)) {
            LOG("[sora-fx] pack %s skipped: %s\n", path, m ? why : "cannot map it");
            if (m) UnmapViewOfFile(m);
            continue;
        }
        FxPack *d = &g_fxp.pk[g_fxp.n - 1];
        d->mapped = true;
        snprintf(d->file, sizeof d->file, "%s", names[i]);
        got++;
        LOG("[sora-fx] pack %s: %.0f MB mapped, %u elements (ids %u..%u), %u verts, %u textures\n", names[i], n / 1048576.0, d->neff,
            d->id0, d->id0 + d->neff - 1, d->nvert, d->ntex);
    }
    LOG("[sora-fx] packs on (TOTK_SORA_FX_PACKS=1): %d of %d fx_hl_*.bin in %s loaded; names are looked up in them first, then fx.bin\n",
        got, nn, dir);
}

static bool pack_load(void) {
    const char *e = cfg_get("TOTK_SORA_FX");
    if (e && *e && !strcmp(e, "0")) { LOG("[sora-fx] off (TOTK_SORA_FX=0)\n"); return false; }
    const char *path = e && *e ? e : "D:/SoraBotW/data/fx/fx.bin";
    size_t n = 0;
    g_pack = map_all(path, &n), g_mapped = g_pack != NULL;
    if (!g_pack || memcmp(g_pack, "SKFX", 4)) { LOG("[sora-fx] no effect pack at %s: no KH2 effects\n", path); return false; }
    const uint32_t *h = (const uint32_t *)g_pack;
    if (h[1] != 1) { LOG("[sora-fx] %s: version %u, want 1\n", path, h[1]); return false; }
    g_ntex = h[2], g_neff = h[3], g_nframes = h[4], g_nbatch = h[5], g_nvert = h[6], g_ntrail = h[7];
    uint32_t off_tex = h[8], off_eff = h[9], off_frame = h[10], off_batch = h[11], off_vert = h[12], off_trail = h[13], off_pix = h[14], pix_bytes = h[15];
    // (s320 rev3 N4) every table inside the file (a short or damaged pack = effects off, never a fault on the game thread)
    struct { uint64_t off, bytes; const char *what; } tab[] = {
        {off_tex, (uint64_t)g_ntex * sizeof(FTex), "texture"}, {off_eff, (uint64_t)g_neff * sizeof(FEff), "element"},
        {off_frame, (uint64_t)g_nframes * sizeof(FFrame), "frame"}, {off_batch, (uint64_t)g_nbatch * sizeof(FBatch), "batch"},
        {off_vert, (uint64_t)g_nvert * sizeof(FVert), "vertex"}, {off_trail, (uint64_t)g_ntrail * sizeof(FTrail), "trail"},
        {off_pix, pix_bytes, "pixel"}};
    for (size_t i = 0; i < sizeof tab / sizeof *tab; i++)
        if (tab[i].off < 64 || tab[i].off + tab[i].bytes > n) {
            LOG("[sora-fx] %s: truncated (%s table outside the file)\n", path, tab[i].what);
            return false;
        }
    if (!g_ntex) {
        LOG("[sora-fx] %s: no textures\n", path);
        return false;
    }
    g_tex = (const FTex *)(g_pack + off_tex), g_eff = (const FEff *)(g_pack + off_eff), g_frame = (const FFrame *)(g_pack + off_frame);
    g_batch = (const FBatch *)(g_pack + off_batch), g_vert = (const FVert *)(g_pack + off_vert), g_trail = (const FTrail *)(g_pack + off_trail);
    for (uint32_t i = 0; i < g_ntex; i++)   // (TotK: every texture must lie inside the pixel block before the upload reads it)
        if ((uint64_t)g_tex[i].off + (uint64_t)g_tex[i].w * g_tex[i].h * 4 > pix_bytes || !g_tex[i].w || !g_tex[i].h) {
            LOG("[sora-fx] %s: texture %u outside the pack\n", path, i);
            return false;
        }
    LOG("[sora-fx] %s: %.0f MB mapped; %u elements, %u frames, %u batches, %u verts, %u textures (%.1f MB), %u trail windows\n",
        path, n / 1048576.0, g_neff, g_nframes, g_nbatch, g_nvert, g_ntex, pix_bytes / 1048576.0, g_ntrail);
    FxPack p0;
    fxp_header(&p0, g_pack, n);
    p0.mapped = g_mapped;
    snprintf(p0.file, sizeof p0.file, "fx.bin");
    fxp_set_base(&g_fxp, &p0);
    packs_load(path);
    return true;
}

static bool ready(void) {
    if (!g_state) g_state = pack_load() ? 1 : -1;
    return g_state == 1;
}

static int sora_fx_id(const char *name) {
    if (!ready() || !name) return -1;
    int id = fxp_find(&g_fxp, name);  // (s328 fxpack: the kind packs first, then fx.bin; packs off = fx.bin's loop as before)
    if (id >= 0) return id;
    static char warned[8][32];
    static int nwarn;
    for (int i = 0; i < nwarn; i++) if (!strncmp(warned[i], name, 32)) return -1;
    if (nwarn < 8) strncpy(warned[nwarn++], name, 31);
    LOG("[sora-fx] unknown element \"%s\"\n", name);
    return -1;
}

// ------------------------------------------------------------------ live elements (game thread)
typedef struct {
    bool on, loops, fading;
    int eff;
    float frame, alpha, fade, rate, scale;
    uint32_t serial;
    float ring[FX_RING][4];  // owner pose per frame: x y z yaw; ring[head] = this frame's
    int head, filled;
    bool orient;  // (s324 t013c, LoK sora_fx.c kbdrawfx) sora_fx_orient: rot turns the element in model space before the yaw
    float rot[9];
} Inst;
static Inst g_inst[FX_SLOTS];
static uint32_t g_serial;

static void inst_push_pose(Inst *in, const float pos[3], float yaw) {
    in->head = (in->head + 1) % FX_RING;
    in->ring[in->head][0] = pos[0], in->ring[in->head][1] = pos[1], in->ring[in->head][2] = pos[2], in->ring[in->head][3] = yaw;
    if (in->filled < FX_RING) in->filled++;
}

// (s320 rev3 N4) an element whose frames and their batch ranges lie inside the pack's tables (emit_inst indexes them
// unchecked): checked at each spawn, a damaged one is skipped (logged once per element)
static bool elem_ok(int id) {
    uint32_t l;
    const FxPack *pk = fxp_of(&g_fxp, id, &l);  // (s328 fxpack: its own pack; a kind pack passed fxp_parse already)
    if (!pk) return false;
    const FEff *e = &pk->eff[l];
    bool good = e->frames > 0 && (uint64_t)e->first_frame + e->frames <= pk->nframes;
    for (uint32_t f = 0; good && f < e->frames; f++)
        good = (uint64_t)pk->frame[e->first_frame + f].first_batch + pk->frame[e->first_frame + f].n <= pk->nbatch;
    if (!good) {
        static int warned[8], nwarn;
        int seen = 0;
        for (int i = 0; i < nwarn; i++) seen |= warned[i] == id;
        if (!seen) {
            if (nwarn < 8) warned[nwarn++] = id;
            LOG("[sora-fx] element %d (%.32s) is damaged (%u frames from %u; the pack has %u frames, %u batches): skipped\n",
                id, e->name, e->frames, e->first_frame, pk->nframes, pk->nbatch);
        }
    }
    return good;
}

static int sora_fx_spawn(int id, const float pos[3], float yaw, float scale) {
    const FEff *ef = ready() ? fxp_eff(&g_fxp, id) : NULL;  // (s328 fxpack: any pack's element; off = 0 .. g_neff - 1 as before)
    if (!ef || !pos || !elem_ok(id)) return -1;
    int i = -1;
    for (int k = 0; k < FX_SLOTS && i < 0; k++) if (!g_inst[k].on) i = k;
    if (i < 0) {  // all busy: the oldest-running one-shot gives way (a loop only if nothing else)
        float best = -1;
        for (int k = 0; k < FX_SLOTS; k++)
            if (!g_inst[k].loops && g_inst[k].frame > best) best = g_inst[k].frame, i = k;
        if (i < 0) i = 0;
        if (g_log) LOG("[sora-fx] evict slot %d (%s) for %s\n", i, fxp_eff(&g_fxp, g_inst[i].eff)->name, ef->name);
    }
    Inst *in = &g_inst[i];
    memset(in, 0, sizeof *in);
    in->on = true, in->eff = id, in->loops = ef->loops != 0, in->alpha = 1, in->fade = 1, in->scale = scale;
    in->serial = ++g_serial;
    in->head = -1;
    inst_push_pose(in, pos, yaw);
    fx_prefetch(id);  // (start paging its frames in now)
    if (g_log) LOG("[sora-fx] spawn %s at %.2f %.2f %.2f yaw %.0f (slot %d, %u frames%s)\n", ef->name, pos[0], pos[1], pos[2],
                   yaw * 57.29578f, i, ef->frames, in->loops ? ", loop" : "");
    return i;
}

SORA_FX_API int sora_fx_event(const char *name, const float pos[3], float yaw, float scale) {
    return sora_fx_spawn(sora_fx_id(name), pos, yaw, scale);
}
// (s324 tcoop02, Legend of Kairi sora_fx.c sora_fx_spawn by id: a co-op friend's fx event carries the fx.bin element id
// sora_fx_find gave on his game; both games read the same fx.bin) the element by id; -1 = unknown / off
SORA_FX_API int sora_fx_spawn_id(int id, const float pos[3], float yaw, float scale) { return sora_fx_spawn(id, pos, yaw, scale); }

// (s320 magic) a live element by its handle, as Sora in BotW's sora_fx.c (same names, same bodies): the spells move
// their ring / shard / glow with Sora or along their flight, fade them out (KH2 re:0x2BE630) or cut them short
SORA_FX_API int sora_fx_alive(int h) { return h >= 0 && h < FX_SLOTS && g_inst[h].on; }
// (s320 orbs) Sora in BotW's sora_fx_count + g_fx_gen[h] (here the spawn serial the slot already keeps)
SORA_FX_API int sora_fx_count(void) {
    int n = 0;
    for (int k = 0; k < FX_SLOTS; k++) n += g_inst[k].on;
    return n;
}
SORA_FX_API uint32_t sora_fx_serial(int h) { return sora_fx_alive(h) ? g_inst[h].serial : 0; }
// (s324 t013c, LoK sora_fx.c sora_fx_orient, same body) m = 3 rows, model space -> model space, applied before the yaw
// (the Keyblade appear flash along the drawn blade, sora_totk_kbtog.h); NULL = no turn. Nobody calls it = as before.
SORA_FX_API void sora_fx_orient(int h, const float m[9]) {
    if (!sora_fx_alive(h)) return;
    Inst *in = &g_inst[h];
    in->orient = m != NULL;
    if (m) memcpy(in->rot, m, sizeof in->rot);
}
SORA_FX_API void sora_fx_move(int h, const float pos[3], float yaw) {
    if (!sora_fx_alive(h) || !pos) return;
    Inst *in = &g_inst[h];
    in->ring[in->head][0] = pos[0], in->ring[in->head][1] = pos[1], in->ring[in->head][2] = pos[2], in->ring[in->head][3] = yaw;
}
SORA_FX_API void sora_fx_kill(int h) {
    if (!sora_fx_alive(h)) return;
    if (g_log) LOG("[sora-fx] kill %s (slot %d)\n", fxp_eff(&g_fxp, g_inst[h].eff)->name, h);
    g_inst[h].on = false;
}
SORA_FX_API void sora_fx_fadeout(int h, float frames) {
    if (!sora_fx_alive(h)) return;
    if (frames <= 0) { sora_fx_kill(h); return; }
    Inst *in = &g_inst[h];
    in->fading = true, in->rate = -in->fade / frames;   // KH2 re:0x2BE630: fade += rate per frame, alpha *= fade while > 0
}

static volatile int g_live;   // live elements after the last tick (log)

// ------------------------------------------------------------------ the ribbon (game thread)
// (TotK: 0 = the main blade; (s321 polish) 1 = a Drive Form's 2nd blade (Valor's left / Master's / Final's), fed only by
// sora_fx_swing_blades; BotW 8 = + the remote players'; (s321 partyfx) 2 / 3 = the party stand-ins' own ribbons (LoK
// sora_pfx.h pfx_ribbon_slot: the top two), fed only by sora_fx_trail_put)
// (s324 tcoop02, LoK mp4 sora_fx.c TRAIL_N 8: 4 players x 2 blades) 8 ribbons: a co-op friend k draws on 2 + 2k / 3 + 2k
// (the co-op driver's sora_totk_netav.h), the party stand-ins on the top two (pfx_ribbon_slot: 7 / 6 now, 3 / 2 before);
// a single-player driver only feeds 0 / 1 (Sora) and the party's two: the four others stay empty (never drawn)
#define TRAIL_SORA 2   // Sora's ribbons (sora_fx_swing / _swing_blades / _trail_style)
#define TRAIL_N 8
typedef struct { float grip[3], tip[3], age; bool used; } TSample;
static TSample g_ts[TRAIL_N][TRAIL_SAMPLES];
static int g_ts_head[TRAIL_N] = {-1, -1, -1, -1, -1, -1, -1, -1}, g_ts_n[TRAIL_N];
static bool g_ts_fresh[TRAIL_N];  // a sample arrived this frame
static int g_ts_style[TRAIL_N] = {-1, -1, -1, -1, -1, -1, -1, -1}, g_ts_flags[TRAIL_N];

static void sora_fx_trail_ex(int r, const float grip[3], const float tip[3], bool on, int style, int flags) {
    if (!ready() || !g_trail_on || r < 0 || r >= TRAIL_N) return;
    g_ts_style[r] = style >= 0 && (uint32_t)style < g_neff ? style : -1, g_ts_flags[r] = flags;
    if (!on || !grip || !tip) return;
    g_ts_head[r] = (g_ts_head[r] + 1) % TRAIL_SAMPLES;
    TSample *s = &g_ts[r][g_ts_head[r]];
    memcpy(s->grip, grip, sizeof s->grip), memcpy(s->tip, tip, sizeof s->tip);
    s->age = 0, s->used = true;
    if (g_ts_n[r] < TRAIL_SAMPLES) g_ts_n[r]++;
    g_ts_fresh[r] = true;
}

void sora_fx_trail_smooth(int n) { g_trail_smooth = n < 0 ? 0 : n > 8 ? 8 : n; }
void sora_fx_trail_life(float kh_frames) { g_trail_life = kh_frames < 2 ? 2 : kh_frames > 40 ? 40 : kh_frames; }
void sora_fx_trail_fade(int mode) { g_trail_fade = mode < 0 ? 0 : mode > 2 ? 2 : mode; }
static uint8_t trail_alpha(float u) {
    float a = g_trail_fade == 1 ? 1 : g_trail_fade == 2 ? (1 - u) * 4 : 1 - u;
    return (uint8_t)(255 * (a < 0 ? 0 : a > 1 ? 1 : a));
}

static bool sora_fx_trail_window(int slot, float clock) {
    if (!ready()) return false;
    for (uint32_t i = 0; i < g_ntrail; i++)
        if ((int)g_trail[i].slot == slot && clock >= (float)g_trail[i].start && (g_trail[i].end == 0xFFFFFFFFu || clock <= (float)g_trail[i].end))
            return true;
    return false;
}

// ------------------------------------------------------------------ the frame's triangles (game thread -> render thread)
typedef struct { float x, y, z, u, v; uint8_t rgba[4]; } DVert;  // 24 bytes (relative to the list's origin)
_Static_assert(sizeof(DVert) == 24, "DVert must match the pipeline's vertex input");
typedef struct { uint16_t tex; uint8_t blend, clamp; uint32_t first, n; } Draw;
typedef struct { DVert *v; Draw *d; uint32_t nv, nd; double origin[3]; uint64_t ns; } DList;
static PlatMutex g_lock = PLAT_MUTEX_INIT;
static DList g_local, g_shared;  // the game thread's build buffer, the published one

static bool lists_alloc(void) {
    if (g_local.v) return true;
    g_local.v = malloc(sizeof(DVert) * FX_MAX_VERTS), g_local.d = malloc(sizeof(Draw) * FX_MAX_DRAWS);
    g_shared.v = malloc(sizeof(DVert) * FX_MAX_VERTS), g_shared.d = malloc(sizeof(Draw) * FX_MAX_DRAWS);
    return g_local.v && g_local.d && g_shared.v && g_shared.d;
}

static Draw *draw_begin(DList *l, uint16_t tex, uint8_t blend, uint8_t clamp) {
    if (l->nd && l->d[l->nd - 1].tex == tex && l->d[l->nd - 1].blend == blend && l->d[l->nd - 1].clamp == clamp) return &l->d[l->nd - 1];
    if (l->nd >= FX_MAX_DRAWS) return NULL;
    Draw *d = &l->d[l->nd++];
    d->tex = tex, d->blend = blend, d->clamp = clamp, d->first = l->nv, d->n = 0;
    return d;
}

// One element's frame into the list. view = the camera's 3x4 view rows (world -> camera, GL axes: x right, y up,
// z back); a recorded camera-space offset (KH: x right, y down, z forward) becomes the world vector R^T (ox, -oy, -oz).
static void emit_inst(DList *l, const Inst *in, const float view[12]) {
    uint32_t el;
    const FxPack *pk = fxp_of(&g_fxp, in->eff, &el);  // (s328 fxpack: the element's own pack; fx.bin's = the g_* tables)
    if (!pk) return;
    const FEff *e = &pk->eff[el];
    int f = (int)in->frame;
    if (f < 0) f = 0;
    if (f >= (int)e->frames) f = (int)e->frames - 1;
    const FFrame *fr = &pk->frame[e->first_frame + f];
    bool bound = (e->pax & 1) && !(e->pax & 4);
    float a_mul = in->alpha;
    for (uint32_t b = 0; b < fr->n; b++) {
        const FBatch *bt = &pk->batch[fr->first_batch + b];
        if ((uint64_t)bt->first + bt->n > pk->nvert || (uint64_t)l->nv + bt->n > FX_MAX_VERTS) break;
        // (BotW s40) blend 2 (KH2 blending off / dst ZERO): only cure_flower / cure_sparkle's two dark shells: skipped
        if (bt->blend == 2) continue;
        Draw *d = draw_begin(l, fxp_tex(pk, bt->tex), bt->blend, bt->clamp);  // (s328: the global texture; fx.bin's = its own)
        if (!d) break;
        for (uint32_t k = 0; k < bt->n; k++) {
            const FVert *p = &pk->vert[bt->first + k];
            int age = p->age;
            if (age >= in->filled) age = in->filled - 1;
            const float *o = in->ring[(in->head - age + FX_RING) % FX_RING];
            float s = sinf(o[3]), c = cosf(o[3]);
            // KH2 effect space -> sorabake model space (x left, y up, z fwd), bound elements turned by pi
            float mx = -p->p[0], my = -p->p[1], mz = p->p[2];
            if (bound) mx = -mx, mz = -mz;
            if (in->orient) {  // (s324 t013c, LoK sora_fx.c kbdrawfx: rows of rot, model space -> model space)
                const float *r = in->rot;
                float ax = r[0] * mx + r[1] * my + r[2] * mz, ay = r[3] * mx + r[4] * my + r[5] * mz, az = r[6] * mx + r[7] * my + r[8] * mz;
                mx = ax, my = ay, mz = az;
            }
            float wx = o[0] + (c * mx + s * mz) * in->scale, wy = o[1] + my * in->scale, wz = o[2] + (-s * mx + c * mz) * in->scale;
            if (bt->flags & 1) {  // camera-space offset (flags 4 / 8: approximated as camera space, see BotW's report)
                float ox = p->off[0] * in->scale, oy = -p->off[1] * in->scale, oz = -p->off[2] * in->scale;
                wx += view[0] * ox + view[4] * oy + view[8] * oz;
                wy += view[1] * ox + view[5] * oy + view[9] * oz;
                wz += view[2] * ox + view[6] * oy + view[10] * oz;
            }
            DVert *v = &l->v[l->nv++];
            v->x = wx, v->y = wy, v->z = wz, v->u = p->uv[0], v->v = p->uv[1];
            v->rgba[0] = p->rgba[0], v->rgba[1] = p->rgba[1], v->rgba[2] = p->rgba[2];
            v->rgba[3] = (uint8_t)(p->rgba[3] * a_mul + 0.5f);
            d->n++;
        }
    }
}

// Centripetal (alpha 0.5) Catmull-Rom through c[1]..c[2], s 0..1 between them (Barry-Goldman pyramid). A knot
// distance ~0 (coincident points) falls back to uniform knots for that curve.
static void catmull_cr(const float c[4][3], float s, float out[3]) {
    float t[4] = {0, 0, 0, 0};
    bool deg = false;
    for (int k = 1; k < 4; k++) {
        float dx = c[k][0] - c[k - 1][0], dy = c[k][1] - c[k - 1][1], dz = c[k][2] - c[k - 1][2];
        float d = sqrtf(sqrtf(dx * dx + dy * dy + dz * dz));  // |d|^0.5
        if (d < 1e-3f) deg = true;
        t[k] = t[k - 1] + d;
    }
    if (deg) for (int k = 1; k < 4; k++) t[k] = (float)k;
    float tt = t[1] + (t[2] - t[1]) * s;
    float a[3][3], b[2][3];
    for (int k = 0; k < 3; k++) {
        float w = (tt - t[k]) / (t[k + 1] - t[k]);
        for (int m = 0; m < 3; m++) a[k][m] = c[k][m] + (c[k + 1][m] - c[k][m]) * w;
    }
    for (int k = 0; k < 2; k++) {
        float w = (tt - t[k]) / (t[k + 2] - t[k]);
        for (int m = 0; m < 3; m++) b[k][m] = a[k][m] + (a[k + 1][m] - a[k][m]) * w;
    }
    float w = (tt - t[1]) / (t[2] - t[1]);
    for (int m = 0; m < 3; m++) out[m] = b[0][m] + (b[1][m] - b[0][m]) * w;
}

// Sub-steps for the segment c[1]..c[2] (tip points): fixed n when g_trail_smooth >= 2, else adaptive: one step per
// 0.06 of tip chord (BotW units; TotK metres: a Kingdom Key is 0.78 m), capped at 8, 1 when the path is nearly straight.
static int trail_substeps(const float c[4][3]) {
    if (g_trail_smooth <= 0) return 1;
    if (g_trail_smooth >= 2) return g_trail_smooth;
    float d01[3], d12[3], d23[3];
    for (int m = 0; m < 3; m++) d01[m] = c[1][m] - c[0][m], d12[m] = c[2][m] - c[1][m], d23[m] = c[3][m] - c[2][m];
    float l12 = sqrtf(d12[0] * d12[0] + d12[1] * d12[1] + d12[2] * d12[2]);
    float l01 = sqrtf(d01[0] * d01[0] + d01[1] * d01[1] + d01[2] * d01[2]), l23 = sqrtf(d23[0] * d23[0] + d23[1] * d23[1] + d23[2] * d23[2]);
    float c1 = l01 * l12 > 1e-9f ? (d01[0] * d12[0] + d01[1] * d12[1] + d01[2] * d12[2]) / (l01 * l12) : 1;
    float c2 = l12 * l23 > 1e-9f ? (d12[0] * d23[0] + d12[1] * d23[1] + d12[2] * d23[2]) / (l12 * l23) : 1;
    if (c1 > 0.995f && c2 > 0.995f) return 1;  // cos 0.1 rad
    int n = (int)ceilf(l12 / 0.06f);
    return n < 1 ? 1 : n > 8 ? 8 : n;
}

// The ribbon: quads between consecutive samples (newest first), u = the sample's age / life (the texture fades along
// u), v 0 at the grip .. 1 at the tip. style >= 0 = a Keyblade's "kb<xx>_trail" element (KH2 W_EX010_<xx>.a.us
// element 10): its first batch's texture + blend and its first vertex's colour; v 0 = the tip (GUESS, BotW s89).
static void emit_trail(DList *l, int r) {
    if (g_ts_n[r] < 2) return;
    uint16_t tex = (uint16_t)(g_ntex - 1);  // the bake's last texture = the ribbon gradient
    uint8_t blend = 0, cr = 255, cg = 255, cb = 255;
    float vg = 0, vt = 1;
    int st = g_ts_style[r];
    if (st >= 0 && g_eff[st].frames > 0 && g_eff[st].first_frame < g_nframes) {
        const FFrame *fr = &g_frame[g_eff[st].first_frame];
        if (fr->n > 0 && fr->first_batch < g_nbatch) {
            const FBatch *bt = &g_batch[fr->first_batch];
            if (bt->tex != 0xFFFF && bt->tex < g_ntex && bt->n > 0 && bt->first < g_nvert) {
                const FVert *p = &g_vert[bt->first];
                tex = bt->tex, blend = bt->blend == 1 ? 1 : 0, cr = p->rgba[0], cg = p->rgba[1], cb = p->rgba[2];
                if (!(g_ts_flags[r] & 1)) vg = 1, vt = 0;
            }
        }
    }
    Draw *d = draw_begin(l, tex, blend, 1);
    if (!d) return;
    for (int i = 0; i + 1 < g_ts_n[r]; i++) {
        const TSample *a = &g_ts[r][(g_ts_head[r] - i + TRAIL_SAMPLES) % TRAIL_SAMPLES], *b = &g_ts[r][(g_ts_head[r] - i - 1 + TRAIL_SAMPLES) % TRAIL_SAMPLES];
        if (!a->used || !b->used || b->age >= g_trail_life || l->nv + 6 > FX_MAX_VERTS) break;
        const TSample *n0 = i > 0 ? &g_ts[r][(g_ts_head[r] - i + 1 + TRAIL_SAMPLES) % TRAIL_SAMPLES] : NULL;
        const TSample *n3 = i + 2 < g_ts_n[r] ? &g_ts[r][(g_ts_head[r] - i - 2 + TRAIL_SAMPLES) % TRAIL_SAMPLES] : NULL;
        if (n0 && !n0->used) n0 = NULL;
        if (n3 && !n3->used) n3 = NULL;
        if (n3 && n3->age - b->age > 6.0f) n3 = NULL;  // (a stale sample of an earlier swing, not b's neighbour)
        float gc[4][3], tc[4][3];  // grip / tip control points: newer neighbour, a, b, older neighbour
        for (int k = 0; k < 3; k++) {
            gc[1][k] = a->grip[k], gc[2][k] = b->grip[k], tc[1][k] = a->tip[k], tc[2][k] = b->tip[k];
            gc[0][k] = n0 ? n0->grip[k] : 2 * a->grip[k] - b->grip[k], tc[0][k] = n0 ? n0->tip[k] : 2 * a->tip[k] - b->tip[k];
            gc[3][k] = n3 ? n3->grip[k] : 2 * b->grip[k] - a->grip[k], tc[3][k] = n3 ? n3->tip[k] : 2 * b->tip[k] - a->tip[k];
        }
        int ns = trail_substeps(tc);
        float ua = a->age / g_trail_life, ub = b->age / g_trail_life;
        float g0[3] = {a->grip[0], a->grip[1], a->grip[2]}, t0[3] = {a->tip[0], a->tip[1], a->tip[2]}, u0 = ua;
        uint8_t al0 = trail_alpha(ua);
        for (int j = 1; j <= ns; j++) {
            if (l->nv + 6 > FX_MAX_VERTS) break;
            float g1[3], t1[3], u1;
            if (j == ns) memcpy(g1, b->grip, sizeof g1), memcpy(t1, b->tip, sizeof t1), u1 = ub;  // ends exactly on b
            else {
                float s = (float)j / (float)ns;
                catmull_cr(gc, s, g1), catmull_cr(tc, s, t1);
                u1 = ua + (ub - ua) * s;
            }
            uint8_t al1 = trail_alpha(u1);
            DVert q[4] = {{g0[0], g0[1], g0[2], u0, vg, {cr, cg, cb, al0}}, {t0[0], t0[1], t0[2], u0, vt, {cr, cg, cb, al0}},
                          {g1[0], g1[1], g1[2], u1, vg, {cr, cg, cb, al1}}, {t1[0], t1[1], t1[2], u1, vt, {cr, cg, cb, al1}}};
            l->v[l->nv++] = q[0], l->v[l->nv++] = q[1], l->v[l->nv++] = q[2];
            l->v[l->nv++] = q[1], l->v[l->nv++] = q[3], l->v[l->nv++] = q[2];
            d->n += 6;
            memcpy(g0, g1, sizeof g0), memcpy(t0, t1, sizeof t0), u0 = u1, al0 = al1;
        }
    }
}

// TotK's camera as view rows (linkpos_camera_view's layout: rows right, up, back; translation unused here)
static bool cam_view(float m[12]) {
    double eye[3], target[3];
    float fovy = 0;
    if (!sora_totk_camera(eye, target, &fovy)) return false;
    double fw[3] = {target[0] - eye[0], target[1] - eye[1], target[2] - eye[2]};
    double l = sqrt(fw[0] * fw[0] + fw[1] * fw[1] + fw[2] * fw[2]);
    if (!(l > 1e-9)) return false;
    for (int i = 0; i < 3; i++) fw[i] /= l;
    double rt[3] = {-fw[2], 0, fw[0]}, rl = sqrt(rt[0] * rt[0] + rt[2] * rt[2]);   // fw x (0, 1, 0), as build_mvp
    if (!(rl > 1e-9)) rt[0] = 1, rt[2] = 0, rl = 1;
    rt[0] /= rl, rt[2] /= rl;
    double up[3] = {rt[1] * fw[2] - rt[2] * fw[1], rt[2] * fw[0] - rt[0] * fw[2], rt[0] * fw[1] - rt[1] * fw[0]};
    for (int i = 0; i < 3; i++) m[i] = (float)rt[i], m[4 + i] = (float)up[i], m[8 + i] = (float)-fw[i];
    m[3] = m[7] = m[11] = 0;
    return true;
}

// KH2 re:0x2BD190: once per game frame the fade rate applies, then the frame advances; a loop wraps. Then the frame's
// triangles, relative to origin, are published.
static void sora_fx_tick(float kh, const float origin[3]) {
    if (!ready() || !lists_alloc()) return;
    if (kh < 0) kh = 0;
    for (int k = 0; k < FX_SLOTS; k++) {
        Inst *in = &g_inst[k];
        if (!in->on) continue;
        const FEff *e = fxp_eff(&g_fxp, in->eff);  // (s328 fxpack; spawn checked it)
        int steps = (int)(in->frame + kh) - (int)in->frame;
        for (int s = 0; s < steps; s++) {
            if (in->rate != 0) {
                in->fade += in->rate;
                if (in->fade < 0) in->fade = 0;
                if (in->fade > 0) in->alpha *= in->fade;
            }
            inst_push_pose(in, in->ring[in->head], in->ring[in->head][3]);
        }
        in->frame += kh;
        if (in->fading && in->fade <= 0) { in->on = false; continue; }
        if (in->frame >= (float)e->frames) {
            if (in->loops && e->frames > 0) in->frame = fmodf(in->frame, (float)e->frames);
            else {
                if (g_log) LOG("[sora-fx] %s ended (slot %d)\n", e->name, k);
                in->on = false;
                continue;
            }
        }
    }
    for (int r = 0; r < TRAIL_N; r++) {
        for (int i = 0; i < g_ts_n[r]; i++) {
            TSample *s = &g_ts[r][i];
            if (s->used && !(g_ts_fresh[r] && i == g_ts_head[r])) s->age += kh;  // (the sample pushed this frame starts at 0)
        }
        g_ts_fresh[r] = false;
    }
    int live = 0;
    for (int k = 0; k < FX_SLOTS; k++) live += g_inst[k].on;
    g_live = live;
    float view[12];
    bool have_view = cam_view(view);
    g_local.nv = g_local.nd = 0;
    if (have_view) {
        for (int k = 0; k < FX_SLOTS; k++) if (g_inst[k].on) emit_inst(&g_local, &g_inst[k], view);
        if (g_trail_on) for (int r = 0; r < TRAIL_N; r++) emit_trail(&g_local, r);
    }
    for (uint32_t i = 0; i < g_local.nv; i++)   // (TotK: relative to the origin, as the body's vertices to his feet)
        g_local.v[i].x -= origin[0], g_local.v[i].y -= origin[1], g_local.v[i].z -= origin[2];
    plat_mutex_lock(&g_lock);
    memcpy(g_shared.v, g_local.v, sizeof(DVert) * g_local.nv);
    memcpy(g_shared.d, g_local.d, sizeof(Draw) * g_local.nd);
    g_shared.nv = g_local.nv, g_shared.nd = g_local.nd;
    for (int i = 0; i < 3; i++) g_shared.origin[i] = origin[i];
    g_shared.ns = plat_now_ns();
    plat_mutex_unlock(&g_lock);
}

SORA_FX_API void sora_fx_clear(void) {
    for (int k = 0; k < FX_SLOTS; k++) g_inst[k].on = false;
    for (int r = 0; r < TRAIL_N; r++) g_ts_n[r] = 0, g_ts_head[r] = -1;
}

// ------------------------------------------------------------------ the blade (Sora in BotW's sora.c hits_load / blade_world)
// sora_hits.bin (sorabake hitbake, "SKRH"): per mset slot its attack_hitbox windows and the blade's grip / tip per KH2
// frame (model space, KH cm). Loaded once, kept for the process (the driver DLL may reload; this is the exe's copy).
typedef struct { uint16_t start, end, atkp, group, power, kind; uint8_t reaction, effect, pad[2]; } HitWin;
typedef struct { uint16_t slot, nwin, nseg; const HitWin *win; const float *seg; } HitSlot;
static HitSlot *g_hslots;
static int g_nhslots, g_hits_state;   // 0 not loaded, 1 loaded, -1 none
static void hits_load(void) {
    if (g_hits_state) return;
    g_hits_state = -1;
    const char *path = cfg_get("TOTK_SORA_HITS");
    if (!path || !*path) path = "D:/SoraBotW/data/sora_hits.bin";
    FILE *f = fopen(path, "rb");
    if (!f) { LOG("[sora-fx] no hit bake at %s: no swing ribbon\n", path); return; }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *b = n > 16 ? malloc((size_t)n) : NULL;
    if (!b || fread(b, 1, (size_t)n, f) != (size_t)n || memcmp(b, "SKRH", 4)) {
        LOG("[sora-fx] bad hit bake %s: no swing ribbon\n", path);
        fclose(f), free(b);
        return;
    }
    fclose(f);
    uint32_t count;
    memcpy(&count, b + 8, 4);
    g_hslots = calloc(count ? count : 1, sizeof *g_hslots);
    for (uint32_t i = 0; g_hslots && i < count && 16 + (uint64_t)(i + 1) * 16 <= (uint64_t)n; i++) {
        const uint8_t *d = b + 16 + i * 16;
        HitSlot h;
        uint32_t off[2];
        memcpy(&h.slot, d, 2), memcpy(&h.nwin, d + 2, 2), memcpy(&h.nseg, d + 4, 2), memcpy(off, d + 8, 8);
        if ((uint64_t)off[0] + (uint64_t)h.nwin * sizeof(HitWin) > (uint64_t)n || (uint64_t)off[1] + (uint64_t)h.nseg * 24 > (uint64_t)n)
            continue;
        h.win = (const HitWin *)(b + off[0]), h.seg = (const float *)(b + off[1]);
        g_hslots[g_nhslots++] = h;
    }
    g_hits_state = g_nhslots ? 1 : -1;
    LOG("[sora-fx] hit bake %s: %d slots (the blade's grip / tip per KH2 frame)\n", path, g_nhslots);
}
static const HitSlot *hit_slot(int slot) {
    for (int i = 0; i < g_nhslots; i++)
        if (g_hslots[i].slot == slot) return &g_hslots[i];
    return NULL;
}
// the blade at motion time t (between baked frames: the s247 bladeslerp, the tip's direction turned) -> world (m): the
// feet + RotY(face) * to_m, as the body (sora_draw_win.c skin_verts). out = grip xyz, tip xyz.
static void blade_world(const HitSlot *h, float t, const float feet[3], float face, float to_m, float out[6]) {
    if (t < 0) t = 0;
    if (t > h->nseg - 1) t = (float)(h->nseg - 1);
    int i = (int)t;
    if (i >= h->nseg - 1) i = h->nseg > 1 ? h->nseg - 2 : 0;
    float u = h->nseg > 1 ? t - (float)i : 0, s = sinf(face), c = cosf(face);
    float tipq[3];
    bool sl = false;
    if (h->nseg > 1 && u > 1e-3f) {
        const float *a = h->seg + i * 6, *b = a + 6;
        float da[3] = {a[3] - a[0], a[4] - a[1], a[5] - a[2]}, db[3] = {b[3] - b[0], b[4] - b[1], b[5] - b[2]};
        float la = sqrtf(da[0] * da[0] + da[1] * da[1] + da[2] * da[2]), lb = sqrtf(db[0] * db[0] + db[1] * db[1] + db[2] * db[2]);
        if (la > 1e-4f && lb > 1e-4f) {
            float d = (da[0] * db[0] + da[1] * db[1] + da[2] * db[2]) / (la * lb);
            d = d > 1 ? 1 : d < -1 ? -1 : d;
            float th = acosf(d), sn = sinf(th);
            if (th > 1e-3f && th < 3.0f && sn > 1e-4f) {
                float wa = sinf((1 - u) * th) / sn / la, wb = sinf(u * th) / sn / lb, len = la + (lb - la) * u;
                for (int k = 0; k < 3; k++) tipq[k] = a[k] + (b[k] - a[k]) * u + (da[k] * wa + db[k] * wb) * len;
                sl = true;
            }
        }
    }
    for (int k = 0; k < 2; k++) {
        const float *a = h->seg + i * 6 + k * 3, *b = h->nseg > 1 ? a + 6 : a;
        float q[3] = {a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u, a[2] + (b[2] - a[2]) * u};
        if (k && sl) q[0] = tipq[0], q[1] = tipq[1], q[2] = tipq[2];
        out[k * 3 + 0] = feet[0] + (c * q[0] + s * q[2]) * to_m;
        out[k * 3 + 1] = feet[1] + q[1] * to_m;
        out[k * 3 + 2] = feet[2] + (-s * q[0] + c * q[2]) * to_m;
    }
}

// ------------------------------------------------------------------ the driver's calls (game thread)
static struct {
    int64_t last_us;
    int ids_tried, hit, fin, trail;    // fx.bin ids: KH2 W_EX010 el 1 / 2, the Kingdom Key's ribbon (kb00_trail)
    int slot;                          // the swing of the last call (-1 none)
    float clock, face, scale;
    bool have_tip;
    float tip[3];
    uint32_t fired;                    // (test sparks) the windows already sparked in this swing
    uint64_t swings, samples, sparks;  // (log)
} D = {.last_us = -1, .slot = -1, .scale = 0.01f};

static void ids(void) {
    if (D.ids_tried) return;
    D.ids_tried = 1;
    D.hit = sora_fx_id("hit"), D.fin = sora_fx_id("hit_finish"), D.trail = sora_fx_id("kb00_trail");
    LOG("[sora-fx] Kingdom Key set: hit spark %d, finisher spark %d, ribbon %d (%s)\n", D.hit, D.fin, D.trail,
        D.trail >= 0 ? "KH2 W_EX010 element 10" : "the white gradient");
}

SORA_FX_API int sora_fx_hit(const float pos[3], int kind) {
    if (!ready() || !g_sparks_on) return -1;
    ids();
    if (!pos && !D.have_tip) return -1;
    int h = sora_fx_spawn(kind ? D.fin : D.hit, pos ? pos : D.tip, D.face, D.scale);
    if (h >= 0) D.sparks++;
    return h;
}

void sora_cost_game_add(uint64_t ns);   // (s328 costmeter, sora_draw_win.c / sora_draw.h)
// nb < 0 = sora_fx_swing (ribbon 0 from base Sora's bake, as s319); nb >= 0 = sora_fx_swing_blades (the caller's blades)
static void swing_feed(int slot, float clock, float face, float scale, int nb, const float *seg, const int *on);
SORA_FX_API void sora_fx_swing(int slot, float clock, float face, float scale) {
    uint64_t ct = plat_now_ns();   // (s328 costmeter, sora_draw.h)
    swing_feed(slot, clock, face, scale, -1, NULL, NULL);
    sora_cost_game_add(plat_now_ns() - ct);
}
SORA_FX_API void sora_fx_swing_blades(int slot, float clock, float face, float scale, int nb, const float *seg, const int *on) {
    if (nb < 0 || !seg || !on) nb = 0;
    uint64_t ct = plat_now_ns();   // (s328 costmeter)
    swing_feed(slot, clock, face, scale, nb > TRAIL_SORA ? TRAIL_SORA : nb, seg, on);
    sora_cost_game_add(plat_now_ns() - ct);
}
SORA_FX_API int sora_fx_trail_open(int slot, float clock) { return ready() ? sora_fx_trail_window(slot, clock) : -1; }
SORA_FX_API int sora_fx_find(const char *name) { return ready() && name ? sora_fx_id(name) : -1; }
// (s321 kbribbon) each ribbon's look, set by the driver (LoK sora_kbfx.h kbfx_trail: d->trail per blade); KS_KK = the
// Kingdom Key's D.trail, exactly the s319 / s321 polish style (what an exe whose driver never calls this draws)
#define KS_KK (-2)
static int g_kb_style[TRAIL_SORA] = {KS_KK, KS_KK};
SORA_FX_API int sora_fx_trail_style(int r, int style) {
    if (r < 0 || r >= TRAIL_SORA) return -1;
    g_kb_style[r] = style < -1 ? KS_KK : style;
    return 0;
}
static int rstyle(int r) { return g_kb_style[r] == KS_KK ? D.trail : g_kb_style[r]; }
// (s321 partyfx, Legend of Kairi sora_fx.c sora_fx_trail_slots + sora_fx_trail_ex as sora_party.h pfx_ribbon calls them) the
// party stand-ins' own swing ribbons: sora_fx_trail_slots = the ribbons there are (TRAIL_N; LoK sora_pfx.h pfx_ribbon_slot
// puts party slot 0 on the top one, slot 1 on the one below, never on Sora's 0 / 1); sora_fx_trail_put = LoK's
// sora_fx_trail_ex on ribbon r (TRAIL_SORA .. TRAIL_N - 1 only: Sora's own are fed by sora_fx_swing*): one grip / tip
// sample (metres) when on, style = its look (an fx.bin element id, -1 the white gradient), flags 1 = v 0 at the grip. The
// sample is drawn from the next sora_fx_swing / _swing_blades tick (that call ages every ribbon). Returns 0, -1 = not a
// party ribbon. The driver finds both by GetProcAddress: an exe before s321 partyfx has none (no stand-in ribbon).
SORA_FX_API int sora_fx_trail_slots(void) { return TRAIL_N; }
SORA_FX_API int sora_fx_trail_put(int r, const float grip[3], const float tip[3], int on, int style, int flags) {
    if (r < TRAIL_SORA || r >= TRAIL_N) return -1;
    sora_fx_trail_ex(r, grip, tip, on != 0, style, flags);
    return 0;
}

static void swing_feed(int slot, float clock, float face, float scale, int nb, const float *seg, const int *on) {
    if (!ready()) return;
    knobs();
    ids();
    hits_load();
    int64_t us = frame_step_world_us();
    float kh = 0;
    if (us >= 0 && D.last_us >= 0 && us > D.last_us && us - D.last_us < 250000) kh = (float)(us - D.last_us) * 1e-6f * KH_FPS;
    D.last_us = us;
    float feet[3];
    bool have_feet = sora_totk_link_pos(feet) && feet[0] == feet[0];
    const HitSlot *h = slot >= 0 && have_feet ? hit_slot(slot) : NULL;
    if (slot != D.slot || clock < D.clock) {   // a new swing (another slot, or the same slot from its start again)
        D.fired = 0;
        if (slot >= 0) D.swings++;
    }
    D.slot = slot, D.clock = clock, D.face = face, D.scale = scale > 0 ? scale : 0.01f;
    if (nb >= 0) {   // (s321 polish) the caller's blades: ribbon r = blade r, the rest get no sample (they fade out)
        for (int r = 0; r < TRAIL_SORA; r++) {
            bool o = r < nb && on[r];
            sora_fx_trail_ex(r, r < nb ? seg + r * 6 : NULL, r < nb ? seg + r * 6 + 3 : NULL, o, rstyle(r), 0);
            if (o) D.samples++;
        }
        if (nb > 0) memcpy(D.tip, seg + 3, sizeof D.tip), D.have_tip = true;
        else if (slot < 0) D.have_tip = false;
    } else if (h && h->nseg) {
        float bw[6];
        blade_world(h, clock, feet, face, D.scale, bw);
        memcpy(D.tip, bw + 3, sizeof D.tip), D.have_tip = true;
        bool on = sora_fx_trail_window(slot, clock);
        sora_fx_trail_ex(0, bw, bw + 3, on, rstyle(0), 0);
        if (on) D.samples++;
        if (g_test_sparks)   // (tests until step 9: a spark at the tip as each hit window opens)
            for (int w = 0; w < h->nwin && w < 32; w++)
                if (h->win[w].power && clock >= h->win[w].start && !(D.fired & (1u << w))) {
                    D.fired |= 1u << w;
                    int e = sora_fx_hit(NULL, h->win[w].kind);
                    LOG("[sora-fx] test spark: slot %d window %d (KH2 frames %d-%d, kind %d) at clock %.1f, tip %.2f %.2f %.2f -> %s %d\n",
                        slot, w, h->win[w].start, h->win[w].end, h->win[w].kind, clock, D.tip[0], D.tip[1], D.tip[2],
                        h->win[w].kind ? "hit_finish" : "hit", e);
                }
    } else {
        sora_fx_trail_ex(0, NULL, NULL, false, rstyle(0), 0);
        if (slot < 0) D.have_tip = false;
    }
    float origin[3] = {0, 0, 0};
    if (have_feet) memcpy(origin, feet, sizeof origin);
    sora_fx_tick(kh, origin);
}

// ------------------------------------------------------------------ the GPU side (the present's thread)
// = P of runtime/shaders/sora_fx_{vs,fs} (the body's 128-byte layout): k = alpha ref, -, scene depth on, bias; o = the
// target is sRGB, -, the white, -; q = the eye relative to the origin.
typedef struct { float mvp[16], k[4], t[4], o[4], q[4]; } FxPC;
_Static_assert(sizeof(FxPC) == 128, "FxPC must match the GLSL push block");
static struct {
    bool init, failed, tex_ready;
    VkDescriptorSetLayout dsl, dsl1;
    VkDescriptorPool pool;
    VkPipelineLayout layout;
    VkSampler wrap, clamp;
    VkShaderModule vs, fs;
    struct { VkFormat fmt; int layer; VkPipeline p[2]; } pipes[5];   // p[0] additive, p[1] alpha (layer: make_pipeline)
    uint32_t ntex;              // the pack's + 1 (a white 2x2 for untextured batches)
    VkImage *tex;
    VmaAllocation *tex_mem;
    VkImageView *view;
    VkDescriptorSet (*set)[2];  // per texture: wrap, clamp (made on first use)
    VkBuffer staging;
    VmaAllocation staging_mem;
    unsigned staging_at;
    struct { VkBuffer buf; VmaAllocation mem; void *ptr; } vb[VB_SLOTS];
    DList list;
    unsigned calls;
    uint64_t drawn, rec_ns, tris;
    // (s319 fxhdr) HDR10's float picture: the list prepared before the encode is held for the same present's
    // sora_fx_draw_vk (held_slot = its slot + 1); hdr_slot = slot + 1 of the present whose additive batches went into
    // the float picture (sora_fx_draw_vk then adds them over his body only). acc = their light, out = the picture + it.
    unsigned held_slot, hdr_slot;
    int held_n;
    double held_origin[3];
    struct { VkImage img; VmaAllocation mem; VkImageView view; uint32_t w, h; } acc, out;
    VkImageView src_view[VB_SLOTS];
    VkDescriptorSetLayout comp_dsl;
    VkPipelineLayout comp_layout;
    VkPipeline comp;
    VkShaderModule comp_vs, comp_fs;
    PFN_vkCmdPushDescriptorSetKHR push;
    bool hdr_failed;
    uint64_t hdr_frames;
} G;

static VkShaderModule module_of(const uint32_t *code, size_t bytes) {
    VkShaderModuleCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = bytes, .pCode = code};
    VkShaderModule m = VK_NULL_HANDLE;
    return vkCreateShaderModule(vk_ctx()->device, &ci, NULL, &m) == VK_SUCCESS ? m : VK_NULL_HANDLE;
}

static bool gpu_init(void) {
    VkCtx *c = vk_ctx();
    VkDevice dev = c->device;
    G.ntex = g_fxp.ntex_all + 1;  // (s328 fxpack: every pack's textures; packs off = g_ntex + 1 as before)
    G.tex = calloc(G.ntex, sizeof *G.tex), G.tex_mem = calloc(G.ntex, sizeof *G.tex_mem), G.view = calloc(G.ntex, sizeof *G.view);
    G.set = calloc(G.ntex, sizeof *G.set);
    G.list.v = malloc(sizeof(DVert) * FX_MAX_VERTS), G.list.d = malloc(sizeof(Draw) * FX_MAX_DRAWS);
    if (!G.tex || !G.tex_mem || !G.view || !G.set || !G.list.v || !G.list.d) return false;
    VkDescriptorSetLayoutBinding b = {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL};
    VkDescriptorSetLayoutCreateInfo li = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1, .pBindings = &b};
    VkDescriptorPoolSize psz = {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, G.ntex * 2};
    VkDescriptorPoolCreateInfo dpi = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = G.ntex * 2,
                                      .poolSizeCount = 1, .pPoolSizes = &psz};
    VkSamplerCreateInfo si = {.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO, .magFilter = VK_FILTER_LINEAR, .minFilter = VK_FILTER_LINEAR,
                              .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST, .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
                              .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT, .addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT, .maxLod = 0};
    if (vkCreateDescriptorSetLayout(dev, &li, NULL, &G.dsl) != VK_SUCCESS || vkCreateDescriptorPool(dev, &dpi, NULL, &G.pool) != VK_SUCCESS ||
        vkCreateSampler(dev, &si, NULL, &G.wrap) != VK_SUCCESS)
        return false;
    si.addressModeU = si.addressModeV = si.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    if (vkCreateSampler(dev, &si, NULL, &G.clamp) != VK_SUCCESS) return false;
    G.vs = module_of(sora_fx_vs_spv, sizeof sora_fx_vs_spv), G.fs = module_of(sora_fx_fs_spv, sizeof sora_fx_fs_spv);
    if (!G.vs || !G.fs) { LOG("[sora-fx] shaders refused by the GPU driver: no effects\n"); return false; }
    for (int s = 0; s < VB_SLOTS; s++) {   // (host-visible, the largest list: never grown, so never freed in flight)
        VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = sizeof(DVert) * FX_MAX_VERTS,
                                 .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT};
        VmaAllocationCreateInfo ai = {.usage = VMA_MEMORY_USAGE_AUTO,
                                      .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT};
        VmaAllocationInfo info;
        if (vmaCreateBuffer(c->vma, &bi, &ai, &G.vb[s].buf, &G.vb[s].mem, &info) != VK_SUCCESS || !info.pMappedData) {
            G.vb[s].buf = VK_NULL_HANDLE;
            LOG("[sora-fx] vertex buffer %d could not be made: no effects\n", s);
            return false;
        }
        G.vb[s].ptr = info.pMappedData;
    }
    return true;
}

// fx.bin's textures (BGRA8, 26 MB) + the white one: one staging copy recorded into cb (outside rendering), then sampled
// from SHADER_READ_ONLY_OPTIMAL. The staging buffer is freed 8 presents later (each present waits its slot's fence).
static bool tex_upload(VkCommandBuffer cb) {
    VkCtx *c = vk_ctx();
    static const uint8_t white[16] = {255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255};
    size_t total = sizeof white;
    for (uint32_t i = 0; i < g_fxp.ntex_all; i++) total += (size_t)fxp_tex_at(&g_fxp, i, NULL)->w * fxp_tex_at(&g_fxp, i, NULL)->h * 4;
    VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = total, .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT};
    VmaAllocationCreateInfo hi = {.usage = VMA_MEMORY_USAGE_AUTO,
                                  .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT};
    VmaAllocationInfo sinfo;
    if (vmaCreateBuffer(c->vma, &bi, &hi, &G.staging, &G.staging_mem, &sinfo) != VK_SUCCESS || !sinfo.pMappedData) {
        G.staging = VK_NULL_HANDLE;
        LOG("[sora-fx] texture staging (%zu bytes) could not be made: no effects\n", total);
        return false;
    }
    uint64_t t0 = plat_now_ns();
    VkImageMemoryBarrier2 *bar = calloc(G.ntex, sizeof *bar);
    VkBufferImageCopy *rg = calloc(G.ntex, sizeof *rg);
    if (!bar || !rg) { free(bar), free(rg); return false; }
    size_t off = 0;
    for (uint32_t i = 0; i < G.ntex; i++) {
        const uint8_t *px = white;  // (s328 fxpack: the global list, fx.bin's first; past it = the white)
        const FTex *tx = fxp_tex_at(&g_fxp, i, &px);
        uint32_t w = tx ? tx->w : 2, h = tx ? tx->h : 2;
        size_t n = (size_t)w * h * 4;
        memcpy((uint8_t *)sinfo.pMappedData + off, tx ? px : white, n);
        VkImageCreateInfo ic = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = VK_FORMAT_B8G8R8A8_UNORM,
                                .extent = {w, h, 1}, .mipLevels = 1, .arrayLayers = 1, .samples = VK_SAMPLE_COUNT_1_BIT,
                                .tiling = VK_IMAGE_TILING_OPTIMAL, .usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT};
        VmaAllocationCreateInfo ai = {.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
        if (vmaCreateImage(c->vma, &ic, &ai, &G.tex[i], &G.tex_mem[i], NULL) != VK_SUCCESS) {
            G.tex[i] = VK_NULL_HANDLE;
            LOG("[sora-fx] texture %u (%ux%u) could not be created: no effects\n", i, w, h);
            free(bar), free(rg);
            return false;
        }
        VkImageViewCreateInfo vc = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = G.tex[i], .viewType = VK_IMAGE_VIEW_TYPE_2D,
                                    .format = VK_FORMAT_B8G8R8A8_UNORM, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
        if (vkCreateImageView(c->device, &vc, NULL, &G.view[i]) != VK_SUCCESS) {
            LOG("[sora-fx] texture %u view failed: no effects\n", i);
            free(bar), free(rg);
            return false;
        }
        bar[i] = (VkImageMemoryBarrier2){.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2, .srcStageMask = VK_PIPELINE_STAGE_2_NONE,
                                         .dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT, .dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
                                         .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                         .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                                         .image = G.tex[i], .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
        rg[i] = (VkBufferImageCopy){.bufferOffset = off, .imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, .imageExtent = {w, h, 1}};
        off += n;
    }
    vmaFlushAllocation(c->vma, G.staging_mem, 0, VK_WHOLE_SIZE);
    VkDependencyInfo d = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = G.ntex, .pImageMemoryBarriers = bar};
    vkCmdPipelineBarrier2(cb, &d);
    for (uint32_t i = 0; i < G.ntex; i++) vkCmdCopyBufferToImage(cb, G.staging, G.tex[i], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &rg[i]);
    for (uint32_t i = 0; i < G.ntex; i++) {
        bar[i].srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT, bar[i].srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        bar[i].dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, bar[i].dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
        bar[i].oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, bar[i].newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    }
    vkCmdPipelineBarrier2(cb, &d);
    free(bar), free(rg);
    G.staging_at = G.calls;
    LOG("[sora-fx] %u textures (%.1f MB) on the GPU (%.1f ms to record)\n", G.ntex, total / 1048576.0, (plat_now_ns() - t0) / 1e6);
    return true;
}

static VkPipeline make_pipeline(VkFormat fmt, int alpha, int layer) {
    VkPipelineShaderStageCreateInfo stages[2] = {
        {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = G.vs, .pName = "main"},
        {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = G.fs, .pName = "main"}};
    VkVertexInputBindingDescription bind = {0, sizeof(DVert), VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription attr[3] = {{0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0}, {1, 0, VK_FORMAT_R32G32_SFLOAT, 12},
                                                 {2, 0, VK_FORMAT_R8G8B8A8_UNORM, 20}};
    VkPipelineVertexInputStateCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
                                               .vertexBindingDescriptionCount = 1, .pVertexBindingDescriptions = &bind,
                                               .vertexAttributeDescriptionCount = 3, .pVertexAttributeDescriptions = attr};
    VkPipelineInputAssemblyStateCreateInfo ia = {.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
                                                 .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    VkPipelineViewportStateCreateInfo vps = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .scissorCount = 1};
    VkPipelineRasterizationStateCreateInfo rs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
                                                 .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .lineWidth = 1};
    VkPipelineMultisampleStateCreateInfo ms = {.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
                                               .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT};
    VkPipelineDepthStencilStateCreateInfo ds = {.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
                                                .depthTestEnable = VK_TRUE, .depthWriteEnable = VK_FALSE,
                                                .depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL};
    // KH2's blend per batch (BotW sora_fx.c): additive = SRCALPHA / ONE, alpha = SRCALPHA / INVSRCALPHA; the target's
    // alpha untouched, except in the HDR10 menu image where the alpha pipeline adds its coverage (BotW s250 kind 1)
    VkPipelineColorBlendAttachmentState cba = {.blendEnable = VK_TRUE, .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
                                               .dstColorBlendFactor = alpha ? VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA : VK_BLEND_FACTOR_ONE,
                                               .colorBlendOp = VK_BLEND_OP_ADD, .srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
                                               .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE, .alphaBlendOp = VK_BLEND_OP_ADD, .colorWriteMask = 0xF};
    if (layer == 1 || layer == 2) cba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE, cba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    // (TotK) additive into the menu image: the shader writes premultiplied light + its coverage (o.y, sora_fx_fs.frag)
    if (layer == 1 && !alpha) cba.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
    // (s319 fxhdr) layer 2 = the menu image when the additive batches are also in the float picture (sora_fx_hdr_vk):
    // additive adds its premultiplied light x the image's coverage there (his body, his shadow), the coverage untouched.
    // The menu composite (hdr_ui.frag) puts coverage a of the layer over the picture, so the light reaches the screen
    // once: a x (over him) + (1 - a) x (in the picture below). Layer 3 = the float picture's light image (acc): plain
    // additive, no depth image (his body hides what is behind it from the menu image above).
    if (layer == 2 && !alpha)
        cba.srcColorBlendFactor = VK_BLEND_FACTOR_DST_ALPHA, cba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
        cba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    if (layer == 3) ds.depthTestEnable = VK_FALSE, cba.colorWriteMask = 0x7;
    VkPipelineColorBlendStateCreateInfo cb = {.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cba};
    VkDynamicState dyn[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dy = {.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = 2, .pDynamicStates = dyn};
    VkPipelineRenderingCreateInfo ri = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO, .colorAttachmentCount = 1,
                                        .pColorAttachmentFormats = &fmt,   // (Sora's depth; layer 3 none)
                                        .depthAttachmentFormat = layer == 3 ? VK_FORMAT_UNDEFINED : VK_FORMAT_D32_SFLOAT};
    VkGraphicsPipelineCreateInfo pi = {.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .pNext = &ri, .stageCount = 2,
                                       .pStages = stages, .pVertexInputState = &vi, .pInputAssemblyState = &ia, .pViewportState = &vps,
                                       .pRasterizationState = &rs, .pMultisampleState = &ms, .pDepthStencilState = &ds,
                                       .pColorBlendState = &cb, .pDynamicState = &dy, .layout = G.layout};
    VkPipeline p = VK_NULL_HANDLE;
    VkResult r = vkCreateGraphicsPipelines(vk_ctx()->device, VK_NULL_HANDLE, 1, &pi, NULL, &p);
    if (r != VK_SUCCESS) { LOG("[sora-fx] pipeline failed (%d), colour format %d: no effects\n", (int)r, (int)fmt); return VK_NULL_HANDLE; }
    return p;
}

static const VkPipeline *pipes_for(VkFormat fmt, int layer) {
    int n = (int)(sizeof G.pipes / sizeof G.pipes[0]), i = 0;
    for (; i < n; i++)
        if (G.pipes[i].p[0] && G.pipes[i].fmt == fmt && G.pipes[i].layer == layer) return G.pipes[i].p;
    for (i = 0; i < n - 1 && G.pipes[i].p[0]; i++) {}
    G.pipes[i].fmt = fmt, G.pipes[i].layer = layer;   // (a dropped pair is leaked: earlier presents may still use it)
    G.pipes[i].p[0] = make_pipeline(fmt, 0, layer), G.pipes[i].p[1] = make_pipeline(fmt, 1, layer);
    if (!G.pipes[i].p[0] || !G.pipes[i].p[1]) { G.failed = true, G.pipes[i].p[0] = VK_NULL_HANDLE; return NULL; }
    LOG("[sora-fx] pipelines for colour format %d (%s)\n", fmt, layer == 3 ? "HDR10's float picture light" : layer == 2 ?
        "the HDR10 menu image, light over his body only" : layer ? "the HDR10 menu image" : "the swapchain image");
    return G.pipes[i].p;
}

static VkDescriptorSet tex_set(uint32_t tex, int clamp) {
    if (G.set[tex][clamp]) return G.set[tex][clamp];
    VkDescriptorSetAllocateInfo dai = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = G.pool,
                                       .descriptorSetCount = 1, .pSetLayouts = &G.dsl};
    VkDescriptorSet s = VK_NULL_HANDLE;
    if (vkAllocateDescriptorSets(vk_ctx()->device, &dai, &s) != VK_SUCCESS) return VK_NULL_HANDLE;
    VkDescriptorImageInfo ii = {clamp ? G.clamp : G.wrap, G.view[tex], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet w = {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = s, .dstBinding = 0, .descriptorCount = 1,
                              .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &ii};
    vkUpdateDescriptorSets(vk_ctx()->device, 1, &w, 0, NULL);
    return G.set[tex][clamp] = s;
}

int sora_fx_prepare_vk(VkCommandBuffer cb, unsigned slot, double origin[3]) {
    if (G.held_slot) {   // (s319 fxhdr) this present's list, already in its vertex buffer (sora_fx_hdr_prepare_vk)
        unsigned h = G.held_slot;
        G.held_slot = 0;
        if (h == slot % VB_SLOTS + 1) {
            for (int i = 0; i < 3; i++) origin[i] = G.held_origin[i];
            return G.held_n;
        }
    }
    if (g_state != 1 || G.failed) return 0;
    G.calls++;
    if (G.staging && G.calls - G.staging_at >= 8) vmaDestroyBuffer(vk_ctx()->vma, G.staging, G.staging_mem), G.staging = VK_NULL_HANDLE;
    if (!G.init) {
        G.init = true;
        if (!gpu_init()) { G.failed = true; LOG("[sora-fx] GPU setup failed: no effects\n"); return 0; }
    }
    if (!G.tex_ready) {
        if (!tex_upload(cb)) { G.failed = true; return 0; }
        G.tex_ready = true;
    }
    plat_mutex_lock(&g_lock);
    uint32_t nv = g_shared.nv, nd = g_shared.nd;
    if (plat_now_ns() - g_shared.ns > STALE_NS) nv = nd = 0;
    if (nv) memcpy(G.list.v, g_shared.v, sizeof(DVert) * nv);
    if (nd) memcpy(G.list.d, g_shared.d, sizeof(Draw) * nd);
    for (int i = 0; i < 3; i++) origin[i] = G.list.origin[i] = g_shared.origin[i];
    plat_mutex_unlock(&g_lock);
    G.list.nv = nv, G.list.nd = nd;
    if (!nv || !nd) return 0;
    unsigned s = slot % VB_SLOTS;
    memcpy(G.vb[s].ptr, G.list.v, sizeof(DVert) * nv);
    vmaFlushAllocation(vk_ctx()->vma, G.vb[s].mem, 0, sizeof(DVert) * nv);
    return (int)nv;
}

// (the body's set 1: its scene depth copy + uniform block; made once, its layout never changes)
static bool layout_up(VkDescriptorSetLayout dsl1) {
    if (!G.layout) {
        VkDescriptorSetLayout sets[2] = {G.dsl, dsl1};
        VkPushConstantRange r = {VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(FxPC)};
        VkPipelineLayoutCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 2, .pSetLayouts = sets,
                                         .pushConstantRangeCount = 1, .pPushConstantRanges = &r};
        if (vkCreatePipelineLayout(vk_ctx()->device, &ci, NULL, &G.layout) != VK_SUCCESS) {
            G.failed = true, G.layout = VK_NULL_HANDLE;
            LOG("[sora-fx] pipeline layout failed: no effects\n");
            return false;
        }
        G.dsl1 = dsl1;
    }
    return dsl1 == G.dsl1;
}

// The list into p's target with the pipelines of layer (make_pipeline); layer 3 (the float picture's light): only the
// additive batches, the scene texel of a pixel from zm (the shader's o.w / t) instead of the uniform block's
static void draw_list(const SoraFxPass *p, int layer, const float zm[4]) {
    uint64_t t0 = plat_now_ns();
    if (!layout_up(p->dsl1)) return;
    const VkPipeline *P = pipes_for(p->fmt, layer);
    if (!P) return;
    FxPC pc;
    memset(&pc, 0, sizeof pc);
    memcpy(pc.mvp, p->mvp, sizeof pc.mvp);
    pc.k[0] = FX_ALPHA_REF, pc.k[2] = p->scene_on ? 1.0f : 0.0f, pc.k[3] = g_bias;
    pc.o[0] = p->srgb ? 1.0f : 0.0f, pc.o[2] = p->white > 0 ? p->white : 1.0f;
    for (int k = 0; k < 3; k++) pc.q[k] = p->eye[k];
    if (layer == 3 && zm) memcpy(pc.t, zm, sizeof pc.t), pc.o[3] = 1.0f;
    VkCommandBuffer cb = p->cb;
    unsigned s = p->slot % VB_SLOTS;
    VkDeviceSize vo = 0;
    vkCmdSetViewport(cb, 0, 1, &p->vp);
    vkCmdSetScissor(cb, 0, 1, &p->sc);
    vkCmdBindVertexBuffers(cb, 0, 1, &G.vb[s].buf, &vo);
    int cur_pipe = -1;
    uint32_t cur_tex = 0xFFFFFFFFu, cur_clamp = 0xFFFFFFFFu, tris = 0;
    for (uint32_t i = 0; i < G.list.nd; i++) {
        const Draw *d = &G.list.d[i];
        if (!d->n || d->first + d->n > G.list.nv) continue;
        int pipe = d->blend == 0 ? 0 : 1;
        if (layer == 3 && pipe) continue;   // (the alpha batches stay in the menu image)
        if (pipe != cur_pipe) {
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, P[pipe]);
            if (cur_pipe < 0 && !p->fresh1) vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, G.layout, 1, 1, &p->set1, 1, &p->uoff);
            pc.o[1] = (layer == 1 || layer == 2) && pipe == 0 ? 1.0f : 0.0f;   // (additive into the HDR10 menu image: see make_pipeline)
            vkCmdPushConstants(cb, G.layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof pc, &pc);
            cur_pipe = pipe;
        }
        uint32_t tex = d->tex < g_fxp.ntex_all ? d->tex : g_fxp.ntex_all;  // 0xFFFF (untextured) -> the white texture
        if (tex != cur_tex || d->clamp != cur_clamp) {
            VkDescriptorSet set = tex_set(tex, d->clamp ? 1 : 0);
            if (!set) continue;
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, G.layout, 0, 1, &set, 0, NULL);
            if (p->fresh1) {   // (s321 amd, Legend of Kairi's C4 off: set 0 first, then a fresh set 1, at every set-0 bind)
                VkDescriptorSet f1 = p->fresh1(p->set1);
                vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, G.layout, 1, 1, &f1, 1, &p->uoff);
            }
            cur_tex = tex, cur_clamp = d->clamp;
        }
        vkCmdDraw(cb, d->n, 1, d->first, 0);
        tris += d->n / 3;
    }
    G.tris += tris;
    G.rec_ns += plat_now_ns() - t0;
    if (G.drawn++ % 300 == 0)
        LOG("[sora-fx] drawn %llu: %u draws, %u verts, origin %.2f %.2f %.2f, scene depth %s, %s; record %.3f ms avg; swings %llu, "
            "ribbon samples %llu, sparks %llu, live elements %d\n", (unsigned long long)G.drawn, G.list.nd, G.list.nv, G.list.origin[0], G.list.origin[1],
            G.list.origin[2], p->scene_on ? "on" : "off", layer == 3 ? "HDR10 float picture" : layer == 2 ?
            "HDR10 menu image over his body" : layer ? "HDR10 menu image" : p->srgb ? "sRGB swapchain" : "UNORM swapchain",
            (double)G.rec_ns / (double)G.drawn / 1e6, (unsigned long long)D.swings, (unsigned long long)D.samples,
            (unsigned long long)D.sparks, g_live);
}

void sora_fx_draw_vk(const SoraFxPass *p) {
    unsigned hdr = G.hdr_slot;
    G.hdr_slot = 0;
    if (g_state != 1 || G.failed || !G.tex_ready || !G.list.nv || !G.list.nd || !p || !p->set1) return;
    // (s319 fxhdr) this present's additive batches already went into the float picture: here only over his body
    draw_list(p, p->layer && hdr == p->slot % VB_SLOTS + 1 ? 2 : p->layer, NULL);
}

// ------------------------------------------------------------------ (s319 fxhdr) HDR10: the float picture
// Why: HDR10's menu image (vk_hdr.c, RGBA8 at the HUD's white, put over the picture by hdr_ui.frag) cannot hold light
// brighter than the HUD's white, and its "over" darkens a brighter picture behind: the s319 fx ribbon was faint there.
// So on HDR10 the additive batches are drawn into a light image of the picture's crop (acc), added to a copy of the
// float picture as the SDR swapchain adds them (sora_fx_hdr_fs.frag), and vk_hdr.c encodes that copy (out) instead
// of the game's picture. Sora's body (menu image) still covers what is behind him; draw_list layer 2 adds the light
// over him there. The game's own picture is only read.
int sora_fx_hdr_wanted(void) { return g_state == 1 && !G.failed && !G.hdr_failed && g_hdr; }

int sora_fx_hdr_prepare_vk(VkCommandBuffer cb, unsigned slot, double origin[3]) {
    G.held_slot = 0, G.hdr_slot = 0;
    int n = sora_fx_prepare_vk(cb, slot, origin);
    G.held_slot = slot % VB_SLOTS + 1, G.held_n = n;   // (sora_draw_present_vk's sora_fx_prepare_vk takes this one)
    for (int i = 0; i < 3; i++) G.held_origin[i] = origin[i];
    for (uint32_t i = 0; n && i < G.list.nd; i++)
        if (G.list.d[i].blend == 0 && G.list.d[i].n) return n;
    return 0;   // (nothing, or alpha batches only: those stay in the menu image)
}

static bool img_fit(VkImage *img, VmaAllocation *mem, VkImageView *view, uint32_t *iw, uint32_t *ih, uint32_t w, uint32_t h,
                    VkImageUsageFlags usage) {
    if (*img && *iw == w && *ih == h) return true;
    VkCtx *c = vk_ctx();
    if (*img) {   // (a new size: rare; presents in flight may still read the old one, as vk_hdr.c img_ensure)
        vk_queue_lock();
        vkDeviceWaitIdle(c->device);
        vk_queue_unlock();
        vkDestroyImageView(c->device, *view, NULL), vmaDestroyImage(c->vma, *img, *mem);
        *img = VK_NULL_HANDLE, *view = VK_NULL_HANDLE;
    }
    VkImageCreateInfo ic = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D,
                            .format = VK_FORMAT_R16G16B16A16_SFLOAT, .extent = {w, h, 1}, .mipLevels = 1, .arrayLayers = 1,
                            .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = VK_IMAGE_TILING_OPTIMAL, .usage = usage};
    VmaAllocationCreateInfo ai = {.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
    if (vmaCreateImage(c->vma, &ic, &ai, img, mem, NULL) != VK_SUCCESS) return *img = VK_NULL_HANDLE, false;
    VkImageViewCreateInfo vc = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = *img, .viewType = VK_IMAGE_VIEW_TYPE_2D,
                                .format = VK_FORMAT_R16G16B16A16_SFLOAT, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    if (vkCreateImageView(c->device, &vc, NULL, view) != VK_SUCCESS) {
        vmaDestroyImage(c->vma, *img, *mem), *img = VK_NULL_HANDLE, *view = VK_NULL_HANDLE;
        return false;
    }
    *iw = w, *ih = h;
    return true;
}

// the composite's pipeline: one triangle over out (vk_hdr.c's hdr_fullscreen.vert), pic + acc pushed as descriptors
static bool comp_up(void) {
    if (G.comp) return true;
    VkDevice dev = vk_ctx()->device;
    G.push = (PFN_vkCmdPushDescriptorSetKHR)vkGetDeviceProcAddr(dev, "vkCmdPushDescriptorSetKHR");
    VkDescriptorSetLayoutBinding b[2] = {{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL},
                                         {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL}};
    VkDescriptorSetLayoutCreateInfo li = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
                                          .flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR, .bindingCount = 2, .pBindings = b};
    VkPushConstantRange r = {VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32};
    if (!G.push || (!G.comp_dsl && vkCreateDescriptorSetLayout(dev, &li, NULL, &G.comp_dsl) != VK_SUCCESS)) return false;
    VkPipelineLayoutCreateInfo pl = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1, .pSetLayouts = &G.comp_dsl,
                                     .pushConstantRangeCount = 1, .pPushConstantRanges = &r};
    if (!G.comp_layout && vkCreatePipelineLayout(dev, &pl, NULL, &G.comp_layout) != VK_SUCCESS) return false;
    if (!G.comp_vs) G.comp_vs = module_of(hdr_fullscreen_spv, sizeof hdr_fullscreen_spv);
    if (!G.comp_fs) G.comp_fs = module_of(sora_fx_hdr_fs_spv, sizeof sora_fx_hdr_fs_spv);
    if (!G.comp_vs || !G.comp_fs) return false;
    VkPipelineShaderStageCreateInfo st[2] = {
        {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = G.comp_vs, .pName = "main"},
        {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = G.comp_fs, .pName = "main"}};
    VkPipelineVertexInputStateCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo ia = {.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
                                                 .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    VkPipelineViewportStateCreateInfo vps = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, .viewportCount = 1, .scissorCount = 1};
    VkPipelineRasterizationStateCreateInfo rs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
                                                 .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .lineWidth = 1};
    VkPipelineMultisampleStateCreateInfo ms = {.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
                                               .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT};
    VkPipelineDepthStencilStateCreateInfo ds = {.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    VkPipelineColorBlendAttachmentState cba = {.colorWriteMask = 0xF};
    VkPipelineColorBlendStateCreateInfo cbs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = 1, .pAttachments = &cba};
    VkDynamicState dyn[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dy = {.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = 2, .pDynamicStates = dyn};
    VkFormat f = VK_FORMAT_R16G16B16A16_SFLOAT;
    VkPipelineRenderingCreateInfo ri = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO, .colorAttachmentCount = 1, .pColorAttachmentFormats = &f};
    VkGraphicsPipelineCreateInfo pi = {.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .pNext = &ri, .stageCount = 2, .pStages = st,
                                       .pVertexInputState = &vi, .pInputAssemblyState = &ia, .pViewportState = &vps, .pRasterizationState = &rs,
                                       .pMultisampleState = &ms, .pDepthStencilState = &ds, .pColorBlendState = &cbs, .pDynamicState = &dy,
                                       .layout = G.comp_layout};
    return vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &pi, NULL, &G.comp) == VK_SUCCESS;
}

static void barrier(VkCommandBuffer cb, VkImage img, VkImageLayout from, VkPipelineStageFlags2 ss, VkAccessFlags2 sa,
                    VkPipelineStageFlags2 ds, VkAccessFlags2 da) {
    VkImageMemoryBarrier2 b = {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2, .srcStageMask = ss, .srcAccessMask = sa,
                               .dstStageMask = ds, .dstAccessMask = da, .oldLayout = from, .newLayout = VK_IMAGE_LAYOUT_GENERAL,
                               .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                               .image = img, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    VkDependencyInfo d = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &b};
    vkCmdPipelineBarrier2(cb, &d);
}

VkImage sora_fx_hdr_vk(const SoraFxHdr *h) {
    if (!sora_fx_hdr_wanted() || !G.tex_ready || !G.list.nv || !G.list.nd || !h || !h->set1 || h->crop[2] <= 0 || h->crop[3] <= 0)
        return VK_NULL_HANDLE;
    VkCtx *c = vk_ctx();
    const uint32_t w = (uint32_t)h->crop[2], hh = (uint32_t)h->crop[3];
    const VkImageUsageFlags u = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    if (!layout_up(h->dsl1) || !comp_up() || !img_fit(&G.acc.img, &G.acc.mem, &G.acc.view, &G.acc.w, &G.acc.h, w, hh, u) ||
        !img_fit(&G.out.img, &G.out.mem, &G.out.view, &G.out.w, &G.out.h, w, hh, u | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)) {
        G.hdr_failed = true;
        LOG("[sora-fx] HDR10 float picture: setup failed (%ux%u): additive effects stay in the menu image\n", w, hh);
        return VK_NULL_HANDLE;
    }
    const unsigned s = h->slot % VB_SLOTS;
    if (G.src_view[s]) vkDestroyImageView(c->device, G.src_view[s], NULL), G.src_view[s] = VK_NULL_HANDLE;   // (its present is done)
    VkImageViewCreateInfo vc = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = h->src, .viewType = VK_IMAGE_VIEW_TYPE_2D,
                                .format = h->fmt, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    if (vkCreateImageView(c->device, &vc, NULL, &G.src_view[s]) != VK_SUCCESS) {
        G.src_view[s] = VK_NULL_HANDLE;
        return VK_NULL_HANDLE;
    }
    VkCommandBuffer cb = h->cb;
    const VkPipelineStageFlags2 ALL = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                                FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
    const VkAccessFlags2 CW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, SR = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
    // 1. the light: acc cleared, the additive batches summed in (KH2's display colour x alpha), the scene depth hides them
    barrier(cb, G.acc.img, VK_IMAGE_LAYOUT_UNDEFINED, ALL, 0, CO, CW | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
    VkRenderingAttachmentInfo ca = {.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = G.acc.view,
                                    .imageLayout = VK_IMAGE_LAYOUT_GENERAL, .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                                    .storeOp = VK_ATTACHMENT_STORE_OP_STORE};
    VkRenderingInfo ri = {.sType = VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = {{0, 0}, {w, hh}}, .layerCount = 1,
                          .colorAttachmentCount = 1, .pColorAttachments = &ca};
    SoraFxPass p = {.cb = cb, .slot = h->slot, .fmt = VK_FORMAT_R16G16B16A16_SFLOAT, .layer = 3, .white = 1.0f, .scene_on = h->scene_on,
                    .dsl1 = h->dsl1, .set1 = h->set1, .uoff = h->uoff, .fresh1 = h->fresh1, .vp = {0, 0, (float)w, (float)hh, 0, 1}, .sc = {{0, 0}, {w, hh}}};
    memcpy(p.mvp, h->mvp, sizeof p.mvp), memcpy(p.eye, h->eye, sizeof p.eye);
    vkCmdBeginRendering(cb, &ri);
    draw_list(&p, 3, h->zm);
    vkCmdEndRendering(cb);
    // 2. out = the picture's crop + the light (sora_fx_hdr_fs.frag), in GENERAL for vk_hdr_encode
    barrier(cb, G.acc.img, VK_IMAGE_LAYOUT_GENERAL, CO, CW, FS, SR);
    barrier(cb, h->src, VK_IMAGE_LAYOUT_GENERAL, ALL, VK_ACCESS_2_MEMORY_WRITE_BIT, FS, SR);
    barrier(cb, G.out.img, VK_IMAGE_LAYOUT_UNDEFINED, ALL, 0, CO, CW);
    ca.imageView = G.out.view, ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    vkCmdBeginRendering(cb, &ri);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, G.comp);
    vkCmdSetViewport(cb, 0, 1, &p.vp);
    vkCmdSetScissor(cb, 0, 1, &p.sc);
    VkDescriptorImageInfo ii[2] = {{G.clamp, G.src_view[s], VK_IMAGE_LAYOUT_GENERAL}, {G.clamp, G.acc.view, VK_IMAGE_LAYOUT_GENERAL}};
    VkWriteDescriptorSet wr[2] = {
        {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstBinding = 0, .descriptorCount = 1,
         .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &ii[0]},
        {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstBinding = 1, .descriptorCount = 1,
         .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &ii[1]}};
    G.push(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, G.comp_layout, 0, 2, wr);
    struct { int32_t off[4]; float p[4]; } pc = {{h->crop[0], h->crop[1], 0, 0}, {h->white > 0 ? h->white : 1.0f, g_hdr_max, 0, 0}};
    vkCmdPushConstants(cb, G.comp_layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof pc, &pc);
    vkCmdDraw(cb, 3, 1, 0, 0);
    vkCmdEndRendering(cb);
    barrier(cb, G.out.img, VK_IMAGE_LAYOUT_GENERAL, CO, CW, ALL, VK_ACCESS_2_MEMORY_READ_BIT);
    barrier(cb, h->src, VK_IMAGE_LAYOUT_GENERAL, FS, 0, ALL, 0);   // (later writes of the game's picture wait for this read)
    G.hdr_slot = s + 1;
    if (G.hdr_frames++ % 600 == 0)
        LOG("[sora-fx] HDR10 float picture: frame %llu, %ux%u at crop %d %d (picture format %d), white %.3f, ceiling %.2f\n",
            (unsigned long long)G.hdr_frames, w, hh, h->crop[0], h->crop[1], (int)h->fmt, pc.p[0], g_hdr_max);
    return G.out.img;
}
