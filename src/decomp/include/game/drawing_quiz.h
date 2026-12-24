#ifndef BRAINAGE_GAME_DRAWING_QUIZ_H
#define BRAINAGE_GAME_DRAWING_QUIZ_H

/* Canonical Wave 2 struct layouts for Daily Test Drawing Quiz & Drawing Gallery.
 * Merged verified byte offsets from drawing_quiz_update.c, drawing_quiz_init.cpp,
 * drawing_gallery_init.c, drawing_gallery_update.c, and drawing_gallery_render_2p_3p.c.
 * Uses standard C built-in types to avoid typedef clashes.
 */

#ifdef __cplusplus
extern "C" {
#endif

struct DocDialog;
struct TextMgr;

typedef struct DrawingQuizCanvas {
    unsigned char pad_00[0x90];     /* +0x00000 */
    int unk90;                      /* +0x00090 */
    unsigned char pad_94[0x08];     /* +0x00094 */
    int unk9c;                      /* +0x0009c */
    unsigned char pad_a0[0x10114];  /* +0x000a0 */
} DrawingQuizCanvas; /* size: 0x101b4 */

typedef struct DrawingQuizScene {
    unsigned char renderGroup[0x250]; /* +0x00000 */
    void *renderInst;                 /* +0x00250 */
    int pad_254;                      /* +0x00254 */
    int renderX;                      /* +0x00258 */
    int renderY;                      /* +0x0025c */
    unsigned char pad_260[8];         /* +0x00260 */
    int renderAnimFlag;               /* +0x00268 */
    unsigned char pad_26c[0x18];      /* +0x0026c */
    int renderPrio;                   /* +0x00284 */
    unsigned char pad_288[8];         /* +0x00288 */
    unsigned char btnMgr[0x410];      /* +0x00290 */
    int field_6a0;                    /* +0x006a0 */
    int field_6a4;                    /* +0x006a4 */
    int dialogReady;                  /* +0x006a8 */
    int pad_6ac;                      /* +0x006ac */
    int field_6b0;                    /* +0x006b0 */
    int state;                        /* +0x006b4 */
    int subTimer;                     /* +0x006b8 */
    int field_6bc;                    /* +0x006bc */
    int field_6c0;                    /* +0x006c0 */
    int selBtn;                       /* +0x006c4 */
    int pad_6c8;                      /* +0x006c8 */
    struct DocDialog *dialog;         /* +0x006cc */
    struct TextMgr *textMgr;          /* +0x006d0 */
    DrawingQuizCanvas canvas;         /* +0x006d4 (0x101b4 bytes -> 0x10888) */
    int drawIdx;                      /* +0x10888 */
    int reviewIdx;                    /* +0x1088c */
    int drawTimer;                    /* +0x10890 */
    int selectedIds[3];               /* +0x10894 (0x0c bytes -> 0x108a0) */
    int themeIds[0x51];               /* +0x108a0 (0x144 bytes -> 0x109e4) */
    int field_109e4;                  /* +0x109e4 */
    int nextBtnId;                    /* +0x109e8 */
    int showClearBtn;                 /* +0x109ec */
    int isPractice;                   /* +0x109f0 */
    void *drawBufs[3];                /* +0x109f4 (0x0c bytes -> 0x10a00) */
    void *refBufs[3];                 /* +0x10a00 (0x0c bytes -> 0x10a0c) */
    int themeOffset;                  /* +0x10a0c */
} DrawingQuizScene; /* size: 0x10a10 */

typedef struct DrawingGalleryScene {
    unsigned char renderGroup[0x250]; /* +0x000 */
    void *renderInst;                 /* +0x250 */
    int pad_254;                      /* +0x254 */
    int renderX;                      /* +0x258 */
    int renderY;                      /* +0x25c */
    unsigned char pad_260[8];         /* +0x260 */
    int renderAnimFlag;               /* +0x268 */
    unsigned char pad_26c[0x24];      /* +0x26c */
    unsigned char btnMgr[0x420];      /* +0x290 */
    int field_6b0;                    /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int subTimer;                     /* +0x6b8 */
    int field_6bc;                    /* +0x6bc */
    int field_6c0;                    /* +0x6c0 */
    int selBtn;                       /* +0x6c4 */
    int nextScene;                    /* +0x6c8 */
    int slotIdx;                      /* +0x6cc */
    int layout;                       /* +0x6d0 */
    int field_6d4;                    /* +0x6d4 */
    int enabled[4];                   /* +0x6d8 */
    int field_6e8;                    /* +0x6e8 */
    int field_6ec;                    /* +0x6ec */
} DrawingGalleryScene; /* size: 0x6f0 */

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_DRAWING_QUIZ_H */
