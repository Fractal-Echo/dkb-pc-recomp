// Bananza's decoration draw distance (draw_distance, romfs.c draw_overlay). ClusteredRendering places the procedural
// decoration (grass, weeds, flowers, small rocks) on the voxel surfaces. Each decoration model's settings
// (ClusteredRendering/ModelSettings.alsarc.zs: a zstd SARC of one BYML per model) carry FarClipDistance, where the model
// stops drawing (100 to 700), and ClusteredRendering/SystemSettings.alsarc.zs carries how far past the view's edges it
// keeps placing (HorizontalFrustumExpansionPctg and VerticalFrustumExpansionPctg, 50). The finding is nxnative's
// (seedds/nxnative pull request 1827, Decoration distance): halving the distances took an M2 Pro's submit thread from
// 23.5 to 15.4 ms a frame by the Planet Core. The game's own model LOD thresholds (SystemData/ProjectGraphicsParam)
// change nothing.
#include "draw_distance.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <zstd.h>

static uint32_t rd32(const uint8_t *p) {
    uint32_t v;
    memcpy(&v, p, 4);
    return v;
}

static uint32_t rd24(const uint8_t *p) { return p[0] | p[1] << 8 | (uint32_t)p[2] << 16; }

// The float values of BYML b whose key is one of names (anywhere in its dictionaries and arrays) scaled by mul, or set
// to set when set >= 0. Returns how many, -1 for a malformed BYML.
static int byml_floats(uint8_t *b, size_t n, const char *const names[2], float mul, float set) {
    if (n < 16 || memcmp(b, "YB", 2)) return -1;
    uint32_t kt = rd32(b + 4), root = rd32(b + 12);
    if (!root) return 0;
    if (kt + 8 > n || b[kt] != 0xC2) return -1;
    uint32_t nk = rd24(b + kt + 1);
    if (kt + 8 + (uint64_t)nk * 4 > n) return -1;
    uint8_t *want = calloc(nk ? nk : 1, 1);
    if (!want) return -1;
    for (uint32_t k = 0; k < nk; k++) {
        uint32_t s = kt + rd32(b + kt + 4 + k * 4);
        for (int j = 0; j < 2 && s < n; j++)
            if (names[j] && strlen(names[j]) < n - s && !memcmp(b + s, names[j], strlen(names[j]) + 1)) want[k] = 1;
    }
    enum { STACK = 256 };
    uint32_t stack[STACK];
    int sp = 0, found = 0, steps = 0;
    stack[sp++] = root;
    while (sp) {
        uint32_t node = stack[--sp];
        if (++steps > 1 << 20 || node + 4 > n) goto bad;   // a cycle or a node outside the file
        uint32_t cnt = rd24(b + node + 1);
        if (b[node] == 0xC1) {   // dictionary: {key index:24, type:8, value:32} per entry
            if (node + 4 + (uint64_t)cnt * 8 > n) goto bad;
            for (uint32_t i = 0; i < cnt; i++) {
                uint8_t *e = b + node + 4 + i * 8;
                uint32_t key = rd24(e);
                if (e[3] == 0xC0 || e[3] == 0xC1) {
                    if (sp == STACK) goto bad;
                    stack[sp++] = rd32(e + 4);
                } else if (e[3] == 0xD2 && key < nk && want[key]) {
                    float f;
                    memcpy(&f, e + 4, 4);
                    f = set >= 0 ? set : f * mul;
                    memcpy(e + 4, &f, 4);
                    found++;
                }
            }
        } else if (b[node] == 0xC0) {   // array: cnt types, padded to 4, then cnt values
            uint32_t vals = node + 4 + ((cnt + 3) & ~3u);
            if (vals + (uint64_t)cnt * 4 > n) goto bad;
            for (uint32_t i = 0; i < cnt; i++)
                if (b[node + 4 + i] == 0xC0 || b[node + 4 + i] == 0xC1) {
                    if (sp == STACK) goto bad;
                    stack[sp++] = rd32(b + vals + i * 4);
                }
        } else goto bad;
    }
    free(want);
    return found;
bad:
    free(want);
    return -1;
}

int dd_build(const void *in, size_t n, int percent, int system, int margin, void **out, size_t *out_n) {
    *out = NULL;
    unsigned long long raw = ZSTD_getFrameContentSize(in, n);
    if (ZSTD_getDictID_fromFrame(in, n) || raw == ZSTD_CONTENTSIZE_UNKNOWN || raw == ZSTD_CONTENTSIZE_ERROR ||
        raw < 32 || raw > (16u << 20))
        return 0;
    uint8_t *b = malloc((size_t)raw);
    int total = 0;
    if (!b || ZSTD_decompress(b, (size_t)raw, in, n) != raw) goto done;
    // SARC: magic, header size, byte order mark FF FE, file size, data start; then SFAT: magic, header size, count,
    // hash key, and 16 bytes per member (name hash, attributes, start, end, from the data start)
    uint32_t hdr = b[4] | b[5] << 8, data = rd32(b + 12);
    if (memcmp(b, "SARC", 4) || b[6] != 0xFF || b[7] != 0xFE || rd32(b + 8) != raw || hdr + 12 > raw ||
        memcmp(b + hdr, "SFAT", 4) || data > raw)
        goto done;
    uint32_t count = b[hdr + 6] | b[hdr + 7] << 8;
    if (hdr + 12 + (uint64_t)count * 16 > raw) goto done;
    const char *const far[2] = {"FarClipDistance", NULL};
    const char *const margins[2] = {"HorizontalFrustumExpansionPctg", "VerticalFrustumExpansionPctg"};
    for (uint32_t k = 0; k < count; k++) {
        const uint8_t *e = b + hdr + 12 + k * 16;
        uint32_t lo = rd32(e + 8), hi = rd32(e + 12);
        if (lo > hi || hi > raw - data) {
            total = 0;
            goto done;
        }
        // below 100 % the margin goes with it, as nxnative's: 75 % -> 30, 50 % -> 15 (the game's 50 at 100 %);
        // decoration_margin sets it outright (#751: a wider one may fill the view's edges before a fast turn shows them)
        int got = system ? byml_floats(b + data + lo, hi - lo, margins, 1,
                                       margin > 0 ? (float)margin : 15 + (percent - 50) * 0.6f)
                         : byml_floats(b + data + lo, hi - lo, far, percent / 100.0f, -1);
        if (got < 0) {
            total = 0;
            goto done;
        }
        total += got;
    }
    if (!total || (system && total != 2)) {
        total = 0;
        goto done;
    }
    size_t cap = ZSTD_compressBound((size_t)raw);
    void *z = malloc(cap);
    size_t zn = z ? ZSTD_compress(z, cap, b, (size_t)raw, 9) : 0;
    if (!z || ZSTD_isError(zn)) {
        free(z);
        total = 0;
        goto done;
    }
    *out = z, *out_n = zn;
done:
    free(b);
    return total;
}
