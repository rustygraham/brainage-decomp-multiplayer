#ifndef BRAINAGE_GAME_RECOGNITION_H
#define BRAINAGE_GAME_RECOGNITION_H

/* Canonical struct layouts for Handwriting (Decuma) & Voice (ASR) bridge.
 * Single consolidated header merging verified byte offsets from
 * hwr_worker_thread.c, hwr_mgr.c, hwr_mgr_update.c, mic_hwr_lifecycle.c,
 * and mic_rec_core.c. Uses standard C built-in types to avoid typedef clashes.
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct HwrPoint16 {
    short x; /* +0x00 */
    short y; /* +0x02 */
} HwrPoint16; /* size: 0x04 */

typedef struct HwrStroke {
    int count;       /* +0x00 */
    HwrPoint16 *pts; /* +0x04 */
} HwrStroke; /* size: 0x08 */

typedef struct HwrStrokeGroup {
    int strokeCount;    /* +0x00 */
    HwrStroke *strokes; /* +0x04 */
} HwrStrokeGroup; /* size: 0x08 */

typedef struct HwrGridBox {
    int pad_00[3]; /* +0x00 */
    int minY;      /* +0x0c */
    int minX;      /* +0x10 */
    int maxY;      /* +0x14 */
    int maxX;      /* +0x18 */
} HwrGridBox; /* size: 0x1c */

typedef struct HwrFilter {
    unsigned int flags; /* +0x00 */
    unsigned int mode;  /* +0x04 */
} HwrFilter; /* size: 0x08 */

typedef struct HwrSub0 {
    unsigned int pad_00;  /* +0x00 */
    unsigned int f04;     /* +0x04 */
    unsigned int pad_08;  /* +0x08 */
    unsigned short f0c;   /* +0x0c */
    unsigned short f0e;   /* +0x0e */
} HwrSub0; /* size: 0x10 */

typedef struct HwrSub2 {
    HwrFilter filter;           /* +0x00 */
    unsigned char pad_08[0x14]; /* +0x08 */
    int f1c;                    /* +0x1c */
    int f20;                    /* +0x20 */
    unsigned char pad_24[8];    /* +0x24 */
    unsigned int f2c;           /* +0x2c */
} HwrSub2; /* size: 0x30 */

typedef struct HwrSubBuf {
    unsigned short *buf; /* +0x00 */
    int cap;             /* +0x04 */
    int score;           /* +0x08 */
} HwrSubBuf; /* size: 0x0c */

typedef struct HwrSlot {
    int slotIdx;                   /* +0x000 */
    unsigned int seq;              /* +0x004 */
    int kind;                      /* +0x008 */
    int minX;                      /* +0x00c */
    int minY;                      /* +0x010 */
    int maxX;                      /* +0x014 */
    int maxY;                      /* +0x018 */
    void *recogCtx;                /* +0x01c */
    HwrSub0 *sub0;                 /* +0x020 */
    unsigned short cand0A[16];     /* +0x024 */
    unsigned short cand0B[16];     /* +0x044 */
    int scores0[16];               /* +0x064 */
    int strokes0[16];              /* +0x0a4 */
    unsigned short cand1Prev[16];  /* +0x0e4 */
    unsigned short cand1A[16];     /* +0x104 */
    unsigned short cand1B[16];     /* +0x124 */
    int scores1[16];               /* +0x144 */
    int strokes1[16];              /* +0x184 */
    HwrSub2 *sub2;                 /* +0x1c4 */
    int pad_1c8;                   /* +0x1c8 */
    HwrSubBuf res2[2];             /* +0x1cc */
    unsigned short res2Buf[2][4];  /* +0x1e4 */
    unsigned char pad_1f4[8];      /* +0x1f4 */
    void *buf1fc;                  /* +0x1fc */
    void *buf200;                  /* +0x200 */
    void *buf204;                  /* +0x204 */
    HwrPoint16 *ptsBuf208;         /* +0x208 */
    HwrStroke *strokes20c;         /* +0x20c */
    int strokeStart;               /* +0x210 */
    int ptCnt;                     /* +0x214 */
    int strokeCnt;                 /* +0x218 */
    int res2Idx;                   /* +0x21c */
    int field_220;                 /* +0x220 */
    int expectedAns;               /* +0x224 */
    unsigned short dict[30][4];    /* +0x228 */
    int dictCnt;                   /* +0x318 */
    int subMode;                   /* +0x31c */
    int resultVal;                 /* +0x320 */
    unsigned short wordA[16];      /* +0x324 */
    unsigned short wordB[16];      /* +0x344 */
    int delayTimer;                /* +0x364 */
    int field_368;                 /* +0x368 */
    unsigned char active;          /* +0x36c */
    unsigned char resetReq;        /* +0x36d */
    unsigned char pad_36e;         /* +0x36e */
    unsigned char inited;          /* +0x36f */
} HwrSlot; /* size: 0x370 */

typedef struct HwrJob {
    HwrSlot *slot;        /* +0x00 */
    unsigned int seq;     /* +0x04 */
    int startStroke;      /* +0x08 */
    int endStroke;        /* +0x0c */
    unsigned char done;   /* +0x10 */
    unsigned char pad[3]; /* +0x11 */
} HwrJob; /* size: 0x14 */

typedef struct HwrMgr {
    int maxSlots;                  /* +0x000 */
    HwrSlot *slots;                /* +0x004 */
    void *dict;                    /* +0x008 */
    int curSlot;                   /* +0x00c */
    unsigned char thread[0x94];    /* +0x010 */
    unsigned char *threadStack;    /* +0x0a4 */
    unsigned char msgBuf[0x40];    /* +0x0a8 */
    HwrJob jobs[16];               /* +0x0e8 */
    unsigned int qHead;            /* +0x228 */
    unsigned int qTail;            /* +0x22c */
    int qCount;                    /* +0x230 */
    unsigned char prevTouch;       /* +0x234 */
    unsigned char pad_235[3];      /* +0x235 */
} HwrMgr; /* size: 0x238 */

typedef struct MicModelEntry {
    unsigned int id;   /* +0x00 */
    void *data;        /* +0x04 */
    unsigned int size; /* +0x08 */
} MicModelEntry; /* size: 0x0c */

typedef struct MicParam {
    short f00; /* +0x00 */
    short f02; /* +0x02 */
    short f04; /* +0x04 */
    short f06; /* +0x06 */
} MicParam; /* size: 0x08 */

typedef struct MicRecResult {
    short count;       /* +0x00 */
    short indices[10]; /* +0x02 */
    short score;       /* +0x16 */
} MicRecResult; /* size: 0x18 */

typedef struct MicRec {
    int disabled;              /* +0x00 */
    int mode;                  /* +0x04 */
    int target;                /* +0x08 */
    char *grammar;             /* +0x0c */
    MicParam *param;           /* +0x10 */
    MicRecResult *res;         /* +0x14 */
    MicModelEntry *models;     /* +0x18 */
    void *work;                /* +0x1c */
    void *engineCtx;           /* +0x20 */
    void *asrBuf;              /* +0x24 */
    volatile short cbDone;     /* +0x28 */
    short cbEvent;             /* +0x2a */
    short cbParam;             /* +0x2c */
    short f2e;                 /* +0x2e */
    unsigned char running;     /* +0x30 */
    unsigned char pad31[3];    /* +0x31 */
    const char **strTbl;       /* +0x34 */
    const int *idTbl;          /* +0x38 */
    const char *lastStr;       /* +0x3c */
} MicRec; /* size: 0x40 */

/* HwrMgr core API */
extern HwrMgr *HwrMgr_Create(HwrMgr *m, int max_slots);
extern HwrMgr *HwrMgr_Destroy(HwrMgr *m);
extern void HwrMgr_ClearAllSlots(HwrMgr *m);
extern int HwrMgr_Update(HwrMgr *m, int *out_slot, int enable);

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_RECOGNITION_H */
