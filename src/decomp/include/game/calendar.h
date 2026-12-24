#ifndef BRAINAGE_GAME_CALENDAR_H
#define BRAINAGE_GAME_CALENDAR_H

/* Canonical Wave 4 struct layouts for Calendar, StampCheck, StampDesign, and HomeMenu.
 * Merged verified byte offsets from cal_02030000.c, game_020309bc.c,
 * game_020311a4.c, game_02031ebc.c, game_020323e4.c, game_02032770.c,
 * menu_0203bd34.c, and ui_020681a0.c.
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CalendarDayInfo {
    int hasStamp;   /* +0x00 */
    int isBigStamp; /* +0x04 */
    short stampDx;  /* +0x08 */
    short stampDy;  /* +0x0a */
} CalendarDayInfo; /* size: 0x0c */

typedef struct CalendarObj {
    int todayYear;                    /* +0x000 */
    int todayMonth;                   /* +0x004 */
    int todayDay;                     /* +0x008 */
    int todayDow;                     /* +0x00c */
    int screen;                       /* +0x010 */
    int animTimer;                    /* +0x014 */
    int isCurrentMonth;               /* +0x018 */
    int showStamps;                   /* +0x01c */
    int viewYear;                     /* +0x020 */
    int viewMonth;                    /* +0x024 */
    int viewDay;                      /* +0x028 */
    int weeks;                        /* +0x02c */
    int firstDow;                     /* +0x030 */
    int daysInMonth;                  /* +0x034 */
    int baseY;                        /* +0x038 */
    int headerY;                      /* +0x03c */
    unsigned char pal40[0x20];        /* +0x040 */
    unsigned char pal60[0x20];        /* +0x060 */
    unsigned char renderGroup[0x258]; /* +0x080 */
    int renderX;                      /* +0x2d8 */
    int renderY;                      /* +0x2dc */
    unsigned char pad_2e0[0x1c];      /* +0x2e0 */
    int renderPalette;                /* +0x2fc */
    unsigned char pad_300[0x10];      /* +0x300 */
    int panelId;                      /* +0x310 */
    CalendarDayInfo days[31];         /* +0x314 (size 0x174 -> 0x488) */
} CalendarObj; /* size: 0x488 */

typedef struct StampCheckScene {
    int state;                       /* +0x000 */
    int substate;                    /* +0x004 */
    int timer;                       /* +0x008 */
    unsigned char pad_00c[0xb60];    /* +0x00c */
} StampCheckScene; /* size: 0xb6c */

typedef struct StampDesignScene {
    int state;                       /* +0x0000 */
    int substate;                    /* +0x0004 */
    unsigned char pad_0008[0x66d8];  /* +0x0008 */
} StampDesignScene; /* size: 0x66e0 */

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_CALENDAR_H */
