/* HLE NitroSDK FS — Real BYOR Nintendo DS NitroFS & NARC archive reader.
 *
 * Parses standard NDS ROM Header (0x40 FNT offset/size, 0x48 FAT offset/size)
 * directly from the user-supplied `.nds` ArrayBuffer mounted via web_mount_rom().
 *
 * Verified FSFile layout (from file_loader_get_size.c & file_loader_open_all.c):
 *   +0x00 .. +0x1F : internal link/archive fields (we store archive_tag at +0x00)
 *   +0x20 (word 8) : prop.file.top    (start byte offset in source buffer)
 *   +0x24 (word 9) : prop.file.bottom (end byte offset in source buffer)
 *   +0x28 (word 10): prop.file.pos    (current byte offset in source buffer)
 */

#include "hle_internal.h"
#include <ctype.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    const uint8_t *base;
    uint32_t       base_size;
    uint32_t       fnt_off;
    uint32_t       fnt_size;
    uint32_t       fat_off;
    uint32_t       fat_size;
    uint32_t       img_off;   /* 0 for ROM, GMIF data start for NARC */
    uint32_t       file_count;
} NitroFsArchive;

static NitroFsArchive g_rom_arc;
static int g_rom_mounted = 0;

/* Mounted NARC archives (e.g., Dr. Kawashima 3D model archive) */
#define MAX_NARCS 8
typedef struct {
    int            used;
    void          *ctx;
    char           name[16];
    NitroFsArchive arc;
} MountedNarc;

static MountedNarc g_narcs[MAX_NARCS];

/* Diagnostics ring buffer */
#define FS_LOG_RING 64
static char     g_fs_recent[FS_LOG_RING][96];
static uint32_t g_fs_open_count = 0;
static char     g_fs_last_path[96] = "";

static inline uint16_t rd_u16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static inline uint32_t rd_u32(const uint8_t *p) {
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

static int ascii_eq_nocase(const char *a, const char *b, size_t len) {
    size_t i;
    for (i = 0; i < len; i++) {
        unsigned char ca = (unsigned char)a[i];
        unsigned char cb = (unsigned char)b[i];
        if (tolower(ca) != tolower(cb)) {
            return 0;
        }
    }
    return 1;
}

static void record_fs_open(const char *path) {
    uint32_t slot = g_fs_open_count % FS_LOG_RING;
    size_t n = strlen(path);
    if (n >= sizeof(g_fs_last_path)) {
        n = sizeof(g_fs_last_path) - 1;
    }
    memcpy(g_fs_last_path, path, n);
    g_fs_last_path[n] = '\0';
    memcpy(g_fs_recent[slot], g_fs_last_path, n + 1);
    g_fs_open_count++;
}

static int lookup_path_in_archive(const NitroFsArchive *arc, const char *rel_path, uint32_t *out_top, uint32_t *out_bottom) {
    uint16_t dir_id = 0xF000u;
    const char *p = rel_path;

    if (!arc || !arc->base || arc->fnt_size < 8u || arc->fat_size < 8u) {
        return 0;
    }

    while (*p == '/') {
        p++;
    }
    if (*p == '\0') {
        return 0;
    }

    while (*p != '\0') {
        const char *slash = strchr(p, '/');
        size_t seg_len = slash ? (size_t)(slash - p) : strlen(p);
        int want_dir = (slash != 0);

        uint32_t dir_idx = (uint32_t)(dir_id & 0x0FFFu);
        uint32_t entry_off = arc->fnt_off + dir_idx * 8u;
        uint32_t sub_off;
        uint16_t cur_file_id;
        uint32_t pos;
        int found = 0;

        if (entry_off + 8u > arc->fnt_off + arc->fnt_size) {
            return 0;
        }
        sub_off = rd_u32(arc->base + entry_off);
        cur_file_id = rd_u16(arc->base + entry_off + 4u);
        pos = arc->fnt_off + sub_off;

        while (pos < arc->fnt_off + arc->fnt_size) {
            uint8_t type_len = arc->base[pos++];
            if (type_len == 0u) {
                break;
            }
            int is_dir = (type_len & 0x80u) != 0u;
            uint32_t name_len = (uint32_t)(type_len & 0x7Fu);
            if (pos + name_len > arc->fnt_off + arc->fnt_size) {
                return 0;
            }
            const char *entry_name = (const char *)(arc->base + pos);
            pos += name_len;

            if (is_dir) {
                if (pos + 2u > arc->fnt_off + arc->fnt_size) {
                    return 0;
                }
                uint16_t child_dir = rd_u16(arc->base + pos);
                pos += 2u;
                if (want_dir && name_len == seg_len && ascii_eq_nocase(entry_name, p, seg_len)) {
                    dir_id = child_dir;
                    found = 1;
                    break;
                }
            } else {
                if (!want_dir && name_len == seg_len && ascii_eq_nocase(entry_name, p, seg_len)) {
                    uint32_t fat_entry = arc->fat_off + (uint32_t)cur_file_id * 8u;
                    if (fat_entry + 8u > arc->fat_off + arc->fat_size) {
                        return 0;
                    }
                    uint32_t top = arc->img_off + rd_u32(arc->base + fat_entry);
                    uint32_t bot = arc->img_off + rd_u32(arc->base + fat_entry + 4u);
                    if (top > arc->base_size || bot > arc->base_size || bot < top) {
                        return 0;
                    }
                    *out_top = top;
                    *out_bottom = bot;
                    return 1;
                }
                cur_file_id++;
            }
        }

        if (!found) {
            return 0;
        }
        p = slash + 1;
        while (*p == '/') {
            p++;
        }
    }

    return 0;
}

int hle_fs_mount_rom(const uint8_t *rom_data, uint32_t rom_size) {
    uint32_t fnt_off, fnt_size, fat_off, fat_size;

    memset(&g_rom_arc, 0, sizeof(g_rom_arc));
    memset(g_narcs, 0, sizeof(g_narcs));
    g_rom_mounted = 0;
    g_fs_open_count = 0;
    g_fs_last_path[0] = '\0';

    if (!rom_data || rom_size < 0x200u) {
        return -1;
    }

    fnt_off  = rd_u32(rom_data + 0x40u);
    fnt_size = rd_u32(rom_data + 0x44u);
    fat_off  = rd_u32(rom_data + 0x48u);
    fat_size = rd_u32(rom_data + 0x4Cu);

    if (fnt_off == 0u || fnt_size < 8u || fat_off == 0u || fat_size < 8u) {
        return -2;
    }
    if (fnt_off + fnt_size > rom_size || fat_off + fat_size > rom_size) {
        return -3;
    }

    g_rom_arc.base = rom_data;
    g_rom_arc.base_size = rom_size;
    g_rom_arc.fnt_off = fnt_off;
    g_rom_arc.fnt_size = fnt_size;
    g_rom_arc.fat_off = fat_off;
    g_rom_arc.fat_size = fat_size;
    g_rom_arc.img_off = 0u;
    g_rom_arc.file_count = fat_size / 8u;
    g_rom_mounted = 1;

    return (int)g_rom_arc.file_count;
}

uint32_t hle_fs_get_file_count(void) {
    return g_rom_mounted ? g_rom_arc.file_count : 0u;
}

uint32_t hle_fs_get_open_count(void) {
    return g_fs_open_count;
}

const char *hle_fs_get_last_path(void) {
    return g_fs_last_path;
}

uint32_t hle_fs_get_recent_count(void) {
    return (g_fs_open_count < FS_LOG_RING) ? g_fs_open_count : FS_LOG_RING;
}

const char *hle_fs_get_recent_path(uint32_t idx) {
    uint32_t total = hle_fs_get_recent_count();
    if (idx >= total) {
        return "";
    }
    if (g_fs_open_count <= FS_LOG_RING) {
        return g_fs_recent[idx];
    }
    return g_fs_recent[(g_fs_open_count - FS_LOG_RING + idx) % FS_LOG_RING];
}

/* Parse standard NARC container ("NARC" header -> BTAF, BTNF, GMIF) */
void hle_fs_mount_narc(void *ctx, const char *name, const void *narc_data) {
    const uint8_t *p = (const uint8_t *)narc_data;
    int i, slot = -1;
    uint32_t total_size, hdr_size, pos;
    uint32_t btaf_off = 0, btaf_sz = 0;
    uint32_t btnf_off = 0, btnf_sz = 0;
    uint32_t gmif_off = 0;

    if (!p || !name) {
        return;
    }
    if (memcmp(p, "NARC", 4) != 0) {
        return;
    }
    total_size = rd_u32(p + 8u);
    hdr_size = rd_u16(p + 12u);
    pos = hdr_size;

    while (pos + 8u <= total_size) {
        uint32_t chunk_sz = rd_u32(p + pos + 4u);
        if (chunk_sz < 8u || pos + chunk_sz > total_size) {
            break;
        }
        if (memcmp(p + pos, "BTAF", 4) == 0) {
            uint32_t count = rd_u16(p + pos + 8u);
            btaf_off = pos + 12u;
            btaf_sz = count * 8u;
        } else if (memcmp(p + pos, "BTNF", 4) == 0) {
            btnf_off = pos + 8u;
            btnf_sz = chunk_sz - 8u;
        } else if (memcmp(p + pos, "GMIF", 4) == 0) {
            gmif_off = pos + 8u;
        }
        pos += chunk_sz;
    }

    for (i = 0; i < MAX_NARCS; i++) {
        if (g_narcs[i].used && g_narcs[i].ctx == ctx) {
            slot = i;
            break;
        }
        if (!g_narcs[i].used && slot == -1) {
            slot = i;
        }
    }
    if (slot == -1) {
        return;
    }

    g_narcs[slot].used = 1;
    g_narcs[slot].ctx = ctx;
    strncpy(g_narcs[slot].name, name, sizeof(g_narcs[slot].name) - 1);
    g_narcs[slot].name[sizeof(g_narcs[slot].name) - 1] = '\0';
    g_narcs[slot].arc.base = p;
    g_narcs[slot].arc.base_size = total_size;
    g_narcs[slot].arc.fnt_off = btnf_off;
    g_narcs[slot].arc.fnt_size = btnf_sz;
    g_narcs[slot].arc.fat_off = btaf_off;
    g_narcs[slot].arc.fat_size = btaf_sz;
    g_narcs[slot].arc.img_off = gmif_off;
    g_narcs[slot].arc.file_count = btaf_sz / 8u;
}

void hle_fs_unmount_narc(void *ctx) {
    int i;
    for (i = 0; i < MAX_NARCS; i++) {
        if (g_narcs[i].used && g_narcs[i].ctx == ctx) {
            g_narcs[i].used = 0;
        }
    }
}

/* ---- NitroSDK FS_* public API ---- */

void FS_Init(int32_t default_dma_no) {
    (void)default_dma_no;
}

uint32_t FS_LoadTable(void *buf, uint32_t size) {
    (void)buf;
    (void)size;
    return g_rom_mounted ? (g_rom_arc.fnt_size + g_rom_arc.fat_size) : 0u;
}

void FS_InitFile(void *file_ctx) {
    if (file_ctx) {
        memset(file_ctx, 0, 0x3C);
    }
}

int32_t FS_OpenFile(void *file_ctx, const char *path) {
    uint32_t *words = (uint32_t *)file_ctx;
    const NitroFsArchive *arc = &g_rom_arc;
    uint32_t arc_id = 0u; /* 0 = ROM, 1..MAX_NARCS = mounted NARC */
    const char *rel = path;
    const char *colon;
    uint32_t top = 0, bottom = 0;

    if (!file_ctx || !path) {
        return 0;
    }
    words[0] = 0;
    words[8] = 0;
    words[9] = 0;
    words[10] = 0;

    colon = strchr(path, ':');
    if (colon) {
        size_t prefix_len = (size_t)(colon - path);
        rel = colon + 1;
        if (!(prefix_len == 3 && ascii_eq_nocase(path, "rom", 3))) {
            int i;
            arc = 0;
            for (i = 0; i < MAX_NARCS; i++) {
                if (g_narcs[i].used && strlen(g_narcs[i].name) == prefix_len &&
                    ascii_eq_nocase(g_narcs[i].name, path, prefix_len)) {
                    arc = &g_narcs[i].arc;
                    arc_id = (uint32_t)(i + 1);
                    break;
                }
            }
            if (!arc) {
                return 0;
            }
        }
    }

    if (arc_id == 0u && !g_rom_mounted) {
        return 0;
    }

    if (!lookup_path_in_archive(arc, rel, &top, &bottom)) {
        return 0;
    }

    words[0] = arc_id;
    words[8] = top;    /* +0x20: prop.file.top */
    words[9] = bottom; /* +0x24: prop.file.bottom */
    words[10] = top;   /* +0x28: prop.file.pos */
    record_fs_open(path);
    return 1;
}

int32_t FS_CloseFile(void *file_ctx) {
    if (file_ctx) {
        uint32_t *words = (uint32_t *)file_ctx;
        words[8] = 0;
        words[9] = 0;
        words[10] = 0;
    }
    return 1;
}

int32_t FS_ReadFile(void *file_ctx, void *dst, int32_t len) {
    uint32_t *words = (uint32_t *)file_ctx;
    const NitroFsArchive *arc;
    uint32_t arc_id, top, bot, pos, avail, to_read;

    if (!file_ctx || !dst || len < 0) {
        return -1;
    }
    if (len == 0) {
        return 0;
    }

    arc_id = words[0];
    if (arc_id == 0u) {
        if (!g_rom_mounted) return -1;
        arc = &g_rom_arc;
    } else if (arc_id <= MAX_NARCS && g_narcs[arc_id - 1u].used) {
        arc = &g_narcs[arc_id - 1u].arc;
    } else {
        return -1;
    }

    top = words[8];
    bot = words[9];
    pos = words[10];
    if (pos < top) pos = top;
    if (pos > bot) pos = bot;
    avail = bot - pos;
    to_read = ((uint32_t)len < avail) ? (uint32_t)len : avail;
    if (to_read > 0u) {
        memcpy(dst, arc->base + pos, to_read);
        words[10] = pos + to_read;
    }
    return (int32_t)to_read;
}

int32_t FS_SeekFile(void *file_ctx, int32_t offset, int32_t origin) {
    uint32_t *words = (uint32_t *)file_ctx;
    int64_t base_pos, next_pos;
    uint32_t top, bot;

    if (!file_ctx) {
        return 0;
    }
    top = words[8];
    bot = words[9];
    if (origin == 0) { /* FS_SEEK_SET */
        base_pos = (int64_t)top;
    } else if (origin == 1) { /* FS_SEEK_CUR */
        base_pos = (int64_t)words[10];
    } else if (origin == 2) { /* FS_SEEK_END */
        base_pos = (int64_t)bot;
    } else {
        return 0;
    }

    next_pos = base_pos + (int64_t)offset;
    if (next_pos < (int64_t)top) next_pos = (int64_t)top;
    if (next_pos > (int64_t)bot) next_pos = (int64_t)bot;
    words[10] = (uint32_t)next_pos;
    return 1;
}

/* ---- Internal FSi_*Command callbacks (referenced by web_relocs.c) ---- */

int FSi_CloseFileCommand(void) { return 0; }
int FSi_FindPathCommand(void) { return 0; }
int FSi_GetPathCommand(void) { return 0; }
int FSi_OpenFileDirectCommand(void) { return 0; }
int FSi_OpenFileFastCommand(void) { return 0; }
int FSi_ReadDirCommand(void *p_dir) { (void)p_dir; return 0; }
int FSi_ReadFileCommand(void) { return 0; }
int FSi_SeekDirCommand(void) { return 0; }
int FSi_WriteFileCommand(void) { return 0; }
