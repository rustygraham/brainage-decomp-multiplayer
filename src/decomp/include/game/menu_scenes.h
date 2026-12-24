#ifndef BRAINAGE_GAME_MENU_SCENES_H
#define BRAINAGE_GAME_MENU_SCENES_H

/* Canonical Wave 8b struct layouts for GameSelectScene, InterviewScene,
 * and SudokuDownloadScene.
 * Uses standard C built-in types to avoid typedef clashes.
 */

#ifdef __cplusplus
extern "C" {
#endif

struct DocDialog;

typedef struct GameSelectScene {
    unsigned char renderGroup[0x250]; /* +0x000 */
    void *renderInst;                 /* +0x250 */
    int renderPad254;                 /* +0x254 */
    int renderX;                      /* +0x258 */
    int renderY;                      /* +0x25c */
    unsigned char pad_260[8];         /* +0x260 */
    int renderAnimFlag;               /* +0x268 */
    unsigned char pad_26c[0x10];      /* +0x26c */
    int renderPal;                    /* +0x27c */
    int renderField280;               /* +0x280 */
    int renderPrio;                   /* +0x284 */
    unsigned char pad_288[8];         /* +0x288 */
    unsigned char btnMgr[0x410];      /* +0x290 */
    int btnKeyId;                     /* +0x6a0 */
    int btnKeyMask;                   /* +0x6a4 */
    int btnKeyEnabled;                /* +0x6a8 */
    int pad_6ac;                      /* +0x6ac */
    int field_6b0;                    /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int timer;                        /* +0x6b8 */
    int field_6bc;                    /* +0x6bc */
    int field_6c0;                    /* +0x6c0 */
    int sel;                          /* +0x6c4 */
    int field_6c8;                    /* +0x6c8 */
    int nextScene;                    /* +0x6cc */
    int field_6d0;                    /* +0x6d0 */
    int field_6d4;                    /* +0x6d4 */
    int field_6d8;                    /* +0x6d8 */
    int field_6dc;                    /* +0x6dc */
    int field_6e0;                    /* +0x6e0 */
    int field_6e4;                    /* +0x6e4 */
    int field_6e8;                    /* +0x6e8 */
    int field_6ec;                    /* +0x6ec */
    int field_6f0;                    /* +0x6f0 */
    int field_6f4;                    /* +0x6f4 */
    int unlocked[10];                 /* +0x6f8 */
    int played[10];                   /* +0x720 */
    int field_748;                    /* +0x748 */
    int field_74c;                    /* +0x74c */
    int field_750;                    /* +0x750 */
    int field_754;                    /* +0x754 */
    int field_758;                    /* +0x758 */
    int field_75c;                    /* +0x75c */
    int field_760;                    /* +0x760 */
    int field_764;                    /* +0x764 */
    int field_768;                    /* +0x768 */
    void *recordGraph;                /* +0x76c */
    int field_770;                    /* +0x770 */
    int field_774;                    /* +0x774 */
    int field_778;                    /* +0x778 */
    int field_77c;                    /* +0x77c */
    int field_780;                    /* +0x780 */
    struct DocDialog *docDialog;      /* +0x784 */
    unsigned char *iconBuf;           /* +0x788 */
} GameSelectScene; /* size: 0x78c */

typedef struct InterviewScene {
    unsigned char renderGroup[0x290]; /* +0x000 */
    unsigned char btnMgr[0x420];      /* +0x290 */
    int field_6b0;                    /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int timer;                        /* +0x6b8 */
    int field_6bc;                    /* +0x6bc */
    int field_6c0;                    /* +0x6c0 */
    int field_6c4;                    /* +0x6c4 */
    int field_6c8;                    /* +0x6c8 */
    int field_6cc;                    /* +0x6cc */
    int field_6d0;                    /* +0x6d0 */
    int field_6d4;                    /* +0x6d4 */
    int field_6d8;                    /* +0x6d8 */
    int field_6dc;                    /* +0x6dc */
    int field_6e0;                    /* +0x6e0 */
    struct DocDialog *docDialog;      /* +0x6e4 */
    void *canvas;                     /* +0x6e8 */
} InterviewScene; /* size: 0x6ec */

typedef struct SudokuDownloadScene {
    unsigned char renderGroup[0x250]; /* +0x000 */
    void *renderInst;                 /* +0x250 */
    int renderPad254;                 /* +0x254 */
    int renderX;                      /* +0x258 */
    int renderY;                      /* +0x25c */
    unsigned char pad_260[8];         /* +0x260 */
    int renderAnimFlag;               /* +0x268 */
    unsigned char pad_26c[0x14];      /* +0x26c */
    int renderField280;               /* +0x280 */
    unsigned char pad_284[0x0c];      /* +0x284 */
    unsigned char btnMgr[0x410];      /* +0x290 */
    int btnKeyId;                     /* +0x6a0 */
    int btnKeyMask;                   /* +0x6a4 */
    int btnKeyEnabled;                /* +0x6a8 */
    int pad_6ac;                      /* +0x6ac */
    int field_6b0;                    /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int timer;                        /* +0x6b8 */
    int field_6bc;                    /* +0x6bc */
    int field_6c0;                    /* +0x6c0 */
    int field_6c4;                    /* +0x6c4 */
    int field_6c8;                    /* +0x6c8 */
    struct DocDialog *docDialog;      /* +0x6cc */
    void *textMgr;                    /* +0x6d0 */
    unsigned char *dlBuf;             /* +0x6d4 */
    int field_6d8;                    /* +0x6d8 */
    int field_6dc;                    /* +0x6dc */
    int field_6e0;                    /* +0x6e0 */
    int field_6e4;                    /* +0x6e4 */
    int field_6e8;                    /* +0x6e8 */
} SudokuDownloadScene; /* size: 0x6ec */

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_MENU_SCENES_H */
