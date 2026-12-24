#include "sdk/nitro.h"
#include "game/engine.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad000[0x6f4];
    s32 f6f4;
    s32 f6f8;
    s32 f6fc;
    s32 f700;
    s32 f704;
    s32 f708;
    u8 pad70c[0x44];
    s32 f750;
    s32 f754;
} TimerObj;



void ResultScene_FormatVsRankResult(TimerObj *obj, u8 *src1, int unused, u8 *src2, u8 *src3) {
    int d;
    u8 *base;
    u8 *p;
    if (obj->f754 >= 10) {
        if (obj->f750 >= 10) {
            obj->f700 = 0;
        } else {
            obj->f700 = 1;
        }
    } else {
        obj->f700 = 2;
    }

    GXS_LoadOBJ(src1 + (obj->f754 / 10) * 0x60, 0x240, 0x60);
    GXS_LoadOBJ(src1 + (obj->f754 / 10) * 0x60 + 0x400, 0x640, 0x60);
    GXS_LoadOBJ(src1 + (obj->f754 % 10) * 0x60, 0x2a0, 0x60);
    GXS_LoadOBJ(src1 + (obj->f754 % 10) * 0x60 + 0x400, 0x6a0, 0x60);

    d = obj->f750 / 10;
    base = (d < 8) ? src2 : src3;
    if (d >= 8) d -= 8;
    p = base + d * 0x80;
    GXS_LoadOBJ(p, 0x1c00, 0x80);
    GXS_LoadOBJ(p + 0x400, 0x2000, 0x80);
    GXS_LoadOBJ(p + 0x800, 0x2400, 0x80);

    d = obj->f750 % 10;
    base = (d < 8) ? src2 : src3;
    if (d >= 8) d -= 8;
    p = base + d * 0x80;
    GXS_LoadOBJ(p, 0x1c80, 0x80);
    GXS_LoadOBJ(p + 0x400, 0x2080, 0x80);
    GXS_LoadOBJ(p + 0x800, 0x2480, 0x80);
}

void ResultScene_FormatCountScoreResult(TimerObj *obj, int u1, int u2, u8 *src2, u8 *src3) {
    int val = g_LastResultScore;
    int tens = val / 10;
    int ones = val % 10;
    u8 *base;
    u8 *p;
    obj->f6f4 = val;
    if (obj->f6f4 == 0) {
        obj->f708 = 0;
    }

    base = (tens < 8) ? src2 : src3;
    if (tens >= 8) tens -= 8;
    p = base + tens * 0x80;
    GX_LoadOBJ(p, 0x900, 0x80);
    GX_LoadOBJ(p + 0x400, 0xd00, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1100, 0x80);

    base = (ones < 8) ? src2 : src3;
    if (ones >= 8) ones -= 8;
    p = base + ones * 0x80;
    GX_LoadOBJ(p, 0x980, 0x80);
    GX_LoadOBJ(p + 0x400, 0xd80, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1180, 0x80);
}

void ResultScene_FormatStroopResult(TimerObj *obj, int u1, int u2, u8 *src2, u8 *src3) {
    int t = Math_MinInt(g_LastResultFrames, 0x8c9f);
    int d;
    u8 *base;
    u8 *p;
    obj->f6f4 = t;
    obj->f6f8 = Math_ClampInt(t / 3600, 0, 99);
    obj->f6fc = (t / 60) % 60;
    if (obj->f6f8 > 0) {
        if (obj->f6fc >= 10) {
            obj->f700 = 0;
        } else {
            obj->f700 = 1;
        }
    } else {
        if (obj->f6fc >= 10) {
            obj->f700 = 2;
        } else {
            obj->f700 = 3;
        }
    }

    d = obj->f6f8 / 10;
    base = (d < 8) ? src2 : src3;
    if (d >= 8) d -= 8;
    p = base + d * 0x80;
    GX_LoadOBJ(p, 0x900, 0x80);
    GX_LoadOBJ(p + 0x400, 0xd00, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1100, 0x80);

    d = obj->f6f8 % 10;
    base = (d < 8) ? src2 : src3;
    if (d >= 8) d -= 8;
    p = base + d * 0x80;
    GX_LoadOBJ(p, 0x980, 0x80);
    GX_LoadOBJ(p + 0x400, 0xd80, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1180, 0x80);

    d = obj->f6fc / 10;
    base = (d < 8) ? src2 : src3;
    if (d >= 8) d -= 8;
    p = base + d * 0x80;
    GX_LoadOBJ(p, 0xa00, 0x80);
    GX_LoadOBJ(p + 0x400, 0xe00, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1200, 0x80);

    d = obj->f6fc % 10;
    base = (d < 8) ? src2 : src3;
    if (d >= 8) d -= 8;
    p = base + d * 0x80;
    GX_LoadOBJ(p, 0xa80, 0x80);
    GX_LoadOBJ(p + 0x400, 0xe80, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1280, 0x80);
}

void ResultScene_FormatCountingResult(TimerObj *obj, int u1, int u2, u8 *src2, u8 *src3) {
    int d3, d2, d1, d0;
    int mins, secs;
    int raw = g_LastResultFrames;
    u8 *base;
    u8 *p;
    mins = raw / 3600;
    d0 = Math_ClampInt(mins / 10, 0, 99);
    d1 = mins % 10;
    secs = (raw / 60) % 60;
    d2 = secs / 10;
    d3 = secs % 10;

    obj->f6f4 = Math_MinInt(raw, 0x8c9f);
    obj->f6f8 = Math_ClampInt(mins, 0, 99);
    obj->f6fc = secs;
    if (obj->f6f8 > 0) {
        if (obj->f6fc >= 10) {
            obj->f700 = 0;
        } else {
            obj->f700 = 1;
        }
    } else {
        if (obj->f6fc >= 10) {
            obj->f700 = 2;
        } else {
            obj->f700 = 3;
        }
    }

    base = (d0 < 8) ? src2 : src3;
    if (d0 >= 8) d0 -= 8;
    p = base + d0 * 0x80;
    GX_LoadOBJ(p, 0x900, 0x80);
    GX_LoadOBJ(p + 0x400, 0xd00, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1100, 0x80);

    base = (d1 < 8) ? src2 : src3;
    if (d1 >= 8) d1 -= 8;
    p = base + d1 * 0x80;
    GX_LoadOBJ(p, 0x980, 0x80);
    GX_LoadOBJ(p + 0x400, 0xd80, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1180, 0x80);

    base = (d2 < 8) ? src2 : src3;
    if (d2 >= 8) d2 -= 8;
    p = base + d2 * 0x80;
    GX_LoadOBJ(p, 0xa00, 0x80);
    GX_LoadOBJ(p + 0x400, 0xe00, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1200, 0x80);

    base = (d3 < 8) ? src2 : src3;
    if (d3 >= 8) d3 -= 8;
    p = base + d3 * 0x80;
    GX_LoadOBJ(p, 0xa80, 0x80);
    GX_LoadOBJ(p + 0x400, 0xe80, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1280, 0x80);
}

void ResultScene_FormatTimeResult(TimerObj *obj, int u1, int u2, u8 *src2, u8 *src3) {
    int t = Math_MinInt(g_LastResultFrames, 0x8c9f);
    int d;
    u8 *base;
    u8 *p;
    obj->f6f4 = t;
    obj->f6f8 = Math_ClampInt(t / 3600, 0, 99);
    obj->f6fc = (t / 60) % 60;
    if (obj->f6f8 > 0) {
        if (obj->f6fc >= 10) {
            obj->f700 = 0;
        } else {
            obj->f700 = 1;
        }
    } else {
        if (obj->f6fc >= 10) {
            obj->f700 = 2;
        } else {
            obj->f700 = 3;
        }
    }

    d = obj->f6f8 / 10;
    base = (d < 8) ? src2 : src3;
    if (d >= 8) d -= 8;
    p = base + d * 0x80;
    GX_LoadOBJ(p, 0x900, 0x80);
    GX_LoadOBJ(p + 0x400, 0xd00, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1100, 0x80);

    d = obj->f6f8 % 10;
    base = (d < 8) ? src2 : src3;
    if (d >= 8) d -= 8;
    p = base + d * 0x80;
    GX_LoadOBJ(p, 0x980, 0x80);
    GX_LoadOBJ(p + 0x400, 0xd80, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1180, 0x80);

    d = obj->f6fc / 10;
    base = (d < 8) ? src2 : src3;
    if (d >= 8) d -= 8;
    p = base + d * 0x80;
    GX_LoadOBJ(p, 0xa00, 0x80);
    GX_LoadOBJ(p + 0x400, 0xe00, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1200, 0x80);

    d = obj->f6fc % 10;
    base = (d < 8) ? src2 : src3;
    if (d >= 8) d -= 8;
    p = base + d * 0x80;
    GX_LoadOBJ(p, 0xa80, 0x80);
    GX_LoadOBJ(p + 0x400, 0xe80, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1280, 0x80);
}
