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
// - Each checkpoint of a layer is the Bool "CheckPointList.<checkpoint guid>" (the CheckPointList struct of
//   GameData/GameDataList.Product.100.byml), true once the player activated it, and the guids are the checkpoint
//   objects of StageData/<stage>LevelStage.alsarc. A checkpoint of a layer means the player reached it, and that stays
//   when they go back up with the elevator, unlike the location the save also holds.
// - "IsClear" turns true when the story ends.
// Measured on Bananza 1.0.0 saves from players (26 slots at every point of the story, three of them finished).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zstd.h>

#include "cfg.h"
#include "fs.h"
#include "host.h"
#include "platform/platform.h"
#include "third_party/rl_achievements/include/rl_achievements.h"

static int ach_on;   // connected to RecompLauncher, or the library's Test Mode

void ach_init(void) {
    rl_ach_set_info("dkb-pc-recomp", rt_port_version);
    int linked = rl_ach_init("", NULL, NULL);
    char test[8];
    ach_on = linked || plat_getenv("RL_ACH_TEST", test, sizeof test);
    if (linked) rt_log("achievements: connected to RecompLauncher");
    else if (ach_on) rt_log("achievements: test mode (RL_ACH_TEST): events go to the library's test log");
}

void ach_frame(void) { rl_ach_frame(); }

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
static int index_state;   // 0 not built, 1 built, -1 the RomFS had none (achievements from checkpoints are off)

static int by_hash(const void *a, const void *b) {
    uint32_t x = ((const Checkpoint *)a)->hash, y = ((const Checkpoint *)b)->hash;
    return x < y ? -1 : x > y;
}

static int is_guid(const uint8_t *s) {   // 8-4-4-4-12 lowercase hex digits
    for (int i = 0; i < 36; i++) {
        int dash = i == 8 || i == 13 || i == 18 || i == 23;
        if (dash ? s[i] != '-' : !((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'f'))) return 0;
    }
    return 1;
}

// Every guid in each layer's stage file, as the hash its CheckPointList flag would have. The guids of other objects
// get hashes too; they name no flag, so the save never has them.
static void build_index(void) {
    size_t cap = 0;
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
            if (ncps == cap) cps = realloc(cps, (cap = cap ? cap * 2 : 1024) * sizeof *cps);
            cps[ncps++] = (Checkpoint){mmh3(name, 51), STAGES[s].layer};
            i += 35;
        }
        free(b);
    }
    qsort(cps, ncps, sizeof *cps, by_hash);
    index_state = ncps ? 1 : -1;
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
        Checkpoint key = {h, 0}, *c = bsearch(&key, cps, ncps, sizeof *cps, by_hash);
        if (c) mask |= 1ll << c->layer;
    }
done:
    free(b);
    return mask;
}

// The events a progress mask gives. "Clear <layer> and dive onward" is reaching the layer after it. The Divide leads
// to the Freezer or the Forest Layer and both lead on to The Junction, so the Divide counts as cleared on reaching
// either, and each of the two on reaching it and The Junction. The story's end gives both finale achievements.
static int64_t events_of(int64_t mask) {
    int64_t ev = 0;   // bit i: DIVE[i]; bit L_N: the finale
#define R(l) (mask >> (l) & 1)
    for (int l = L_LAGOON; l <= L_CORE; l++) {
        int dived = l == L_FREEZER  ? R(L_FREEZER) || R(L_FOREST)
                    : l == L_FOREST ? R(L_FREEZER) && R(L_JUNCTION)
                    : l == L_JUNCTION ? R(L_FOREST) && R(L_JUNCTION)
                                      : R(l);
        if (dived) ev |= 1ll << (l - 1);
    }
    if (R(L_N)) ev |= 1ll << L_N;
#undef R
    return ev;
}

// Reports the events in ev, each as earned now or, with earlier, as already in the save.
static void fire(int64_t ev, int earlier) {
    static const char *const DIVE[L_N - 1] = {
        "layer_01_dive", "layer_02_dive", "layer_03_dive", "layer_04_dive", "layer_05_dive", "layer_06_dive",
        "layer_07_dive", "layer_08_dive", "layer_09_dive", "layer_10_dive", "layer_11_dive", "layer_12_dive",
        "layer_13_dive", "layer_14_dive", "layer_15_dive", "layer_16_dive"};
    for (int i = 0; i < L_N - 1; i++)
        if (ev >> i & 1) ach_event(DIVE[i], earlier);
    if (ev >> L_N & 1) ach_event("finale_a", earlier), ach_event("finale_b", earlier);
}

// fs_host.c save_commit_locked, a commit that changed the save, before the previous save can go: old_root is the
// previous save (NULL on the first ever), new_root the one being committed, each holding <slot>/progress.sav. A slot
// whose progress this commit changed for the first time this session reports what the previous save already had as
// earlier, then what this commit added as earned now; later commits report only events not reported yet. A slot the
// commit left as it was (one the player is not on) reports nothing until a commit changes it. Achievements belong to
// the player, not the slot, so an event another slot already reported is not sent again.
void ach_save_commit(const char *old_root, const char *new_root) {
    static int64_t reported;   // the events already sent this session, from any slot
    static uint16_t seen;
    if (!ach_on) return;
    if (!index_state) build_index();
    if (index_state < 0) return;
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
                fire(had, 1);
                reported |= had;
            }
        }
        int64_t ev = events_of(now) & ~reported;
        fire(ev, 0);
        reported |= ev;
    }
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
    build_index();
    printf("probe-achievements: %zu guids indexed from %zu stages\n", ncps, sizeof STAGES / sizeof *STAGES);
    for (int slot = 0; slot < 16; slot++) {
        char path[1200];
        snprintf(path, sizeof path, "%s/%d/progress.sav", new_root, slot);
        int64_t m = progress_of(path);
        if (m >= 0) printf("probe-achievements: slot %d layers 0x%05llx%s\n", slot, (unsigned long long)(m & 0x1ffff),
                           m >> L_N & 1 ? ", story finished" : "");
    }
    ach_save_commit(old_root, new_root);
    return index_state > 0 ? 0 : 1;
}
