#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "game/engine.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u8 pad000[0x6cc];
    s32 f6cc;
    s32 f6d0;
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
} UiObj;



static inline void copy_small_digit(void (*copy_fn)(const void *, u32, u32), u8 *base, int digit, u32 dst) {
    u8 *src = base + digit * 0x60;
    copy_fn(src, dst, 0x60);
    copy_fn(src + 0x400, dst + 0x400, 0x60);
}

static inline void copy_large_digit(void (*copy_fn)(const void *, u32, u32), u8 *base0, u8 *base1, int digit, u32 dst) {
    u8 *base = (digit < 8) ? base0 : base1;
    u8 *src;
    if (digit >= 8) {
        digit -= 8;
    }
    src = base + digit * 0x80;
    copy_fn(src, dst, 0x80);
    copy_fn(src + 0x400, dst + 0x400, 0x80);
    copy_fn(src + 0x800, dst + 0x800, 0x80);
}

void ResultScene_FormatTimedPenaltyResult(UiObj *obj, u8 *buf1, u8 *buf2, u8 *buf3, u8 *buf4) {
    void (*copy_fn)(const void *, u32, u32);
    int penalty_unit;

    if (g_AppMode == APP_MODE_WIRELESS && g_PlayMode == PLAY_MODE_VS_CALC) {
        copy_fn = GXS_LoadOBJ;
    } else {
        copy_fn = GX_LoadOBJ;
    }

    switch (obj->f6cc) {
    case 0x20:
    case 0x21:
    case 0x2c:
    case 0x44:
        penalty_unit = 0x4b0;
        break;
    default:
        penalty_unit = 0x12c;
        break;
    }

    {
        int correct = g_LastResultScore;
        int penalty = penalty_unit * (g_LastResultCount - correct);
        int frames = g_LastResultFrames;

        if (g_AppMode == APP_MODE_WIRELESS && g_PlayMode == PLAY_MODE_VS_CALC) {
            obj->f6f4 = Math_ClampInt(frames, 0, 0xffff);
            obj->f6f8 = obj->f6f4 / 3600;
            obj->f6fc = (obj->f6f4 / 60) % 60;
            obj->f6d4 = obj->f6f8;
            obj->f6d8 = obj->f6fc;
        } else {
            obj->f6d4 = frames / 3600;
            obj->f6d8 = (frames / 60) % 60;
            obj->f6e0 = penalty / 3600;
            obj->f6e4 = (penalty / 60) % 60;
            obj->f6ec = g_LastResultCount - correct;
            obj->f6f4 = Math_MinInt(frames + penalty, 35999);
            obj->f6f8 = obj->f6f4 / 3600;
            obj->f6fc = (obj->f6f4 / 60) % 60;
        }
    }

    if (obj->f6d4 > 0) {
        if (obj->f6d8 >= 10) {
            obj->f6dc = 0;
        } else {
            obj->f6dc = 1;
        }
    } else {
        if (obj->f6d8 >= 10) {
            obj->f6dc = 2;
        } else {
            obj->f6dc = 3;
        }
    }

    if (g_AppMode == APP_MODE_WIRELESS && g_PlayMode == PLAY_MODE_VS_CALC) {
        copy_small_digit(copy_fn, buf1, (obj->f6f4 / 3600) % 10, 0x60);
        copy_small_digit(copy_fn, buf1, ((obj->f6f4 / 60) % 60) / 10, 0xc0);
        copy_small_digit(copy_fn, buf1, ((obj->f6f4 / 60) % 60) % 10, 0x120);
        copy_small_digit(copy_fn, buf1, (((obj->f6f4 % 60) * 100) / 60) / 10, 0x1640);
        copy_small_digit(copy_fn, buf1, (obj->f6f4 == 35999) ? 9 : ((((obj->f6f4 % 60) * 100) / 60) % 10), 0x16a0);

        copy_large_digit(copy_fn, buf3, buf4, (obj->f6f4 / 3600) / 10, 0x900);
        copy_large_digit(copy_fn, buf3, buf4, (obj->f6f4 / 3600) % 10, 0x980);
        copy_large_digit(copy_fn, buf3, buf4, ((obj->f6f4 / 60) % 60) / 10, 0xa00);
        copy_large_digit(copy_fn, buf3, buf4, ((obj->f6f4 / 60) % 60) % 10, 0xa80);
        copy_large_digit(copy_fn, buf3, buf4, (((obj->f6f4 % 60) * 100) / 60) / 10, 0xb00);
        copy_large_digit(copy_fn, buf3, buf4, (((obj->f6f4 % 60) * 100) / 60) % 10, 0xb80);

        {
            u8 *vram = HW_DB_OBJ_VRAM_U8;
            MI_DmaFill32(GXi_DmaId, vram + 0x240, 0, 0x60);
            MI_DmaFill32(GXi_DmaId, vram + 0x640, 0, 0x60);
            MI_DmaFill32(GXi_DmaId, vram + 0x2a0, 0, 0x60);
            MI_DmaFill32(GXi_DmaId, vram + 0x6a0, 0, 0x60);
            MI_DmaFill32(GXi_DmaId, vram + 0x300, 0, 0x60);
            MI_DmaFill32(GXi_DmaId, vram + 0x700, 0, 0x60);

            MI_DmaFill32(GXi_DmaId, vram + 0x800, 0, 0x80);
            MI_DmaFill32(GXi_DmaId, vram + 0xc00, 0, 0x80);
            MI_DmaFill32(GXi_DmaId, vram + 0x1000, 0, 0x80);
            MI_DmaFill32(GXi_DmaId, vram + 0x880, 0, 0x80);
            MI_DmaFill32(GXi_DmaId, vram + 0xc80, 0, 0x80);
            MI_DmaFill32(GXi_DmaId, vram + 0x1080, 0, 0x80);
        }
        return;
    }

    copy_fn(buf1 + (obj->f6d4 / 10) * 0x60, 0x0, 0x60);
    copy_fn(buf1 + (obj->f6d4 / 10) * 0x60 + 0x400, 0x400, 0x60);
    copy_fn(buf1 + (obj->f6d4 % 10) * 0x60, 0x60, 0x60);
    copy_fn(buf1 + (obj->f6d4 % 10) * 0x60 + 0x400, 0x460, 0x60);
    copy_fn(buf1 + (obj->f6d8 / 10) * 0x60, 0xc0, 0x60);
    copy_fn(buf1 + (obj->f6d8 / 10) * 0x60 + 0x400, 0x4c0, 0x60);
    copy_fn(buf1 + (obj->f6d8 % 10) * 0x60, 0x120, 0x60);
    copy_fn(buf1 + (obj->f6d8 % 10) * 0x60 + 0x400, 0x520, 0x60);

    if (obj->f6ec == 100) {
        obj->f6f0 = 0;
    } else if (obj->f6ec >= 10) {
        obj->f6f0 = 1;
    } else {
        obj->f6f0 = 2;
    }

    if (obj->f6ec < 100) {
        copy_fn(buf2 + (obj->f6ec / 10) * 0x60, 0x180, 0x60);
        copy_fn(buf2 + (obj->f6ec / 10) * 0x60 + 0x400, 0x580, 0x60);
        copy_fn(buf2 + (obj->f6ec % 10) * 0x60, 0x1e0, 0x60);
        copy_fn(buf2 + (obj->f6ec % 10) * 0x60 + 0x400, 0x5e0, 0x60);
    }

    if (obj->f6e0 > 0) {
        if (obj->f6e4 >= 10) {
            obj->f6e8 = 0;
        } else {
            obj->f6e8 = 1;
        }
    } else {
        if (obj->f6e4 >= 10) {
            obj->f6e8 = 2;
        } else {
            obj->f6e8 = 3;
        }
    }

    copy_fn(buf2 + (obj->f6e0 % 10) * 0x60, 0x240, 0x60);
    copy_fn(buf2 + (obj->f6e0 % 10) * 0x60 + 0x400, 0x640, 0x60);
    copy_fn(buf2 + (obj->f6e4 / 10) * 0x60, 0x2a0, 0x60);
    copy_fn(buf2 + (obj->f6e4 / 10) * 0x60 + 0x400, 0x6a0, 0x60);
    copy_fn(buf2 + (obj->f6e4 % 10) * 0x60, 0x300, 0x60);
    copy_fn(buf2 + (obj->f6e4 % 10) * 0x60 + 0x400, 0x700, 0x60);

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

    copy_large_digit(copy_fn, buf3, buf4, obj->f6f8 / 10, 0x900);
    copy_large_digit(copy_fn, buf3, buf4, obj->f6f8 % 10, 0x980);
    copy_large_digit(copy_fn, buf3, buf4, obj->f6fc / 10, 0xa00);
    copy_large_digit(copy_fn, buf3, buf4, obj->f6fc % 10, 0xa80);
}
