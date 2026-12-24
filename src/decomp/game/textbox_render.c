#include "game/text_engine.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;


extern int Canvas_DrawLine(void *canvas, int x1, int y1, int x2, int y2);
extern int TextBox_SkipToPageBreak(TextBox *tb);
extern int TextBox_MeasureLineWrap(TextBox *tb);
extern const s8 *TextBox_ReadNextChar(TextBox *tb, const s8 *str, u16 *outChar);
extern void TextBox_AdvanceLine(TextBox *tb, u16 *pCh, TextGlyphInfo *outInfo, int *outWidth, int lineH);
extern void *NNS_G2dFontGetCharWidthsFromIndex(TextFontContext *context, u32 index);
extern u16 NNS_G2dFontFindGlyphIndex(TextFontContext *context, u32 index);
extern int NNS_G2dCharCanvasDrawChar(void *surface, TextFontContext *context, int x, int y, u32 value, u16 character);

int TextBox_RenderText(TextBox *tb, int maxChars, int skipLeadingNewlines, int advanceOnNewline, int drawFlag) {
    u16 idx;
    int ret = 0;
    u16 prevCh = ret;
    int lineH = tb->font->header->glyphs->lineH;
    int count = prevCh;
    u16 ch;
    TextGlyphInfo info;
    int charAdv;

    if (skipLeadingNewlines != 0 && tb->start == tb->cursor) {
        if (*tb->cursor == '\n') {
            do {
                if (advanceOnNewline != 0) {
                    tb->curX -= tb->lineSpacing + tb->font->header->glyphs->lineH;
                    tb->curY = tb->originY;
                    tb->lineCount++;
                }
                tb->cursor++;
            } while (*tb->cursor == '\n');
        }
        tb->spaceWidth = TextBox_MeasureLineWrap(tb);
    }

    while (1) {
        int old_fa4 = tb->fa4;
        TextFontContext *font;
        int wrapped;
        tb->cursor = TextBox_ReadNextChar(tb, tb->cursor, &ch);
        if (old_fa4 != 0 && tb->fa4 == 0) {
            ret = TextBox_SkipToPageBreak(tb);
            tb->lineCount++;
            break;
        }
        if (ch == 0) {
            if (tb->fa8 != 0) {
                tb->fa8 = 0;
                tb->cursor = tb->f08;
                if (maxChars >= 0) {
                    break;
                }
                continue;
            } else {
                ret = 2;
                tb->lineCount++;
                break;
            }
        }
        font = tb->font;
        idx = NNS_G2dFontFindGlyphIndex(font, ch);
        if (idx == 0xffff) {
            idx = font->header->fallbackIdx;
        }
        info.widths = (TextCharWidths *)NNS_G2dFontGetCharWidthsFromIndex(font, idx);
        info.glyph = &font->header->glyphs->tiles[idx * font->header->glyphs->tileSize];
        if (ch == ' ') {
            if (tb->f38 == 0) {
                charAdv = tb->spaceWidth;
            } else {
                tb->spaceSlots--;
                if (tb->spaceSlots >= 0) {
                    if (tb->spaceSlots == 0) {
                        charAdv = tb->spaceRem;
                    } else {
                        charAdv = tb->spaceWidth;
                    }
                }
                tb->spaceRem -= charAdv;
            }
        } else if (ch == '\n') {
            charAdv = 0;
        } else {
            charAdv = info.widths->charWidth + ((tb->fb0 != 0) ? 0 : tb->f24);
        }

        wrapped = 0;
        if (ch == '\n' || tb->cursor == tb->wrapPtr) {
            TextBox_AdvanceLine(tb, &ch, &info, &charAdv, lineH);
            if (ch == 0) {
                ret = 2;
                break;
            }
            if (tb->curX < tb->rectX) {
                ret = 1;
                if (tb->font->header->encoding == 0) {
                    const s8 *p = tb->cursor;
                    u8 c2 = (u8)p[-2];
                    u8 c1 = (u8)p[-1];
                    if (c2 == 0xe2 && c1 == 0x80 && ch == 0x2014) {
                        tb->cursor = p - 2;
                        break;
                    }
                    if (c1 == 0xc3) {
                        goto dec_a0;
                    }
                    if (c1 == 0xc2) {
                    dec_a0:
                        p--;
                    }
                    tb->cursor = p;
                }
                break;
            }
            if (old_fa4 != 0 && tb->fa4 == 0) {
                ret = TextBox_SkipToPageBreak(tb);
                break;
            }
            wrapped = 1;
        }

        if (ch != '\n') {
            if (drawFlag != 0) {
                NNS_G2dCharCanvasDrawChar(tb->canvas.data, tb->font, tb->curX, tb->curY, tb->f2c + tb->f34, ch);
                if (tb->fb4 != 0 && tb->underlineCanvas != 0 && ch != 'g' && ch != 'j' && ch != 'p' && ch != 'q' && ch != 'y') {
                    Canvas_DrawLine(tb->underlineCanvas, tb->curX + 2, tb->curY, tb->curX + 2, tb->curY + charAdv);
                }
            }
            if (((s32)ch >= 'a' && (s32)ch <= 'z') ||
                ((s32)ch >= 'A' && (s32)ch <= 'Z') ||
                ((s32)ch >= '0' && (s32)ch <= '9') ||
                (ch >= 0xc0U && ch <= 0xffU) ||
                (ch >= 0x2010U && ch < 0x2020U && ch != 0x201a) ||
                (ch >= 0x2110U && ch < 0x2120U && ch != 0x211a) ||
                ch == 0x2014 || ch == '&' || ch == 0x0152 || ch == 0x0153 || ch == 0x02c6 || ch == 0x02dc) {
                tb->charCount++;
            }
        }

        if (tb->wordBoxes != 0) {
            if ((prevCh == 0 || prevCh == '\n' || prevCh == ' ' || prevCh == 0x8140 || wrapped != 0) &&
                ch != 0 && ch != '\n' && ch != ' ' && ch != 0x8140 && tb->wordBoxCount < tb->maxWordBoxes) {
                tb->wordBoxes[tb->wordBoxCount].x = tb->curX - tb->rectX;
                tb->wordBoxes[tb->wordBoxCount].y = tb->curY - tb->rectY;
                tb->wordBoxCount++;
            }
            if (ch != 0 && ch != '\n' && ch != ' ' && ch != 0x8140) {
                tb->wordBoxes[tb->wordBoxCount - 1].w += charAdv;
            }
            prevCh = ch;
        }

        tb->curY += charAdv;
        count++;
        if (tb->maxY < tb->curY) {
            tb->maxY = tb->curY;
        }
        tb->cursor++;
        if (maxChars >= 0 && maxChars <= count) {
            break;
        }
    }

    return ret;
}

int TextBox_DrawChar(TextBox *tb, u16 ch, int x, int y, int flag) {
    return NNS_G2dCharCanvasDrawChar(tb->canvas.data, tb->font, tb->rectX + x, tb->rectY + y, tb->f34 + ((flag == 0) ? 0 : 8), ch);
}

void TextBox_AdvanceLine(TextBox *tb, u16 *pCh, TextGlyphInfo *outInfo, int *outWidth, int lineH) {
    u16 idx;
    TextFontContext *font;
    while (1) {
        tb->curX -= tb->lineSpacing + lineH;
        tb->curY = tb->originY;
        tb->lineCount++;
        if (tb->cursor[1] != '\n') {
            break;
        }
        tb->cursor++;
        if (tb->curX < tb->rectX) {
            *pCh = 0xffff;
            return;
        }
    }
    if (tb->font->header->encoding == 0) {
        const s8 *p = tb->cursor;
        if ((u8)p[-1] == 0xc3) {
            goto dec_70;
        }
        if ((u8)p[-1] == 0xc2) {
        dec_70:
            p--;
        }
        tb->cursor = p;
    }
    tb->f24 = (tb->fb0 != 0) ? 0 : tb->f20;
    tb->spaceWidth = TextBox_MeasureLineWrap(tb);
    {
        int old_fb4 = tb->fb4;
        const s8 *next = TextBox_ReadNextChar(tb, tb->cursor, pCh);
        if (tb->f40 == 1 && old_fb4 == 0 && tb->fb4 != 0 && tb->curX < tb->rectX) {
        } else {
            tb->cursor = next;
        }
    }
    font = tb->font;
    idx = NNS_G2dFontFindGlyphIndex(font, *pCh);
    if (idx == 0xffff) {
        idx = font->header->fallbackIdx;
    }
    outInfo->widths = (TextCharWidths *)NNS_G2dFontGetCharWidthsFromIndex(font, idx);
    outInfo->glyph = &font->header->glyphs->tiles[idx * font->header->glyphs->tileSize];
    if (*pCh == ' ') {
        *outWidth = tb->spaceWidth;
    } else if (*pCh == '\n') {
        *outWidth = 0;
        tb->curX -= tb->lineSpacing + lineH;
        tb->curY = tb->originY;
        tb->lineCount++;
    } else {
        *outWidth = outInfo->widths->charWidth + ((tb->fb0 != 0) ? 0 : tb->f24);
    }
}

int TextBox_ReadU16BE(TextBox *tb, const u8 *pos) {
    return (u16)((pos[0] << 8) | pos[1]);
}
