// SPDX-License-Identifier: GPL-3.0-or-later
// Pure math and NGX Feature 15 (nvngx_latewarp.dll v310.7.0) ABI constants for NVIDIA Reflex 2 Frame Warp.
// Kept free of Vulkan and host state so offline unit tests can exercise camera math and parameter names directly.
#pragma once
#include <math.h>
#include <stddef.h>
#include <string.h>

#define REFLEX2_NGX_FEATURE_LATEWARP 15

// Verified against nvngx_latewarp.dll v310.7.0 CreateFeature / EvaluateFeature.
#define REFLEX2_PARAM_CREATE_WIDTH          "Latewarp.Output.Width"
#define REFLEX2_PARAM_CREATE_HEIGHT         "Latewarp.Output.Height"
#define REFLEX2_PARAM_CREATION_NODE_MASK    "CreationNodeMask"
#define REFLEX2_PARAM_VISIBILITY_NODE_MASK  "VisibilityNodeMask"

#define REFLEX2_PARAM_OUTPUT                "Output"
#define REFLEX2_PARAM_HUDLESS               "Latewarp.HudlessColor"
#define REFLEX2_PARAM_DEPTH                 "Depth"
#define REFLEX2_PARAM_MOTION_VECTORS        "MotionVectors"
#define REFLEX2_PARAM_BACKBUFFER            "Latewarp.Backbuffer"
#define REFLEX2_PARAM_UI_ALPHA              "Latewarp.UIColorAlpha"
#define REFLEX2_PARAM_NO_WARP_MASK          "Latewarp.NoWarpMask"
#define REFLEX2_PARAM_MATRIX_BUFFER         "Latewarp.MatrixBuffer"

#define REFLEX2_PARAM_OUTPUT_BASE_X         "Latewarp.Output.Subrect.Base.X"
#define REFLEX2_PARAM_OUTPUT_BASE_Y         "Latewarp.Output.Subrect.Base.Y"
#define REFLEX2_PARAM_OUTPUT_WIDTH          "Latewarp.Output.Subrect.Width"
#define REFLEX2_PARAM_OUTPUT_HEIGHT         "Latewarp.Output.Subrect.Height"

#define REFLEX2_PARAM_HUDLESS_BASE_X        "Latewarp.HudlessColor.Subrect.Base.X"
#define REFLEX2_PARAM_HUDLESS_BASE_Y        "Latewarp.HudlessColor.Subrect.Base.Y"
#define REFLEX2_PARAM_HUDLESS_WIDTH         "Latewarp.HudlessColor.Subrect.Width"
#define REFLEX2_PARAM_HUDLESS_HEIGHT        "Latewarp.HudlessColor.Subrect.Height"

#define REFLEX2_PARAM_DEPTH_BASE_X          "Latewarp.Depth.Subrect.Base.X"
#define REFLEX2_PARAM_DEPTH_BASE_Y          "Latewarp.Depth.Subrect.Base.Y"
#define REFLEX2_PARAM_DEPTH_WIDTH           "Latewarp.Depth.Subrect.Width"
#define REFLEX2_PARAM_DEPTH_HEIGHT          "Latewarp.Depth.Subrect.Height"

#define REFLEX2_PARAM_MV_BASE_X             "Latewarp.MV.Subrect.Base.X"
#define REFLEX2_PARAM_MV_BASE_Y             "Latewarp.MV.Subrect.Base.Y"
#define REFLEX2_PARAM_MV_WIDTH              "Latewarp.MV.Subrect.Width"
#define REFLEX2_PARAM_MV_HEIGHT             "Latewarp.MV.Subrect.Height"

#define REFLEX2_PARAM_BB_BASE_X             "Latewarp.Backbuffer.Subrect.Base.X"
#define REFLEX2_PARAM_BB_BASE_Y             "Latewarp.Backbuffer.Subrect.Base.Y"
#define REFLEX2_PARAM_BB_WIDTH              "Latewarp.Backbuffer.Subrect.Width"
#define REFLEX2_PARAM_BB_HEIGHT             "Latewarp.Backbuffer.Subrect.Height"

#define REFLEX2_PARAM_UI_BASE_X             "Latewarp.UIColorAlpha.Subrect.Base.X"
#define REFLEX2_PARAM_UI_BASE_Y             "Latewarp.UIColorAlpha.Subrect.Base.Y"
#define REFLEX2_PARAM_UI_WIDTH              "Latewarp.UIColorAlpha.Subrect.Width"
#define REFLEX2_PARAM_UI_HEIGHT             "Latewarp.UIColorAlpha.Subrect.Height"

#define REFLEX2_PARAM_NOWARP_BASE_X         "Latewarp.NoWarpMask.Subrect.Base.X"
#define REFLEX2_PARAM_NOWARP_BASE_Y         "Latewarp.NoWarpMask.Subrect.Base.Y"
#define REFLEX2_PARAM_NOWARP_WIDTH          "Latewarp.NoWarpMask.Subrect.Width"
#define REFLEX2_PARAM_NOWARP_HEIGHT         "Latewarp.NoWarpMask.Subrect.Height"

#define REFLEX2_PARAM_JITTER_X              "Jitter.Offset.X"
#define REFLEX2_PARAM_JITTER_Y              "Jitter.Offset.Y"
#define REFLEX2_PARAM_DEPTH_INVERTED        "Latewarp.DepthInverted"
#define REFLEX2_PARAM_IS_RENDERED           "Latewarp.IsRenderedFrame"
#define REFLEX2_PARAM_EVAL_FLAGS            "Latewarp.EvalFlags"
#define REFLEX2_PARAM_FRAME_ID              "Latewarp.FrameID"
#define REFLEX2_PARAM_PREMULTIPLY_UI        "Latewarp.UsePremultiplyUIAlpha"

#define REFLEX2_PARAM_W2V                   "Latewarp.WorldToViewMatrix"
#define REFLEX2_PARAM_V2C                   "Latewarp.ViewToClipMatrix"
#define REFLEX2_PARAM_PREV_W2V              "Latewarp.PrevRenderedWorldToViewMatrix"
#define REFLEX2_PARAM_PREV_V2C              "Latewarp.PrevRenderedViewToClipMatrix"

static inline void reflex2_mul4(const double a[16], const double b[16], double out[16]) {
    double r[16];
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            double s = 0.0;
            for (int k = 0; k < 4; k++) s += a[i * 4 + k] * b[k * 4 + j];
            r[i * 4 + j] = s;
        }
    }
    memcpy(out, r, sizeof r);
}

// Row-vector Rodrigues rotation matrix (v' = v * R) around unit axis u by angle radians.
static inline void reflex2_rot_row(const double u[3], double angle, double r[16]) {
    double x = u[0], y = u[1], z = u[2];
    double s = sin(angle), c = cos(angle), oc = 1.0 - c;
    r[0] = c + x * x * oc;      r[1] = x * y * oc + z * s;  r[2] = x * z * oc - y * s;  r[3] = 0.0;
    r[4] = y * x * oc - z * s;  r[5] = c + y * y * oc;      r[6] = y * z * oc + x * s;  r[7] = 0.0;
    r[8] = z * x * oc + y * s;  r[9] = z * y * oc - x * s;  r[10] = c + z * z * oc;     r[11] = 0.0;
    r[12] = 0.0;                r[13] = 0.0;                r[14] = 0.0;                r[15] = 1.0;
}

// Converts Bananza's 3x4 column-vector view matrix and 4x4 OpenGL column-vector projection matrix
// (z_ndc in [-1, 1]) into row-major row-vector WorldToView and Vulkan-depth (z in [0, 1]) ViewToClip
// matrices as expected by nvngx_latewarp.dll. Returns 1 on valid camera matrices, 0 otherwise.
static inline int reflex2_convert_camera(const float view3x4[12], const float proj_gl[16],
                                         double w2v[16], double v2c[16]) {
    for (int i = 0; i < 12; i++)
        if (!isfinite(view3x4[i])) return 0;
    for (int i = 0; i < 16; i++)
        if (!isfinite(proj_gl[i])) return 0;

    // Validate OpenGL perspective projection (matches vk_fsr3_camera_factors / vk_dlssg.cpp).
    if (proj_gl[12] != 0.0f || proj_gl[13] != 0.0f || proj_gl[14] != -1.0f || proj_gl[15] != 0.0f ||
        !(proj_gl[0] > 0.0f) || !(proj_gl[5] > 0.0f) || !(proj_gl[11] < 0.0f))
        return 0;

    // Check upper-left 3x3 of view3x4 is roughly orthonormal.
    for (int r = 0; r < 3; r++) {
        double len2 = (double)view3x4[r * 4 + 0] * view3x4[r * 4 + 0] +
                      (double)view3x4[r * 4 + 1] * view3x4[r * 4 + 1] +
                      (double)view3x4[r * 4 + 2] * view3x4[r * 4 + 2];
        if (fabs(len2 - 1.0) > 0.05) return 0;
    }

    // Transpose 4x4 column-vector view [R | t; 0 0 0 1] -> row-major row-vector WorldToView.
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            w2v[r * 4 + c] = (c < 3) ? (double)view3x4[c * 4 + r] : (r == 3 ? 1.0 : 0.0);
        }
    }

    // Remap OpenGL clip z in [-w, w] to Vulkan/D3D12 clip z in [0, w]: row2' = 0.5*row2 + 0.5*row3,
    // then transpose into row-major row-vector ViewToClip.
    double p_vk[16];
    for (int i = 0; i < 16; i++) p_vk[i] = (double)proj_gl[i];
    for (int c = 0; c < 4; c++) p_vk[2 * 4 + c] = 0.5 * p_vk[2 * 4 + c] + 0.5 * p_vk[3 * 4 + c];

    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            v2c[r * 4 + c] = p_vk[c * 4 + r];

    return 1;
}

// Applies post-simulation yaw (around world +Y in view space, keeping horizon level) and pitch
// (around camera +X) radian deltas to rendered_w2v in row-vector convention while holding the eye fixed.
// Positive dyaw_rad turns right (shifts forward scene left); positive dpitch_rad pitches up (shifts down).
// Returns 1 on success, 0 if delta is non-finite or exceeds 45 degrees (copies rendered_w2v unchanged).
static inline int reflex2_apply_look_delta(const double rendered_w2v[16], double dyaw_rad, double dpitch_rad,
                                           double target_w2v[16]) {
    if (!isfinite(dyaw_rad) || !isfinite(dpitch_rad) ||
        fabs(dyaw_rad) > 0.7853981633974483 || fabs(dpitch_rad) > 0.7853981633974483) {
        memcpy(target_w2v, rendered_w2v, 16 * sizeof(double));
        return 0;
    }
    if (dyaw_rad == 0.0 && dpitch_rad == 0.0) {
        memcpy(target_w2v, rendered_w2v, 16 * sizeof(double));
        return 1;
    }

    // World +Y axis transformed to view space is row 1 of row-vector WorldToView.
    double u[3] = {rendered_w2v[4], rendered_w2v[5], rendered_w2v[6]};
    double ulen = sqrt(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]);
    if (!(ulen > 1e-6)) {
        memcpy(target_w2v, rendered_w2v, 16 * sizeof(double));
        return 0;
    }
    u[0] /= ulen; u[1] /= ulen; u[2] /= ulen;

    double right_axis[3] = {1.0, 0.0, 0.0};
    double r_yaw[16], r_pitch[16], r_y_w2v[16];
    reflex2_rot_row(u, dyaw_rad, r_yaw);
    reflex2_rot_row(right_axis, -dpitch_rad, r_pitch);
    reflex2_mul4(rendered_w2v, r_yaw, r_y_w2v);
    reflex2_mul4(r_y_w2v, r_pitch, target_w2v);
    return 1;
}

// Converts rendered-vs-present cumulative direct-mouse degree snapshots into yaw/pitch radian deltas
// matching dkb_camera.c's invert settings.
static inline void reflex2_look_delta_rad(const double rendered_deg[2], const double now_deg[2], const int invert[2],
                                          double *dyaw_rad, double *dpitch_rad) {
    const double deg2rad = 3.14159265358979323846 / 180.0;
    double dx = now_deg[0] - rendered_deg[0];
    double dy = now_deg[1] - rendered_deg[1];
    double dyaw_deg = invert[0] ? -dx : dx;
    double dpitch_deg = invert[1] ? dy : -dy;
    *dyaw_rad = dyaw_deg * deg2rad;
    *dpitch_rad = dpitch_deg * deg2rad;
}
