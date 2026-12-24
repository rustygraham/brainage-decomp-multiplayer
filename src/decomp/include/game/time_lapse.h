#ifndef BRAINAGE_GAME_TIME_LAPSE_H
#define BRAINAGE_GAME_TIME_LAPSE_H

/* Canonical Wave 1 struct layout for Time Lapse (Clock) minigame.
 * Merged verified byte offsets from menu_0203a09c.c and clock_game_0203b0b4.c.
 * Uses standard C built-in types to avoid typedef clashes.
 */

#ifdef __cplusplus
extern "C" {
#endif

struct HwrMgr;

typedef struct TimeLapseGame {
    short state;                /* +0x000 (f00) */
    short substate;             /* +0x002 (f02) */
    int timer;                  /* +0x004 (f04) */
    int f08;                    /* +0x008 */
    int f0c;                    /* +0x00c */
    int f10;                    /* +0x010 */
    int f14;                    /* +0x014 */
    int f18[2];                 /* +0x018 */
    int curQuestion;            /* +0x020 */
    int score;                  /* +0x024 */
    int f28;                    /* +0x028 */
    int deltaHours[10];         /* +0x02c */
    int deltaMins[10];          /* +0x054 */
    int clockHours[11];         /* +0x07c */
    int clockMins[11];          /* +0x0a8 */
    int fd4;                    /* +0x0d4 */
    int fd8;                    /* +0x0d8 */
    int fdc;                    /* +0x0dc */
    int fe0;                    /* +0x0e0 */
    int fe4;                    /* +0x0e4 */
    int fe8;                    /* +0x0e8 */
    int fec;                    /* +0x0ec */
    int ff0;                    /* +0x0f0 */
    int ff4;                    /* +0x0f4 */
    unsigned char f0f8[0x250];  /* +0x0f8 */
    void *f348;                 /* +0x348 */
    unsigned char pad34c[4];    /* +0x34c */
    int f350;                   /* +0x350 */
    int f354;                   /* +0x354 */
    unsigned char pad358[8];    /* +0x358 */
    int f360;                   /* +0x360 */
    unsigned char pad364[4];    /* +0x364 */
    int f368;                   /* +0x368 */
    unsigned char pad36c[0x10]; /* +0x36c */
    int f37c;                   /* +0x37c */
    unsigned short f380;        /* +0x380 */
    unsigned char pad382[6];    /* +0x382 */
    unsigned char f388[0x420];  /* +0x388 */
    void *canvas;               /* +0x7a8 */
    struct HwrMgr *hwrMgr;      /* +0x7ac */
    int slotHour;               /* +0x7b0 */
    int slotMin;                /* +0x7b4 */
} TimeLapseGame; /* size: 0x7b8 */

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_TIME_LAPSE_H */
