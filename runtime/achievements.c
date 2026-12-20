// Recomp Achievements (RecompLauncher's achievement system, runtime/third_party/rl_achievements). The game's
// achievement list lives on recomplauncher.com (the dkb-pc-recomp set); each achievement names an event, and the
// runtime fires that event by name when the game reaches the moment. Started outside RecompLauncher (no RL_SESSION in
// the environment) every call returns at once, so it is always built in. RL_ACH_TEST=1 without the launcher writes
// each event to rl_achievements_test.log instead (the library's Test Mode).
//
// Where the events come from. A recompilation has no source code to put rl_ach_event calls in, so the events are read
// from the save the game commits (fs_host.c save_commit_locked calls ach_save_commit). progress.sav is Bananza's
// GameData save, laid out like Tears of the Kingdom's: the magic 0x01020304, a version, the offset of the data area,
// then from byte 0x28 (hash, value) pairs of 32 bits up to that offset, where a pair with hash 0 starts the next type
// and the first type is Bool. A flag's hash is MurmurHash3 (x86, 32 bits, seed 0) of its name.
// - Each checkpoint of a layer is the Bool "CheckPointList.<checkpoint guid>", true once the player activated it. The
//   CheckPointList struct of GameData/GameDataList.Product.<n>.byml lists those Bools' hashes (its DefaultValue, pairs
//   of Hash and Value), and the guids are objects of StageData/<stage>LevelStage.alsarc, which says the layer. A
//   checkpoint of a layer means the player reached it, and that stays when they go back up with the elevator, unlike
//   the location the save also holds.
// - "IsClear" turns true when the story ends.
// Measured on Bananza 1.0.0 saves from players (26 slots at every point of the story, three of them finished).
//
// Threads. ach_save_commit runs on the save-commit thread with the save transaction lock held, so it only reads the
// two saves and ORs the new events into pending masks; ach_frame sends them on the render thread, the thread that also
// pumps the library's pipe. The checkpoint index is built once on its own thread, started from ach_frame.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zstd.h>

#include "cfg.h"
#include "fs.h"
#include "host.h"
#include "platform/platform.h"
#include "third_party/rl_achievements/include/rl_achievements.h"

static int ach_on;   // connected to (or started by) RecompLauncher, or the library's Test Mode
static volatile int64_t pending_now, pending_earlier;   // events ach_save_commit found, for ach_frame to send

// Set to anything but empty or "0", read like the library reads it (a path to a list also turns Test Mode on).
static int env_on(const char *name) {
    char v[PLAT_PATH_MAX];
    return plat_getenv(name, v, sizeof v) && strcmp(v, "0");
}

void ach_init(void) {
    rl_ach_set_info("dkb-pc-recomp", rt_port_version);
    int linked = rl_ach_init("", NULL, NULL);
    // a launcher whose pipe is not up yet: the library queues events and reconnects, so the events still go out
    ach_on = linked || env_on("RL_SESSION") || env_on("RL_ACH_TEST");
    if (linked) rt_log("achievements: connected to RecompLauncher");
    else if (env_on("RL_SESSION")) rt_log("achievements: started by RecompLauncher; its pipe is not up yet");
    else if (ach_on) rt_log("achievements: test mode (RL_ACH_TEST): events go to the library's test log");
}

void ach_event(const char *name, int earlier) {
    if (earlier) rl_ach_event_earlier(name);
    else rl_ach_event(name);
    if (ach_on) rt_log("achievements: %s%s", name, earlier ? " (the save already had it)" : "");
}

static uint32_t mmh3(const void *key, size_t n) {
    const uint8_t *p = key;
    uint32_t h = 0, k;
    size_t i = 0;
    for (; i + 4 <= n; i += 4) {
        memcpy(&k, p + i, 4);
        k *= 0xcc9e2d51u, k = k << 15 | k >> 17, k *= 0x1b873593u;
        h ^= k, h = h << 13 | h >> 19, h = h * 5 + 0xe6546b64u;
    }
    k = 0;
    switch (n & 3) {
    case 3: k ^= (uint32_t)p[i + 2] << 16; /* fall through */
    case 2: k ^= (uint32_t)p[i + 1] << 8;  /* fall through */
    case 1: k ^= p[i], k *= 0xcc9e2d51u, k = k << 15 | k >> 17, k *= 0x1b873593u, h ^= k;
    }
    h ^= (uint32_t)n, h ^= h >> 16, h *= 0x85ebca6bu, h ^= h >> 13, h *= 0xc2b2ae35u, h ^= h >> 16;
    return h;
}

// The layers in story order (the elevator map's SL10 to SL1600), by the stage each is. Ingot Isle is two stages: the
// island and the cave the game starts in.
enum { L_INGOT, L_LAGOON, L_HILLTOP, L_CANYON, L_DIVIDE, L_FREEZER, L_FOREST, L_JUNCTION, L_RESORT, L_TEMPEST,
       L_LANDFILL, L_RACING, L_RADIANCE, L_GROOVE, L_FEAST, L_FORBIDDEN, L_CORE, L_N };
static const struct { const char *stage; int layer; } STAGES[] = {
    {"Under", L_INGOT}, {"Ground", L_INGOT}, {"Lake", L_LAGOON}, {"Hill", L_HILLTOP}, {"Wild", L_CANYON},
    {"Branch", L_DIVIDE}, {"Ice", L_FREEZER}, {"Forest", L_FOREST}, {"Fort", L_JUNCTION}, {"Resort", L_RESORT},
    {"Storm", L_TEMPEST}, {"Arena", L_LANDFILL}, {"Race", L_RACING}, {"Desert", L_RADIANCE}, {"Sound", L_GROOVE},
    {"Melt", L_FEAST}, {"KeepOut", L_FORBIDDEN}, {"Core", L_CORE},
};

typedef struct { uint32_t hash; int layer; } Checkpoint;
static Checkpoint *cps;
static size_t ncps;
static volatile int32_t index_state;   // 0 not started, 1 building, 2 built, -1 failed (no layer achievements)

static int by_hash(const void *a, const void *b) {
    uint32_t x = ((const Checkpoint *)a)->hash, y = ((const Checkpoint *)b)->hash;
    return x < y ? -1 : x > y;
}

static int by_u32(const void *a, const void *b) {
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return x < y ? -1 : x > y;
}

// ---- just enough BYML (version 2 and later, either byte order) to read GameDataList's CheckPointList struct.
typedef struct { const uint8_t *d; size_t n; int be; uint32_t keys; } Byml;

static uint32_t b32(const Byml *b, size_t o) {
    if (o > b->n || b->n - o < 4) return 0;
    const uint8_t *p = b->d + o;
    return b->be ? (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3] : p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

// A container node's type (0xC0 array, 0xC1 dictionary, 0xC2 string table) and count; 0 when o is outside the file.
static int node(const Byml *b, uint32_t o, uint32_t *count) {
    if (!o || o > b->n - 4) return 0;
    const uint8_t *p = b->d + o;
    *count = b->be ? (uint32_t)p[1] << 16 | p[2] << 8 | p[3] : p[1] | p[2] << 8 | (uint32_t)p[3] << 16;
    return p[0];
}

// The value of key in the dictionary at o, and its type; 0 when absent.
static int get(const Byml *b, uint32_t o, const char *key, uint32_t *value) {
    uint32_t n, nk;
    size_t len = strlen(key);
    if (node(b, o, &n) != 0xC1 || node(b, b->keys, &nk) != 0xC2) return 0;
    for (uint32_t i = 0; i < n && (size_t)o + 12 + 8ull * i <= b->n; i++) {
        size_t e = (size_t)o + 4 + 8ull * i;
        const uint8_t *p = b->d + e;
        uint32_t k = b->be ? (uint32_t)p[0] << 16 | p[1] << 8 | p[2] : p[0] | p[1] << 8 | (uint32_t)p[2] << 16;
        if (k >= nk) continue;
        size_t s = (size_t)b->keys + b32(b, (size_t)b->keys + 4 + 4ull * k);
        if (s + len < b->n && !memcmp(b->d + s, key, len + 1)) {
            *value = b32(b, e + 4);
            return p[3];
        }
    }
    return 0;
}

// Element i of the array at o with n elements, and its type; 0 when outside the file.
static int at(const Byml *b, uint32_t o, uint32_t n, uint32_t i, uint32_t *value) {
    if ((size_t)o + 4 + i >= b->n) return 0;
    *value = b32(b, (size_t)o + 4 + ((n + 3) & ~3u) + 4ull * i);
    return b->d[o + 4 + i];
}

// The Bool hashes the CheckPointList struct declares, sorted, from the newest GameDataList in the RomFS; NULL if none.
static uint32_t *checkpoint_flags(size_t *count) {
    const char *best = NULL;
    for (uint64_t i = 0; i < romfs_file_count(); i++) {
        const char *p = romfs_entry(i, NULL, NULL);
        size_t len = p ? strlen(p) : 0;
        if (p && !strncmp(p, "GameData/GameDataList.Product.", 30) && len > 38 && !strcmp(p + len - 8, ".byml.zs") &&
            (!best || strcmp(p, best) > 0))
            best = p;
    }
    uint64_t zn = 0;
    uint8_t *z = best ? romfs_load(best, &zn) : NULL;
    unsigned long long raw = z ? ZSTD_getFrameContentSize(z, zn) : 0;
    uint8_t *d = z && raw && raw < (256ull << 20) ? malloc((size_t)raw) : NULL;
    uint32_t *out = NULL;
    *count = 0;
    if (!d || ZSTD_decompress(d, (size_t)raw, z, zn) != raw || raw < 16 || (d[0] != 'B' && d[0] != 'Y')) goto done;
    Byml b = {d, (size_t)raw, d[0] == 'B', 0};
    b.keys = b32(&b, 4);
    uint32_t root = b32(&b, 12), data, structs, n, el, v, dv, nv;
    if (get(&b, root, "Data", &data) != 0xC1 || get(&b, data, "Struct", &structs) != 0xC0 ||
        node(&b, structs, &n) != 0xC0)
        goto done;
    const uint32_t want = mmh3("CheckPointList", 14);
    for (uint32_t i = 0; i < n; i++) {
        if (at(&b, structs, n, i, &el) != 0xC1 || !get(&b, el, "Hash", &v) || v != want) continue;
        if (get(&b, el, "DefaultValue", &dv) != 0xC0 || node(&b, dv, &nv) != 0xC0 || !(out = malloc(4ull * nv + 4)))
            break;
        for (uint32_t j = 0; j < nv; j++)
            if (at(&b, dv, nv, j, &el) == 0xC1 && get(&b, el, "Value", &v)) out[(*count)++] = v;
        qsort(out, *count, 4, by_u32);
        break;
    }
done:
    free(d), free(z);
    return out;
}

static int is_guid(const uint8_t *s) {   // 8-4-4-4-12 lowercase hex digits
    for (int i = 0; i < 36; i++) {
        int dash = i == 8 || i == 13 || i == 18 || i == 23;
        if (dash ? s[i] != '-' : !((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'f'))) return 0;
    }
    return 1;
}

// The checkpoints and their layers: every guid in each layer's stage file whose CheckPointList flag GameDataList
// declares. The stage files hold the guids of every object, so an unchecked guid could share its hash with an
// unrelated flag (three do on 1.0.0). 2 when built, -1 when there is nothing to go by.
static int build_index(void) {
    size_t nflags = 0, cap = 0;
    uint32_t *flags = checkpoint_flags(&nflags);
    if (!flags || !nflags) {
        rt_log("achievements: no CheckPointList in GameDataList; the layer achievements stay locked");
        free(flags);
        return -1;
    }
    for (size_t s = 0; s < sizeof STAGES / sizeof *STAGES; s++) {
        char path[128];
        snprintf(path, sizeof path, "StageData/%sLevelStage.alsarc.zs", STAGES[s].stage);
        uint64_t n = 0;
        uint8_t *z = romfs_load(path, &n);
        unsigned long long raw = z ? ZSTD_getFrameContentSize(z, n) : 0;
        uint8_t *b = z && raw < (256ull << 20) && raw ? malloc((size_t)raw) : NULL;
        if (!b || ZSTD_decompress(b, (size_t)raw, z, n) != raw) {
            rt_log("achievements: cannot read %s; the layer achievements of that stage stay locked", path);
            free(b), free(z);
            continue;
        }
        free(z);
        char name[16 + 37] = "CheckPointList.";
        for (size_t i = 0; i + 36 <= raw; i++) {
            if (!is_guid(b + i) || (i && b[i - 1] != 0) || (i + 36 < raw && b[i + 36] != 0)) continue;
            memcpy(name + 15, b + i, 36);
            uint32_t h = mmh3(name, 51);
            i += 35;
            if (!bsearch(&h, flags, nflags, 4, by_u32)) continue;
            if (ncps == cap) {
                Checkpoint *grown = realloc(cps, (cap ? cap * 2 : 256) * sizeof *cps);
                if (!grown) break;
                cps = grown, cap = cap ? cap * 2 : 256;
            }
            cps[ncps++] = (Checkpoint){h, STAGES[s].layer};
        }
        free(b);
    }
    free(flags);
    if (ncps) qsort(cps, ncps, sizeof *cps, by_hash);
    rt_log("achievements: %zu of the %zu checkpoints GameDataList declares found in the layers' stages", ncps, nflags);
    return ncps ? 2 : -1;
}

// The index thread: waits for the game to mount its RomFS (up to two minutes), then builds the index once.
static void index_thread(void *arg) {
    (void)arg;
    for (int i = 0; i < 600 && !romfs_mounted(); i++) plat_sleep_ms(200);
    plat_xchg32(&index_state, build_index());
}

// What a slot's progress.sav reached: one bit per layer with an activated checkpoint, and bit L_N when the story ended.
// -1 when the file is missing or not a GameData save this reader knows.
static int64_t progress_of(const char *path) {
    uint64_t n = 0;
    uint8_t *b = plat_file_read(path, &n);
    int64_t mask = -1;
    uint32_t magic, end;
    if (!b || n < 0x28) goto done;
    memcpy(&magic, b, 4), memcpy(&end, b + 8, 4);
    if (magic != 0x01020304u || end < 0x28 || end > n) goto done;
    const uint32_t is_clear = mmh3("IsClear", 7);
    mask = 0;
    for (uint32_t o = 0x28; o + 8 <= end; o += 8) {
        uint32_t h, v;
        memcpy(&h, b + o, 4), memcpy(&v, b + o + 4, 4);
        if (!h) break;   // the end of the Bool section
        if (!v) continue;
        if (h == is_clear) mask |= 1ll << L_N;
        Checkpoint key = {h, 0}, *c = ncps ? bsearch(&key, cps, ncps, sizeof *cps, by_hash) : NULL;
        if (c) mask |= 1ll << c->layer;
    }
done:
    free(b);
    return mask;
}

// The events a progress mask gives. "Clear <layer> and dive onward" is reaching the layer after it, or any later one:
// a layer with no checkpoint the player activated still counts once they are past it. The Divide leads to the Freezer
// or the Forest Layer and both lead on to The Junction, so the Divide counts as cleared on reaching either, and each of
// the two on reaching it and The Junction or later. The story's end gives both finale achievements.
static int64_t events_of(int64_t mask) {
    int64_t ev = 0;   // bit i: layer i cleared (DIVE[i]); bit L_N: the finale
    int past_junction = (mask >> L_JUNCTION) != 0;   // The Junction, a later layer or the finale
    for (int l = L_LAGOON; l <= L_CORE; l++) {
        int beyond = (mask >> l) != 0;   // layer l or any later one (the finale bit counts as later)
        int dived = l == L_FREEZER    ? (mask >> L_FREEZER & 1) || (mask >> L_FOREST & 1) || past_junction
                    : l == L_FOREST   ? (mask >> L_FREEZER & 1) && past_junction
                    : l == L_JUNCTION ? (mask >> L_FOREST & 1) && past_junction
                                      : beyond;
        if (dived) ev |= 1ll << (l - 1);
    }
    if (mask >> L_N & 1) ev |= 1ll << L_N;
    return ev;
}

// Sends the events in ev, each as earned now or, with earlier, as already in the save.
static void fire(int64_t ev, int earlier) {
    static const char *const DIVE[L_N - 1] = {
        "layer_01_dive", "layer_02_dive", "layer_03_dive", "layer_04_dive", "layer_05_dive", "layer_06_dive",
        "layer_07_dive", "layer_08_dive", "layer_09_dive", "layer_10_dive", "layer_11_dive", "layer_12_dive",
        "layer_13_dive", "layer_14_dive", "layer_15_dive", "layer_16_dive"};
    for (int i = 0; i < L_N - 1; i++)
        if (ev >> i & 1) ach_event(DIVE[i], earlier);
    if (ev >> L_N & 1) ach_event("finale_a", earlier), ach_event("finale_b", earlier);
}

void ach_frame(void) {
    rl_ach_frame();
    if (!ach_on) return;
    if (!index_state && plat_cas32(&index_state, 1, 0) == 0 && !plat_thread_spawn(index_thread, NULL, "ach-index", 0))
        plat_xchg32(&index_state, -1);
    int64_t earlier = __atomic_exchange_n(&pending_earlier, 0, __ATOMIC_SEQ_CST);
    int64_t now = __atomic_exchange_n(&pending_now, 0, __ATOMIC_SEQ_CST);
    if (earlier) fire(earlier, 1);
    if (now) fire(now, 0);
}

// fs_host.c save_commit_locked, a commit that changed the save, before the previous save can go: old_root is the
// previous save (NULL on the first ever), new_root the one being committed, each holding <slot>/progress.sav. A slot
// whose progress this commit changed for the first time this session reports what the previous save already had as
// earlier, then what this commit added as earned now; later commits report only events not reported yet. A slot the
// commit left as it was (one the player is not on) reports nothing until a commit changes it. Achievements belong to
// the player, not the slot, so an event another slot already reported is not sent again. Only the save-commit thread
// runs this (under the save lock), so seen and reported need no lock of their own.
void ach_save_commit(const char *old_root, const char *new_root) {
    static int64_t reported;   // the events already found this session, from any slot
    static uint16_t seen;
    static int warned;
    if (!ach_on) return;
    if (plat_cas32(&index_state, 0, 0) != 2) {   // still building (a commit right after start) or failed
        if (!warned++) rt_log("achievements: a save commit came before the checkpoint index was ready; not read");
        return;
    }
    for (int slot = 0; slot < 16; slot++) {
        char path[1200];
        snprintf(path, sizeof path, "%s/%d/progress.sav", new_root, slot);
        int64_t now = progress_of(path);
        if (now < 0) continue;
        if (!(seen >> slot & 1)) {
            int64_t before = -1;
            if (old_root) {
                snprintf(path, sizeof path, "%s/%d/progress.sav", old_root, slot);
                before = progress_of(path);
            }
            if (before == now) continue;
            seen |= 1u << slot;
            if (before > 0) {
                int64_t had = events_of(before) & ~reported;
                __atomic_fetch_or(&pending_earlier, had, __ATOMIC_SEQ_CST);
                reported |= had;
            }
        }
        int64_t ev = events_of(now) & ~reported;
        __atomic_fetch_or(&pending_now, ev, __ATOMIC_SEQ_CST);
        reported |= ev;
    }
}

// The event rules on made-up progress masks; needs no game data (--selftest). Returns the failures.
int ach_selftest(void) {
    static const struct { int64_t mask, events; } T[] = {
#define L(x) (1ll << (x))
        {L(L_INGOT), 0},
        {L(L_INGOT) | L(L_LAGOON), L(L_INGOT)},
        {L(L_HILLTOP), L(L_INGOT) | L(L_LAGOON)},   // a layer with no activated checkpoint counts once past it
        {L(L_FOREST), L(L_FREEZER) - 1},   // the Divide cleared by reaching the Forest; the Forest not yet
        {L(L_FREEZER) | L(L_JUNCTION), (L(L_JUNCTION) - 1) & ~L(L_FOREST)},   // the Forest Layer skipped
        {L(L_FREEZER) | L(L_FOREST) | L(L_RESORT), L(L_RESORT) - 1},
        {L(L_CORE + 1) - 1, L(L_CORE) - 1},   // at the Planet Core, the story not finished
        {L(L_N + 1) - 1, (L(L_N + 1) - 1) & ~L(L_CORE)},   // finished: 16 dives and the finale
#undef L
    };
    int fails = 0;
    for (size_t i = 0; i < sizeof T / sizeof *T; i++)
        if (events_of(T[i].mask) != T[i].events) {
            fails++;
            printf("achievements: events_of(0x%llx) = 0x%llx, want 0x%llx\n", (unsigned long long)T[i].mask,
                   (unsigned long long)events_of(T[i].mask), (unsigned long long)T[i].events);
        }
    return fails;
}

// --probe-achievements: the events ach_save_commit would send for a commit from the save tree DKB_ACH_OLD (optional)
// to DKB_ACH_NEW, each a save/<user> folder holding <slot>/progress.sav. Needs the RomFS for the checkpoint guids.
int probe_achievements(void) {
    char image[PLAT_PATH_MAX];
    snprintf(image, sizeof image, "%s/romfs.bin", rt_config()->romfs);
    const char *old_root = cfg_get("DKB_ACH_OLD"), *new_root = cfg_get("DKB_ACH_NEW");
    if (!plat_file_exists(image) || !new_root) {
        printf("probe-achievements: skipped: needs the RomFS (%s) and DKB_ACH_NEW=<save/user folder>\n", image);
        return 0;
    }
    fs_init();
    if (romfs_mount("probe")) {
        printf("probe-achievements: the RomFS did not mount\n");
        return 1;
    }
    ach_on = 1;
    plat_xchg32(&index_state, build_index());
    printf("probe-achievements: %zu checkpoints indexed from %zu stages\n", ncps, sizeof STAGES / sizeof *STAGES);
    for (int slot = 0; slot < 16; slot++) {
        char path[1200];
        snprintf(path, sizeof path, "%s/%d/progress.sav", new_root, slot);
        int64_t m = progress_of(path);
        if (m >= 0) printf("probe-achievements: slot %d layers 0x%05llx%s\n", slot, (unsigned long long)(m & 0x1ffff),
                           m >> L_N & 1 ? ", story finished" : "");
    }
    ach_save_commit(old_root, new_root);
    fire(pending_earlier, 1), fire(pending_now, 0);
    return index_state == 2 ? 0 : 1;
}
