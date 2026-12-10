// Sora in TotK (s320 menu slice A1, plan D:/SoraBotW/recon/s320/S320_HELPER_MENUPLAN.md): KH2's pause-menu ("camp")
// quad layer over TotK's picture, ported from Sora in BotW's runtime/sora_hud.c (D:/SoraBotW/src/sw-a41): sora_hud_quads
// + its 3-present stale rule, camp_load (camp.bin 'SKCP' v1), itempic_load (itempic.bin 'SKIP' v1), the camp shader pair
// (CAMP_VERT_SRC / CAMP_FRAG_SRC = shaders/sora_camp_vs.vert / sora_camp_fs.frag), make_camp_pipeline's three blends
// and camp_draw's KH2 512 x 416 frame. Not ported: LoK's quads2 under-actors split (the camp walk: no party in TotK) and
// tex 4 (a BotW pouch picture). The interface, texture ids and coordinates: runtime/sora_hud_quads.h.
//
// Drawn on the present (gfx_present.c present_image, one call after Sora's pass): SDR into the swapchain image, HDR10
// into vk_hdr.c's RGBA8 menu layer (shared with Sora's pass, composed at the HUD's white). Unlike KH2's HUD it does not
// need Sora's pass to have run: TotK's pause stops the player update, and the menu draws while TotK is paused.
// While the quads are fresh, sora_hud_win.c draws nothing (the menu owns the screen, as LoK's sora_hud_present).
// Nothing is drawn and nothing is loaded until sora_hud_quads queues quads: with no caller the present is as before.
//
//   TOTK_SORA_CAMP=0 | <path>        no camp layer | camp.bin (default D:/SoraBotW/data/hud/camp.bin)
//   TOTK_SORA_ITEMPIC=0 | <path>     no Keyblade pictures (tex 3) | itempic.bin (default D:/SoraBotW/data/hud/itempic.bin)
//   TOTK_SORA_QUADS_STALE=<n>        presents without a sora_hud_quads call before the quads hide (default 3, as LoK)
//   TOTK_SORA_QUADTEST=1             (start env, test only, default 0) the exe queues a test set of camp.bin pieces each
//                                    present: every texture id, the three blends, a UV-wrap scroll and a turning quad
//   TOTK_SORA_CAMP_LOG=1             one log line per show / hide change is always written; this adds one every 600 draws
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
#include "sora_hud_quads.h"
#include "sora_mm_tk.h"   // (s332 tminimap) the friends' minimap dots
#include "sora_hud.h"   // (s320 abilcmd) sora_hud_menu_text / sora_hud_menu_xform
#include "sora_camp_vs_spv.h"
#include "sora_camp_fs_spv.h"

#define LOG(...) rt_logf(__VA_ARGS__)
#define CQ_MAX 2048
#define VB_SLOTS 4   // vertex buffers in flight: the present's frame slot (FRAMES 2) mod this
#define GRAVE 8
#define N_TEX 3      // 0 camp sheet, 1 sys font, 2 Keyblade picture atlas (tex id 3)

// ------------------------------------------------------------------ the quads (any thread -> render thread)
static PlatMutex g_lock = PLAT_MUTEX_INIT;
static struct SoraTkQuad g_in[CQ_MAX];
static int g_n;
static uint64_t g_at;            // g_presents at the last sora_hud_quads (under g_lock)
static uint64_t g_presents;      // presents counted by sora_camp_want (atomic)
static volatile int32_t g_fresh, g_shown;   // this present: quads fresh / drawn at the last present
static int g_stale = 3, g_test, g_logall, g_cfg_done;
// (s320 abilcmd) the command menu's text quads (sora_hud.h sora_hud_menu_text): menu units, drawn over the HUD
#define TQ_MAX 512
static struct SoraTkQuad g_tin[TQ_MAX];
static int g_tn;
static uint64_t g_tat;
static volatile int32_t g_tfresh;
// (s320 world) the Reaction Command slot's name (sora_hud.h sora_hud_menu_rc): menu units like the menu's text, drawn
// only in a present where the HUD drew the slot (sora_hud_menu_rc_drawn)
#define RQ_MAX 48
static struct SoraTkQuad g_rin[RQ_MAX];
static int g_rn;
static uint64_t g_rat;
// (s323 screens, LoK sora_hud.c sora_hud_notice, s183 kairi-diag) one small text notice (the "Sora can't be drawn" line):
// plain camp-frame quads (KH2's 512 x 416 frame, like sora_hud_quads), drawn LAST over everything (the menu, its text),
// shown whether or not the HUD / menu draws; it does not hide KH2's HUD. Same stale rule (gone 3 presents after the last
// call); n <= 0 hides it. No caller = nothing drawn, nothing loaded (exactly the present as before).
#define NQ_MAX 512
static struct SoraTkQuad g_nin[NQ_MAX];
static int g_nn;
static uint64_t g_nat;
static volatile int32_t g_nfresh;
// (s324 tcoop01, LoK sora_hud.c sora_hud_label_slot) the co-op friends' name plates (sora_hud_quads.h): per slot its quads
// around 0, 0 + the anchor's world point, projected at the present; same stale rule. No caller = nothing here runs.
#define LB_SLOTS 4
#define LB_MAX 64
static struct SoraTkQuad g_lb_in[LB_SLOTS][LB_MAX];
static int g_lb_n[LB_SLOTS];
static float g_lb_w[LB_SLOTS][3];
static uint64_t g_lb_at[LB_SLOTS];
static volatile int32_t g_lfresh;
// (s332 tminimap, LoK sora_hud.c sora_hud_minimap, co-op plan row J4) the friends' dots on TotK's minimap (runtime/sora_mm_tk.h):
// up to 4, offsets in metres already turned by the DLL; the same stale rule; hidden under the KH2 menu (the plates' rule).
// No caller = nothing here runs (the DLL looks the export up by name; its keys 0 never call it).
static struct SoraTkMapDot g_md_in[TMM_DOTS];
static int g_md_n;
static uint64_t g_md_at;
static volatile int32_t g_mfresh;
static float g_md_ppm;   // TOTK_SORA_MM_PPM (test only, cfg_once): px per metre at 1440p, 0 = TMM_PPM
int sora_draw_project(const float w[3], const int to[4], float *x, float *y);   // (runtime/sora_draw.h, render thread)

static void cfg_once(void) {
    if (g_cfg_done) return;
    g_cfg_done = 1;
    const char *e;
    if ((e = cfg_get("TOTK_SORA_QUADS_STALE")) && *e && atoi(e) > 0) g_stale = atoi(e);
    g_test = (e = cfg_get("TOTK_SORA_QUADTEST")) && *e && strcmp(e, "0");
    g_logall = (e = cfg_get("TOTK_SORA_CAMP_LOG")) && *e && strcmp(e, "0");
    if ((e = cfg_get("TOTK_SORA_MM_PPM")) && *e && atof(e) > 0) g_md_ppm = (float)atof(e), LOG("[sora-camp] minimap dots: %.3f px per metre at 1440p (TOTK_SORA_MM_PPM, test only)\n", (double)g_md_ppm);
    if (g_test || g_stale != 3) LOG("[sora-camp] quads hide after %d presents without a call%s\n", g_stale, g_test ? "; TEST set on (TOTK_SORA_QUADTEST)" : "");
}

SORA_HUD_API void sora_hud_quads(const struct SoraTkQuad *q, int n) {
    static int warned;
    if (!q || n < 0) n = 0;
    if (n > CQ_MAX) {
        if (!warned) warned = 1, LOG("[sora-camp] %d quads, clipped to %d\n", n, CQ_MAX);
        n = CQ_MAX;
    }
    plat_mutex_lock(&g_lock);
    if (n) memcpy(g_in, q, sizeof g_in[0] * (size_t)n);
    g_n = n, g_at = __atomic_load_n(&g_presents, __ATOMIC_RELAXED);
    plat_mutex_unlock(&g_lock);
}

SORA_HUD_API void sora_hud_menu_text(const struct SoraTkQuad *q, int n) {
    if (!q || n < 0) n = 0;
    if (n > TQ_MAX) n = TQ_MAX;
    plat_mutex_lock(&g_lock);
    if (n) memcpy(g_tin, q, sizeof g_tin[0] * (size_t)n);
    g_tn = n, g_tat = __atomic_load_n(&g_presents, __ATOMIC_RELAXED);
    plat_mutex_unlock(&g_lock);
}

void sora_camp_rc_text(const struct SoraTkQuad *q, int n) {
    if (!q || n < 0) n = 0;
    if (n > RQ_MAX) n = RQ_MAX;
    plat_mutex_lock(&g_lock);
    if (n) memcpy(g_rin, q, sizeof g_rin[0] * (size_t)n);
    g_rn = n, g_rat = __atomic_load_n(&g_presents, __ATOMIC_RELAXED);
    plat_mutex_unlock(&g_lock);
}

SORA_HUD_API void sora_hud_notice(const struct SoraTkQuad *q, int n) {
    if (!q || n < 0) n = 0;
    if (n > NQ_MAX) n = NQ_MAX;
    plat_mutex_lock(&g_lock);
    if (n) memcpy(g_nin, q, sizeof g_nin[0] * (size_t)n);
    g_nn = n, g_nat = __atomic_load_n(&g_presents, __ATOMIC_RELAXED);
    plat_mutex_unlock(&g_lock);
}

SORA_HUD_API void sora_hud_label_slot(int slot, const float world[3], const struct SoraTkQuad *q, int n) {
    if (slot < 0 || slot >= LB_SLOTS) return;
    if (!q || !world || n < 0) n = 0;
    if (n > LB_MAX) n = LB_MAX;
    plat_mutex_lock(&g_lock);
    if (n) memcpy(g_lb_in[slot], q, sizeof g_lb_in[slot][0] * (size_t)n), memcpy(g_lb_w[slot], world, sizeof g_lb_w[slot]);
    g_lb_n[slot] = n, g_lb_at[slot] = __atomic_load_n(&g_presents, __ATOMIC_RELAXED);
    plat_mutex_unlock(&g_lock);
}
SORA_HUD_API void sora_hud_label(const float world[3], const struct SoraTkQuad *q, int n) { sora_hud_label_slot(0, world, q, n); }

SORA_HUD_API void sora_hud_minimap(const struct SoraTkMapDot *d, int n) {
    if (!d || n < 0) n = 0;
    if (n > TMM_DOTS) n = TMM_DOTS;
    plat_mutex_lock(&g_lock);
    if (n) memcpy(g_md_in, d, sizeof g_md_in[0] * (size_t)n);
    g_md_n = n, g_md_at = __atomic_load_n(&g_presents, __ATOMIC_RELAXED);
    plat_mutex_unlock(&g_lock);
}

SORA_HUD_API int sora_hud_quads_shown(void) { return __atomic_load_n(&g_shown, __ATOMIC_RELAXED); }
int sora_camp_shown_now(void) { return __atomic_load_n(&g_fresh, __ATOMIC_RELAXED); }

// ------------------------------------------------------------------ the art (sora_hud.c camp_load / itempic_load)
// camp.bin: header {u32 magic 'SKCP', version 1, n = 2}; n x {w, h, logical_w, logical_h, off}; RGBA8 images
// (tools/hudbake `camp` in sw-a41): image 0 = the camp sheet (logical 256 x 256), image 1 = the sys font (512 x 256).
// itempic.bin: header {magic 'SKIP', ver 1, w, h, n, pix_off}, n x {u16 x, y, w, h, lw, lh}, RGBA8 at pix_off.
typedef struct { uint32_t w, h, lw, lh, off; } CpImg;
static PlatMutex g_load_lock = PLAT_MUTEX_INIT;
static uint8_t *g_cp, *g_ip;
static const CpImg *g_cpimg;
static uint32_t g_ip_w, g_ip_h, g_ip_off;
static volatile int32_t g_cp_state, g_ip_state;   // 0 not tried, 1 ready, -1 off / missing / bad (logged once)

static uint8_t *read_all(const char *path, long *n) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *b = *n > 0 ? malloc((size_t)*n) : NULL;
    int ok = b && fread(b, 1, (size_t)*n, f) == (size_t)*n;
    fclose(f);
    if (!ok) free(b);
    return ok ? b : NULL;
}

static int camp_load(void) {
    const char *p = cfg_get("TOTK_SORA_CAMP");
    if (p && !strcmp(p, "0")) { LOG("[sora-camp] off (TOTK_SORA_CAMP=0): quads ignored\n"); return -1; }
    const char *bin = cfg_get("TOTK_SORA_CAMP_BIN");   // (s320: camp.bin's own path key; TOTK_SORA_CAMP is the driver's menu switch)
    if (bin && *bin) p = bin;
    else if (!p || !*p || !strcmp(p, "1")) p = "D:/SoraBotW/data/hud/camp.bin";
    long n = 0;
    g_cp = read_all(p, &n);
    if (!g_cp) { LOG("[sora-camp] no %s: quads ignored\n", p); return -1; }
    if (n <= 12 + 2 * (long)sizeof(CpImg) || memcmp(g_cp, "SKCP", 4) || ((const uint32_t *)g_cp)[1] != 1 ||
        ((const uint32_t *)g_cp)[2] != 2) {
        LOG("[sora-camp] bad %s: quads ignored\n", p);
        return -1;
    }
    g_cpimg = (const CpImg *)(g_cp + 12);
    for (int i = 0; i < 2; i++) {
        const CpImg *c = &g_cpimg[i];
        if (!c->w || !c->h || !c->lw || !c->lh || c->w > 8192 || c->h > 8192 ||
            (uint64_t)c->off + (uint64_t)c->w * c->h * 4 > (uint64_t)n) {
            LOG("[sora-camp] %s: image %d truncated: quads ignored\n", p, i);
            return -1;
        }
    }
    LOG("[sora-camp] %s: sheet %ux%u (logical %ux%u), font %ux%u (logical %ux%u)\n", p, g_cpimg[0].w, g_cpimg[0].h,
        g_cpimg[0].lw, g_cpimg[0].lh, g_cpimg[1].w, g_cpimg[1].h, g_cpimg[1].lw, g_cpimg[1].lh);
    return 1;
}

static int itempic_load(void) {
    const char *p = cfg_get("TOTK_SORA_ITEMPIC");
    if (p && !strcmp(p, "0")) { LOG("[sora-camp] itempic off (TOTK_SORA_ITEMPIC=0)\n"); return -1; }
    if (!p || !*p || !strcmp(p, "1")) p = "D:/SoraBotW/data/hud/itempic.bin";
    long n = 0;
    g_ip = read_all(p, &n);
    if (!g_ip) { LOG("[sora-camp] no %s: Keyblade pictures skipped\n", p); return -1; }
    const uint32_t *h = (const uint32_t *)g_ip;
    if (n <= 24 || memcmp(g_ip, "SKIP", 4) || h[1] != 1 || !h[2] || !h[3] || h[2] > 4096 || h[3] > 4096 || h[4] > 256 ||
        h[5] < 24 + (uint64_t)h[4] * 12 || (uint64_t)h[5] + 4ull * h[2] * h[3] > (uint64_t)n) {
        LOG("[sora-camp] bad %s: Keyblade pictures skipped\n", p);
        free(g_ip), g_ip = NULL;
        return -1;
    }
    g_ip_w = h[2], g_ip_h = h[3], g_ip_off = h[5];
    LOG("[sora-camp] %s: Keyblade pictures, atlas %ux%u, %u cells\n", p, g_ip_w, g_ip_h, h[4]);
    return 1;
}

// both files, once (whichever thread asks first: sora_hud_itempic_ready on the driver's, or the first draw)
static void art_load(void) {
    if (__atomic_load_n(&g_cp_state, __ATOMIC_ACQUIRE)) return;
    plat_mutex_lock(&g_load_lock);
    if (!g_cp_state) {
        int c = camp_load();
        int i = c == 1 ? itempic_load() : -1;
        __atomic_store_n(&g_ip_state, i, __ATOMIC_RELEASE);
        __atomic_store_n(&g_cp_state, c, __ATOMIC_RELEASE);
    }
    plat_mutex_unlock(&g_load_lock);
}

SORA_HUD_API int sora_hud_itempic_ready(void) {
    art_load();
    return __atomic_load_n(&g_ip_state, __ATOMIC_ACQUIRE);
}

// ------------------------------------------------------------------ the test set (TOTK_SORA_QUADTEST=1)
static struct SoraTkQuad tq_rect(float x, float y, float w, float h, float u0, float v0, float u1, float v1, uint32_t rgba,
                                 int tex, int blend, int flags) {
    struct SoraTkQuad q = {x, y, w, h, u0, v0, u1, v1, rgba, (uint16_t)tex, (uint8_t)blend, (uint8_t)flags};
    return q;
}

static void test_queue(void) {
    struct SoraTkQuad q[12];
    int n = 0;
    float t = (float)(plat_now_ns() % 4000000000ull) / 4e9f;   // 0..1 every 4 s
    q[n++] = tq_rect(-85, 0, 682, 416, 0, 0, 0, 0, 0x60301008u, 2, 0, SORA_HUD_Q_SOLID);   // backdrop (KH2 alpha 0x60 = 0.75)
    q[n++] = tq_rect(20, 20, 200, 200, 0, 0, 256, 256, 0x80808080u, 0, 0, 0);           // the whole camp sheet
    q[n++] = tq_rect(240, 20, 320, 160, 0, 0, 512, 256, 0x80808080u, 1, 0, 0);          // the whole sys font
    struct SoraTkQuad w = tq_rect(20, 240, 120, 120, 80 * t, 140, 80 * t + 240, 260, 0x80808080u, 0, 0, SORA_HUD_Q_WRAP);
    w.wrap[0] = 0, w.wrap[1] = 80, w.wrap[2] = 140, w.wrap[3] = 200;                      // the sheet's digits, 3 x 2, scrolling
    q[n++] = w;
    q[n++] = tq_rect(150, 240, 120, 120, 0, 0, 256, 256, 0x80404040u, 0, 1, 0);         // add (half bright)
    q[n++] = tq_rect(280, 240, 120, 120, 0, 0, 256, 256, 0x80808080u, 0, 0, 0);         // the sheet, then subtract on its top half
    q[n++] = tq_rect(280, 240, 120, 60, 0, 0, 0, 0, 0x80606060u, 2, 2, SORA_HUD_Q_SOLID);
    struct SoraTkQuad r = {0};                                                             // a turning quad (4-corner form)
    r.tex = 0, r.flags = SORA_HUD_Q_CORNERS;
    const float cx = 470, cy = 300, s = 50, a = t * 6.2831853f;
    for (int k = 0; k < 4; k++) {
        float lx = (k & 1) ? s : -s, ly = (k & 2) ? s : -s;
        r.cx[k] = cx + lx * cosf(a) - ly * sinf(a), r.cy[k] = cy + lx * sinf(a) + ly * cosf(a);
        r.cu[k] = (k & 1) ? 256 : 0, r.cv[k] = (k & 2) ? 256 : 0;
    }
    r.ccol[0] = 0x80808080u, r.ccol[1] = 0x80202080u, r.ccol[2] = 0x80208020u, r.ccol[3] = 0x80802020u;   // 4 corner colours
    q[n++] = r;
    if (__atomic_load_n(&g_ip_state, __ATOMIC_ACQUIRE) == 1)
        q[n++] = tq_rect(420, 180, 90, 90, 0, 0, 256, 256, 0x80808080u, 3, 0, 0);       // Keyblade picture cell 0
    sora_hud_quads(q, n);
}

// once per present, before the draw (gfx_present.c)
int sora_camp_want(void) {
    cfg_once();
    uint64_t now = __atomic_add_fetch(&g_presents, 1, __ATOMIC_RELAXED);
    if (g_test) test_queue();
    plat_mutex_lock(&g_lock);
    int fresh = g_n > 0 && now - g_at <= (uint64_t)g_stale;
    int tfresh = g_tn > 0 && now - g_tat <= (uint64_t)g_stale;   // (s320 abilcmd: the menu's text, HUD stays)
    tfresh |= g_rn > 0 && now - g_rat <= (uint64_t)g_stale;       // (s320 world: the RC slot's name, the same way)
    int nfresh = g_nn > 0 && now - g_nat <= (uint64_t)g_stale;    // (s323 screens: the notice, LoK kairi-diag)
    int lfresh = 0;                                                // (s324 tcoop01: a friend's name plate)
    for (int k = 0; k < LB_SLOTS; k++) lfresh |= g_lb_n[k] > 0 && now - g_lb_at[k] <= (uint64_t)g_stale;
    int mfresh = g_md_n > 0 && now - g_md_at <= (uint64_t)g_stale;   // (s332 tminimap: the friends' minimap dots)
    plat_mutex_unlock(&g_lock);
    if ((fresh || tfresh || nfresh || lfresh || mfresh) && !__atomic_load_n(&g_cp_state, __ATOMIC_ACQUIRE)) art_load();   // (first quads: read the two files)
    if (__atomic_load_n(&g_cp_state, __ATOMIC_ACQUIRE) != 1) fresh = tfresh = nfresh = lfresh = mfresh = 0;
    __atomic_store_n(&g_fresh, fresh, __ATOMIC_RELAXED);
    __atomic_store_n(&g_tfresh, tfresh && !fresh, __ATOMIC_RELAXED);   // (a menu that owns the screen hides the HUD: no text)
    __atomic_store_n(&g_nfresh, nfresh, __ATOMIC_RELAXED);
    __atomic_store_n(&g_lfresh, lfresh && !fresh, __ATOMIC_RELAXED);   // (s324 tcoop01: no plates under the menu, LoK)
    __atomic_store_n(&g_mfresh, mfresh && !fresh, __ATOMIC_RELAXED);   // (s332 tminimap: no dots under the menu, the plates' rule)
    return fresh || tfresh || nfresh || lfresh || mfresh;
}

// ------------------------------------------------------------------ the GPU side
typedef struct { float x, y, u, v, r, g, b, a, wl, wr, wt, wb; } CVtx;   // 48 B (sora_hud.c CVtx)
static CVtx g_vtx[6 * CQ_MAX];
static struct SoraTkQuad g_snap[CQ_MAX];

static struct {
    int init, failed;
    VkDescriptorSetLayout dsl;
    VkDescriptorPool pool;
    VkPipelineLayout layout;
    VkSampler sampler;
    VkShaderModule vs, fs;
    struct { VkFormat fmt; int layer; VkPipeline p[3]; } pipes[4];
    VkImage tex[N_TEX];
    VmaAllocation tex_mem[N_TEX];
    VkImageView view[N_TEX];
    VkDescriptorSet set[N_TEX];
    int tex_up;
    struct { VkBuffer buf; VmaAllocation mem; void *ptr; VkDeviceSize size; } vb[VB_SLOTS];
    struct { VmaAllocation mem; VkBuffer buf; unsigned at; } grave[GRAVE];
    unsigned calls;
    uint64_t drawn, rec_ns;
} G;

static void bury(VmaAllocation mem, VkBuffer buf) {
    for (int i = 0; i < GRAVE; i++)
        if (!G.grave[i].buf) { G.grave[i].mem = mem, G.grave[i].buf = buf, G.grave[i].at = G.calls; return; }
    vk_queue_lock();   // (full: wait for the GPU once, then free it now)
    vkDeviceWaitIdle(vk_ctx()->device);
    vk_queue_unlock();
    vmaDestroyBuffer(vk_ctx()->vma, buf, mem);
}
static void dig(void) {
    for (int i = 0; i < GRAVE; i++)
        if (G.grave[i].buf && G.calls - G.grave[i].at > GRAVE / 2) {
            vmaDestroyBuffer(vk_ctx()->vma, G.grave[i].buf, G.grave[i].mem);
            G.grave[i].buf = VK_NULL_HANDLE;
        }
}

static void img_barrier(VkCommandBuffer cb, VkImage img, VkImageLayout from, VkImageLayout to, VkPipelineStageFlags2 s0,
                        VkAccessFlags2 a0, VkPipelineStageFlags2 s1, VkAccessFlags2 a1) {
    VkImageMemoryBarrier2 b = {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2, .srcStageMask = s0, .srcAccessMask = a0,
                               .dstStageMask = s1, .dstAccessMask = a1, .oldLayout = from, .newLayout = to,
                               .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                               .image = img, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    VkDependencyInfo d = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &b};
    vkCmdPipelineBarrier2(cb, &d);
}

static VkShaderModule module_of(const uint32_t *code, size_t bytes) {
    VkShaderModuleCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = bytes, .pCode = code};
    VkShaderModule m = VK_NULL_HANDLE;
    return vkCreateShaderModule(vk_ctx()->device, &ci, NULL, &m) == VK_SUCCESS ? m : VK_NULL_HANDLE;
}

static int gpu_init(void) {
    VkDevice dev = vk_ctx()->device;
    VkDescriptorSetLayoutBinding b = {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, NULL};
    VkDescriptorSetLayoutCreateInfo li = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, .bindingCount = 1,
                                          .pBindings = &b};
    VkDescriptorPoolSize psz = {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, N_TEX};
    VkDescriptorPoolCreateInfo dpi = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, .maxSets = N_TEX,
                                      .poolSizeCount = 1, .pPoolSizes = &psz};
    VkPushConstantRange r = {VK_SHADER_STAGE_FRAGMENT_BIT, 0, 16};
    VkSamplerCreateInfo si = {.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO, .magFilter = VK_FILTER_LINEAR,
                              .minFilter = VK_FILTER_LINEAR, .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
                              .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                              .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, .maxLod = 0};
    if (vkCreateDescriptorSetLayout(dev, &li, NULL, &G.dsl) != VK_SUCCESS ||
        vkCreateDescriptorPool(dev, &dpi, NULL, &G.pool) != VK_SUCCESS || vkCreateSampler(dev, &si, NULL, &G.sampler) != VK_SUCCESS)
        return 0;
    VkPipelineLayoutCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, .setLayoutCount = 1,
                                     .pSetLayouts = &G.dsl, .pushConstantRangeCount = 1, .pPushConstantRanges = &r};
    if (vkCreatePipelineLayout(dev, &ci, NULL, &G.layout) != VK_SUCCESS) return 0;
    G.vs = module_of(sora_camp_vs_spv, sizeof sora_camp_vs_spv);
    G.fs = module_of(sora_camp_fs_spv, sizeof sora_camp_fs_spv);
    if (!G.vs || !G.fs) { LOG("[sora-camp] shaders refused by the GPU driver\n"); return 0; }
    return 1;
}

// sora_hud.c make_pipe: premultiplied colour, src ONE; blend 0 = dst 1 - SRC_A, 1 = add (dst ONE), 2 = subtract
// (REVERSE_SUBTRACT, dst ONE: dst - src). The swapchain's alpha is kept in all three; on the HDR10 layer, alpha is the
// coverage vk_hdr_ui_compose blends with: blend 0 adds coverage (premultiplied "over"), add / subtract keep it.
static VkPipeline make_pipeline(VkFormat fmt, int layer, int blend) {
    VkPipelineShaderStageCreateInfo stages[2] = {
        {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_VERTEX_BIT, .module = G.vs, .pName = "main"},
        {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, .stage = VK_SHADER_STAGE_FRAGMENT_BIT, .module = G.fs, .pName = "main"}};
    VkVertexInputBindingDescription bind = {0, sizeof(CVtx), VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription attr[4] = {{0, 0, VK_FORMAT_R32G32_SFLOAT, 0},
                                                 {1, 0, VK_FORMAT_R32G32_SFLOAT, 8},
                                                 {2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 16},
                                                 {3, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 32}};
    VkPipelineVertexInputStateCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
                                               .vertexBindingDescriptionCount = 1, .pVertexBindingDescriptions = &bind,
                                               .vertexAttributeDescriptionCount = 4, .pVertexAttributeDescriptions = attr};
    VkPipelineInputAssemblyStateCreateInfo ia = {.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
                                                 .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    VkPipelineViewportStateCreateInfo vps = {.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
                                             .viewportCount = 1, .scissorCount = 1};
    VkPipelineRasterizationStateCreateInfo rs = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
                                                 .polygonMode = VK_POLYGON_MODE_FILL, .cullMode = VK_CULL_MODE_NONE, .lineWidth = 1};
    VkPipelineMultisampleStateCreateInfo ms = {.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
                                               .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT};
    VkPipelineColorBlendAttachmentState cba = {.blendEnable = VK_TRUE, .srcColorBlendFactor = VK_BLEND_FACTOR_ONE,
                                               .dstColorBlendFactor = blend ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                                               .colorBlendOp = blend == 2 ? VK_BLEND_OP_REVERSE_SUBTRACT : VK_BLEND_OP_ADD,
                                               .srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
                                               .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
                                               .alphaBlendOp = VK_BLEND_OP_ADD, .colorWriteMask = 0xF};
    if (layer && blend == 0) cba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE, cba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    VkPipelineColorBlendStateCreateInfo cb = {.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
                                              .attachmentCount = 1, .pAttachments = &cba};
    VkDynamicState dyn[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dy = {.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
                                           .dynamicStateCount = 2, .pDynamicStates = dyn};
    VkPipelineRenderingCreateInfo ri = {.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO, .colorAttachmentCount = 1,
                                        .pColorAttachmentFormats = &fmt};
    VkGraphicsPipelineCreateInfo pi = {.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, .pNext = &ri, .stageCount = 2,
                                       .pStages = stages, .pVertexInputState = &vi, .pInputAssemblyState = &ia,
                                       .pViewportState = &vps, .pRasterizationState = &rs, .pMultisampleState = &ms,
                                       .pColorBlendState = &cb, .pDynamicState = &dy, .layout = G.layout};
    VkPipeline p = VK_NULL_HANDLE;
    VkResult pr = vkCreateGraphicsPipelines(vk_ctx()->device, VK_NULL_HANDLE, 1, &pi, NULL, &p);
    if (pr != VK_SUCCESS) { LOG("[sora-camp] pipeline failed (%d), colour format %d blend %d\n", (int)pr, (int)fmt, blend); return VK_NULL_HANDLE; }
    return p;
}

static VkPipeline *pipes_for(VkFormat fmt, int layer) {
    int n = (int)(sizeof G.pipes / sizeof G.pipes[0]), i = 0;
    for (; i < n; i++)
        if (G.pipes[i].p[0] && G.pipes[i].fmt == fmt && G.pipes[i].layer == layer) return G.pipes[i].p;
    for (i = 0; i < n - 1 && G.pipes[i].p[0]; i++) {}
    G.pipes[i].fmt = fmt, G.pipes[i].layer = layer;   // (a dropped set is leaked: earlier presents may still use it)
    for (int b = 0; b < 3; b++) G.pipes[i].p[b] = make_pipeline(fmt, layer, b);
    if (!G.pipes[i].p[0] || !G.pipes[i].p[1] || !G.pipes[i].p[2]) {
        G.failed = 1, G.pipes[i].p[0] = VK_NULL_HANDLE;
        LOG("[sora-camp] pipelines failed (format %d): no camp layer\n", (int)fmt);
        return NULL;
    }
    LOG("[sora-camp] pipelines (normal / add / subtract) for colour format %d (%s)\n", (int)fmt,
        layer ? "the HDR10 menu image" : "the swapchain image");
    return G.pipes[i].p;
}

// the textures (RGBA8 as baked): staging copies recorded into cb (outside rendering), then SHADER_READ_ONLY_OPTIMAL
static int tex_upload(VkCommandBuffer cb) {
    VkCtx *c = vk_ctx();
    uint32_t w[N_TEX] = {g_cpimg[0].w, g_cpimg[1].w, g_ip_state == 1 ? g_ip_w : 0};
    uint32_t h[N_TEX] = {g_cpimg[0].h, g_cpimg[1].h, g_ip_state == 1 ? g_ip_h : 0};
    const uint8_t *src[N_TEX] = {g_cp + g_cpimg[0].off, g_cp + g_cpimg[1].off, g_ip_state == 1 ? g_ip + g_ip_off : NULL};
    size_t total = 0;
    for (int i = 0; i < N_TEX; i++) total += (size_t)w[i] * h[i] * 4;
    VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = total, .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT};
    VmaAllocationCreateInfo hi = {.usage = VMA_MEMORY_USAGE_AUTO,
                                  .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT};
    VkBuffer st = VK_NULL_HANDLE;
    VmaAllocation st_mem = NULL;
    VmaAllocationInfo sinfo;
    if (vmaCreateBuffer(c->vma, &bi, &hi, &st, &st_mem, &sinfo) != VK_SUCCESS || !sinfo.pMappedData) {
        LOG("[sora-camp] texture staging (%zu bytes) could not be made\n", total);
        return 0;
    }
    size_t off = 0;
    int ok = 1, nt = 0;
    for (int i = 0; i < N_TEX && ok; i++) {
        if (!w[i] || !src[i]) continue;
        VkImageCreateInfo ic = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D,
                                .format = VK_FORMAT_R8G8B8A8_UNORM, .extent = {w[i], h[i], 1}, .mipLevels = 1,
                                .arrayLayers = 1, .samples = VK_SAMPLE_COUNT_1_BIT, .tiling = VK_IMAGE_TILING_OPTIMAL,
                                .usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT};
        VmaAllocationCreateInfo ai = {.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
        if (vmaCreateImage(c->vma, &ic, &ai, &G.tex[i], &G.tex_mem[i], NULL) != VK_SUCCESS) {
            G.tex[i] = VK_NULL_HANDLE, ok = 0;
            break;
        }
        size_t n = (size_t)w[i] * h[i] * 4;
        memcpy((uint8_t *)sinfo.pMappedData + off, src[i], n);
        img_barrier(cb, G.tex[i], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0,
                    VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        VkBufferImageCopy rg = {.bufferOffset = off, .imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1},
                                .imageExtent = {w[i], h[i], 1}};
        vkCmdCopyBufferToImage(cb, st, G.tex[i], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &rg);
        img_barrier(cb, G.tex[i], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                    VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        off += n;
        VkImageViewCreateInfo vc = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = G.tex[i], .viewType = VK_IMAGE_VIEW_TYPE_2D,
                                    .format = VK_FORMAT_R8G8B8A8_UNORM, .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
        VkDescriptorSetAllocateInfo dai = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, .descriptorPool = G.pool,
                                           .descriptorSetCount = 1, .pSetLayouts = &G.dsl};
        if (vkCreateImageView(c->device, &vc, NULL, &G.view[i]) != VK_SUCCESS ||
            vkAllocateDescriptorSets(c->device, &dai, &G.set[i]) != VK_SUCCESS) {
            ok = 0;
            break;
        }
        VkDescriptorImageInfo ii = {G.sampler, G.view[i], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkWriteDescriptorSet wd = {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstSet = G.set[i], .dstBinding = 0,
                                   .descriptorCount = 1, .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &ii};
        vkUpdateDescriptorSets(c->device, 1, &wd, 0, NULL);
        nt++;
    }
    bury(st_mem, st);   // (the images that were made stay: this runs once, a failure turns the layer off for good)
    if (!ok) LOG("[sora-camp] textures could not be made: no camp layer\n");
    else LOG("[sora-camp] %d textures on the GPU (%zu bytes)\n", nt, total);
    return ok;
}

static int vb_for(unsigned s, VkDeviceSize need) {
    VkCtx *c = vk_ctx();
    if (G.vb[s].buf && G.vb[s].size >= need) return 1;
    if (G.vb[s].buf) bury(G.vb[s].mem, G.vb[s].buf), G.vb[s].buf = VK_NULL_HANDLE;
    VkBufferCreateInfo bi = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = need, .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT};
    VmaAllocationCreateInfo ai = {.usage = VMA_MEMORY_USAGE_AUTO,
                                  .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT};
    VmaAllocationInfo info;
    if (vmaCreateBuffer(c->vma, &bi, &ai, &G.vb[s].buf, &G.vb[s].mem, &info) != VK_SUCCESS || !info.pMappedData) {
        G.vb[s].buf = VK_NULL_HANDLE;
        LOG("[sora-camp] vertex buffer (%llu bytes) could not be made\n", (unsigned long long)need);
        return 0;
    }
    G.vb[s].ptr = info.pMappedData, G.vb[s].size = need;
    return 1;
}

// one show / hide line per change (render thread)
static void log_change(int shown, int n) {
    static int last = -1;
    static uint64_t since;
    uint64_t p = __atomic_load_n(&g_presents, __ATOMIC_RELAXED);
    if (shown == last) return;
    if (shown) LOG("[sora-camp] quads shown (%d quads, present %llu)\n", n, (unsigned long long)p);
    else if (last == 1) LOG("[sora-camp] quads hidden (present %llu, shown for %llu presents)\n", (unsigned long long)p,
                            (unsigned long long)(p - since));
    if (shown) since = p;
    last = shown;
}

typedef struct { int first, n, tex, solid, blend; } CBatch;
static CBatch g_bt[CQ_MAX];

VkImageView sora_camp_present_vk(VkCommandBuffer cb, unsigned slot, VkImage dst, VkImageView dst_view, VkFormat fmt,
                                 VkExtent2D ext, const int to[4], int hdr, VkImageView layer, VkImageLayout *last,
                                 VkPipelineStageFlags2 *stage, VkAccessFlags2 *write) {
    uint64_t t0 = plat_now_ns();
    G.calls++;
    dig();
    int n = 0, nmain = 0;
    float mxf[3] = {0, 0, 0};
    int menu_xf = sora_hud_menu_xform(mxf);   // (s320 abilcmd: read every present, it clears itself)
    if (__atomic_load_n(&g_fresh, __ATOMIC_RELAXED)) {   // (sora_camp_want of this present: the art is loaded)
        uint64_t now = __atomic_load_n(&g_presents, __ATOMIC_RELAXED);
        plat_mutex_lock(&g_lock);
        if (g_n > 0 && now - g_at <= (uint64_t)g_stale) n = g_n, memcpy(g_snap, g_in, sizeof g_snap[0] * (size_t)n);
        plat_mutex_unlock(&g_lock);
    }
    nmain = n;
    if (__atomic_load_n(&g_tfresh, __ATOMIC_RELAXED) && menu_xf) {   // (s320 abilcmd: the menu's text after the quads)
        uint64_t now = __atomic_load_n(&g_presents, __ATOMIC_RELAXED);
        plat_mutex_lock(&g_lock);
        if (g_tn > 0 && now - g_tat <= (uint64_t)g_stale && n + g_tn <= CQ_MAX) memcpy(g_snap + n, g_tin, sizeof g_snap[0] * (size_t)g_tn), n += g_tn;
        plat_mutex_unlock(&g_lock);
    }
    int rc_drawn = sora_hud_menu_rc_drawn();   // (s320 world: read every present, it clears itself)
    if (__atomic_load_n(&g_tfresh, __ATOMIC_RELAXED) && menu_xf && rc_drawn) {   // (the RC slot's name, after the menu's text)
        uint64_t now = __atomic_load_n(&g_presents, __ATOMIC_RELAXED);
        plat_mutex_lock(&g_lock);
        const int n0 = n;
        if (g_rn > 0 && now - g_rat <= (uint64_t)g_stale && n + g_rn <= CQ_MAX) memcpy(g_snap + n, g_rin, sizeof g_snap[0] * (size_t)g_rn), n += g_rn;
        plat_mutex_unlock(&g_lock);
        // (s321 e1, LoK rc_draw) the driver composes the name for a 4-row page: with fewer rows shown (sora_hud_menu_rows' mask,
        // a button pane) the slot sits 22 x (4 - rows) lower (rc_drawn = 1 + (4 - rows)), and so does its name
        const float dy = 22.0f * (float)(rc_drawn - 1);
        for (int i = n0; dy != 0 && i < n; i++) {
            g_snap[i].y += dy;
            for (int k = 0; k < 4; k++) g_snap[i].cy[k] += dy;
        }
    }
    const int nnote = n;   // (s323 screens) the notice's quads from here: plain camp-frame units, drawn last
    if (__atomic_load_n(&g_mfresh, __ATOMIC_RELAXED) && to[2] > 0 && to[3] > 0) {   // (s332 tminimap: the friends' minimap dots)
        // LoK sora_hud.c mm_draw: over TotK's minimap, under the notice and the name plates; plain camp units (built in picture
        // px, converted per axis: round on screen); runtime/sora_mm_tk.h
        uint64_t now = __atomic_load_n(&g_presents, __ATOMIC_RELAXED);
        struct SoraTkMapDot md[TMM_DOTS];
        plat_mutex_lock(&g_lock);
        int m = g_md_n > 0 && now - g_md_at <= (uint64_t)g_stale ? g_md_n : 0;
        if (m) memcpy(md, g_md_in, sizeof md[0] * (size_t)m);
        plat_mutex_unlock(&g_lock);
        TmmGeo geo = {0};
        int k = m ? tmm_quads(md, m, to, g_md_ppm, g_snap + n, CQ_MAX - n, &geo) : 0;
        static int said_dots, said_shape;
        if (k < 0 && !said_shape) said_shape = 1, LOG("[sora-camp] minimap dots: the picture %dx%d is not 16:9: none (TotK's minimap moves with the screen shape)\n", to[2], to[3]);
        if (k > 0) {
            n += k;
            if (!said_dots) said_dots = 1, LOG("[sora-camp] minimap dots shown (%d dots, %d quads; disc centre %.1f %.1f radius %.1f px, %.3f px/m; picture %d,%d %dx%d, sora_hud_minimap)\n",
                                               m, k, (double)geo.cx, (double)geo.cy, (double)geo.r, (double)geo.ppm, to[0], to[1], to[2], to[3]);
        }
    }
    const int ndots = n;   // (s332 tminimap) the notice after the dots
    if (__atomic_load_n(&g_nfresh, __ATOMIC_RELAXED)) {
        uint64_t now = __atomic_load_n(&g_presents, __ATOMIC_RELAXED);
        plat_mutex_lock(&g_lock);
        if (g_nn > 0 && now - g_nat <= (uint64_t)g_stale && n + g_nn <= CQ_MAX) memcpy(g_snap + n, g_nin, sizeof g_snap[0] * (size_t)g_nn), n += g_nn;
        plat_mutex_unlock(&g_lock);
        static int said;
        if (n > ndots && !said) said = 1, LOG("[sora-camp] notice shown (%d quads, sora_hud_notice)\n", n - ndots);
    }
    if (__atomic_load_n(&g_lfresh, __ATOMIC_RELAXED) && to[2] > 0 && to[3] > 0) {   // (s324 tcoop01: the friends' name plates)
        // LoK sora_hud.c label_draw + sora_hud_label.h hud_label_origin: the anchor's picture px -> the KH2 frame point the
        // quads (built around 0, 0) move to; the frame as below (s_y = picture h / 416, s_x = s_y * 416 / 384, x 256 at the centre)
        const float sy = (float)to[3] / 416.0f, sx = sy * 416.0f / 384.0f, cx = (float)to[0] + (float)to[2] * 0.5f, vy = (float)to[1];
        uint64_t now = __atomic_load_n(&g_presents, __ATOMIC_RELAXED);
        static struct SoraTkQuad lb[LB_MAX];
        for (int k = 0; k < LB_SLOTS; k++) {
            float w[3];
            plat_mutex_lock(&g_lock);
            int m = g_lb_n[k] > 0 && now - g_lb_at[k] <= (uint64_t)g_stale ? g_lb_n[k] : 0;
            if (m) memcpy(lb, g_lb_in[k], sizeof lb[0] * (size_t)m), memcpy(w, g_lb_w[k], sizeof w);
            plat_mutex_unlock(&g_lock);
            float px, py;
            if (!m || n + m > CQ_MAX || !sora_draw_project(w, to, &px, &py)) continue;   // (behind the camera / no camera: none)
            const float ox = 256.0f + (px - cx) / sx, oy = (py - vy) / sy;
            for (int i = 0; i < m; i++) {
                struct SoraTkQuad *d = &g_snap[n + i];
                *d = lb[i];
                d->x += ox, d->y += oy;
                for (int c = 0; c < 4; c++) d->cx[c] += ox, d->cy[c] += oy;
            }
            n += m;
            static int said;
            if (!said) said = 1, LOG("[sora-camp] name plate shown (slot %d, %d quads, sora_hud_label_slot)\n", k, m);
        }
    }
    if (!n || G.failed || !ext.width || !ext.height || to[2] <= 0 || to[3] <= 0 || (!hdr && !dst_view)) {
        __atomic_store_n(&g_shown, 0, __ATOMIC_RELAXED);
        log_change(0, 0);
        return layer;
    }
    if (!G.init) {
        G.init = 1;
        if (!gpu_init()) { G.failed = 1; LOG("[sora-camp] GPU setup failed: no camp layer\n"); return layer; }
    }
    if (!G.tex_up) {
        G.tex_up = 1;
        if (!tex_upload(cb)) { G.failed = 1; return layer; }
    }

    // the vertices: KH2's 512 x 416 frame on the picture (sora_hud.c camp_draw)
    const float W = (float)ext.width, H = (float)ext.height;
    const float sy = (float)to[3] / 416.0f, sx = sy * 416.0f / 384.0f, cx = (float)to[0] + (float)to[2] * 0.5f, vy = (float)to[1];
    int nb = 0, nv = 0;
    for (int i = 0; i < n; i++) {
        const struct SoraTkQuad *q = &g_snap[i];
        int solid = (q->flags & SORA_HUD_Q_SOLID) || q->tex == 2;
        if (!solid && q->tex != 0 && q->tex != 1 && q->tex != 3) continue;   // (LoK's tex 4, unknown ids: skipped)
        if (!solid && q->tex == 3 && !G.set[2]) continue;                      // (no itempic.bin: the picture is skipped)
        int tex = solid ? 0 : q->tex == 3 ? 2 : q->tex, blend = q->blend <= 2 ? q->blend : 0;
        if (!nb || g_bt[nb - 1].tex != tex || g_bt[nb - 1].solid != solid || g_bt[nb - 1].blend != blend)
            g_bt[nb].first = nv, g_bt[nb].n = 0, g_bt[nb].tex = tex, g_bt[nb].solid = solid, g_bt[nb].blend = blend, nb++;
        float iu, iv, lw, lh;
        if (tex == 2) lw = (float)g_ip_w, lh = (float)g_ip_h;            // (itempic: u / v in atlas texels)
        else lw = (float)g_cpimg[tex].lw, lh = (float)g_cpimg[tex].lh;    // (camp sheet / font: logical texels)
        iu = 1.0f / lw, iv = 1.0f / lh;
        float wl = 0, wr = 0, wt = 0, wb = 0;
        if (q->flags & SORA_HUD_Q_WRAP) {
            wl = q->wrap[0], wr = q->wrap[1], wt = q->wrap[2], wb = q->wrap[3];
            if (!(wr > wl) && !(wb > wt)) wl = 0, wr = lw, wt = 0, wb = lh;   // (no region: the whole texture)
        }
        float px[4], py[4], pu[4], pv[4];
        uint32_t pc[4];
        if (q->flags & SORA_HUD_Q_CORNERS) {
            for (int k = 0; k < 4; k++) px[k] = q->cx[k], py[k] = q->cy[k], pu[k] = q->cu[k], pv[k] = q->cv[k], pc[k] = q->ccol[k];
        } else {   // TL TR BL BR
            px[0] = px[2] = q->x, px[1] = px[3] = q->x + q->w, py[0] = py[1] = q->y, py[2] = py[3] = q->y + q->h;
            pu[0] = pu[2] = q->u0, pu[1] = pu[3] = q->u1, pv[0] = pv[1] = q->v0, pv[2] = pv[3] = q->v1;
            pc[0] = pc[1] = pc[2] = pc[3] = q->rgba;
        }
        CVtx c[4];
        for (int k = 0; k < 4; k++) {
            uint32_t col = pc[k];
            float X = cx + (px[k] - 256.0f) * sx, Y = vy + py[k] * sy;
            if (i >= nmain && i < nnote) X = mxf[0] + px[k] * mxf[2], Y = mxf[1] + py[k] * mxf[2];   // (s320 abilcmd: menu units; s323: not the notice)
            c[k] = (CVtx){X / W * 2 - 1, Y / H * 2 - 1, pu[k] * iu, pv[k] * iv,
                          (float)(col & 0xFF) / 128.0f, (float)(col >> 8 & 0xFF) / 128.0f, (float)(col >> 16 & 0xFF) / 128.0f,
                          (float)(col >> 24) / 128.0f, wl * iu, wr * iu, wt * iv, wb * iv};
        }
        // corners TL TR BL BR: (TL TR BL) (TR BR BL)
        g_vtx[nv++] = c[0], g_vtx[nv++] = c[1], g_vtx[nv++] = c[2];
        g_vtx[nv++] = c[1], g_vtx[nv++] = c[3], g_vtx[nv++] = c[2];
        g_bt[nb - 1].n += 6;
    }
    if (!nv) {
        __atomic_store_n(&g_shown, 0, __ATOMIC_RELAXED);
        return layer;
    }

    // the target: SDR = the swapchain image; HDR10 = Sora's layer when his pass holds it, else a fresh one cleared here
    VkImageView target = dst_view;
    int clear = 0, on_layer = 0;
    if (hdr) {
        target = layer;
        if (!target) target = vk_hdr_ui_target(cb, ext.width, ext.height), clear = 1;
        if (!target) return layer;
        on_layer = 1;
    }
    VkFormat tfmt = on_layer ? VK_FORMAT_R8G8B8A8_UNORM : fmt;
    VkPipeline *pipes = pipes_for(tfmt, on_layer);
    if (!pipes) return layer;
    unsigned s = slot % VB_SLOTS;
    VkDeviceSize bytes = (VkDeviceSize)nv * sizeof(CVtx);
    if (!vb_for(s, (VkDeviceSize)(6 * CQ_MAX) * sizeof(CVtx))) return layer;
    memcpy(G.vb[s].ptr, g_vtx, (size_t)bytes);
    vmaFlushAllocation(vk_ctx()->vma, G.vb[s].mem, 0, bytes);
    if (!on_layer && *last != VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL) {
        img_barrier(cb, dst, *last, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, *stage, *write,
                    VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                    VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
        *last = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        *stage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        *write = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    }

    VkRenderingAttachmentInfo ca = {.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, .imageView = target,
                                    .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                                    .loadOp = clear ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD,
                                    .storeOp = VK_ATTACHMENT_STORE_OP_STORE};
    VkRenderingInfo ri = {.sType = VK_STRUCTURE_TYPE_RENDERING_INFO, .renderArea = {{0, 0}, ext}, .layerCount = 1,
                          .colorAttachmentCount = 1, .pColorAttachments = &ca};
    vkCmdBeginRendering(cb, &ri);
    VkViewport vp = {0, 0, W, H, 0, 1};
    VkRect2D sc = {{to[0], to[1]}, {(uint32_t)to[2], (uint32_t)to[3]}};   // (never over the black bars)
    vkCmdSetViewport(cb, 0, 1, &vp);
    vkCmdSetScissor(cb, 0, 1, &sc);
    VkDeviceSize vo = 0;
    vkCmdBindVertexBuffers(cb, 0, 1, &G.vb[s].buf, &vo);
    const int srgb = !on_layer && (tfmt == VK_FORMAT_B8G8R8A8_SRGB || tfmt == VK_FORMAT_R8G8B8A8_SRGB ||
                                   tfmt == VK_FORMAT_A8B8G8R8_SRGB_PACK32);
    int last_tex = -1, last_blend = -1;
    for (int i = 0; i < nb; i++) {
        const CBatch *b = &g_bt[i];
        if (!b->n || !G.set[b->tex]) continue;
        if (b->blend != last_blend) vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[last_blend = b->blend]);
        if (b->tex != last_tex) {
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, G.layout, 0, 1, &G.set[b->tex], 0, NULL);
            last_tex = b->tex;
        }
        float pcs[4] = {(float)b->solid, srgb ? 1.0f : 0.0f, 0, 0};
        vkCmdPushConstants(cb, G.layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof pcs, pcs);
        vkCmdDraw(cb, (uint32_t)b->n, 1, (uint32_t)b->first, 0);
    }
    vkCmdEndRendering(cb);
    VkMemoryBarrier2 mb = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                           .srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                           .dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                           .dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT |
                                            VK_ACCESS_2_SHADER_SAMPLED_READ_BIT};
    VkDependencyInfo dep = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .memoryBarrierCount = 1, .pMemoryBarriers = &mb};
    vkCmdPipelineBarrier2(cb, &dep);

    __atomic_store_n(&g_shown, nmain > 0, __ATOMIC_RELAXED);
    if (nmain > 0) log_change(1, nmain);
    else log_change(0, 0);
    G.drawn++;
    G.rec_ns += plat_now_ns() - t0;
    if (G.drawn == 1 || (g_logall && G.drawn % 600 == 0))
        LOG("[sora-camp] drawn %llu (%s, format %d, %ux%u, picture %d,%d %dx%d%s): %d quads, %d batches, record %.3f ms\n",
            (unsigned long long)G.drawn, on_layer ? "HDR10 menu image" : "swapchain", (int)tfmt, ext.width, ext.height, to[0],
            to[1], to[2], to[3], clear ? ", layer cleared here" : "", n, nb, (double)G.rec_ns / (double)G.drawn / 1e6);
    return on_layer ? target : layer;
}
