// Transfers of the Vulkan op-stream replay: buffer and texture copies, texture
// clears, event signals, counter reports and conditional rendering. vk_exec.c calls vk_exec_op_xfer for these ops.
//
// Buffers are guest memory: vk_mem_resolve maps an address to the VkBuffer behind its pool, textures are the vk_texture.c images
// (linear texel layout, GENERAL layout; block-linear storage is only converted when a mirrored texture is uploaded). So a
// copy is one Vulkan transfer command and the pitch of a buffer side comes from the payload (OP_COPY_STRIDE or the
// tight row). Every copy ends the open pass and starts with a full barrier. Destinations: an image is marked
// GPU-written at record time; a CPU-visible buffer range is reported to vk_gpu_written once the GPU is done (write
// watch does not see GPU writes, textures stored there re-upload).
//
// Events and counters are CPU-visible side effects. Their values go into guest memory on the completion thread through
// vk_completion_add, in submit order, as gfx_null.c does: event WRITE / ADD, counter {0, timestamp} for every type but
// samples passed. A timestamp report puts 0 in the counter word: TOTK gates its clears on two such words being unequal.
//
// Samples passed (NVN_COUNTER_TYPE_SAMPLES_PASSED) is a running count on the queue: RESET_COUNTER zeroes it, every
// draw after it adds the samples that passed the depth and stencil tests, REPORT_COUNTER writes the running value.
// TOTK resets and reports it 3 to 8 times a frame in the field and its CPU reads the results back (f_70010c3298); a 0
// there culls what the query tested. The replay counts with Vulkan occlusion queries ("occlusion counts" below).
//
// Conditional rendering is a CPU-side skip, not VK_EXT_conditional_rendering: the extension compares one 32-bit word
// with zero, NVN compares the counter words at addr and addr + 16. The condition is evaluated when the op is recorded
// from guest memory; a counter reported by an earlier submission that is not done yet counts as 0 if it is a timestamp,
// as unknown if it is samples passed. An unknown count renders: the report usually sits in the command buffer being
// recorded, so its value cannot be waited for, and the word in memory still holds an older query's count. Rendering
// costs at most the work the condition would have saved (MacNativeGames nvn_mtl.m decides the same); in the field
// TOTK conditions only on timestamp reports. The condition sets VkExec.render_disabled, which vk_exec.c honours for
// clears and vk_exec_draw.c for draws and dispatches. A condition that cannot be read (address outside every pool)
// renders.
// Copies and CLEAR_TEX are not conditional (as in MacNativeGames, nvn_mtl.m).
//
// The copy semantics (region and layer arithmetic, row and image strides, whole-level clears, copy / blit / resolve
// choice) follow MacNativeGames games/totk/third_party/d2r_gfx/gfx/nvn/nvn_mtl.m:10080-10368, 10618-10642, 1700-1725
// (https://github.com/ly05010419/MacNativeGames @ b75be8cfa704df3701e86130c8ced268e79d6b11, MIT, Copyright (c) 2026
// jhaizhou) and LAS Recomp runtime/nvn/vulkan/exec.c:3045-3235 (https://github.com/peiikai/LASRecomp @
// da35b83a9611d046a9a681aae668d7085954d37f, MIT, Copyright (c) 2026 Peiikai).
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "nvn_api.h"
#include "nvn_tex.h"
#include "platform/platform.h"
#include "tex.h"
#include "vk.h"
#include "vk_exec.h"

enum { W_FORMAT, W_REGION, W_BUFFER, W_OVERLAP, W_COPY, W_CLEAR, W_QUERY, W_COUNT };

static void warn_once(int key, const char *fmt, ...) {
    static volatile int32_t seen[W_COUNT];
    if (__atomic_exchange_n(&seen[key], 1, __ATOMIC_RELAXED)) return;
    char msg[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    rt_log("vk: %s (logged once)", msg);
}

static uint32_t max1(uint32_t v) { return v ? v : 1; }

// ---- completion callbacks (completion thread)

typedef struct { uint64_t addr, size; } Range;

static void guest_written_cb(void *arg) {
    Range *r = arg;
    vk_gpu_written(r->addr, r->size);
    free(r);
}

// The GPU wrote [addr, addr+size) of CPU-visible memory: tell the texture cache once the fence is reached.
static void note_gpu_write(VkExec *ex, uint64_t addr, uint64_t size) {
    vk_usnap_drop(addr, size);
    if (nvn_gpu_only(addr)) return;
    Range *r = malloc(sizeof *r);
    if (!r) rt_fatal("vk: out of memory");
    *r = (Range){addr, size};
    vk_mem_gpu_pending(addr, size);
    vk_completion_add(ex->fence, guest_written_cb, r);
}

typedef struct { volatile uint32_t *val; uint32_t mode, value; } EventWrite;

static void event_cb(void *arg) {
    EventWrite *e = arg;
    if (e->mode == NVN_EVENT_SIGNAL_MODE_ADD) __atomic_fetch_add(e->val, e->value, __ATOMIC_RELEASE);
    else __atomic_store_n(e->val, e->value, __ATOMIC_RELEASE);
    free(e);
}

// NVNcounterData = {counter, timestamp}; timestamps are guest counter ticks (the base of GetSystemTick, rt_tick_hz).
static void write_counter_at(uint64_t addr, uint64_t counter, uint64_t ticks) {
    uint64_t rec[2] = {counter, ticks};
    memcpy((void *)(uintptr_t)addr, rec, sizeof rec);
}
static void write_counter(uint64_t addr, uint64_t counter) {
    write_counter_at(addr, counter, rt_ns_to_ticks(kern_now_ns()));
}

// A timestamp report. On the console the GPU runs a submission as soon as the game submits it and its work takes a few
// milliseconds; here the replay comes first (up to a frame later with DKB_REPLAY_ASYNC), and the completion is seen
// later still, so "now" at completion is mostly the replay's delay. Bananza paces itself on (end-of-frame timestamp -
// CPU frame start): with that delay in it, it measured every frame as longer than 1/60 s and dropped to a longer present
// interval. For a Switch 2 game the report keeps that existing entry-tick approximation, copied into its callback
// payload before work can complete. It does not measure GPU execution: TOP and END in one submit still share a tick.
// Concurrent callers may capture entry ticks in a different order from queueing; no global monotonicity is implied.
//
// DKB_GPU_TIMESTAMPS=1 (Bananza, off by default) makes them a clock of GPU busy time, as on the console where the GPU
// runs a submission at once. Each TIMESTAMP and TIMESTAMP_TOP report also writes a Vulkan timestamp (bottom and top of
// pipe) into a ring of queries, and every submission part is timed (vk_sync.c vk_sync_busy_at). A TIMESTAMP_TOP report
// is the entry tick (never before the previous report); a later report is that value plus the GPU busy time between
// the two, overlap of parts counted once. The time between two reports is then what the GPU worked, not the CPU's gap
// between the submissions, and a report is never later than the entry tick unless the GPU falls behind. Bananza's GPU
// stress checker (agl::fctr::GPUStressChecker, fed by gsys::SystemTask::calcPerf_ from a TIMESTAMP_TOP report at the start of the
// frame's GPU work and a TIMESTAMP at its end) then sees a GPU time instead of 0, and the game's dynamic resolution
// (main+3c12b4 on 1.0.0) can lower the 3D scene when the GPU is busy. With the entry tick alone its ring of 20 frame
// times stays 0 and the scene keeps its largest size. Super Odyssey fixed the same with GPU busy time (its #51).
// A report whose slot is still in use, in an untimed part or in the first half of a DKB_FENCE_EARLY split keeps the
// entry tick, raised to the last value given so that no difference of two reports goes negative. A timestamp written
// inside a render pass takes one query per view under multiview and can split the pass on a tiled GPU; the knob is
// for measuring, not for handhelds. Helper parts (DKB_REPLAY_PAR) and upload batches are untimed, so their GPU time is
// missing from the busy clock.
typedef struct { uint64_t addr, submitted_ticks; int q, pair, top, stamp; } CounterWrite;
#define TS_N 1024
static VkQueryPool ts_pool;
static volatile int ts_state;              // 0 not set up, 1 on, -1 off
static uint64_t ts_mask;
static uint32_t ts_next;
static volatile uint8_t ts_busy[TS_N];     // from the write until the completion thread read and reset the slot
static PlatMutex ts_lock = PLAT_MUTEX_INIT;
static uint64_t ts_last;                   // the last timestamp value given (completion thread, or the replay thread
                                           // through vk_fe_effect)

static uint64_t ts_raise(uint64_t t) {     // t, never below ts_last; ts_last becomes the larger
    uint64_t l = __atomic_load_n(&ts_last, __ATOMIC_RELAXED);
    while (l < t && !__atomic_compare_exchange_n(&ts_last, &l, t, 1, __ATOMIC_RELAXED, __ATOMIC_RELAXED)) {}
    return t > l ? t : l;
}

static int ts_ready(void) {
    int st = __atomic_load_n(&ts_state, __ATOMIC_ACQUIRE);
    if (st) return st > 0;
    plat_mutex_lock(&ts_lock);
    if (!ts_state) {
        int on = -1;
        if (!rt_game_version && rt_knob("GPU_TIMESTAMPS", "0")) {
            VkCtx *v = vk_ctx();
            VkPhysicalDeviceVulkan12Features f12 = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
            VkPhysicalDeviceFeatures2 f2 = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &f12};
            vkGetPhysicalDeviceFeatures2(v->phys, &f2);
            uint32_t nq = 0, bits = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(v->phys, &nq, NULL);
            VkQueueFamilyProperties *qp = calloc(nq ? nq : 1, sizeof *qp);
            if (qp) {
                vkGetPhysicalDeviceQueueFamilyProperties(v->phys, &nq, qp);
                bits = v->gfx_family < nq ? qp[v->gfx_family].timestampValidBits : 0;
                free(qp);
            }
            VkQueryPoolCreateInfo qi = {.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
                                        .queryType = VK_QUERY_TYPE_TIMESTAMP, .queryCount = TS_N};
            if (!f12.hostQueryReset || !bits || v->props.limits.timestampPeriod <= 0)
                rt_log("vk: DKB_GPU_TIMESTAMPS: no host query reset or no timestamps on this queue; timestamps stay entry ticks");
            else if (vkCreateQueryPool(v->device, &qi, NULL, &ts_pool) != VK_SUCCESS)
                rt_log("vk: DKB_GPU_TIMESTAMPS: query pool creation failed; timestamps stay entry ticks");
            else {
                vkResetQueryPool(v->device, ts_pool, 0, TS_N);
                ts_mask = bits >= 64 ? ~0ull : (1ull << bits) - 1;
                on = 1;
                vk_sync_busy_clock_on();
                rt_log("vk: DKB_GPU_TIMESTAMPS: timestamp reports follow the GPU busy time");
            }
        }
        __atomic_store_n(&ts_state, on, __ATOMIC_RELEASE);
    }
    plat_mutex_unlock(&ts_lock);
    return ts_state > 0;
}

static void counter_cb(void *arg) {
    CounterWrite *w = arg;
    if (!rt_game_version) {
        uint64_t t = w->submitted_ticks;
        int timed = 0;
        if (w->q >= 0) {
            // completion thread, in submission order: the anchor (a TOP report's value and the busy time at it)
            static uint64_t anchor, anchor_busy;
            static int anchored;
            VkDevice dev = vk_ctx()->device;
            uint64_t v[2], busy;   // value, availability
            if (vkGetQueryPoolResults(dev, ts_pool, (uint32_t)w->q, 1, sizeof v, v, sizeof v,
                                      VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT) == VK_SUCCESS && v[1] &&
                vk_sync_busy_at(w->pair, v[0] & ts_mask, &busy)) {
                if (w->top || !anchored) {
                    t = ts_raise(t);
                    anchor = t, anchor_busy = busy, anchored = 1;
                } else t = ts_raise(anchor + (busy > anchor_busy ? rt_ns_to_ticks(busy - anchor_busy) : 0));
                timed = 1;
            }
            vkResetQueryPool(dev, ts_pool, (uint32_t)w->q, 1);
            __atomic_store_n(&ts_busy[w->q], 0, __ATOMIC_RELEASE);
        }
        if (!timed && w->stamp && __atomic_load_n(&ts_state, __ATOMIC_ACQUIRE) > 0) t = ts_raise(t);
        write_counter_at(w->addr, 0, t);
    } else write_counter(w->addr, 0);
    free(w);
}

// Reports queued by the replay that the GPU has not finished. The condition of RENDER_COND reads a timestamp one as 0
// and a samples-passed one as unknown.
#define PENDING 256
static struct { uint64_t addr, fence; int unknown; } pending[PENDING];
static unsigned pending_head;

// ---- occlusion counts (samples passed)
//
// After a SAMPLES_PASSED reset, the first draw of a pass begins an occlusion query (precise when the device has
// occlusionQueryPrecise); the query ends with the pass, or at the next report or reset of the counter, and the next
// draw begins another. A Vulkan query begun inside a render pass must end inside it. TOTK always resets, draws the
// tested proxies, reports, so counting stops at a report and restarts at the next reset: queries cover only the draws
// between the two, not every pass of the frame. Once the game reports twice without a reset in between, counting stays
// on for good (cumulative NVN semantics; that one report misses the draws since the previous one). The queries closed since the last
// report or reset form a segment, handed to the completion thread with that report or reset: in submit order it sums
// the segment's results into the running count (a reset drops the sum and zeroes the count) and writes the count of a
// report into guest memory. Slots come from one ring; the completion thread reads and host-resets them
// (hostQueryReset, Vulkan 1.2), so the replay records no reset commands. A full ring (no slot read back yet) leaves the
// draw uncounted and the segment's count at least 1, as does a query still unavailable after its fence. Without hostQueryReset the counts stay 0.
#define OQ_N 4096
#define LOG_ONCE(...) do { static volatile char once_; if (!__atomic_exchange_n(&once_, 1, __ATOMIC_RELAXED)) rt_log(__VA_ARGS__); } while (0)
static VkQueryPool oq_pool;
static int oq_state;                     // 0 not set up, 1 counting available, -1 unavailable
static VkQueryControlFlags oq_flags;
static int oq_inherit;                   // inheritedQueries: a secondary command buffer may run inside the query
static int oq_outside;                   // the open query began before its pass and ends after it (sliced passes)
static volatile uint8_t oq_busy[OQ_N];   // from begin until the completion thread read and reset the slot
static uint32_t oq_next;                 // replay: next ring slot
static int oq_counting;                  // replay: draws are counted (a reset since the last report, or oq_keep)
static int oq_reported;                  // replay: a samples-passed report since the last reset
static int oq_keep;                      // replay: the game reported twice without a reset: count every draw
static int oq_open = -1;                 // replay: the slot whose query is active in the open pass
static uint32_t *oq_seg;                 // replay: slots closed since the last report or reset
static uint32_t oq_nseg, oq_capseg;
static int oq_lost;                      // replay: the segment missed a draw (ring full)
static uint64_t oq_count;                // completion thread: samples since the last reset

typedef struct { uint64_t addr; int reset, lost; uint32_t n; uint32_t q[]; } OqSegment;

static int oq_ready(void) {
    if (oq_state) return oq_state > 0;
    VkCtx *v = vk_ctx();
    // vk_device.c enables every feature the device reports, so supported means enabled.
    VkPhysicalDeviceVulkan12Features f12 = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    VkPhysicalDeviceFeatures2 f2 = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, .pNext = &f12};
    vkGetPhysicalDeviceFeatures2(v->phys, &f2);
    oq_state = -1;
    if (!f12.hostQueryReset) {
        rt_log("vk: no hostQueryReset: samples-passed counters report 0");
        return 0;
    }
    VkQueryPoolCreateInfo qi = {.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO, .queryType = VK_QUERY_TYPE_OCCLUSION,
                                .queryCount = OQ_N};
    VkResult r = vkCreateQueryPool(v->device, &qi, NULL, &oq_pool);
    if (r != VK_SUCCESS) {
        rt_log("vk: occlusion query pool creation failed (%d): samples-passed counters report 0", (int)r);
        return 0;
    }
    vkResetQueryPool(v->device, oq_pool, 0, OQ_N);
    oq_flags = f2.features.occlusionQueryPrecise ? VK_QUERY_CONTROL_PRECISE_BIT : 0;
    oq_inherit = f2.features.inheritedQueries != 0;
    oq_state = 1;
    return 1;
}

static void oq_close(VkExec *ex) {
    if (oq_open < 0) return;
    vkCmdEndQuery(ex->cb, oq_pool, (uint32_t)oq_open);
    ex->recorded++;
    if (oq_nseg == oq_capseg) {
        oq_capseg = oq_capseg ? oq_capseg * 2 : 64;
        oq_seg = realloc(oq_seg, sizeof *oq_seg * oq_capseg);
        if (!oq_seg) rt_fatal("vk: out of memory");
    }
    oq_seg[oq_nseg++] = (uint32_t)oq_open;
    oq_open = -1;
}

void vk_exec_oq_draw(VkExec *ex) {
    if (!oq_counting || oq_open >= 0) return;
    uint32_t q = oq_next % OQ_N;
    if (__atomic_load_n(&oq_busy[q], __ATOMIC_ACQUIRE)) {
        warn_once(W_QUERY, "occlusion query ring full: draws left uncounted");
        oq_lost = 1;
        return;
    }
    oq_busy[q] = 1;
    oq_next++;
    vkCmdBeginQuery(ex->cb, oq_pool, q, oq_flags);
    ex->recorded++;
    oq_open = (int)q;
}

void vk_exec_oq_pass_end(VkExec *ex) {
    if (!oq_outside) oq_close(ex);
}
int vk_exec_oq_idle(void) { return !oq_counting && oq_open < 0; }

// Sliced passes (vk_exec.c par_start): a pass of secondary command buffers takes no query command, so its query begins
// before vkCmdBeginRendering and ends after vkCmdEndRendering (vk_exec_oq_pass_ended), and the slices inherit it.
// 0: draws are not counted now; 1: the query is open, *flags its control flags (a full ring also gives 1 with *open 0:
// the draws go uncounted as on the plain path); -1: the device cannot inherit queries, the pass must not be sliced.
int vk_exec_oq_begin_outside(VkExec *ex, VkQueryControlFlags *flags, int *open) {
    *open = 0;
    if (!oq_counting) return 0;
    if (!oq_inherit) return -1;
    if (oq_open < 0) vk_exec_oq_draw(ex);
    *flags = oq_flags, *open = oq_open >= 0;
    oq_outside = oq_open >= 0;
    return 1;
}

void vk_exec_oq_pass_ended(VkExec *ex) {
    if (!oq_outside) return;
    oq_outside = 0;
    oq_close(ex);
}

// Whether a sliced pass can run now: draws are not counted, or the device inherits queries into secondary buffers.
int vk_exec_oq_sliceable(void) { return !oq_counting || oq_inherit; }

void vk_exec_xfer_shutdown(void) {
    if (oq_state > 0) vkDestroyQueryPool(vk_ctx()->device, oq_pool, NULL);
    oq_pool = VK_NULL_HANDLE, oq_state = 0, oq_next = 0, oq_counting = oq_reported = oq_keep = 0, oq_open = -1;
    oq_nseg = 0, oq_lost = 0, oq_count = 0;
    memset((void *)oq_busy, 0, sizeof oq_busy);
    if (ts_state > 0) vkDestroyQueryPool(vk_ctx()->device, ts_pool, NULL);
    ts_pool = VK_NULL_HANDLE, ts_state = 0, ts_next = 0, ts_last = 0;
    memset((void *)ts_busy, 0, sizeof ts_busy);
}

static void oq_cb(void *arg) {
    OqSegment *s = arg;
    VkDevice dev = vk_ctx()->device;
    uint64_t sum = 0, v[64 * 2];
    for (uint32_t i = 0; i < s->n;) {
        uint32_t j = i + 1;
        while (j < s->n && j - i < 64 && s->q[j] == s->q[j - 1] + 1) j++;
        // The fence has passed, so a query that is still unavailable will not become available: waiting would block the
        // completion thread, and with it every later callback, for good. It counts as visible (one sample).
        VkResult r = vkGetQueryPoolResults(dev, oq_pool, s->q[i], j - i, sizeof v, v, 2 * sizeof v[0],
                                           VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
        if (r != VK_SUCCESS && r != VK_NOT_READY) {
            vk_device_fault_report(r);
            rt_fatal("vk: occlusion query results failed (%d)", (int)r);
        }
        vkResetQueryPool(dev, oq_pool, s->q[i], j - i);
        for (uint32_t k = i; k < j; k++) {
            if (v[2 * (k - i) + 1]) sum += v[2 * (k - i)];
            else {
                sum += 1;
                LOG_ONCE("vk: occlusion query slot %u not available after its fence, counted as visible", s->q[k]);
            }
            __atomic_store_n(&oq_busy[s->q[k]], 0, __ATOMIC_RELEASE);
        }
        i = j;
    }
    if (s->reset) oq_count = 0;
    else {
        oq_count += sum;
        if (s->lost && !oq_count) oq_count = 1;
        if (s->addr) write_counter(s->addr, oq_count);
    }
    free(s);
}

// Hands the segment to the completion thread with a report (addr; 0: no CPU-visible memory) or a reset.
static void oq_segment(VkExec *ex, uint64_t addr, int reset) {
    oq_close(ex);
    OqSegment *s = malloc(sizeof *s + sizeof *s->q * oq_nseg);
    if (!s) rt_fatal("vk: out of memory");
    s->addr = addr, s->reset = reset, s->lost = oq_lost, s->n = oq_nseg;
    memcpy(s->q, oq_seg, sizeof *s->q * oq_nseg);
    oq_nseg = 0, oq_lost = 0;
    vk_completion_add(ex->fence, oq_cb, s);
}

static void reset_counter(VkExec *ex, const p_reset_counter *p) {
    if (p->type != NVN_COUNTER_TYPE_SAMPLES_PASSED || !oq_ready()) return;
    oq_segment(ex, 0, 1);
    oq_counting = 1, oq_reported = 0;
}

// A samples-passed report: the segment goes with it (addr 0: no CPU-visible memory) and counting stops until the next
// reset, unless reports came without resets before.
static void oq_report(VkExec *ex, uint64_t addr) {
    oq_segment(ex, addr, 0);
    if (oq_reported && !oq_keep) {
        oq_keep = 1;
        rt_log("vk: samples passed reported twice without a reset: counting every draw from now on");
    }
    oq_reported = 1;
    if (!oq_keep) oq_counting = 0;
}

static void signal_event(VkExec *ex, const p_signal_event *p) {
    EventWrite *e = malloc(sizeof *e);
    if (!e) rt_fatal("vk: out of memory");
    *e = (EventWrite){p->val, p->mode, p->value};
    if (__builtin_expect(vk_fe_tail, 0) && vk_fe_first) vk_fe_effect(event_cb, e);   // DKB_FENCE_EARLY: at the first half's value
    else vk_completion_add(ex->fence, event_cb, e);
}

static void report_counter(VkExec *ex, const p_report_counter *p) {
    int samples = p->type == NVN_COUNTER_TYPE_SAMPLES_PASSED && oq_ready();
    if (nvn_gpu_only(p->addr)) {   // CPU-invisible pool: no host memory behind it
        if (samples) oq_report(ex, 0);
        return;
    }
    VkMemSpan m;
    if (!vk_mem_resolve(p->addr, sizeof(NVNcounterData), &m))
        rt_fatal("vk: counter report at %#llx is in no memory pool", (unsigned long long)p->addr);
    vk_mem_count(m.cls, VK_MUSE_GPU_WRITE, sizeof(NVNcounterData));
    if (samples) oq_report(ex, p->addr);
    else {
        CounterWrite *a = malloc(sizeof *a);
        if (!a) rt_fatal("vk: out of memory");
        int top = p->type == NVN_COUNTER_TYPE_TIMESTAMP_TOP, stamp = top || p->type == NVN_COUNTER_TYPE_TIMESTAMP;
        // ts_ready before the pair: it turns the busy clock on, which times the parts from then on
        int on = stamp && !rt_game_version && ts_ready(), pair = vk_sync_part_pair();
        *a = (CounterWrite){p->addr, ex->submitted_ticks, -1, pair, top, stamp};
        if (on && pair >= 0 && !(vk_fe_tail && vk_fe_first)) {
            uint32_t k = __atomic_fetch_add(&ts_next, 1, __ATOMIC_RELAXED) % TS_N;
            if (!__atomic_exchange_n(&ts_busy[k], 1, __ATOMIC_ACQ_REL)) {
                vkCmdWriteTimestamp(ex->cb, top ? VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT : VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                                    ts_pool, k);
                a->q = (int)k;
            }
        }
        if (__builtin_expect(vk_fe_tail, 0) && vk_fe_first) vk_fe_effect(counter_cb, a);   // DKB_FENCE_EARLY: at the first half's value
        else vk_completion_add(ex->fence, counter_cb, a);
    }
    pending[pending_head++ % PENDING] = (typeof(pending[0])){p->addr, ex->fence, samples};
}

// ---- conditional rendering

// 1: *v read, 0: not readable, 2: a samples-passed report not done yet (unknown)
static int counter_word(uint64_t addr, uint64_t *v) {
    uint64_t done = vk_sync_fence_done();
    for (unsigned k = 1; k <= PENDING; k++) {   // newest first: the last report to addr decides
        unsigned i = (pending_head - k) % PENDING;
        if (pending[i].addr == addr && pending[i].fence > done) return *v = 0, pending[i].unknown ? 2 : 1;
    }
    VkMemSpan m;
    if (nvn_gpu_only(addr) || !vk_mem_resolve(addr, sizeof *v, &m)) return 0;
    memcpy(v, (const void *)(uintptr_t)addr, sizeof *v);
    vk_mem_count(m.cls, VK_MUSE_CPU_READ, sizeof *v);
    return 1;
}

static int cond_enabled(const p_render_cond *c) {
    uint64_t x, y;
    int rx = counter_word(c->addr, &x), ry = counter_word(c->addr + 16, &y);
    if (!rx || !ry) {
        warn_once(W_BUFFER, "conditional render counters at %#llx are not readable: rendering", (unsigned long long)c->addr);
        return 1;
    }
    if (rx == 2 || ry == 2) return 1;   // a samples-passed count not done yet
    return c->mode == 0 ? x == y : x != y;
}

// ---- textures

typedef struct {
    const VkTexImage *img;
    VkImageAspectFlags aspect;
    TexVkFormat f;
    uint32_t level, layer0;
    int bpb, bw, bh;
    int32_t x, y, z;           // region origin
    uint32_t w, h, nz;         // region extent; nz: slices (3D) or layers
} Sub;

// Resolves tex, its view and a copy region to image coordinates. 0 (warned) when the copy cannot be replayed.
static int sub_resolve(const tex_t *t, const view_t *v, int has_v, const NVNcopyRegion *r, int defaults_to_level,
                       int allow_decoded, Sub *s) {
    memset(s, 0, sizeof *s);
    if (!t) return 0;
    TexVkFormat f;
    if (!tex_vk_format(t->d.format, &f)) return 0;
    if (!allow_decoded && (f.vk != f.ideal || f.expand_rgb || f.astc_bw)) {
        warn_once(W_FORMAT, "copy of format %#x texture (decoded or expanded on upload): skipped", t->d.format);
        return 0;
    }
    s->f = f;
    s->bpb = nvn_fmt_bpb(t->d.format, &s->bw, &s->bh);
    s->img = vk_texture_get(t);
    if (!s->img || !s->bpb) {
        warn_once(W_FORMAT, "copy of format %#x texture without an image: skipped", t->d.format);
        return 0;
    }
    // An ASTC image kept as BC1 (vk_texture.c upload, astc_opaque.h) is made BC3 again first: what follows copies or
    // encodes BC3 blocks (vk_astc_record with this format's astc_bc), and BC1 has neither their size nor alpha. One
    // that cannot be made again is skipped, for the same reason.
    if (f.astc_bc && !vk_texture_astc_bc3(s->img)) {
        warn_once(W_FORMAT, "copy of format %#x texture whose BC1 image could not be made BC3: skipped", t->d.format);
        return 0;
    }
    const VkTexImage *img = s->img;
    if (img->aspect & VK_IMAGE_ASPECT_COLOR_BIT) s->aspect = VK_IMAGE_ASPECT_COLOR_BIT;
    else if (img->aspect == VK_IMAGE_ASPECT_DEPTH_BIT) s->aspect = VK_IMAGE_ASPECT_DEPTH_BIT;
    else {
        warn_once(W_FORMAT, "copy of depth-stencil format %#x texture: skipped", t->d.format);
        return 0;
    }
    s->level = has_v && v->set_levels ? v->base_level : 0;
    s->layer0 = has_v && v->set_layers ? v->min_layer : 0;
    uint32_t lw = max1(img->width >> s->level), lh = max1(img->height >> s->level);
    s->x = r->xoffset, s->y = r->yoffset, s->z = r->zoffset;
    s->nz = r->depth > 0 ? (uint32_t)r->depth : 1;
    s->w = r->width > 0 ? (uint32_t)r->width : defaults_to_level ? (s->x < (int32_t)lw ? lw - (uint32_t)s->x : 0) : 0;
    s->h = r->height > 0 ? (uint32_t)r->height : defaults_to_level ? (s->y < (int32_t)lh ? lh - (uint32_t)s->y : 0) : 0;
    int is3d = img->type == VK_IMAGE_TYPE_3D;
    uint32_t layers = is3d ? 1 : (uint32_t)s->z + s->nz, first = is3d ? 0 : s->layer0;
    if (s->level >= img->levels || s->x < 0 || s->y < 0 || s->z < 0 || !s->w || !s->h ||
        (uint64_t)s->x + s->w > lw || (uint64_t)s->y + s->h > lh || first + layers > img->layers ||
        (is3d && (uint64_t)s->z + s->nz > max1(img->depth >> s->level))) {
        warn_once(W_REGION, "copy region %d,%d,%d %ux%ux%u outside level %u of a %ux%u texture: skipped", s->x, s->y,
                  s->z, s->w, s->h, s->nz, s->level, img->width, img->height);
        return 0;
    }
    return 1;
}

static VkImageSubresourceLayers sub_layers(const Sub *s) {
    int is3d = s->img->type == VK_IMAGE_TYPE_3D;
    return (VkImageSubresourceLayers){s->aspect, s->level, is3d ? 0 : s->layer0 + (uint32_t)s->z, is3d ? 1 : s->nz};
}

static VkOffset3D sub_offset(const Sub *s) {
    return (VkOffset3D){s->x, s->y, s->img->type == VK_IMAGE_TYPE_3D ? s->z : 0};
}

static VkExtent3D sub_extent(const Sub *s) {
    return (VkExtent3D){s->w, s->h, s->img->type == VK_IMAGE_TYPE_3D ? s->nz : 1};
}

// Buffer side of a texture <-> buffer copy: bytes covered, pitches, Vulkan buffer span (a VRAM mirror when the pool
// has one).
static int buffer_side(const VkExec *ex, const Sub *s, uint64_t addr, uint64_t *size, VkBufferImageCopy *c,
                       VkMemSpan *span) {
    uint32_t wb = (s->w + (uint32_t)s->bw - 1) / (uint32_t)s->bw, hb = (s->h + (uint32_t)s->bh - 1) / (uint32_t)s->bh;
    uint64_t row = ex->copy_stride > 0 ? (uint64_t)ex->copy_stride : (uint64_t)wb * (uint64_t)s->bpb;
    if (row % (uint64_t)s->bpb || row < (uint64_t)wb * (uint64_t)s->bpb) {
        warn_once(W_REGION, "buffer copy row stride %llu does not fit %u blocks of %d bytes: skipped",
                  (unsigned long long)row, wb, s->bpb);
        return 0;
    }
    uint64_t img = row * hb;
    *size = img * (s->nz - 1) + row * (hb - 1) + (uint64_t)wb * (uint64_t)s->bpb;
    VkMemSpan m;
    if (!addr || !vk_mem_resolve(addr, *size, &m) || m.avail < *size) {
        warn_once(W_BUFFER, "texture copy buffer %#llx (%llu bytes) is not one backed span: skipped",
                  (unsigned long long)addr, (unsigned long long)*size);
        return 0;
    }
    VK_MEM_PICK(m);
    if (!m.buffer) {   // a staged pool left unbacked (vk.h VK_MEM_PICK)
        warn_once(W_BUFFER, "texture copy buffer %#llx (%llu bytes) is not one backed span: skipped",
                  (unsigned long long)addr, (unsigned long long)*size);
        return 0;
    }
    *span = m;
    *c = (VkBufferImageCopy){.bufferOffset = m.offset, .bufferRowLength = (uint32_t)(row / (uint64_t)s->bpb) * (uint32_t)s->bw,
                             .bufferImageHeight = hb * (uint32_t)s->bh, .imageSubresource = sub_layers(s),
                             .imageOffset = sub_offset(s), .imageExtent = sub_extent(s)};
    return 1;
}

static void copy_buffer_image(VkExec *ex, const p_copy_b2t *p, int to_image) {
    Sub s;
    if (!sub_resolve(p->tex, &p->view, p->has_view, &p->r, 1, to_image, &s)) return;
    uint64_t size;
    VkBufferImageCopy c;
    VkMemSpan m;
    if (!buffer_side(ex, &s, p->src, &size, &c, &m)) return;
    vk_mem_count(m.cls, to_image ? VK_MUSE_COPY_SRC : VK_MUSE_GPU_WRITE, size);
    vk_exec_pass_end(ex);
    vk_exec_barrier(ex);
    int written = 0;
    if (to_image && s.f.astc_bw && vk_astc_gpu()) {
        uint32_t wb = (s.w + (uint32_t)s.bw - 1) / (uint32_t)s.bw, hb = (s.h + (uint32_t)s.bh - 1) / (uint32_t)s.bh;
        uint64_t tight_row = (uint64_t)wb * (uint64_t)s.bpb;
        // vk_astc_record takes tight block rows (no row pitch); fall back to the skip warning on non-tight rows or layer strides.
        if ((ex->copy_stride > 0 && (uint64_t)ex->copy_stride != tight_row) ||
            (c.bufferRowLength && c.bufferRowLength != wb * (uint32_t)s.bw) ||
            (c.bufferImageHeight && c.bufferImageHeight != hb * (uint32_t)s.bh)) {
            warn_once(W_FORMAT, "copy of format %#x texture (non-tight stride): skipped", p->tex->d.format);
            return;
        }
        VkAstcRegion *ar = calloc(s.nz, sizeof *ar);
        if (!ar) return;
        uint64_t img_bytes = tight_row * (uint64_t)hb;
        int is3d = s.img->type == VK_IMAGE_TYPE_3D;
        for (uint32_t z = 0; z < s.nz; z++) {
            ar[z] = (VkAstcRegion){
                .src = m.offset + z * img_bytes,
                .w = s.w,
                .h = s.h,
                .slices = 1,
                .level = s.level,
                .layer = is3d ? 0 : s.layer0 + (uint32_t)s.z + z,
                .offset = (VkOffset3D){s.x, s.y, is3d ? s.z + (int32_t)z : 0}
            };
        }
        written = vk_astc_record(ex->cb, m.buffer, size, ar, (int)s.nz, s.f.astc_bw, s.f.astc_bh, s.f.astc_srgb, s.f.astc_bc,
                                 s.img->image, s.aspect, VK_NULL_HANDLE);
        free(ar);
        if (!written) {
            warn_once(W_FORMAT, "ASTC compute copy of format %#x texture failed to record: skipped", p->tex->d.format);
            return;
        }
        vk_exec_draw_new_cb(ex);
        ex->dirty = VK_EXEC_DIRTY_ALL;
        vk_exec_barrier(ex);
    } else if (to_image && (s.f.vk != s.f.ideal || s.f.expand_rgb || s.f.astc_bw)) {
        warn_once(W_FORMAT, "copy of format %#x texture (decoded or expanded on upload): skipped", p->tex->d.format);
        return;
    } else if (to_image) {
        vkCmdCopyBufferToImage(ex->cb, m.buffer, s.img->image, VK_IMAGE_LAYOUT_GENERAL, 1, &c);
        written = 1;
    } else {
        if (s.f.vk != s.f.ideal || s.f.expand_rgb || s.f.astc_bw) {
            warn_once(W_FORMAT, "readback of format %#x texture (decoded or expanded on upload): skipped", p->tex->d.format);
            return;
        }
        vkCmdCopyImageToBuffer(ex->cb, s.img->image, VK_IMAGE_LAYOUT_GENERAL, m.buffer, 1, &c);
        written = 1;
    }
    ex->recorded++;
    if (to_image) {
        if (written) vk_texture_gpu_written(p->tex);
    } else {
        vk_mem_gpu_wrote(&m, size), note_gpu_write(ex, p->src, size);
    }
}

// Decoded ASTC copies operate on host RGBA8 texels, not on the guest's compressed blocks. Keep their view and
// block-edge checks separate from the native-format path, which also supports blits, resolves and other targets.
static int decoded_astc_sub(const tex_t *t, const view_t *v, int has_v, const NVNcopyRegion *r,
                            const TexVkFormat *f, const VkTexImage *img, Sub *s) {
    if (!img || (t->d.target != NVN_TEXTURE_TARGET_2D && t->d.target != NVN_TEXTURE_TARGET_2D_ARRAY) ||
        img->type != VK_IMAGE_TYPE_2D || img->samples != 1 || img->aspect != VK_IMAGE_ASPECT_COLOR_BIT ||
        img->format != f->vk || !img->image || img->bound ||
        (img->usage & (VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)) !=
            (VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)) return 0;
    if (has_v && (v->set_format || v->set_target || v->set_swizzle || v->set_dsmode)) return 0;
    memset(s, 0, sizeof *s);
    s->img = img, s->aspect = VK_IMAGE_ASPECT_COLOR_BIT, s->f = *f;
    s->level = has_v && v->set_levels ? v->base_level : 0;
    s->layer0 = has_v && v->set_layers ? v->min_layer : 0;
    uint32_t levels = has_v && v->set_levels ? v->nlevels : img->levels;
    uint32_t layers = has_v && v->set_layers ? v->nlayers : img->layers;
    // Validate before shifting, and bound the complete view as well as the one selected mip/region.
    if (s->level >= img->levels || s->level >= 32 || !levels || levels > img->levels - s->level ||
        s->layer0 >= img->layers || !layers || layers > img->layers - s->layer0 ||
        r->xoffset < 0 || r->yoffset < 0 || r->zoffset < 0 || r->width < 0 || r->height < 0 || r->depth < 0) return 0;
    uint32_t w = max1(img->width >> s->level), h = max1(img->height >> s->level);
    s->x = r->xoffset, s->y = r->yoffset, s->z = r->zoffset;
    if ((uint32_t)s->x >= w || (uint32_t)s->y >= h) return 0;
    s->w = r->width ? (uint32_t)r->width : w - (uint32_t)s->x;
    s->h = r->height ? (uint32_t)r->height : h - (uint32_t)s->y;
    s->nz = r->depth ? (uint32_t)r->depth : 1;
    if ((uint64_t)s->x + s->w > w || (uint64_t)s->y + s->h > h || (uint64_t)s->z + s->nz > layers) return 0;
    // An incomplete ASTC block is legal only at that mip's edge on both sides of the copy.
    if (s->x % f->astc_bw || s->y % f->astc_bh ||
        (s->w % f->astc_bw && (uint32_t)s->x + s->w != w) ||
        (s->h % f->astc_bh && (uint32_t)s->y + s->h != h)) return 0;
    return 1;
}

// Returns one for decoded-ASTC sources, including deliberate unsupported skips. Native ASTC and all other source
// formats continue through copy_t2t unchanged. In create_tex, !bound means a separate vmaCreateImage allocation;
// different guest ranges alone would not prove nonaliasing for images bound into a pool.
static int copy_decoded_astc(VkExec *ex, const p_copy_t2t *p) {
    if (!p->src || p->src->d.format < 0x79 || p->src->d.format > 0x94) return 0;
    TexVkFormat f;
    if (!tex_vk_format(p->src->d.format, &f) || !f.astc_bw) return 0;
    if (!p->dst || p->src->d.format != p->dst->d.format || p->flags ||
        (!f.astc_bc && f.vk != VK_FORMAT_R8G8B8A8_UNORM && f.vk != VK_FORMAT_R8G8B8A8_SRGB)) {
        warn_once(W_COPY, "decoded ASTC copy requires matching RGBA8 formats and no copy flags: skipped");
        return 1;
    }
    uint64_t sa = (uintptr_t)p->src->mem, da = (uintptr_t)p->dst->mem;
    if (!sa || !da || !p->src->L.size || !p->dst->L.size ||
        (sa <= da ? da - sa < p->src->L.size : sa - da < p->dst->L.size)) {
        warn_once(W_COPY, "decoded ASTC copy between overlapping guest storage: skipped");
        return 1;
    }
    const VkTexImage *si = vk_texture_get(p->src), *di = vk_texture_get(p->dst);
    // An image kept as BC1 is made BC3 again first: the destination because the copied texels may carry alpha, the
    // source so that both sides have blocks of one size. Both come back from their storage. One that cannot be
    // made again is skipped, for the same reason.
    if (f.astc_bc && si && di && (!vk_texture_astc_bc3(si) || !vk_texture_astc_bc3(di))) {
        warn_once(W_COPY, "decoded ASTC copy into a BC1 image that could not be made BC3: skipped");
        return 1;
    }
    Sub s, d;
    if (!decoded_astc_sub(p->src, &p->sv, p->has_sv, &p->sr, &f, si, &s) ||
        !decoded_astc_sub(p->dst, &p->dv, p->has_dv, &p->dr, &f, di, &d) || si->image == di->image ||
        s.w != d.w || s.h != d.h || s.nz != d.nz ||
        // BC3 images keep the ASTC texel extents, so the copy must also sit on BC3's 4x4 grid (or end at the mip edge).
        (f.astc_bc && (((s.x | s.y | d.x | d.y) & 3) ||
                       ((s.w & 3) && (s.x + s.w != max1(si->width >> s.level) || d.x + d.w != max1(di->width >> d.level))) ||
                       ((s.h & 3) && (s.y + s.h != max1(si->height >> s.level) || d.y + d.h != max1(di->height >> d.level)))))) {
        warn_once(W_COPY, "decoded ASTC copy requires distinct non-bound 2D images, valid views/block regions and equal extents: skipped");
        return 1;
    }
    vk_exec_pass_end(ex);
    vk_exec_barrier(ex);
    VkImageCopy cp = {sub_layers(&s), sub_offset(&s), sub_layers(&d), sub_offset(&d), sub_extent(&s)};
    vkCmdCopyImage(ex->cb, si->image, VK_IMAGE_LAYOUT_GENERAL, di->image, VK_IMAGE_LAYOUT_GENERAL, 1, &cp);
    ex->recorded++;
    vk_texture_gpu_written(p->dst);
    return 1;
}

static void copy_t2t(VkExec *ex, const p_copy_t2t *p) {
    if (copy_decoded_astc(ex, p)) return;
    Sub s, d;
    if (!sub_resolve(p->src, &p->sv, p->has_sv, &p->sr, 1, 0, &s)) return;
    if (!sub_resolve(p->dst, &p->dv, p->has_dv, &p->dr, 1, 0, &d)) return;
    d.nz = s.nz;
    int same_size = s.w == d.w && s.h == d.h;
    int same_format = s.img->format == d.img->format;
    if (s.img->samples != d.img->samples && !(s.img->samples > 1 && d.img->samples == 1 && same_size && same_format)) {
        warn_once(W_COPY, "texture copy between %u and %u samples: skipped", s.img->samples, d.img->samples);
        return;
    }
    if (s.aspect != d.aspect || (s.aspect != VK_IMAGE_ASPECT_COLOR_BIT && !same_format)) {
        warn_once(W_COPY, "texture copy between formats %#x and %#x: skipped", p->src->d.format, p->dst->d.format);
        return;
    }
    VkImageSubresourceLayers sl = sub_layers(&s), dl = sub_layers(&d);
    vk_exec_pass_end(ex);
    vk_exec_barrier(ex);
    if (s.img->samples > 1 && d.img->samples == 1) {
        VkImageResolve rv = {sl, sub_offset(&s), dl, sub_offset(&d), sub_extent(&s)};
        vkCmdResolveImage(ex->cb, s.img->image, VK_IMAGE_LAYOUT_GENERAL, d.img->image, VK_IMAGE_LAYOUT_GENERAL, 1, &rv);
    } else if (same_size && same_format) {
        VkImageCopy cp = {sl, sub_offset(&s), dl, sub_offset(&d), sub_extent(&s)};
        vkCmdCopyImage(ex->cb, s.img->image, VK_IMAGE_LAYOUT_GENERAL, d.img->image, VK_IMAGE_LAYOUT_GENERAL, 1, &cp);
    } else {   // scaled or converting copy: nearest, or linear when asked for (colour only)
        int is3d = s.img->type == VK_IMAGE_TYPE_3D;
        VkImageBlit bl = {.srcSubresource = sl, .dstSubresource = dl};
        bl.srcOffsets[0] = sub_offset(&s);
        bl.srcOffsets[1] = (VkOffset3D){s.x + (int32_t)s.w, s.y + (int32_t)s.h, is3d ? s.z + (int32_t)s.nz : 1};
        bl.dstOffsets[0] = sub_offset(&d);
        bl.dstOffsets[1] = (VkOffset3D){d.x + (int32_t)d.w, d.y + (int32_t)d.h, is3d ? d.z + (int32_t)d.nz : 1};
        int linear = (p->flags & NVN_COPY_FLAGS_LINEAR_FILTER_BIT) && s.aspect == VK_IMAGE_ASPECT_COLOR_BIT;
        vkCmdBlitImage(ex->cb, s.img->image, VK_IMAGE_LAYOUT_GENERAL, d.img->image, VK_IMAGE_LAYOUT_GENERAL, 1, &bl,
                       linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST);
    }
    ex->recorded++;
    vk_texture_gpu_written(p->dst);
}

// ---- buffer to buffer

static void copy_b2b(VkExec *ex, const p_copy_b2b *p) {
    uint64_t src = p->src, dst = p->dst, left = p->size;
    int started = 0;
    while (left) {
        VkMemSpan s, d;
        if (!vk_mem_resolve(src, 1, &s) || !vk_mem_resolve(dst, 1, &d)) {
            warn_once(W_BUFFER, "buffer copy %#llx -> %#llx (%llu bytes) leaves backed memory: rest skipped",
                      (unsigned long long)p->src, (unsigned long long)p->dst, (unsigned long long)p->size);
            break;
        }
        uint64_t n = left < s.avail ? left : s.avail;
        if (n > d.avail) n = d.avail;
        VK_MEM_PICK(s);
        VK_MEM_PICK(d);
        if (!s.buffer || !d.buffer) {   // a staged pool left unbacked (vk.h VK_MEM_PICK)
            warn_once(W_BUFFER, "buffer copy %#llx -> %#llx (%llu bytes) leaves backed memory: rest skipped",
                      (unsigned long long)p->src, (unsigned long long)p->dst, (unsigned long long)p->size);
            break;
        }
        if (s.buffer == d.buffer && s.offset < d.offset + n && d.offset < s.offset + n) {
            warn_once(W_OVERLAP, "buffer copy %#llx -> %#llx overlaps within one buffer: skipped",
                      (unsigned long long)p->src, (unsigned long long)p->dst);
            break;
        }
        if (!started) vk_exec_pass_end(ex), vk_exec_barrier(ex), started = 1;
        VkBufferCopy bc = {s.offset, d.offset, n};
        vkCmdCopyBuffer(ex->cb, s.buffer, d.buffer, 1, &bc);
        vk_mem_gpu_wrote(&d, n);
        ex->recorded++;
        vk_mem_count(s.cls, VK_MUSE_COPY_SRC, n);
        vk_mem_count(d.cls, VK_MUSE_GPU_WRITE, n);
        src += n, dst += n, left -= n;
    }
    if (started) note_gpu_write(ex, p->dst, p->size - left);
}

// ---- buffer fills (ClearBuffer, and ReportValue as a 4-byte one): vkCmdFillBuffer in GPU order after a full
// barrier, so the value lands after earlier work, as NVN's semaphore release does; CPU-visible ranges go to
// vk_guest_written at the fence, as copies do. Works in CPU-invisible pools.

static void clear_buf(VkExec *ex, const p_clear_buf *p) {
    if ((p->addr | p->size) & 3) {
        warn_once(W_BUFFER, "buffer fill at %#llx of %llu bytes is not 4-byte aligned: skipped", (unsigned long long)p->addr,
                  (unsigned long long)p->size);
        return;
    }
    uint64_t dst = p->addr, left = p->size;
    int started = 0;
    while (left) {
        VkMemSpan d;
        if (!vk_mem_resolve(dst, 1, &d) || d.offset % 4) {
            warn_once(W_BUFFER, "buffer fill at %#llx (%llu bytes) leaves backed memory: rest skipped",
                      (unsigned long long)p->addr, (unsigned long long)p->size);
            break;
        }
        uint64_t n = left < d.avail ? left : d.avail & ~3ull;
        if (!n) break;
        if (!started) vk_exec_pass_end(ex), vk_exec_barrier(ex), started = 1;
        VK_MEM_PICK(d);
        if (!d.buffer) {   // a staged pool left unbacked (vk.h VK_MEM_PICK)
            warn_once(W_BUFFER, "buffer fill at %#llx (%llu bytes) leaves backed memory: rest skipped",
                      (unsigned long long)p->addr, (unsigned long long)p->size);
            break;
        }
        vkCmdFillBuffer(ex->cb, d.buffer, d.offset, n, p->value);
        vk_mem_gpu_wrote(&d, n);
        ex->recorded++;
        vk_mem_count(d.cls, VK_MUSE_GPU_WRITE, n);
        dst += n, left -= n;
    }
    if (started) note_gpu_write(ex, p->addr, p->size - left);
}

// ---- texture clears

static int int_format(VkFormat f) {
    switch (f) {
    case VK_FORMAT_R8_UINT: case VK_FORMAT_R8G8_UINT: case VK_FORMAT_R8G8B8A8_UINT: case VK_FORMAT_R8_SINT:
    case VK_FORMAT_R8G8_SINT: case VK_FORMAT_R8G8B8A8_SINT: case VK_FORMAT_R16_UINT: case VK_FORMAT_R16G16_UINT:
    case VK_FORMAT_R16G16B16A16_UINT: case VK_FORMAT_R16_SINT: case VK_FORMAT_R16G16_SINT:
    case VK_FORMAT_R16G16B16A16_SINT: case VK_FORMAT_R32_UINT: case VK_FORMAT_R32G32_UINT:
    case VK_FORMAT_R32G32B32A32_UINT: case VK_FORMAT_R32_SINT: case VK_FORMAT_R32G32_SINT:
    case VK_FORMAT_R32G32B32A32_SINT: case VK_FORMAT_A2B10G10R10_UINT_PACK32:
        return 1;
    default: return 0;
    }
}

// Whole levels only (vkCmdClear*Image has no rectangle); partial regions, channel masks and a view that reinterprets
// the format are skipped (MacNativeGames does not replay them either, nvn_mtl.m).
static void clear_tex(VkExec *ex, const p_clear_tex *p) {
    const tex_t *t = p->tex;
    if (!t) return;
    Sub s;
    if (!sub_resolve(t, &p->view, p->has_view, &p->r, 1, 0, &s)) return;
    const VkTexImage *img = s.img;
    int is3d = img->type == VK_IMAGE_TYPE_3D;
    uint32_t lw = max1(img->width >> s.level), lh = max1(img->height >> s.level);
    int reformat = p->has_view && p->view.set_format && p->view.format != t->d.format;
    if (s.x || s.y || s.w != lw || s.h != lh || (p->mask & 0xf) != 0xf || reformat ||
        (is3d && (s.z || s.nz != max1(img->depth >> s.level)))) {
        warn_once(W_CLEAR, "texture clear of region %d,%d %ux%u mask %#x (level %ux%u, view format change %d): skipped",
                  s.x, s.y, s.w, s.h, p->mask, lw, lh, reformat);
        return;
    }
    VkImageSubresourceRange rng = {img->aspect, s.level, 1, is3d ? 0 : s.layer0 + (uint32_t)s.z, is3d ? 1 : s.nz};
    if (img->aspect & VK_IMAGE_ASPECT_COLOR_BIT) {
        rng.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        VkClearColorValue cv;
        if (int_format(img->format) != (p->is_uint != 0)) {
            warn_once(W_CLEAR, "texture clear value kind (uint %d) does not match format %d: skipped", p->is_uint, (int)img->format);
            return;
        }
        memcpy(&cv, &p->c, sizeof cv);
        vk_exec_pass_end(ex);
        vk_exec_barrier(ex);
        vkCmdClearColorImage(ex->cb, img->image, VK_IMAGE_LAYOUT_GENERAL, &cv, 1, &rng);
    } else {
        int both = (img->aspect & VK_IMAGE_ASPECT_DEPTH_BIT) && (img->aspect & VK_IMAGE_ASPECT_STENCIL_BIT);
        VkClearDepthStencilValue dv = {0, 0};
        if (img->aspect & VK_IMAGE_ASPECT_DEPTH_BIT) dv.depth = p->c.f[0];
        if (img->aspect & VK_IMAGE_ASPECT_STENCIL_BIT) dv.stencil = both ? p->c.u[1] : p->c.u[0];
        vk_exec_pass_end(ex);
        vk_exec_barrier(ex);
        vkCmdClearDepthStencilImage(ex->cb, img->image, VK_IMAGE_LAYOUT_GENERAL, &dv, 1, &rng);
    }
    ex->recorded++;
    vk_texture_gpu_written(t);
}

void vk_exec_op_xfer(VkExec *ex, uint32_t op, const void *payload) {
    switch (op) {
    case OP_COPY_B2B: copy_b2b(ex, payload); break;
    case OP_COPY_B2T: copy_buffer_image(ex, payload, 1); break;
    case OP_COPY_T2B: copy_buffer_image(ex, payload, 0); break;   // p_copy_b2t: src holds the destination address
    case OP_COPY_T2T: copy_t2t(ex, payload); break;
    case OP_CLEAR_TEX: clear_tex(ex, payload); break;
    case OP_SIGNAL_EVENT: signal_event(ex, payload); break;
    case OP_REPORT_COUNTER: report_counter(ex, payload); break;
    case OP_RESET_COUNTER: reset_counter(ex, payload); break;
    case OP_CLEAR_BUF: clear_buf(ex, payload); break;
    case OP_RENDER_ENABLE: ex->render_disabled = !((const p_flag *)payload)->value; break;
    case OP_RENDER_COND:
        ex->render_cond = *(const p_render_cond *)payload;
        ex->has_render_cond = 1;
        ex->render_disabled = !cond_enabled(payload);
        break;
    default: rt_fatal("vk: op %s is not a transfer", nvn_op_name(op));
    }
}
