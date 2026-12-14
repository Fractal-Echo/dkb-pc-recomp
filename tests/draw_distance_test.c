// dd_build (runtime/draw_distance.c) on a synthetic ClusteredRendering SARC: no game data.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zstd.h>

#include "../runtime/draw_distance.c"

static unsigned checks, failures;
#define CHECK(c) do { checks++; if (!(c)) { failures++; fprintf(stderr, "line %d: %s\n", __LINE__, #c); } } while (0)

static void put32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }
static void putf(uint8_t *p, float f) { memcpy(p, &f, 4); }
static float getf(const uint8_t *p) { float f; memcpy(&f, p, 4); return f; }

// A BYML with the key table at 16 and its root at the returned offset; keys "<k0>", "<k1>".
static uint32_t byml_head(uint8_t *b, const char *k0, const char *k1) {
    memcpy(b, "YB", 2), b[2] = 7, b[3] = 0;
    put32(b + 4, 16), put32(b + 8, 0);
    uint8_t *t = b + 16;
    put32(t, 0xC2 | 2u << 8);
    uint32_t s0 = 16, s1 = s0 + (uint32_t)strlen(k0) + 1, end = s1 + (uint32_t)strlen(k1) + 1;
    put32(t + 4, s0), put32(t + 8, s1), put32(t + 12, end);
    strcpy((char *)t + s0, k0), strcpy((char *)t + s1, k1);
    uint32_t root = (16 + end + 3) & ~3u;
    put32(b + 12, root);
    return root;
}

// Model: {FarClipDistance: 300, Sub: [{FarClipDistance: 100}]}
static uint32_t model(uint8_t *b) {
    uint32_t r = byml_head(b, "FarClipDistance", "Sub");
    put32(b + r, 0xC1 | 2u << 8);
    put32(b + r + 4, 0 | 0xD2u << 24), putf(b + r + 8, 300);
    put32(b + r + 12, 1 | 0xC0u << 24), put32(b + r + 16, r + 20);
    uint32_t a = r + 20;   // array: one dictionary
    put32(b + a, 0xC0 | 1u << 8), b[a + 4] = 0xC1, put32(b + a + 8, a + 12);
    uint32_t d = a + 12;
    put32(b + d, 0xC1 | 1u << 8), put32(b + d + 4, 0 | 0xD2u << 24), putf(b + d + 8, 100);
    return d + 12;
}

static uint32_t system_(uint8_t *b) {
    uint32_t r = byml_head(b, "HorizontalFrustumExpansionPctg", "VerticalFrustumExpansionPctg");
    put32(b + r, 0xC1 | 2u << 8);
    put32(b + r + 4, 0 | 0xD2u << 24), putf(b + r + 8, 50);
    put32(b + r + 12, 1 | 0xD2u << 24), putf(b + r + 16, 50);
    return r + 20;
}

// SARC of one member at data start 0x100; returns its zstd frame
static size_t sarc(uint32_t (*member)(uint8_t *), uint8_t *z, size_t zcap, uint32_t *at) {
    static uint8_t s[4096];
    memset(s, 0, sizeof s);
    uint32_t data = 0x100, n = member(s + data);
    memcpy(s, "SARC", 4), s[4] = 0x14, s[6] = 0xFF, s[7] = 0xFE, put32(s + 8, data + n), put32(s + 12, data);
    memcpy(s + 0x14, "SFAT", 4), s[0x18] = 12, s[0x1A] = 1;
    put32(s + 0x20 + 8, 0), put32(s + 0x20 + 12, n);
    *at = data;
    return ZSTD_compress(z, zcap, s, data + n, 3);
}

static uint8_t *unpack(void *z, size_t zn) {
    unsigned long long raw = ZSTD_getFrameContentSize(z, zn);
    uint8_t *b = malloc((size_t)raw);
    ZSTD_decompress(b, (size_t)raw, z, zn);
    return b;
}

int main(void) {
    static uint8_t z[8192];
    uint32_t at;
    void *out;
    size_t out_n;
    size_t zn = sarc(model, z, sizeof z, &at);
    CHECK(dd_build(z, zn, 50, 0, 0, &out, &out_n) == 2);
    uint8_t *b = unpack(out, out_n);
    uint32_t r = at + b[at + 12] + (b[at + 13] << 8);   // the member's root
    CHECK(getf(b + r + 8) == 150.0f);
    CHECK(getf(b + r + 20 + 12 + 8) == 50.0f);   // the dictionary in the array
    free(b), free(out);
    CHECK(dd_build(z, zn, 200, 0, 0, &out, &out_n) == 2);
    b = unpack(out, out_n);
    CHECK(getf(b + r + 8) == 600.0f);
    free(b), free(out);
    CHECK(dd_build(z, zn, 50, 1, 0, &out, &out_n) == 0 && !out);   // no margins in a model archive

    zn = sarc(system_, z, sizeof z, &at);
    CHECK(dd_build(z, zn, 75, 1, 0, &out, &out_n) == 2);
    b = unpack(out, out_n);
    r = at + b[at + 12] + (b[at + 13] << 8);
    CHECK(getf(b + r + 8) == 30.0f && getf(b + r + 16) == 30.0f);
    free(b), free(out);
    CHECK(dd_build(z, zn, 100, 1, 120, &out, &out_n) == 2);   // decoration_margin sets it outright, at any distance
    b = unpack(out, out_n);
    CHECK(getf(b + r + 8) == 120.0f && getf(b + r + 16) == 120.0f);
    free(b), free(out);

    z[zn / 2] ^= 0xFF;   // a damaged frame is refused, not read
    CHECK(dd_build(z, zn, 50, 1, 0, &out, &out_n) == 0 && !out);
    printf("draw_distance_test: %u checks, %u failures\n", checks, failures);
    return failures != 0;
}
