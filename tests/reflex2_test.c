// Offline unit tests for runtime/reflex2_math.h (NGX Feature 15 ABI constants and look-warp camera math).
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "reflex2_math.h"

static int approx(double a, double b, double eps) { return fabs(a - b) <= eps; }

static void mul_row4(const double v[4], const double m[16], double out[4]) {
    for (int j = 0; j < 4; j++)
        out[j] = v[0] * m[0 * 4 + j] + v[1] * m[1 * 4 + j] + v[2] * m[2 * 4 + j] + v[3] * m[3 * 4 + j];
}

static void test_abi_constants(void) {
    assert(REFLEX2_NGX_FEATURE_LATEWARP == 15);
    assert(strcmp(REFLEX2_PARAM_CREATE_WIDTH, "Latewarp.Output.Width") == 0);
    assert(strcmp(REFLEX2_PARAM_CREATE_HEIGHT, "Latewarp.Output.Height") == 0);
    assert(strcmp(REFLEX2_PARAM_CREATION_NODE_MASK, "CreationNodeMask") == 0);
    assert(strcmp(REFLEX2_PARAM_VISIBILITY_NODE_MASK, "VisibilityNodeMask") == 0);

    assert(strcmp(REFLEX2_PARAM_OUTPUT, "Output") == 0);
    assert(strcmp(REFLEX2_PARAM_HUDLESS, "Latewarp.HudlessColor") == 0);
    assert(strcmp(REFLEX2_PARAM_DEPTH, "Depth") == 0);
    assert(strcmp(REFLEX2_PARAM_MOTION_VECTORS, "MotionVectors") == 0);
    assert(strcmp(REFLEX2_PARAM_BACKBUFFER, "Latewarp.Backbuffer") == 0);
    assert(strcmp(REFLEX2_PARAM_UI_ALPHA, "Latewarp.UIColorAlpha") == 0);
    assert(strcmp(REFLEX2_PARAM_NO_WARP_MASK, "Latewarp.NoWarpMask") == 0);
    assert(strcmp(REFLEX2_PARAM_MATRIX_BUFFER, "Latewarp.MatrixBuffer") == 0);

    assert(strcmp(REFLEX2_PARAM_OUTPUT_BASE_X, "Latewarp.Output.Subrect.Base.X") == 0);
    assert(strcmp(REFLEX2_PARAM_OUTPUT_BASE_Y, "Latewarp.Output.Subrect.Base.Y") == 0);
    assert(strcmp(REFLEX2_PARAM_OUTPUT_WIDTH, "Latewarp.Output.Subrect.Width") == 0);
    assert(strcmp(REFLEX2_PARAM_OUTPUT_HEIGHT, "Latewarp.Output.Subrect.Height") == 0);

    assert(strcmp(REFLEX2_PARAM_HUDLESS_BASE_X, "Latewarp.HudlessColor.Subrect.Base.X") == 0);
    assert(strcmp(REFLEX2_PARAM_HUDLESS_BASE_Y, "Latewarp.HudlessColor.Subrect.Base.Y") == 0);
    assert(strcmp(REFLEX2_PARAM_HUDLESS_WIDTH, "Latewarp.HudlessColor.Subrect.Width") == 0);
    assert(strcmp(REFLEX2_PARAM_HUDLESS_HEIGHT, "Latewarp.HudlessColor.Subrect.Height") == 0);

    assert(strcmp(REFLEX2_PARAM_DEPTH_BASE_X, "Latewarp.Depth.Subrect.Base.X") == 0);
    assert(strcmp(REFLEX2_PARAM_DEPTH_BASE_Y, "Latewarp.Depth.Subrect.Base.Y") == 0);
    assert(strcmp(REFLEX2_PARAM_DEPTH_WIDTH, "Latewarp.Depth.Subrect.Width") == 0);
    assert(strcmp(REFLEX2_PARAM_DEPTH_HEIGHT, "Latewarp.Depth.Subrect.Height") == 0);

    assert(strcmp(REFLEX2_PARAM_MV_BASE_X, "Latewarp.MV.Subrect.Base.X") == 0);
    assert(strcmp(REFLEX2_PARAM_MV_BASE_Y, "Latewarp.MV.Subrect.Base.Y") == 0);
    assert(strcmp(REFLEX2_PARAM_MV_WIDTH, "Latewarp.MV.Subrect.Width") == 0);
    assert(strcmp(REFLEX2_PARAM_MV_HEIGHT, "Latewarp.MV.Subrect.Height") == 0);

    assert(strcmp(REFLEX2_PARAM_BB_BASE_X, "Latewarp.Backbuffer.Subrect.Base.X") == 0);
    assert(strcmp(REFLEX2_PARAM_BB_BASE_Y, "Latewarp.Backbuffer.Subrect.Base.Y") == 0);
    assert(strcmp(REFLEX2_PARAM_BB_WIDTH, "Latewarp.Backbuffer.Subrect.Width") == 0);
    assert(strcmp(REFLEX2_PARAM_BB_HEIGHT, "Latewarp.Backbuffer.Subrect.Height") == 0);

    assert(strcmp(REFLEX2_PARAM_UI_BASE_X, "Latewarp.UIColorAlpha.Subrect.Base.X") == 0);
    assert(strcmp(REFLEX2_PARAM_UI_BASE_Y, "Latewarp.UIColorAlpha.Subrect.Base.Y") == 0);
    assert(strcmp(REFLEX2_PARAM_UI_WIDTH, "Latewarp.UIColorAlpha.Subrect.Width") == 0);
    assert(strcmp(REFLEX2_PARAM_UI_HEIGHT, "Latewarp.UIColorAlpha.Subrect.Height") == 0);

    assert(strcmp(REFLEX2_PARAM_NOWARP_BASE_X, "Latewarp.NoWarpMask.Subrect.Base.X") == 0);
    assert(strcmp(REFLEX2_PARAM_NOWARP_BASE_Y, "Latewarp.NoWarpMask.Subrect.Base.Y") == 0);
    assert(strcmp(REFLEX2_PARAM_NOWARP_WIDTH, "Latewarp.NoWarpMask.Subrect.Width") == 0);
    assert(strcmp(REFLEX2_PARAM_NOWARP_HEIGHT, "Latewarp.NoWarpMask.Subrect.Height") == 0);

    assert(strcmp(REFLEX2_PARAM_JITTER_X, "Jitter.Offset.X") == 0);
    assert(strcmp(REFLEX2_PARAM_JITTER_Y, "Jitter.Offset.Y") == 0);
    assert(strcmp(REFLEX2_PARAM_DEPTH_INVERTED, "Latewarp.DepthInverted") == 0);
    assert(strcmp(REFLEX2_PARAM_IS_RENDERED, "Latewarp.IsRenderedFrame") == 0);
    assert(strcmp(REFLEX2_PARAM_EVAL_FLAGS, "Latewarp.EvalFlags") == 0);
    assert(strcmp(REFLEX2_PARAM_FRAME_ID, "Latewarp.FrameID") == 0);
    assert(strcmp(REFLEX2_PARAM_PREMULTIPLY_UI, "Latewarp.UsePremultiplyUIAlpha") == 0);

    assert(strcmp(REFLEX2_PARAM_W2V, "Latewarp.WorldToViewMatrix") == 0);
    assert(strcmp(REFLEX2_PARAM_V2C, "Latewarp.ViewToClipMatrix") == 0);
    assert(strcmp(REFLEX2_PARAM_PREV_W2V, "Latewarp.PrevRenderedWorldToViewMatrix") == 0);
    assert(strcmp(REFLEX2_PARAM_PREV_V2C, "Latewarp.PrevRenderedViewToClipMatrix") == 0);
}

static void make_gl_proj(float zn, float zf, float fovy_rad, float aspect, float out[16]) {
    float fy = 1.0f / tanf(0.5f * fovy_rad);
    float fx = fy / aspect;
    memset(out, 0, 16 * sizeof(float));
    out[0] = fx;
    out[5] = fy;
    out[10] = -(zf + zn) / (zf - zn);
    out[11] = -(2.0f * zf * zn) / (zf - zn);
    out[14] = -1.0f;
}

static void test_convert_camera(void) {
    float proj[16];
    make_gl_proj(0.5f, 200.0f, 1.0f, 16.0f / 9.0f, proj);
    // Non-origin camera translated to world eye = (10, -4, 7), identity orientation:
    // Column-vector view = [I | -eye].
    const float view[12] = {
        1.0f, 0.0f, 0.0f, -10.0f,
        0.0f, 1.0f, 0.0f,   4.0f,
        0.0f, 0.0f, 1.0f,  -7.0f,
    };

    double w2v[16], v2c[16];
    assert(reflex2_convert_camera(view, proj, w2v, v2c) == 1);

    // Row-vector WorldToView maps eye position to view origin (0, 0, 0, 1).
    double eye_w[4] = {10.0, -4.0, 7.0, 1.0}, eye_v[4];
    mul_row4(eye_w, w2v, eye_v);
    assert(approx(eye_v[0], 0.0, 1e-6) && approx(eye_v[1], 0.0, 1e-6) &&
           approx(eye_v[2], 0.0, 1e-6) && approx(eye_v[3], 1.0, 1e-6));

    // Vulkan depth range [0, 1]: view (0, 0, -zn, 1) -> z/w == 0; (0, 0, -zf, 1) -> z/w == 1.
    double near_v[4] = {0.0, 0.0, -0.5, 1.0}, far_v[4] = {0.0, 0.0, -200.0, 1.0};
    double near_c[4], far_c[4];
    mul_row4(near_v, v2c, near_c);
    mul_row4(far_v, v2c, far_c);
    assert(approx(near_c[2] / near_c[3], 0.0, 1e-5));
    assert(approx(far_c[2] / far_c[3], 1.0, 1e-5));

    // Reject non-perspective, non-orthonormal view, and NaN/Inf.
    float bad_proj[16];
    memcpy(bad_proj, proj, sizeof bad_proj);
    bad_proj[14] = 0.0f;
    bad_proj[15] = 1.0f;
    assert(reflex2_convert_camera(view, bad_proj, w2v, v2c) == 0);

    memcpy(bad_proj, proj, sizeof bad_proj);
    bad_proj[0] = 0.0f;
    assert(reflex2_convert_camera(view, bad_proj, w2v, v2c) == 0);

    memcpy(bad_proj, proj, sizeof bad_proj);
    bad_proj[11] = 1.0f;
    assert(reflex2_convert_camera(view, bad_proj, w2v, v2c) == 0);

    memcpy(bad_proj, proj, sizeof bad_proj);
    bad_proj[5] = NAN;
    assert(reflex2_convert_camera(view, bad_proj, w2v, v2c) == 0);

    float bad_view[12];
    memcpy(bad_view, view, sizeof bad_view);
    bad_view[0] = 2.0f;
    assert(reflex2_convert_camera(bad_view, proj, w2v, v2c) == 0);

    memcpy(bad_view, view, sizeof bad_view);
    bad_view[3] = INFINITY;
    assert(reflex2_convert_camera(bad_view, proj, w2v, v2c) == 0);
}

static void test_apply_look_delta(void) {
    // Construct a camera at world eye = (12, 5, -8) pitched up by 15 degrees and yawed by 30 degrees,
    // constructed with zero roll (right = normalize(forward x worldUp)).
    const double yaw0 = 0.5235987755982989;
    const double pitch0 = 0.2617993877991494;
    const double eye[3] = {12.0, 5.0, -8.0};

    double fwd[3] = {sin(yaw0) * cos(pitch0), sin(pitch0), -cos(yaw0) * cos(pitch0)};
    double rgt[3] = {cos(yaw0), 0.0, sin(yaw0)};
    double up[3] = {
        rgt[1] * fwd[2] - rgt[2] * fwd[1],
        rgt[2] * fwd[0] - rgt[0] * fwd[2],
        rgt[0] * fwd[1] - rgt[1] * fwd[0],
    };
    float view3x4[12] = {
        (float)rgt[0], (float)rgt[1], (float)rgt[2],
        (float)-(rgt[0] * eye[0] + rgt[1] * eye[1] + rgt[2] * eye[2]),
        (float)up[0], (float)up[1], (float)up[2],
        (float)-(up[0] * eye[0] + up[1] * eye[1] + up[2] * eye[2]),
        (float)-fwd[0], (float)-fwd[1], (float)-fwd[2],
        (float)(fwd[0] * eye[0] + fwd[1] * eye[1] + fwd[2] * eye[2]),
    };
    float proj[16];
    make_gl_proj(1.0f, 100.0f, 1.0f, 1.0f, proj);
    double w2v[16], v2c[16], target[16];
    assert(reflex2_convert_camera(view3x4, proj, w2v, v2c) == 1);

    // Zero delta returns identical matrix.
    assert(reflex2_apply_look_delta(w2v, 0.0, 0.0, target) == 1);
    assert(memcmp(w2v, target, sizeof w2v) == 0);

    // Out-of-bounds or NaN delta fails closed and copies rendered_w2v unchanged.
    assert(reflex2_apply_look_delta(w2v, 0.85, 0.0, target) == 0);
    assert(memcmp(w2v, target, sizeof w2v) == 0);
    assert(reflex2_apply_look_delta(w2v, 0.0, -0.85, target) == 0);
    assert(memcmp(w2v, target, sizeof w2v) == 0);
    assert(reflex2_apply_look_delta(w2v, NAN, 0.0, target) == 0);
    assert(memcmp(w2v, target, sizeof w2v) == 0);

    // Combined yaw + pitch preserves eye position and horizon levelness (world +Y stays X == 0 in view space).
    assert(reflex2_apply_look_delta(w2v, 0.12, 0.08, target) == 1);
    double eye_w[4] = {eye[0], eye[1], eye[2], 1.0}, eye_v[4];
    mul_row4(eye_w, target, eye_v);
    assert(approx(eye_v[0], 0.0, 1e-4) && approx(eye_v[1], 0.0, 1e-4) &&
           approx(eye_v[2], 0.0, 1e-4) && approx(eye_v[3], 1.0, 1e-5));
    double world_y[4] = {0.0, 1.0, 0.0, 0.0}, view_world_y[4];
    mul_row4(world_y, target, view_world_y);
    assert(approx(view_world_y[0], 0.0, 1e-4));

    // Sign check on an identity view: +dyaw shifts forward point (0,0,-10) left (x' < 0);
    // +dpitch shifts forward point down in view space (y' < 0).
    const float id_view[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    double id_w2v[16], p_yaw[16], p_pitch[16];
    assert(reflex2_convert_camera(id_view, proj, id_w2v, v2c) == 1);

    const double fwd_pt[4] = {0.0, 0.0, -10.0, 1.0};
    double out_pt[4];
    assert(reflex2_apply_look_delta(id_w2v, 0.1, 0.0, p_yaw) == 1);
    mul_row4(fwd_pt, p_yaw, out_pt);
    assert(out_pt[0] < -0.5 && approx(out_pt[1], 0.0, 1e-6));

    assert(reflex2_apply_look_delta(id_w2v, 0.0, 0.1, p_pitch) == 1);
    mul_row4(fwd_pt, p_pitch, out_pt);
    assert(approx(out_pt[0], 0.0, 1e-6) && out_pt[1] < -0.5);
}

static void test_look_delta_rad(void) {
    const double r[2] = {10.0, 20.0};
    const double n[2] = {13.0, 22.0};
    const double deg2rad = 3.14159265358979323846 / 180.0;
    double dyaw = 0.0, dpitch = 0.0;

    int inv00[2] = {0, 0};
    reflex2_look_delta_rad(r, n, inv00, &dyaw, &dpitch);
    assert(approx(dyaw, 3.0 * deg2rad, 1e-12));
    assert(approx(dpitch, -2.0 * deg2rad, 1e-12));

    int inv10[2] = {1, 0};
    reflex2_look_delta_rad(r, n, inv10, &dyaw, &dpitch);
    assert(approx(dyaw, -3.0 * deg2rad, 1e-12));
    assert(approx(dpitch, -2.0 * deg2rad, 1e-12));

    int inv01[2] = {0, 1};
    reflex2_look_delta_rad(r, n, inv01, &dyaw, &dpitch);
    assert(approx(dyaw, 3.0 * deg2rad, 1e-12));
    assert(approx(dpitch, 2.0 * deg2rad, 1e-12));
}

int main(void) {
    test_abi_constants();
    test_convert_camera();
    test_apply_look_delta();
    test_look_delta_rad();
    puts("reflex2_test: ok");
    return 0;
}
