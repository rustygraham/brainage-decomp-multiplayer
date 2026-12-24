#ifndef BRAINAGE_GAME_SUDOKU_H
#define BRAINAGE_GAME_SUDOKU_H

/* Canonical Wave 3 struct layouts for the Sudoku engine
 * (PuzzleList, Cell, Board, SuspendSlot, Record, Scene, Lesson, Guide).
 * Uses standard C built-in types to avoid typedef clashes.
 */

#ifdef __cplusplus
extern "C" {
#endif

struct SudokuBoard;

typedef struct SudokuPuzzleEntry {
    unsigned short id;      /* +0x00 */
    unsigned short srcType; /* +0x02 (0=ROM .dat, 1=downloaded save) */
    unsigned short dataIdx; /* +0x04 */
    unsigned short record;  /* +0x06 */
    unsigned char cleared;  /* +0x08 */
    unsigned char pad_09;   /* +0x09 */
} SudokuPuzzleEntry; /* size: 0x0a */

typedef struct SudokuRawPuzzle {
    unsigned short id;            /* +0x00 */
    unsigned short field_02;      /* +0x02 */
    unsigned char field_04;       /* +0x04 */
    unsigned char diff;           /* +0x05 */
    unsigned char field_06;       /* +0x06 */
    unsigned char solution[0x29]; /* +0x07..+0x2f */
    unsigned char clues[0x2c];    /* +0x30..+0x5b (0x29 board + 3B tail) */
} SudokuRawPuzzle; /* size: 0x5c */

typedef struct SudokuPuzzleList {
    int curMode;                     /* +0x000 */
    int difficulty;                  /* +0x004 */
    int curIdx;                      /* +0x008 */
    SudokuPuzzleEntry entries[48];   /* +0x00c */
    int count;                       /* +0x1ec */
    SudokuRawPuzzle puzzleBuf;       /* +0x1f0 */
    unsigned char isResume;          /* +0x24c */
    unsigned char useHints;          /* +0x24d */
    unsigned char pad_24e[2];        /* +0x24e */
} SudokuPuzzleList; /* size: 0x250 */

typedef struct SudokuCellCoord {
    signed char r; /* +0x00 */
    signed char c; /* +0x01 */
} SudokuCellCoord; /* size: 0x02 */

typedef struct SudokuCell {
    int state;                 /* +0x00 (0=given, 1=player, 2=memo, 3=empty) */
    struct SudokuBoard *board; /* +0x04 */
    signed char row;           /* +0x08 */
    signed char col;           /* +0x09 */
    unsigned char miniMapX;    /* +0x0a */
    unsigned char miniMapY;    /* +0x0b */
    unsigned char val;         /* +0x0c */
    unsigned char memo[3][3];  /* +0x0d */
    unsigned char answer;      /* +0x16 */
    unsigned char pad;         /* +0x17 */
} SudokuCell; /* size: 0x18 */

typedef struct SudokuBoard {
    SudokuCell cells[9][9];    /* +0x000 */
    SudokuCell undoCell;       /* +0x798 */
    unsigned char dirty;       /* +0x7b0 */
    unsigned char pad_7b1[3];  /* +0x7b1 */
} SudokuBoard; /* size: 0x7b4 */

typedef struct SudokuSuspendSlot {
    unsigned int hdr;              /* +0x000 */
    unsigned char mode;            /* +0x004 */
    unsigned char difficulty;      /* +0x005 */
    unsigned short puzzleId;       /* +0x006 */
    unsigned int timer;            /* +0x008 */
    unsigned char mistakes;        /* +0x00c */
    unsigned char boardData[405];  /* +0x00d */
    unsigned char pad_1a2[2];      /* +0x1a2 */
} SudokuSuspendSlot; /* size: 0x1a4 */

typedef struct SudokuRecord {
    unsigned int flags : 2;
    unsigned int diff : 2;
    unsigned int time : 28;
} SudokuRecord; /* size: 0x04 */

typedef struct SudokuSpriteDraw {
    unsigned char pad_000[0x250]; /* +0x000 */
    void *f_250;                  /* +0x250 */
    unsigned char pad_254[4];     /* +0x254 */
    int x;                        /* +0x258 */
    int y;                        /* +0x25c */
    int scaleX;                   /* +0x260 */
    int scaleY;                   /* +0x264 */
    int f_268;                    /* +0x268 */
    unsigned char pad_26c[4];     /* +0x26c */
    int f_270;                    /* +0x270 */
    unsigned char pad_274[0x0c];  /* +0x274 */
    int f_280;                    /* +0x280 */
    int f_284;                    /* +0x284 */
    unsigned short pad_288;       /* +0x288 */
    unsigned short f_28a;         /* +0x28a */
    unsigned char pad_28c[4];     /* +0x28c */
} SudokuSpriteDraw; /* size: 0x290 */

typedef struct SudokuScene {
    void *vtable;                    /* +0x00000 */
    SudokuSpriteDraw spriteGroup;    /* +0x00004 (size 0x290) */
    unsigned char btnMgr[0x410];     /* +0x00294 */
    int field_6a4;                   /* +0x006a4 */
    int field_6a8;                   /* +0x006a8 */
    int field_6ac;                   /* +0x006ac */
    int pad_6b0;                     /* +0x006b0 */
    int field_6b4;                   /* +0x006b4 */
    int state;                       /* +0x006b8 */
    int substate;                    /* +0x006bc */
    int field_6c0;                   /* +0x006c0 */
    int field_6c4;                   /* +0x006c4 */
    int field_6c8;                   /* +0x006c8 */
    int pad_6cc;                     /* +0x006cc */
    int timer;                       /* +0x006d0 */
    int mode;                        /* +0x006d4 */
    int puzzleIdx;                   /* +0x006d8 */
    int mistakes;                    /* +0x006dc */
    unsigned char isCleared;         /* +0x006e0 */
    unsigned char pad_6e1[3];        /* +0x006e1 */
    void *textMgr;                   /* +0x006e4 */
    unsigned char canvas[0x101b4];   /* +0x006e8 */
    void *hwrMgr;                    /* +0x1089c */
    int field_108a0;                 /* +0x108a0 */
    SudokuBoard board;               /* +0x108a4 (size 0x7b4 -> 0x11058) */
    SudokuCell *curCell;             /* +0x11058 */
    SudokuCell *prevCell;            /* +0x1105c */
    int field_11060;                 /* +0x11060 */
    unsigned char btnMgr1[0x420];    /* +0x11064 */
    unsigned char btnMgr2[0x420];    /* +0x11484 */
    unsigned char btnMgr3[0x420];    /* +0x118a4 */
    SudokuCellCoord hints[3];        /* +0x11cc4 */
    unsigned char canEdit;           /* +0x11cca */
    unsigned char flag_11ccb;        /* +0x11ccb */
    unsigned char flag_11ccc;        /* +0x11ccc */
    unsigned char pad_11ccd[3];      /* +0x11ccd */
    int field_11cd0;                 /* +0x11cd0 */
    SudokuCell scratchCell;          /* +0x11cd4 (size 0x18 -> 0x11cec) */
    int field_11cec;                 /* +0x11cec */
    void *mem_11cf0;                 /* +0x11cf0 */
    void *mem_11cf4;                 /* +0x11cf4 */
    unsigned char flag_11cf8;        /* +0x11cf8 */
    unsigned char flag_11cf9;        /* +0x11cf9 */
    unsigned char flag_11cfa;        /* +0x11cfa */
    unsigned char pad_11cfb;         /* +0x11cfb */
    int field_11cfc;                 /* +0x11cfc */
    int field_11d00;                 /* +0x11d00 */
    int field_11d04;                 /* +0x11d04 */
    int field_11d08;                 /* +0x11d08 */
    int field_11d0c;                 /* +0x11d0c */
    int dx;                          /* +0x11d10 */
    int dy;                          /* +0x11d14 */
    int field_11d18;                 /* +0x11d18 */
    int field_11d1c;                 /* +0x11d1c */
    unsigned char flag_11d20;        /* +0x11d20 */
    unsigned char flag_11d21;        /* +0x11d21 */
    unsigned char flag_11d22;        /* +0x11d22 */
    unsigned char pad_11d23;         /* +0x11d23 */
} SudokuScene; /* size: 0x11d24 */

typedef struct SudokuLessonScene {
    unsigned char pad_000[0x30];      /* +0x000 */
    unsigned char palCycle[6][0x20];  /* +0x030 */
    unsigned char pad_0f0[4];         /* +0x0f0 */
    unsigned char renderGroup[0x290]; /* +0x0f4 */
    unsigned char btnMgr[0x420];      /* +0x384 */
    void *docDialog;                  /* +0x7a4 */
} SudokuLessonScene; /* size: 0x7a8 */

typedef struct SudokuHintCell {
    int f00;        /* +0x00 */
    int f04;        /* +0x04 */
    signed char x;  /* +0x08 */
    signed char y;  /* +0x09 */
} SudokuHintCell; /* size: 0x0c */

typedef struct SudokuGuideScene {
    unsigned char pad_000[0x28];      /* +0x000 */
    unsigned char renderGroup[0x290]; /* +0x028 */
    unsigned char btnMgr[0x420];      /* +0x2b8 */
    void *docDialog;                  /* +0x6d8 */
} SudokuGuideScene; /* size: 0x6dc */

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_SUDOKU_H */
