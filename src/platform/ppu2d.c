/* Software Nintendo DS 2D PPU Renderer (Main Engine A + Sub Engine B).
 *
 * Renders two 256x192 RGBA8888 framebuffers directly from virtualized
 * g_nds_io, g_nds_vram, g_nds_pal, and g_nds_oam:
 *   - BG Modes 0..5: Text (4bpp/8bpp), Affine (8bpp), Extended (16bpp tile,
 *     256-color bitmap, and direct RGB555 bitmap)
 *   - OBJ layer (128 OAM entries/engine): Normal & Affine/Double-size,
 *     1D (32/64/128/256B boundary) & 2D mapping, 4bpp/8bpp/Bitmap/Semi-trans/OBJWin
 *   - Per-pixel Priority sorting, Windows (WIN0/WIN1/OBJWIN/WINOUT),
 *     Color Effects (BLDCNT / BLDALPHA / BLDY), and Master Brightness fades.
 */

#include "ppu2d.h"
#include "gpu3d.h"
#include "nds_mmio.h"
#include <stdint.h>
#include <string.h>

__attribute__((aligned(16))) uint8_t g_fb_main[NDS_FB_BYTES];
__attribute__((aligned(16))) uint8_t g_fb_sub[NDS_FB_BYTES];

/* Layer IDs matching BLDCNT bit positions (0..5) */
enum {
    LAYER_BG0 = 0,
    LAYER_BG1 = 1,
    LAYER_BG2 = 2,
    LAYER_BG3 = 3,
    LAYER_OBJ = 4,
    LAYER_BD  = 5
};

/* BG types */
enum {
    BG_NONE = 0,
    BG_TEXT,
    BG_AFFINE,
    BG_EXTENDED,
    BG_3D
};

typedef struct {
    uint16_t color;      /* RGB555 */
    uint8_t  prio;       /* 0..3 */
    uint8_t  valid;      /* 0 or 1 */
    uint8_t  semi_trans; /* OBJ semi-transparent flag */
} ObjPixel;

typedef struct {
    const uint8_t *io;
    const uint8_t *bg_vram;
    uint32_t       bg_vram_mask;
    const uint8_t *obj_vram;
    uint32_t       obj_vram_mask;
    const uint16_t *bg_pal;
    const uint16_t *obj_pal;
    const uint16_t *oam;
    int            is_sub;
    uint32_t       dispcnt;
    uint32_t       char_step;
    uint32_t       scr_step;
    uint32_t       obj_1d_boundary;
    int            obj_1d;
    int            obj_bmp_1d;
    uint16_t       bgcnt[4];
    uint16_t       hofs[4];
    uint16_t       vofs[4];
    int            bg_type[4];
    int            bg_prio[4];
    int32_t        aff_ref_x[2]; /* BG2, BG3 current scanline reference X (20.8) */
    int32_t        aff_ref_y[2]; /* BG2, BG3 current scanline reference Y (20.8) */
    int16_t        aff_pa[2], aff_pb[2], aff_pc[2], aff_pd[2];
    /* Windows */
    int            any_win;
    int            win0_en, win1_en, objwin_en;
    uint8_t        win0_x1, win0_x2, win0_y1, win0_y2;
    uint8_t        win1_x1, win1_x2, win1_y1, win1_y2;
    uint8_t        win0_in, win1_in, win_out, win_obj;
    /* Color effects & Master Brightness */
    uint16_t       bldcnt;
    uint16_t       bldalpha;
    uint16_t       bldy;
    uint16_t       master_bright;
} EngineState;

static inline uint16_t io_rd16(const uint8_t *io, uint32_t off) {
    return (uint16_t)io[off] | ((uint16_t)io[off + 1u] << 8);
}

static inline uint32_t io_rd32(const uint8_t *io, uint32_t off) {
    return (uint32_t)io[off]
         | ((uint32_t)io[off + 1u] << 8)
         | ((uint32_t)io[off + 2u] << 16)
         | ((uint32_t)io[off + 3u] << 24);
}

static inline int32_t sign_extend_28(uint32_t v) {
    v &= 0x0FFFFFFFu;
    if (v & 0x08000000u) {
        v |= 0xF0000000u;
    }
    return (int32_t)v;
}

static inline uint32_t rgb555_to_rgba8888(uint16_t c) {
    uint32_t r5 = c & 0x1Fu;
    uint32_t g5 = (c >> 5) & 0x1Fu;
    uint32_t b5 = (c >> 10) & 0x1Fu;
    uint32_t r = (r5 << 3) | (r5 >> 2);
    uint32_t g = (g5 << 3) | (g5 >> 2);
    uint32_t b = (b5 << 3) | (b5 >> 2);
    return r | (g << 8) | (b << 16) | 0xFF000000u;
}

static inline uint16_t apply_bright_inc(uint16_t c, uint32_t evy) {
    uint32_t r = c & 0x1Fu;
    uint32_t g = (c >> 5) & 0x1Fu;
    uint32_t b = (c >> 10) & 0x1Fu;
    r += ((31u - r) * evy) >> 4;
    g += ((31u - g) * evy) >> 4;
    b += ((31u - b) * evy) >> 4;
    if (r > 31u) r = 31u;
    if (g > 31u) g = 31u;
    if (b > 31u) b = 31u;
    return (uint16_t)(r | (g << 5) | (b << 10));
}

static inline uint16_t apply_bright_dec(uint16_t c, uint32_t evy) {
    uint32_t r = c & 0x1Fu;
    uint32_t g = (c >> 5) & 0x1Fu;
    uint32_t b = (c >> 10) & 0x1Fu;
    r -= (r * evy) >> 4;
    g -= (g * evy) >> 4;
    b -= (b * evy) >> 4;
    return (uint16_t)(r | (g << 5) | (b << 10));
}

static inline uint16_t apply_alpha_blend(uint16_t c1, uint16_t c2, uint32_t eva, uint32_t evb) {
    uint32_t r = (((c1 & 0x1Fu) * eva) + ((c2 & 0x1Fu) * evb)) >> 4;
    uint32_t g = ((((c1 >> 5) & 0x1Fu) * eva) + (((c2 >> 5) & 0x1Fu) * evb)) >> 4;
    uint32_t b = ((((c1 >> 10) & 0x1Fu) * eva) + (((c2 >> 10) & 0x1Fu) * evb)) >> 4;
    if (r > 31u) r = 31u;
    if (g > 31u) g = 31u;
    if (b > 31u) b = 31u;
    return (uint16_t)(r | (g << 5) | (b << 10));
}

static inline uint16_t apply_master_brightness(uint16_t c, uint16_t mb) {
    uint32_t mode = (mb >> 14) & 3u;
    uint32_t factor = mb & 0x1Fu;
    if (mode == 0u || factor == 0u) {
        return c;
    }
    if (factor > 16u) {
        factor = 16u;
    }
    if (mode == 1u) {
        return apply_bright_inc(c, factor);
    }
    if (mode == 2u) {
        return apply_bright_dec(c, factor);
    }
    return c;
}

static inline uint32_t apply_master_brightness_rgba(uint32_t r, uint32_t g, uint32_t b, uint16_t mb) {
    uint32_t mode = (mb >> 14) & 3u;
    uint32_t factor = mb & 0x1Fu;
    if (mode != 0u && factor != 0u) {
        if (factor > 16u) {
            factor = 16u;
        }
        if (mode == 1u) {
            r += ((255u - r) * factor) >> 4;
            g += ((255u - g) * factor) >> 4;
            b += ((255u - b) * factor) >> 4;
        } else if (mode == 2u) {
            r -= (r * factor) >> 4;
            g -= (g * factor) >> 4;
            b -= (b * factor) >> 4;
        }
    }
    if (r > 255u) r = 255u;
    if (g > 255u) g = 255u;
    if (b > 255u) b = 255u;
    return r | (g << 8) | (b << 16) | 0xFF000000u;
}

static void render_bg0_3d_line(int y, int32_t hofs, uint16_t *line_col, uint8_t *line_valid, uint8_t rgba_out[NDS_SCREEN_WIDTH][4]) {
    const uint8_t *fb3d = gpu3d_get_fb_rgba();
    const uint8_t *src_row = fb3d + ((uint32_t)y * GPU3D_WIDTH) * 4u;
    int x;
    for (x = 0; x < (int)NDS_SCREEN_WIDTH; x++) {
        int sx = x + hofs;
        if (sx < 0 || sx >= GPU3D_WIDTH) {
            continue;
        }
        const uint8_t *px = src_row + (uint32_t)sx * 4u;
        uint8_t a = px[3];
        if (a == 0u) {
            continue;
        }
        rgba_out[x][0] = px[0];
        rgba_out[x][1] = px[1];
        rgba_out[x][2] = px[2];
        rgba_out[x][3] = a;
        line_col[x] = (uint16_t)((px[0] >> 3) | ((px[1] >> 3) << 5) | ((px[2] >> 3) << 10));
        line_valid[x] = 1u;
    }
}

static void init_engine_state(EngineState *e, int is_sub) {
    uint32_t bg_mode;
    int i;
    memset(e, 0, sizeof(*e));
    e->is_sub = is_sub;
    e->io = &g_nds_io[is_sub ? 0x1000u : 0x0000u];
    if (!is_sub) {
        e->bg_vram       = &g_nds_vram[NDS_VRAM_MAIN_BG_OFF];
        e->bg_vram_mask  = NDS_VRAM_MAIN_BG_SIZE - 1u;
        e->obj_vram      = &g_nds_vram[NDS_VRAM_MAIN_OBJ_OFF];
        e->obj_vram_mask = NDS_VRAM_MAIN_OBJ_SIZE - 1u;
        e->bg_pal        = (const uint16_t *)&g_nds_pal[0x000u];
        e->obj_pal       = (const uint16_t *)&g_nds_pal[0x200u];
        e->oam           = (const uint16_t *)&g_nds_oam[0x000u];
    } else {
        e->bg_vram       = &g_nds_vram[NDS_VRAM_SUB_BG_OFF];
        e->bg_vram_mask  = NDS_VRAM_SUB_BG_SIZE - 1u;
        e->obj_vram      = &g_nds_vram[NDS_VRAM_SUB_OBJ_OFF];
        e->obj_vram_mask = NDS_VRAM_SUB_OBJ_SIZE - 1u;
        e->bg_pal        = (const uint16_t *)&g_nds_pal[0x400u];
        e->obj_pal       = (const uint16_t *)&g_nds_pal[0x600u];
        e->oam           = (const uint16_t *)&g_nds_oam[0x400u];
    }

    e->dispcnt = io_rd32(e->io, 0x00u);
    e->char_step = is_sub ? 0u : (((e->dispcnt >> 24) & 7u) * 0x10000u);
    e->scr_step  = is_sub ? 0u : (((e->dispcnt >> 27) & 7u) * 0x10000u);
    e->obj_1d    = (int)((e->dispcnt >> 4) & 1u);
    e->obj_bmp_1d = (int)((e->dispcnt >> 6) & 1u);
    {
        uint32_t b = (e->dispcnt >> 20) & 3u;
        if (is_sub && b > 2u) b = 2u; /* Sub engine max 1D boundary is 128B */
        e->obj_1d_boundary = 32u << b;
    }

    bg_mode = e->dispcnt & 7u;
    e->bg_type[0] = (!is_sub && ((e->dispcnt >> 3) & 1u)) ? BG_3D : BG_TEXT;
    e->bg_type[1] = BG_TEXT;
    switch (bg_mode) {
        case 0u: e->bg_type[2] = BG_TEXT;     e->bg_type[3] = BG_TEXT;     break;
        case 1u: e->bg_type[2] = BG_TEXT;     e->bg_type[3] = BG_AFFINE;   break;
        case 2u: e->bg_type[2] = BG_AFFINE;   e->bg_type[3] = BG_AFFINE;   break;
        case 3u: e->bg_type[2] = BG_TEXT;     e->bg_type[3] = BG_EXTENDED; break;
        case 4u: e->bg_type[2] = BG_AFFINE;   e->bg_type[3] = BG_EXTENDED; break;
        case 5u: e->bg_type[2] = BG_EXTENDED; e->bg_type[3] = BG_EXTENDED; break;
        default: e->bg_type[2] = BG_NONE;     e->bg_type[3] = BG_NONE;     break;
    }

    for (i = 0; i < 4; i++) {
        e->bgcnt[i] = io_rd16(e->io, 0x08u + (uint32_t)i * 2u);
        e->hofs[i]  = io_rd16(e->io, 0x10u + (uint32_t)i * 4u) & 0x1FFu;
        e->vofs[i]  = io_rd16(e->io, 0x12u + (uint32_t)i * 4u) & 0x1FFu;
        e->bg_prio[i] = (int)(e->bgcnt[i] & 3u);
    }

    for (i = 0; i < 2; i++) {
        uint32_t base = 0x20u + (uint32_t)i * 0x10u;
        e->aff_pa[i] = (int16_t)io_rd16(e->io, base + 0u);
        e->aff_pb[i] = (int16_t)io_rd16(e->io, base + 2u);
        e->aff_pc[i] = (int16_t)io_rd16(e->io, base + 4u);
        e->aff_pd[i] = (int16_t)io_rd16(e->io, base + 6u);
        e->aff_ref_x[i] = sign_extend_28(io_rd32(e->io, base + 8u));
        e->aff_ref_y[i] = sign_extend_28(io_rd32(e->io, base + 12u));
    }

    e->win0_en   = (int)((e->dispcnt >> 13) & 1u);
    e->win1_en   = (int)((e->dispcnt >> 14) & 1u);
    e->objwin_en = (int)((e->dispcnt >> 15) & 1u);
    e->any_win   = e->win0_en || e->win1_en || e->objwin_en;

    {
        uint16_t w0h = io_rd16(e->io, 0x40u);
        uint16_t w1h = io_rd16(e->io, 0x42u);
        uint16_t w0v = io_rd16(e->io, 0x44u);
        uint16_t w1v = io_rd16(e->io, 0x46u);
        uint16_t winin  = io_rd16(e->io, 0x48u);
        uint16_t winout = io_rd16(e->io, 0x4Au);
        e->win0_x1 = (uint8_t)(w0h >> 8);
        e->win0_x2 = (uint8_t)(w0h & 0xFFu);
        e->win1_x1 = (uint8_t)(w1h >> 8);
        e->win1_x2 = (uint8_t)(w1h & 0xFFu);
        e->win0_y1 = (uint8_t)(w0v >> 8);
        e->win0_y2 = (uint8_t)(w0v & 0xFFu);
        e->win1_y1 = (uint8_t)(w1v >> 8);
        e->win1_y2 = (uint8_t)(w1v & 0xFFu);
        e->win0_in = (uint8_t)(winin & 0x3Fu);
        e->win1_in = (uint8_t)((winin >> 8) & 0x3Fu);
        e->win_out = (uint8_t)(winout & 0x3Fu);
        e->win_obj = (uint8_t)((winout >> 8) & 0x3Fu);
    }

    e->bldcnt        = io_rd16(e->io, 0x50u);
    e->bldalpha      = io_rd16(e->io, 0x52u);
    e->bldy          = io_rd16(e->io, 0x54u);
    e->master_bright = io_rd16(e->io, 0x6Cu);
}

/* ---- Scanline BG Samplers ---- */

static void render_bg_text_line(const EngineState *e, int bg, int y, uint16_t *line_color, uint8_t *line_valid) {
    uint16_t cnt = e->bgcnt[bg];
    uint32_t char_base = e->char_step + ((uint32_t)((cnt >> 2) & 0xFu) * 0x4000u);
    uint32_t scr_base  = e->scr_step  + ((uint32_t)((cnt >> 8) & 0x1Fu) * 0x800u);
    int is_8bpp = (int)((cnt >> 7) & 1u);
    uint32_t sz = (cnt >> 14) & 3u;
    uint32_t w_mask = (sz & 1u) ? 511u : 255u;
    uint32_t h_mask = (sz & 2u) ? 511u : 255u;
    uint32_t sy = ((uint32_t)y + (uint32_t)e->vofs[bg]) & h_mask;
    uint32_t ty = sy >> 3;
    uint32_t py = sy & 7u;
    uint32_t y_block = (ty >= 32u) ? ((sz == 3u) ? 2048u : 1024u) : 0u;
    uint32_t row_in_blk = (ty & 31u) * 32u;
    uint32_t x;

    for (x = 0; x < NDS_SCREEN_WIDTH; x++) {
        uint32_t sx = (x + (uint32_t)e->hofs[bg]) & w_mask;
        uint32_t tx = sx >> 3;
        uint32_t px = sx & 7u;
        uint32_t x_block = (tx >= 32u) ? 1024u : 0u;
        uint32_t map_idx = y_block + x_block + row_in_blk + (tx & 31u);
        uint32_t map_off = (scr_base + map_idx * 2u) & e->bg_vram_mask;
        uint16_t entry = (uint16_t)e->bg_vram[map_off] | ((uint16_t)e->bg_vram[(map_off + 1u) & e->bg_vram_mask] << 8);
        uint32_t tile_id = entry & 0x3FFu;
        uint32_t fx = (entry & 0x400u) ? (7u - px) : px;
        uint32_t fy = (entry & 0x800u) ? (7u - py) : py;

        if (!is_8bpp) {
            uint32_t pal_bank = (entry >> 12) & 0xFu;
            uint32_t tile_off = (char_base + tile_id * 32u + fy * 4u + (fx >> 1)) & e->bg_vram_mask;
            uint8_t byte = e->bg_vram[tile_off];
            uint32_t ci = (fx & 1u) ? (uint32_t)(byte >> 4) : (uint32_t)(byte & 0xFu);
            if (ci != 0u) {
                line_color[x] = e->bg_pal[pal_bank * 16u + ci];
                line_valid[x] = 1u;
            }
        } else {
            uint32_t tile_off = (char_base + tile_id * 64u + fy * 8u + fx) & e->bg_vram_mask;
            uint8_t ci = e->bg_vram[tile_off];
            if (ci != 0u) {
                line_color[x] = e->bg_pal[ci];
                line_valid[x] = 1u;
            }
        }
    }
}

static void render_bg_affine_line(const EngineState *e, int bg, uint16_t *line_color, uint8_t *line_valid) {
    int idx = bg - 2;
    uint16_t cnt = e->bgcnt[bg];
    uint32_t char_base = e->char_step + ((uint32_t)((cnt >> 2) & 0xFu) * 0x4000u);
    uint32_t scr_base  = e->scr_step  + ((uint32_t)((cnt >> 8) & 0x1Fu) * 0x800u);
    int wrap = (int)((cnt >> 13) & 1u);
    uint32_t dim = 128u << ((cnt >> 14) & 3u); /* 128, 256, 512, 1024 */
    uint32_t tiles_per_row = dim >> 3;
    int32_t rx = e->aff_ref_x[idx];
    int32_t ry = e->aff_ref_y[idx];
    int32_t pa = (int32_t)e->aff_pa[idx];
    int32_t pc = (int32_t)e->aff_pc[idx];
    uint32_t x;

    for (x = 0; x < NDS_SCREEN_WIDTH; x++, rx += pa, ry += pc) {
        int32_t sx = rx >> 8;
        int32_t sy = ry >> 8;
        if (wrap) {
            sx &= (int32_t)(dim - 1u);
            sy &= (int32_t)(dim - 1u);
        } else if (sx < 0 || sy < 0 || (uint32_t)sx >= dim || (uint32_t)sy >= dim) {
            continue;
        }
        uint32_t tx = (uint32_t)sx >> 3;
        uint32_t ty = (uint32_t)sy >> 3;
        uint32_t map_off = (scr_base + ty * tiles_per_row + tx) & e->bg_vram_mask;
        uint32_t tile_id = e->bg_vram[map_off];
        uint32_t tile_off = (char_base + tile_id * 64u + ((uint32_t)sy & 7u) * 8u + ((uint32_t)sx & 7u)) & e->bg_vram_mask;
        uint8_t ci = e->bg_vram[tile_off];
        if (ci != 0u) {
            line_color[x] = e->bg_pal[ci];
            line_valid[x] = 1u;
        }
    }
}

static void render_bg_extended_line(const EngineState *e, int bg, uint16_t *line_color, uint8_t *line_valid) {
    int idx = bg - 2;
    uint16_t cnt = e->bgcnt[bg];
    int is_bmp = (int)((cnt >> 7) & 1u);
    int is_dc16 = (int)((cnt >> 2) & 1u);
    int wrap = (int)((cnt >> 13) & 1u);
    uint32_t sz = (cnt >> 14) & 3u;
    int32_t rx = e->aff_ref_x[idx];
    int32_t ry = e->aff_ref_y[idx];
    int32_t pa = (int32_t)e->aff_pa[idx];
    int32_t pc = (int32_t)e->aff_pc[idx];
    uint32_t x;

    if (!is_bmp) {
        /* 16-bit affine tilemap */
        uint32_t char_base = e->char_step + ((uint32_t)((cnt >> 2) & 0xFu) * 0x4000u);
        uint32_t scr_base  = e->scr_step  + ((uint32_t)((cnt >> 8) & 0x1Fu) * 0x800u);
        uint32_t dim = 128u << sz;
        uint32_t tiles_per_row = dim >> 3;

        for (x = 0; x < NDS_SCREEN_WIDTH; x++, rx += pa, ry += pc) {
            int32_t sx = rx >> 8;
            int32_t sy = ry >> 8;
            if (wrap) {
                sx &= (int32_t)(dim - 1u);
                sy &= (int32_t)(dim - 1u);
            } else if (sx < 0 || sy < 0 || (uint32_t)sx >= dim || (uint32_t)sy >= dim) {
                continue;
            }
            uint32_t tx = (uint32_t)sx >> 3;
            uint32_t ty = (uint32_t)sy >> 3;
            uint32_t map_off = (scr_base + (ty * tiles_per_row + tx) * 2u) & e->bg_vram_mask;
            uint16_t entry = (uint16_t)e->bg_vram[map_off] | ((uint16_t)e->bg_vram[(map_off + 1u) & e->bg_vram_mask] << 8);
            uint32_t tile_id = entry & 0x3FFu;
            uint32_t px = (uint32_t)sx & 7u;
            uint32_t py = (uint32_t)sy & 7u;
            if (entry & 0x400u) px = 7u - px;
            if (entry & 0x800u) py = 7u - py;
            uint32_t tile_off = (char_base + tile_id * 64u + py * 8u + px) & e->bg_vram_mask;
            uint8_t ci = e->bg_vram[tile_off];
            if (ci != 0u) {
                line_color[x] = e->bg_pal[ci];
                line_valid[x] = 1u;
            }
        }
        return;
    }

    /* Bitmap Extended BG (256-color or 16-bit direct RGB555) */
    {
        static const uint32_t bmp_w[4] = { 128u, 256u, 512u, 512u };
        static const uint32_t bmp_h[4] = { 128u, 256u, 256u, 512u };
        uint32_t bw = bmp_w[sz];
        uint32_t bh = bmp_h[sz];
        uint32_t bmp_base = ((uint32_t)((cnt >> 8) & 0x1Fu)) * 0x4000u;

        for (x = 0; x < NDS_SCREEN_WIDTH; x++, rx += pa, ry += pc) {
            int32_t sx = rx >> 8;
            int32_t sy = ry >> 8;
            if (wrap) {
                sx &= (int32_t)(bw - 1u);
                sy &= (int32_t)(bh - 1u);
            } else if (sx < 0 || sy < 0 || (uint32_t)sx >= bw || (uint32_t)sy >= bh) {
                continue;
            }
            if (!is_dc16) {
                uint32_t off = (bmp_base + (uint32_t)sy * bw + (uint32_t)sx) & e->bg_vram_mask;
                uint8_t ci = e->bg_vram[off];
                if (ci != 0u) {
                    line_color[x] = e->bg_pal[ci];
                    line_valid[x] = 1u;
                }
            } else {
                uint32_t off = (bmp_base + ((uint32_t)sy * bw + (uint32_t)sx) * 2u) & e->bg_vram_mask;
                uint16_t px16 = (uint16_t)e->bg_vram[off] | ((uint16_t)e->bg_vram[(off + 1u) & e->bg_vram_mask] << 8);
                if (px16 & 0x8000u) {
                    line_color[x] = px16 & 0x7FFFu;
                    line_valid[x] = 1u;
                }
            }
        }
    }
}

/* ---- Scanline OBJ Renderer (128 OAM entries) ---- */

static const uint8_t k_obj_w[3][4] = {
    {  8, 16, 32, 64 }, /* Square */
    { 16, 32, 32, 64 }, /* Horizontal */
    {  8,  8, 16, 32 }  /* Vertical */
};
static const uint8_t k_obj_h[3][4] = {
    {  8, 16, 32, 64 }, /* Square */
    {  8,  8, 16, 32 }, /* Horizontal */
    { 16, 32, 32, 64 }  /* Vertical */
};

static void render_obj_line(const EngineState *e, int y, ObjPixel *obj_line, uint8_t *obj_win_mask) {
    int i;
    memset(obj_line, 0, sizeof(ObjPixel) * NDS_SCREEN_WIDTH);
    if (e->objwin_en) {
        memset(obj_win_mask, 0, NDS_SCREEN_WIDTH);
    }
    for (i = 0; i < (int)NDS_SCREEN_WIDTH; i++) {
        obj_line[i].prio = 4u;
    }

    for (i = 0; i < 128; i++) {
        uint16_t attr0 = e->oam[i * 4 + 0];
        uint16_t attr1 = e->oam[i * 4 + 1];
        uint16_t attr2 = e->oam[i * 4 + 2];

        uint32_t rs_mode = (attr0 >> 8) & 3u;
        if (rs_mode == 2u) {
            continue; /* OBJ disabled */
        }
        uint32_t shape = (attr0 >> 14) & 3u;
        if (shape == 3u) {
            continue; /* Prohibited shape */
        }
        uint32_t size_idx = (attr1 >> 14) & 3u;
        int w = (int)k_obj_w[shape][size_idx];
        int h = (int)k_obj_h[shape][size_idx];

        int is_affine = (rs_mode & 1u) != 0u;
        int is_double = (rs_mode == 3u);
        int box_w = is_double ? (w * 2) : w;
        int box_h = is_double ? (h * 2) : h;

        int oy = (int)(attr0 & 0xFFu);
        if (oy >= 192) {
            oy -= 256;
        }
        if (y < oy || y >= oy + box_h) {
            continue;
        }

        int ox = (int)(attr1 & 0x1FFu);
        if (ox >= 256) {
            ox -= 512;
        }
        if (ox >= (int)NDS_SCREEN_WIDTH || ox + box_w <= 0) {
            continue;
        }

        uint32_t obj_mode = (attr0 >> 10) & 3u;
        int is_semi = (obj_mode == 1u);
        int is_objwin = (obj_mode == 2u);
        int is_bitmap = (obj_mode == 3u);
        int is_8bpp = (int)((attr0 >> 13) & 1u);
        uint32_t tile_num = attr2 & 0x3FFu;
        uint8_t prio = (uint8_t)((attr2 >> 10) & 3u);
        uint32_t pal_bank = (attr2 >> 12) & 0xFu;

        int16_t pa = 0x100, pb = 0, pc = 0, pd = 0x100;
        if (is_affine) {
            uint32_t aff_idx = (attr1 >> 9) & 0x1Fu;
            pa = (int16_t)e->oam[(aff_idx * 4u + 0u) * 4u + 3u];
            pb = (int16_t)e->oam[(aff_idx * 4u + 1u) * 4u + 3u];
            pc = (int16_t)e->oam[(aff_idx * 4u + 2u) * 4u + 3u];
            pd = (int16_t)e->oam[(aff_idx * 4u + 3u) * 4u + 3u];
        }

        int hflip = (!is_affine) && ((attr1 & 0x1000u) != 0u);
        int vflip = (!is_affine) && ((attr1 & 0x2000u) != 0u);
        int local_y = y - oy;

        int sx_start = (ox < 0) ? -ox : 0;
        int sx_end   = (ox + box_w > (int)NDS_SCREEN_WIDTH) ? ((int)NDS_SCREEN_WIDTH - ox) : box_w;
        int lx;

        for (lx = sx_start; lx < sx_end; lx++) {
            int screen_x = ox + lx;
            int tx, ty;

            if (is_affine) {
                int cx = lx - (box_w >> 1);
                int cy = local_y - (box_h >> 1);
                tx = ((pa * cx + pb * cy) >> 8) + (w >> 1);
                ty = ((pc * cx + pd * cy) >> 8) + (h >> 1);
                if (tx < 0 || tx >= w || ty < 0 || ty >= h) {
                    continue;
                }
            } else {
                tx = hflip ? (w - 1 - lx) : lx;
                ty = vflip ? (h - 1 - local_y) : local_y;
            }

            uint16_t color = 0;
            int opaque = 0;

            if (is_bitmap) {
                if (pal_bank == 0u) {
                    continue; /* Alpha == 0 -> invisible */
                }
                uint32_t bmp_off;
                if (e->obj_bmp_1d) {
                    uint32_t stride_shift = ((e->dispcnt >> 22) & 1u) ? 256u : 128u;
                    bmp_off = tile_num * stride_shift + ((uint32_t)ty * (uint32_t)w + (uint32_t)tx) * 2u;
                } else {
                    uint32_t row_w = ((e->dispcnt >> 5) & 1u) ? 256u : 128u;
                    uint32_t base_x = (tile_num & ((row_w >> 3) - 1u)) * 8u;
                    uint32_t base_y = (tile_num / (row_w >> 3)) * 8u;
                    bmp_off = ((base_y + (uint32_t)ty) * row_w + (base_x + (uint32_t)tx)) * 2u;
                }
                bmp_off &= e->obj_vram_mask;
                uint16_t px16 = (uint16_t)e->obj_vram[bmp_off]
                              | ((uint16_t)e->obj_vram[(bmp_off + 1u) & e->obj_vram_mask] << 8);
                if (px16 & 0x8000u) {
                    color = px16 & 0x7FFFu;
                    opaque = 1;
                }
            } else {
                uint32_t tile_x = (uint32_t)tx >> 3;
                uint32_t tile_y = (uint32_t)ty >> 3;
                uint32_t px = (uint32_t)tx & 7u;
                uint32_t py = (uint32_t)ty & 7u;
                uint32_t addr;

                if (!is_8bpp) {
                    if (e->obj_1d) {
                        uint32_t base_addr = tile_num * e->obj_1d_boundary;
                        addr = base_addr + (tile_y * ((uint32_t)w >> 3) + tile_x) * 32u + py * 4u + (px >> 1);
                    } else {
                        uint32_t t = (tile_num & 0x3FFu) + tile_y * 32u + tile_x;
                        addr = t * 32u + py * 4u + (px >> 1);
                    }
                    uint8_t byte = e->obj_vram[addr & e->obj_vram_mask];
                    uint32_t ci = (px & 1u) ? (uint32_t)(byte >> 4) : (uint32_t)(byte & 0xFu);
                    if (ci != 0u) {
                        color = e->obj_pal[pal_bank * 16u + ci];
                        opaque = 1;
                    }
                } else {
                    if (e->obj_1d) {
                        uint32_t base_addr = tile_num * e->obj_1d_boundary;
                        addr = base_addr + (tile_y * ((uint32_t)w >> 3) + tile_x) * 64u + py * 8u + px;
                    } else {
                        uint32_t t = ((tile_num & 0x3FEu) >> 1) + tile_y * 16u + tile_x;
                        addr = t * 64u + py * 8u + px;
                    }
                    uint8_t ci = e->obj_vram[addr & e->obj_vram_mask];
                    if (ci != 0u) {
                        color = e->obj_pal[ci];
                        opaque = 1;
                    }
                }
            }

            if (!opaque) {
                continue;
            }

            if (is_objwin) {
                if (e->objwin_en) {
                    obj_win_mask[screen_x] = 1u;
                }
                continue;
            }

            /* Earlier OAM index wins on equal priority; lower priority number wins */
            if (prio < obj_line[screen_x].prio) {
                obj_line[screen_x].color = color;
                obj_line[screen_x].prio = prio;
                obj_line[screen_x].valid = 1u;
                obj_line[screen_x].semi_trans = (uint8_t)is_semi;
            }
        }
    }
}

static inline int in_win_range(int v, uint8_t a, uint8_t b) {
    if (a <= b) {
        return (v >= (int)a && v < (int)b);
    }
    return (v >= (int)a || v < (int)b);
}

static void render_engine(int is_sub, uint8_t *fb_out) {
    EngineState e;
    uint32_t *fb32 = (uint32_t *)fb_out;
    uint32_t disp_mode;
    int forced_blank;
    int y;

    init_engine_state(&e, is_sub);
    disp_mode = (e.dispcnt >> 16) & 3u;
    forced_blank = (int)((e.dispcnt >> 7) & 1u);

    /* Display Mode 0 (Display Off) or Forced Blank -> white screen (DS hardware) */
    if (disp_mode == 0u || forced_blank) {
        uint32_t white = 0xFFFFFFFFu;
        uint32_t i;
        for (i = 0; i < NDS_SCREEN_WIDTH * NDS_SCREEN_HEIGHT; i++) {
            fb32[i] = white;
        }
        return;
    }

    /* Display Mode 2 (Main engine direct LCDC VRAM bitmap display) */
    if (!is_sub && disp_mode == 2u) {
        uint32_t bank = (e.dispcnt >> 18) & 3u;
        uint32_t base = bank * 0x20000u;
        uint32_t i;
        for (i = 0; i < NDS_SCREEN_WIDTH * NDS_SCREEN_HEIGHT; i++) {
            uint32_t off = base + i * 2u;
            uint16_t c = 0;
            if (off + 1u < NDS_VRAM_SIZE) {
                c = (uint16_t)g_nds_vram[off] | ((uint16_t)g_nds_vram[off + 1u] << 8);
            }
            c = apply_master_brightness(c & 0x7FFFu, e.master_bright);
            fb32[i] = rgb555_to_rgba8888(c);
        }
        return;
    }

    uint16_t bg_color[4][NDS_SCREEN_WIDTH];
    uint8_t  bg_valid[4][NDS_SCREEN_WIDTH];
    uint8_t  bg3d_rgba[NDS_SCREEN_WIDTH][4];
    ObjPixel obj_line[NDS_SCREEN_WIDTH];
    uint8_t  obj_win[NDS_SCREEN_WIDTH];

    int bg0_is_3d = (!is_sub && e.bg_type[0] == BG_3D);
    int32_t hofs_3d = bg0_is_3d ? gpu3d_get_hoffset() : 0;
    uint16_t disp3dcnt = bg0_is_3d ? io_rd16(e.io, 0x60u) : 0u;

    uint16_t backdrop = e.bg_pal[0] & 0x7FFFu;
    uint32_t bld_mode = (e.bldcnt >> 6) & 3u;
    uint32_t eva = e.bldalpha & 0x1Fu;
    uint32_t evb = (e.bldalpha >> 8) & 0x1Fu;
    uint32_t evy = e.bldy & 0x1Fu;
    if (eva > 16u) eva = 16u;
    if (evb > 16u) evb = 16u;
    if (evy > 16u) evy = 16u;

    int obj_enabled = (int)((e.dispcnt >> 12) & 1u);

    for (y = 0; y < (int)NDS_SCREEN_HEIGHT; y++) {
        int bg;
        int win0_y_in = e.win0_en && in_win_range(y, e.win0_y1, e.win0_y2);
        int win1_y_in = e.win1_en && in_win_range(y, e.win1_y1, e.win1_y2);

        for (bg = 0; bg < 4; bg++) {
            memset(bg_valid[bg], 0, NDS_SCREEN_WIDTH);
            if (!((e.dispcnt >> (8 + bg)) & 1u)) {
                continue;
            }
            switch (e.bg_type[bg]) {
                case BG_TEXT:
                    render_bg_text_line(&e, bg, y, bg_color[bg], bg_valid[bg]);
                    break;
                case BG_AFFINE:
                    render_bg_affine_line(&e, bg, bg_color[bg], bg_valid[bg]);
                    break;
                case BG_EXTENDED:
                    render_bg_extended_line(&e, bg, bg_color[bg], bg_valid[bg]);
                    break;
                case BG_3D:
                    render_bg0_3d_line(y, hofs_3d, bg_color[0], bg_valid[0], bg3d_rgba);
                    break;
                default:
                    break;
            }
        }

        if (obj_enabled) {
            render_obj_line(&e, y, obj_line, obj_win);
        }

        uint32_t *dst_row = &fb32[(uint32_t)y * NDS_SCREEN_WIDTH];
        uint32_t x;
        for (x = 0; x < NDS_SCREEN_WIDTH; x++) {
            uint8_t wmask = 0x3Fu;
            if (e.any_win) {
                if (win0_y_in && in_win_range((int)x, e.win0_x1, e.win0_x2)) {
                    wmask = e.win0_in;
                } else if (win1_y_in && in_win_range((int)x, e.win1_x1, e.win1_x2)) {
                    wmask = e.win1_in;
                } else if (e.objwin_en && obj_enabled && obj_win[x]) {
                    wmask = e.win_obj;
                } else {
                    wmask = e.win_out;
                }
            }

            /* Priority-sort top two pixels (lower prio value = closer to viewer;
             * at equal prio: OBJ < BG0 < BG1 < BG2 < BG3 < Backdrop). */
            uint16_t top1_col = backdrop;
            uint8_t  top1_layer = LAYER_BD;
            uint8_t  top1_semi = 0u;
            uint16_t top2_col = backdrop;
            uint8_t  top2_layer = LAYER_BD;
            int found = 0;
            int p;

            for (p = 0; p < 4 && found < 2; p++) {
                if (obj_enabled && (wmask & (1u << LAYER_OBJ)) && obj_line[x].valid && obj_line[x].prio == (uint8_t)p) {
                    if (found == 0) {
                        top1_col = obj_line[x].color & 0x7FFFu;
                        top1_layer = LAYER_OBJ;
                        top1_semi = obj_line[x].semi_trans;
                    } else {
                        top2_col = obj_line[x].color & 0x7FFFu;
                        top2_layer = LAYER_OBJ;
                    }
                    found++;
                    if (found == 2) break;
                }
                for (bg = 0; bg < 4 && found < 2; bg++) {
                    if ((wmask & (1u << bg)) && bg_valid[bg][x] && e.bg_prio[bg] == p) {
                        if (found == 0) {
                            top1_col = bg_color[bg][x] & 0x7FFFu;
                            top1_layer = (uint8_t)bg;
                            top1_semi = 0u;
                        } else {
                            top2_col = bg_color[bg][x] & 0x7FFFu;
                            top2_layer = (uint8_t)bg;
                        }
                        found++;
                    }
                }
            }

            int target2 = (int)((e.bldcnt >> (8u + top2_layer)) & 1u);

            if (bg0_is_3d && top1_layer == LAYER_BG0) {
                /* Preserve full 8-bit RGB precision for 3D Gouraud shading */
                uint32_t r = bg3d_rgba[x][0];
                uint32_t g = bg3d_rgba[x][1];
                uint32_t b = bg3d_rgba[x][2];
                uint32_t a = bg3d_rgba[x][3];

                uint32_t r2 = ((top2_col & 0x1Fu) << 3) | ((top2_col & 0x1Fu) >> 2);
                uint32_t g2 = (((top2_col >> 5) & 0x1Fu) << 3) | (((top2_col >> 5) & 0x1Fu) >> 2);
                uint32_t b2 = (((top2_col >> 10) & 0x1Fu) << 3) | (((top2_col >> 10) & 0x1Fu) >> 2);

                /* On DS hardware, partial-alpha 3D pixels (AA edge coverage or translucent
                 * polygons) blend smoothly over the underlying 2D layer when DISP3DCNT
                 * enables Alpha-Blending (bit 3) or Anti-Aliasing (bit 4), or BLDCNT target2. */
                int did_3d_alpha = 0;
                if (a < 255u && (target2 || (disp3dcnt & 0x18u))) {
                    uint32_t inv_a = 255u - a;
                    r = (r * a + r2 * inv_a + 127u) / 255u;
                    g = (g * a + g2 * inv_a + 127u) / 255u;
                    b = (b * a + b2 * inv_a + 127u) / 255u;
                    did_3d_alpha = 1;
                }
                if ((wmask & 0x20u) && bld_mode != 0u) {
                    int target1 = (int)((e.bldcnt >> LAYER_BG0) & 1u);
                    if (target1) {
                        if (bld_mode == 1u && target2 && !did_3d_alpha) {
                            r = (r * eva + r2 * evb) >> 4;
                            g = (g * eva + g2 * evb) >> 4;
                            b = (b * eva + b2 * evb) >> 4;
                        } else if (bld_mode == 2u) {
                            r += ((255u - r) * evy) >> 4;
                            g += ((255u - g) * evy) >> 4;
                            b += ((255u - b) * evy) >> 4;
                        } else if (bld_mode == 3u) {
                            r -= (r * evy) >> 4;
                            g -= (g * evy) >> 4;
                            b -= (b * evy) >> 4;
                        }
                    }
                }
                dst_row[x] = apply_master_brightness_rgba(r, g, b, e.master_bright);
                continue;
            }

            uint16_t final_c = top1_col;
            if (top1_semi && target2) {
                final_c = apply_alpha_blend(top1_col, top2_col, eva, evb);
            } else if ((wmask & 0x20u) && bld_mode != 0u) {
                int target1 = (int)((e.bldcnt >> top1_layer) & 1u);
                if (target1) {
                    if (bld_mode == 1u && target2) {
                        final_c = apply_alpha_blend(top1_col, top2_col, eva, evb);
                    } else if (bld_mode == 2u) {
                        final_c = apply_bright_inc(top1_col, evy);
                    } else if (bld_mode == 3u) {
                        final_c = apply_bright_dec(top1_col, evy);
                    }
                }
            }

            final_c = apply_master_brightness(final_c, e.master_bright);
            dst_row[x] = rgb555_to_rgba8888(final_c);
        }

        /* Advance affine BG2/BG3 internal reference coordinates per scanline */
        e.aff_ref_x[0] += e.aff_pb[0];
        e.aff_ref_y[0] += e.aff_pd[0];
        e.aff_ref_x[1] += e.aff_pb[1];
        e.aff_ref_y[1] += e.aff_pd[1];
    }
}

void ppu2d_render_frame(void) {
    render_engine(0, g_fb_main);
    render_engine(1, g_fb_sub);
}
