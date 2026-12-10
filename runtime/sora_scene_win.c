// Sora in TotK, milestone-1 step 7: TotK's 3D-scene depth for Sora's draw pass (runtime/sora_draw_win.c), so walls,
// rocks and Zelda hide him where they stand in front of him.
//
// The replay half (the submitting thread, vk_exec.c vk_exec_pass_begin, sequential replay only). It follows the frame
// the way vk_dlaa.c vk_dlaa_plan does (its measured notes: "where DLAA runs in TotK's frame"), with nothing armed for
// DLSS: the G-buffer is a pass with three or more colour targets and a D32F depth at least DLAA_SCENE_MIN_W wide (the
// scene depth, the widest of the frame); the bloom chain's first pass (one scene-colour target, level 0, no depth, at
// most a quarter of the scene's width and of its shape) comes after every pass that writes that depth, so the scene
// depth is copied there into an image of ours (same format, depth aspect, level 0) that the present samples. The scene
// camera's projection comes from the scene draws' constant bank c4 (0x940 bytes: rows 0-10 view, view-projection,
// projection, as vk_dlaa.c note_camera and vk_fg.cpp vk_fg_camera read it), noted at a pass with the scene depth; with
// the NVN depth mode and the pass's depth range it turns a depth value into the distance along the view axis.
//
// The chunked replay (TOTK_REPLAY_WORKERS > 0) is not followed: no copy, Sora is drawn without the scene depth.
//   TOTK_SORA_SCENE_DEPTH=0   no copy (the present draws Sora over everything, as step 4)
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "cfg.h"
#include "host.h"
#include "nvn_api.h"
#include "platform/platform.h"
#include "vk.h"
#include "vk_dlaa.h"
#include "vk_exec.h"
#include "sora_draw.h"

#define LOG(...) rt_logf(__VA_ARGS__)
#define CAM_BLOCK 0x940u    // the scene camera's c4 bank size (vk_dlaa.c note_camera)
#define GRAVE_COPIES 64u    // an image replaced at a size change is freed this many copies later (presents done with it)

static struct {
    int on;                       // -1 not read yet
    // this frame (replay thread)
    int gbuf;                     // a G-buffer pass was seen since the last copy
    uint64_t gbuf_frame;          // (rev2 N1) gfx_counters.frames when it was noted
    VkExecTarget z;               // its depth (the widest of the frame)
    uint64_t cam_addr;            // the c4 block noted at a pass with that depth (0: none yet)
    float dr[2];                  // that pass's depth range
    // ours
    VkImage img;
    VmaAllocation mem;
    VkImageView view;
    VkFormat fmt;
    uint32_t iw, ih;              // the image's size (the scene's may be smaller)
    int fresh;                    // the image is new: its first barrier comes from UNDEFINED
    struct { VkImage img; VmaAllocation mem; VkImageView view; uint64_t at; } grave[4];
    uint64_t copies, skipped_cam;
    float lin[4];                 // distance along the view axis t = (lin0 + lin1 d) / (lin2 + lin3 d), d the depth value
    int lin_ok;
    float near_m, far_m;
    int inverted;
    // published to the present (under lock)
    PlatMutex lock;
    SoraScene pub;
} S = {.on = -1, .lock = PLAT_MUTEX_INIT};

static int scene_color(VkFormat f) { return f == VK_FORMAT_B10G11R11_UFLOAT_PACK32 || f == VK_FORMAT_R16G16B16A16_SFLOAT; }

// vk_dlaa.c bloom_start, with the scene's own size instead of resolution.c's: one scene-colour target at level 0, no
// depth, at most a quarter of the scene's width, its shape within 5 %
static int bloom_start(const VkExec *ex, uint32_t sw, uint32_t sh) {
    const VkExecTarget *c = &ex->color[0];
    if (!ex->pass_w || !ex->pass_h || ex->pass_w * 4 > sw || !c->image || !scene_color(c->format) || c->level ||
        ex->depth.image)
        return 0;
    uint64_t a = (uint64_t)ex->pass_w * sh, b = (uint64_t)ex->pass_h * sw;
    return a * 20 >= b * 19 && b * 20 >= a * 19;
}

// The projection rows 9 (z) and 10 (w) of the c4 block (row-major, vk_fg.cpp vk_fg_camera), the NVN depth mode and the
// depth range: t along the view axis for a depth value d. z_ndc = a d + b; z_ndc = (-pz2 t + pz3) / (-pw2 t + pw3).
static void lin_from(const float *rows) {
    const float *pz = rows + 9 * 4, *pw = rows + 10 * 4;
    int mw = nvn_depth_minus_w();
    double r = (double)S.dr[1] - (double)S.dr[0];
    if (fabs(r) < 1e-9) { S.lin_ok = 0; return; }
    double a = mw ? 2.0 / r : 1.0 / r, b = mw ? -2.0 * S.dr[0] / r - 1.0 : -(double)S.dr[0] / r;
    double A = pz[3] - b * pw[3], B = -a * pw[3], C = pz[2] - b * pw[2], D = -a * pw[2];
    float lin[4] = {(float)A, (float)B, (float)C, (float)D};
    // the planes: t at depth dr0 and dr1, and which end is near
    double t0 = fabs(C + D * S.dr[0]) > 1e-12 ? (A + B * S.dr[0]) / (C + D * S.dr[0]) : 1e30;
    double t1 = fabs(C + D * S.dr[1]) > 1e-12 ? (A + B * S.dr[1]) / (C + D * S.dr[1]) : 1e30;
    int inv = t0 > t1 || t0 < 0;
    double tn = inv ? t1 : t0, tf = inv ? t0 : t1;
    if (!(tn > 0 && tn < 100)) { S.lin_ok = 0; return; }
    if (!S.lin_ok || inv != S.inverted || fabs(tn - S.near_m) > 1e-4 * tn || memcmp(lin, S.lin, sizeof lin)) {
        if (!S.lin_ok || inv != S.inverted || fabs(tn - S.near_m) > 1e-3 * tn)
            LOG("[sora-scene] scene camera: near %.4g m, far %s%.6g m, depth %s (NVN depth mode %s, range %g..%g); "
                "t = (%g + %g d) / (%g + %g d); scene depth %ux%u format %d\n", tn, tf > 1e7 || tf < 0 ? "infinite, " : "",
                tf, inv ? "inverted (1 near)" : "standard (0 near)", mw ? "-w..w" : "0..w", S.dr[0], S.dr[1], A, B, C, D,
                S.z.width, S.z.height, (int)S.z.format);
        memcpy(S.lin, lin, sizeof lin);
        S.lin_ok = 1, S.inverted = inv, S.near_m = (float)tn, S.far_m = (float)tf;
    }
}

static int image_for(const VkExecTarget *z) {
    if (S.img && S.fmt == z->format && S.iw >= z->width && S.ih >= z->height) return 1;
    VkCtx *c = vk_ctx();
    if (S.img) {   // still sampled by presents in flight: freed GRAVE_COPIES copies later
        int k = 0;
        for (; k < 4 && S.grave[k].img; k++) {}
        if (k == 4) {
            vk_queue_lock();
            vkDeviceWaitIdle(c->device);
            vk_queue_unlock();
            k = 0;
            vkDestroyImageView(c->device, S.grave[0].view, NULL);
            vmaDestroyImage(c->vma, S.grave[0].img, S.grave[0].mem);
        }
        S.grave[k].img = S.img, S.grave[k].mem = S.mem, S.grave[k].view = S.view, S.grave[k].at = S.copies;
        S.img = VK_NULL_HANDLE, S.view = VK_NULL_HANDLE;
    }
    uint32_t w = z->width > S.iw ? z->width : S.iw, h = z->height > S.ih ? z->height : S.ih;
    if (S.fmt != z->format) w = z->width, h = z->height;
    VkImageCreateInfo ic = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, .imageType = VK_IMAGE_TYPE_2D, .format = z->format,
                            .extent = {w, h, 1}, .mipLevels = 1, .arrayLayers = 1, .samples = VK_SAMPLE_COUNT_1_BIT,
                            .tiling = VK_IMAGE_TILING_OPTIMAL,
                            .usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT};
    VmaAllocationCreateInfo ai = {.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
    if (vmaCreateImage(c->vma, &ic, &ai, &S.img, &S.mem, NULL) != VK_SUCCESS) {
        S.img = VK_NULL_HANDLE;
        LOG("[sora-scene] the depth copy (%ux%u, format %d) could not be created: no scene depth\n", w, h, (int)z->format);
        S.on = 0;
        return 0;
    }
    VkImageViewCreateInfo vc = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, .image = S.img, .viewType = VK_IMAGE_VIEW_TYPE_2D,
                                .format = z->format, .subresourceRange = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1}};
    if (vkCreateImageView(c->device, &vc, NULL, &S.view) != VK_SUCCESS) {
        vmaDestroyImage(c->vma, S.img, S.mem), S.img = VK_NULL_HANDLE;
        S.on = 0;
        return 0;
    }
    S.fmt = z->format, S.iw = w, S.ih = h, S.fresh = 1;
    LOG("[sora-scene] depth copy image %ux%u format %d (scene depth %ux%u, level %u layer %u)\n", w, h, (int)z->format,
        z->width, z->height, z->level, z->base_layer);
    return 1;
}

static void copy_depth(VkExec *ex) {
    const VkExecTarget *z = &S.z;
    if (!image_for(z)) return;
    VkCtx *c = vk_ctx();
    for (int k = 0; k < 4; k++)
        if (S.grave[k].img && S.copies - S.grave[k].at > GRAVE_COPIES) {
            vkDestroyImageView(c->device, S.grave[k].view, NULL);
            vmaDestroyImage(c->vma, S.grave[k].img, S.grave[k].mem);
            memset(&S.grave[k], 0, sizeof S.grave[k]);
        }
    vk_exec_barrier(ex);   // what drew the scene is done; feedback-layout targets back in GENERAL (vk_dlaa.c fg_motion)
    VkCommandBuffer cb = ex->cb;
    VkImageMemoryBarrier2 ib = {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                                .srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, .srcAccessMask = 0,   // (WAR: the presents' reads)
                                .dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT, .dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
                                .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, .newLayout = VK_IMAGE_LAYOUT_GENERAL,
                                .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED, .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                                .image = S.img, .subresourceRange = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1}};
    VkDependencyInfo d = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &ib};
    vkCmdPipelineBarrier2(cb, &d);
    VkImageCopy rg = {.srcSubresource = {VK_IMAGE_ASPECT_DEPTH_BIT, z->level, z->base_layer, 1},
                      .dstSubresource = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 0, 1}, .extent = {z->width, z->height, 1}};
    vkCmdCopyImage(cb, z->image, VK_IMAGE_LAYOUT_GENERAL, S.img, VK_IMAGE_LAYOUT_GENERAL, 1, &rg);
    VkMemoryBarrier2 mb = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, .srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
                           .srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT, .dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                           .dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT};
    VkDependencyInfo d2 = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .memoryBarrierCount = 1, .pMemoryBarriers = &mb};
    vkCmdPipelineBarrier2(cb, &d2);
    ex->recorded += 3;   // (the pass's own barrier follows: barrier_at != recorded)
    S.fresh = 0;
    S.copies++;
    // the projection as the submission's snapshot holds it, else guest memory as it is now (the planes rarely change)
    const float *rows = NULL;
    if (S.cam_addr) {
        rows = (const float *)vk_usnap_bytes(S.cam_addr, 11 * 16);
        if (!rows && mem_guest_readable(S.cam_addr, 11 * 16)) rows = (const float *)(uintptr_t)S.cam_addr;
    }
    if (rows) lin_from(rows);
    else S.skipped_cam++;
    plat_mutex_lock(&S.lock);
    S.pub.view = S.view, S.pub.w = z->width, S.pub.h = z->height;
    memcpy(S.pub.lin, S.lin, sizeof S.pub.lin);
    S.pub.lin_ok = S.lin_ok;
    S.pub.frame = __atomic_load_n(&gfx_counters.frames, __ATOMIC_RELAXED);
    S.pub.copies = S.copies;
    S.pub.ns = plat_now_ns();   // (s333 tselfie3) camera pictures: the copy of the last pose (sora_scene_depth_ok)
    plat_mutex_unlock(&S.lock);
    if (S.copies == 1 || S.copies % 3000 == 0)
        LOG("[sora-scene] copy %llu: scene depth %ux%u (format %d, level %u, layer %u) at the bloom pass %ux%u; camera block "
            "%s (%llu copies without)\n", (unsigned long long)S.copies, z->width, z->height, (int)z->format, z->level,
            z->base_layer, ex->pass_w, ex->pass_h, rows ? "read" : "NOT found", (unsigned long long)S.skipped_cam);
}

void sora_scene_pass(VkExec *ex) {
    if (S.on < 0) {
        const char *e = cfg_get("TOTK_SORA_SCENE_DEPTH");
        S.on = !(e && *e && !atoi(e));
        LOG("[sora-scene] scene depth for Sora: %s\n", S.on ? "on (TOTK_SORA_SCENE_DEPTH=0 turns it off)" : "off");
    }
    if (!S.on || ex->chunked || !sora_draw_scene_wanted()) return;
    // (rev2 N1) a G-buffer noted in an earlier frame whose bloom pass never came (a render-scale change, a frame without
    // bloom): forgotten, so a later bloom pass never copies from that frame's depth image (which may be gone by then).
    // One frame of slack: the present's counter and the replay are on different threads.
    uint64_t fnow = __atomic_load_n(&gfx_counters.frames, __ATOMIC_RELAXED);
    if (S.gbuf && fnow - S.gbuf_frame > 1) S.gbuf = 0, S.cam_addr = 0, memset(&S.z, 0, sizeof S.z);
    const VkExecTarget *z = &ex->depth;
    // the G-buffer: three or more colour targets with a D32F depth; the widest since the last copy is the scene's
    if (ex->pass_ncolor >= 3 && z->image && z->format == VK_FORMAT_D32_SFLOAT && z->width >= DLAA_SCENE_MIN_W &&
        !z->is3d && z->samples <= 1 && (!S.gbuf || z->width >= S.z.width)) {
        if (!S.gbuf || z->image != S.z.image) S.cam_addr = 0;
        S.z = *z, S.gbuf = 1, S.gbuf_frame = fnow;
    }
    // the scene camera: c4 of a draw with the scene depth (the pass begins at its first draw, its bindings are set)
    if (S.gbuf && z->image == S.z.image) {
        const p_bind_buf *b = &ex->ubo[0][1];
        if (b->size == CAM_BLOCK && b->addr) S.cam_addr = b->addr, S.dr[0] = ex->depth_range[0], S.dr[1] = ex->depth_range[1];
    }
    if (S.gbuf && bloom_start(ex, S.z.width, S.z.height)) {
        copy_depth(ex);
        S.gbuf = 0;
    }
}

int sora_scene_get(SoraScene *out) {
    if (S.on <= 0) return 0;
    plat_mutex_lock(&S.lock);
    *out = S.pub;
    plat_mutex_unlock(&S.lock);
    return out->view != VK_NULL_HANDLE;
}
