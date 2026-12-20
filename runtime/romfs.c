// Adapted from MacNativeGames games/totk/runtime/romfs.c @ b75be8cf (MIT, Copyright (c) 2026 MacNativeGames
// contributors).
// Read-only game RomFS backed by the player's extracted image.
//
// Input: <romfs>/romfs.bin (rt_config()->romfs), whose six IVFC levels and SHA-256 tools/extract.py verified, and
// romfs-index.bin next to dkb.exe (DKB_ROMFS_INDEX overrides), which tools/romfs_index.py wrote together with
// romfs_config.h. fs_init checks the index's SHA-256 and layout and the image size. The full 17 GB hash runs only with
// DKB_ROMFS_VERIFY=full; a proof file (.romfs-verified-v1 next to the index, or in DKB_ROMFS_PROOF_DIR) keyed by
// the file's volume, file id, size and times skips it on later starts, DKB_ROMFS_VERIFY=force ignores the proof.
//
// Reads are positional (platform.h plat_file_pread), so threads read the image in parallel without a file-pointer
// lock. DKB_ROMFS_MMAP=1 maps the image instead.
//
// Overlays: files listed in a directory's manifest.tsv are served in place of the originals. Each line names a RomFS
// path, the overlay's size and SHA-256 and the original's SHA-256 ("-" adds a file the RomFS lacks; it is numbered
// after the RomFS's own files, file_count + k in path order). The directories, in this order: DKB_ROMFS_PATCHES and
// DKB_ROMFS_MODS; "0" = none. A missing path, a size or hash mismatch or a changed original stops the start.
// A folder without manifest.tsv is read as loose files (mods_scan.h): each file's path below the folder is its RomFS
// path, a known one replaces the original and an unknown one is added; nothing is hashed. DKB_ROMFS_MODS unset =
// the "mods" folder next to the executable.
// An overlay file is opened when the game opens it; its identity (volume, file id, size, last write) is kept from the
// start check, and an open that finds another file there stops the game.
//
// Loose mode (DKB_ROMFS_DIR, ini key romfs_dir, which the setup's "use the RomFS where it is" option writes): no
// romfs.bin; each index row is the file <romfs_dir>/<path>, opened when the game opens it. The index still decides
// what exists, so no folder is listed at start. A missing file, or one whose size differs from the index, stops the
// game with its path.
//
// .nup mode (DKB_ROMFS_NUP, ini key romfs_nup, which the setup writes for --romfs-in-place with a .nup): no romfs.bin
// and no copy at all; the game reads each file out of the player's .nup containers. The key names romfs-nup.bin, the
// map tools/extract_nup.py map_romfs wrote next to index.json: per container its size, the table-of-contents SHA-256
// of its superblock and its path, then per index row the file's extent and codec. Every container must still have the
// recorded size and table of contents, or the start stops with a message that names it. A raw file is read straight
// from its extent. A zstd file is unpacked whole when the game opens it and served from memory until the game closes
// it. Overlays and mods work as in loose mode.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zstd.h>

#include "cfg.h"
#include "draw_distance.h"
#include "fs.h"
#include "host.h"
#include "input.h"
#include "input_map.h"
#include "mods.h"
#include "mods_scan.h"
#include "romfs_config.h"
#include "romfs_path.h"
#include "platform/platform.h"
#include "sha256.h"

#define NH 65536                     // RomFS handle slots
#define READ_CHUNK (64u << 20)       // largest single read
#define HASH_CHUNK (8u << 20)
#define ADDED UINT64_MAX             // an added overlay file's index until overlay_init numbers it

typedef struct { uint64_t offset, size; uint32_t name, len; } Entry;
_Static_assert(sizeof(Entry) == 24, "index entry layout");

typedef struct { uint32_t volume, pad; uint64_t file_id, size, write_time, create_time; } Identity;   // no padding
typedef struct { uint64_t index, size; char *path, *name; Identity id; int loose; } Overlay;   // loose: from a folder without manifest.tsv

static uint8_t *index_bytes;
static size_t index_size;
static uint64_t file_count, strings_offset;
static PlatFile *image;
static const uint8_t *image_map;
static char image_file[2048];
static char loose_dir[2048];         // DKB_ROMFS_DIR: the extracted RomFS folder read in place of romfs.bin; "" = image
static int nup_mode;                 // DKB_ROMFS_NUP: the files are read out of the .nup containers
typedef struct { uint64_t offset, stored; uint32_t container; uint8_t codec, pad[3]; } NupRow;   // romfs-nup.bin row
_Static_assert(sizeof(NupRow) == 24, "nup map row layout");
static NupRow *nup_rows;             // one per index row
static PlatFile **nup_files;         // the open containers; positional reads are thread safe
static char **nup_paths;
static uint32_t nup_count;
static char index_dir[2048];         // the directory of romfs-index.bin: the proof file's default place
static char mount_name[32];
static PlatMutex lock = PLAT_MUTEX_INIT;
static uint64_t handles[NH];         // file index + 1; 0 is free
static uint32_t handle_ovl[NH];      // overlay slot + 1 of an open handle, 0 = original
static PlatFile *handle_file[NH];    // the handle's open overlay file, when handle_ovl is set
static uint8_t *handle_mem[NH];      // the unpacked bytes of an open zstd file of a .nup
static Overlay *overlays;            // sorted by RomFS index after overlay_init
static size_t noverlay, overlay_cap;
static char **added;                 // RomFS paths of the added files, sorted; added[k] is index file_count + k
static size_t nadded;

static void need(int c, const char *m) {
    if (!c) rt_fatal("RomFS: %s", m);
}

static Entry entry(uint64_t i) {
    Entry e;
    memcpy(&e, index_bytes + 24 + i * 24, 24);
    return e;
}
static const char *entry_name(Entry e) { return (const char *)index_bytes + strings_offset + e.name; }

static double now_s(void) { return (double)plat_now_ns() / 1e9; }

// ---- positional reads
// The time read_at spent making the destination writable (committing and thawing the guest's pages), per thread, so
// that a slow read's log line can tell a short memory from a slow drive (#706).
static _Thread_local uint64_t touch_ns;

// Bytes read at off (0 at or past the end of the file), -1 on an I/O error.
static int64_t read_at(PlatFile *f, void *buf, uint32_t n, uint64_t off) {
    uint64_t t0 = kern_now_ns();
    mem_touch((uintptr_t)buf, n);  // a lazily committed page fails the kernel's write too
    mem_thaw((uintptr_t)buf, n);   // the kernel's write would fail on a frozen page instead of faulting
    touch_ns += kern_now_ns() - t0;
    int op = plat_op_begin(PLAT_OP_FILE_READ, (uintptr_t)buf, n);
    int64_t got = plat_file_pread(f, buf, n, off);
    plat_op_end(op, 0);
    if (got == -2)   // a read-only page in the buffer: a frozen region missed its thaw
        rt_log("RomFS: read of %u bytes into %p refused: the buffer is not writable", n, buf);
    return got < 0 ? -1 : got;
}

static PlatFile *open_read(const char *path) { return plat_file_open(path); }

// Loose mode: opens index row i from loose_dir and checks its size; a missing or changed file stops the game.
static PlatFile *open_loose(uint64_t i) {
    Entry e = entry(i);
    char path[PLAT_PATH_MAX + 4200];
    need(snprintf(path, sizeof path, "%s/%s", loose_dir, entry_name(e)) < (int)sizeof path, "loose file path");
    PlatFile *f = open_read(path);
    PlatFileId id;
    if (!f) rt_fatal("RomFS file %s is missing: the game's RomFS folder (romfs_dir in dkb.ini) was moved or changed. "
                     "Put it back or run the setup again", path);
    if (!plat_file_id(f, &id) || id.size != e.size)
        rt_fatal("RomFS file %s has %llu bytes, the index says %llu: the RomFS folder (romfs_dir in dkb.ini) changed. "
                 "Run the setup again", path, (unsigned long long)id.size, (unsigned long long)e.size);
    return f;
}

// ---- .nup mode
// The bytes of zstd row i, unpacked into a new buffer of the index's size.
// ponytail: a zstd row is held whole in memory while it is open; stream it in blocks if a huge compressed file shows up
static uint8_t *nup_unpack(uint64_t i) {
    Entry e = entry(i);
    NupRow r = nup_rows[i];
    uint8_t *stored = malloc(r.stored ? r.stored : 1), *out = malloc(e.size ? e.size : 1);
    need(stored && out, "zstd buffers");
    for (uint64_t done = 0; done < r.stored;) {
        uint32_t chunk = r.stored - done > READ_CHUNK ? READ_CHUNK : (uint32_t)(r.stored - done);
        int64_t n = read_at(nup_files[r.container], stored + done, chunk, r.offset + done);
        if (n <= 0) rt_fatal("RomFS: read failure in %s", nup_paths[r.container]);
        done += (uint64_t)n;
    }
    size_t got = ZSTD_decompress(out, e.size, stored, r.stored);
    if (ZSTD_isError(got) || got != e.size)
        rt_fatal("RomFS: %s does not unpack from %s (%s): the .nup file changed. Run the setup again", entry_name(e),
                 nup_paths[r.container], ZSTD_isError(got) ? ZSTD_getErrorName(got) : "wrong size");
    free(stored);
    return out;
}

static const uint8_t *map_take(const uint8_t *buf, size_t len, size_t *pos, size_t n) {
    need(n <= len - *pos, "the .nup map is truncated; run the setup again");
    const uint8_t *p = buf + *pos;
    *pos += n;
    return p;
}

// Loads the map (romfs-nup.bin), opens every container and checks it against the map; any mismatch stops the game.
static void nup_init(const char *map_path) {
    PlatFile *m = open_read(map_path);
    if (!m) rt_fatal("RomFS: the .nup map %s (romfs_nup in dkb.ini) is missing. Run the setup again", map_path);
    PlatFileId id;
    need(plat_file_id(m, &id) && id.size < READ_CHUNK, "the .nup map size");
    size_t len = (size_t)id.size, pos = 0;
    uint8_t *buf = malloc(len ? len : 1);
    need(buf != NULL, "the .nup map");
    need(read_at(m, buf, (uint32_t)len, 0) == (int64_t)len, "the .nup map read");
    plat_file_close(m);
    if (len < 16 || memcmp(buf, "DKBNUP1", 8)) rt_fatal("RomFS: %s is not a .nup map. Run the setup again", map_path);
    uint32_t rows;
    memcpy(&nup_count, buf + 8, 4);
    memcpy(&rows, buf + 12, 4);
    pos = 16;
    if (!nup_count || nup_count > 1024 || rows != file_count)
        rt_fatal("RomFS: the .nup map %s lists %u files in %u .nup files, the index has %llu files. Run the setup "
                 "again", map_path, rows, nup_count, (unsigned long long)file_count);
    nup_files = calloc(nup_count, sizeof *nup_files);
    nup_paths = calloc(nup_count, sizeof *nup_paths);
    need(nup_files && nup_paths, "the .nup containers");
    uint64_t csize[1024];
    for (uint32_t k = 0; k < nup_count; k++) {
        memcpy(&csize[k], map_take(buf, len, &pos, 8), 8);
        const uint8_t *toc = map_take(buf, len, &pos, 32);
        uint32_t plen;
        memcpy(&plen, map_take(buf, len, &pos, 4), 4);
        need(plen > 0 && plen < PLAT_PATH_MAX, "the .nup path length");
        nup_paths[k] = malloc(plen + 1);
        need(nup_paths[k] != NULL, "the .nup path");
        memcpy(nup_paths[k], map_take(buf, len, &pos, plen), plen);
        nup_paths[k][plen] = 0;
        PlatFile *f = nup_files[k] = open_read(nup_paths[k]);
        if (!f) rt_fatal("RomFS: the .nup file %s is missing: put it back where it was, or run the setup again",
                         nup_paths[k]);
        PlatFileId fid;
        if (!plat_file_id(f, &fid) || fid.size != csize[k])
            rt_fatal("RomFS: the .nup file %s has %llu bytes, the setup read %llu: it changed. Run the setup again",
                     nup_paths[k], (unsigned long long)fid.size, (unsigned long long)csize[k]);
        uint8_t sb[128];   // the superblock: "NUP\1", then the table of contents' SHA-256 at byte 24
        if (read_at(f, sb, sizeof sb, 0) != (int64_t)sizeof sb || memcmp(sb, "NUP\1", 4) || memcmp(sb + 24, toc, 32))
            rt_fatal("RomFS: the .nup file %s is not the one the setup read (its table of contents differs). Run the "
                     "setup again", nup_paths[k]);
    }
    nup_rows = malloc(rows ? rows * sizeof *nup_rows : 1);
    need(nup_rows != NULL, "the .nup rows");
    memcpy(nup_rows, map_take(buf, len, &pos, (size_t)rows * sizeof *nup_rows), (size_t)rows * sizeof *nup_rows);
    free(buf);
    uint64_t zstd_rows = 0;
    for (uint64_t i = 0; i < rows; i++) {
        NupRow r = nup_rows[i];
        need(r.container < nup_count && r.codec <= 1 && r.offset <= csize[r.container] &&
             r.stored <= csize[r.container] - r.offset && (r.codec || r.stored == entry(i).size),
             "the .nup map row; run the setup again");
        zstd_rows += r.codec;
    }
    nup_mode = 1;
    snprintf(image_file, sizeof image_file, "%s", nup_paths[0]);
    rt_log("RomFS: reading %llu files from %u .nup files in place (%llu zstd)", (unsigned long long)file_count,
           nup_count, (unsigned long long)zstd_rows);
}

static Identity identity_of(PlatFile *f) {
    PlatFileId i;
    need(plat_file_id(f, &i), "file information");
    return (Identity){(uint32_t)i.volume, 0, i.file_id, i.size, i.write_time, i.create_time};
}

// ---- SHA-256 over a file range, streaming
static void hex32(const uint8_t d[32], char out[65]) {
    for (int i = 0; i < 32; i++) snprintf(out + 2 * i, 3, "%02x", d[i]);
}

static void sha_range(PlatFile *f, uint64_t offset, uint64_t size, char hex[65], int progress) {
    Sha256 h;
    sha256_init(&h);
    uint8_t *buf = malloc(HASH_CHUNK);
    need(buf != NULL, "hash buffer");
    double t0 = now_s();
    for (uint64_t done = 0; done < size;) {
        uint32_t want = size - done > HASH_CHUNK ? HASH_CHUNK : (uint32_t)(size - done);
        int64_t n = read_at(f, buf, want, offset + done);
        need(n > 0, "read of hash input");
        sha256_update(&h, buf, (size_t)n);
        done += (uint64_t)n;
        if (progress && (done % (2ull << 30) < (uint64_t)n || done == size))
            rt_log("RomFS: hashed %.1f of %.1f GiB (%.0f MiB/s)", done / 1073741824.0, size / 1073741824.0,
                   done / 1048576.0 / (now_s() - t0 + 1e-9));
    }
    uint8_t d[32];
    sha256_final(&h, d);
    free(buf);
    hex32(d, hex);
}

// Original row i's SHA-256 as the file's bytes hash, from the image, the loose folder or the .nup containers.
static void sha_original(uint64_t i, char hex[65]) {
    Entry e = entry(i);
    if (nup_mode && nup_rows[i].codec) {
        uint8_t *mem = nup_unpack(i), d[32];
        Sha256 h;
        sha256_init(&h);
        sha256_update(&h, mem, (size_t)e.size);
        sha256_final(&h, d);
        free(mem);
        hex32(d, hex);
    } else if (nup_mode) {
        sha_range(nup_files[nup_rows[i].container], nup_rows[i].offset, e.size, hex, 0);
    } else if (*loose_dir) {
        PlatFile *of = open_loose(i);
        sha_range(of, 0, e.size, hex, 0);
        plat_file_close(of);
    } else {
        sha_range(image, e.offset, e.size, hex, 0);
    }
}

// ---- full image verification with a proof file
typedef struct { char magic[16], sha256[65]; uint8_t pad[7]; Identity id; } RomfsProof;

static void verify_image(const char *dir) {
    const char *mode = cfg_get("DKB_ROMFS_VERIFY");
    if (!mode || (strcmp(mode, "full") && strcmp(mode, "force"))) return;
    const char *pdir = cfg_get("DKB_ROMFS_PROOF_DIR");
    if (pdir && *pdir) dir = pdir;
    RomfsProof want = {0}, saved;
    memcpy(want.magic, "TOTKRFS-PROOF-1", 16);
    memcpy(want.sha256, ROMFS_IMAGE_SHA256, sizeof ROMFS_IMAGE_SHA256 < 65 ? sizeof ROMFS_IMAGE_SHA256 : 65);
    want.id = identity_of(image);
    char path[2100];
    need(snprintf(path, sizeof path, "%s/.romfs-verified-v1", dir) < (int)sizeof path, "proof path");
    if (strcmp(mode, "force")) {
        PlatFile *p = open_read(path);
        if (p) {
            int ok = plat_file_pread(p, &saved, sizeof saved, 0) == sizeof saved;
            plat_file_close(p);
            if (ok && !memcmp(&saved, &want, sizeof want)) {
                rt_log("RomFS unchanged since its full SHA-256 check (%s)", path);
                return;
            }
        }
    }
    rt_log("RomFS: verifying the SHA-256 of %s (%llu bytes)", image_file, (unsigned long long)want.id.size);
    char hex[65];
    sha_range(image, 0, want.id.size, hex, 1);
    if (strcmp(hex, ROMFS_IMAGE_SHA256))
        rt_fatal("RomFS image %s has SHA-256 %s, the extraction recorded %s (extract it again)", image_file, hex,
                 ROMFS_IMAGE_SHA256);
    Identity after = identity_of(image);
    need(!memcmp(&after, &want.id, sizeof after), "image changed during verification");
    plat_file_write_atomic(path, &want, sizeof want);
    rt_log("RomFS: image SHA-256 ok");
}

// ---- index lookup
static uint64_t lower(const char *name) {
    uint64_t lo = 0, hi = file_count;
    while (lo < hi) {
        uint64_t m = lo + (hi - lo) / 2;
        if (strcmp(entry_name(entry(m)), name) < 0) lo = m + 1;
        else hi = m;
    }
    return lo;
}

static size_t added_lower(const char *p) {
    size_t lo = 0, hi = nadded;
    while (lo < hi) {
        size_t m = lo + (hi - lo) / 2;
        if (strcmp(added[m], p) < 0) lo = m + 1;
        else hi = m;
    }
    return lo;
}

// The index of RomFS path p (an added file: file_count + k), or UINT64_MAX.
static uint64_t file_index(const char *p) {
    uint64_t i = lower(p);
    if (i < file_count && !strcmp(p, entry_name(entry(i)))) return i;
    size_t k = added_lower(p);
    return k < nadded && !strcmp(added[k], p) ? file_count + k : UINT64_MAX;
}

// 1 when a RomFS file or an added one lies under folder (a path ending in '/').
static int folder_exists(const char *folder) {
    size_t n = strlen(folder);
    uint64_t i = lower(folder);
    if (i < file_count && !strncmp(entry_name(entry(i)), folder, n)) return 1;
    size_t k = added_lower(folder);
    return k < nadded && !strncmp(added[k], folder, n);
}

// The overlay slot + 1 that replaces RomFS file i, or 0.
static uint32_t overlay_slot(uint64_t i) {
    size_t lo = 0, hi = noverlay;
    while (lo < hi) {
        size_t m = lo + (hi - lo) / 2;
        if (overlays[m].index < i) lo = m + 1;
        else hi = m;
    }
    return lo < noverlay && overlays[lo].index == i ? (uint32_t)(lo + 1) : 0;
}

// ---- overlays
static void overlay_push(uint64_t i, uint64_t size, const char *file, const char *name, Identity id, int loose) {
    if (noverlay == overlay_cap) {
        overlay_cap = overlay_cap ? overlay_cap * 2 : 16;
        overlays = realloc(overlays, overlay_cap * sizeof *overlays);
        need(overlays != NULL, "overlay table");
    }
    char *copy = strdup(file), *rel = strdup(name);
    need(copy && rel, "overlay path copy");
    overlays[noverlay++] = (Overlay){i, size, copy, rel, id, loose};
}

// A folder of loose files (no manifest.tsv): see the comment at the top of the file.
typedef struct { size_t replace, add; } LooseScan;

// The index row of RomFS path name, UINT64_MAX when the RomFS lacks it. Windows lists the case on disk: a RomFS path that
// differs only in case is that file (logged with log).
static uint64_t find_known(const char *name, int log) {
    uint64_t i = lower(name);
    if (i < file_count && !strcmp(entry_name(entry(i)), name)) return i;
    for (uint64_t k = 0; k < file_count; k++)
        if (!strcasecmp(entry_name(entry(k)), name)) {
            if (log) rt_log("RomFS mods: %s matches %s in another case; using the RomFS's", name, entry_name(entry(k)));
            return k;
        }
    return UINT64_MAX;
}

static int loose_file(const char *name, const char *file, uint64_t size, void *ctx) {
    LooseScan *s = ctx;
    (void)size;   // the open below reads the size
    if (!romfs_path_valid_relative(name)) {
        rt_log("RomFS mods: skipped %s (not a valid RomFS path)", file);
        return 1;
    }
    uint64_t i = find_known(name, 1);
    int known = i != UINT64_MAX;
    if (known) name = entry_name(entry(i));
    PlatFile *f = open_read(file);
    if (!f) {
        rt_log("RomFS mods: skipped %s (cannot open it)", file);
        return 1;
    }
    Identity id = identity_of(f);
    plat_file_close(f);
    overlay_push(known ? i : ADDED, id.size, file, name, id, 1);   // name: the RomFS's own spelling when known
    if (known) s->replace++;
    else s->add++;
    if (s->replace + s->add <= 16) rt_log("RomFS mods: %s (%llu bytes) %s", name, (unsigned long long)id.size,
                                          known ? "replaces the original" : "is added");
    return 1;
}

// The mods root (DKB_ROMFS_MODS, else "mods" beside the executable); NULL when switched off ("0") or unknown.
static const char *mods_root;

static const char *mods_dir(void) {
    static char def[PLAT_PATH_MAX + 8];
    const char *dir = cfg_get("DKB_ROMFS_MODS"), *cut;
    if (!dir || !*dir) {   // unset: the mods folder next to the executable
        int len = plat_exe_path(def, PLAT_PATH_MAX);
        if (len <= 0 || len >= PLAT_PATH_MAX || !(cut = plat_last_sep(def))) return NULL;
        strcpy((char *)cut, "/mods");
        // Created when missing (a failure is harmless: no mods), so the folder RecompLauncher's Open Mods Folder
        // button opens (tools/release/recomplauncher.json folders.mods) exists after the first start.
        plat_fs_mkdir(def);
        dir = def;
    }
    return strcmp(dir, "0") ? dir : NULL;
}

static int hook_romfs_dir(const char *name, void *ctx) {
    (void)ctx;
    char p[300];
    snprintf(p, sizeof p, "%s/", name);
    uint64_t i = lower(p);
    return i < file_count && !strncmp(entry_name(entry(i)), p, strlen(p));
}

static int hook_known(const char *rel, void *ctx) {
    (void)ctx;
    return find_known(rel, 0) != UINT64_MAX;
}

int romfs_mods_scan(ModList *out, int log) {
    static const ModsHooks hooks = {hook_romfs_dir, hook_known, NULL};
    const char *dir = mods_dir();
    memset(out, 0, sizeof *out);
    if (!dir || !index_bytes) return 0;
    return mods_scan(dir, cfg_get("DKB_MODS_ORDER"), cfg_get("DKB_MODS_DISABLED"), &hooks, log, out);
}

int romfs_mods_dir(char *out, size_t cap) {
    const char *dir = mods_dir();
    return dir && snprintf(out, cap, "%s", dir) < (int)cap;
}

// The mods root is managed (mods.c): folders are mods, in priority order. Any other loose folder is flat.
static int mods_load_managed(LooseScan *s) {
    ModList l;
    if (!romfs_mods_scan(&l, 1)) return 0;
    for (size_t k = 0; k < l.n; k++)
        for (size_t i = 0; l.mod[k].enabled && i < l.mod[k].nfile; i++)
            if (l.mod[k].file[i].winner) loose_file(l.mod[k].file[i].rel, l.mod[k].file[i].full, l.mod[k].file[i].size, s);
    mods_free(&l);
    return 1;
}

static void overlay_load_loose(const char *dir) {
    LooseScan s = {0, 0};
    if (!(mods_root && !strcmp(dir, mods_root) ? mods_load_managed(&s) : mods_walk(dir, loose_file, &s))) {
        rt_log("RomFS mods: none (%s)", dir);
        return;
    }
    if (s.replace + s.add)
        rt_log("RomFS mods: %zu files from %s (%zu replace, %zu add)", s.replace + s.add, dir, s.replace, s.add);
}

// Loads and checks one overlay folder. A failed check stops the game, except with optional set (the Xbox prompts
// folder): the folder is dropped, the reason logged, and 0 returned. Returns 1 when the folder is loaded or has no
// manifest.
static int overlay_load(const char *dir, int optional) {
#define BAD(...) do { if (!optional) rt_fatal(__VA_ARGS__); rt_log(__VA_ARGS__); goto bad; } while (0)
    char path[2100];
    need(snprintf(path, sizeof path, "%s/manifest.tsv", dir) < (int)sizeof path, "overlay path");
    FILE *m = fopen(path, "rb");
    if (!m) {
        if (plat_fs_kind(dir) == PLAT_FS_DIR) overlay_load_loose(dir);
        else rt_log("RomFS overlay: none (%s)", path);
        return 1;
    }
    char line[8192];
    size_t first = noverlay;
    uint64_t hashed = 0;
    double t0 = now_s();
    while (fgets(line, sizeof line, m)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        char name[4096], sha[65], orig[65], hex[65];
        unsigned long long size = 0;
        if (sscanf(line, "%4095[^\t]\t%llu\t%64[0-9a-f]\t%64[0-9a-f-]", name, &size, sha, orig) != 4 ||
            strlen(sha) != 64 || (strlen(orig) != 64 && strcmp(orig, "-")))
            BAD("RomFS overlay: malformed line in %s/manifest.tsv", dir);
        if (!romfs_path_valid_relative(name))
            BAD("RomFS overlay: invalid path in %s/manifest.tsv: %s", dir, name);
        uint64_t i = lower(name);
        int known = i < file_count && !strcmp(entry_name(entry(i)), name), add = !strcmp(orig, "-");
        if (!known && !add)
            BAD("RomFS overlay: %s/manifest.tsv names %s, which the RomFS lacks; a new file has \"-\" as its "
                "original's SHA-256", dir, name);
        if (known && add)
            BAD("RomFS overlay: %s/manifest.tsv adds %s, which the RomFS already has; give its original's SHA-256",
                dir, name);
        Entry e = {0};
        if (known) {
            e = entry(i);
            sha_original(i, hex);
            if (strcmp(hex, orig)) BAD("RomFS overlay: the original of %s has SHA-256 %s, %s/manifest.tsv says %s",
                                       name, hex, dir, orig);
        } else {
            i = ADDED;
        }
        char file[8200];
        need(snprintf(file, sizeof file, "%s/%s", dir, name) < (int)sizeof file, "overlay file path");
        PlatFile *f = open_read(file);
        if (!f) BAD("RomFS overlay: %s missing", file);
        Identity id = identity_of(f);
        if (id.size != size) {
            plat_file_close(f);
            BAD("RomFS overlay: %s has %llu bytes, its manifest says %llu", file, (unsigned long long)id.size, size);
        }
        sha_range(f, 0, size, hex, 0);
        plat_file_close(f);
        if (strcmp(hex, sha)) BAD("RomFS overlay: %s has SHA-256 %s, its manifest says %s", file, hex, sha);
        hashed += e.size + size;
        overlay_push(i, size, file, name, id, 0);
        if (noverlay - first <= 16)
            rt_log("RomFS overlay: %s (%llu bytes) %s", name, size, add ? "is added" : "replaces the original");
    }
    if (ferror(m)) BAD("RomFS overlay: error reading %s/manifest.tsv", dir);
    fclose(m);
    if (noverlay - first > 16) rt_log("RomFS overlay: %zu files from %s (%zu not listed)", noverlay - first, dir,
                                      noverlay - first - 16);
    if (noverlay > first) rt_log("RomFS overlay: %s checked, %zu files, %.1f MiB hashed in %.2f s", dir,
                                 noverlay - first, hashed / 1048576.0, now_s() - t0);
    return 1;
bad:
    fclose(m);
    for (size_t k = first; k < noverlay; k++) {
        free((void *)overlays[k].path);
        free((void *)overlays[k].name);
    }
    noverlay = first;
    return 0;
#undef BAD
}

static int overlay_order(const void *a, const void *b) {
    uint64_t x = ((const Overlay *)a)->index, y = ((const Overlay *)b)->index;
    return (x > y) - (x < y);
}

static int added_order(const void *a, const void *b) {
    return strcmp((*(Overlay *const *)a)->name, (*(Overlay *const *)b)->name);
}

// Number the added files in path order after the RomFS's own (file_count + k); two overlays adding one path stop.
static void added_init(void) {
    Overlay **list = NULL;
    for (size_t k = 0; k < noverlay; k++)
        if (overlays[k].index == ADDED) {
            list = realloc(list, (nadded + 1) * sizeof *list);
            need(list != NULL, "added files");
            list[nadded++] = &overlays[k];
        }
    if (!nadded) return;
    qsort(list, nadded, sizeof *list, added_order);
    added = malloc(nadded * sizeof *added);
    need(added != NULL, "added files");
    for (size_t k = 0; k < nadded; k++) {
        if (k && !strcmp(list[k]->name, list[k - 1]->name))
            rt_fatal("RomFS overlay: %s and %s both add %s", list[k - 1]->path, list[k]->path, list[k]->name);
        list[k]->index = file_count + k;
        added[k] = list[k]->name;
    }
    free(list);
    rt_log("RomFS overlay: %zu files added to the RomFS", nadded);
}

// A RomFS file built at start from its base: an overlay that replaces it (a mod's values stay), else the original. The
// built file is written to <profile>/<sub>/ and served in the base's place. build returns 0 when the base is not what
// it expects; keeps ends the log line then. 1 when the built file is served.
static int derived_overlay(const char *path, const char *sub, const char *what, const char *keeps,
                           int (*build)(const void *in, size_t n, void **out, size_t *out_n)) {
    const char *name = strrchr(path, '/') + 1;
    uint64_t i = lower(path);
    if (i >= file_count || strcmp(entry_name(entry(i)), path)) {
        rt_log("RomFS: %s missing; %s", path, keeps);
        return 0;
    }
    Overlay *base = NULL;
    for (size_t k = 0; k < noverlay; k++)
        if (overlays[k].index == i) base = &overlays[k];
    uint64_t n = base ? base->size : entry(i).size, off = 0;
    PlatFile *f = NULL;
    uint8_t *mem = NULL;   // a zstd row of a .nup, unpacked
    int own = 0;           // f was opened here; the image and the .nup containers are shared
    if (base) f = open_read(base->path), own = 1;
    else if (nup_mode && nup_rows[i].codec) mem = n && n < (16u << 20) ? nup_unpack(i) : NULL;
    else if (nup_mode) f = nup_files[nup_rows[i].container], off = nup_rows[i].offset;
    else if (image) f = image, off = entry(i).offset;
    else f = open_loose(i), own = 1;
    void *in = mem ? mem : n && n < (16u << 20) && f ? malloc((size_t)n) : NULL;
    int ok = in && (mem || read_at(f, in, (uint32_t)n, off) == (int64_t)n);
    if (f && own) plat_file_close(f);
    void *out = NULL;
    size_t out_n = 0;
    ok = ok && build(in, (size_t)n, &out, &out_n);
    free(in);
    if (!ok) {
        free(out);
        rt_log("RomFS: %s is not what %s expects; %s", path, what, keeps);
        return 0;
    }
    char dir[2100], file[2200];
    need(snprintf(dir, sizeof dir, "%s/%s", rt_config()->profile, sub) < (int)sizeof dir, "derived file path");
    need(snprintf(file, sizeof file, "%s/%s", dir, name) < (int)sizeof file, "derived file path");
    plat_file_mkdir_p(dir);
    ok = plat_file_write(file, out, out_n);
    free(out);
    PlatFile *r = ok ? open_read(file) : NULL;
    if (!r) {
        rt_log("RomFS: cannot write %s; %s", file, keeps);
        return 0;
    }
    Identity id = identity_of(r);
    plat_file_close(r);
    char *copy = strdup(file);
    need(copy != NULL, "overlay path copy");
    if (base) {
        free(base->path);
        base->path = copy;
        base->size = out_n;
        base->id = id;
    } else {
        if (noverlay == overlay_cap) {
            overlay_cap = overlay_cap ? overlay_cap * 2 : 16;
            overlays = realloc(overlays, overlay_cap * sizeof *overlays);
            need(overlays != NULL, "overlay table");
        }
        char *rel = strdup(path);
        need(rel != NULL, "overlay path copy");
        overlays[noverlay++] = (Overlay){i, out_n, copy, rel, id};
    }
    rt_log("RomFS overlay: %s (%zu bytes, %s) replaces %s", file, out_n, what, base ? "the mod's file" : "the original");
    return 1;
}

// The HeapDef table a bigger game resolution needs (resolution.c): its texture heap and that heap's parent grow.
static void heapdef_overlay(void) {
    if (res_heap_extra_kib() &&
        derived_overlay(res_heapdef_path(), "resolution", "grown heaps", "the game keeps its own resolution",
                        res_heapdef_build))
        res_heapdef_served();
}

// Bananza's decoration draw distance (draw_distance.c): draw_distance = 25..400 percent, 100 the game's own.
// decoration_margin = 0 (the game's 50, or lowered with draw_distance below 100) or 10..200 percent past the view's edges.
static int draw_percent, draw_margin;
static int draw_models(const void *in, size_t n, void **out, size_t *out_n) {
    return dd_build(in, n, draw_percent, 0, 0, out, out_n) > 0;
}
static int draw_system(const void *in, size_t n, void **out, size_t *out_n) {
    return dd_build(in, n, draw_percent, 1, draw_margin, out, out_n) > 0;
}

static void draw_overlay(void) {
    if (rt_game_version) return;
    draw_percent = cfg_int("DKB_DRAW_DISTANCE");
    draw_margin = cfg_int("DKB_DECORATION_MARGIN");
    if (draw_margin && (draw_margin < 10 || draw_margin > 200)) {
        rt_log("RomFS: decoration_margin = %d is outside 10..200; the game's own margin stays", draw_margin);
        draw_margin = 0;
    }
    if (!draw_percent) draw_percent = 100;
    if (draw_percent < 25 || draw_percent > 400) {
        rt_log("RomFS: draw_distance = %d is outside 25..400; the game's own distance stays", draw_percent);
        draw_percent = 100;
    }
    const char *keeps = "the game's own decoration distance stays";
    int models = draw_percent == 100 ||
                 derived_overlay("ClusteredRendering/ModelSettings.alsarc.zs", "draw", "decoration distance", keeps, draw_models);
    if (models && (draw_margin || draw_percent < 100))
        derived_overlay("ClusteredRendering/SystemSettings.alsarc.zs", "draw", "decoration margin", keeps, draw_system);
}

static int xbox_prompts_ready;    // romfs-patches-xbox/manifest.tsv was next to romfs-index.bin at start
static int xbox_prompts_active;   // and overlay_init loaded it

int romfs_xbox_prompts_ready(void) { return xbox_prompts_ready; }
int romfs_xbox_prompts_active(void) { return xbox_prompts_active; }

// Bananza's PlayStation button prompts (tools/dkb_ps_prompts.py): the button font of each Font archive with a cross,
// circle, square and triangle, L1 to R2, Options and Create. pad_prompts = auto (default) takes them when a DualShock or
// DualSense pad is connected at start, playstation always, switch never. The game reads its fonts once at boot, so a
// pad connected later changes them at the next start. Each face-button glyph must name the button that does it, which
// pad_layout and the bind_ lines decide (input_map_face_spec_cfg gives A, B, X, Y as positions): romfs-patches-ps for
// the Xbox table (auto and xbox: Switch A on the bottom button, the cross), romfs-patches-ps-nintendo for the Nintendo
// one (nintendo and xbox_prompts: Switch A on the right one, the circle), romfs-patches-ps-<positions> for bind_ lines
// that move the face buttons (the setup makes senw and eswn, either table with one pair swapped). Without that folder
// the layout's own folder loads and the log says so. They replace only the Font archives, so they load
// next to the other overlays (the wide layouts replace Layout archives); when a mod already replaces one of their
// Font archives, the prompts are skipped and the mod's file stays (ps_prompts_init).
static int ps_prompts_active;
int romfs_ps_prompts_active(void) { return ps_prompts_active; }
static int prompt_layout = -1;
int romfs_prompt_layout(void) { return prompt_layout; }
static const char *prompt_style;
const char *romfs_prompt_style(void) { return prompt_style; }

// Loads a Font-archive overlay (the PlayStation or Switch-letter prompts) next to the other overlays: 1 loaded, 0 failed
// its check, -1 a mod or patch already replaces one of its archives (logged; the mod wins and nothing of the overlay stays).
static int font_overlay_load(const char *dir) {
    size_t before = noverlay;
    int active = overlay_load(dir, 1) && noverlay > before;
    for (size_t k = before; active && k < noverlay; k++)
        for (size_t j = 0; j < before; j++)
            if (overlays[j].index == overlays[k].index && overlays[k].index != ADDED) {
                rt_log("RomFS overlay: %s replaces %s, which a mod or patch already replaces; the mod wins and Switch prompts stay",
                       dir, overlays[k].name);
                for (size_t d = before; d < noverlay; d++) {
                    free(overlays[d].path);
                    free(overlays[d].name);
                }
                noverlay = before;
                return -1;
            }
    return active;
}

static void ps_prompts_init(void) {
    const char *want = cfg_value("DKB_PAD_PROMPTS");
    int always = !strcasecmp(want, "playstation");
    if (!always && strcasecmp(want, "auto")) return;
    const char *layout = cfg_value("DKB_PAD_LAYOUT");
    int nintendo = input_pad_layout_pick(layout, 0) == PAD_LAYOUT_NINTENDO;   // auto: a Sony pad has no A on the right
    char spec[5], dir[2100], manifest[2200];
    input_map_face_spec_cfg(nintendo ? PAD_LAYOUT_NINTENDO : PAD_LAYOUT_XBOX, spec);
    char want_dir[16];   // the folder suffix for these bindings; '?' (a face button on none) keeps the layout's
    snprintf(want_dir, sizeof want_dir, "-%s", spec);
    const char *home = nintendo ? "-nintendo" : "";
    const char *suffix = !strcmp(spec, "sewn") ? "" : !strcmp(spec, "esnw") ? "-nintendo" : strchr(spec, '?') ? home : want_dir;
    int missing = 0;   // the bindings' own folder is not there: the layout's loads instead
    if (suffix == want_dir) {
        if (snprintf(manifest, sizeof manifest, "%s/romfs-patches-ps%s/manifest.tsv", index_dir, suffix) >= (int)sizeof manifest)
            return;
        if ((missing = !plat_file_exists(manifest))) suffix = home;
    }
    if (snprintf(dir, sizeof dir, "%s/romfs-patches-ps%s", index_dir, suffix) >= (int)sizeof dir) return;
    snprintf(manifest, sizeof manifest, "%s/manifest.tsv", dir);
    if (!plat_file_exists(manifest)) {
        if (!always) return;   // auto: nothing to apply, so skip the pad probe's wait
        rt_log("RomFS overlay: PlayStation prompts wanted (pad_prompts = %s), but %s is missing (run the setup again); "
               "Switch prompts stay", want, manifest);
        return;
    }
    if (!always && !input_sony_pad_present()) return;
    if (missing)
        rt_log("RomFS overlay: the bind_ lines put Switch A, B, X, Y on the %s face buttons (s/e/w/n), but "
               "there is no romfs-patches-ps%s (the setup makes senw and eswn: run it again if it is older); the prompts "
               "name the pad_layout's buttons", spec, want_dir);
    int loaded = font_overlay_load(dir);
    if (loaded < 0) return;
    ps_prompts_active = loaded;
    rt_log("RomFS overlay: %s", ps_prompts_active ? "PlayStation button prompts" : "PlayStation prompts failed their check; Switch prompts stay");
    if (ps_prompts_active)
        rt_log("RomFS overlay: PlayStation prompts for pad_layout = %s: Switch A, B, X, Y on the %s buttons (%s)", layout,
               spec, dir + strlen(index_dir) + 1);
}

// The keyboard prompts (romfs-patches-keyboard) against the bindings now: 0 made for them, 1 the folder is missing, 2 made
// for other bind_ lines (the first line of its manifest.tsv ends in binds=<hex>, tools/dkb_ps_prompts.py bind_hash). The
// manifest is read once; the bindings are hashed on each call (the menu's remapping rows change them live).
int romfs_keyboard_prompts_state(void) {
    static int read, found;
    static uint64_t made_for;
    if (!read) {
        read = 1;
        char path[2200];
        uint64_t size = 0;
        if (snprintf(path, sizeof path, "%s/romfs-patches-keyboard/manifest.tsv", index_dir) < (int)sizeof path) {
            char *data = (char *)plat_file_read(path, &size);
            if (data) {
                found = 1;
                char head[512];
                size_t len = 0;
                while (len < size && len < sizeof head - 1 && data[len] != '\n') head[len] = data[len], len++;
                head[len] = 0;
                const char *tag = strstr(head, "binds=");
                if (tag) made_for = strtoull(tag + 6, NULL, 16);
                else found = 2;   // made before the hash was recorded
                free(data);
            }
        }
    }
    return !found ? 1 : found == 2 || made_for != input_bind_hash_cfg() ? 2 : 0;
}

// Bananza's Switch letters on a pad whose face buttons do not sit where the game's letters say: an X/Y or A/B swap in the
// bind_ lines, or pad_layout = xbox_prompts. Glyph A, B, X, Y of the button font must show the label printed on the
// button that now does that Switch button, so tools/dkb_ps_prompts.py --keys made romfs-patches-keys-<letters> (ABYX,
// BAXY, BAYX; the setup builds them). The labels are the Xbox ones for xbox, xbox_prompts and auto (a Nintendo pad
// is only known once it connects, after the archives are read), the Nintendo ones for nintendo
// (input_map_face_keys). Runs only when the PlayStation prompts did not load; ABXY loads nothing.
static void keys_prompts_init(void) {
    const char *layout = cfg_value("DKB_PAD_LAYOUT");
    // Bananza has no romfs-patches-xbox (that folder is Tears of the Kingdom's): for pad_layout = xbox_prompts the menu's
    // "files missing" and "after restart" notes (menu.cpp pad_layout_note) follow the letter folder loaded here, or the
    // PlayStation prompts, which name the buttons by their own symbols.
    int want_xbox = !strcasecmp(layout, "xbox_prompts");
    if (want_xbox) xbox_prompts_ready = xbox_prompts_active = ps_prompts_active;
    if (ps_prompts_active) return;
    char spec[5], keys[5], dir[2100], manifest[2200];
    input_map_face_spec_cfg(input_pad_layout_pick(layout, 0), spec);
    const char *style = cfg_value("DKB_PAD_PROMPTS");
    if (!strcasecmp(style, "keyboard")) {   // the key each button has, from tools/dkb_ps_prompts.py --keyboard
        if (romfs_keyboard_prompts_state() == 2) {
            rt_log("RomFS overlay: keyboard prompts were made for other bindings. Run setup again to rebuild them");
            return;
        }
        if (snprintf(dir, sizeof dir, "%s/romfs-patches-keyboard", index_dir) < (int)sizeof dir &&
            snprintf(manifest, sizeof manifest, "%s/manifest.tsv", dir) < (int)sizeof manifest &&
            plat_file_exists(manifest)) {
            int loaded = font_overlay_load(dir);
            if (loaded >= 0)
                rt_log("RomFS overlay: %s", loaded ? "keyboard prompts (the keys bound when it was made)" : "keyboard prompts failed their check; Switch prompts stay");
            return;
        }
        rt_log("RomFS overlay: pad_prompts = keyboard, but %s/romfs-patches-keyboard has no manifest.tsv (tools/dkb_ps_prompts.py "
               "--keyboard); Switch prompts stay", index_dir);
        return;
    }
    // Explicit letter styles choose the lettering independently of the layout. Automatic and older settings retain
    // their original letter selection, including the combined xbox_prompts layout.
    int nintendo_letters = !strcasecmp(style, "nintendo") ||
                           (strcasecmp(style, "xbox") && !strcasecmp(layout, "nintendo"));
    input_map_face_keys(spec, nintendo_letters, keys);
    int original_letters = !strcmp(keys, "ABXY");
    int swapped_letters = !strcmp(keys, "ABYX") || !strcmp(keys, "BAXY") || !strcmp(keys, "BAYX");
    if (!strcasecmp(style, "xbox")) {
        const char *xbox_keys = swapped_letters ? keys : "ABXY";
        if (snprintf(dir, sizeof dir, "%s/romfs-patches-xbox-keys-%s", index_dir, xbox_keys) < (int)sizeof dir &&
            snprintf(manifest, sizeof manifest, "%s/manifest.tsv", dir) < (int)sizeof manifest &&
            plat_file_exists(manifest)) {
            int loaded = font_overlay_load(dir);
            if (loaded < 0) return;
            if (loaded > 0) {
                rt_log("RomFS overlay: Xbox button prompts (LB/RB/LT/RT; face letters %s)", xbox_keys);
                if (!original_letters && !swapped_letters)
                    rt_log("RomFS overlay: no face-letter overlay for bindings %s; using the original face letters", keys);
                return;
            }
        }
        rt_log("RomFS overlay: full Xbox prompts unavailable; keeping the face-letter prompts (run the setup again)");
    }
    if (original_letters) {   // the labels already match the Switch letters: nothing to load
        if (want_xbox) xbox_prompts_ready = xbox_prompts_active = 1;
        return;
    }
    if (!swapped_letters) {
        rt_log("RomFS overlay: pad_layout = %s and the bind_ lines put the letters %s on the glyphs A, B, X, Y; no prompt "
               "folder covers that, so the prompts name the Switch letters", layout, keys);
        return;
    }
    if (snprintf(dir, sizeof dir, "%s/romfs-patches-keys-%s", index_dir, keys) >= (int)sizeof dir ||
        snprintf(manifest, sizeof manifest, "%s/manifest.tsv", dir) >= (int)sizeof manifest)
        return;
    if (!plat_file_exists(manifest)) {
        rt_log("RomFS overlay: the face buttons need the letters %s, but %s is missing (run the setup again); the prompts "
               "name the Switch letters", keys, manifest);
        return;
    }
    if (want_xbox) xbox_prompts_ready = 1;
    int loaded = font_overlay_load(dir);
    if (want_xbox) xbox_prompts_active = loaded > 0;
    if (loaded >= 0)
        rt_log("RomFS overlay: %s", loaded ? "Switch letters follow the face buttons" : "Switch letters failed their check; the Switch letters stay");
    if (loaded > 0) rt_log("RomFS overlay: glyphs A, B, X, Y show %s (%s)", keys, dir + strlen(index_dir) + 1);
}

static void overlay_init(void) {
    // DKB_ROMFS_PATCHES unset: romfs-patches next to romfs-index.bin if it has a manifest (tools/make_romfs_patches.py).
    // A game resolution that is not 16:9 takes romfs-patches-<w>x<h> instead when it is there: the same overlay with
    // the UI laid out for that shape (make_romfs_patches.py --aspect), when the game version has the camera aspect patch
    // the layout goes with (res_wants_wide_overlay).
    // With pad_layout = xbox_prompts, romfs-patches-xbox in its place: the same patches with the A/B and X/Y prompts
    // swapped (make_romfs_patches.py --xbox-prompts). The game reads the archives once at boot, so the prompts stay
    // until restart even though the layout itself changes live. Each folder replaces romfs-patches as a whole and the
    // setup builds no wide folder with Xbox prompts, so a wide game resolution keeps the Switch prompts.
    char def[2100], xbox[2100];
    const char *patches = cfg_get("DKB_ROMFS_PATCHES");
    int wide = 0;
    unsigned out[2];
    res_wanted(out);
    // Bananza's edge HUD is a complete overlay, selected at boot just like the
    // centered layout. Fall back to the centered overlay when it is not installed.
    if (!patches && !rt_game_version && dkb_wide_output(NULL) &&   // a taller display has no edge HUD
        !strcmp(cfg_value("DKB_HUD_POSITION"), "edges")) {
        if (snprintf(def, sizeof def, "%s/romfs-patches-%ux%u-hud-edges/manifest.tsv", index_dir, out[0], out[1]) <
                (int)sizeof def && plat_file_exists(def)) {
            def[strlen(def) - strlen("/manifest.tsv")] = 0;
            patches = def, wide = 1;
        } else {
            rt_log("RomFS overlay: edge HUD layout missing for %ux%u; using the centered layout", out[0], out[1]);
        }
    }
    if (!patches && res_wants_wide_overlay(out)) {
        if (snprintf(def, sizeof def, "%s/romfs-patches-%ux%u/manifest.tsv", index_dir, out[0], out[1]) < (int)sizeof def &&
            plat_file_exists(def)) {
            def[strlen(def) - strlen("/manifest.tsv")] = 0;
            patches = def, wide = 1;
        } else {
            rt_log("RomFS overlay: no romfs-patches-%ux%u for this game resolution, the UI keeps its 16:9 layout "
                   "(tools/%s --aspect %ux%u)", out[0], out[1],
                   rt_game_version ? "make_romfs_patches.py" : "dkb_wide_layout.py", out[0], out[1]);
        }
    }
    // Bananza: keys_prompts_init below decides the Xbox prompts from its letter folders.
    xbox_prompts_ready = rt_game_version &&
        snprintf(xbox, sizeof xbox, "%s/romfs-patches-xbox/manifest.tsv", index_dir) < (int)sizeof xbox &&
        plat_file_exists(xbox);
    int want_xbox = rt_game_version && !strcasecmp(cfg_value("DKB_PAD_LAYOUT"), "xbox_prompts");
    if (!patches && want_xbox && xbox_prompts_ready) {
        xbox[strlen(xbox) - strlen("/manifest.tsv")] = 0;
        xbox_prompts_active = overlay_load(xbox, 1);
        if (xbox_prompts_active) rt_log("RomFS overlay: Xbox button prompts (%s)", xbox);
        else rt_log("RomFS overlay: %s failed its check (run the setup again); romfs-patches loads instead", xbox);
    } else if (want_xbox) {
        rt_log("RomFS overlay: pad_layout = xbox_prompts, but %s; Switch prompts stay",
               wide      ? "the game resolution takes the wide UI layout"
               : patches ? "DKB_ROMFS_PATCHES is set"
                         : "romfs-patches-xbox has no manifest.tsv (run the setup again)");
    }
    if (!patches && !xbox_prompts_active && snprintf(def, sizeof def, "%s/romfs-patches/manifest.tsv", index_dir) < (int)sizeof def &&
        plat_file_exists(def)) {
        def[strlen(def) - strlen("/manifest.tsv")] = 0;
        patches = def;
    }
    const char *mods = mods_root = mods_dir();
    const char *dirs[2] = {patches, mods};
    for (int i = 0; i < 2; i++)
        if (dirs[i] && *dirs[i] && strcmp(dirs[i], "0")) overlay_load(dirs[i], 0);
    if (!rt_game_version) {
        prompt_layout = input_pad_layout_pick(cfg_value("DKB_PAD_LAYOUT"), 0);
        prompt_style = cfg_value("DKB_PAD_PROMPTS");
        ps_prompts_init();
        keys_prompts_init();
    }
    heapdef_overlay();
    draw_overlay();
    added_init();
    if (noverlay) qsort(overlays, noverlay, sizeof *overlays, overlay_order);
    for (size_t k = 1; k < noverlay; k++)
        if (overlays[k].index == overlays[k - 1].index) {
            if (overlays[k].loose != overlays[k - 1].loose) {   // a loose mod wins over the port's own patched file
                size_t drop = overlays[k].loose ? k - 1 : k;
                rt_log("RomFS mods: %s replaces the port's own patched file", overlays[k].name);
                free(overlays[drop].path);
                free(overlays[drop].name);
                memmove(&overlays[drop], &overlays[drop + 1], (noverlay - drop - 1) * sizeof *overlays);
                noverlay--;
                k--;
                continue;
            }
            rt_fatal("RomFS overlay: %s and %s replace the same file %s", overlays[k - 1].path, overlays[k].path,
                     overlays[k].name);
        }
}

// ---- start
// romfs-index.bin next to dkb.exe, or DKB_ROMFS_INDEX.
static void index_path(char *out, size_t cap) {
    const char *e = cfg_get("DKB_ROMFS_INDEX");
    if (e && *e) {
        need(snprintf(out, cap, "%s", e) < (int)cap, "index path");
        return;
    }
    need(plat_exe_path(out, cap), "executable path");
    char *sep = plat_last_sep(out);
    size_t k = sep ? (size_t)(sep - out) + 1 : 0;
    need(k + 16 < cap, "executable path");
    strcpy(out + k, "romfs-index.bin");
}

static void load_index(void) {
    char path[2100];
    index_path(path, sizeof path);
    snprintf(index_dir, sizeof index_dir, "%s", path);
    char *sep = plat_last_sep(index_dir);
    if (sep) *sep = 0;
    else strcpy(index_dir, ".");
    uint64_t sz = 0;
    index_bytes = plat_file_read(path, &sz);
    if (!index_bytes) rt_fatal("RomFS index %s missing (tools/build_game.py writes it next to dkb.exe)", path);
    need(sz >= 24 && sz < (128 << 20), "index size");
    index_size = (size_t)sz;
    uint8_t d[32];
    char hex[65];
    rt_sha256(index_bytes, index_size, d);
    hex32(d, hex);
    if (strcmp(hex, ROMFS_INDEX_SHA256))
        rt_fatal("RomFS index %s has SHA-256 %s, this build expects %s (rebuild with tools/build_game.py)", path, hex,
                 ROMFS_INDEX_SHA256);
    need(!memcmp(index_bytes, "TOTKRFS1", 8), "index format");
    memcpy(&file_count, index_bytes + 8, 8);
    memcpy(&strings_offset, index_bytes + 16, 8);
    need(file_count == ROMFS_FILE_COUNT && file_count < 1000000 && strings_offset == 24 + file_count * 24 &&
         strings_offset < index_size, "index layout");
    const char *previous = NULL;
    for (uint64_t i = 0; i < file_count; i++) {
        Entry e = entry(i);
        need(e.offset <= ROMFS_IMAGE_SIZE && e.size <= ROMFS_IMAGE_SIZE - e.offset, "file bounds");
        need(e.name < index_size - strings_offset && e.len > 1 && e.len <= index_size - strings_offset - e.name,
             "name bounds");
        const char *name = entry_name(e);
        need(name[e.len - 1] == 0 && strlen(name) == e.len - 1 && (!previous || strcmp(previous, name) < 0),
             "sorted paths");
        previous = name;
    }
    rt_log("RomFS index %s: SHA-256 ok, %llu files, %zu bytes", path, (unsigned long long)file_count, index_size);
}

static void init_once(void *param) {
    (void)param;
#ifdef ROMFS_MISSING
    rt_fatal("this build has no RomFS: tools/build_game.py found no index.json in its --romfs directory");
#else
    double t0 = now_s();
    load_index();
    const char *nup = cfg_get("DKB_ROMFS_NUP"), *ld = cfg_get("DKB_ROMFS_DIR");
    if (nup && *nup) {
        nup_init(nup);
        overlay_init();
        rt_log("RomFS ready: %llu files, %zu overlays, %zu added, %.2f s", (unsigned long long)file_count, noverlay,
               nadded, now_s() - t0);
        return;
    }
    if (ld && *ld) {
        need(snprintf(loose_dir, sizeof loose_dir, "%s", ld) < (int)sizeof loose_dir, "romfs_dir path");
        snprintf(image_file, sizeof image_file, "%s", loose_dir);
        if (plat_fs_kind(loose_dir) != PLAT_FS_DIR)
            rt_fatal("RomFS folder %s (romfs_dir in dkb.ini) is missing: the game files were moved or deleted. Put "
                     "them back, or run the setup again", loose_dir);
        plat_file_close(open_loose(0));   // a wrong folder fails here rather than at the game's first open
        rt_log("RomFS: reading the files in place from %s", loose_dir);
        overlay_init();
        rt_log("RomFS ready: %llu files, %zu overlays, %zu added, %.2f s", (unsigned long long)file_count, noverlay,
               nadded, now_s() - t0);
        return;
    }
    const char *dir = rt_config()->romfs;
    need(snprintf(image_file, sizeof image_file, "%s/romfs.bin", dir) < (int)sizeof image_file, "image path");
    image = open_read(image_file);
    if (!image) rt_fatal("RomFS image %s missing; put romfs.bin into the romfs folder next to dkb or set DKB_ROMFS",
                         image_file);
    PlatFileId sz;
    need(plat_file_id(image, &sz), "image size");
    if (sz.size != ROMFS_IMAGE_SIZE)
        rt_fatal("RomFS image %s has %llu bytes, the index was built for %llu", image_file,
                 (unsigned long long)sz.size, (unsigned long long)ROMFS_IMAGE_SIZE);
    rt_log("RomFS image %s: size ok (%llu bytes)", image_file, (unsigned long long)ROMFS_IMAGE_SIZE);
    verify_image(index_dir);
    const char *mm = cfg_get("DKB_ROMFS_MMAP");
    if (mm && strcmp(mm, "0")) {
        const void *v = plat_file_map(image);
        if (v) {
            image_map = v;
            rt_log("RomFS: mapped read path enabled");
        } else {
            rt_log("RomFS: mapping failed; using positional reads");
        }
    }
    overlay_init();
    rt_log("RomFS ready: %llu files, %zu overlays, %zu added, %.2f s", (unsigned long long)file_count, noverlay,
           nadded, now_s() - t0);
#endif
    return;
}

void fs_init(void) {
    static PlatOnce once = PLAT_ONCE_INIT;
    plat_once(&once, init_once, NULL);
}

// ---- the RomFS interface (fs.h)
// Every RomFS and host file open passes here: a scripted "wait file" line (input.c) matches it. The trace line carries
// the world clock (frame_step_world_us, -1 before it starts), the time a wait line on that open names.
void fs_trace(const char *what, const char *path) {
    static double t0;
    input_file_opened(path);
    if (!(rt_trace & RT_TRACE_FS)) return;
    if (!t0) t0 = now_s();
    rt_log("fs %8.3f @%.1f %s %s", now_s() - t0, frame_step_world_us() / 1000.0, what, path ? path : "(null)");
}

uint64_t romfs_file_count(void) { return file_count; }

const char *romfs_entry(uint64_t i, uint64_t *offset, uint64_t *size) {
    if (i >= file_count) return NULL;
    Entry e = entry(i);
    if (offset) *offset = e.offset;
    if (size) *size = e.size;
    return entry_name(e);
}

const char *romfs_image_path(void) { return image_file; }

int romfs_in_place(void) { return nup_mode || *loose_dir; }

size_t romfs_overlay_count(void) { return noverlay; }

const char *romfs_overlay(size_t k, const char **file, uint64_t *size, int *is_added) {
    if (k >= noverlay) return NULL;
    *file = overlays[k].path;
    *size = overlays[k].size;
    *is_added = overlays[k].index >= file_count;
    return overlays[k].name;
}

int romfs_owns(const char *path) {
    size_t n = strlen(mount_name);
    return n && path && !strncmp(path, mount_name, n) && path[n] == ':';
}

int romfs_handle(uint64_t h) { return h > ROMFS_HANDLE_BASE && h < ROMFS_HANDLE_BASE + NH; }

uint32_t romfs_mount(const char *name) {
    fs_init();
    if (!name || !romfs_path_valid_relative(name) || strlen(name) >= sizeof mount_name || strchr(name, '/') ||
        strchr(name, ':'))
        return FS_R_INVALID;
    plat_mutex_lock(&lock);
    if (*mount_name && strcmp(name, mount_name)) rt_fatal("second RomFS mount %s (%s is mounted)", name, mount_name);
    strcpy(mount_name, name);
    plat_mutex_unlock(&lock);
    rt_log("fs mount %s: -> RomFS", name);
    return 0;
}

uint32_t romfs_open(uint64_t *out, const char *path, int mode) {
    fs_trace("rom", path);
    if (!out || mode != FS_OPEN_READ) return FS_R_UNSUPPORTED_OPEN;
    const char *p = romfs_path_relative(mount_name, path);
    if (!p) return FS_R_PATH_NOT_FOUND;
    uint64_t i = file_index(p);
    if (i == UINT64_MAX) return FS_R_PATH_NOT_FOUND;
    uint32_t ov = overlay_slot(i);
    PlatFile *f = NULL;
    uint8_t *mem = NULL;
    if (ov) {
        const Overlay *o = &overlays[ov - 1];
        f = open_read(o->path);
        Identity id;
        if (f) id = identity_of(f);
        if (!f || memcmp(&id, &o->id, sizeof id))
            rt_fatal("RomFS overlay %s is missing or changed since the start check (restart the game)", o->path);
    } else if (*loose_dir && i < file_count) {
        f = open_loose(i);
    } else if (nup_mode && i < file_count && nup_rows[i].codec && entry(i).size) {
        mem = nup_unpack(i);   // outside the lock: the file is read and unpacked
    }
    plat_mutex_lock(&lock);
    for (unsigned j = 1; j < NH; j++)
        if (!handles[j]) {
            handles[j] = i + 1;
            handle_ovl[j] = ov;
            handle_file[j] = f;
            handle_mem[j] = mem;
            *out = ROMFS_HANDLE_BASE + j;
            plat_mutex_unlock(&lock);
            return 0;
        }
    plat_mutex_unlock(&lock);
    free(mem);
    rt_fatal("RomFS file handle table full (%d)", NH);
}

// A whole file by its path below the RomFS root (StageData/...), read through the game's mount with its overlays; NULL
// before the game mounted the RomFS or when the file is missing. The caller frees it.
int romfs_mounted(void) {
    plat_mutex_lock_shared(&lock);
    int mounted = *mount_name != 0;
    plat_mutex_unlock_shared(&lock);
    return mounted;
}

void *romfs_load(const char *rel, uint64_t *n) {
    char path[600];
    uint64_t h, got = 0;
    int64_t size = 0;
    plat_mutex_lock_shared(&lock);
    int mounted = *mount_name != 0;
    if (mounted) snprintf(path, sizeof path, "%s:/%s", mount_name, rel);
    plat_mutex_unlock_shared(&lock);
    if (!mounted || romfs_open(&h, path, FS_OPEN_READ)) return NULL;
    void *b = romfs_size(&size, h) || size <= 0 ? NULL : malloc((size_t)size);
    if (b && (romfs_read(&got, h, 0, b, (uint64_t)size) || got != (uint64_t)size)) free(b), b = NULL;
    romfs_close(h);
    if (b) *n = (uint64_t)size;
    return b;
}

// The handle's index row (an added file's is empty: its bytes are all in its overlay), and where its bytes come from:
// the overlay file, or the original's range of the image or of a .nup container. A zstd file of a .nup has no file:
// *mem is its unpacked bytes, NULL when it is empty.
static int handle_source(uint64_t h, PlatFile **f, uint64_t *base, uint64_t *size, const uint8_t **mem) {
    if (!romfs_handle(h)) return 0;
    uint64_t j = h - ROMFS_HANDLE_BASE;
    plat_mutex_lock_shared(&lock);
    uint64_t i = handles[j];
    uint32_t ov = handle_ovl[j];
    PlatFile *of = handle_file[j];
    *mem = handle_mem[j];
    plat_mutex_unlock_shared(&lock);
    if (!i) return 0;
    if (ov) {
        *f = of;
        *base = 0;
        *size = overlays[ov - 1].size;
    } else {
        Entry e = entry(i - 1);
        if (nup_mode) {
            NupRow r = nup_rows[i - 1];
            *f = r.codec ? NULL : nup_files[r.container];
            *base = r.offset;
        } else {
            *f = *loose_dir ? of : image;
            *base = *loose_dir ? 0 : e.offset;
        }
        *size = e.size;
    }
    return 1;
}

// Writes the index entry of an open handle into buf ("?" when it has none) and returns buf, for the slow-read report
// below: a read that takes tens of milliseconds blocks the guest thread that asked for it, which is what a stalled
// frame looks like from inside the port. The caller owns buf, because several guest threads read at once.
static const char *read_name(uint64_t h, char *buf, size_t cap) {
    uint64_t off = 0, sz = 0;
    const char *p = NULL;
    if (romfs_handle(h)) {
        size_t j = (size_t)(h - ROMFS_HANDLE_BASE);
        plat_mutex_lock_shared(&lock);
        uint64_t i = handles[j];
        plat_mutex_unlock_shared(&lock);
        if (i) p = romfs_entry(i, &off, &sz);
    }
    snprintf(buf, cap, "%s", p ? p : "?");
    return buf;
}

uint32_t romfs_read(uint64_t *out, uint64_t h, int64_t offset, void *buffer, uint64_t size) {
    PlatFile *f;
    const uint8_t *mem;
    uint64_t base, fsize;
    if (!out || offset < 0 || !handle_source(h, &f, &base, &fsize, &mem)) return FS_R_INVALID;
    if ((uint64_t)offset > fsize || (!buffer && size)) return FS_R_INVALID;
    uint64_t n = size < fsize - (uint64_t)offset ? size : fsize - (uint64_t)offset, done = 0;
    uint64_t t0 = kern_now_ns();
    touch_ns = 0;
    if (mem) {   // a zstd file of a .nup: the bytes were unpacked when the game opened it
        memcpy(buffer, mem + offset, (size_t)n);
        done = n;
    } else if (f == image && image_map) {
        memcpy(buffer, image_map + base + (uint64_t)offset, (size_t)n);
        done = n;
    }
    while (done < n) {
        uint32_t chunk = n - done > READ_CHUNK ? READ_CHUNK : (uint32_t)(n - done);
        int64_t r = read_at(f, (uint8_t *)buffer + done, chunk, base + (uint64_t)offset + done);
        if (r <= 0) rt_fatal("RomFS read failure at %#llx", (unsigned long long)(base + offset + done));
        done += (uint64_t)r;
    }
    uint64_t dt = kern_now_ns() - t0;
    if (dt >= 50000000ull) {   // 50 ms: long enough to be the whole frame
        char name[160];
        rt_log("romfs: slow read %s: %llu KiB in %.1f ms (%.1f ms of it making the game's buffer writable)%s",
               read_name(h, name, sizeof name), (unsigned long long)(n / 1024), dt / 1e6, touch_ns / 1e6,
               f == image && image_map ? ", from the mapping" : "");
    }
    *out = done;
    return 0;
}

uint32_t romfs_size(int64_t *out, uint64_t h) {
    PlatFile *f;
    const uint8_t *mem;
    uint64_t base, size;
    if (!out || !handle_source(h, &f, &base, &size, &mem)) return FS_R_INVALID;
    *out = (int64_t)size;
    return 0;
}

void romfs_close(uint64_t h) {
    PlatFile *f;
    const uint8_t *mem;
    uint64_t base, size;
    if (!handle_source(h, &f, &base, &size, &mem))
        rt_fatal("RomFS: close of invalid file handle %#llx", (unsigned long long)h);
    uint64_t j = h - ROMFS_HANDLE_BASE;
    plat_mutex_lock(&lock);
    PlatFile *of = handle_file[j];   // an overlay's file, or the loose file
    uint8_t *unpacked = handle_mem[j];
    handles[j] = 0;
    handle_ovl[j] = 0;
    handle_file[j] = NULL;
    handle_mem[j] = NULL;
    plat_mutex_unlock(&lock);
    if (of) plat_file_close(of);
    free(unpacked);
}

uint32_t romfs_entry_type(int *out, const char *path) {
    if (!out) return FS_R_INVALID;
    const char *p = romfs_path_relative(mount_name, path);
    if (!p) return FS_R_PATH_NOT_FOUND;
    if (file_index(p) != UINT64_MAX) {
        *out = FS_ENTRY_FILE;
        return 0;
    }
    char dir[4096];
    if (snprintf(dir, sizeof dir, "%s/", p) >= (int)sizeof dir) return FS_R_INVALID;
    if (folder_exists(dir)) {
        *out = FS_ENTRY_DIRECTORY;
        return 0;
    }
    return FS_R_PATH_NOT_FOUND;
}

// ---- overrides
// nn::Result nn::fs::MountRom(const char *name, void *cache, size_t cache_size)
static void ov_mount_rom(Cpu *c) { ret_x(c, romfs_mount(arg_p(c, 0))); }
// nn::Result nn::fs::QueryMountRomCacheSize(size_t *out): no cache needed, the host reads the image directly
static void ov_query_cache(Cpu *c) {
    uint64_t *out = arg_p(c, 0);
    if (out) *out = 0;
    ret_x(c, out ? 0 : FS_R_INVALID);
}
// void nn::fs::InitializeForApplication(): SDK-internal; opens the index instead of the fs service session
static void ov_initialize(Cpu *c) {
    (void)c;
    fs_init();
}

HOST_OVERRIDE("_ZN2nn2fs8MountRomEPKcPvm", ov_mount_rom);
HOST_OVERRIDE("_ZN2nn2fs22QueryMountRomCacheSizeEPm", ov_query_cache);
HOST_OVERRIDE("_ZN2nn2fs24InitializeForApplicationEv", ov_initialize);
