#ifndef BRAINAGE_GAME_FLASH_MEMORY_H
#define BRAINAGE_GAME_FLASH_MEMORY_H

/* Canonical struct layouts for Flash Memory (Low to High) & Number Crunch.
 * Merged verified byte offsets from flash_memory_gen.c, flash_memory_render.c,
 * flash_memory_update.c, flash_memory_init_and_number_crunch_core.c,
 * and number_crunch_scene.c. Uses standard C built-in types to avoid clashes.
 */

#ifdef __cplusplus
extern "C" {
#endif

struct HwrMgr;

typedef struct FlashMemoryCell {
    int id;  /* +0x00 */
    int num; /* +0x04 */
    int x;   /* +0x08 */
    int y;   /* +0x0c */
} FlashMemoryCell; /* size: 0x10 */

typedef struct FlashMemoryGame {
    unsigned char renderGroup[0x258]; /* +0x000 */
    int renderX;                      /* +0x258 */
    int renderY;                      /* +0x25c */
    unsigned char renderTail[0x30];   /* +0x260 */
    unsigned char btnMgr[0x420];      /* +0x290 */
    int field_6b0;                    /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int timer;                        /* +0x6b8 */
    int field_6bc;                    /* +0x6bc */
    int field_6c0;                    /* +0x6c0 */
    int field_6c4;                    /* +0x6c4 */
    int field_6c8;                    /* +0x6c8 */
    FlashMemoryCell cells[16];        /* +0x6cc (0x100 bytes -> 0x7cc) */
    unsigned char pad_7cc[8];         /* +0x7cc */
    int field_7d4;                    /* +0x7d4 */
    int field_7d8;                    /* +0x7d8 */
    int level;                        /* +0x7dc */
    int count;                        /* +0x7e0 */
    int field_7e4;                    /* +0x7e4 */
    int curIdx;                       /* +0x7e8 */
    int revealTimer;                  /* +0x7ec */
    int field_7f0;                    /* +0x7f0 */
    int score;                        /* +0x7f4 */
    int showNumbers;                  /* +0x7f8 */
    int flag_7fc;                     /* +0x7fc */
    int mark;                         /* +0x800 */
    void *textMgr;                    /* +0x804 */
} FlashMemoryGame; /* size: 0x808 */

typedef struct NumberCrunchItem {
    int type;  /* +0x00 */
    int color; /* +0x04 */
    int f_08;  /* +0x08 */
    int mode;  /* +0x0c */
    int x;     /* +0x10 */
    int y;     /* +0x14 */
    int vx;    /* +0x18 */
    int vy;    /* +0x1c */
} NumberCrunchItem; /* size: 0x20 */

typedef struct NumberCrunchRound {
    int kind;   /* +0x00 */
    int target; /* +0x04 */
    int pad_08; /* +0x08 */
} NumberCrunchRound; /* size: 0x0c */

typedef struct NumberCrunchScene {
    unsigned char renderGroup[0x250]; /* +0x00000 */
    void *renderInst;                 /* +0x00250 */
    int pad_254;                      /* +0x00254 */
    int renderX;                      /* +0x00258 */
    int renderY;                      /* +0x0025c */
    int scaleX;                       /* +0x00260 */
    int scaleY;                       /* +0x00264 */
    int renderAnimFlag;               /* +0x00268 */
    int f_26c;                        /* +0x0026c */
    int f_270;                        /* +0x00270 */
    unsigned char pad_274[8];         /* +0x00274 */
    int renderPal;                    /* +0x0027c */
    unsigned char pad_280[8];         /* +0x00280 */
    unsigned short renderRot;         /* +0x00288 */
    unsigned short pad_28a;           /* +0x0028a */
    int pad_28c;                      /* +0x0028c */
    unsigned char btnMgr[0x420];      /* +0x00290 */
    int field_6b0;                    /* +0x006b0 */
    int state;                        /* +0x006b4 */
    int timer;                        /* +0x006b8 */
    int field_6bc;                    /* +0x006bc */
    int field_6c0;                    /* +0x006c0 */
    int field_6c4;                    /* +0x006c4 */
    int pad_6c8;                      /* +0x006c8 */
    NumberCrunchItem items[15];       /* +0x006cc (0x1e0 bytes -> 0x8ac) */
    NumberCrunchRound rounds[25];     /* +0x008ac (0x12c bytes -> 0x9d8) */
    int itemCount;                    /* +0x009d8 */
    int totalRounds;                  /* +0x009dc */
    int roundIdx;                     /* +0x009e0 */
    int answer;                       /* +0x009e4 */
    int f9e8;                         /* +0x009e8 */
    int f9ec;                         /* +0x009ec */
    int displayNum;                   /* +0x009f0 */
    int f9f4;                         /* +0x009f4 */
    int roundTimer;                   /* +0x009f8 */
    int f9fc;                         /* +0x009fc */
    int fa00;                         /* +0x00a00 */
    unsigned char canvas[0x101b4];    /* +0x00a04 (0x101b4 bytes -> 0x10bb8) */
    void *textMgr;                    /* +0x10bb8 */
    struct HwrMgr *hwrMgr;            /* +0x10bbc */
    int hwrSlotId;                    /* +0x10bc0 */
    int hwrErr;                       /* +0x10bc4 */
} NumberCrunchScene; /* size: 0x10bc8 */

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_FLASH_MEMORY_H */
