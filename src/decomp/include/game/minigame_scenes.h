#ifndef BRAINAGE_GAME_MINIGAME_SCENES_H
#define BRAINAGE_GAME_MINIGAME_SCENES_H

/* Canonical Wave 8b struct layouts for HeadCount, Stroop, SpeedCount,
 * and ReadingAloud scenes. (NumberCrunchScene lives in game/flash_memory.h.)
 * Uses standard C built-in types to avoid typedef clashes.
 */

#ifdef __cplusplus
extern "C" {
#endif

struct HwrMgr;
struct CanvasState;
struct SpriteGroup;
struct TextBox;

typedef struct HeadCountScene {
    void *textMgr;                   /* +0x000 */
    struct HwrMgr *hwrMgr;           /* +0x004 */
    struct CanvasState *canvas;      /* +0x008 */
    struct SpriteGroup *renderGroup; /* +0x00c */
    int difficultyMode;              /* +0x010 */
    int walkX[32];                   /* +0x014 (0x80 bytes -> 0x094) */
    int inHouseCount;                /* +0x094 */
    int walkY[32];                   /* +0x098 (0x80 bytes -> 0x118) */
    unsigned char walkDir[32];       /* +0x118 (0x20 bytes -> 0x138) */
    unsigned char pad_138[4];        /* +0x138 */
    int state;                       /* +0x13c */
    int round;                       /* +0x140 */
    int timer;                       /* +0x144 */
    int roofVel;                     /* +0x148 */
    int wavesLeft;                   /* +0x14c */
    int in0;                         /* +0x150 */
    int out0;                        /* +0x154 */
    int in1;                         /* +0x158 */
    int out1;                        /* +0x15c */
    int answer;                      /* +0x160 */
    int answerWait;                  /* +0x164 */
    int score;                       /* +0x168 */
    int cooldowns[4];                /* +0x16c (0x10 bytes -> 0x17c) */
    int hwrSlotId;                   /* +0x17c */
    int clearBtnId;                  /* +0x180 */
    unsigned char btnPressed;        /* +0x184 */
    unsigned char pad_185[3];        /* +0x185 */
} HeadCountScene; /* size: 0x188 */

typedef struct StroopQuestion {
    int color; /* +0x00 */
    int word;  /* +0x04 */
} StroopQuestion; /* size: 0x08 */

typedef struct StroopScene {
    unsigned char renderGroup[0x258]; /* +0x000 */
    int renderX;                      /* +0x258 */
    int renderY;                      /* +0x25c */
    unsigned char renderPad260[0x1c]; /* +0x260 */
    int renderPal;                    /* +0x27c */
    unsigned char renderPad280[0x10]; /* +0x280 */
    unsigned char btnMgr[0x420];      /* +0x290 */
    int field_6b0;                    /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int substate;                     /* +0x6b8 */
    int field_6bc;                    /* +0x6bc */
    int field_6c0;                    /* +0x6c0 */
    int cancelFlag;                   /* +0x6c4 */
    int field_6c8;                    /* +0x6c8 */
    int timer;                        /* +0x6cc */
    int mode;                         /* +0x6d0 */
    int totalQuestions;               /* +0x6d4 */
    StroopQuestion questions[5];      /* +0x6d8 (0x28 bytes -> 0x700) */
    int curPos;                       /* +0x700 */
    int curIdx;                       /* +0x704 */
    int solvedCount;                  /* +0x708 */
    int missTotal;                    /* +0x70c */
    int missStreak;                   /* +0x710 */
    int feedback;                     /* +0x714 */
    int milestone;                    /* +0x718 */
    int milestonePos;                 /* +0x71c */
    int scroll;                       /* +0x720 */
    int okX;                          /* +0x724 */
    int okPos;                        /* +0x728 */
    void *micRec;                     /* +0x72c */
    int nextScene;                    /* +0x730 */
} StroopScene; /* size: 0x734 */

typedef struct SpeedCountScene {
    unsigned char renderGroup[0x290]; /* +0x000 */
    unsigned char btnMgr[0x420];      /* +0x290 */
    int pad_6b0;                      /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int timer;                        /* +0x6b8 */
    unsigned char pad_6bc[0x08];      /* +0x6bc */
    int sel;                          /* +0x6c4 */
    void *textMgr;                    /* +0x6c8 */
    int elapsedFrames;                /* +0x6cc */
    int donePressed;                  /* +0x6d0 */
    int pad_6d4;                      /* +0x6d4 */
} SpeedCountScene; /* size: 0x6d8 */

typedef struct ReadingAloudScene {
    unsigned char renderGroup[0x258]; /* +0x000 */
    int renderX;                      /* +0x258 */
    int renderY;                      /* +0x25c */
    unsigned char renderPad260[0x24]; /* +0x260 */
    int renderPrio;                   /* +0x284 */
    unsigned char renderPad288[8];    /* +0x288 */
    unsigned char btnMgr[0x420];      /* +0x290 */
    int field_6b0;                    /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int timer;                        /* +0x6b8 */
    int field_6bc;                    /* +0x6bc */
    int field_6c0;                    /* +0x6c0 */
    int field_6c4;                    /* +0x6c4 */
    int field_6c8;                    /* +0x6c8 */
    void *bmg;                        /* +0x6cc */
    struct TextBox *scrollMain;       /* +0x6d0 */
    struct TextBox *scrollSub;        /* +0x6d4 */
    void *fontObj;                    /* +0x6d8 */
    void *fontBuf;                    /* +0x6dc */
    void *canvasMain;                 /* +0x6e0 */
    void *canvasSub;                  /* +0x6e4 */
    unsigned char *pages[100];        /* +0x6e8 (0x190 bytes -> 0x878) */
    int curPage;                      /* +0x878 */
    int lastPage;                     /* +0x87c */
    int hasEndMark;                   /* +0x880 */
    int pageChars[100];               /* +0x884 (0x190 bytes -> 0xa14) */
    int pageFrames[100];              /* +0xa14 (0x190 bytes -> 0xba4) */
    int checkSpeedCheat;              /* +0xba4 */
    int hasBgm;                       /* +0xba8 */
    int isCredits;                    /* +0xbac */
    int btnAnimTimer;                 /* +0xbb0 */
    int totalChars;                   /* +0xbb4 */
} ReadingAloudScene; /* size: 0xbb8 */

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_MINIGAME_SCENES_H */
