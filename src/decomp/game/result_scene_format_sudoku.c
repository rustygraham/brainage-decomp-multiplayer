#include "sdk/nitro.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u8 pad0[0x6cc];
    s32 f6cc;
    u8 pad6d0[0xc];
    s32 f6dc;
    u8 pad6e0[8];
    s32 f6e8;
    s32 f6ec;
    s32 f6f0;
    s32 f6f4;
    s32 f6f8;
    s32 f6fc;
    s32 f700;
} Obj6DA28;

extern s32 g_LastResultScore;
extern s32 g_LastResultFrames;
extern s32 g_LastResultMistakes;

extern const s8 data_020cfe28[];
extern const s8 data_020cfe50[];
extern const s8 data_020cfe78[];
extern const s8 data_020cfe9c[];
extern const s8 data_020cfed0[];
extern const s8 data_020cff08[];
extern const s8 data_020cff40[];
extern const s8 data_020cff74[];
extern const s8 data_020cffa4[];
extern const s8 data_020cffd4[];
extern const s8 data_020d0000[];
extern const s8 data_020d0030[];
extern const s8 data_020d0060[];
extern const s8 data_020d008c[];

extern void FileLoader_ReadToBuffer(const void *input, void *destination, u32 count, s32 a3);
extern const void *Locale_FormatAssetPath(const void *format, s32 arg);
extern void FileLoader_ReadSlice(const void *input, s32 offset, void *destination, u32 count);
extern s32 Math_MinInt(s32 value, s32 ceiling);
extern s32 Math_ClampInt(s32 value, s32 low, s32 high);
extern s32 Locale_GetLanguage(s32 arg);
extern void FileLoader_LoadWithCallback(const void *input, void *callback, u32 offset, void *argument, u32 count);

void ResultScene_FormatSudokuResult(Obj6DA28 *s, u8 *buf1, u8 *buf2, u8 *buf3, u8 *buf4) {
    s32 t;
    s32 mins;
    s32 secs;
    s32 pen;
    s32 lang;
    s32 d;
    u8 *p;

    t = Math_MinInt(g_LastResultFrames, 0x36ee7f);
    mins = Math_ClampInt(t / 3600, 0, 999);
    secs = (t / 60) % 60;
    pen = g_LastResultMistakes * 20;
    lang = Locale_GetLanguage(-1);

    s->f6f4 = Math_MinInt(t + pen * 3600, 0x36ee7f);
    s->f6f8 = Math_ClampInt(s->f6f4 / 3600, 0, 999);
    s->f6fc = (s->f6f4 / 60) % 60;

    if (g_LastResultMistakes >= 5) {
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d008c, -1), GX_LoadOBJ, 0, (void *)0x1c00, 0x1800);
        return;
    }

    if (mins >= 10) {
        if (mins >= 100) {
            s->f6dc = (secs >= 10) ? 0xb0 : 0xb1;
        } else {
            s->f6dc = (secs >= 10) ? 0xb2 : 0xb3;
        }
        if (lang == 2 || lang == 4) {
            s->f6dc += 0x10;
        }
    } else {
        if (mins > 0) {
            s->f6dc = (secs < 10) ? 1 : 0;
        } else {
            s->f6dc = (secs >= 10) ? 2 : 3;
        }
        if (lang == 2 || lang == 4) {
            s->f6dc += 0x96;
        }
    }

    if (lang == 2 || lang == 4) {
        s->f6f0 = 0xc4;
    } else {
        s->f6f0 = 0xb4;
    }

    if (pen >= 100) {
        s->f6e8 = 0xb5;
    } else if (pen > 0) {
        s->f6e8 = 0xb6;
    } else {
        s->f6e8 = 0xb7;
    }
    if (lang == 2 || lang == 4) {
        s->f6e8 += 0x10;
    }

    if (s->f6f8 >= 100) {
        if (s->f6fc >= 10) {
            s->f700 = 8;
        } else {
            s->f700 = 9;
        }
    } else if (s->f6f8 >= 10) {
        if (s->f6fc >= 10) {
            s->f700 = 10;
        } else {
            s->f700 = 11;
        }
    } else if (s->f6f8 > 0) {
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

    p = buf1 + (mins / 100) * 0x60;
    GX_LoadOBJ(p, 0x360, 0x60);
    GX_LoadOBJ(p + 0x400, 0x760, 0x60);

    p = buf1 + ((mins % 100) / 10) * 0x60;
    GX_LoadOBJ(p, 0x14c0, 0x60);
    GX_LoadOBJ(p + 0x400, 0x18c0, 0x60);

    p = buf1 + (mins % 10) * 0x60;
    GX_LoadOBJ(p, 0x1520, 0x60);
    GX_LoadOBJ(p + 0x400, 0x1920, 0x60);

    p = buf1 + (secs / 10) * 0x60;
    GX_LoadOBJ(p, 0x1580, 0x60);
    GX_LoadOBJ(p + 0x400, 0x1980, 0x60);

    p = buf1 + (secs % 10) * 0x60;
    GX_LoadOBJ(p, 0x15e0, 0x60);
    GX_LoadOBJ(p + 0x400, 0x19e0, 0x60);

    p = buf2 + g_LastResultMistakes * 0x60;
    GX_LoadOBJ(p, 0x1e0, 0x60);
    GX_LoadOBJ(p + 0x400, 0x5e0, 0x60);

    p = buf2 + (pen / 100) * 0x60;
    GX_LoadOBJ(p, 0x1400, 0x60);
    GX_LoadOBJ(p + 0x400, 0x1800, 0x60);

    p = buf2 + ((pen % 100) / 10) * 0x60;
    GX_LoadOBJ(p, 0x1460, 0x60);
    GX_LoadOBJ(p + 0x400, 0x1860, 0x60);

    p = buf2 + (pen % 10) * 0x60;
    GX_LoadOBJ(p, 0x240, 0x60);
    GX_LoadOBJ(p + 0x400, 0x640, 0x60);

    p = buf1 + (s->f6f8 / 100) * 0x60;
    GX_LoadOBJ(p, 0x180, 0x60);
    GX_LoadOBJ(p + 0x400, 0x580, 0x60);

    d = (s->f6f8 % 100) / 10;
    p = buf1 + d * 0x60;
    GX_LoadOBJ(p, 0, 0x60);
    GX_LoadOBJ(p + 0x400, 0x400, 0x60);
    {
        u8 *base = (d < 8) ? buf3 : buf4;
        if (d >= 8) {
            d -= 8;
        }
        p = base + d * 0x80;
    }
    GX_LoadOBJ(p, 0x900, 0x80);
    GX_LoadOBJ(p + 0x400, 0xd00, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1100, 0x80);

    d = s->f6f8 % 10;
    p = buf1 + d * 0x60;
    GX_LoadOBJ(p, 0x60, 0x60);
    GX_LoadOBJ(p + 0x400, 0x460, 0x60);
    {
        u8 *base = (d < 8) ? buf3 : buf4;
        if (d >= 8) {
            d -= 8;
        }
        p = base + d * 0x80;
    }
    GX_LoadOBJ(p, 0x980, 0x80);
    GX_LoadOBJ(p + 0x400, 0xd80, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1180, 0x80);

    d = s->f6fc / 10;
    p = buf1 + d * 0x60;
    GX_LoadOBJ(p, 0xc0, 0x60);
    GX_LoadOBJ(p + 0x400, 0x4c0, 0x60);
    {
        u8 *base = (d < 8) ? buf3 : buf4;
        if (d >= 8) {
            d -= 8;
        }
        p = base + d * 0x80;
    }
    GX_LoadOBJ(p, 0xa00, 0x80);
    GX_LoadOBJ(p + 0x400, 0xe00, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1200, 0x80);

    d = s->f6fc % 10;
    p = buf1 + d * 0x60;
    GX_LoadOBJ(p, 0x120, 0x60);
    GX_LoadOBJ(p + 0x400, 0x520, 0x60);
    {
        u8 *base = (d < 8) ? buf3 : buf4;
        if (d >= 8) {
            d -= 8;
        }
        p = base + d * 0x80;
    }
    GX_LoadOBJ(p, 0xa80, 0x80);
    GX_LoadOBJ(p + 0x400, 0xe80, 0x80);
    GX_LoadOBJ(p + 0x800, 0x1280, 0x80);
}
