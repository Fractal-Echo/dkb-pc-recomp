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
// - Each fossil is a struct "FossilList.<guid>" whose Bool "FossilList.<guid>.IsGet" turns true once the player has it.
//   The FossilList struct lists the fossils' struct hashes, and their guids are again objects of the layers' stage
//   files: 696 on 3.2.0, in the 13 layers the set's fossils_NN_all achievements name (Lagoon to the Planet Core). A save
//   with every fossil of a layer collected has every IsGet of that layer true (checked on a 100% save).
// - "PlayerStyle", a BoolArray of five, holds the Bananzas the player has, in the order of the game's style enum (its
//   names in the executable: DK, Kong, Zebra, Ostrich, Snake, Elephant; DK is the plain one and has no entry). Saves
//   have all five, none, or only the first, which is Kong Bananza, the one the story gives first.
// - "Boss", a String64Array, lists the bosses beaten: the Id of the boss object in its stage file, or for Grumpy Kong
//   (DonZain in the stage files) "DonZainLv1Save" and "DonZainLv2Save". The Radiance Layer's stage (Desert) holds one
//   boss on that list, Poppy Kong's last fight (PoppyKongLv2), and Grumpy Kong's last fight there is DonZainLv2Save.
// - "Money", an Int64, is the gold the player holds times 1000 (the HUD showed 4688,60 for 4688600).
// - A struct of GameDataList whose name is not known (hash 0x862d7315) holds one Bool per challenge door
//   (DoorChallengeCourse, RandomShelter, DoorBonusStage), keyed by the hash of the door's Id, true once what is behind
//   it is beaten. The 50 DoorChallengeCourse doors that are not stand-ins (IsDummy) are the 50 challenge courses
//   ("Challenge Course ruins" in the game's text); a door's Index is its course's place in the layer's
//   ChallengeCourseList, which places the four 2D courses (the Countries).
// - Each gem is a struct "BananamondList.<guid>" (the gem object's Guid) whose Bool IsBroken turns true once the player
//   has it. Each Quiztone and Smashintone names the gem it gives in its Links; the gem in DK's treehouse is Nostalgia
//   Country's one hanging gem.
// - "IsClearTrial", a BoolArray of five (one per elder; the elders' statue event, StoneStatue.bfevfl, reads it), is
//   taken as the Bananza Rehearsals beaten. No player save so far has done one, so only "all five" is used.
// - "VoxelDestruction" holds a struct per terrain type (370 on 1.0.0) whose Float is the m³ of it smashed, the number
//   the Collection List's smash page shows with its marks at 10,000, 50,000 and 100,000 m³; it stops near 100,000.
// - "SkillLevel", an IntArray, is the level of each skill in the order of the executable's skill type enum (SKILLS).
//   Each skill's top level is the length of its LevelInfos in SkillMenuPlacement; on players' saves no entry is above
//   it and many sit at it.
// - The wardrobe shop (Shop/WardrobeShopElement.alsarc) lists every outfit for sale: CategoryId (Player_Tie when
//   absent), ItemId IdNN (Id01 when absent), VariationId (B, C) for Pauline's dresses, a CostLvN per level and
//   IsFortifiable when it has levels to buy. The save keeps, per category, a BoolArray of what the player owns, entry 0
//   being the outfit they start in (OUTFIT_OWNED), and an IntArray of levels for the upgradable ones (OUTFIT_LEVEL);
//   the names of those arrays are not known, only their hashes. "FossilNum" holds two IntArrays of the 30 fossil
//   currencies, collected and held: on all players' saves what they spent of each is exactly the price of the
//   outfits these arrays mark, levels included, which is what tells them apart from the second BoolArray each
//   category has.
// - DK Artist time is not in the save: it is timed from the stage opens (ach_file_opened).
// - Rescuing Odd Rock is part of Ingot Isle and beating Void Kong part of The Junction, so those two come with leaving
//   that layer, as layer_01_dive and layer_08_dive do.
// Value types follow the Bool section in Tears of the Kingdom's order, each started by a pair with hash 0: BoolArray is
// section 1, String64Array 17 and Int64 22. Their value is the offset in the file of the data: for an array a 32-bit
// count and then the elements (a BoolArray's packed 8 to a byte, a String64Array's 64 bytes each), for an Int64 the
// number.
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
// fossil: the stage's fossils_NN_all achievement less one, -1 for a layer without fossils.
static const struct { const char *stage; int layer, fossil; } STAGES[] = {
    {"Under", L_INGOT, -1}, {"Ground", L_INGOT, -1}, {"Lake", L_LAGOON, 0}, {"Hill", L_HILLTOP, 1},
    {"Wild", L_CANYON, 2}, {"Branch", L_DIVIDE, -1}, {"Ice", L_FREEZER, 3}, {"Forest", L_FOREST, 4},
    {"Fort", L_JUNCTION, -1}, {"Resort", L_RESORT, 5}, {"Storm", L_TEMPEST, 6}, {"Arena", L_LANDFILL, 7},
    {"Race", L_RACING, -1}, {"Desert", L_RADIANCE, 8}, {"Sound", L_GROOVE, 9}, {"Melt", L_FEAST, 10},
    {"KeepOut", L_FORBIDDEN, 11}, {"Core", L_CORE, 12},
};
// Progress and event bits FOSSIL + k: every fossil of fossil layer k collected (fossils_<k+1>_all).
enum { N_FOSSIL = 13, FOSSIL = 32 };
#define FOSSIL_BITS (((1ll << N_FOSSIL) - 1) << FOSSIL)
// Progress and event bits read from the save as they are (STYLE + k: PlayerStyle entry k), and the event bits
// events_of derives from the layers.
enum { STYLE = 48, N_STYLE = 5, BOSS_POPPY = 53, BOSS_GRUMPY = 54, GOLD = 55, ODD_ROCK = 56, BOSS_VOID = 57 };
// Progress and event bits from the challenge doors and the gems: COUNTRY + k the 2D course COUNTRIES[k] beaten,
// TREEHOUSE the gem in DK's treehouse, RUINS every challenge course beaten, QUIZ every Quiztone's gem, SMASH every
// Smashintone's gem, REHEARSALS every elder's Bananza Rehearsal (IsClearTrial), SMASH_100K 100,000 m³ of one terrain,
// SKILLS every skill of the skill menu at its top level, OUTFIT_FIRST any outfit of the wardrobe shop bought,
// OUTFITS_ALL every one, OUTFITS_MAX every upgradable one at its top level.
enum { COUNTRY = 18, N_COUNTRY = 4, TREEHOUSE = 22, RUINS = 23, QUIZ = 24, SMASH = 25, REHEARSALS = 26, SMASH_100K = 27,
       SKILLS = 28, OUTFIT_FIRST = 29, OUTFITS_ALL = 30, OUTFITS_MAX = 31 };
#define SAVE_BITS (FOSSIL_BITS | ((1ll << N_STYLE) - 1) << STYLE | 1ll << BOSS_POPPY | 1ll << BOSS_GRUMPY | 1ll << GOLD | \
                   ((1ll << N_COUNTRY) - 1) << COUNTRY | 1ll << TREEHOUSE | 1ll << RUINS | 1ll << QUIZ | 1ll << SMASH | \
                   1ll << REHEARSALS | 1ll << SMASH_100K | 1ll << SKILLS | \
                   1ll << OUTFIT_FIRST | 1ll << OUTFITS_ALL | 1ll << OUTFITS_MAX)
static const char *const STYLE_EVENT[N_STYLE] = {"bananza_kong", "bananza_zebra", "bananza_ostrich", "bananza_snake",
                                                 "bananza_elephant"};
// The four 2D challenge courses: the layer's stage and the Index of their DoorChallengeCourse, which is the course's
// place in the layer's ChallengeCourseList (LevelInfo.alsarc, <layer>.ss__LevelInfo): StandardAthletic_2DStage,
// CannonBarrelThorn_2DStage, MinecartCoaster_2DStage and DamageBallSlope_2DStage.
static const struct { const char *stage; uint32_t index; const char *event; } COUNTRIES[N_COUNTRY] = {
    {"Hill", 3, "country_nostalgia"}, {"Forest", 0, "country_bramble"}, {"Resort", 0, "country_minecart"},
    {"Desert", 2, "country_arcade"}};

// A Bool of the save the events read and what it says (layer): a checkpoint (its layer), a fossil's IsGet (FOSSIL + k),
// a challenge door's flag (K_RUIN, or COUNTRY + k for a 2D course, which is a ruin too), a Quiztone's or Smashintone's
// gem (K_QUIZ, K_SMASH) or the treehouse gem (TREEHOUSE).
enum { K_RUIN = 64, K_QUIZ, K_SMASH };
typedef struct { uint32_t hash; int layer; } Checkpoint;
static Checkpoint *cps;
static size_t ncps;
static int fossils_in[N_FOSSIL];   // the fossils each fossil layer has
static int ruins_in, quiz_in, smash_in;   // the challenge doors, Quiztones and Smashintones found
static uint32_t *smashed;   // VoxelDestruction's Floats: the m³ smashed of each terrain type, sorted
static size_t nsmashed;
// SkillLevel's entries: the names of the game's skill type enum, in the order main's data lists them.
static const char *const SKILL_NAME[] = {
    "None", "MaxHP", "MaxLifeBottle", "PunchPower", "SpinJump", "FragmentJumpDownAttack", "HandSlapBlowFragment",
    "StyleMaxTime", "DrummingTime", "MaxAdrenalineBottle", "HandSlapItemGetArea", "HandSlapSonarRange",
    "FragmentBoardTime", "SkateboardOnWater", "KongChargePunch", "KongChargeTime", "KongChargeSuperArmor", "KongGolden",
    "ZebraBrakeAttack", "ZebraChargeDash", "ZebraSwingSpinAttack", "ZebraSwingSpinShoot", "ZebraGolden", "OstrichGlider",
    "OstrichFlapSpeed", "OstrichEggBomb", "OstrichGolden", "ElephantMaxFragment", "ElephantVacuumTime",
    "ElephantVacuumRange", "ElephantStockTime", "ElephantGolden", "SnakeChargeBlast", "SnakeSlowTime",
    "SnakeChargeJumpInAir", "SnakeDownPunch", "SnakeGolden"};
enum { N_SKILL = sizeof SKILL_NAME / sizeof *SKILL_NAME };
static uint32_t skill_top[N_SKILL];   // each skill's top level in the skill menu; 0 for None
static int skills_in;                 // the skills SkillMenuPlacement gave a top level
// The wardrobe's categories: the shop's CategoryId, the hash of the save's BoolArray of the outfits owned (entry
// IdNN, or IdNN * 3 + variation for Pauline's dresses) and of its IntArray of levels (entry IdNN; 0 when none).
enum { N_CATEGORY = 4 };
static const struct { const char *name; uint32_t owned, level; } CATEGORY[N_CATEGORY] = {
    {"Player_Color", 0xff8fc539u, 0}, {"Pauline_Wear", 0x3fd8ed64u, 0xa7d0c560u},
    {"Player_Jeans", 0x75df8a4du, 0xd5e194d5u}, {"Player_Tie", 0x81cb8566u, 0xeb2c2fcau}};
typedef struct { uint8_t category, top; uint16_t owned, level; } Outfit;   // top 0: no levels to buy
static Outfit outfits[256];
static int noutfits, nupgradable;   // the outfits, and those with levels to buy
static uint32_t *radiance;          // the hashes of the guids in the Radiance Layer's stage file, sorted
static size_t nradiance;
static volatile int32_t index_state;   // 0 not started, 1 building, 2 built, -1 failed (no layer achievements)

static int by_hash(const void *a, const void *b) {
    uint32_t x = ((const Checkpoint *)a)->hash, y = ((const Checkpoint *)b)->hash;
    return x < y ? -1 : x > y;
}

static int by_u32(const void *a, const void *b) {
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return x < y ? -1 : x > y;
}

// ---- just enough BYML (version 2 and later, either byte order) to read GameDataList's structs and the stage files'
// objects.
typedef struct { const uint8_t *d; size_t n; int be; uint32_t keys, strs; } Byml;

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

// String i of the string table, or NULL when it is not there.
static const char *str(const Byml *b, uint32_t i) {
    uint32_t n;
    if (node(b, b->strs, &n) != 0xC2 || i >= n) return NULL;
    size_t s = (size_t)b->strs + b32(b, (size_t)b->strs + 4 + 4ull * i);
    return s < b->n && memchr(b->d + s, 0, b->n - s) ? (const char *)b->d + s : NULL;
}

// The string value of key in the dictionary at o, or NULL.
static const char *get_str(const Byml *b, uint32_t o, const char *key) {
    uint32_t v;
    return get(b, o, key, &v) == 0xA0 ? str(b, v) : NULL;
}

typedef struct { uint32_t key, value; } Pair;

static int by_key(const void *a, const void *b) {
    uint32_t x = ((const Pair *)a)->key, y = ((const Pair *)b)->key;
    return x < y ? -1 : x > y;
}

static int by_value(const void *a, const void *b) {
    uint32_t x = ((const Pair *)a)->value, y = ((const Pair *)b)->value;
    return x < y ? -1 : x > y;
}

// The newest GameDataList in the RomFS, decompressed, and its Data dictionary; NULL if none.
static uint8_t *gdl_load(Byml *b, uint32_t *data) {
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
    if (d && (ZSTD_decompress(d, (size_t)raw, z, zn) != raw || raw < 16 || (d[0] != 'B' && d[0] != 'Y'))) free(d), d = NULL;
    free(z);
    if (!d) return NULL;
    *b = (Byml){d, (size_t)raw, d[0] == 'B', 0, 0};
    b->keys = b32(b, 4);
    if (get(b, b32(b, 12), "Data", data) != 0xC1) free(d), d = NULL;
    return d;
}

// The (Hash, Value) pairs of the struct in the array structs (n entries) whose Hash is want, sorted by order; NULL if
// none.
static Pair *find_struct(const Byml *b, uint32_t structs, uint32_t n, uint32_t want,
                         int (*order)(const void *, const void *), size_t *count) {
    uint32_t el, k, v, dv, nv;
    Pair *out = NULL;
    *count = 0;
    for (uint32_t i = 0; i < n; i++) {
        if (at(b, structs, n, i, &el) != 0xC1 || !get(b, el, "Hash", &v) || v != want) continue;
        if (get(b, el, "DefaultValue", &dv) != 0xC0 || node(b, dv, &nv) != 0xC0 ||
            !(out = malloc(sizeof *out * (nv + 1ull))))
            break;
        for (uint32_t j = 0; j < nv; j++)
            if (at(b, dv, nv, j, &el) == 0xC1 && get(b, el, "Hash", &k) && get(b, el, "Value", &v))
                out[(*count)++] = (Pair){k, v};
        qsort(out, *count, sizeof *out, order);
        break;
    }
    return out;
}

// The members of the struct whose name hashes to want, in the newest GameDataList in the RomFS: (Hash, Value) pairs,
// sorted by order (by_key or by_value); NULL if none. CheckPointList: the Bools' hashes as values; FossilList: each
// fossil's struct; the challenge doors' struct: each door's Bool, keyed by the hash of the door's Id.
static Pair *struct_members(uint32_t want, int (*order)(const void *, const void *), size_t *count) {
    Byml b;
    uint32_t data, structs, n;
    uint8_t *d = gdl_load(&b, &data);
    Pair *out = NULL;
    *count = 0;
    if (d && get(&b, data, "Struct", &structs) == 0xC0 && node(&b, structs, &n) == 0xC0)
        out = find_struct(&b, structs, n, want, order, count);
    free(d);
    return out;
}

// The Floats one level down the struct want (VoxelDestruction: one struct per terrain type, whose Float is the m³
// smashed), sorted; NULL if none.
static uint32_t *struct_floats(uint32_t want, size_t *count) {
    Byml b;
    uint32_t data, structs, floats, n, nf, el, v;
    uint8_t *d = gdl_load(&b, &data);
    uint32_t *out = NULL, *fl = NULL;
    size_t nsub = 0, k = 0;
    Pair *sub = NULL;
    *count = 0;
    if (!d || get(&b, data, "Struct", &structs) != 0xC0 || node(&b, structs, &n) != 0xC0 ||
        get(&b, data, "Float", &floats) != 0xC0 || node(&b, floats, &nf) != 0xC0 ||
        !(sub = find_struct(&b, structs, n, want, by_value, &nsub)) || !(fl = malloc(4ull * nf + 4)))
        goto done;
    for (uint32_t i = 0; i < nf; i++)   // every Float GameDataList declares
        if (at(&b, floats, nf, i, &el) == 0xC1 && get(&b, el, "Hash", &v)) fl[k++] = v;
    qsort(fl, k, 4, by_u32);
    size_t cap = 0;
    for (uint32_t i = 0; i < n; i++) {   // one pass over the structs: those want lists as its members
        uint32_t h, dv, nv, el2;
        Pair key = {0, 0};
        if (at(&b, structs, n, i, &el) != 0xC1 || !get(&b, el, "Hash", &h)) continue;
        key.value = h;
        if (!bsearch(&key, sub, nsub, sizeof key, by_value) || get(&b, el, "DefaultValue", &dv) != 0xC0 ||
            node(&b, dv, &nv) != 0xC0)
            continue;
        for (uint32_t j = 0; j < nv; j++) {
            if (at(&b, dv, nv, j, &el2) != 0xC1 || !get(&b, el2, "Value", &v) || !bsearch(&v, fl, k, 4, by_u32)) continue;
            if (*count == cap) {
                uint32_t *grown = realloc(out, 4 * (cap = cap ? cap * 2 : 512));
                if (!grown) {
                    free(out), out = NULL, *count = 0;
                    goto done;
                }
                out = grown;
            }
            out[(*count)++] = v;
        }
    }
    if (out) qsort(out, *count, 4, by_u32);
done:
    free(sub), free(fl), free(d);
    return out;
}

static int is_guid(const uint8_t *s) {   // 8-4-4-4-12 lowercase hex digits
    for (int i = 0; i < 36; i++) {
        int dash = i == 8 || i == 13 || i == 18 || i == 23;
        if (dash ? s[i] != '-' : !((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'f'))) return 0;
    }
    return 1;
}

static int add_entry(size_t *cap, uint32_t hash, int layer) {
    if (ncps == *cap) {
        Checkpoint *grown = realloc(cps, (*cap ? *cap * 2 : 256) * sizeof *cps);
        if (!grown) return 0;
        cps = grown, *cap = *cap ? *cap * 2 : 256;
    }
    cps[ncps++] = (Checkpoint){hash, layer};
    return 1;
}

// What a walk through a stage file's objects adds to the index: the stage (an index of STAGES, or -1 for Nostalgia
// Country's course) and the challenge doors' struct.
typedef struct { size_t *cap; int stage; const Pair *doors; size_t ndoors; } Walk;

// A gem's Bool "BananamondList.<guid>.IsBroken", true once the player has it; the guid is the gem object's Guid.
static void add_gem(const Byml *b, uint32_t o, int kind, Walk *w) {
    const char *guid = get_str(b, o, "Guid");
    char name[64];
    if (guid && strlen(guid) == 36) add_entry(w->cap, mmh3(name, snprintf(name, sizeof name, "BananamondList.%s.IsBroken", guid)), kind);
}

// One placed object (the dictionary at o, ObjectName name): a challenge door, a Quiztone or Smashintone with the gem it
// gives (inline in its Links), or Nostalgia Country's hanging gem, the one in DK's treehouse at the start.
static void add_object(const Byml *b, uint32_t o, const char *name, Walk *w) {
    uint32_t v, links, gems, n, el;
    if (w->stage >= 0 && !strcmp(name, "DoorChallengeCourse")) {
        const char *id = get_str(b, o, "Id");
        if ((get(b, o, "IsDummy", &v) == 0xD0 && v) || !id || strlen(id) != 36) return;   // stand-ins never open
        Pair key = {mmh3(id, 36), 0}, *door = w->doors ? bsearch(&key, w->doors, w->ndoors, sizeof key, by_key) : NULL;
        if (!door) return;
        int kind = K_RUIN, t = get(b, o, "Index", &v);
        for (int k = 0; k < N_COUNTRY; k++)
            if ((t == 0xD1 || t == 0xD3) && v == COUNTRIES[k].index && !strcmp(STAGES[w->stage].stage, COUNTRIES[k].stage))
                kind = COUNTRY + k;
        add_entry(w->cap, door->value, kind);
    } else if (w->stage >= 0 && (!strcmp(name, "Npc2VoxelQuizChan") || !strcmp(name, "Npc2VoxelBreakAchievement"))) {
        if (get(b, o, "Links", &links) != 0xC1 || get(b, links, "BananamondSub", &gems) != 0xC0 || node(b, gems, &n) != 0xC0)
            return;
        for (uint32_t i = 0; i < n; i++)
            if (at(b, gems, n, i, &el) == 0xC1) add_gem(b, el, name[9] == 'Q' ? K_QUIZ : K_SMASH, w);
    } else if (w->stage < 0 && !strcmp(name, "BananamondSubHang")) {
        add_gem(b, o, TREEHOUSE, w);
    }
}

// Every dictionary with an ObjectName under the node at o.
static void walk(const Byml *b, uint32_t o, int depth, Walk *w) {
    uint32_t n, v;
    int t = node(b, o, &n);
    if ((t != 0xC0 && t != 0xC1) || depth > 32) return;
    const char *name = t == 0xC1 ? get_str(b, o, "ObjectName") : NULL;
    if (name) add_object(b, o, name, w);
    for (uint32_t i = 0; i < n; i++) {
        int et;
        if (t == 0xC0) et = at(b, o, n, i, &v);
        else if ((size_t)o + 12 + 8ull * i <= b->n) et = b->d[o + 7 + 8ull * i], v = b32(b, (size_t)o + 8 + 8ull * i);
        else break;
        if (et == 0xC0 || et == 0xC1) walk(b, v, depth + 1, w);
    }
}

// The objects of every little-endian BYML in a stage file (a SARC of BYMLs, found by their "YB" headers).
static void walk_stage(const uint8_t *d, size_t n, Walk *w) {
    for (size_t i = 0; i + 16 <= n; i++) {
        if (d[i] != 'Y' || d[i + 1] != 'B' || d[i + 2] < 2 || d[i + 2] > 10 || d[i + 3]) continue;
        Byml b = {d + i, n - i, 0, 0, 0};
        uint32_t c, root;
        b.keys = b32(&b, 4), b.strs = b32(&b, 8), root = b32(&b, 12);
        if (node(&b, b.keys, &c) == 0xC2 && node(&b, b.strs, &c) == 0xC2) walk(&b, root, 0, w);
    }
}

// A stage file, decompressed; NULL when it is not in the RomFS.
static uint8_t *load_stage(const char *path, size_t *size) {
    uint64_t n = 0;
    uint8_t *z = romfs_load(path, &n);
    unsigned long long raw = z ? ZSTD_getFrameContentSize(z, n) : 0;
    uint8_t *b = z && raw < (256ull << 20) && raw ? malloc((size_t)raw) : NULL;
    if (b && ZSTD_decompress(b, (size_t)raw, z, n) != raw) free(b), b = NULL;
    free(z);
    *size = b ? (size_t)raw : 0;
    if (!b) rt_log("achievements: cannot read %s; its achievements stay locked", path);
    return b;
}

// The checkpoints and the fossils, with their layers: every guid in each layer's stage file whose CheckPointList flag or
// FossilList struct GameDataList declares. The stage files hold the guids of every object, so an unchecked guid could
// share its hash with an unrelated flag (three do on 1.0.0). Then the challenge doors, the Quiztones' and Smashintones'
// gems and the treehouse gem, from the objects themselves. 2 when built, -1 when there is nothing to go by.
// Each skill's top level: the number of LevelInfos its cell in SkillMenuPlacement lists.
static void load_skills(void) {
    uint64_t n = 0;
    uint8_t *d = romfs_load("System/CombinationDataTableData/SkillMenuPlacement.pp__CombinationDataTableData.bgyml", &n);
    memset(skill_top, 0, sizeof skill_top), skills_in = 0;
    if (d && n >= 16 && ((d[0] == 'Y' && d[1] == 'B') || (d[0] == 'B' && d[1] == 'Y'))) {
        Byml b = {d, (size_t)n, d[0] == 'B', 0, 0};
        uint32_t c, cells, nc, el, levels, nl;
        b.keys = b32(&b, 4), b.strs = b32(&b, 8);
        if (node(&b, b.keys, &c) == 0xC2 && node(&b, b.strs, &c) == 0xC2 &&
            get(&b, b32(&b, 12), "CellList", &cells) == 0xC1 && node(&b, cells, &nc) == 0xC1)
            for (uint32_t i = 0; i < nc && (size_t)cells + 12 + 8ull * i <= n; i++) {
                if (d[cells + 7 + 8 * i] != 0xC1) continue;
                el = b32(&b, (size_t)cells + 8 + 8ull * i);
                const char *type = get_str(&b, el, "SkillType");
                if (!type || get(&b, el, "LevelInfos", &levels) != 0xC0 || node(&b, levels, &nl) != 0xC0 || !nl) continue;
                for (int k = 1; k < N_SKILL; k++)
                    if (!skill_top[k] && !strcmp(type, SKILL_NAME[k])) skill_top[k] = nl, skills_in++;
            }
    }
    free(d);
}

// The outfits the wardrobe shop sells, from its elements in the RomFS.
static void load_outfits(void) {
    size_t n = 0;
    uint8_t *d = load_stage("Shop/WardrobeShopElement.alsarc.zs", &n);
    noutfits = nupgradable = 0;
    int full = 0;
    for (size_t i = 0; d && i + 16 <= n; i++) {   // each element is a little-endian BYML of the archive
        if (d[i] != 'Y' || d[i + 1] != 'B' || d[i + 2] < 2 || d[i + 2] > 10 || d[i + 3]) continue;
        Byml b = {d + i, n - i, 0, 0, 0};
        uint32_t c, root = b32(&b, 12), cost, v;
        b.keys = b32(&b, 4), b.strs = b32(&b, 8);
        if (node(&b, b.keys, &c) != 0xC2 || node(&b, b.strs, &c) != 0xC2 || get(&b, root, "CostLv1", &cost) != 0xC1)
            continue;
        const char *cat = get_str(&b, root, "CategoryId"), *id = get_str(&b, root, "ItemId"),
                   *var = get_str(&b, root, "VariationId");
        int k = 0, item = id && !strncmp(id, "Id", 2) ? atoi(id + 2) : 1, top = 1;
        while (k < N_CATEGORY && strcmp(cat ? cat : "Player_Tie", CATEGORY[k].name)) k++;
        if (k == N_CATEGORY || item < 1 || item > 99) continue;   // Empty, or a category not known here
        char key[8];
        for (int lv = 2; lv <= 99; lv++, top++)
            if (snprintf(key, sizeof key, "CostLv%d", lv), get(&b, root, key, &cost) != 0xC1) break;
        Outfit o = {(uint8_t)k, (uint8_t)(get(&b, root, "IsFortifiable", &v) == 0xD0 && v ? top : 0), (uint16_t)item,
                    (uint16_t)item};
        if (CATEGORY[k].level == 0) o.top = 0;
        if (k == 1) o.owned = (uint16_t)(item * 3 + (var && *var >= 'A' && *var <= 'C' ? *var - 'A' : 0));
        int dup = 0;
        for (int j = 0; j < noutfits; j++)
            if (outfits[j].category == o.category && outfits[j].owned == o.owned) {
                dup = 1;
                if (o.top > outfits[j].top) outfits[j].top = o.top;
            }
        if (dup) continue;
        if (noutfits < (int)(sizeof outfits / sizeof *outfits)) outfits[noutfits++] = o;
        else full = 1;
    }
    free(d);
    for (int j = 0; j < noutfits; j++) nupgradable += outfits[j].top > 0;
    if (full) rt_log("achievements: the wardrobe has more outfits than its table; the outfit achievements stay locked");
    if (full) noutfits = nupgradable = 0;
}

static int build_index(void) {
    size_t nflags = 0, nfossils = 0, ndoors = 0, cap = 0;
    Pair *flags = struct_members(mmh3("CheckPointList", 14), by_value, &nflags);
    Pair *fossils = struct_members(mmh3("FossilList", 10), by_value, &nfossils);
    // The challenge doors' struct (the name is not known; this is its hash): one Bool per DoorChallengeCourse,
    // RandomShelter and DoorBonusStage, keyed by the hash of the door's Id, true once the player beat what is behind it.
    // On players' saves a course's door is true whenever the player has any of its gems, and every door is on a save
    // with every course done; a City Smash course beaten under the score for a gem is true with no gem.
    Pair *doors = struct_members(0x862d7315u, by_key, &ndoors);
    load_skills();
    load_outfits();
    free(smashed);
    smashed = struct_floats(mmh3("VoxelDestruction", 16), &nsmashed);
    if (!flags || !nflags) {
        rt_log("achievements: no CheckPointList in GameDataList; the layer achievements stay locked");
        free(flags), free(fossils), free(doors);
        return -1;
    }
    int missing = 0;
    for (int s = 0; s <= (int)(sizeof STAGES / sizeof *STAGES); s++) {
        char path[128];
        int last = s == (int)(sizeof STAGES / sizeof *STAGES);   // Nostalgia Country's course, after the layers
        if (last) snprintf(path, sizeof path, "StageData/StandardAthletic_2DStage.alsarc.zs");
        else snprintf(path, sizeof path, "StageData/%sLevelStage.alsarc.zs", STAGES[s].stage);
        size_t raw;
        uint8_t *b = load_stage(path, &raw);
        if (!b) {   // the "every X" targets would shrink to what loaded: leave those locked
            missing = 1;
            continue;
        }
        Walk w = {&cap, last ? -1 : s, doors, ndoors};
        walk_stage(b, raw, &w);
        if (last) {
            free(b);
            continue;
        }
        char name[16 + 37] = "CheckPointList.", fossil[12 + 37 + 6] = "FossilList.";
        size_t rcap = 0;
        for (size_t i = 0; i + 36 <= raw; i++) {
            if (!is_guid(b + i) || (i && b[i - 1] != 0) || (i + 36 < raw && b[i + 36] != 0)) continue;
            if (STAGES[s].layer == L_RADIANCE) {
                if (nradiance == rcap) {
                    uint32_t *grown = realloc(radiance, (rcap ? rcap * 2 : 1024) * 4);
                    if (grown) radiance = grown, rcap = rcap ? rcap * 2 : 1024;
                }
                if (nradiance < rcap) radiance[nradiance++] = mmh3(b + i, 36);
            }
            memcpy(name + 15, b + i, 36);
            Pair h = {0, mmh3(name, 51)};
            if (bsearch(&h, flags, nflags, sizeof h, by_value) && !add_entry(&cap, h.value, STAGES[s].layer)) break;
            if (STAGES[s].fossil >= 0 && fossils) {
                memcpy(fossil + 11, b + i, 36);
                Pair f = {0, mmh3(fossil, 47)};
                if (bsearch(&f, fossils, nfossils, sizeof f, by_value)) {
                    memcpy(fossil + 47, ".IsGet", 6);
                    if (!add_entry(&cap, mmh3(fossil, 53), FOSSIL + STAGES[s].fossil)) break;
                }
            }
            i += 35;
        }
        free(b);
    }
    free(flags), free(fossils), free(doors);
    if (nradiance) qsort(radiance, nradiance, 4, by_u32);
    size_t kept = 0, ncheck = 0, nfound = 0;
    if (ncps) qsort(cps, ncps, sizeof *cps, by_hash);
    for (size_t i = 0; i < ncps; i++) {   // a guid can occur more than once in a stage file
        if (kept && cps[kept - 1].hash == cps[i].hash) continue;
        cps[kept++] = cps[i];
        int k = cps[i].layer;
        if (k >= FOSSIL && k < FOSSIL + N_FOSSIL) fossils_in[k - FOSSIL]++, nfound++;
        else if (k == K_RUIN || (k >= COUNTRY && k < COUNTRY + N_COUNTRY)) ruins_in++;
        else if (k == K_QUIZ) quiz_in++;
        else if (k == K_SMASH) smash_in++;
        else if (k < L_N) ncheck++;
    }
    ncps = kept;
    if (missing) ruins_in = quiz_in = smash_in = 0;
    rt_log("achievements: %zu of the %zu checkpoints and %zu of the %zu fossils GameDataList declares found in the "
           "layers' stages; %d challenge doors, %d Quiztones, %d Smashintones, %zu terrain types, %d skills, %d outfits",
           ncheck, nflags, nfound, nfossils, ruins_in, quiz_in, smash_in, nsmashed, skills_in, noutfits);
    return ncheck ? 2 : -1;
}

// The index thread: waits for the game to mount its RomFS (up to two minutes), then builds the index once.
static void index_thread(void *arg) {
    (void)arg;
    for (int i = 0; i < 600 && !romfs_mounted(); i++) plat_sleep_ms(200);
    plat_xchg32(&index_state, build_index());
}

// What a slot's progress.sav reached: one bit per layer with an activated checkpoint, bit L_N when the story ended,
// bit FOSSIL + k when every fossil of fossil layer k is collected, STYLE + k for each Bananza, BOSS_POPPY and
// BOSS_GRUMPY for the Radiance Layer's bosses, GOLD at 10,000 gold or more, COUNTRY + k and TREEHOUSE as they are and
// RUINS, QUIZ and SMASH when every one is done. got, when given, receives how many doors, Quiztone gems and
// Smashintone gems the save has. -1 when the file is missing or not a GameData save this reader knows.
static int64_t progress_of(const char *path, int got_out[3]) {
    uint64_t n = 0;
    uint8_t *b = plat_file_read(path, &n);
    int64_t mask = -1;
    uint32_t magic, end;
    if (!b || n < 0x28) goto done;
    memcpy(&magic, b, 4), memcpy(&end, b + 8, 4);
    if (magic != 0x01020304u || end < 0x28 || end > n) goto done;
    const uint32_t is_clear = mmh3("IsClear", 7), style = mmh3("PlayerStyle", 11), boss = mmh3("Boss", 4),
                   money = mmh3("Money", 5), trials = mmh3("IsClearTrial", 12), skill = mmh3("SkillLevel", 10);
    int got[N_FOSSIL] = {0}, section = 0, ruins = 0, quiz = 0, smash = 0;
    uint32_t owned_at[N_CATEGORY] = {0}, level_at[N_CATEGORY] = {0};   // where each category's arrays are, 0 none
    mask = 0;
    for (uint32_t o = 0x28; o + 8 <= end; o += 8) {
        uint32_t h, v, count;
        memcpy(&h, b + o, 4), memcpy(&v, b + o + 4, 4);
        if (!h) {   // the next type's section
            section++;
            continue;
        }
        for (int k = 0; k < N_CATEGORY && v >= 8 && v <= n - 4; k++) {
            if (section == 1 && h == CATEGORY[k].owned) owned_at[k] = v;
            if (section == 3 && CATEGORY[k].level && h == CATEGORY[k].level) level_at[k] = v;
        }
        if (section == 1 && h == style && v <= n - 4) {
            memcpy(&count, b + v, 4);
            for (uint32_t k = 0; k < N_STYLE && k < count && v + 4 + k / 8 < n; k++)
                if (b[v + 4 + k / 8] >> (k % 8) & 1) mask |= 1ll << (STYLE + k);
        } else if (section == 1 && h == trials && v <= n - 4) {   // the five elders' rehearsals, all of them
            memcpy(&count, b + v, 4);
            uint32_t k = 0;
            while (k < count && v + 4 + k / 8 < n && b[v + 4 + k / 8] >> (k % 8) & 1) k++;
            if (count && k == count) mask |= 1ll << REHEARSALS;
        } else if (section == 3 && h == skill && v <= n - 4 && skills_in == N_SKILL - 1) {   // the whole skill tree
            memcpy(&count, b + v, 4);
            int k = 1;
            for (int32_t level; k < N_SKILL && (uint32_t)k < count && v + 8 + 4ull * k <= n; k++) {
                memcpy(&level, b + v + 4 + 4 * k, 4);
                if (level < 0 || (uint32_t)level < skill_top[k]) break;
            }
            if (k == N_SKILL) mask |= 1ll << SKILLS;
        } else if (section == 17 && h == boss && v <= n - 4) {
            memcpy(&count, b + v, 4);
            for (uint32_t k = 0; k < count && v + 4 + 64ull * (k + 1) <= n; k++) {
                const char *s = (const char *)b + v + 4 + 64 * k;
                size_t len = strnlen(s, 64);
                uint32_t g = mmh3(s, len);
                if (len == 36 && nradiance && bsearch(&g, radiance, nradiance, 4, by_u32)) mask |= 1ll << BOSS_POPPY;
                if (len == 14 && !memcmp(s, "DonZainLv2Save", 14)) mask |= 1ll << BOSS_GRUMPY;
            }
        } else if (section == 22 && h == money && v <= n - 8) {
            int64_t gold;
            memcpy(&gold, b + v, 8);
            if (gold >= 10000 * 1000ll) mask |= 1ll << GOLD;
        }
        if (section == 4 && nsmashed && bsearch(&h, smashed, nsmashed, 4, by_u32)) {
            float m3;
            memcpy(&m3, &v, 4);
            if (m3 >= 100000.0f) mask |= 1ll << SMASH_100K;
        }
        if (section || !v) continue;
        if (h == is_clear) mask |= 1ll << L_N;
        Checkpoint key = {h, 0}, *c = ncps ? bsearch(&key, cps, ncps, sizeof *cps, by_hash) : NULL;
        int k = c ? c->layer : -1;
        if (k >= FOSSIL && k < FOSSIL + N_FOSSIL) got[k - FOSSIL]++;
        else if (k == K_RUIN) ruins++;
        else if (k >= COUNTRY && k < COUNTRY + N_COUNTRY) ruins++, mask |= 1ll << k;
        else if (k == K_QUIZ) quiz++;
        else if (k == K_SMASH) smash++;
        else if (k >= 0) mask |= 1ll << k;   // a layer, or TREEHOUSE
    }
    for (int k = 0; k < N_FOSSIL; k++)
        if (fossils_in[k] && got[k] >= fossils_in[k]) mask |= 1ll << (FOSSIL + k);
    if (noutfits) {   // the wardrobe: any outfit bought, all of them, every upgradable one at its top level
        int any = 0, all = 1, max = 1;
        for (int i = 0; i < noutfits; i++) {
            const Outfit *o = &outfits[i];
            uint32_t at = owned_at[o->category], count = 0, lat = level_at[o->category];
            int has = 0;
            if (at) memcpy(&count, b + at, 4);
            if (at && o->owned < count && at + 4ull + o->owned / 8 < n) has = b[at + 4 + o->owned / 8] >> (o->owned % 8) & 1;
            any |= has, all &= has;
            if (o->top) {
                int32_t level = 0;
                if (lat) memcpy(&count, b + lat, 4);
                if (lat && o->level < count && lat + 8ull + 4ull * o->level <= n) memcpy(&level, b + lat + 4 + 4 * o->level, 4);
                if (level < o->top) max = 0;
            }
        }
        if (any) mask |= 1ll << OUTFIT_FIRST;
        if (all) mask |= 1ll << OUTFITS_ALL;
        if (max && nupgradable) mask |= 1ll << OUTFITS_MAX;
    }
    if (ruins_in && ruins >= ruins_in) mask |= 1ll << RUINS;
    if (quiz_in && quiz >= quiz_in) mask |= 1ll << QUIZ;
    if (smash_in && smash >= smash_in) mask |= 1ll << SMASH;
    if (got_out) got_out[0] = ruins, got_out[1] = quiz, got_out[2] = smash;
done:
    free(b);
    return mask;
}

// The events a progress mask gives. "Clear <layer> and dive onward" is reaching the layer after it, or any later one:
// a layer with no checkpoint the player activated still counts once they are past it. The Divide leads to the Freezer
// or the Forest Layer and both lead on to The Junction, so the Divide counts as cleared on reaching either, and each of
// the two on reaching it and The Junction or later. The story's end gives both finale achievements, Ingot Isle cleared
// gives Odd Rock's rescue and The Junction cleared the Void Kong fight.
static int64_t events_of(int64_t progress) {
    int64_t ev = 0, mask = progress & ~SAVE_BITS;   // the layers and the finale; the save's own bits pass through
    // bit i: layer i cleared (DIVE[i]); bit L_N: the finale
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
    if (ev >> (L_LAGOON - 1) & 1) ev |= 1ll << ODD_ROCK;   // layer_01_dive
    if (ev >> (L_JUNCTION - 1) & 1) ev |= 1ll << BOSS_VOID;   // layer_08_dive
    return ev | (progress & SAVE_BITS);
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
    for (int k = 0; k < N_FOSSIL; k++)
        if (ev >> (FOSSIL + k) & 1) {
            char name[24];
            snprintf(name, sizeof name, "fossils_%02d_all", k + 1);
            ach_event(name, earlier);
        }
    for (int k = 0; k < N_STYLE; k++)
        if (ev >> (STYLE + k) & 1) ach_event(STYLE_EVENT[k], earlier);
    for (int k = 0; k < N_COUNTRY; k++)
        if (ev >> (COUNTRY + k) & 1) ach_event(COUNTRIES[k].event, earlier);
    static const struct { int bit; const char *name; } ONE[] = {
        {ODD_ROCK, "odd_rock_friend"}, {BOSS_VOID, "boss_void_mid"}, {BOSS_POPPY, "boss_poppy_final"},
        {BOSS_GRUMPY, "boss_grumpy_final"}, {GOLD, "gold_10000"}, {TREEHOUSE, "gem_treehouse"},
        {RUINS, "ruins_all"}, {QUIZ, "quiz_all"}, {SMASH, "smashintone_all"}, {REHEARSALS, "rehearsals_all"},
        {SMASH_100K, "smash_100k"}, {SKILLS, "skills_max"},
        {OUTFIT_FIRST, "outfit_first"}, {OUTFITS_ALL, "outfits_all"}, {OUTFITS_MAX, "outfits_max"}};
    for (size_t i = 0; i < sizeof ONE / sizeof *ONE; i++)
        if (ev >> ONE[i].bit & 1) ach_event(ONE[i].name, earlier);
}

// DK Artist is its own stage, StageData/SculptureSceneStage (the title screen's + button opens it; checked on 1.0.0):
// the time from opening it to the next stage opened is time in DK Artist, added up over the session for artist_20min.
// ponytail: the title screen opens no stage, so time idle there after leaving DK Artist counts until a game loads, and
// a session's time is not kept for the next one; a per-player total in a file would fix the second.
enum { ARTIST_MS = 20 * 60 * 1000 };
static int64_t artist_since, artist_total;   // ms of plat_now_ms; since is 0 outside DK Artist

static void artist_note(const char *path, int64_t now) {
    if (!path || !strstr(path, "StageData/") || !strstr(path, ".alsarc")) return;
    int in = strstr(path, "/SculptureSceneStage.") != NULL;
    // Any thread opens files. Leaving takes since with one exchange, so two openers cannot both add the stint, and
    // clears it before adding, so artist_ms reading in between undercounts for a frame instead of counting it twice.
    if (in) {
        int64_t zero = 0;
        __atomic_compare_exchange_n(&artist_since, &zero, now ? now : 1, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    } else {
        int64_t since = __atomic_exchange_n(&artist_since, 0, __ATOMIC_SEQ_CST);
        if (since) __atomic_fetch_add(&artist_total, now - since, __ATOMIC_SEQ_CST);
    }
}

// The time in DK Artist so far, at now.
static int64_t artist_ms(int64_t now) {
    int64_t since = __atomic_load_n(&artist_since, __ATOMIC_SEQ_CST);
    return __atomic_load_n(&artist_total, __ATOMIC_SEQ_CST) + (since ? now - since : 0);
}

// Every file open (input.c input_file_opened, the game's file-open thread).
void ach_file_opened(const char *path) { artist_note(path, (int64_t)plat_now_ms()); }

void ach_frame(void) {
    rl_ach_frame();
    if (!ach_on) return;
    static int artist_sent;
    if (!artist_sent && artist_ms((int64_t)plat_now_ms()) >= ARTIST_MS) artist_sent = 1, ach_event("artist_20min", 0);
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
        int64_t now = progress_of(path, NULL);
        if (now < 0) continue;
        if (!(seen >> slot & 1)) {
            int64_t before = -1;
            if (old_root) {
                snprintf(path, sizeof path, "%s/%d/progress.sav", old_root, slot);
                before = progress_of(path, NULL);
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
        {L(L_INGOT) | L(L_LAGOON), L(L_INGOT) | L(ODD_ROCK)},
        {L(L_HILLTOP), L(L_INGOT) | L(L_LAGOON) | L(ODD_ROCK)},   // a layer with no activated checkpoint counts once past it
        {L(L_FOREST), (L(L_FREEZER) - 1) | L(ODD_ROCK)},   // the Divide cleared by reaching the Forest; the Forest not yet
        {L(L_FREEZER) | L(L_JUNCTION), ((L(L_JUNCTION) - 1) & ~L(L_FOREST)) | L(ODD_ROCK)},   // the Forest skipped
        {L(L_FREEZER) | L(L_FOREST) | L(L_RESORT), L(L_RESORT) - 1 | L(ODD_ROCK) | L(BOSS_VOID)},
        {L(L_CORE + 1) - 1, L(L_CORE) - 1 | L(ODD_ROCK) | L(BOSS_VOID)},   // at the Planet Core, the story not finished
        {L(L_N + 1) - 1, ((L(L_N + 1) - 1) & ~L(L_CORE)) | L(ODD_ROCK) | L(BOSS_VOID)},   // 16 dives and the finale
        {L(L_LAGOON) | L(FOSSIL), L(L_INGOT) | L(FOSSIL) | L(ODD_ROCK)},   // Lagoon's fossils all collected
        {L(L_LAGOON) | FOSSIL_BITS, L(L_INGOT) | FOSSIL_BITS | L(ODD_ROCK)},   // every fossil
        {L(L_INGOT) | L(STYLE) | L(GOLD), L(STYLE) | L(GOLD)},   // the save's own bits pass through as they are
        {L(L_LAGOON) | (SAVE_BITS & ~FOSSIL_BITS), L(L_INGOT) | L(ODD_ROCK) | (SAVE_BITS & ~FOSSIL_BITS)},
        {L(L_INGOT) | L(COUNTRY + 3) | L(RUINS) | L(REHEARSALS) | L(SKILLS) | L(OUTFITS_MAX),
         L(COUNTRY + 3) | L(RUINS) | L(REHEARSALS) | L(SKILLS) | L(OUTFITS_MAX)},   // not counted as layers past Ingot Isle
#undef L
    };
    int fails = 0;
    for (size_t i = 0; i < sizeof T / sizeof *T; i++)
        if (events_of(T[i].mask) != T[i].events) {
            fails++;
            printf("achievements: events_of(0x%llx) = 0x%llx, want 0x%llx\n", (unsigned long long)T[i].mask,
                   (unsigned long long)events_of(T[i].mask), (unsigned long long)T[i].events);
        }
    // DK Artist's time: 15 minutes, a level, then 6 more minutes in it.
    int64_t keep_since = artist_since, keep_total = artist_total;
    artist_since = artist_total = 0;
    artist_note("content:/StageData/SculptureSceneStage.alsarc.zs", 1000);
    artist_note("content:/StageData/SculptureSceneStage.alsarc.zs", 2000);   // the same stage again: still from 1000
    int64_t a = artist_ms(1000 + 15 * 60000);
    artist_note("content:/StageData/LakeLevelStage.alsarc.zs", 1000 + 15 * 60000);
    int64_t b = artist_ms(1000 + 60 * 60000);
    artist_note("content:/Layout/TitleLogo.Nin_Ounce_NVN2.blarc.zs", 1000 + 61 * 60000);   // not a stage
    artist_note("content:/StageData/SculptureSceneStage.alsarc.zs", 1000 + 61 * 60000);
    int64_t c = artist_ms(1000 + 67 * 60000);
    if (a != 15 * 60000 || b != 15 * 60000 || c != 21 * 60000 || c < ARTIST_MS) {
        fails++;
        printf("achievements: DK Artist time %lld, %lld, %lld ms, want 15, 15 and 21 minutes\n", (long long)a,
               (long long)b, (long long)c);
    }
    artist_since = keep_since, artist_total = keep_total;
    return fails;
}

// --probe-achievements: the events ach_save_commit would send for a commit from the save tree DKB_ACH_OLD (optional)
// to DKB_ACH_NEW, each a save/<user> folder holding <slot>/progress.sav. Needs the RomFS for the checkpoint guids.
// With RL_SESSION set the events also go to that launcher's channel, as in a game.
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
    if (env_on("RL_SESSION")) ach_init();   // a launcher's channel: the events go through the library to it
    plat_xchg32(&index_state, build_index());
    printf("probe-achievements: %zu checkpoints, fossils, doors and gems indexed from %zu stages; %d challenge doors, "
           "%d Quiztones, %d Smashintones, %zu terrain types, %d skills, %d outfits; fossils per layer:", ncps,
           sizeof STAGES / sizeof *STAGES, ruins_in, quiz_in, smash_in, nsmashed, skills_in, noutfits);
    for (int k = 0; k < N_FOSSIL; k++) printf(" %d", fossils_in[k]);
    printf("\n");
    for (int slot = 0; slot < 16; slot++) {
        char path[1200];
        snprintf(path, sizeof path, "%s/%d/progress.sav", new_root, slot);
        int got[3];
        int64_t m = progress_of(path, got);
        if (m >= 0) printf("probe-achievements: slot %d layers 0x%05llx, fossil layers complete 0x%04llx, Bananzas 0x%02llx"
                           ", Countries 0x%x, doors %d, Quiztone gems %d, Smashintone gems %d%s%s%s%s%s%s%s%s%s%s%s\n", slot,
                           (unsigned long long)(m & 0x1ffff), (unsigned long long)((m & FOSSIL_BITS) >> FOSSIL),
                           (unsigned long long)(m >> STYLE & 0x1f), (unsigned)(m >> COUNTRY & 0xf), got[0], got[1],
                           got[2], m >> TREEHOUSE & 1 ? ", treehouse gem" : "", m >> REHEARSALS & 1 ? ", every rehearsal" : "", m >> SMASH_100K & 1 ? ", 100,000 m3 of a terrain" : "", m >> SKILLS & 1 ? ", skill tree maxed" : "",
                           m >> OUTFIT_FIRST & 1 ? ", an outfit bought" : "", m >> OUTFITS_ALL & 1 ? ", every outfit" : "",
                           m >> OUTFITS_MAX & 1 ? ", every outfit upgraded" : "",
                           m >> BOSS_POPPY & 1 ? ", Poppy Kong beaten in Radiance" : "",
                           m >> BOSS_GRUMPY & 1 ? ", Grumpy Kong beaten in Radiance" : "",
                           m >> GOLD & 1 ? ", 10,000 gold" : "", m >> L_N & 1 ? ", story finished" : "");
    }
    ach_save_commit(old_root, new_root);
    fire(pending_earlier, 1), fire(pending_now, 0);
    if (env_on("RL_SESSION")) {   // let the queue drain, reconnecting if the pipe was not up, then send the rest
        for (int i = 0; i < 100; i++) rl_ach_frame(), plat_sleep_ms(10);
        rl_ach_shutdown();
    }
    return index_state == 2 ? 0 : 1;
}
