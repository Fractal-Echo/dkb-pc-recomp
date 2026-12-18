// The op-stream replay of the Vulkan back end. vk_exec.c walks the command
// handles of a submission, keeps render targets, passes, clears and fixed-function state; draws, binds and dispatches
// (vk_exec_draw.c) and copies, counters, events and conditional rendering (vk_exec_xfer.c) plug in through the two
// hooks at the bottom.
// Runs on the submitting thread under vk_sync_submit's lock: no locking inside. The only other threads that walk ops
// are the helpers (vk_spec.h): each translates a part of a long run of draws with a VkExec of its own and the helpers'
// copy of the draw translator (vk_exec_draw_helper.c) with a draw context of its own, reads the shared tables without
// changing them and gives its part up where it would have to.
// The op loop follows MacNativeGames nvn_mtl.m (MIT, Copyright (c) 2026 jhaizhou) and the pass handling LAS Recomp
// (MIT, Copyright (c) 2026 Peiikai); vk_exec.c names the sources.
#pragma once
#include <stdint.h>

#include "gfx.h"
#include "gfx_c0.h"
#include "nvn_api.h"
#include "vk.h"

// Dynamic state the next draw must record (VkExec.dirty). vk_exec_record sets them all at the start of each command
// buffer; the state ops set theirs; vk_exec_draw.c clears what it recorded.
enum {
    VK_EXEC_DIRTY_VIEWPORT = 1 << 0,     // viewports or depth range
    VK_EXEC_DIRTY_SCISSOR = 1 << 1,
    VK_EXEC_DIRTY_DEPTH_BIAS = 1 << 2,   // polygon offset
    VK_EXEC_DIRTY_BLEND_CONST = 1 << 3,
    VK_EXEC_DIRTY_STENCIL = 1 << 4,      // compare and write masks, references
    VK_EXEC_DIRTY_ALL = (1 << 5) - 1,
};

// One render target of OP_SET_RT, resolved to its vk_texture.c image for the current command buffer.
typedef struct {
    const tex_t *tex;                    // payload copy (lives for the run); NULL: no target in this slot
    VkImage image;                       // VK_NULL_HANDLE: no target or not renderable (logged once)
    VkFormat format;                     // view format: the view's when it reinterprets a same-size format
    VkImageViewType view_type;           // 2D, or 2D_ARRAY for more than one layer
    VkImageAspectFlags aspect;
    uint32_t level, base_layer, layers;  // subresource of the view; of a 3D image: depth planes
    uint8_t is3d;                        // a 3D image (colour only), viewed through 2D views of its slices
    uint8_t blocks;                      // a BC image viewed as one texel per block (VkTexImage.block_views)
    uint8_t is_sidecar;                  // target image was swapped to an output-resolution sidecar
    uint32_t width, height, samples;     // extent of that level; with blocks, in blocks
    int32_t nvn_format;                  // NVNformat of the view (VkPipeState.color_fmt / depth_fmt)
    const VkTexImage *img;               // the image (fb_usage, fb_learned)
} VkExecTarget;

// The replay state. One instance lives for the run: NVN state is queue state and carries over from one submission to
// the next, as in MacNativeGames' and LAS Recomp's replays. The "per command buffer" fields are reset by vk_exec_record.
typedef struct VkExec {
    // ---- per command buffer
    VkCommandBuffer cb;                  // being recorded
    uint64_t fence;                      // timeline value the submission signals (vk_completion_add)
    uint64_t submitted_ticks;            // immutable front-end entry tick; valid even when 0, not GPU time
    int recorded;                        // Vulkan commands recorded so far; every handler adds the ones it records
    int in_pass;                         // inside vkCmdBeginRendering
    uint32_t dirty;                      // VK_EXEC_DIRTY_*

    // ---- render targets (OP_SET_RT) and the current pass
    p_set_rt rt;                         // last OP_SET_RT payload (a change ends the open pass); rt.n 0, no depth: none
    int rt_resolved;                   // color[] and depth hold this command buffer's images for rt
    VkExecTarget color[8], depth;        // resolved targets
    uint32_t pass_w, pass_h, pass_layers;            // render area and layer count of the open (or next) pass
    uint32_t pre_guest_w, pre_guest_h;               // unscaled guest pass dimensions prior to sidecar substitution
    int pass_noatt;                                   // the pass has no attachment: its size follows the draws (vk_exec_noatt_dims)
    int skip_shadow;                                  // the pass is left out this frame (DKB_SHADOW_RATE, DKB_CUBEMAP_RATE; resolve_rt)
    VkFormat pass_color[8], pass_depth, pass_stencil; // attachment formats of the pass (VkPipelineRenderingCreateInfo);
                                                      // VK_FORMAT_UNDEFINED: none
    uint32_t pass_ncolor, pass_samples;               // colorAttachmentCount and rasterization samples of the pass

    // ---- fixed-function state (vk_exec.c keeps it; vk_exec_draw.c records it before draws)
    float vp[16][6];                     // OP_VIEWPORTS: x, y, w, h, near, far
    int has_vp;                          // a viewport was set; else the render area
    p_scissor scissor;                   // OP_SCISSOR (scissor 0)
    int has_scissor;                     // a scissor was set; else unbounded
    float depth_range[2];                // OP_DEPTH_RANGE: overrides the viewports' near and far
    uint32_t st_vmask[2], st_wmask[2], st_ref[2];   // OP_STENCIL per face (0 front, 1 back): compare mask, write mask, ref
    float point_size;                    // OP_BIND_STATE kind 6: NVN point size for the support buffer; 0 = never set = 1
    p_poly_offset poly_offset;           // OP_POLY_OFFSET: depth bias factor, units, clamp
    p_prim_restart prim_restart;         // OP_PRIM_RESTART: applied to indexed strip and fan draws (op_draw_idx)
    float blend_color[4];                // OP_BLEND_COLOR
    int64_t copy_stride;                 // OP_COPY_STRIDE: row stride of buffer <-> texture copies (vk_exec_xfer.c)
    dpool_ref tex_pool, samp_pool;       // OP_SET_TEX_POOL, OP_SET_SAMP_POOL, captured by value
    // Pipeline inputs. vk_exec.c writes depth_clamp (OP_DEPTH_CLAMP), raster_discard (OP_RASTER_DISCARD) and, at pass
    // begin, color_fmt, depth_fmt and samples; vk_exec_draw.c owns every other field (shaders, prim, y_flip, state
    // objects, vertex input).
    VkPipeState pipe;

    // ---- vk_exec_draw.c slots (draws, binds, dispatch): left empty by vk_exec.c
    const prog_t *prog;                  // OP_BIND_PROGRAM
    int32_t prog_stages;
    NVNbufferRange vbuf[16];             // OP_BIND_VBUF
    p_bind_buf ubo[6][18], ssbo[6][16];  // OP_BIND_UBO / OP_BIND_SSBO per stage and index
    uint64_t tex[6][128], samp[6][128], img[6][32];   // OP_BIND_TEX / OP_BIND_SAMP / OP_BIND_IMG handles per stage
    uint32_t push[2][NVN2_ROOT_TABLES][NVN2_ROOT_WORDS];   // graphics root 0 (bank 24), compute roots in packed c0
    uint64_t push_set[2][NVN2_ROOT_TABLES];                // words written; used by the graphics blit fallback

    // ---- vk_exec_xfer.c slots (render enable, conditional rendering): left empty by vk_exec.c
    int render_disabled;                 // OP_RENDER_ENABLE false or a failed OP_RENDER_COND: clears and draws skip
    p_render_cond render_cond;           // last OP_RENDER_COND
    int has_render_cond;
    // High-water marks (one past the highest slot bound since state_reset) for graphics stages 0..2, viewports and
    // vertex buffers, so parallel slice snapshots copy only the populated prefix (vk_exec.c par_snap_take).
    uint8_t ubo_hi[3], ssbo_hi[3], tex_hi[3], samp_hi[3], img_hi[3], vp_hi, vbuf_hi;
    uint8_t upscale_stage;               // VkUpscaleStage: PRE / POST / UI under pre-tonemap upscaling

    // ---- internal to vk_exec.c
    void *views;                         // image views created for this command buffer (freed at its fence)
    int nviews, cap_views;
    int barrier_at;                      // recorded right after the last full barrier (-1: none yet)
    int cs_tail;                         // recorded right after the last dispatch or compute barrier, when only
                                         // compute work followed the barrier before it (vk_exec_barrier_cs; -1: none)
    int cs_barrier_at;                   // recorded right after the last compute barrier (-1: none)
    int game_barrier;                    // the game asked for a barrier (OP_BARRIER) since the last dispatch

    // Feedback loops (vk.h VkCtx.feedback, vk_exec_draw.c feedback_prepare). Learned targets are attached in
    // ATTACHMENT_FEEDBACK_LOOP_OPTIMAL_EXT; they stay in it across consecutive passes and go back to GENERAL at the next
    // full barrier that is not a pass begin.
    VkImage fbl_img[9];                  // images in the feedback layout now
    VkImageAspectFlags fbl_aspect[9];
    int nfbl;
    uint32_t fbl_mask;                   // attachments of the open pass in that layout: bit i colour i, bit 8 depth
    uint32_t fb_dirty;                   // attachments of the open pass written by a draw or clear since the pass began
                                         // or the last in-pass barrier
    const void *fb_fs;                   // feedback_scan's memo: fragment shader, texture bind serial, pass serial
    uint32_t fb_serial, fb_pass, fb_sampled;
    uint32_t tex_serial, fs_tex_serial, pipe_serial, pass_serial;    // bumped by texture/image, FS texture, pipe state, and pass begin
    // The draw context of the thread recording into this VkExec (vk_exec_draw.c DrawCtx): the replay thread's for X,
    // helper k's for its part's copy. Last, so the part copies and compares of vk_exec.c (par_join, par_same) skip it.
    struct DrawCtx *draw;
} VkExec;

typedef void (*VkExecWorkFn)(VkExec *ex, void *context);
// Synchronous CPU recording from the submit callback above: no nested submission/replay and no other queue owner.
int vk_exec_record_work(VkCommandBuffer cb, uint64_t fence, uint64_t submitted_ticks,
                        VkExecWorkFn work, void *context);
// Reset a validated selected pointer list in replay order. Returns 0 without record writes on invalid input.
int vk_exec_reset_indirect(VkExec *ex, uint64_t list_addr, uint32_t descriptor_bytes, int64_t first, int64_t count);

// Begins dynamic rendering with the current targets unless a pass is open (a full memory barrier precedes it). Call
// before a draw or an attachment clear.
void vk_exec_pass_begin(VkExec *ex);
// Ends the open pass (no-op without one) and marks its targets GPU-written. Call before copies and dispatches.
void vk_exec_pass_end(VkExec *ex);
// Resolves ex->rt to color[] and depth when not yet resolved for the current pass (smaa_bypass_draw reads color[0]).
void vk_exec_resolve_targets(VkExec *ex);

typedef struct {
    int active;
    uint64_t frame;
    uint32_t teardown_gen;
    uint32_t scene_gen;
    uint64_t scene_addr;
    uint64_t post_epoch;
    VkImage scene_image;
    VkFormat scene_format;
    VkImage depth_image;
    VkFormat depth_format;
    VkImageAspectFlags depth_aspect;
    VkImageUsageFlags depth_usage;
    uint32_t depth_w, depth_h, depth_level, depth_layer;
    uint32_t in_w, in_h;
    uint32_t out_w, out_h;
    VkTexImage hdr_out;
} VkPreTonemapInfo;
const VkPreTonemapInfo *vk_exec_pre_tonemap(const VkExec *ex);
int vk_exec_pre_tonemap_armed(void);
void vk_exec_pre_tonemap_note_ui(void);
void vk_exec_pre_tonemap_exit_log(void);
void vk_exec_draw_reset_dof2(void);
void vk_exec_draw_replay_dof2(VkExec *ex);
void vk_exec_draw_fallback_dof2(VkExec *ex);
// Full memory barrier (all commands, all memory); ends the open pass first. Copies and dispatches order themselves with
// it. Skipped when nothing was recorded since the last one.
void vk_exec_barrier(VkExec *ex);
// vk_texture.c (DKB_TEX_ALIAS): commands that must run at the replay's current position. vk_exec_inline_begin returns
// the command buffer being recorded after a full barrier (an open pass is ended; *reopen says so), or VK_NULL_HANDLE
// when this thread is not recording a replay. vk_exec_inline_end begins the pass again when it was open.
// vk_exec_inline_buffer: a device buffer for transfers, destroyed when the submission completes.
VkCommandBuffer vk_exec_inline_begin(int *reopen);
// Ordered GPU-visible read during active replay. Requires one contiguous mapping, four-byte alignment and size
// from 4 bytes through 8 MiB. Submits/waits the prefix and continues recording; never dereferences a guest address.
int vk_exec_read_buffer(VkExec *ex, uint64_t addr, uint64_t size, void *out);
void vk_exec_inline_end(int reopen);
// vk_exec_draw.c: forget what the command buffer being recorded has bound (pipeline, sets, dynamic state, vertex
// buffers) in ex's draw context: the replay continues in a new one (vk_sync_split).
void vk_exec_draw_new_cb(VkExec *ex);
// Parallel passes (vk_exec.c par_start): vk_exec_par_hazard, on a thread recording a slice, marks that the slice
// needed something only the primary may do (the call is then dropped and the pass's targets are not sliced again).
void vk_exec_par_hazard(void);
// DKB_PAR_FB (vk_exec.c par_hazards), vk_exec_draw.c feedback_prepare: 1 around a feedback restart, so that a slice's
// hazards from it alone are told apart from the others.
void vk_exec_par_fb_site(int on);
// DKB_PAR_FB (vk_exec.c par_fb_check), replay thread: attachments the next draw's fragment shader samples (0x1ff: not
// known yet), and a superset of those it writes.
uint32_t vk_exec_draw_fb_sampled(VkExec *ex);
uint32_t vk_exec_draw_fb_writes(VkExec *ex, uint32_t need);
// The barrier before a dispatch, or the game's barrier (OP_BARRIER): when only compute work (dispatches, and the
// copies their bindings record) was recorded since the last barrier, a compute-to-compute barrier, which needs no
// flush of the colour and depth caches; else vk_exec_barrier. vk_exec_note_dispatch, right after a dispatch, notes
// that it was compute work.
void vk_exec_barrier_cs(VkExec *ex);
void vk_exec_note_dispatch(VkExec *ex);
// The barrier before a direct dispatch: vk_exec_barrier_cs, or with DKB_CS_BARRIER=game none at all when only compute
// work came since the last barrier and the game asked for none since the last dispatch (1 returned). Counts both kinds
// for the perf trace.
int vk_exec_dispatch_barrier(VkExec *ex);
// As vk_exec_par_hazard for a draw whose effect depends on the order of draws across slices (a storage buffer write):
// the pass's targets are not sliced again from the next pass on.
void vk_exec_par_order_hazard(void);
// A slice's draw needs the depth twin of texture id (of the pool it samples), which its pass's snapshot has none of:
// the draw samples the colour image, and par_start copies the twin before the target set's next sliced pass.
void vk_exec_par_twin(uint32_t id);
// The replay thread copied the depth twin of texture id for ex's open pass, which is not sliced: the target set learns
// it as a slice's miss would teach it, so that its first sliced pass already has the twin.
void vk_exec_par_twin_seen(struct VkExec *ex, uint32_t id);
// The walk (the submitting thread outside a slice) has a pass end held back whose slices are not all recorded yet
// (vk_exec.c par_defer); vk_exec_held_wait waits for them, recording none itself. For the texture cache's barrier
// (vk_texture.c hold_barrier), which lets every lock the slices take go first.
int vk_exec_held_pending(void);
void vk_exec_held_wait(void);
int vk_exec_oq_begin_outside(VkExec *ex, VkQueryControlFlags *flags, int *open);   // vk_exec_xfer.c, sliced passes
int vk_exec_oq_sliceable(void);   // vk_exec_xfer.c: no query counting, or the device inherits queries
void vk_exec_oq_pass_ended(VkExec *ex);
VkBuffer vk_exec_inline_buffer(VkDeviceSize size);
// vk_exec.c: the stand-in a 3D BC render target is drawn through goes with its image (vk_exec_image_gone).
void vk_exec_bc_gone(VkImage image);
// Scissor 0 clipped to the render area of the open pass; extent 0: nothing to draw.
VkRect2D vk_exec_scissor(const VkExec *ex);
void vk_exec_noatt_dims(const VkExec *ex, uint32_t *w, uint32_t *h);   // pass size when no attachment is set
// 1: every target of the current pass (any 1: at least one) was rendered in the previous presented frame (per-frame
// targets); 0 otherwise, or when the pass has none.
int vk_exec_targets_recent(VkExec *ex, int any);
// The current pass's targets with their formats, extents and the frames they were last rendered in (diagnostics).
void vk_exec_targets_describe(VkExec *ex, char *buf, size_t cap);

// upscaler = dlss (vk_dlss.c), from vk_exec_draw.c. vk_dlss_scene_draw: a draw about to be recorded with a depth
// target; it notes the scene's depth and camera for the frame's evaluation and returns 1 once the pass is settled
// (captured or ineligible for any draw of the pass), or 0 when a later draw in the pass may still bind the camera.
// vk_dlss_jitter: sets j (pixels) to the viewport offset of draws into depth when it is the scene depth DLSS last ran
// on; j stays as it is otherwise. vk_dlss_image_gone: image is being destroyed (vk_exec_image_gone). On a helper thread
// (vk_spec.h) the first two note into a slot of that helper's part: vk_dlss_part_begin empties helper k's when the
// replay thread launches its part, and vk_dlss_part_taken makes its notes the frame's when the part is taken
// (vk_exec.c par_launch, par_join).
int vk_dlss_scene_draw(const VkExec *ex);
void vk_dlss_jitter(VkImage depth, float j[2]);
// The jitter of a sliced pass's draws: vk_dlss_jitter_take on the replay thread where the pass begins (vk_exec.c
// par_start), vk_dlss_jitter_view on a thread recording one of its slices (par_record; NULL after), whose
// vk_dlss_jitter calls then answer from it, so a slice recorded after the frame's evaluation keeps its pass's offset.
typedef struct { VkImage depth; int on; float j[2]; } VkDlssJitterView;
void vk_dlss_jitter_take(VkImage depth, VkDlssJitterView *v);
void vk_dlss_jitter_view(const VkDlssJitterView *v);
void vk_dlss_part_begin(int k);
void vk_dlss_part_taken(int k);
void vk_dlss_image_gone(VkImage image);

// DKB_TRACE=gfx: replay counters of the current frame, logged and reset at each present (vk_exec_frame_log). The
// struct is the back end's (gfx.h GfxExecFrame), since the flight recorder reads it through GfxBackend.exec_frame.
typedef GfxExecFrame VkExecFrame;
extern VkExecFrame vk_exec_frame;
// DKB_REPLAY_PAR=check: a digest per draw of what a translator bound and recorded for it, VK_EXEC_DIG_W words: the
// image views, their samplers, their layouts, the ranges of the uniform buffers, those buffers and their offsets where
// both translators resolve to the same one, the bytes of the ones each translator filled itself, the ranges and the
// buffers of the storage buffers, the pipeline with its layout and dynamic state, the vertex and index buffers, the
// commands recorded.
// _begin starts the list, _draw closes a draw's entry (called before the next draw), _end closes the last and returns
// the list. Each draw context has its own: the list of ex->draw.
#define VK_EXEC_DIG_W 11
void vk_exec_draw_digest_begin(const VkExec *ex);
void vk_exec_draw_digest_draw(const VkExec *ex);
uint32_t vk_exec_draw_digest_end(const VkExec *ex, const uint64_t **d);
void vk_exec_frame_written(const tex_t *t);                    // vk_texture_gpu_written: t rendered or copied into
uint64_t vk_exec_recording_fence(void);                        // fence of the submission this thread records, else 0
void vk_exec_frame_log(const tex_t *presented, uint64_t frame);
// Running totals since the start: draws and dispatches the replay walked, and descriptor pools taken by command buffers
// (spare or new) and created. Replay thread (DKB_TRACE=perf, vk_sync.c).
uint64_t vk_exec_draws_total(void);
void vk_exec_pool_counts(uint64_t *created, uint64_t *taken);

// DKB_DUMP=<frame> (vk_dump.c): between presents frame-1 and frame, every pass's targets and every dispatch's storage
// images are copied out and written as PNGs to DKB_DUMP_DIR (default "dump"), with passes.txt (targets, pipelines,
// textures, samplers) and images.txt (per image value statistics). The hooks run only when vk_dump_armed is set.
extern int vk_dump_armed;
void vk_dump_init(void);                 // reads the environment; vk_exec_record's first call
void vk_dump_pass_end(VkExec *ex);       // after vkCmdEndRendering
void vk_dump_draw(VkExec *ex, const VkPipeState *s, VkPipeline p, const VkPipeInfo *info);   // after a draw's binds
void vk_dump_dispatch(VkExec *ex, const GfxShader *cs, VkPipeline p, const VkPipeInfo *info, const p_dispatch *d);
void vk_dump_copy(VkExec *ex, uint32_t op, const void *payload);   // before a copy or texture clear is replayed
void vk_dump_present(uint64_t frame);    // vk_be_present: waits for the dump frame's copies and closes the logs

// c0, the NVN driver constant bank of one stage (vk_exec_draw.c; DKB_FIX_C0=0 binds zeros instead): bank is
// VK_C0_BYTES, stage an NVN stage (0 vertex, 1 fragment, 5 compute), ssbo and ubo the 16 bound slots of that stage.
#define VK_C0_BYTES GFX_C0_BYTES
void vk_c0_fill(uint8_t bank[VK_C0_BYTES], int stage, const p_bind_buf ssbo[16], const p_bind_buf ubo[16],
                const uint32_t dispatch[3], uint32_t base_instance);

// Handler hooks. vk_exec.c defines both WEAK: they stop with rt_fatal naming the op.
// vk_exec_draw.c: OP_DRAW, OP_DRAW_IDX, OP_DISPATCH, OP_BIND_* (program, state, vattr, vstream, vbuf, ubo, ssbo, tex,
// samp, img), OP_UPDATE_UB, OP_DRAW_IDX_IND, OP_DISPATCH_IND. payload: nvn_op_payload of the record.
void vk_exec_op_draw(VkExec *ex, uint32_t op, const void *payload);
// Issue 309: a one-shot draw (vk_exec_draw.c prepare_draw) is about to wait for its shader or pipeline. On the replay
// thread's own context, vk_exec.c vk_exec_lookahead walks the submission's next ops (256 draws at most) on a scratch
// copy of the replay state and hands each to vk_exec_draw_prefetch (vk_exec_draw.c), which queues the builds of those
// draws' missing pipelines, so the workers build them while this draw waits. Neither one records anything or changes
// ex.
void vk_exec_lookahead(VkExec *ex);
void vk_exec_draw_prefetch(VkExec *ex, uint32_t op, const void *payload);
// DKB_DRAW_MERGE (vk_exec_draw.c): ops[0..n) are the ops from an indexed draw on, in replay order. When they start a
// run of draws that differ only in uniform block c4, the run is replayed here, as one instanced draw when it can be,
// and the return is the ops replayed (*draws: the draws among them); 0: the caller replays ops[0]. merge_on: the
// knob is on for this draw (DKB_DRAW_MERGE=ab alternates it), so that callers gather the ops only then.
int vk_exec_draw_merge(VkExec *ex, const op_hdr *const *ops, int n, int *draws);
int vk_exec_draw_merge_on(void);
// The aspect a sampled view of img reads (vk_exec_draw.c get_view): stencil for a view in STENCIL depth-stencil mode.
VkImageAspectFlags vk_exec_view_aspect(const VkTexImage *img, const view_t *v, int hv);
VkImageView vk_exec_target_view(const VkTexImage *img, VkFormat format, VkImageViewType type, uint32_t aspect,
                                uint32_t level, uint32_t base, uint32_t layers, int blocks);   // kept for the image's life
// vk_exec_xfer.c: OP_COPY_B2B, OP_COPY_B2T, OP_COPY_T2B, OP_COPY_T2T, OP_CLEAR_TEX, OP_SIGNAL_EVENT, OP_REPORT_COUNTER,
// OP_RESET_COUNTER, OP_RENDER_ENABLE, OP_RENDER_COND, OP_CLEAR_BUF.
void vk_exec_op_xfer(VkExec *ex, uint32_t op, const void *payload);
// vk_exec_xfer.c, samples-passed counting: a draw about to be recorded in the open pass (begins an occlusion query
// when counting and none is active), and the open pass about to end (ends the active query).
void vk_exec_oq_draw(VkExec *ex);
void vk_exec_oq_pass_end(VkExec *ex);
// vk_exec_draw.c gs_flush: the geometry fallback draws held for one end of the pass (DKB_GS_BATCH), and their end.
int vk_exec_gs_pending(VkExec *ex);
void vk_exec_gs_flush(VkExec *ex);
int vk_exec_oq_idle(void);   // no draw is being counted: a helper part records no query

// ---- the helper threads' draws (vk_spec.h)
// A helper thread runs vk_exec_op_draw and the vk_exec_draw_digest_* calls like the replay thread, on a VkExec whose
// draw context is its own (VkExec.draw; vk_exec_draw.c, the end of the file); these entry points pass such a VkExec
// on to the helpers' copy of the translator (vk_exec_draw_helper.c). What exists once is the replay thread's: a
// helper makes no stand-in (vk_exec_draw_storage_standin with create 0 only looks one up), but a view of a registered
// texture that is missing is created in the one cache, under the texture lock, as the replay thread would at the same
// draw.
VkImageView vk_exec_draw_storage_standin(int di, VkFormat fmt, int create);
// Forgets every shortcut that assumes the VkExec the translator saw last: the replay goes on from another one (the
// helper's state at a join, the replay thread's at a launch), in ex's draw context. Includes vk_exec_draw_new_cb.
void vk_exec_draw_rebase(VkExec *ex);
// The replay thread's draw context, which VkExec.draw of its state points at.
struct DrawCtx *vk_exec_draw_main(void);
// Replay thread, helper k idle: readies helper k's draw context for a part (made the first time; it takes the inline
// uniform updates noted so far) and returns it, for the VkExec.draw of the helper's copy. NULL: no part now (no
// stand-ins yet).
struct DrawCtx *vk_exec_draw_helper_begin(int k);
// Helper k's counters of its part (its context's), added to vk_exec_frame when the part is taken.
VkExecFrame *vk_exec_draw_helper_frame(int k);

// ---- the threads that record slices of parallel passes (vk_exec.c par_record)
// Recording thread k (0 the submitting thread, 1 and up the workers) replays its slices into a VkExec whose draw context
// is vk_exec_draw_slice_ctx(k), so they run the helpers' copy of the translator. _begin, on the submitting thread at a
// sliced pass's start, makes the contexts of threads 0 to threads-1 that do not exist yet and copies the inline uniform
// updates noted so far into snapshot snap (one of VK_EXEC_UPD_SNAPS), which a recording thread points its context at
// (vk_exec_draw_slice_view) before each slice of that pass: slices of an earlier pass may still be recorded meanwhile
// (vk_exec.c par_defer); -1 makes the contexts only. _end, while no slice is being recorded, adds their frame counters
// to vk_exec_frame.
#define VK_EXEC_UPD_SNAPS 8
void vk_exec_draw_slices_begin(int threads, int snap);
struct DrawCtx *vk_exec_draw_slice_ctx(int k);
void vk_exec_draw_slice_view(struct DrawCtx *c, int snap);
void vk_exec_draw_slices_end(int threads);
// Inline bind collection (vk_exec.c par_bind_op): inline_ok is 0 when draw profiling counts bind ops in
// vk_exec_op_draw; binds_dirty bumps ex's draw context bind_gen and ssbo_serial once when a sliced collection ends.
int vk_exec_draw_inline_ok(const VkExec *ex);
void vk_exec_draw_binds_dirty(VkExec *ex);
// Depth twins of a sliced pass (vk_exec_draw.c twin_prepare): a slice cannot end its pass to copy one. _copy, in
// vk_exec.c par_start before the pass begins, copies the twins of the n texture ids ids of ex's texture pool that the
// target set's slices needed before (the attachments of ex's targets excepted) and returns how many it copied; bit i of
// *gone is set when ids[i] no longer names a texture that needs a twin; _snap,
// once the pass is open, stamps them with its serial and copies their views into snapshot snap, which the pass's slices
// read (vk_exec_draw_slice_view) while the replay thread copies twins for later passes.
int vk_exec_draw_twins_copy(struct VkExec *ex, const uint32_t *ids, int n, uint32_t *gone);
void vk_exec_draw_twins_snap(struct VkExec *ex, int snap, int copied);

// Pre-filter for pre_dlss_scan (vk_exec.c): 0 if prog is known not to be a compute upscaler candidate (no CS stage or
// its cached compute pipeline bindings do not match 1 sampled texture at slot 0 and 1 written image at slot 1).
int vk_exec_draw_cs_upscaler_candidate(const prog_t *prog);
