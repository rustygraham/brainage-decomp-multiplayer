#ifndef BRAINAGE_GAME_RESULT_SCENE_H
#define BRAINAGE_GAME_RESULT_SCENE_H

/* Canonical Wave 5 struct layouts for ScoreBoard, RankingScene, and ResultScene.
 * Merged verified byte offsets from score_board_*.c and result_scene_*.c.
 * Uses standard C built-in types to avoid typedef clashes.
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ScoreBoardPage {
    int count;                  /* +0x00 */
    int placedRank;             /* +0x04 */
    int formatIds[3];           /* +0x08 (0x0c bytes -> 0x14) */
    unsigned short scores[3];   /* +0x14 (0x06 bytes -> 0x1a) */
    unsigned short pad_1a;      /* +0x1a */
    int digits[3][6];           /* +0x1c (0x48 bytes -> 0x64) */
    unsigned short slots[3];    /* +0x64 (0x06 bytes -> 0x6a) */
    unsigned short pad_6a;      /* +0x6a */
} ScoreBoardPage; /* size: 0x6c */

typedef struct ScoreBoardMgr {
    int curSlot;                /* +0x00 */
    int gameId;                 /* +0x04 */
    int curScore;               /* +0x08 */
    ScoreBoardPage pages[2];    /* +0x0c (0xd8 bytes -> 0xe4) */
    void *digitTileBuf;         /* +0xe4 */
    void *slotSigBufs[4];       /* +0xe8 (0x10 bytes -> 0xf8) */
} ScoreBoardMgr; /* size: 0xf8 */

typedef struct RankingScene {
    unsigned char renderGroup[0x290]; /* +0x000 */
    unsigned char btnMgr[0x420];      /* +0x290 */
    unsigned char pad_6b0[0x24];      /* +0x6b0 */
    ScoreBoardMgr scoreBoard;         /* +0x6d4 (0xf8 bytes -> 0x7cc) */
    unsigned char cardFlipped[3];     /* +0x7cc */
    unsigned char curPage;            /* +0x7cf */
    int entryCount;                   /* +0x7d0 */
    int backPressed;                  /* +0x7d4 */
    void *docDialog;                  /* +0x7d8 */
} RankingScene; /* size: 0x7dc */

typedef struct ResultScene {
    unsigned char renderGroup[0x250]; /* +0x000 */
    void *renderInst;                 /* +0x250 */
    int renderPad254;                 /* +0x254 */
    int renderX;                      /* +0x258 */
    int renderY;                      /* +0x25c */
    int renderScaleX;                 /* +0x260 */
    int renderScaleY;                 /* +0x264 */
    int renderAnimFlag;               /* +0x268 */
    unsigned char renderPad26c[0x10]; /* +0x26c */
    int renderAlpha;                  /* +0x27c */
    unsigned char renderPad280[0x10]; /* +0x280 */
    unsigned char btnMgr[0x420];      /* +0x290 */
    int f_6b0;                        /* +0x6b0 */
    int f_6b4;                        /* +0x6b4 */
    int f_6b8;                        /* +0x6b8 */
    int f_6bc;                        /* +0x6bc */
    int f_6c0;                        /* +0x6c0 */
    int f_6c4;                        /* +0x6c4 */
    int f_6c8;                        /* +0x6c8 */
    int sceneId;                      /* +0x6cc */
    int f_6d0;                        /* +0x6d0 */
    int f_6d4;                        /* +0x6d4 */
    int f_6d8;                        /* +0x6d8 */
    int f_6dc;                        /* +0x6dc */
    int f_6e0;                        /* +0x6e0 */
    int f_6e4;                        /* +0x6e4 */
    int f_6e8;                        /* +0x6e8 */
    int f_6ec;                        /* +0x6ec */
    int f_6f0;                        /* +0x6f0 */
    int finalScore;                   /* +0x6f4 */
    int f_6f8;                        /* +0x6f8 */
    int f_6fc;                        /* +0x6fc */
    int f_700;                        /* +0x700 */
    int f_704;                        /* +0x704 */
    int f_708;                        /* +0x708 */
    int f_70c;                        /* +0x70c */
    int gameId;                       /* +0x710 */
    int f_714;                        /* +0x714 */
    int f_718;                        /* +0x718 */
    int f_71c;                        /* +0x71c */
    int f_720;                        /* +0x720 */
    int f_724;                        /* +0x724 */
    int f_728;                        /* +0x728 */
    int f_72c;                        /* +0x72c */
    int f_730;                        /* +0x730 */
    int f_734[3];                     /* +0x734 */
    int f_740;                        /* +0x740 */
    int f_744;                        /* +0x744 */
    int f_748;                        /* +0x748 */
    void *textMgr;                    /* +0x74c */
    int vsRank;                       /* +0x750 */
    int vsPlayerCount;                /* +0x754 */
    int vsScores[16];                 /* +0x758 (0x40 bytes -> 0x798) */
    unsigned char sub_798[0x704];     /* +0x798 */
    int showingAdvice;                /* +0xe9c */
    int f_ea0;                        /* +0xea0 */
    int f_ea4;                        /* +0xea4 */
    ScoreBoardMgr scoreBoard;         /* +0xea8 (0xf8 bytes -> 0xfa0) */
} ResultScene; /* size: 0xfa0 */

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_RESULT_SCENE_H */
