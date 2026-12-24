#include "portable_types.h"
#include "game/text_engine.h"
#include "game/engine.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;


typedef struct {
    const s8 *w[17];
} WordTable;

extern const WordTable data_020c7cac;
extern s8 g_TextBoxWordCapBuf[];

extern int TextBox_MapTagCmdToArgIndex(void *self, int idx);
extern void TextBox_RestoreMeasureState(TextBox *tb);
extern void TextBox_SaveMeasureState(TextBox *tb);
extern const s8 *TextBox_SwapHandedWord(TextBox *tb, const s8 **pStr);
extern int TextBox_MeasureLineWrap(TextBox *tb);
extern const s8 *TextBox_ReadNextChar(TextBox *tb, const s8 *str, u16 *outChar);
extern int TextBox_ReadU16BE(TextBox *tb, const s8 *pos);
extern void *NNS_G2dFontGetCharWidthsFromIndex(TextFontContext *context, u32 index);
extern u16 NNS_G2dFontFindGlyphIndex(TextFontContext *context, u32 index);

static inline TextCharWidths *get_char_widths(TextFontContext *font, u16 ch) {
    u16 idx = NNS_G2dFontFindGlyphIndex(font, ch);
    if (idx == 0xffff) {
        idx = font->header->fallbackIdx;
    }
    return (TextCharWidths *)NNS_G2dFontGetCharWidthsFromIndex(font, idx);
}

static inline int get_space_width(TextFontContext *font) {
    TextCharWidths *cw = get_char_widths(font, 0x20);
    if (font->unk08 != 0) {
        return cw->left + cw->glyphWidth;
    } else {
        return cw->charWidth;
    }
}

const s8 *TextBox_ReadNextChar(TextBox *tb, const s8 *str, u16 *outChar) {
    int enc = tb->font->header->encoding;
    int off = 0;
    int ch = TextBox_ReadU16BE(tb, str);
    u32 hi = (u16)(ch >> 8);
    u32 lo = (u16)(ch & 0xff);

    while (hi == 0x1a) {
        int cmd = TextBox_ReadU16BE(tb, str + off + 2);
        int arg = TextBox_ReadU16BE(tb, str + off + 4);
        off += lo;
        switch (cmd) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 11:
            tb->fa8 = 1;
            tb->f08 = str + off;
            str = tb->tagPtrs[TextBox_MapTagCmdToArgIndex(tb, cmd)];
            off = 0;
            break;
        case 6:
            if (tb->animOut != 0) {
                *tb->animOut = arg & 0xff;
            }
            break;
        case 14:
            if (tb->f40 == 1) {
                tb->fb4 = (tb->fb4 == 0) ? 1 : 0;
            } else if (tb->diagramOut != 0) {
                *tb->diagramOut = arg & 0xff;
            }
            break;
        case 10:
            if (tb->highlightOut != 0) {
                int x = Math_MinInt(tb->curX, 0xff);
                int y = Math_MinInt(tb->curY, 0xff);
                *tb->highlightOut = (x << 8) | (y & 0xff);
                tb->curY += 0x78;
                if (tb->maxY < tb->curY) {
                    tb->maxY = tb->curY;
                }
            }
            break;
        case 7:
        case 8:
            tb->fac = (tb->fac == 0) ? 1 : 0;
            if (tb->fac != 0 && g_IsLeftHanded != 0) {
                const s8 *rep;
                tb->f08 = str + off;
                rep = TextBox_SwapHandedWord(tb, &tb->f08);
                if (rep != 0) {
                    str = rep;
                    off = 0;
                    tb->fa8 = 1;
                }
            }
            break;
        case 9:
            tb->fa4 = (tb->fa4 == 0) ? 1 : 0;
            break;
        case 12:
            if (tb->f40 != 0) {
                tb->fb0 = 1;
            } else {
                tb->fa8 = 1;
                tb->f08 = str + off;
                str = tb->tagPtrs[TextBox_MapTagCmdToArgIndex(tb, cmd)];
                off = 0;
            }
            break;
        case 13:
            if (tb->f40 != 0) {
                tb->fb0 = 0;
            } else {
                tb->fa8 = 1;
                tb->f08 = str + off;
                str = tb->tagPtrs[TextBox_MapTagCmdToArgIndex(tb, cmd)];
                off = 0;
            }
            break;
        case 0xff00:
            tb->f2c = ((u16)(TextBox_ReadU16BE(tb, str + 4) & 0xff) == 0) ? 0 : 8;
            break;
        }
        ch = TextBox_ReadU16BE(tb, str + off);
        hi = (ch >> 8) & 0xff;
        lo = ch & 0xff;
    }

    switch (enc) {
    case 0:
        str += off;
        if ((u16)(hi + (u16)-0xc2) <= 1) {
            if (hi == 0xc3) {
                ch = (u16)(lo + 0x40);
            } else {
                ch = lo;
            }
            str++;
        } else if (ch == 0x0152 || ch == 0x0153 || ch == 0x02c6 || ch == 0x02dc ||
                   ((u16)(hi + (u16)-0x20) <= 1 && lo >= 0x10 && lo < 0x20 && lo != 0x1a)) {
            str++;
        } else if (ch == 0xc593) {
            str++;
            ch = 0x0153;
        } else if (ch == 0xe280) {
            ch = 0x2014;
            str += 2;
        } else {
            ch = hi;
        }
        break;
    case 2:
        if ((hi >= 0x81 && hi <= 0x9f) || (hi >= 0xe0 && hi <= 0xfc)) {
            if (tb->fac != 0 && g_IsLeftHanded != 0) {
                if (ch == 0x8945) {
                    ch = 0x8db6;
                } else if (ch == 0x8db6) {
                    ch = 0x8945;
                }
            }
            str += off + 1;
        } else {
            ch = hi;
            str += off;
        }
        break;
    }
    *outChar = (u16)ch;
    return str;
}

int TextBox_MeasureLineWrap(TextBox *tb) {
    int widthAtWordStart;
    int widthBeforeSpaces;
    int prevWidth;
    int spaceW_out;
    int width = tb->curY - tb->rectY;
    int spaceWidthTotal = 0;
    int spaceW = get_space_width(tb->font);
    int charCount;
    const s8 *p = tb->cursor;
    int spaceCount = 0;
    int trailingSpaces = spaceCount;
    int charsBeforeSpaces;
    const s8 *wordBreakPtr;
    u16 ch;
    u16 prevCh;
    TextCharWidths *cw;

    charCount = trailingSpaces;
    wordBreakPtr = (const s8 *)(uptr)trailingSpaces;

    TextBox_SaveMeasureState(tb);
    if (tb->cursor != tb->start) {
        u16 firstCh = (u16)*p;
        while (1) {
            ch = (u16)*p;
            if (firstCh == '\n') {
                if (ch != '\n') {
                    break;
                }
                p++;
            } else {
                if (ch != ' ' && ch != '\n') {
                    break;
                }
                p++;
            }
        }
    }
    tb->cursor = p;
    ch = (u16)*p;
    prevCh = 0;
    spaceW_out = spaceW;

    for (; ; prevCh = ch, p++) {
        p = TextBox_ReadNextChar(tb, p, &ch);
        if (ch == 0) {
            if (tb->fa8 == 0) {
                break;
            }
            tb->fa8 = 0;
            p = TextBox_ReadNextChar(tb, tb->f08, &ch);
            if (ch == 0) {
                break;
            }
        }
        prevWidth = width;
        cw = get_char_widths(tb->font, ch);
        if (ch == ' ') {
            spaceWidthTotal += spaceW;
            spaceCount++;
            width += spaceW;
            if (prevCh != ' ') {
                trailingSpaces = 0;
                widthBeforeSpaces = prevWidth;
                charsBeforeSpaces = charCount - 1;
            }
            trailingSpaces++;
        } else if (ch == '\n') {
            tb->wrapPtr = p;
            tb->spaceRem = spaceWidthTotal;
            tb->spaceSlots = spaceCount;
            break;
        } else {
            if (prevCh == ' ') {
                widthAtWordStart = width;
                wordBreakPtr = p;
            }
            width += cw->charWidth + ((tb->fb0 != 0) ? 0 : tb->f24);
            charCount++;
        }

        if (tb->rectH < width) {
            spaceW_out = spaceW;
            tb->spaceSlots = spaceCount - trailingSpaces;
            if (ch == ' ') {
                tb->spaceRem = (tb->rectH - widthBeforeSpaces) + tb->spaceSlots * spaceW;
                if (tb->f38 != 0 && tb->f38 == 1) {
                    spaceW_out = tb->spaceRem / tb->spaceSlots;
                }
                tb->wrapPtr = p;
            } else {
                tb->spaceRem = spaceWidthTotal + (tb->rectH - widthAtWordStart);
                if (tb->f38 != 0 && tb->f38 == 1) {
                    spaceW_out = tb->spaceRem / tb->spaceSlots;
                }
                if (spaceWidthTotal == 0) {
                    while (1) {
                        u16 tmpCh;
                        p = TextBox_ReadNextChar(tb, p, &tmpCh);
                        if (tmpCh == ' ' || tmpCh == '\n') {
                            break;
                        }
                        if (tmpCh == 0) {
                            break;
                        }
                        p++;
                    }
                    tb->wrapPtr = p;
                } else {
                    tb->wrapPtr = wordBreakPtr;
                }
            }
            if (tb->f38 == 1) {
                if (tb->spaceSlots == 0) {
                    tb->f24 += ((tb->rectH - widthBeforeSpaces) / 2) / charsBeforeSpaces;
                } else {
                    int maxSpaceW = spaceW * 4;
                    if (maxSpaceW < spaceW_out) {
                        int extra = (tb->spaceRem - maxSpaceW * tb->spaceSlots) / charsBeforeSpaces;
                        if (extra > 0) {
                            tb->f24 += extra;
                            spaceW_out = maxSpaceW;
                            tb->spaceRem -= extra * charsBeforeSpaces;
                        }
                    }
                }
            }
            break;
        }
    }
    TextBox_RestoreMeasureState(tb);
    return spaceW_out;
}

const s8 *TextBox_SwapHandedWord(TextBox *tb, const s8 **pStr) {
    WordTable tbl = data_020c7cac;
    s8 buf[16];
    int i;
    int match;
    const s8 *p;
    int j1;
    int is_upper;
    int j2;
    const s8 *w;

    (void)tb;
    is_upper = 0;
    if (**pStr >= 'A' && **pStr <= 'Z') {
        is_upper = 1;
    }
    for (i = 0; ; i++) {
        w = tbl.w[i];
        p = *pStr;
        match = 1;
        if (w == 0) {
            return 0;
        }
        for (j1 = 0; j1 < 16; j1++) {
            if (tbl.w[i][j1] == 0) {
                buf[j1] = 0;
                break;
            }
            buf[j1] = tbl.w[i][j1];
        }
        if (is_upper) {
            buf[0] -= 0x20;
        }
        for (j2 = 0; ; p++, j2++) {
            if (*p == 0x1a) {
                if (buf[j2] != 0) {
                    match = 0;
                }
                break;
            }
            if (j2 != 0 && buf[j2] != *p) {
                match = 0;
                break;
            }
        }
        if (match) {
            const s8 *rep = tbl.w[(i % 2 == 0) ? (i + 1) : (i - 1)];
            int j3;
            for (j3 = 0; j3 < 16; j3++) {
                if (rep[j3] == 0) {
                    g_TextBoxWordCapBuf[j3] = 0;
                    break;
                }
                g_TextBoxWordCapBuf[j3] = rep[j3];
            }
            if (is_upper) {
                g_TextBoxWordCapBuf[0] -= 0x20;
            }
            *pStr = p;
            return g_TextBoxWordCapBuf;
        }
    }
}
