#ifndef BRAINAGE_GAME_TEXT_ENGINE_H
#define BRAINAGE_GAME_TEXT_ENGINE_H

/* Canonical struct layouts for the TextBox / TextMgr / BMG text engine.
 * Merged verified byte offsets from textbox_render.c, textbox_wrap_and_read.c,
 * speed_rank_bmg_and_textbox_core.c, stroop_lifecycle_and_text_mgr_core.c,
 * text_mgr_draw_and_fonts.c, and text_mgr_create_and_speed_count.c.
 * Uses standard C built-in types to avoid typedef clashes.
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TextCharWidths {
    signed char left;          /* +0x00 */
    unsigned char glyphWidth;  /* +0x01 */
    signed char charWidth;     /* +0x02 */
} TextCharWidths; /* size: 0x03 */

typedef struct TextFontGlyphs {
    unsigned char unk0;        /* +0x00 */
    unsigned char lineH;       /* +0x01 */
    unsigned short tileSize;   /* +0x02 */
    unsigned char unk4[2];     /* +0x04 */
    unsigned char bpp;         /* +0x06 */
    unsigned char unk7;        /* +0x07 */
    unsigned char tiles[1];    /* +0x08 */
} TextFontGlyphs;

typedef struct TextFontHeader {
    unsigned short unk0;        /* +0x00 */
    unsigned short fallbackIdx; /* +0x02 */
    unsigned char unk4[3];      /* +0x04 */
    unsigned char encoding;     /* +0x07 */
    TextFontGlyphs *glyphs;     /* +0x08 */
} TextFontHeader; /* size: 0x0c */

typedef struct TextFontContext {
    TextFontHeader *header;     /* +0x00 */
    unsigned int unk04;         /* +0x04 */
    unsigned short unk08;       /* +0x08 */
    unsigned short stride;      /* +0x0a */
} TextFontContext; /* size: 0x0c */

typedef struct TextGlyphInfo {
    TextCharWidths *widths;     /* +0x00 */
    unsigned char *glyph;       /* +0x04 */
} TextGlyphInfo; /* size: 0x08 */

typedef struct TextWordBox {
    int x; /* +0x00 */
    int y; /* +0x04 */
    int w; /* +0x08 */
} TextWordBox; /* size: 0x0c */

typedef struct TextCharCanvas {
    unsigned char data[0x18];                             /* +0x00 */
    void (*clearFn)(void *, int);                         /* +0x18 (TextBox +0x60) */
    void (*clearAreaFn)(void *, int, int, int, int, int); /* +0x1c (TextBox +0x64) */
} TextCharCanvas; /* size: 0x20 */

typedef struct BmgChunk {
    unsigned int magic; /* +0x00 */
    unsigned int size;  /* +0x04 */
} BmgChunk; /* size: 0x08 */

typedef struct BmgHeader {
    unsigned char pad_00[0x0c]; /* +0x00 */
    unsigned int numChunks;     /* +0x0c */
    unsigned char pad_10[0x10]; /* +0x10 */
} BmgHeader; /* size: 0x20 */

typedef struct BmgFile {
    BmgHeader *raw;          /* +0x00 */
    BmgChunk *inf1;          /* +0x04 */
    unsigned int *offsets;   /* +0x08 */
    BmgChunk *dat1;          /* +0x0c */
    unsigned char *dat1Body; /* +0x10 */
} BmgFile; /* size: 0x14 */

typedef struct TextBox {
    const signed char *start;       /* +0x00 */
    const signed char *cursor;      /* +0x04 */
    const signed char *f08;         /* +0x08 */
    int rectX;                      /* +0x0c */
    int rectY;                      /* +0x10 */
    int rectW;                      /* +0x14 */
    int rectH;                      /* +0x18 */
    int lineSpacing;                /* +0x1c */
    int f20;                        /* +0x20 */
    int f24;                        /* +0x24 */
    int f28;                        /* +0x28 */
    int f2c;                        /* +0x2c */
    int f30;                        /* +0x30 */
    int f34;                        /* +0x34 */
    int f38;                        /* +0x38 */
    int f3c;                        /* +0x3c */
    int f40;                        /* +0x40 */
    TextFontContext *font;          /* +0x44 */
    TextCharCanvas canvas;          /* +0x48 (0x20 bytes -> 0x68) */
    int curX;                       /* +0x68 */
    int curY;                       /* +0x6c */
    int maxY;                       /* +0x70 */
    int savedCurY;                  /* +0x74 */
    int originX;                    /* +0x78 */
    int originY;                    /* +0x7c */
    int lineCount;                  /* +0x80 */
    int charCount;                  /* +0x84 */
    int spaceWidth;                 /* +0x88 */
    int spaceRem;                   /* +0x8c */
    int spaceSlots;                 /* +0x90 */
    const signed char *wrapPtr;     /* +0x94 */
    TextWordBox *wordBoxes;         /* +0x98 */
    int maxWordBoxes;               /* +0x9c */
    int wordBoxCount;               /* +0xa0 */
    int fa4;                        /* +0xa4 */
    int fa8;                        /* +0xa8 */
    int fac;                        /* +0xac */
    int fb0;                        /* +0xb0 */
    int fb4;                        /* +0xb4 */
    int savedFa4;                   /* +0xb8 */
    int savedFa8;                   /* +0xbc */
    int savedFac;                   /* +0xc0 */
    int savedFb0;                   /* +0xc4 */
    int savedFb4;                   /* +0xc8 */
    const signed char **tagPtrs;    /* +0xcc */
    int *animOut;                   /* +0xd0 */
    int *diagramOut;                /* +0xd4 */
    int *highlightOut;              /* +0xd8 */
    int savedHighlight;             /* +0xdc */
    void *underlineCanvas;          /* +0xe0 */
} TextBox; /* size: 0xe4 */

typedef struct TextMgr {
    void *fontBuf0;                 /* +0x00 */
    TextFontContext *fontObj0;      /* +0x04 */
    void *fontBuf1;                 /* +0x08 */
    TextFontContext *fontObj1;      /* +0x0c */
    int hasMainBgWin;               /* +0x10 */
    int hasSubBgWin;                /* +0x14 */
    int hasMainObjWin;              /* +0x18 */
    int hasSubObjWin;               /* +0x1c */
    int mainBgPal;                  /* +0x20 */
    int subBgPal;                   /* +0x24 */
    int lastX;                      /* +0x28 */
    int lastY;                      /* +0x2c */
    TextBox *mainBgWin;             /* +0x30 */
    TextBox *subBgWin;              /* +0x34 */
    TextBox *mainObjWin;            /* +0x38 */
    TextBox *subObjWin;             /* +0x3c */
    const char *tags[9];            /* +0x40 (0x24 bytes -> 0x64) */
    char tagBufs[9][16];            /* +0x64 (0x90 bytes -> 0xf4) */
    BmgFile *msgTbl;                /* +0xf4 */
} TextMgr; /* size: 0xf8 */

typedef struct AppUiObj {
    unsigned char pad0[0x290];      /* +0x000 */
    unsigned char sub_290[0x49c];   /* +0x290 */
    void *obj_72c;                  /* +0x72c */
} AppUiObj; /* size: 0x730 */

/* TextMgr core API */
extern TextMgr *TextMgr_Destroy(TextMgr *m);
extern void TextMgr_ClearWindow(TextMgr *m, int is_main, int is_bg);
extern const void *TextMgr_DrawMessageById(TextMgr *m, int is_main, int msg_id,
                                           int x, int y, int a5, int a6,
                                           int flags, int a8, int a9);
extern void TextMgr_DrawString(TextMgr *m, int is_main, const void *str,
                               int x, int y, int a5, int is_bg,
                               int flags, int cx, int cy);
extern void TextMgr_LoadPalette(int is_main, int pal_idx, int has_red, int mode, int is_bg);

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_TEXT_ENGINE_H */
