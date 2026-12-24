#ifndef BRAINAGE_GAME_CALC_H
#define BRAINAGE_GAME_CALC_H

/* Canonical Wave 2 struct layouts for Calculations (x20/x100) and Triangle Math.
 * Merged verified byte offsets from calc_update.c, calc_render_problems.c,
 * calc_problem_gen.c, calc_session_reset.c, calc_scene_lifecycle.c,
 * calc_input_check.c, calc_answer_setup.c, calc_draw_frame.c, calc_input_setup.c.
 * Uses standard C built-in types to avoid typedef clashes.
 */

#ifdef __cplusplus
extern "C" {
#endif

struct HwrMgr;

typedef struct CalcWork {
    int mode;                         /* +0x000 */
    int isVoiceMode;                  /* +0x004 */
    int field_08;                     /* +0x008 */
    int field_0c;                     /* +0x00c */
    short state;                      /* +0x010 */
    short substate;                   /* +0x012 */
    int frame;                        /* +0x014 */
    int field_18;                     /* +0x018 */
    int field_1c;                     /* +0x01c */
    int waitTimer;                    /* +0x020 */
    int hwrTimer;                     /* +0x024 */
    int field_28;                     /* +0x028 */
    int nextScene;                    /* +0x02c */
    int voiceRetry;                   /* +0x030 */
    int scroll;                       /* +0x034 */
    int drawCnt;                      /* +0x038 */
    int totalQuestions;               /* +0x03c */
    int curQuestion;                  /* +0x040 */
    int correctCount;                 /* +0x044 */
    int finishFrame;                  /* +0x048 */
    int curAns;                       /* +0x04c */
    int nextAns;                      /* +0x050 */
    int lhs[100];                     /* +0x054 (0x190 bytes -> 0x1e4) */
    int rhs[100];                     /* +0x1e4 (0x190 bytes -> 0x374) */
    int ops[100];                     /* +0x374 (0x190 bytes -> 0x504) */
    int isCorrect;                    /* +0x504 */
    int inputA[2];                    /* +0x508 */
    int inputB[2];                    /* +0x510 */
    int inputC[2];                    /* +0x518 */
    unsigned short hwrBuf[2];         /* +0x520 */
    int whScores[16];                 /* +0x524 (0x40 bytes -> 0x564) */
    int whCount;                      /* +0x564 */
    int field_568;                    /* +0x568 */
    int field_56c;                    /* +0x56c */
    unsigned char renderGroup[0x250]; /* +0x570 */
    void *renderInst;                 /* +0x7c0 */
    int renderPad254;                 /* +0x7c4 */
    int renderX;                      /* +0x7c8 */
    int renderY;                      /* +0x7cc */
    unsigned char renderTail[0x24];   /* +0x7d0 */
    int renderPrio;                   /* +0x7f4 */
    unsigned char renderPad288[8];    /* +0x7f8 */
    unsigned char btnMgr[0x420];      /* +0x800 */
    void *canvas;                     /* +0xc20 */
    struct HwrMgr *hwrMgr;            /* +0xc24 */
    int hwrSlotA;                     /* +0xc28 */
    int hwrSlotB;                     /* +0xc2c */
    void *micRec;                     /* +0xc30 */
} CalcWork; /* size: 0xc34 */

typedef struct TriangleMathWork {
    int difficulty;                   /* +0x000 */
    short state;                      /* +0x004 */
    short substate;                   /* +0x006 */
    int frame;                        /* +0x008 */
    int pad_00c;                      /* +0x00c */
    int waitTimer;                    /* +0x010 */
    int field_14;                     /* +0x014 */
    int nextScene;                    /* +0x018 */
    int scrollY;                      /* +0x01c */
    int targetY;                      /* +0x020 */
    int drawCnt;                      /* +0x024 */
    int curQuestion;                  /* +0x028 */
    int correctCount;                 /* +0x02c */
    int finishFrame;                  /* +0x030 */
    int ans[10];                      /* +0x034 */
    int nums[10][4];                  /* +0x05c */
    int ops[10][6];                   /* +0x0fc */
    int isCorrect;                    /* +0x1ec */
    int curA;                         /* +0x1f0 */
    int curB;                         /* +0x1f4 */
    int curC;                         /* +0x1f8 */
    unsigned short hwrBuf[2];         /* +0x1fc */
    unsigned char renderGroup[0x258]; /* +0x200 */
    int renderX;                      /* +0x458 */
    int renderY;                      /* +0x45c */
    unsigned char renderTail[0x30];   /* +0x460 */
    unsigned char btnMgr[0x420];      /* +0x490 */
    void *canvas;                     /* +0x8b0 */
    struct HwrMgr *hwrMgr;            /* +0x8b4 */
    int hwrSlot;                      /* +0x8b8 */
} TriangleMathWork; /* size: 0x8bc */

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_CALC_H */
