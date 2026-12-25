/* HLE NitroSystem NNS_G2d — Real NFTR font unpacker, CharCanvas text blitter,
 * NCER/NANR binary unpackers, CellAnimation, and OAM manager writing to `g_nds_oam`.
 */

#include "nds_mmio.h"
#include "glyph_surface.h"
#include "render_view.h"
#include <stdint.h>
#include <string.h>

extern const uint32_t data_020c7d20[];

static inline uint16_t rd16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static inline uint32_t rd32(const uint8_t *p) {
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

/* ---- Generic Nitro Binary Block Finder ---- */

typedef struct {
    uint8_t  pad0[0x0c];
    uint16_t headerSize;
    uint16_t dataBlocks;
} NnsBinFileHdr;

typedef struct {
    uint32_t kind;
    uint32_t size;
} NnsBinBlkHdr;

void *NNS_G2dFindBinaryBlock(const void *hdr_ptr, uint32_t kind) {
    const NnsBinFileHdr *hdr = (const NnsBinFileHdr *)hdr_ptr;
    const uint8_t *p;
    uint16_t i;
    if (!hdr) {
        return 0;
    }
    p = (const uint8_t *)hdr + hdr->headerSize;
    for (i = 0; i < hdr->dataBlocks; i++) {
        const NnsBinBlkHdr *blk = (const NnsBinBlkHdr *)p;
        if (blk->kind == kind) {
            return (void *)blk;
        }
        if (blk->size < 8u) {
            break;
        }
        p += blk->size;
    }
    return 0;
}

/* ---- CharCode Decoders (referenced by web_relocs.c into data_020c7d20) ---- */

uint16_t NNSi_G2dGetCharCodeByte(const uint8_t **cursor) {
    uint16_t c = **cursor;
    (*cursor)++;
    return c;
}

uint16_t NNSi_G2dGetCharCodeSJIS(const uint8_t **cursor) {
    uint8_t c0 = *(*cursor)++;
    if ((c0 >= 0x81u && c0 <= 0x9Fu) || (c0 >= 0xE0u && c0 <= 0xFCu)) {
        uint8_t c1 = *(*cursor)++;
        return (uint16_t)(((uint16_t)c0 << 8) | c1);
    }
    return (uint16_t)c0;
}

uint16_t NNSi_G2dGetCharCodeUTF16(const uint16_t **cursor) {
    uint16_t c = **cursor;
    (*cursor)++;
    return c;
}

uint16_t NNSi_G2dGetCharCodeUTF8(const uint8_t **cursor) {
    const uint8_t *p = *cursor;
    uint8_t b0 = *p++;
    uint32_t cp = b0;
    if ((b0 & 0x80u) == 0u) {
        cp = b0;
    } else if ((b0 & 0xE0u) == 0xC0u) {
        cp = ((uint32_t)(b0 & 0x1Fu) << 6) | (uint32_t)(*p++ & 0x3Fu);
    } else if ((b0 & 0xF0u) == 0xE0u) {
        uint8_t b1 = *p++;
        uint8_t b2 = *p++;
        cp = ((uint32_t)(b0 & 0x0Fu) << 12) | ((uint32_t)(b1 & 0x3Fu) << 6) | (uint32_t)(b2 & 0x3Fu);
    }
    *cursor = p;
    return (uint16_t)cp;
}

/* ---- NFTR Binary Font Unpacker & Lookup ---- */

void NNS_G2dFontInitAuto(void *ctx_ptr, void *resource) {
    RangeContext *ctx = (RangeContext *)ctx_ptr;
    uint8_t *base = (uint8_t *)resource;
    uint16_t hdr_sz, blocks, i;
    uint32_t pos;
    uint8_t *finf_body = 0;

    if (!ctx || !base) {
        return;
    }
    memset(ctx, 0, sizeof(*ctx));

    hdr_sz = rd16(base + 0x0Cu);
    blocks = rd16(base + 0x0Eu);
    pos = hdr_sz;

    for (i = 0; i < blocks; i++) {
        uint32_t kind = rd32(base + pos);
        uint32_t sz = rd32(base + pos + 4u);
        if (kind == 0x46494E46u || kind == 0x464E4946u) { /* 'FINF' / 'FNIF' */
            finf_body = base + pos + 8u;
            break;
        }
        if (sz < 8u) break;
        pos += sz;
    }

    if (!finf_body) {
        return;
    }

    /* Resolve relative offsets inside FINF (and CWDH/CMAP chains) in-place once.
     * FINF body layout (matches RangeHeader & TextFontHeader):
     *   +0x00 u8 fontType, +0x01 u8 linefeed, +0x02 u16 alterCharIndex
     *   +0x04..+0x06 defaultWidth (3 bytes), +0x07 u8 encoding
     *   +0x08 u32 pGlyph   (relative to file base when < 0x01000000)
     *   +0x0C u32 pWidth   (relative to file base -> Range1 chain)
     *   +0x10 u32 pMap     (relative to file base -> Range2 chain)
     */
    {
        uint32_t *w = (uint32_t *)finf_body;
        uintptr_t file_base = (uintptr_t)base;
        uint32_t off_glyph = w[2];
        uint32_t off_width = w[3];
        uint32_t off_map   = w[4];

        if (off_glyph != 0u && off_glyph < 0x00800000u) {
            w[2] = (uint32_t)(file_base + off_glyph);
        }
        if (off_width != 0u && off_width < 0x00800000u) {
            uint32_t cur = off_width;
            w[3] = (uint32_t)(file_base + cur);
            while (cur != 0u && cur < 0x00800000u) {
                uint32_t *cw = (uint32_t *)(file_base + cur);
                uint32_t nxt = cw[1];
                if (nxt != 0u && nxt < 0x00800000u) {
                    cw[1] = (uint32_t)(file_base + nxt);
                    cur = nxt;
                } else {
                    break;
                }
            }
        }
        if (off_map != 0u && off_map < 0x00800000u) {
            uint32_t cur = off_map;
            w[4] = (uint32_t)(file_base + cur);
            while (cur != 0u && cur < 0x00800000u) {
                uint32_t *cm = (uint32_t *)(file_base + cur);
                uint32_t nxt = cm[2];
                if (nxt != 0u && nxt < 0x00800000u) {
                    cm[2] = (uint32_t)(file_base + nxt);
                    cur = nxt;
                } else {
                    break;
                }
            }
        }
    }

    ctx->header = (RangeHeader *)finf_body;
    ctx->unknown08 = 0; /* NFTR v1.1 -> stride 3 */
    ctx->stride = 3;
    {
        uint8_t encoding = finf_body[7] & 3u;
        ctx->unknown04 = data_020c7d20[encoding];
    }
}

static uint16_t find_glyph_in_map(const Range2 *r, uint32_t code) {
    uint16_t idx = (uint16_t)(code - r->first);
    if (r->kind == 0u) { /* DIRECT */
        return (uint16_t)(r->payload[0] + idx);
    }
    if (r->kind == 1u) { /* TABLE */
        return r->payload[idx];
    }
    if (r->kind == 2u) { /* SCAN */
        uint16_t count = r->payload[0];
        uint16_t i;
        for (i = 0; i < count; i++) {
            uint16_t key = r->payload[1u + i * 2u];
            if (key == (uint16_t)code) {
                return r->payload[1u + i * 2u + 1u];
            }
        }
    }
    return 0xFFFFu;
}

uint16_t NNS_G2dFontFindGlyphIndex(RangeContext *context, uint32_t code) {
    Range2 *r;
    if (!context || !context->header) {
        return 0xFFFFu;
    }
    r = context->header->remaps;
    while (r) {
        if (r->first <= code && code <= r->last) {
            uint16_t g = find_glyph_in_map(r, code);
            if (g != 0xFFFFu) {
                return g;
            }
        }
        r = r->next;
    }
    return 0xFFFFu;
}

void *NNS_G2dFontGetCharWidthsFromIndex(RangeContext *context, uint32_t index) {
    Range1 *r;
    if (!context || !context->header) {
        static uint8_t fallback_w[4] = { 0, 8, 8, 0 };
        return fallback_w;
    }
    r = context->header->ranges;
    while (r) {
        if (r->first <= index && index <= r->last) {
            return (void *)(r->data + (uint32_t)context->stride * (index - r->first));
        }
        r = r->next;
    }
    return (void *)context->header->fallback;
}

/* ---- CharCanvas (BG / OBJ2D) ---- */

static inline uint32_t read_msb_bits(const uint8_t *buf, uint32_t bit_pos, int bpp) {
    uint32_t byte_idx = bit_pos >> 3;
    uint32_t bit_in_byte = bit_pos & 7u;
    uint32_t rem = 8u - bit_in_byte;
    uint32_t mask = (1u << bpp) - 1u;
    if ((uint32_t)bpp <= rem) {
        return ((uint32_t)buf[byte_idx] >> (rem - (uint32_t)bpp)) & mask;
    } else {
        uint32_t need_next = (uint32_t)bpp - rem;
        uint32_t hi = ((uint32_t)buf[byte_idx] & ((1u << rem) - 1u)) << need_next;
        uint32_t lo = (uint32_t)buf[byte_idx + 1u] >> (8u - need_next);
        return (hi | lo) & mask;
    }
}

static void hle_canvas_clear(void *surface_ptr, int color) {
    Surface *s = (Surface *)surface_ptr;
    uint32_t char_bytes;
    uint32_t row_stride_tiles;
    uint8_t fill;
    int ty;
    if (!s || !s->buffer || s->width <= 0 || s->height <= 0) {
        return;
    }
    char_bytes = (s->format == 4u) ? 32u : 64u;
    row_stride_tiles = (s->unit_bytes > 0u) ? s->unit_bytes : (uint32_t)s->width;
    fill = (s->format == 4u)
        ? (uint8_t)(((color & 0xFu) << 4) | (color & 0xFu))
        : (uint8_t)(color & 0xFFu);
    if (row_stride_tiles == (uint32_t)s->width) {
        memset(s->buffer, fill, (size_t)s->width * (size_t)s->height * char_bytes);
    } else {
        uint8_t *base = (uint8_t *)s->buffer;
        for (ty = 0; ty < s->height; ty++) {
            memset(base + (size_t)ty * row_stride_tiles * char_bytes, fill, (size_t)s->width * char_bytes);
        }
    }
}

static void hle_canvas_clear_area(void *surface_ptr, int color, int x, int y, int w, int h) {
    Surface *s = (Surface *)surface_ptr;
    int px, py;
    int stride_tiles;
    if (!s || !s->buffer || w <= 0 || h <= 0) {
        return;
    }
    stride_tiles = (s->unit_bytes > 0u) ? (int)s->unit_bytes : s->width;
    int max_x = s->width * 8;
    int max_y = s->height * 8;
    for (py = y; py < y + h; py++) {
        if (py < 0 || py >= max_y) continue;
        for (px = x; px < x + w; px++) {
            if (px < 0 || px >= max_x) continue;
            int tx = px >> 3;
            int ty = py >> 3;
            int tile_idx = ty * stride_tiles + tx;
            int lx = px & 7;
            int ly = py & 7;
            uint8_t *base = (uint8_t *)s->buffer;
            if (s->format == 4u) {
                uint8_t *b = &base[tile_idx * 32 + ly * 4 + (lx >> 1)];
                if (lx & 1) {
                    *b = (uint8_t)((*b & 0x0Fu) | ((color & 0xFu) << 4));
                } else {
                    *b = (uint8_t)((*b & 0xF0u) | (color & 0xFu));
                }
            } else {
                base[tile_idx * 64 + ly * 8 + lx] = (uint8_t)(color & 0xFFu);
            }
        }
    }
}

static void hle_canvas_draw_glyph_1d(Surface *s, RangeContext *font, int x, int y, uint32_t color, GlyphPair *gp) {
    FontView *fv;
    GlyphData *gd;
    int cell_w, gw, gh, bpp;
    int stride_tiles;
    const uint8_t *bits;
    uint32_t row_bits;
    int py, px;

    if (!s || !s->buffer || !font || !font->header || !gp || !gp->image || !gp->metrics) {
        return;
    }
    fv = (FontView *)font->header;
    gd = fv->glyphs;
    if (!gd) {
        return;
    }
    cell_w = (int)((const uint8_t *)gd)[0];
    gh     = (int)((const uint8_t *)gd)[1];
    bpp    = (int)((const uint8_t *)gd)[6];
    gw     = (int)gp->metrics->width;
    if (cell_w <= 0 || gw <= 0 || gh <= 0 || bpp <= 0 || bpp > 8) {
        return;
    }
    if (gw > cell_w) {
        gw = cell_w;
    }
    bits = gp->image;
    stride_tiles = (s->unit_bytes > 0u) ? (int)s->unit_bytes : s->width;
    row_bits = (uint32_t)cell_w * (uint32_t)bpp;
    int max_x = s->width * 8;
    int max_y = s->height * 8;

    for (py = 0; py < gh; py++) {
        int dy = y + py;
        uint32_t row_start = (uint32_t)py * row_bits;
        if (dy < 0 || dy >= max_y) {
            continue;
        }
        for (px = 0; px < gw; px++) {
            uint32_t val = read_msb_bits(bits, row_start + (uint32_t)px * (uint32_t)bpp, bpp);
            if (val == 0u) {
                continue;
            }
            int dx = x + px;
            if (dx < 0 || dx >= max_x) {
                continue;
            }
            int tx = dx >> 3;
            int ty = dy >> 3;
            int tile_idx = ty * stride_tiles + tx;
            int lx = dx & 7;
            int ly = dy & 7;
            uint32_t c = (color + val - 1u) & 0xFFu;
            uint8_t *base = (uint8_t *)s->buffer;
            if (s->format == 4u) {
                uint8_t *b = &base[tile_idx * 32 + ly * 4 + (lx >> 1)];
                if (lx & 1) {
                    *b = (uint8_t)((*b & 0x0Fu) | ((c & 0xFu) << 4));
                } else {
                    *b = (uint8_t)((*b & 0xF0u) | (c & 0xFu));
                }
            } else {
                base[tile_idx * 64 + ly * 8 + lx] = (uint8_t)c;
            }
        }
    }
}

void NNS_G2dCharCanvasInitForBG(void *surface_ptr, void *buffer, int width, int height, int format) {
    Surface *s = (Surface *)surface_ptr;
    if (!s) {
        return;
    }
    s->buffer = buffer;
    s->width = width;
    s->height = height;
    /* NitroSystem NNSG2dCharaColorMode: 4 = 16-color (4bpp), 8 = 256-color (8bpp) */
    s->format = (uint8_t)((format == 8) ? 8u : 4u);
    s->unit_bytes = (uint32_t)width;
    s->draw = hle_canvas_draw_glyph_1d;
    s->callback18 = (SurfaceCallback)hle_canvas_clear;
    s->callback1c = (SurfaceCallback)hle_canvas_clear_area;
}

void NNS_G2dCharCanvasInitForOBJ1D(void *surface_ptr, void *charBase, int w, int h, int bpp) {
    Surface *s = (Surface *)surface_ptr;
    NNS_G2dCharCanvasInitForBG(surface_ptr, charBase, w, h, bpp);
    if (s) {
        /* Matches upstream NitroSystem NNS_G2dCharCanvasInitForOBJ2D (32 tiles/row 4bpp, 16 tiles/row 8bpp) */
        s->unit_bytes = (s->format == 4u) ? 32u : 16u;
    }
}

int NNS_G2dCharCanvasDrawChar(void *surface_ptr, void *font_ptr, int x, int y, uint32_t color, uint16_t ch) {
    Surface *s = (Surface *)surface_ptr;
    RangeContext *font = (RangeContext *)font_ptr;
    FontView *fv;
    GlyphData *gd;
    uint16_t idx;
    GlyphMetrics *metrics;
    GlyphPair gp;

    if (!s || !font || !font->header) {
        return 0;
    }
    fv = (FontView *)font->header;
    gd = fv->glyphs;
    if (!gd) {
        return 0;
    }

    idx = NNS_G2dFontFindGlyphIndex(font, ch);
    if (idx == 0xFFFFu) {
        idx = fv->default_glyph;
    }
    metrics = (GlyphMetrics *)NNS_G2dFontGetCharWidthsFromIndex(font, idx);
    gp.metrics = metrics;
    gp.image = gd->data + (uint32_t)idx * (uint32_t)gd->stride;

    if (s->draw) {
        s->draw(s, font, x + metrics->left, y, color, &gp);
    }
    return (int)metrics->advance;
}

void NNS_G2dMapScrToCharText(void *scnBase, int areaW, int areaH, int areaLeft, int areaTop, int scnWidth, uint32_t charNo, uint32_t cplt) {
    uint16_t *scr = (uint16_t *)scnBase;
    int y, x;
    uint32_t c = charNo;
    if (!scr || scnWidth <= 0) {
        return;
    }
    for (y = 0; y < areaH; y++) {
        for (x = 0; x < areaW; x++) {
            int tx = areaLeft + x;
            int ty = areaTop + y;
            int idx;
            if (scnWidth == 64 && tx >= 32) {
                idx = 1024 + ty * 32 + (tx - 32);
            } else {
                idx = ty * 32 + tx;
            }
            scr[idx] = (uint16_t)((c & 0x03FFu) | ((cplt & 0xFu) << 12));
            c++;
        }
    }
}

/* ---- NCER / NANR Binary Unpackers ---- */

typedef struct {
    uint32_t result;
    uint16_t frames;
    uint16_t pad6;
} NnsAnimFrame;

typedef struct {
    uint16_t      numFrames;
    uint16_t      loopStartFrameIdx;
    uint32_t      animType;
    uint32_t      playMode;
    NnsAnimFrame *pFrameArray;
} NnsAnimSeq;

typedef struct {
    uint16_t      numSequences;
    uint16_t      numTotalFrames;
    NnsAnimSeq   *pSequenceArrayHead;
    NnsAnimFrame *pFrameArrayHead;
    uint8_t      *pAnimContents;
} NnsAnimBank;

typedef struct {
    uint16_t numOAMAttrs;
    uint16_t cellAttr;
    uint32_t pOamArray;
} NnsCellData8;

typedef struct {
    uint16_t numOAMAttrs;
    uint16_t cellAttr;
    uint32_t pOamArray;
    int16_t  maxX, maxY, minX, minY;
} NnsCellData16;

typedef struct {
    uint32_t f0;
    uint32_t f4;
} NnsCellExtAttr;

typedef struct {
    uint16_t        numCells;
    uint16_t        cellBankAttr;
    void           *pCellDataArrayHead;
    uint32_t        mappingMode;
    NnsCellExtAttr *pExtendedData;
} NnsCellBank;

void NNS_G2dUnpackNCER(void *bank_ptr) {
    NnsCellBank *bank = (NnsCellBank *)bank_ptr;
    uint16_t i;
    uint8_t *oam_base;
    if (!bank) {
        return;
    }
    bank->pCellDataArrayHead = (void *)((uintptr_t)bank->pCellDataArrayHead + (uintptr_t)bank);
    if (bank->cellBankAttr & 1u) {
        oam_base = (uint8_t *)((NnsCellData16 *)bank->pCellDataArrayHead + bank->numCells);
    } else {
        oam_base = (uint8_t *)((NnsCellData8 *)bank->pCellDataArrayHead + bank->numCells);
    }
    for (i = 0; i < bank->numCells; i++) {
        NnsCellData8 *cell = (bank->cellBankAttr & 1u)
            ? (NnsCellData8 *)((NnsCellData16 *)bank->pCellDataArrayHead + i)
            : ((NnsCellData8 *)bank->pCellDataArrayHead + i);
        cell->pOamArray = cell->pOamArray + (uint32_t)(uintptr_t)oam_base;
    }
    if (bank->pExtendedData) {
        bank->pExtendedData = (NnsCellExtAttr *)((uintptr_t)bank->pExtendedData + (uintptr_t)bank);
        bank->pExtendedData->f4 += (uint32_t)(uintptr_t)bank->pExtendedData;
    }
}

void NNS_G2dUnpackNANR(void *bank_ptr) {
    NnsAnimBank *bank = (NnsAnimBank *)bank_ptr;
    uint16_t i, j;
    if (!bank) {
        return;
    }
    bank->pSequenceArrayHead = (NnsAnimSeq *)((uintptr_t)bank->pSequenceArrayHead + (uintptr_t)bank);
    bank->pFrameArrayHead    = (NnsAnimFrame *)((uintptr_t)bank->pFrameArrayHead + (uintptr_t)bank);
    bank->pAnimContents      = (uint8_t *)((uintptr_t)bank->pAnimContents + (uintptr_t)bank);

    for (i = 0; i < bank->numSequences; i++) {
        NnsAnimSeq *seq = &bank->pSequenceArrayHead[i];
        seq->pFrameArray = (NnsAnimFrame *)((uint8_t *)bank->pFrameArrayHead + (uintptr_t)seq->pFrameArray);
        for (j = 0; j < seq->numFrames; j++) {
            seq->pFrameArray[j].result = (uint32_t)((uintptr_t)bank->pAnimContents + seq->pFrameArray[j].result);
        }
    }
}

/* ---- Cell Animation ---- */

typedef struct {
    NnsAnimFrame *pCurrent;
    int32_t       bReverse;
    int32_t       bActive;
    uint32_t      currentTime;
    int32_t       speed;
    uint32_t      overloadedMode;
    NnsAnimSeq   *pAnimSequence;
    uint32_t      cb_pad[4];
} NnsAnimCtrl;

typedef struct {
    NnsAnimCtrl   animCtrl;       /* +0x00 .. +0x2B */
    void         *pCurrentCell;   /* +0x2C */
    NnsCellBank  *pCellDataBank;  /* +0x30 */
    uint32_t      rest[8];
} NnsCellAnim;

static void update_cell_anim_cur_cell(NnsCellAnim *ca) {
    NnsCellBank *bank;
    uint16_t cell_idx = 0;
    if (!ca || !ca->pCellDataBank) {
        return;
    }
    bank = ca->pCellDataBank;
    if (ca->animCtrl.pCurrent && ca->animCtrl.pCurrent->result) {
        cell_idx = *(uint16_t *)(uintptr_t)ca->animCtrl.pCurrent->result;
    }
    if (cell_idx < bank->numCells) {
        ca->pCurrentCell = (bank->cellBankAttr & 1u)
            ? (void *)((NnsCellData16 *)bank->pCellDataArrayHead + cell_idx)
            : (void *)((NnsCellData8 *)bank->pCellDataArrayHead + cell_idx);
    }
}

void NNS_G2dInitCellAnimation(PanelInstance *inst_ptr, PanelRecord *seq_ptr, void *cell_bank_ptr) {
    NnsCellAnim *ca = (NnsCellAnim *)inst_ptr;
    NnsAnimSeq *seq = (NnsAnimSeq *)seq_ptr;
    if (!ca) {
        return;
    }
    memset(ca, 0, sizeof(PanelInstance));
    ca->animCtrl.bActive = 1;
    ca->animCtrl.speed = 0x1000;
    ca->animCtrl.pAnimSequence = seq;
    if (seq && seq->pFrameArray && seq->numFrames > 0) {
        ca->animCtrl.pCurrent = &seq->pFrameArray[seq->loopStartFrameIdx < seq->numFrames ? seq->loopStartFrameIdx : 0];
    }
    ca->pCellDataBank = (NnsCellBank *)cell_bank_ptr;
    update_cell_anim_cur_cell(ca);
}

/* In Brain Age decomp, NNS_G2dSetCellAnimationCurrentFrame(inst, 0x1000) is
 * NitroSystem's NNS_G2dTickCellAnimation(pCellAnim, fx32 time) advancing the
 * animation clock by |FX_Mul(speed, time)| (matching upstream nns_0208906c.c).
 */
void NNS_G2dSetCellAnimationCurrentFrame(void *inst_ptr, int time_fx32) {
    NnsCellAnim *ca = (NnsCellAnim *)inst_ptr;
    NnsAnimSeq *seq;
    int32_t cur_idx;
    int32_t start_idx;
    int32_t delta;
    int guard = 0;
    if (!ca || !ca->animCtrl.pAnimSequence || ca->animCtrl.bActive != 1) {
        return;
    }
    seq = ca->animCtrl.pAnimSequence;
    if (!seq->pFrameArray || seq->numFrames == 0u) {
        return;
    }
    start_idx = (seq->loopStartFrameIdx < seq->numFrames) ? (int32_t)seq->loopStartFrameIdx : 0;
    if (!ca->animCtrl.pCurrent || ca->animCtrl.pCurrent < seq->pFrameArray ||
        ca->animCtrl.pCurrent >= seq->pFrameArray + seq->numFrames) {
        ca->animCtrl.pCurrent = &seq->pFrameArray[start_idx];
    }
    cur_idx = (int32_t)(ca->animCtrl.pCurrent - seq->pFrameArray);

    /* Match upstream: delta = abs(FX_Mul(pAnimCtrl->speed, time_fx32)) */
    delta = (int32_t)(((int64_t)ca->animCtrl.speed * (int64_t)time_fx32 + 0x800LL) >> 12);
    if (delta < 0) delta = -delta;

    if (delta > 0) {
        ca->animCtrl.currentTime += (uint32_t)delta;
        while (ca->animCtrl.bActive == 1 && guard++ < 32) {
            uint32_t dur_frames = seq->pFrameArray[cur_idx].frames;
            uint32_t dur_fx = (dur_frames > 0u ? dur_frames : 1u) << 12;
            if (ca->animCtrl.currentTime < dur_fx) {
                break;
            }
            ca->animCtrl.currentTime -= dur_fx;

            int forward = ((ca->animCtrl.speed > 0) ^ (ca->animCtrl.bReverse != 0)) ? 1 : 0;
            if (forward) {
                cur_idx++;
                if (cur_idx >= (int32_t)seq->numFrames) {
                    if (seq->playMode == 2u) { /* FORWARD_LOOP */
                        cur_idx = start_idx;
                    } else if (seq->playMode == 3u || seq->playMode == 4u) { /* REVERSE / REVERSE_LOOP (ping-pong) */
                        ca->animCtrl.bReverse = !ca->animCtrl.bReverse;
                        cur_idx = (seq->numFrames >= 2u) ? ((int32_t)seq->numFrames - 2) : 0;
                    } else { /* FORWARD once */
                        cur_idx = (int32_t)seq->numFrames - 1;
                        ca->animCtrl.bActive = 0;
                        ca->animCtrl.currentTime = 0;
                        break;
                    }
                }
            } else {
                cur_idx--;
                if (cur_idx < start_idx) {
                    if (seq->playMode == 4u) { /* REVERSE_LOOP */
                        ca->animCtrl.bReverse = !ca->animCtrl.bReverse;
                        cur_idx = (start_idx + 1 < (int32_t)seq->numFrames) ? (start_idx + 1) : start_idx;
                    } else { /* REVERSE once */
                        cur_idx = start_idx;
                        ca->animCtrl.bActive = 0;
                        ca->animCtrl.currentTime = 0;
                        break;
                    }
                }
            }
        }
        ca->animCtrl.pCurrent = &seq->pFrameArray[cur_idx];
    }
    update_cell_anim_cur_cell(ca);
}

/* ---- OAM Manager (backed by virtual g_nds_oam) ---- */

typedef struct {
    int      in_use;
    void    *key;
    uint32_t engine; /* 0 = Main, 1 = Sub, 2 = SoftwareEmulation */
    int      oam_count;
    int      affine_count;
    uint16_t oam_buf[128 * 4];
} OamMgrState;

#define MAX_OAM_MGRS 64
static OamMgrState g_oam_mgrs[MAX_OAM_MGRS];
static int g_oam_evict_cursor = 0;

void hle_g2d_reset(void) {
    memset(g_oam_mgrs, 0, sizeof(g_oam_mgrs));
    g_oam_evict_cursor = 0;
}

static OamMgrState *find_oam_mgr(void *key) {
    int i;
    for (i = 0; i < MAX_OAM_MGRS; i++) {
        if (g_oam_mgrs[i].in_use && g_oam_mgrs[i].key == key) {
            return &g_oam_mgrs[i];
        }
    }
    return 0;
}

void NNS_G2dInitOamManagerModule(void) {
    /* One-time module init in NitroSystem; must NOT wipe existing OAM managers
     * owned by concurrent SpriteGroups (e.g., DocDialog + parent Scene).
     */
}

void NNS_G2dGetNewOamManagerInstance(uint32_t mgr_ptr, int from, int to, int affFrom, int affTo, uint32_t type) {
    void *key = (void *)(uintptr_t)mgr_ptr;
    OamMgrState *m = find_oam_mgr(key);
    int i;
    (void)from; (void)to; (void)affFrom; (void)affTo;
    if (!m) {
        for (i = 0; i < MAX_OAM_MGRS; i++) {
            if (!g_oam_mgrs[i].in_use) {
                m = &g_oam_mgrs[i];
                break;
            }
        }
    }
    if (!m) {
        m = &g_oam_mgrs[g_oam_evict_cursor];
        g_oam_evict_cursor = (g_oam_evict_cursor + 1) % MAX_OAM_MGRS;
    }
    memset(m, 0, sizeof(*m));
    m->in_use = 1;
    m->key = key;
    m->engine = type;
    for (i = 0; i < 128; i++) {
        m->oam_buf[i * 4 + 0] = 0x0200u; /* OBJ disabled */
    }
}

void NNS_G2dResetOamManagerBuffer(void *mgr_ptr) {
    OamMgrState *m = find_oam_mgr(mgr_ptr);
    int i;
    if (!m) {
        return;
    }
    m->oam_count = 0;
    m->affine_count = 0;
    for (i = 0; i < 128; i++) {
        m->oam_buf[i * 4 + 0] = 0x0200u; /* OBJ disabled */
        m->oam_buf[i * 4 + 1] = 0;
        m->oam_buf[i * 4 + 2] = 0;
    }
}

RenderInt NNS_G2dEntryOamManagerAffine(PanelManager *mgr_ptr, RenderMatrix *mtx) {
    OamMgrState *m = find_oam_mgr((void *)mgr_ptr);
    int idx;
    if (!m || !mtx || m->affine_count >= 32) {
        return -1;
    }
    idx = m->affine_count++;
    m->oam_buf[(idx * 4 + 0) * 4 + 3] = (uint16_t)(mtx->m00 >> 4);
    m->oam_buf[(idx * 4 + 1) * 4 + 3] = (uint16_t)(mtx->m01 >> 4);
    m->oam_buf[(idx * 4 + 2) * 4 + 3] = (uint16_t)(mtx->m10 >> 4);
    m->oam_buf[(idx * 4 + 3) * 4 + 3] = (uint16_t)(mtx->m11 >> 4);
    return idx;
}

void NNS_G2dSetOamManagerAffine(int mgr_ptr, RenderMatrix *mtx, uint32_t idx) {
    int i;
    if (!mtx || idx >= 32u) {
        return;
    }
    /* NitroSystem NNS_G2dSetOamManagerAffine takes engine type (0 = Main, 1 = Sub)
     * as its first argument (matching ARM9 func_02089718), updating that engine's
     * shared OAM affine buffer. Support direct manager-pointer callers as fallback. */
    if (mgr_ptr == 0 || mgr_ptr == 1) {
        for (i = 0; i < MAX_OAM_MGRS; i++) {
            if (g_oam_mgrs[i].in_use && g_oam_mgrs[i].engine == (uint32_t)mgr_ptr) {
                g_oam_mgrs[i].oam_buf[(idx * 4u + 0u) * 4u + 3u] = (uint16_t)(mtx->m00 >> 4);
                g_oam_mgrs[i].oam_buf[(idx * 4u + 1u) * 4u + 3u] = (uint16_t)(mtx->m01 >> 4);
                g_oam_mgrs[i].oam_buf[(idx * 4u + 2u) * 4u + 3u] = (uint16_t)(mtx->m10 >> 4);
                g_oam_mgrs[i].oam_buf[(idx * 4u + 3u) * 4u + 3u] = (uint16_t)(mtx->m11 >> 4);
            }
        }
        return;
    }
    {
        OamMgrState *m = find_oam_mgr((void *)(uintptr_t)mgr_ptr);
        if (!m) {
            return;
        }
        m->oam_buf[(idx * 4u + 0u) * 4u + 3u] = (uint16_t)(mtx->m00 >> 4);
        m->oam_buf[(idx * 4u + 1u) * 4u + 3u] = (uint16_t)(mtx->m01 >> 4);
        m->oam_buf[(idx * 4u + 2u) * 4u + 3u] = (uint16_t)(mtx->m10 >> 4);
        m->oam_buf[(idx * 4u + 3u) * 4u + 3u] = (uint16_t)(mtx->m11 >> 4);
    }
}

void NNS_G2dEntryOamManagerOam(PanelManager *mgr_ptr, RenderEntry *entries, RenderInt count) {
    OamMgrState *m = find_oam_mgr((void *)mgr_ptr);
    int32_t i;
    if (!m || !entries || count <= 0) {
        return;
    }
    for (i = 0; i < count && m->oam_count < 128; i++) {
        uint16_t *dst = &m->oam_buf[m->oam_count * 4];
        dst[0] = (uint16_t)(entries[i].a.raw & 0xFFFFu);
        dst[1] = (uint16_t)((entries[i].a.raw >> 16) & 0xFFFFu);
        dst[2] = (uint16_t)(entries[i].b.raw & 0xFFFFu);
        m->oam_count++;
    }
}

void NNSi_G2dLoadOamMain(const void *src, uint32_t dst_off, uint32_t size) {
    if (!src || dst_off >= 0x400u) return;
    if (size > 0x400u - dst_off) size = 0x400u - dst_off;
    memcpy(&g_nds_oam[dst_off], src, size);
}

void NNSi_G2dLoadOamSub(const void *src, uint32_t dst_off, uint32_t size) {
    if (!src || dst_off >= 0x400u) return;
    if (size > 0x400u - dst_off) size = 0x400u - dst_off;
    memcpy(&g_nds_oam[0x400u + dst_off], src, size);
}

void NNS_G2dApplyOamManagerToHW(void *mgr_ptr) {
    OamMgrState *m = find_oam_mgr(mgr_ptr);
    if (!m) {
        return;
    }
    if (m->engine == 0u) {
        NNSi_G2dLoadOamMain(m->oam_buf, 0, sizeof(m->oam_buf));
    } else if (m->engine == 1u) {
        NNSi_G2dLoadOamSub(m->oam_buf, 0, sizeof(m->oam_buf));
    }
}

static const int16_t k_g2d_oam_w[3][4] = {
    {  8, 16, 32, 64 },
    { 16, 32, 32, 64 },
    {  8,  8, 16, 32 }
};
static const int16_t k_g2d_oam_h[3][4] = {
    {  8, 16, 32, 64 },
    {  8,  8, 16, 32 },
    { 16, 32, 32, 64 }
};

int32_t NNS_G2dMakeCellToOams(RenderEntry *out, int max_out, void *cell_ptr, RenderMatrix *mtx, RenderPosition *pos, int32_t aff_idx, int32_t double_aff) {
    NnsCellData8 *cell = (NnsCellData8 *)cell_ptr;
    const uint16_t *src_oams;
    int32_t count, i;

    if (!out || max_out <= 0 || !cell || !cell->pOamArray) {
        return 0;
    }
    count = (int32_t)cell->numOAMAttrs;
    if (count > max_out) {
        count = max_out;
    }
    src_oams = (const uint16_t *)(uintptr_t)cell->pOamArray;

    for (i = 0; i < count; i++) {
        uint16_t attr0 = src_oams[i * 3 + 0];
        uint16_t attr1 = src_oams[i * 3 + 1];
        uint16_t attr2 = src_oams[i * 3 + 2];

        if (mtx != 0 || pos != 0) {
            int32_t ox = (int32_t)(attr1 & 0x1FFu);
            int32_t oy = (int32_t)(int8_t)(attr0 & 0xFFu);
            int32_t tx, ty;

            if (ox > 0xFF) {
                ox |= ~0xFF;
            }
            tx = ox << 12;
            ty = oy << 12;

            if (mtx != 0 && aff_idx >= 0) {
                uint32_t shape = (attr0 >> 14) & 3u;
                uint32_t size  = (attr1 >> 14) & 3u;
                int32_t w = (shape < 3u) ? (int32_t)k_g2d_oam_w[shape][size] : 0;
                int32_t h = (shape < 3u) ? (int32_t)k_g2d_oam_h[shape][size] : 0;
                int32_t halfW = w >> 1;
                int32_t halfH = h >> 1;
                int32_t ntx, nty;

                if ((attr0 & 0x0300u) == 0x0300u) {
                    tx += halfW << 12;
                    ty += halfH << 12;
                }

                ntx = (int32_t)((((int64_t)mtx->m10 * (int64_t)ty + 0x1000LL) + (int64_t)mtx->m00 * (int64_t)tx) >> 12);
                nty = (int32_t)((((int64_t)mtx->m11 * (int64_t)ty + 0x1000LL) + (int64_t)mtx->m01 * (int64_t)tx) >> 12);
                tx = ntx;
                ty = nty;

                attr0 = (uint16_t)((attr0 & ~0x0300u) | (double_aff ? 0x0300u : 0x0100u));
                attr1 = (uint16_t)((attr1 & ~0x3E00u) | (((uint32_t)aff_idx & 0x1Fu) << 9));

                tx += -(halfW << 12) + mtx->m00 * halfW + mtx->m10 * halfH;
                ty += -(halfH << 12) + mtx->m01 * halfW + mtx->m11 * halfH;

                if (double_aff) {
                    tx -= halfW << 12;
                    ty -= halfH << 12;
                }
            }

            if (pos != 0) {
                tx += pos->x;
                ty += pos->y;
            }

            {
                uint32_t nx = (uint32_t)((tx + 0x800) >> 12) & 0x1FFu;
                uint32_t ny = (uint32_t)((ty + 0x800) >> 12) & 0xFFu;
                attr0 = (uint16_t)((attr0 & 0xFF00u) | ny);
                attr1 = (uint16_t)((attr1 & 0xFE00u) | nx);
            }
        }

        out[i].a.raw = (uint32_t)attr0 | ((uint32_t)attr1 << 16);
        out[i].b.raw = (uint32_t)attr2;
    }
    return count;
}
