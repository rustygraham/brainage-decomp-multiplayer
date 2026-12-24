#ifndef BRAINAGE_GAME_WORD_MEMORY_H
#define BRAINAGE_GAME_WORD_MEMORY_H

/* Canonical Wave 2 struct layouts for Word Memory and Syllable Count.
 * Merged verified byte offsets from word_memory_*.c, syllable_count_scene.c,
 * and word_memory_lifecycle_and_syllable_setup.c.
 * Uses standard C built-in types to avoid typedef clashes.
 */

#ifdef __cplusplus
extern "C" {
#endif

struct HwrMgr;
struct CanvasState;
struct SpriteGroup;
struct TextWordBox;

typedef struct WordMemoryGame {
    void *textMgr;                   /* +0x000 */
    struct HwrMgr *hwrMgr;           /* +0x004 */
    struct CanvasState *canvas;      /* +0x008 */
    struct SpriteGroup *renderGroup; /* +0x00c */
    void *fontRes;                   /* +0x010 */
    unsigned char rangeCtx[0x0c];    /* +0x014 */
    unsigned char surface[0x20];     /* +0x020 */
    void *rawWordFile;               /* +0x040 */
    signed char *wordListBuf;        /* +0x044 */
    int state;                       /* +0x048 */
    int timer;                       /* +0x04c */
    int hwrSlotId;                   /* +0x050 */
    signed char words[30][8];        /* +0x054 */
    unsigned short **utf16Words;     /* +0x144 */
    int foundCount;                  /* +0x148 */
    unsigned char found[30];         /* +0x14c */
    unsigned char clearBtnState;     /* +0x16a */
    unsigned char pad_16b;           /* +0x16b */
    int lockTimer;                   /* +0x16c */
    int okAnimTimer;                 /* +0x170 */
    int pad_174;                     /* +0x174 */
    int dupMsgTimer;                 /* +0x178 */
    int clearBtnId;                  /* +0x17c */
} WordMemoryGame; /* size: 0x180 */

typedef struct SyllableCountGame {
    void *textMgr;                   /* +0x00 */
    struct HwrMgr *hwrMgr;           /* +0x04 */
    struct CanvasState *canvas;      /* +0x08 */
    struct SpriteGroup *renderGroup; /* +0x0c */
    struct TextWordBox *wordPos;     /* +0x10 */
    int state;                       /* +0x14 */
    signed char *textBuf;            /* +0x18 */
    signed char *lines[10];          /* +0x1c */
    int waitTimer;                   /* +0x44 */
    int frameCount;                  /* +0x48 */
    int probIdx;                     /* +0x4c */
    int correctCount;                /* +0x50 */
    unsigned short answer;           /* +0x54 */
    unsigned short inputVal;         /* +0x56 */
    int hwrSlotId;                   /* +0x58 */
    int timer;                       /* +0x5c */
    int pad_60;                      /* +0x60 */
    int syllableCount;               /* +0x64 */
    int pad_68;                      /* +0x68 */
    int clearBtnId;                  /* +0x6c */
    unsigned char clearBtnState;     /* +0x70 */
    unsigned char pad_71[3];         /* +0x71 */
} SyllableCountGame; /* size: 0x74 */

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_WORD_MEMORY_H */
