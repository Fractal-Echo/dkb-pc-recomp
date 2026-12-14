#pragma once
#include <stddef.h>

// The ClusteredRendering archive in (ModelSettings, or SystemSettings when system) for a decoration draw distance of
// percent: every FarClipDistance scaled, or the two frustum margins set to margin (percent past the view's edges) when
// margin > 0, else lowered with percent below 100 %. *out (malloc'd, zstd) and the number of values changed; 0 and no
// *out when the archive is not what is expected (draw_distance.c).
int dd_build(const void *in, size_t n, int percent, int system, int margin, void **out, size_t *out_n);
