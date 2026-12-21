// SPDX-License-Identifier: GPL-3.0-or-later
// NVIDIA Reflex 2 Frame Warp (DKB_REFLEX2 = 0|1, off by default) through NGX feature 15 (nvngx_latewarp.dll):
// reprojects the finished SDR frame right before display using the newest unconsumed mouse camera turn.
// Mutually exclusive with Reflex 1 (vk_reflex.c) and steps aside while frame generation (vk_framegen.c) is active.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cfg.h"
#include "dlssg_depth_spv.h"
#include "fg_hudless.h"
#include "fg_hudless_spv.h"
#include "host.h"
#include "input.h"
#include "nvn_api.h"
#include "platform/platform.h"
#include "reflex2_math.h"
#include "vk.h"

#if defined(_WIN32) || defined(__linux__)
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include "ngx_model.h"
#endif

#define SLOTS 8

typedef struct {
    VkImage img;
    VmaAllocation alloc;
    VkImageView view;
    uint32_t w, h;
    int fresh;
} R2Img;

typedef struct {
    VkDescriptorSetLayout dsl;
    VkPipelineLayout layout;
    VkPipeline pipe;
    int ok;
} R2Pipe;

static PlatMutex nl = PLAT_MUTEX_INIT;
static VkReflex2Inputs noted;       // replay/submit thread -> present_image
static VkReflex2Inputs cur_frame;   // present thread only, set around vk_present_blit

// Cross-thread state accessed via __atomic_* (present, replay, and UI/game threads).
static int r2_dead;             // 1 after a session-disabling failure
static int r2_dll_cached;       // 0 unknown, 1 found, -1 missing (probed once per run)
static int r2_dev_ready;        // 1 once create_device ran
static int r2_ngx_exts;         // 1 when the device was created with NGX extensions
static int r2_no_exts_logged;   // 1 once the restart notice was logged

static struct {
    int fg_logged;
    int fmt_logged;
    int ready;
    const VkNgxVk *ngx;
    VkNgxParam *params;
    VkNgxHandle *handle;
    uint32_t cw, ch;
    uint32_t frame_id;
    R2Img out, hudless, zero_mv, r32_depth;
    VkImageView src_view[SLOTS];
    VkSampler nearest, linear;
    PFN_vkCmdPushDescriptorSetKHR push;
    R2Pipe hudless_pipe, depth_pipe;
} R2;

#ifdef _WIN32
static int file_exists_w(const wchar_t *p) {
    DWORD a = GetFileAttributesW(p);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static int dir_exists_w(const wchar_t *p) {
    DWORD a = GetFileAttributesW(p);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

// Finds nvngx_latewarp.dll and writes its parent folder (for NGX CommonInfo.paths) if dir_out != NULL.
static int find_latewarp_win(wchar_t *dir_out, size_t dir_cap) {
    const char *custom = cfg_get("DKB_REFLEX2_PATH");
    if (custom && *custom) {
        wchar_t wcustom[MAX_PATH];
        int n = MultiByteToWideChar(CP_UTF8, 0, custom, -1, wcustom, MAX_PATH);
        if (n > 0) {
            if (file_exists_w(wcustom)) {
                if (dir_out && dir_cap) {
                    wcsncpy(dir_out, wcustom, dir_cap - 1);
                    dir_out[dir_cap - 1] = 0;
                    wchar_t *sep = wcsrchr(dir_out, L'\\');
                    wchar_t *fsep = wcsrchr(dir_out, L'/');
                    if (fsep && (!sep || fsep > sep)) sep = fsep;
                    if (sep) *sep = 0;
                    else dir_out[0] = 0;
                }
                return 1;
            }
            if (dir_exists_w(wcustom)) {
                wchar_t probe[MAX_PATH];
                if (snwprintf(probe, MAX_PATH, L"%ls\\nvngx_latewarp.dll", wcustom) > 0 && file_exists_w(probe)) {
                    if (dir_out && dir_cap) {
                        wcsncpy(dir_out, wcustom, dir_cap - 1);
                        dir_out[dir_cap - 1] = 0;
                    }
                    return 1;
                }
            }
        }
        return 0;
    }
    wchar_t exe[MAX_PATH];
    DWORD en = GetModuleFileNameW(NULL, exe, MAX_PATH);
    wchar_t *cut = en && en < MAX_PATH ? wcsrchr(exe, L'\\') : NULL;
    if (!cut) return 0;
    *cut = 0;
    wchar_t probe[MAX_PATH];
    if (snwprintf(probe, MAX_PATH, L"%ls\\nvngx_latewarp.dll", exe) > 0 && file_exists_w(probe)) {
        if (dir_out && dir_cap) {
            wcsncpy(dir_out, exe, dir_cap - 1);
            dir_out[dir_cap - 1] = 0;
        }
        return 1;
    }
    if (snwprintf(probe, MAX_PATH, L"%ls\\dlss\\nvngx_latewarp.dll", exe) > 0 && file_exists_w(probe)) {
        if (dir_out && dir_cap) {
            snwprintf(dir_out, dir_cap, L"%ls\\dlss", exe);
        }
        return 1;
    }
    return 0;
}
#endif

int vk_reflex2_dll_present(void) {
    int s = __atomic_load_n(&r2_dll_cached, __ATOMIC_RELAXED);
    if (s) return s > 0;
#ifdef _WIN32
    int ok = find_latewarp_win(NULL, 0);
#else
    char model[PLAT_PATH_MAX + 64];
    int ok = ngx_model_path("latewarp", model, sizeof model);
#endif
    __atomic_store_n(&r2_dll_cached, ok ? 1 : -1, __ATOMIC_RELAXED);
    return ok;
}

int vk_reflex2_available(void) {
    VkCtx *c = vk_ctx();
    return c && c->device && c->props.vendorID == 0x10de &&
           !__atomic_load_n(&r2_dead, __ATOMIC_RELAXED) && vk_reflex2_dll_present();
}

// Read once a frame: vk_reflex2_wanted runs at every draw via vk_scene_wanted, on the replay thread and helpers.
static int setting_on(void) {
    static uint64_t seen = ~0ull;
    static int on;
    uint64_t f = __atomic_load_n(&gfx_counters.frames, __ATOMIC_RELAXED);
    if (f != __atomic_load_n(&seen, __ATOMIC_RELAXED)) {
        __atomic_store_n(&on, cfg_bool("DKB_REFLEX2"), __ATOMIC_RELAXED);
        __atomic_store_n(&seen, f, __ATOMIC_RELAXED);
    }
    return __atomic_load_n(&on, __ATOMIC_RELAXED);
}

int vk_reflex2_wanted(void) {
    if (__atomic_load_n(&r2_dead, __ATOMIC_RELAXED) || !setting_on()) return 0;
    if (__atomic_load_n(&r2_dev_ready, __ATOMIC_ACQUIRE) &&
        !__atomic_load_n(&r2_ngx_exts, __ATOMIC_RELAXED)) {
        if (!__atomic_exchange_n(&r2_no_exts_logged, 1, __ATOMIC_RELAXED))
            rt_log("reflex2: NGX Vulkan extensions were not enabled at start; restart the game to turn Frame Warp on");
        return 0;
    }
    return 1;
}

void vk_reflex2_note_temporal(const VkTemporalIn *t, uint32_t w, uint32_t h) {
    plat_mutex_lock(&nl);
    memset(&noted, 0, sizeof noted);
    if (vk_reflex2_wanted() && t && t->temporal && t->depth && t->depth_image && w && h) {
        noted.valid = 1;
        noted.depth = t->depth;
        noted.depth_image = t->depth_image;
        noted.depth_format = t->depth_format;
        noted.depth_level = t->depth_level;
        noted.depth_layer = t->depth_layer;
        noted.render_w = w;
        noted.render_h = h;
        noted.mv = t->mv;
        noted.mv_image = t->mv_image;
        noted.mv_w = t->mv_image ? w : 0;
        noted.mv_h = t->mv_image ? h : 0;
        noted.jitter[0] = t->jx;
        noted.jitter[1] = t->jy;
        memcpy(noted.view, t->view, sizeof noted.view);
        memcpy(noted.proj, t->proj, sizeof noted.proj);
        float vp[16];
        for (int i = 0; i < 16; i++) vp[i] = (float)t->vp[i];
        vk_scale_from_vp(vp, noted.proj);   // the wide x scale at ultrawide (#759)
    }
    plat_mutex_unlock(&nl);
}

void vk_reflex2_note_picture(VkImage image, VkImageView view, uint32_t w, uint32_t h) {
    plat_mutex_lock(&nl);
    if (noted.valid && image && view && w && h) {
        noted.picture_image = image;
        noted.picture = view;
        noted.picture_w = w;
        noted.picture_h = h;
    }
    plat_mutex_unlock(&nl);
}

int vk_reflex2_take(VkReflex2Inputs *out) {
    if (!out) return 0;
    plat_mutex_lock(&nl);
    *out = noted;
    memset(&noted, 0, sizeof noted);
    plat_mutex_unlock(&nl);
    return out->valid;
}

void vk_reflex2_set_frame(const VkReflex2Inputs *in) {
    if (in) cur_frame = *in;
    else memset(&cur_frame, 0, sizeof cur_frame);
}

static void fail_off(const char *why) {
    if (!__atomic_exchange_n(&r2_dead, 1, __ATOMIC_RELAXED))
        rt_log("reflex2: %s; Frame Warp disabled for this session", why);
}

static void mem_barrier(VkCommandBuffer cb, VkPipelineStageFlags2 ss, VkAccessFlags2 sa,
                        VkPipelineStageFlags2 ds, VkAccessFlags2 da) {
    VkMemoryBarrier2 m = {.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
                          .srcStageMask = ss, .srcAccessMask = sa,
                          .dstStageMask = ds, .dstAccessMask = da};
    VkDependencyInfo d = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .memoryBarrierCount = 1, .pMemoryBarriers = &m};
    vkCmdPipelineBarrier2(cb, &d);
}

static void img_barrier(VkCommandBuffer cb, VkImage img, VkImageAspectFlags aspect, VkImageLayout from,
                        VkImageLayout to, VkPipelineStageFlags2 ss, VkAccessFlags2 sa,
                        VkPipelineStageFlags2 ds, VkAccessFlags2 da) {
    VkImageMemoryBarrier2 b = {.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
                               .srcStageMask = ss, .srcAccessMask = sa,
                               .dstStageMask = ds, .dstAccessMask = da,
                               .oldLayout = from, .newLayout = to,
                               .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                               .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
                               .image = img,
                               .subresourceRange = {aspect, 0, 1, 0, 1}};
    VkDependencyInfo d = {.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO, .imageMemoryBarrierCount = 1,
                          .pImageMemoryBarriers = &b};
    vkCmdPipelineBarrier2(cb, &d);
}

static void free_img(VkCtx *c, R2Img *im, int now) {
    if (now) {
        if (im->view) vkDestroyImageView(c->device, im->view, NULL);
        if (im->img) vmaDestroyImage(c->vma, im->img, im->alloc);
    } else {
        if (im->view) vk_defer_view(im->view);
        if (im->img) vk_defer_image(im->img, im->alloc);
    }
    memset(im, 0, sizeof *im);
}

static int ensure_img(VkCtx *c, R2Img *im, uint32_t w, uint32_t h, VkFormat fmt, VkImageUsageFlags usage) {
    if (im->img && im->w == w && im->h == h) return 1;
    free_img(c, im, 0);
    VkImageCreateInfo ii = {.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
                            .imageType = VK_IMAGE_TYPE_2D,
                            .format = fmt,
                            .extent = {w, h, 1},
                            .mipLevels = 1,
                            .arrayLayers = 1,
                            .samples = VK_SAMPLE_COUNT_1_BIT,
                            .tiling = VK_IMAGE_TILING_OPTIMAL,
                            .usage = usage};
    VmaAllocationCreateInfo ai = {.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE};
    if (vmaCreateImage(c->vma, &ii, &ai, &im->img, &im->alloc, NULL) != VK_SUCCESS) {
        im->img = VK_NULL_HANDLE;
        return 0;
    }
    VkImageViewCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                                .image = im->img,
                                .viewType = VK_IMAGE_VIEW_TYPE_2D,
                                .format = fmt,
                                .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    if (vkCreateImageView(c->device, &vi, NULL, &im->view) != VK_SUCCESS) {
        im->view = VK_NULL_HANDLE;
        free_img(c, im, 1);
        return 0;
    }
    im->w = w;
    im->h = h;
    im->fresh = 1;
    return 1;
}

static int make_compute_pipe(VkCtx *c, R2Pipe *p, const uint32_t *spv, size_t spv_bytes,
                             int n_samplers, uint32_t push_bytes) {
    if (p->ok) return p->ok > 0;
    VkDescriptorSetLayoutBinding b[3] = {0};
    int nb = n_samplers + 1;
    for (int i = 0; i < n_samplers; i++) {
        b[i] = (VkDescriptorSetLayoutBinding){.binding = (uint32_t)i,
                                              .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                                              .descriptorCount = 1,
                                              .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT};
    }
    b[n_samplers] = (VkDescriptorSetLayoutBinding){.binding = (uint32_t)n_samplers,
                                                   .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
                                                   .descriptorCount = 1,
                                                   .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT};
    VkDescriptorSetLayoutCreateInfo dci = {.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
                                           .flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR,
                                           .bindingCount = (uint32_t)nb,
                                           .pBindings = b};
    VkPushConstantRange pr = {VK_SHADER_STAGE_COMPUTE_BIT, 0, push_bytes};
    VkPipelineLayoutCreateInfo li = {.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
                                     .setLayoutCount = 1,
                                     .pSetLayouts = &p->dsl,
                                     .pushConstantRangeCount = push_bytes ? 1u : 0u,
                                     .pPushConstantRanges = push_bytes ? &pr : NULL};
    VkShaderModuleCreateInfo mi = {.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
                                   .codeSize = spv_bytes,
                                   .pCode = spv};
    VkShaderModule m = VK_NULL_HANDLE;
    if (!R2.push || vkCreateDescriptorSetLayout(c->device, &dci, NULL, &p->dsl) != VK_SUCCESS ||
        vkCreatePipelineLayout(c->device, &li, NULL, &p->layout) != VK_SUCCESS ||
        vkCreateShaderModule(c->device, &mi, NULL, &m) != VK_SUCCESS) {
        p->ok = -1;
        return 0;
    }
    VkComputePipelineCreateInfo ci = {.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
                                      .stage = {.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                                                .stage = VK_SHADER_STAGE_COMPUTE_BIT,
                                                .module = m,
                                                .pName = "main"},
                                      .layout = p->layout};
    VkResult r = vkCreateComputePipelines(c->device, VK_NULL_HANDLE, 1, &ci, NULL, &p->pipe);
    vkDestroyShaderModule(c->device, m, NULL);
    p->ok = r == VK_SUCCESS ? 1 : -1;
    return p->ok > 0;
}

static void free_pipe(VkCtx *c, R2Pipe *p) {
    if (p->pipe) vkDestroyPipeline(c->device, p->pipe, NULL);
    if (p->layout) vkDestroyPipelineLayout(c->device, p->layout, NULL);
    if (p->dsl) vkDestroyDescriptorSetLayout(c->device, p->dsl, NULL);
    memset(p, 0, sizeof *p);
}

static int ensure_samplers(VkCtx *c) {
    if (!R2.push) R2.push = (PFN_vkCmdPushDescriptorSetKHR)vkGetDeviceProcAddr(c->device, "vkCmdPushDescriptorSetKHR");
    if (!R2.push) return 0;
    if (!R2.nearest) {
        VkSamplerCreateInfo si = {.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
                                  .magFilter = VK_FILTER_NEAREST,
                                  .minFilter = VK_FILTER_NEAREST,
                                  .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
                                  .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                                  .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                                  .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE};
        if (vkCreateSampler(c->device, &si, NULL, &R2.nearest) != VK_SUCCESS) return 0;
    }
    if (!R2.linear) {
        VkSamplerCreateInfo si = {.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
                                  .magFilter = VK_FILTER_LINEAR,
                                  .minFilter = VK_FILTER_LINEAR,
                                  .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
                                  .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                                  .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                                  .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE};
        if (vkCreateSampler(c->device, &si, NULL, &R2.linear) != VK_SUCCESS) return 0;
    }
    return 1;
}

static int ensure_ngx_ready(void) {
    if (R2.ready) return 1;
    if (__atomic_load_n(&r2_dead, __ATOMIC_RELAXED)) return 0;
    VkCtx *c = vk_ctx();
    if (!c || !c->device) return 0;
    if (c->props.vendorID != 0x10de) {
        fail_off("the Vulkan device is not an NVIDIA GPU");
        return 0;
    }
    const wchar_t *extra_dir = NULL;
#ifdef _WIN32
    wchar_t dir_buf[MAX_PATH];
    if (!find_latewarp_win(dir_buf, MAX_PATH)) {
        fail_off("nvngx_latewarp.dll was not found next to dkb.exe, in dlss\\, or at reflex2_path");
        return 0;
    }
    extra_dir = dir_buf;
#else
    char model[PLAT_PATH_MAX + 64];
    if (!ngx_model_path("latewarp", model, sizeof model)) {
        fail_off("libnvidia-ngx-latewarp.so.* was not found next to dkb");
        return 0;
    }
#endif
    const VkNgxVk *ngx = NULL;
    const char *why = NULL;
    if (!vk_ngx_vk_ensure(extra_dir, &ngx, &why)) {
        fail_off(why ? why : "NGX initialisation failed");
        return 0;
    }
    vk_ngx_lock();
    VkNgxParam *caps = NULL;
    VkNgxResult rc = ngx->caps(&caps);
    int avail = !VK_NGX_FAILED(rc) && caps ? vk_ngx_get_i(caps, "Latewarp.Available") : 0;
    unsigned init_res = !VK_NGX_FAILED(rc) && caps ? (unsigned)vk_ngx_get_i(caps, "Latewarp.FeatureInitResult") : 0;
    if (caps && ngx->destroy) ngx->destroy(caps);
    if (!avail) {
        vk_ngx_unlock();
        char msg[160];
        snprintf(msg, sizeof msg, "Latewarp.Available is 0 (FeatureInitResult=%#x)", init_res);
        fail_off(msg);
        return 0;
    }
    VkNgxResult ra = ngx->alloc(&R2.params);
    if (VK_NGX_FAILED(ra) || !R2.params) {
        R2.params = NULL;
        vk_ngx_unlock();
        char msg[96];
        snprintf(msg, sizeof msg, "NGX gave no parameter block (%#x)", ra);
        fail_off(msg);
        return 0;
    }
    vk_ngx_unlock();
    R2.ngx = ngx;
    R2.ready = 1;
    rt_log("reflex2: NGX feature %d (nvngx_latewarp.dll) ready", REFLEX2_NGX_FEATURE_LATEWARP);
    return 1;
}

static void release_feature_idle(VkCtx *c) {
    if (!R2.handle && !R2.out.img && !R2.hudless.img && !R2.zero_mv.img && !R2.r32_depth.img) return;
    vk_queue_lock();
    vkDeviceWaitIdle(c->device);
    vk_queue_unlock();
    if (R2.handle && R2.ngx) {
        vk_ngx_lock();
        R2.ngx->release(R2.handle);
        vk_ngx_unlock();
        R2.handle = NULL;
    }
    free_img(c, &R2.out, 1);
    free_img(c, &R2.hudless, 1);
    free_img(c, &R2.zero_mv, 1);
    free_img(c, &R2.r32_depth, 1);
    R2.cw = R2.ch = 0;
}

static void set_subrect(VkNgxParam *p, const char *bx, const char *by, const char *bw, const char *bh,
                        int x, int y, int w, int h) {
    vk_ngx_set_i(p, bx, x);
    vk_ngx_set_i(p, by, y);
    vk_ngx_set_i(p, bw, w);
    vk_ngx_set_i(p, bh, h);
}

static void put_f32_mat(const double src[16], float dst[16]) {
    for (int i = 0; i < 16; i++) dst[i] = (float)src[i];
}

VkImage vk_reflex2_record(VkCommandBuffer cb, unsigned slot, VkImage src, VkFormat fmt, int w, int h, const int crop[4]) {
    if (!vk_reflex2_wanted()) return VK_NULL_HANDLE;
    if (vk_fg_mode()) {
        if (!R2.fg_logged) {
            R2.fg_logged = 1;
            rt_log("reflex2: stepping aside while frame generation is active");
        }
        return VK_NULL_HANDLE;
    }
    R2.fg_logged = 0;
    if (!cur_frame.valid || !cur_frame.depth || !cur_frame.depth_image || !cur_frame.render_w || !cur_frame.render_h)
        return VK_NULL_HANDLE;
    if (!crop || crop[2] <= 0 || crop[3] <= 0) return VK_NULL_HANDLE;
    if (fmt != VK_FORMAT_R8G8B8A8_UNORM && fmt != VK_FORMAT_B8G8R8A8_UNORM) {
        if (!R2.fmt_logged) {
            R2.fmt_logged = 1;
            rt_log("reflex2: unsupported window format %d; showing unwarped frame", (int)fmt);
        }
        return VK_NULL_HANDLE;
    }
    if (!ensure_ngx_ready()) return VK_NULL_HANDLE;

    double prev_w2v_d[16], prev_v2c_d[16], target_w2v_d[16];
    if (!reflex2_convert_camera(cur_frame.view, cur_frame.proj, prev_w2v_d, prev_v2c_d)) return VK_NULL_HANDLE;
    memcpy(target_w2v_d, prev_w2v_d, sizeof target_w2v_d);
    if (cur_frame.look_ok) {
        double now_deg[2] = {0.0, 0.0};
        if (input_mouse_cumulative(now_deg)) {
            double dyaw_rad = 0.0, dpitch_rad = 0.0;
            reflex2_look_delta_rad(cur_frame.look_deg, now_deg, cur_frame.invert, &dyaw_rad, &dpitch_rad);
            reflex2_apply_look_delta(prev_w2v_d, dyaw_rad, dpitch_rad, target_w2v_d);
        }
    }

    VkCtx *c = vk_ctx();
    uint32_t cw = (uint32_t)crop[2], ch = (uint32_t)crop[3];
    uint32_t rw = cur_frame.render_w, rh = cur_frame.render_h;
    if (R2.handle && (R2.cw != cw || R2.ch != ch)) release_feature_idle(c);

    if (!ensure_img(c, &R2.out, cw, ch, VK_FORMAT_R8G8B8A8_UNORM,
                    VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT |
                        VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)) {
        fail_off("output image allocation failed");
        return VK_NULL_HANDLE;
    }

    int use_hudless = fg_hudless_wanted(cur_frame.picture != VK_NULL_HANDLE, crop[0], crop[1], (int)cw, (int)ch,
                                        w, h, cur_frame.picture_w, cur_frame.picture_h);
    if (use_hudless) {
        if (!ensure_samplers(c) ||
            !make_compute_pipe(c, &R2.hudless_pipe, fg_hudless_spv, sizeof fg_hudless_spv, 2, 64) ||
            !ensure_img(c, &R2.hudless, cw, ch, VK_FORMAT_R8G8B8A8_UNORM,
                        VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT))
            use_hudless = 0;
    }

    int convert_depth = cur_frame.depth_format != VK_FORMAT_D32_SFLOAT;
    if (convert_depth) {
        if (!ensure_samplers(c) ||
            !make_compute_pipe(c, &R2.depth_pipe, dlssg_depth_spv, sizeof dlssg_depth_spv, 1, 8) ||
            !ensure_img(c, &R2.r32_depth, rw, rh, VK_FORMAT_R32_SFLOAT,
                        VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)) {
            fail_off("depth conversion pass unavailable");
            return VK_NULL_HANDLE;
        }
    }

    int have_mv = cur_frame.mv && cur_frame.mv_image && cur_frame.mv_w && cur_frame.mv_h;
    if (!have_mv) {
        if (!ensure_img(c, &R2.zero_mv, rw, rh, VK_FORMAT_R16G16_SFLOAT,
                        VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)) {
            fail_off("zero motion-vector image allocation failed");
            return VK_NULL_HANDLE;
        }
    }

    slot %= SLOTS;
    if (R2.src_view[slot]) vkDestroyImageView(c->device, R2.src_view[slot], NULL);
    VkImageViewCreateInfo vi = {.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                                .image = src,
                                .viewType = VK_IMAGE_VIEW_TYPE_2D,
                                .format = fmt,
                                .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    if (vkCreateImageView(c->device, &vi, NULL, &R2.src_view[slot]) != VK_SUCCESS) {
        R2.src_view[slot] = VK_NULL_HANDLE;
        return VK_NULL_HANDLE;
    }

    // The shared depth, motion-vector and pre-HUD images are held safe across frames because vk_backend.c submit_sync
    // calls vk_present_drain() before submitting the next guest frame (while present_main keeps busy raised until this
    // command buffer is submitted behind earlier work on gfx_queue). Make all earlier replay writes visible here.
    const VkPipelineStageFlags2 ALL = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, CS = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    mem_barrier(cb, ALL, VK_ACCESS_2_MEMORY_WRITE_BIT, ALL, VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT);

    if (use_hudless) {
        img_barrier(cb, R2.hudless.img, VK_IMAGE_ASPECT_COLOR_BIT,
                    R2.hudless.fresh ? VK_IMAGE_LAYOUT_UNDEFINED : VK_IMAGE_LAYOUT_GENERAL,
                    VK_IMAGE_LAYOUT_GENERAL, ALL, 0, CS, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
        R2.hudless.fresh = 0;
        VkDescriptorImageInfo in[2] = {{R2.linear, cur_frame.picture, VK_IMAGE_LAYOUT_GENERAL},
                                       {R2.nearest, R2.src_view[slot], VK_IMAGE_LAYOUT_GENERAL}};
        VkDescriptorImageInfo out_i = {VK_NULL_HANDLE, R2.hudless.view, VK_IMAGE_LAYOUT_GENERAL};
        VkWriteDescriptorSet wr[3] = {
            {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstBinding = 0, .descriptorCount = 1,
             .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &in[0]},
            {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstBinding = 1, .descriptorCount = 1,
             .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &in[1]},
            {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstBinding = 2, .descriptorCount = 1,
             .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .pImageInfo = &out_i}};
        struct { float tol; int32_t pq; float pad[2]; float row[3][4]; } hp = {fg_hudless_tol(0), 0, {0, 0}, {{0}}};
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, R2.hudless_pipe.pipe);
        R2.push(cb, VK_PIPELINE_BIND_POINT_COMPUTE, R2.hudless_pipe.layout, 0, 3, wr);
        vkCmdPushConstants(cb, R2.hudless_pipe.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof hp, &hp);
        vkCmdDispatch(cb, (cw + 7) / 8, (ch + 7) / 8, 1);
        img_barrier(cb, R2.hudless.img, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL,
                    CS, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, ALL, VK_ACCESS_2_SHADER_READ_BIT);
    }

    if (convert_depth) {
        img_barrier(cb, R2.r32_depth.img, VK_IMAGE_ASPECT_COLOR_BIT,
                    R2.r32_depth.fresh ? VK_IMAGE_LAYOUT_UNDEFINED : VK_IMAGE_LAYOUT_GENERAL,
                    VK_IMAGE_LAYOUT_GENERAL, ALL, 0, CS, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
        R2.r32_depth.fresh = 0;
        VkDescriptorImageInfo zi = {R2.nearest, cur_frame.depth, VK_IMAGE_LAYOUT_GENERAL};
        VkDescriptorImageInfo zo = {VK_NULL_HANDLE, R2.r32_depth.view, VK_IMAGE_LAYOUT_GENERAL};
        VkWriteDescriptorSet wr[2] = {
            {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstBinding = 0, .descriptorCount = 1,
             .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .pImageInfo = &zi},
            {.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, .dstBinding = 1, .descriptorCount = 1,
             .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, .pImageInfo = &zo}};
        uint32_t sz[2] = {rw, rh};
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, R2.depth_pipe.pipe);
        R2.push(cb, VK_PIPELINE_BIND_POINT_COMPUTE, R2.depth_pipe.layout, 0, 2, wr);
        vkCmdPushConstants(cb, R2.depth_pipe.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof sz, sz);
        vkCmdDispatch(cb, (rw + 7) / 8, (rh + 7) / 8, 1);
        img_barrier(cb, R2.r32_depth.img, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL,
                    CS, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, ALL, VK_ACCESS_2_SHADER_READ_BIT);
    }

    if (!have_mv && R2.zero_mv.fresh) {
        img_barrier(cb, R2.zero_mv.img, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, ALL, 0,
                    VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        VkClearColorValue zero = {{0}};
        VkImageSubresourceRange rg = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vkCmdClearColorImage(cb, R2.zero_mv.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &zero, 1, &rg);
        img_barrier(cb, R2.zero_mv.img, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                    ALL, VK_ACCESS_2_SHADER_READ_BIT);
        R2.zero_mv.fresh = 0;
    }

    img_barrier(cb, R2.out.img, VK_IMAGE_ASPECT_COLOR_BIT,
                R2.out.fresh ? VK_IMAGE_LAYOUT_UNDEFINED : VK_IMAGE_LAYOUT_GENERAL,
                VK_IMAGE_LAYOUT_GENERAL, ALL, 0, ALL, VK_ACCESS_2_MEMORY_WRITE_BIT | VK_ACCESS_2_MEMORY_READ_BIT);
    R2.out.fresh = 0;

    vk_ngx_lock();
    if (!R2.handle) {
        vk_ngx_set_i(R2.params, REFLEX2_PARAM_CREATE_WIDTH, (int)cw);
        vk_ngx_set_i(R2.params, REFLEX2_PARAM_CREATE_HEIGHT, (int)ch);
        vk_ngx_set_u(R2.params, REFLEX2_PARAM_CREATION_NODE_MASK, 1);
        vk_ngx_set_u(R2.params, REFLEX2_PARAM_VISIBILITY_NODE_MASK, 1);
        VkNgxResult rc = R2.ngx->create(c->device, cb, REFLEX2_NGX_FEATURE_LATEWARP, R2.params, &R2.handle);
        if (VK_NGX_FAILED(rc) || !R2.handle) {
            R2.handle = NULL;
            vk_ngx_unlock();
            char msg[96];
            snprintf(msg, sizeof msg, "CreateFeature1(%d) failed (%#x)", REFLEX2_NGX_FEATURE_LATEWARP, rc);
            fail_off(msg);
            return VK_NULL_HANDLE;
        }
        R2.cw = cw;
        R2.ch = ch;
        rt_log("reflex2: created Frame Warp feature %ux%u", cw, ch);
    }

    VkImageSubresourceRange crg = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    VkImageSubresourceRange drg = {convert_depth ? VK_IMAGE_ASPECT_COLOR_BIT : VK_IMAGE_ASPECT_DEPTH_BIT,
                                   convert_depth ? 0 : cur_frame.depth_level, 1,
                                   convert_depth ? 0 : cur_frame.depth_layer, 1};
    VkNgxResource r_out = {R2.out.view, R2.out.img, crg, VK_FORMAT_R8G8B8A8_UNORM, cw, ch, 0, 1};
    VkNgxResource r_hud = use_hudless
                              ? (VkNgxResource){R2.hudless.view, R2.hudless.img, crg, VK_FORMAT_R8G8B8A8_UNORM, cw, ch, 0, 0}
                              : (VkNgxResource){R2.src_view[slot], src, crg, fmt, (uint32_t)w, (uint32_t)h, 0, 0};
    VkNgxResource r_bb = {R2.src_view[slot], src, crg, fmt, (uint32_t)w, (uint32_t)h, 0, 0};
    VkNgxResource r_dep = convert_depth
                              ? (VkNgxResource){R2.r32_depth.view, R2.r32_depth.img, drg, VK_FORMAT_R32_SFLOAT, rw, rh, 0, 0}
                              : (VkNgxResource){cur_frame.depth, cur_frame.depth_image, drg, cur_frame.depth_format, rw, rh, 0, 0};
    VkNgxResource r_mv = have_mv
                             ? (VkNgxResource){cur_frame.mv, cur_frame.mv_image, crg, VK_FORMAT_R16G16_SFLOAT,
                                               cur_frame.mv_w, cur_frame.mv_h, 0, 0}
                             : (VkNgxResource){R2.zero_mv.view, R2.zero_mv.img, crg, VK_FORMAT_R16G16_SFLOAT, rw, rh, 0, 0};

    float prev_w2v[16], prev_v2c[16], target_w2v[16], target_v2c[16];
    put_f32_mat(prev_w2v_d, prev_w2v);
    put_f32_mat(prev_v2c_d, prev_v2c);
    put_f32_mat(target_w2v_d, target_w2v);
    put_f32_mat(prev_v2c_d, target_v2c);

    VkNgxParam *p = R2.params;
    vk_ngx_set_ptr(p, REFLEX2_PARAM_OUTPUT, &r_out);
    vk_ngx_set_ptr(p, REFLEX2_PARAM_HUDLESS, &r_hud);
    vk_ngx_set_ptr(p, REFLEX2_PARAM_DEPTH, &r_dep);
    vk_ngx_set_ptr(p, REFLEX2_PARAM_MOTION_VECTORS, &r_mv);
    vk_ngx_set_ptr(p, REFLEX2_PARAM_BACKBUFFER, use_hudless ? &r_bb : NULL);
    vk_ngx_set_ptr(p, REFLEX2_PARAM_UI_ALPHA, NULL);
    vk_ngx_set_ptr(p, REFLEX2_PARAM_NO_WARP_MASK, NULL);
    vk_ngx_set_ptr(p, REFLEX2_PARAM_MATRIX_BUFFER, NULL);

    set_subrect(p, REFLEX2_PARAM_OUTPUT_BASE_X, REFLEX2_PARAM_OUTPUT_BASE_Y,
                REFLEX2_PARAM_OUTPUT_WIDTH, REFLEX2_PARAM_OUTPUT_HEIGHT, 0, 0, (int)cw, (int)ch);
    set_subrect(p, REFLEX2_PARAM_HUDLESS_BASE_X, REFLEX2_PARAM_HUDLESS_BASE_Y,
                REFLEX2_PARAM_HUDLESS_WIDTH, REFLEX2_PARAM_HUDLESS_HEIGHT,
                use_hudless ? 0 : crop[0], use_hudless ? 0 : crop[1], (int)cw, (int)ch);
    set_subrect(p, REFLEX2_PARAM_DEPTH_BASE_X, REFLEX2_PARAM_DEPTH_BASE_Y,
                REFLEX2_PARAM_DEPTH_WIDTH, REFLEX2_PARAM_DEPTH_HEIGHT, 0, 0, (int)rw, (int)rh);
    set_subrect(p, REFLEX2_PARAM_MV_BASE_X, REFLEX2_PARAM_MV_BASE_Y,
                REFLEX2_PARAM_MV_WIDTH, REFLEX2_PARAM_MV_HEIGHT,
                0, 0, (int)(have_mv ? cur_frame.mv_w : rw), (int)(have_mv ? cur_frame.mv_h : rh));
    set_subrect(p, REFLEX2_PARAM_BB_BASE_X, REFLEX2_PARAM_BB_BASE_Y,
                REFLEX2_PARAM_BB_WIDTH, REFLEX2_PARAM_BB_HEIGHT,
                use_hudless ? crop[0] : 0, use_hudless ? crop[1] : 0,
                use_hudless ? (int)cw : 0, use_hudless ? (int)ch : 0);
    set_subrect(p, REFLEX2_PARAM_UI_BASE_X, REFLEX2_PARAM_UI_BASE_Y,
                REFLEX2_PARAM_UI_WIDTH, REFLEX2_PARAM_UI_HEIGHT, 0, 0, 0, 0);
    set_subrect(p, REFLEX2_PARAM_NOWARP_BASE_X, REFLEX2_PARAM_NOWARP_BASE_Y,
                REFLEX2_PARAM_NOWARP_WIDTH, REFLEX2_PARAM_NOWARP_HEIGHT, 0, 0, 0, 0);

    vk_ngx_set_ptr(p, REFLEX2_PARAM_PREV_W2V, prev_w2v);
    vk_ngx_set_ptr(p, REFLEX2_PARAM_PREV_V2C, prev_v2c);
    vk_ngx_set_ptr(p, REFLEX2_PARAM_W2V, target_w2v);
    vk_ngx_set_ptr(p, REFLEX2_PARAM_V2C, target_v2c);

    vk_ngx_set_f(p, REFLEX2_PARAM_JITTER_X, cur_frame.jitter[0]);
    vk_ngx_set_f(p, REFLEX2_PARAM_JITTER_Y, cur_frame.jitter[1]);
    vk_ngx_set_i(p, REFLEX2_PARAM_DEPTH_INVERTED, 0);
    vk_ngx_set_i(p, REFLEX2_PARAM_IS_RENDERED, 0);
    vk_ngx_set_u(p, REFLEX2_PARAM_EVAL_FLAGS, 0);
    vk_ngx_set_u(p, REFLEX2_PARAM_FRAME_ID, ++R2.frame_id);
    vk_ngx_set_u(p, REFLEX2_PARAM_PREMULTIPLY_UI, 0);

    VkNgxResult re = R2.ngx->eval(cb, R2.handle, p, NULL);
    vk_ngx_unlock();

    if (VK_NGX_FAILED(re)) {
        static int eval_err_logged;
        if (!eval_err_logged) {
            eval_err_logged = 1;
            rt_log("reflex2: EvaluateFeature failed (%#x); showing unwarped frame", re);
        }
        return VK_NULL_HANDLE;
    }

    static int eval_ok_logged;
    if (!eval_ok_logged) {
        eval_ok_logged = 1;
        rt_log("reflex2: Frame Warp active (%ux%u, depth %ux%u%s)", cw, ch, rw, rh, use_hudless ? ", hudless" : "");
    }

    // Publish R2.out.img writes for vk_color_record / vk_fsr_record / blit and ensure the next replay submission's
    // writes to the shared temporal depth, motion and picture images wait for ngx->eval's reads on gfx_queue.
    mem_barrier(cb, ALL, VK_ACCESS_2_MEMORY_WRITE_BIT | VK_ACCESS_2_MEMORY_READ_BIT,
                ALL, VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT);
    return R2.out.img;
}

void vk_reflex2_device_created(int ngx_exts) {
    plat_mutex_lock(&nl);
    memset(&noted, 0, sizeof noted);
    plat_mutex_unlock(&nl);
    memset(&cur_frame, 0, sizeof cur_frame);
    memset(&R2, 0, sizeof R2);
    __atomic_store_n(&r2_dead, 0, __ATOMIC_RELAXED);
    __atomic_store_n(&r2_no_exts_logged, 0, __ATOMIC_RELAXED);
    __atomic_store_n(&r2_ngx_exts, ngx_exts != 0, __ATOMIC_RELAXED);
    __atomic_store_n(&r2_dev_ready, 1, __ATOMIC_RELEASE);
}

void vk_reflex2_release(void) {
    VkCtx *c = vk_ctx();
    if (c && c->device) {
        for (int i = 0; i < SLOTS; i++)
            if (R2.src_view[i]) vkDestroyImageView(c->device, R2.src_view[i], NULL), R2.src_view[i] = VK_NULL_HANDLE;
        release_feature_idle(c);
        free_pipe(c, &R2.hudless_pipe);
        free_pipe(c, &R2.depth_pipe);
        if (R2.nearest) vkDestroySampler(c->device, R2.nearest, NULL);
        if (R2.linear) vkDestroySampler(c->device, R2.linear, NULL);
    }
    if (R2.params && R2.ngx && R2.ngx->destroy) {
        vk_ngx_lock();
        R2.ngx->destroy(R2.params);
        vk_ngx_unlock();
    }
    plat_mutex_lock(&nl);
    memset(&noted, 0, sizeof noted);
    plat_mutex_unlock(&nl);
    memset(&cur_frame, 0, sizeof cur_frame);
    memset(&R2, 0, sizeof R2);
    __atomic_store_n(&r2_dev_ready, 0, __ATOMIC_RELEASE);
    __atomic_store_n(&r2_ngx_exts, 0, __ATOMIC_RELAXED);
    __atomic_store_n(&r2_dead, 0, __ATOMIC_RELAXED);
    __atomic_store_n(&r2_no_exts_logged, 0, __ATOMIC_RELAXED);
    __atomic_store_n(&r2_dll_cached, 0, __ATOMIC_RELAXED);
}

#else

int vk_reflex2_dll_present(void) { return 0; }
int vk_reflex2_available(void) { return 0; }
int vk_reflex2_wanted(void) { return 0; }
void vk_reflex2_note_temporal(const VkTemporalIn *t, uint32_t w, uint32_t h) { (void)t, (void)w, (void)h; }
void vk_reflex2_note_picture(VkImage image, VkImageView view, uint32_t w, uint32_t h) {
    (void)image, (void)view, (void)w, (void)h;
}
int vk_reflex2_take(VkReflex2Inputs *out) { if (out) memset(out, 0, sizeof *out); return 0; }
void vk_reflex2_set_frame(const VkReflex2Inputs *in) { (void)in; }
VkImage vk_reflex2_record(VkCommandBuffer cb, unsigned slot, VkImage src, VkFormat fmt, int w, int h, const int crop[4]) {
    (void)cb, (void)slot, (void)src, (void)fmt, (void)w, (void)h, (void)crop;
    return VK_NULL_HANDLE;
}
void vk_reflex2_device_created(int ngx_exts) { (void)ngx_exts; }
void vk_reflex2_release(void) {}

#endif
