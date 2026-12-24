#ifndef BRAINAGE_GAME_LINE_CONNECT_H
#define BRAINAGE_GAME_LINE_CONNECT_H

/* Canonical Wave 2 struct layouts for Line Connect (Connect Maze).
 * Verified byte offsets from line_connect_scene.c.
 * Uses standard C built-in types to avoid typedef clashes.
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LineConnectNode {
    int x; /* +0x00 */
    int y; /* +0x04 */
} LineConnectNode; /* size: 0x08 */

typedef struct LineConnectGame {
    unsigned char renderGroup[0x258]; /* +0x00000 */
    int renderX;                      /* +0x00258 */
    int renderY;                      /* +0x0025c */
    int scaleX;                       /* +0x00260 */
    int scaleY;                       /* +0x00264 */
    unsigned char pad_268[8];         /* +0x00268 */
    int f_270;                        /* +0x00270 */
    int f_274;                        /* +0x00274 */
    int f_278;                        /* +0x00278 */
    int f_27c;                        /* +0x0027c */
    unsigned char pad_280[0x10];      /* +0x00280 */
    unsigned char btnMgr[0x420];      /* +0x00290 */
    int field_6b0;                    /* +0x006b0 */
    int state;                        /* +0x006b4 */
    int timer;                        /* +0x006b8 */
    int field_6bc;                    /* +0x006bc */
    int field_6c0;                    /* +0x006c0 */
    int field_6c4;                    /* +0x006c4 */
    int pad_6c8;                      /* +0x006c8 */
    LineConnectNode nodes[30];        /* +0x006cc (0xf0 bytes -> 0x7bc) */
    int stage;                        /* +0x007bc */
    int count;                        /* +0x007c0 */
    int curIdx;                       /* +0x007c4 */
    int time;                         /* +0x007c8 */
    int stage1Time;                   /* +0x007cc */
    int pad_7d0;                      /* +0x007d0 */
    void *textMgr;                    /* +0x007d4 */
    unsigned char canvas[0x101b4];    /* +0x007d8 (0x101b4 bytes -> 0x1098c) */
    int touchX;                       /* +0x1098c */
    int touchY;                       /* +0x10990 */
    int drawing;                      /* +0x10994 */
    int anim;                         /* +0x10998 */
} LineConnectGame; /* size: 0x1099c */

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_LINE_CONNECT_H */
