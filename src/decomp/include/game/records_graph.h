#ifndef BRAINAGE_GAME_RECORDS_GRAPH_H
#define BRAINAGE_GAME_RECORDS_GRAPH_H

/* Canonical struct layouts for RecordGraph, RecordGraphScene,
 * ResultGraph, and ResultGraphScene.
 * Merged verified byte offsets from record_graph_*.c and result_graph_*.c.
 * Uses standard C built-in types to avoid typedef clashes.
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RecordHistoryEntry {
    unsigned short scores[10]; /* +0x00 */
    unsigned char year;        /* +0x14 */
    unsigned char month;       /* +0x15 */
    unsigned char day;         /* +0x16 */
    unsigned char hasStamp;    /* +0x17 */
    short stampDx;             /* +0x18 */
    short stampDy;             /* +0x1a */
    unsigned short pad_1c;     /* +0x1c */
    unsigned short crc;        /* +0x1e */
} RecordHistoryEntry; /* size: 0x20 */

typedef struct RecordGraph {
    unsigned char renderGroup[0x290]; /* +0x000 */
    unsigned char btnMgr[0x420];      /* +0x290 */
    int field_6b0;                    /* +0x6b0 */
    int field_6b4;                    /* +0x6b4 */
    int field_6b8;                    /* +0x6b8 */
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
    int field_6e4;                    /* +0x6e4 */
    int field_6e8;                    /* +0x6e8 */
    int field_6ec;                    /* +0x6ec */
    unsigned int field_6f0;           /* +0x6f0 */
    unsigned char pad_6f4[0x7c];      /* +0x6f4 */
    unsigned char f770;               /* +0x770 */
    unsigned char f771;               /* +0x771 */
    unsigned char f772;               /* +0x772 */
    unsigned char f773;               /* +0x773 */
    unsigned char pad_774[0xf8];      /* +0x774 */
    int f86c;                         /* +0x86c */
    int f870;                         /* +0x870 */
    int f874;                         /* +0x874 */
    unsigned char pad_878[0x1f0];     /* +0x878 */
    void *fa68;                       /* +0xa68 */
    void *fa6c;                       /* +0xa6c */
} RecordGraph; /* size: 0xa70 */

typedef struct RecordGraphScene {
    unsigned char renderGroup[0x290]; /* +0x000 */
    unsigned char btnMgr[0x420];      /* +0x290 */
    int field_6b0;                    /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int timer;                        /* +0x6b8 */
    int field_6bc;                    /* +0x6bc */
    int field_6c0;                    /* +0x6c0 */
    int sel;                          /* +0x6c4 */
    int nextScene;                    /* +0x6c8 */
    int field_6cc;                    /* +0x6cc */
    int field_6d0;                    /* +0x6d0 */
    int compareMode;                  /* +0x6d4 */
    int field_6d8;                    /* +0x6d8 */
    RecordGraph *graph;               /* +0x6dc */
} RecordGraphScene; /* size: 0x6e0 */

typedef struct ResultGraphEntry {
    unsigned short score; /* +0x00 */
    unsigned char year;   /* +0x02 */
    unsigned char month;  /* +0x03 */
    unsigned char day;    /* +0x04 */
    unsigned char pad[3]; /* +0x05 */
} ResultGraphEntry; /* size: 0x08 */

typedef struct ResultGraph {
    unsigned char renderGroup[0x250]; /* +0x000 */
    void *renderInst;                 /* +0x250 */
    int renderPad254;                 /* +0x254 */
    int renderX;                      /* +0x258 */
    int renderY;                      /* +0x25c */
    unsigned char pad_260[8];         /* +0x260 */
    int renderAnimFlag;               /* +0x268 */
    unsigned char pad_26c[0x24];      /* +0x26c */
    unsigned char pad_290[0x43c];     /* +0x290 */
    int field_6cc;                    /* +0x6cc */
    int year;                         /* +0x6d0 */
    int month;                        /* +0x6d4 */
    int day;                          /* +0x6d8 */
    int field_6dc;                    /* +0x6dc */
    int slot;                         /* +0x6e0 */
    unsigned short scores[30];        /* +0x6e4 (0x3c bytes -> 0x720) */
    unsigned char months[30];         /* +0x720 (0x1e bytes -> 0x73e) */
    unsigned char days[30];           /* +0x73e (0x1e bytes -> 0x75c) */
    int yCoords[30];                  /* +0x75c (0x78 bytes -> 0x7d4) */
    int lastY;                        /* +0x7d4 */
    int lastX;                        /* +0x7d8 */
    int gameIdx;                      /* +0x7dc */
    int mode;                         /* +0x7e0 */
    int field_7e4;                    /* +0x7e4 */
    int field_7e8;                    /* +0x7e8 */
    int entryCount;                   /* +0x7ec */
    ResultGraphEntry entries[30];     /* +0x7f0 (0xf0 bytes -> 0x8e0) */
    unsigned char pad_8e0[0xf0];      /* +0x8e0 */
    void *canvas;                     /* +0x9d0 */
} ResultGraph; /* size: 0x9d4 */

typedef struct ResultGraphScene {
    unsigned char renderGroup[0x290]; /* +0x000 */
    unsigned char btnMgr[0x420];      /* +0x290 */
    int pad_6b0;                      /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int timer;                        /* +0x6b8 */
    int field_6bc;                    /* +0x6bc */
    int field_6c0;                    /* +0x6c0 */
    int sel;                          /* +0x6c4 */
    int nextScene;                    /* +0x6c8 */
    ResultGraph *resultGraph;         /* +0x6cc */
} ResultGraphScene; /* size: 0x6d0 */

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_RECORDS_GRAPH_H */
