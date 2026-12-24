/* Shared clean-room NFTR font measurement, optical centering, truncation, and
 * 4bpp direct glyph blitting for Brain Age Multiplayer (V2-M3.5).
 */

#include "web_ui.h"
#include "game/text_engine.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Engine & NitroSDK font primitives */
extern void     NNS_G2dFontInitAuto(void *ctx, void *resource);
extern uint16_t NNS_G2dFontFindGlyphIndex(void *context, uint32_t code);
extern void    *NNS_G2dFontGetCharWidthsFromIndex(void *context, uint32_t index);
extern uint32_t FileLoader_GetUncompressedSize(const char *path);
extern void     FileLoader_ReadToBuffer(const char *path, void *dst, uint32_t sz, int a3);
extern void    *AppHeap_Alloc(uint32_t sz, int align);
extern void     AppHeap_Free(void *p);

static inline uint32_t read_msb_bits(const uint8_t *src, uint32_t bit_pos, int count) {
    uint32_t v = 0;
    int i;
    for (i = 0; i < count; i++) {
        uint32_t p = bit_pos + (uint32_t)i;
        uint32_t bit = (src[p >> 3] >> (7u - (p & 7u))) & 1u;
        v = (v << 1) | bit;
    }
    return v;
}

static const TextFontContext *font_from_tm(const void *textMgrPtr) {
    const TextMgr *tm = (const TextMgr *)textMgrPtr;
    if (!tm || !tm->fontObj0 || !tm->fontObj0->header || !tm->fontObj0->header->glyphs) {
        return 0;
    }
    return tm->fontObj0;
}

/* Scan actual inked vertical span (in rotated DS-X coordinates) of uppercase 'H'
 * directly from the loaded NFTR glyph bitmap so vertical centering is exact. */
static void get_cap_metrics(const TextFontContext *font, int *outMinX, int *outMaxX) {
    const TextFontGlyphs *gd;
    uint16_t idx;
    const TextCharWidths *cw;
    const uint8_t *bits;
    int cell_w, gh, gw, bpp, gy, gx;
    uint32_t row_bits;
    int minX = 999, maxX = -1;

    if (!font || !font->header || !font->header->glyphs) {
        *outMinX = 4;
        *outMaxX = 15;
        return;
    }
    gd = font->header->glyphs;
    cell_w = (int)((const uint8_t *)gd)[0];
    gh     = (int)((const uint8_t *)gd)[1];
    bpp    = (int)((const uint8_t *)gd)[6];
    idx = NNS_G2dFontFindGlyphIndex((void *)font, (uint32_t)'H');
    if (idx == 0xFFFFu) idx = font->header->fallbackIdx;
    cw = (const TextCharWidths *)NNS_G2dFontGetCharWidthsFromIndex((void *)font, idx);
    gw = (int)cw->glyphWidth;
    if (gw > cell_w) gw = cell_w;
    bits = &gd->tiles[(uint32_t)idx * (uint32_t)gd->tileSize];
    row_bits = (uint32_t)cell_w * (uint32_t)bpp;

    for (gy = 0; gy < gh; gy++) {
        uint32_t row_start = (uint32_t)gy * row_bits;
        for (gx = 0; gx < gw; gx++) {
            uint32_t val = read_msb_bits(bits, row_start + (uint32_t)gx * (uint32_t)bpp, bpp);
            if (val >= 2u) {
                int x = (int)cw->left + gx;
                if (x < minX) minX = x;
                if (x > maxX) maxX = x;
            }
        }
    }
    if (minX > maxX) {
        minX = 4;
        maxX = 15;
    }
    *outMinX = minX;
    *outMaxX = maxX;
}

/* Measure exact inked horizontal [outMinY..outMaxY] and vertical [outMinX..outMaxX]
 * spans of a single glyph in NFTR rotated coordinates for true optical centering. */
static int get_single_glyph_ink_bounds(const TextFontContext *font, uint32_t ch,
                                       int *outMinY, int *outMaxY,
                                       int *outMinX, int *outMaxX) {
    const TextFontGlyphs *gd = font->header->glyphs;
    int cell_w = (int)((const uint8_t *)gd)[0];
    int gh     = (int)((const uint8_t *)gd)[1];
    int bpp    = (int)((const uint8_t *)gd)[6];
    uint16_t idx = NNS_G2dFontFindGlyphIndex((void *)font, ch);
    const TextCharWidths *cw;
    const uint8_t *bits;
    int gw, gy, gx;
    uint32_t row_bits;
    int minY = 999, maxY = -1;
    int minX = 999, maxX = -1;

    if (idx == 0xFFFFu) idx = font->header->fallbackIdx;
    cw = (const TextCharWidths *)NNS_G2dFontGetCharWidthsFromIndex((void *)font, idx);
    gw = (int)cw->glyphWidth;
    if (gw > cell_w) gw = cell_w;
    bits = &gd->tiles[(uint32_t)idx * (uint32_t)gd->tileSize];
    row_bits = (uint32_t)cell_w * (uint32_t)bpp;

    for (gy = 0; gy < gh; gy++) {
        uint32_t row_start = (uint32_t)gy * row_bits;
        for (gx = 0; gx < gw; gx++) {
            uint32_t val = read_msb_bits(bits, row_start + (uint32_t)gx * (uint32_t)bpp, bpp);
            if (val >= 2u) {
                int x = (int)cw->left + gx;
                if (gy < minY) minY = gy;
                if (gy > maxY) maxY = gy;
                if (x < minX) minX = x;
                if (x > maxX) maxX = x;
            }
        }
    }
    if (minY > maxY || minX > maxX) return 0;
    if (outMinY) *outMinY = minY;
    if (outMaxY) *outMaxY = maxY;
    if (outMinX) *outMinX = minX;
    if (outMaxX) *outMaxX = maxX;
    return 1;
}

static int get_single_glyph_ink_span(const TextFontContext *font, uint32_t ch, int *outMinY, int *outMaxY) {
    return get_single_glyph_ink_bounds(font, ch, outMinY, outMaxY, 0, 0);
}

static int char_advance(const TextFontContext *font, uint32_t ch) {
    uint16_t idx;
    const TextCharWidths *cw;
    if (!font) return 7;
    idx = NNS_G2dFontFindGlyphIndex((void *)font, ch);
    if (idx == 0xFFFFu) idx = font->header->fallbackIdx;
    cw = (const TextCharWidths *)NNS_G2dFontGetCharWidthsFromIndex((void *)font, idx);
    if (ch == ' ') {
        return (cw->charWidth > 0) ? (int)cw->charWidth : 4;
    }
    return (int)cw->charWidth + 1; /* 1px tracking matching TextMgr_Create(..., c2=1) */
}

static int measure_font_str(const TextFontContext *font, const char *str) {
    int total = 0;
    int count = 0;
    const uint8_t *p = (const uint8_t *)str;
    if (!font || !str || !str[0]) return 0;
    while (*p) {
        uint32_t ch = *p++;
        total += char_advance(font, ch);
        count++;
    }
    /* Trim trailing 1px inter-char tracking */
    if (count > 0 && str[count - 1] != ' ' && total > 1) {
        total -= 1;
    }
    return total;
}

static void draw_font_str(const TextFontContext *font, WebUiSetPxFn setPx, void *ctx,
                          int px_left, int py_cap_top, const char *str,
                          const uint8_t ramp[4]) {
    const TextFontGlyphs *gd;
    int cell_w, gh, bpp, capMinX, capMaxX;
    uint32_t row_bits, maxVal;
    int cur_px = px_left;
    const uint8_t *p = (const uint8_t *)str;

    if (!font || !setPx || !str || !str[0]) return;
    gd = font->header->glyphs;
    cell_w = (int)((const uint8_t *)gd)[0];
    gh     = (int)((const uint8_t *)gd)[1];
    bpp    = (int)((const uint8_t *)gd)[6];
    if (cell_w <= 0 || gh <= 0 || bpp <= 0 || bpp > 8) return;
    row_bits = (uint32_t)cell_w * (uint32_t)bpp;
    maxVal = (1u << bpp) - 1u;
    get_cap_metrics(font, &capMinX, &capMaxX);

    while (*p) {
        uint32_t ch = *p++;
        uint16_t idx = NNS_G2dFontFindGlyphIndex((void *)font, ch);
        const TextCharWidths *cw;
        const uint8_t *bits;
        int gw, gy, gx;

        if (idx == 0xFFFFu) idx = font->header->fallbackIdx;
        cw = (const TextCharWidths *)NNS_G2dFontGetCharWidthsFromIndex((void *)font, idx);
        gw = (int)cw->glyphWidth;
        if (gw > cell_w) gw = cell_w;
        bits = &gd->tiles[(uint32_t)idx * (uint32_t)gd->tileSize];

        if (ch != ' ') {
            for (gy = 0; gy < gh; gy++) {
                uint32_t row_start = (uint32_t)gy * row_bits;
                int dst_px = cur_px + gy;
                for (gx = 0; gx < gw; gx++) {
                    uint32_t val = read_msb_bits(bits, row_start + (uint32_t)gx * (uint32_t)bpp, bpp);
                    if (val == 0u) continue;
                    /* Drop ultra-faint 1/7 NFTR fringe dust on 3bpp fonts so diagonal strokes stay crisp */
                    if (maxVal >= 7u && val <= 1u) continue;
                    {
                        /* Map rotated glyph X -> portrait Y so capMaxX aligns to py_cap_top */
                        int dst_py = py_cap_top + (capMaxX - ((int)cw->left + gx));
                        /* Quantize cleanly into 4-level ramp [0..3] */
                        uint32_t lvl = ((val * 4u) + maxVal - 1u) / maxVal;
                        if (lvl < 1u) lvl = 1u;
                        if (lvl > 4u) lvl = 4u;
                        setPx(ctx, dst_px, dst_py, ramp[lvl - 1u]);
                    }
                }
            }
        }

        cur_px += char_advance(font, ch);
    }
}

static void draw_font_centered(const TextFontContext *font, WebUiSetPxFn setPx, void *ctx,
                               int bx, int by, int bw, int bh, const char *str,
                               const uint8_t ramp[4]) {
    int capMinX, capMaxX, capH, py_top, px_left;
    if (!font || !setPx || !str || !str[0]) return;

    get_cap_metrics(font, &capMinX, &capMaxX);
    capH = capMaxX - capMinX + 1;
    py_top = by + (bh - capH) / 2;

    if (str[1] == '\0' && str[0] != ' ') {
        int minY = 0, maxY = 0;
        if (get_single_glyph_ink_span(font, (uint8_t)str[0], &minY, &maxY)) {
            int inkW = maxY - minY + 1;
            px_left = bx + (bw - inkW) / 2 - minY;
            draw_font_str(font, setPx, ctx, px_left, py_top, str, ramp);
            return;
        }
    }

    {
        int tw = measure_font_str(font, str);
        px_left = bx + (bw - tw) / 2;
        draw_font_str(font, setPx, ctx, px_left, py_top, str, ramp);
    }
}

/* ---- Public API ---- */

int WebUi_MeasureTextWidth(const void *textMgrPtr, const char *str) {
    return measure_font_str(font_from_tm(textMgrPtr), str);
}

int WebUi_GetCapHeight(const void *textMgrPtr) {
    int minX = 4, maxX = 15;
    get_cap_metrics(font_from_tm(textMgrPtr), &minX, &maxX);
    return maxX - minX + 1;
}

void WebUi_DrawText(const void *textMgrPtr, WebUiSetPxFn setPx, void *ctx,
                    int px_left, int py_cap_top, const char *str,
                    const uint8_t ramp[4]) {
    draw_font_str(font_from_tm(textMgrPtr), setPx, ctx, px_left, py_cap_top, str, ramp);
}

void WebUi_DrawTextCentered(const void *textMgrPtr, WebUiSetPxFn setPx, void *ctx,
                            int bx, int by, int bw, int bh, const char *str,
                            const uint8_t ramp[4]) {
    draw_font_centered(font_from_tm(textMgrPtr), setPx, ctx, bx, by, bw, bh, str, ramp);
}

void WebUi_DrawTextTruncated(const void *textMgrPtr, WebUiSetPxFn setPx, void *ctx,
                             int px_left, int by, int bh, int maxW, const char *str,
                             const uint8_t ramp[4]) {
    const TextFontContext *font = font_from_tm(textMgrPtr);
    int capMinX, capMaxX, capH, py_top;
    char buf[64];
    int len;

    if (!font || !setPx || !str || !str[0] || maxW <= 0) return;
    get_cap_metrics(font, &capMinX, &capMaxX);
    capH = capMaxX - capMinX + 1;
    py_top = by + (bh - capH) / 2;

    if (measure_font_str(font, str) <= maxW) {
        draw_font_str(font, setPx, ctx, px_left, py_top, str, ramp);
        return;
    }

    /* Truncate cleanly to fit within maxW including ".." suffix */
    len = (int)strlen(str);
    if (len > 60) len = 60;
    while (len > 0) {
        memcpy(buf, str, (size_t)len);
        buf[len] = '.';
        buf[len + 1] = '.';
        buf[len + 2] = '\0';
        if (measure_font_str(font, buf) <= maxW) {
            draw_font_str(font, setPx, ctx, px_left, py_top, buf, ramp);
            return;
        }
        len--;
    }
}

int WebUi_BlitNftrTextTransientAligned(const char *str, WebUiSetPxFn setPx, void *ctx,
                                       int bx, int by, int bw, int bh, int align,
                                       const uint8_t ramp[4]) {
    static const char *const kFontPath = "/data/Text/general_eu_14.NFTR";
    uint32_t sz;
    void *fontBuf;
    TextFontContext fontCtx;
    int tw = 0;

    if (!str || !str[0]) return 0;
    sz = (FileLoader_GetUncompressedSize(kFontPath) + 3u) & ~3u;
    if (sz == 0u || sz > 0x40000u) return 0;
    fontBuf = AppHeap_Alloc(sz, 0);
    if (!fontBuf) return 0;

    FileLoader_ReadToBuffer(kFontPath, fontBuf, sz, 0);
    memset(&fontCtx, 0, sizeof(fontCtx));
    NNS_G2dFontInitAuto(&fontCtx, fontBuf);
    tw = measure_font_str(&fontCtx, str);
    if (setPx) {
        if (align == 0) {
            draw_font_centered(&fontCtx, setPx, ctx, bx, by, bw, bh, str, ramp);
        } else {
            int capMinX, capMaxX, capH, py_top, px_left;
            get_cap_metrics(&fontCtx, &capMinX, &capMaxX);
            capH = capMaxX - capMinX + 1;
            py_top = by + (bh - capH) / 2;
            px_left = (align > 0) ? (bx + bw - tw) : bx;
            draw_font_str(&fontCtx, setPx, ctx, px_left, py_top, str, ramp);
        }
    }
    AppHeap_Free(fontBuf);
    return tw;
}

void WebUi_BlitNftrTextTransient(const char *str, WebUiSetPxFn setPx, void *ctx,
                                 int bx, int by, int bw, int bh,
                                 const uint8_t ramp[4]) {
    WebUi_BlitNftrTextTransientAligned(str, setPx, ctx, bx, by, bw, bh, 0, ramp);
}

/* ---- Cached Shared NFTR Font (Zero Per-Frame Heap Allocation) ---- */

static void           *g_shared_font_buf = 0;
static TextFontContext g_shared_font_ctx;
static int             g_shared_font_ready = 0;

void WebUi_SharedFontReset(void) {
    if (g_shared_font_buf) {
        free(g_shared_font_buf);
        g_shared_font_buf = 0;
    }
    memset(&g_shared_font_ctx, 0, sizeof(g_shared_font_ctx));
    g_shared_font_ready = 0;
}

int WebUi_SharedFontEnsure(void) {
    static const char *const kFontPath = "/data/Text/general_eu_14.NFTR";
    uint32_t sz;
    void *buf;

    if (g_shared_font_ready) return 1;
    sz = (FileLoader_GetUncompressedSize(kFontPath) + 3u) & ~3u;
    if (sz == 0u || sz > 0x40000u) return 0;
    buf = malloc(sz);
    if (!buf) return 0;

    FileLoader_ReadToBuffer(kFontPath, buf, sz, 0);
    memset(&g_shared_font_ctx, 0, sizeof(g_shared_font_ctx));
    NNS_G2dFontInitAuto(&g_shared_font_ctx, buf);
    if (!g_shared_font_ctx.header || !g_shared_font_ctx.header->glyphs) {
        free(buf);
        return 0;
    }
    g_shared_font_buf = buf;
    g_shared_font_ready = 1;
    return 1;
}

int WebUi_MeasureTextShared(const char *str) {
    if (!WebUi_SharedFontEnsure()) return 0;
    return measure_font_str(&g_shared_font_ctx, str);
}

int WebUi_GetCapHeightShared(void) {
    int minX = 4, maxX = 15;
    if (!WebUi_SharedFontEnsure()) return 12;
    get_cap_metrics(&g_shared_font_ctx, &minX, &maxX);
    return maxX - minX + 1;
}

void WebUi_DrawTextShared(WebUiSetPxFn setPx, void *ctx,
                          int px_left, int py_cap_top, const char *str,
                          const uint8_t ramp[4]) {
    if (!WebUi_SharedFontEnsure()) return;
    draw_font_str(&g_shared_font_ctx, setPx, ctx, px_left, py_cap_top, str, ramp);
}

void WebUi_DrawTextCenteredShared(WebUiSetPxFn setPx, void *ctx,
                                  int bx, int by, int bw, int bh, const char *str,
                                  const uint8_t ramp[4]) {
    if (!WebUi_SharedFontEnsure()) return;
    draw_font_centered(&g_shared_font_ctx, setPx, ctx, bx, by, bw, bh, str, ramp);
}

void WebUi_DrawSingleGlyphOpticallyCenteredShared(WebUiSetPxFn setPx, void *ctx,
                                                  int bx, int by, int bw, int bh,
                                                  char ch, const uint8_t ramp[4]) {
    int capMinX, capMaxX;
    int minY = 0, maxY = 0, minX = 0, maxX = 0;
    char s[2];
    if (!WebUi_SharedFontEnsure() || !setPx || !ch) return;
    s[0] = ch;
    s[1] = '\0';
    get_cap_metrics(&g_shared_font_ctx, &capMinX, &capMaxX);
    if (get_single_glyph_ink_bounds(&g_shared_font_ctx, (uint8_t)ch, &minY, &maxY, &minX, &maxX)) {
        int inkW = maxY - minY + 1;
        int inkH = maxX - minX + 1;
        int px_left = bx + (bw - inkW) / 2 - minY;
        /* In draw_font_str: dst_py = py_cap_top + (capMaxX - x), so inked portrait Y spans
         * [py_cap_top + (capMaxX - maxX) .. py_cap_top + (capMaxX - minX)].
         * Solve py_cap_top so that inked top == by + (bh - inkH) / 2. */
        int py_cap_top = by + (bh - inkH) / 2 - (capMaxX - maxX);
        draw_font_str(&g_shared_font_ctx, setPx, ctx, px_left, py_cap_top, s, ramp);
        return;
    }
    draw_font_centered(&g_shared_font_ctx, setPx, ctx, bx, by, bw, bh, s, ramp);
}

void WebUi_DrawTextTruncatedShared(WebUiSetPxFn setPx, void *ctx,
                                   int px_left, int by, int bh, int maxW, const char *str,
                                   const uint8_t ramp[4]) {
    int capMinX, capMaxX, capH, py_top;
    char buf[64];
    int len;

    if (!WebUi_SharedFontEnsure() || !setPx || !str || !str[0] || maxW <= 0) return;
    get_cap_metrics(&g_shared_font_ctx, &capMinX, &capMaxX);
    capH = capMaxX - capMinX + 1;
    py_top = by + (bh - capH) / 2;

    if (measure_font_str(&g_shared_font_ctx, str) <= maxW) {
        draw_font_str(&g_shared_font_ctx, setPx, ctx, px_left, py_top, str, ramp);
        return;
    }

    len = (int)strlen(str);
    if (len > 60) len = 60;
    while (len > 0) {
        memcpy(buf, str, (size_t)len);
        buf[len] = '.';
        buf[len + 1] = '.';
        buf[len + 2] = '\0';
        if (measure_font_str(&g_shared_font_ctx, buf) <= maxW) {
            draw_font_str(&g_shared_font_ctx, setPx, ctx, px_left, py_top, buf, ramp);
            return;
        }
        len--;
    }
}
