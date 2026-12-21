// NVIDIA Reflex through VK_NV_low_latency2, without NVIDIA's Streamline (DKB_REFLEX = 0 off, 1 on, 2 on + boost; off by
// default): the driver paces the game's frames so that the CPU starts one as late as it can and the frame waits less
// in the queue, for less delay from input to the screen. A C rewrite of Hookshot's gpu/vk/vk_reflex.cpp and
// vk_reflex.h (https://git.notrexed.dev/Hookshot/Hookshot @ fab8cb37641714bd839ae83c2a7bc582bedc4d70,
// GPL-3.0-or-later).
//
// While the setting is on, the swapchain is made with latency mode on (VkSwapchainLatencyCreateInfoNV) and its sleep
// mode is set from the setting; turning the setting on or off makes the swapchain again at the next present
// (vk_reflex_swapchain_stale, vk_present.c present_image). Off is the game as without Reflex: no latency mode, no
// markers, no sleep, no present ids. The device's extensions are enabled whenever it has them (vk_device.c), so the
// setting needs no restart: enabled alone they do nothing.
//
// Each frame gives the driver markers with the present's id: SIMULATION_START and INPUT_SAMPLE once the sleep returns,
// SIMULATION_END and RENDERSUBMIT_START when the game presents (vk_backend.c vk_be_present), RENDERSUBMIT_END when the
// frame's blit is submitted (vk_present.c present_image), PRESENT_START right before vkQueuePresentKHR and PRESENT_END
// after it (vk_present.c flip_locked). The sleep after the game's present waits until the driver wants the next frame
// to start; with the sleep mode off it returns at once.
//
// The game thread and the present thread are not the same: the frame's id is taken at the game's present
// (vk_reflex_present_begins) and travels with the present job, as the Anti-Lag index does, to the markers and the
// present on the present thread. A present id is given only if it is above the last one presented. A sleep is skipped
// after two in a row with no present between (a minimised window), so it never costs 100 ms a frame for nothing.
// What the markers stand for is approximate: under asynchronous replay (DKB_REPLAY_ASYNC) the present is up to a frame
// behind the game's simulation.
//
// With frame generation on, presents come from the display thread: Reflex is not used then (Hookshot does the same).
#include <stdlib.h>
#include <string.h>

#include "cfg.h"
#include "host.h"
#include "vk.h"
#include "platform/platform.h"

#ifdef VK_NV_low_latency2

static struct {
    int tried, ready;
    PFN_vkSetLatencySleepModeNV set_mode;
    PFN_vkLatencySleepNV sleep;
    PFN_vkSetLatencyMarkerNV marker;
    VkSemaphore wake;                // timeline: the sleep's end
    uint64_t wake_value;
    int waiters;                     // threads in vkWaitSemaphores on wake (vk_reflex_release waits for them)
    VkSwapchainLatencyCreateInfoNV latency_info;   // chained into the swapchain being made
    VkPresentIdKHR pid;              // chained into the present
    uint64_t pid_value;              // what pid points at: only the present thread touches it, under the present lock
    VkSwapchainKHR swapchain;
    uint64_t generation;             // a sleep may finish after its swapchain was replaced
    int latency_next;                // the swapchain being made has latency mode on
    int latency;                     // the current one has
    int mode;                        // as set on the swapchain, -1 none
    int frame_marked;                // this frame's start markers were given: its other markers count
    int unsent;                      // sleeps since the last present went out
    uint64_t slept, skipped;         // sleeps run and sleeps skipped (logged every 1800 frames)
    int fg_logged;
    uint64_t id;                     // the id of the frame being made (the game thread's)
    uint64_t last_presented;         // the last id given to a present
} R;
static PlatMutex rl = PLAT_MUTEX_INIT;

static VkDevice device_now(void) {
    VkCtx *c = vk_ctx();
    return c ? c->device : VK_NULL_HANDLE;
}

// With rl held: the functions and the semaphore, once the device has the extensions and the feature.
static int ready(void) {
    if (R.tried) return R.ready;
    VkCtx *c = vk_ctx();
    if (!c || !c->device) return 0;   // asked before the device: not decided yet
    R.tried = 1;
    if (!c->has_low_latency2) return 0;
    R.set_mode = (PFN_vkSetLatencySleepModeNV)vkGetDeviceProcAddr(c->device, "vkSetLatencySleepModeNV");
    R.sleep = (PFN_vkLatencySleepNV)vkGetDeviceProcAddr(c->device, "vkLatencySleepNV");
    R.marker = (PFN_vkSetLatencyMarkerNV)vkGetDeviceProcAddr(c->device, "vkSetLatencyMarkerNV");
    VkSemaphoreTypeCreateInfo tc = {.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO,
                                    .semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE};
    VkSemaphoreCreateInfo sc = {.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, .pNext = &tc};
    R.ready = R.set_mode && R.sleep && R.marker && vkCreateSemaphore(c->device, &sc, NULL, &R.wake) == VK_SUCCESS;
    R.id = 1;
    rt_log("vk: NVIDIA Reflex: %s", R.ready ? "available (VK_NV_low_latency2)" : "its functions are missing: off");
    return R.ready;
}

// The setting, 0 to 2. Reflex 2 supersedes Reflex 1 when both are set.
static int wanted_mode(void) {
    int v = cfg_int("DKB_REFLEX");
    v = v < 0 ? 0 : v > 2 ? 2 : v;
    if (v && vk_reflex2_wanted()) {
        static int excl_logged;
        if (!excl_logged) {
            excl_logged = 1;
            rt_log("vk: NVIDIA Reflex 1 off while Reflex 2 Frame Warp is enabled (mutually exclusive)");
        }
        return 0;
    }
    return v;
}

// With rl held: the setting on, the extension and its feature, a swapchain made with latency mode, and no frame
// generation (its own display thread presents).
static int on(void) {
    if (!ready() || !R.swapchain || !R.latency || !wanted_mode()) return 0;
    if (vk_fg_mode()) {
        if (!R.fg_logged) rt_log("vk: NVIDIA Reflex: not used with frame generation");
        R.fg_logged = 1;
        return 0;
    }
    R.fg_logged = 0;
    return 1;
}

// With rl held and on().
static void mark(VkLatencyMarkerNV m, uint64_t id) {
    VkSetLatencyMarkerInfoNV i = {.sType = VK_STRUCTURE_TYPE_SET_LATENCY_MARKER_INFO_NV, .presentID = id, .marker = m};
    R.marker(device_now(), R.swapchain, &i);
}

// With rl held and on(): the setting's sleep mode on the swapchain, when it changed.
static void apply_mode(void) {
    int want = wanted_mode();
    if (want == R.mode) return;
    VkLatencySleepModeInfoNV m = {.sType = VK_STRUCTURE_TYPE_LATENCY_SLEEP_MODE_INFO_NV,
                                  .lowLatencyMode = want >= 1, .lowLatencyBoost = want == 2, .minimumIntervalUs = 0};
    VkResult r = R.set_mode(device_now(), R.swapchain, &m);
    rt_log("vk: NVIDIA Reflex: %s%s", want == 0 ? "off" : want == 1 ? "on" : "on + boost",
           r == VK_SUCCESS ? "" : " (the driver refused the sleep mode)");
    R.mode = want;
}

int vk_reflex_available(void) {
    plat_mutex_lock(&rl);
    int r = ready();
    plat_mutex_unlock(&rl);
    return r;
}

void vk_reflex_swapchain_info(VkSwapchainCreateInfoKHR *ci) {
    plat_mutex_lock(&rl);
    R.latency_next = ready() && wanted_mode() > 0;
    if (R.latency_next) {   // Off: the swapchain as without Reflex
        R.latency_info = (VkSwapchainLatencyCreateInfoNV){.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_LATENCY_CREATE_INFO_NV,
                                                          .pNext = ci->pNext, .latencyModeEnable = VK_TRUE};
        ci->pNext = &R.latency_info;
    }
    plat_mutex_unlock(&rl);
}

int vk_reflex_swapchain_stale(void) {
    plat_mutex_lock(&rl);
    int s = R.ready && R.swapchain && R.latency != (wanted_mode() > 0);
    plat_mutex_unlock(&rl);
    return s;
}

void vk_reflex_swapchain_created(VkSwapchainKHR sc) {
    plat_mutex_lock(&rl);
    if (R.ready) {
        int was = R.latency;
        R.generation++;
        R.swapchain = sc, R.mode = -1, R.frame_marked = 0, R.unsent = 0, R.latency = R.latency_next;
        if (R.latency) apply_mode();
        else if (was) rt_log("vk: NVIDIA Reflex: off");
    }
    plat_mutex_unlock(&rl);
}

void vk_reflex_swapchain_destroyed(void) {
    plat_mutex_lock(&rl);
    R.generation++;
    R.swapchain = VK_NULL_HANDLE, R.latency = 0, R.frame_marked = 0, R.mode = -1;
    plat_mutex_unlock(&rl);
}

uint64_t vk_reflex_present_begins(void) {
    uint64_t id = 0;
    plat_mutex_lock(&rl);
    if (on() && R.frame_marked) {
        id = R.id;
        mark(VK_LATENCY_MARKER_SIMULATION_END_NV, id);
        mark(VK_LATENCY_MARKER_RENDERSUBMIT_START_NV, id);
    }
    plat_mutex_unlock(&rl);
    return id;
}

void vk_reflex_submit_ends(uint64_t id) {
    if (!id) return;
    plat_mutex_lock(&rl);
    if (on()) mark(VK_LATENCY_MARKER_RENDERSUBMIT_END_NV, id);
    plat_mutex_unlock(&rl);
}

const void *vk_reflex_present_id(const void *next, uint64_t id) {
    const void *r = next;
    plat_mutex_lock(&rl);
    if (id && on() && id > R.last_presented) {
        mark(VK_LATENCY_MARKER_PRESENT_START_NV, id);
        R.last_presented = id;
        R.pid_value = id;   // a copy: the game thread moves R.id on while the present reads this
        R.pid = (VkPresentIdKHR){.sType = VK_STRUCTURE_TYPE_PRESENT_ID_KHR, .pNext = next, .swapchainCount = 1,
                                 .pPresentIds = &R.pid_value};
        r = &R.pid;
    }
    plat_mutex_unlock(&rl);
    return r;
}

void vk_reflex_presented(uint64_t id) {
    plat_mutex_lock(&rl);
    R.unsent = 0;
    if (id && on()) mark(VK_LATENCY_MARKER_PRESENT_END_NV, id);
    plat_mutex_unlock(&rl);
}

void vk_reflex_sleep(void) {
    uint64_t generation, value;
    VkDevice dev = device_now();
    VkSemaphore wake;
    plat_mutex_lock(&rl);
    if (!on()) {
        plat_mutex_unlock(&rl);
        return;
    }
    generation = R.generation;
    apply_mode();   // the setting may have changed
    if (R.frame_marked) R.id++;   // the frame is over: the next one gets a new id
    // The present thread flips a frame later than the game sleeps after it, so one sleep without a flip is normal; two
    // in a row mean nothing goes out (a minimised window): nothing to pace, and no 100 ms wait for it.
    if (R.unsent >= 2) {
        R.skipped++;
        plat_mutex_unlock(&rl);
        return;
    }
    R.unsent++;
    R.frame_marked = 0;
    if (++R.slept % 1800 == 0)
        rt_log("vk: NVIDIA Reflex: %llu sleeps run, %llu skipped", (unsigned long long)R.slept, (unsigned long long)R.skipped);
    wake = R.wake;
    VkLatencySleepInfoNV s = {.sType = VK_STRUCTURE_TYPE_LATENCY_SLEEP_INFO_NV, .signalSemaphore = wake,
                              .value = ++R.wake_value};
    value = s.value;
    VkResult r = R.sleep(dev, R.swapchain, &s);
    if (r == VK_SUCCESS) R.waiters++;
    plat_mutex_unlock(&rl);
    if (r != VK_SUCCESS) return;
    // The wait is outside the lock, so the present thread's markers are not held up for its length. 100 ms at most: a
    // driver that never wakes it does not stop the game.
    VkSemaphoreWaitInfo w = {.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO, .semaphoreCount = 1, .pSemaphores = &wake,
                             .pValues = &value};
    vkWaitSemaphores(dev, &w, 100000000ull);
    plat_mutex_lock(&rl);
    R.waiters--;
    if (on() && generation == R.generation && value == R.wake_value) {
        mark(VK_LATENCY_MARKER_SIMULATION_START_NV, R.id);
        mark(VK_LATENCY_MARKER_INPUT_SAMPLE_NV, R.id);
        R.frame_marked = 1;
    }
    plat_mutex_unlock(&rl);
}

// A device made: the state of the one before is dropped, so the extension and its feature are found anew (ready).
void vk_reflex_device_created(void) {
    plat_mutex_lock(&rl);
    memset(&R, 0, sizeof R);
    plat_mutex_unlock(&rl);
}

// Before the device goes (vk_device.c destroy_all, after the present side is released): the semaphore belongs to that
// device. Off from here (tried stays set, so nothing makes a semaphore on the dying device), and the semaphore goes
// once no thread waits on it: a wait is bounded to 100 ms.
void vk_reflex_release(void) {
    plat_mutex_lock(&rl);
    VkDevice dev = device_now();
    R.ready = 0, R.tried = 1;
    int n = 0;
    while (R.waiters && n++ < 200) {
        plat_mutex_unlock(&rl);
        plat_sleep_ms(1);
        plat_mutex_lock(&rl);
    }
    if (R.wake && dev && !R.waiters) vkDestroySemaphore(dev, R.wake, NULL);
    R.wake = VK_NULL_HANDLE;
    plat_mutex_unlock(&rl);
}

#else   // Vulkan headers older than VK_NV_low_latency2: never available

int vk_reflex_available(void) { return 0; }
void vk_reflex_swapchain_info(VkSwapchainCreateInfoKHR *ci) { (void)ci; }
int vk_reflex_swapchain_stale(void) { return 0; }
void vk_reflex_swapchain_created(VkSwapchainKHR sc) { (void)sc; }
void vk_reflex_swapchain_destroyed(void) {}
uint64_t vk_reflex_present_begins(void) { return 0; }
void vk_reflex_submit_ends(uint64_t id) { (void)id; }
const void *vk_reflex_present_id(const void *next, uint64_t id) { (void)id; return next; }
void vk_reflex_presented(uint64_t id) { (void)id; }
void vk_reflex_sleep(void) {}
void vk_reflex_device_created(void) {}
void vk_reflex_release(void) {}

#endif
