#include "sdk/nitro.h"
#include "game/result_scene.h"
#include "game/engine.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u8 pad0[0x6d4];
    s32 f6d4;
    s32 f6d8;
    s32 f6dc;
    s32 f6e0;
    s32 f6e4;
    s32 f6e8;
    s32 f6ec;
    s32 f6f0;
    s32 f6f4;
    s32 f6f8;
    s32 f6fc;
    s32 f700;
    s32 f704;
    s32 f708;
    s32 f70c;
    s32 f710;
    s32 f714;
    s32 f718;
    s32 f71c;
    s32 f720;
} Obj6E;


extern s32 g_FlashMemoryLastScore;
extern s32 g_LastResultMistakes;

static inline u8 *get_digit_gfx(s32 d, u8 *a3, u8 *a4) {
    u8 *base = (d < 8) ? a3 : a4;
    if (d >= 8) {
        d -= 8;
    }
    return base + d * 0x80;
}

void ResultScene_FormatLineConnectResult(Obj6E *s, u8 *a1, u8 *a2, u8 *a3, u8 *a4) {
    s32 v5, v4;
    u8 *p;

    v4 = Math_MinInt(g_LastResultFrames, 0x8c9f);
    v5 = g_LastResultMistakes * 0x4b0;
    s->f6f4 = Math_MinInt(v4 + v5, 0x8c9f);

    s->f6d4 = v4 / 3600;
    s->f6d8 = (v4 / 60) % 60;
    s->f6e0 = v5 / 3600;
    s->f6e4 = (v5 / 60) % 60;
    s->f6f8 = s->f6f4 / 3600;
    s->f6fc = (s->f6f4 / 60) % 60;
    s->f6ec = g_LastResultMistakes;

    if (s->f6d4 > 0) {
        if (s->f6d8 >= 10) {
            s->f6dc = 0;
        } else {
            s->f6dc = 1;
        }
    } else {
        if (s->f6d8 >= 10) {
            s->f6dc = 2;
        } else {
            s->f6dc = 3;
        }
    }

    if (s->f6f8 > 0) {
        if (s->f6fc >= 10) {
            s->f700 = 0;
        } else {
            s->f700 = 1;
        }
    } else {
        if (s->f6fc >= 10) {
            s->f700 = 2;
        } else {
            s->f700 = 3;
        }
    }

    p = get_digit_gfx(s->f6f8 / 10, a3, a4);
    GX_LoadOBJ(p, 0x900, 0x80);
    GX_LoadOBJ(p + 0x400, 0xd00, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1100, 0x80);

    p = get_digit_gfx(s->f6f8 % 10, a3, a4);
    GX_LoadOBJ(p, 0x980, 0x80);
    GX_LoadOBJ(p + 0x400, 0xd80, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1180, 0x80);

    p = get_digit_gfx(s->f6fc / 10, a3, a4);
    GX_LoadOBJ(p, 0xa00, 0x80);
    GX_LoadOBJ(p + 0x400, 0xe00, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1200, 0x80);

    p = get_digit_gfx(s->f6fc % 10, a3, a4);
    GX_LoadOBJ(p, 0xa80, 0x80);
    GX_LoadOBJ(p + 0x400, 0xe80, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1280, 0x80);
}

void ResultScene_FormatReadingAloudResult(Obj6E *s, u8 *a1, u8 *a2, u8 *a3, u8 *a4) {
    s32 v6, v5, v4;
    u8 *p;

    v4 = g_LastResultFrames;
    v5 = Math_ClampInt(g_LastResultScore, 0, 9999) / 10;
    v6 = Math_ClampInt(g_LastResultScore, 0, 9999) % 10;
    s->f6f4 = Math_ClampInt(g_LastResultScore, 0, 9999);

    s->f6d4 = Math_ClampInt(v4 / 3600, 0, 99);
    s->f6d8 = (v4 / 60) % 60;

    if (s->f6d4 > 0) {
        if (s->f6d8 >= 10) {
            s->f6dc = 0;
        } else {
            s->f6dc = 1;
        }
    } else {
        if (s->f6d8 >= 10) {
            s->f6dc = 2;
        } else {
            s->f6dc = 3;
        }
    }

    GX_LoadOBJ(a1 + (s->f6d4 / 10) * 0x60, 0, 0x60);
    GX_LoadOBJ(a1 + (s->f6d4 / 10) * 0x60 + 0x400, 0x400, 0x60);
    GX_LoadOBJ(a1 + (s->f6d4 % 10) * 0x60, 0x60, 0x60);
    GX_LoadOBJ(a1 + (s->f6d4 % 10) * 0x60 + 0x400, 0x460, 0x60);

    GX_LoadOBJ(a1 + (s->f6d8 / 10) * 0x60, 0xc0, 0x60);
    GX_LoadOBJ(a1 + (s->f6d8 / 10) * 0x60 + 0x400, 0x4c0, 0x60);
    GX_LoadOBJ(a1 + (s->f6d8 % 10) * 0x60, 0x120, 0x60);
    GX_LoadOBJ(a1 + (s->f6d8 % 10) * 0x60 + 0x400, 0x520, 0x60);

    p = get_digit_gfx((v5 / 10) % 10, a3, a4);
    GX_LoadOBJ(p, 0x900, 0x80);
    GX_LoadOBJ(p + 0x400, 0xd00, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1100, 0x80);

    p = get_digit_gfx(v5 % 10, a3, a4);
    GX_LoadOBJ(p, 0x980, 0x80);
    GX_LoadOBJ(p + 0x400, 0xd80, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1180, 0x80);

    p = get_digit_gfx(v6, a3, a4);
    GX_LoadOBJ(p, 0xa00, 0x80);
    GX_LoadOBJ(p + 0x400, 0xe00, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1200, 0x80);
}

void ResultScene_FormatFlashMemoryResult(Obj6E *s, u8 *a1, u8 *a2, u8 *a3, u8 *a4) {
    s32 v714, v71c, v6f4;
    u8 *p;

    s->f714 = g_LastResultScore;
    v714 = s->f714;
    s->f71c = g_FlashMemoryLastScore;
    v71c = s->f71c;
    s->f6f4 = Math_MinInt(g_LastResultCount, 999);
    v6f4 = s->f6f4;
    s->f6f4 = v6f4;
    if (s->f6f4 == 0) {
        s->f708 = 0;
    }

    if (v714 == 10) {
        s->f718 = 0;
    } else if (v714 > 0) {
        s->f718 = 1;
    } else {
        s->f718 = 2;
    }

    p = a1 + (v714 / 10) * 0x60;
    GX_LoadOBJ(p, 0, 0x60);
    GX_LoadOBJ(p + 0x400, 0x400, 0x60);

    p = a1 + (v714 % 10) * 0x60;
    GX_LoadOBJ(p, 0x60, 0x60);
    GX_LoadOBJ(p + 0x400, 0x460, 0x60);

    if (v71c >= 10) {
        s->f720 = 0;
    } else {
        s->f720 = 1;
    }

    p = a1 + (v71c / 10) * 0x60;
    GX_LoadOBJ(p, 0xc0, 0x60);
    GX_LoadOBJ(p + 0x400, 0x4c0, 0x60);

    p = a1 + (v71c % 10) * 0x60;
    GX_LoadOBJ(p, 0x120, 0x60);
    GX_LoadOBJ(p + 0x400, 0x520, 0x60);

    if (v6f4 >= 10) {
        s->f700 = 0;
    } else {
        s->f700 = 1;
    }

    p = get_digit_gfx(v6f4 / 100, a3, a4);
    GX_LoadOBJ(p, 0x900, 0x80);
    GX_LoadOBJ(p + 0x400, 0xd00, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1100, 0x80);

    p = get_digit_gfx((v6f4 / 10) % 10, a3, a4);
    GX_LoadOBJ(p, 0x980, 0x80);
    GX_LoadOBJ(p + 0x400, 0xd80, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1180, 0x80);

    p = get_digit_gfx(v6f4 % 10, a3, a4);
    GX_LoadOBJ(p, 0xa00, 0x80);
    GX_LoadOBJ(p + 0x400, 0xe00, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1200, 0x80);
}
