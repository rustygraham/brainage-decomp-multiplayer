#include "game/save_system.h"
#include "game/scene_ids.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "sdk/nitro.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;
typedef int BOOL;


typedef struct {
    u8 pad0[0x250];
    void *obj_250;
    s32 pad254;
    s32 pos_x;
    s32 pos_y;
    u8 pad260[0x8d8];
    s32 has_stamp_b38;
    s32 padb3c;
    s16 stamp_x_b40;
    s16 stamp_y_b42;
    s16 state_b44;
    s16 timer_b46;
    u32 year_b48;
    u32 month_b4c;
    u32 day_b50;
    u32 dow_b54;
    u32 year8_b58;
    u32 month8_b5c;
    u32 day8_b60;
    u32 dow8_b64;
    u32 max_day_b68;
} Scene31EBC_m2;

typedef struct {
    u8 pad_00[0x80];
    u8 grp_80[0xae4];
    s32 day_b64;
    u32 max_day_b68;
} Scene31;

typedef struct {
    u8 pad[0xb64];
    s32 unk_b64;
} Struct_02031654;


extern const char data_020c9568[];
extern const char data_020c9590[];
void StampCheck_DrawGridBorders(void *arg, s32 arg1, s32 arg2);
void StampCheck_DrawWeekdayTile(void *arg, s32 dow, s32 mode, s32 vram_off);
void StampCheck_DrawDayNumberTile(void *arg, s32 day, s32 mode, s32 vram_off);
extern const char data_020c9468[];
extern const char data_020c9490[];
extern const char data_020c94b4[];
extern const char data_020c94d8[];
extern const char data_020c94fc[];
extern const char data_020c9520[];
extern const char data_020c9544[];
extern void FileLoader_ReadSlice(const char *input, s32 offset, void *destination, u32 count);
extern const char data_020c9444[];


/* --- stamp_check_render.c --- */
void StampCheck_RenderSprites(void *arg) {
    Scene31EBC_m2 *s = (Scene31EBC_m2 *)arg;
    SpriteGroup_SelectSprite(s, 1, 0, 1);
    s->pos_x = 0x90000;
    s->pos_y = 0x60000;
    SpriteGroup_SubmitSprite(s);
    if (s->has_stamp_b38 != 0) {
        s32 y, x;
        SpriteGroup_SelectSprite(s, 1, 0, 0);
        x = s->stamp_x_b40 + 0x70;
        y = s->stamp_y_b42 + 0x60;
        s->pos_x = x << 12;
        s->pos_y = y << 12;
        SpriteGroup_SubmitSprite(s);
    }
    SpriteGroup_FlushPanel(s, 1);
}

void StampCheck_BuildZoomGrid(Scene31EBC_m2 *s) {
    s32 mode = 0;
    if (s->day8_b60 < s->dow8_b64 + 2) {
        mode = 1;
    }
    if (s->max_day_b68 - s->day8_b60 < 7 - s->dow8_b64) {
        mode = 2;
    }
    if (mode == 1) {
        FileLoader_LoadWithCallback(data_020c9568, Gfx_LoadSubBg0Scr, 0, 0, 0);
        StampCheck_DrawWeekdayTile(s, s->dow8_b64 - 1, 0, 0x280);
        StampCheck_DrawWeekdayTile(s, s->dow8_b64, 1, 0x1a80);
        StampCheck_DrawWeekdayTile(s, s->dow8_b64 + 1, 2, 0x4a80);
        StampCheck_DrawDayNumberTile(s, s->day8_b60 - 1, 0, 0x140);
        StampCheck_DrawDayNumberTile(s, s->day8_b60, 1, 0x1940);
        StampCheck_DrawDayNumberTile(s, s->day8_b60 + 1, 2, 0x4940);
        StampCheck_DrawDayNumberTile(s, s->day8_b60 + 6, 0, 0);
        StampCheck_DrawDayNumberTile(s, s->day8_b60 + 7, 1, 0x1800);
        StampCheck_DrawDayNumberTile(s, s->day8_b60 + 8, 2, 0x4800);
    } else {
        FileLoader_LoadWithCallback(data_020c9590, Gfx_LoadSubBg0Scr, 0, 0, 0);
        StampCheck_DrawDayNumberTile(s, s->day8_b60 - 8, 0, 0x280);
        StampCheck_DrawDayNumberTile(s, s->day8_b60 - 7, 1, 0x1a80);
        StampCheck_DrawDayNumberTile(s, s->day8_b60 - 6, 2, 0x4a80);
        StampCheck_DrawDayNumberTile(s, s->day8_b60 - 1, 0, 0x140);
        StampCheck_DrawDayNumberTile(s, s->day8_b60, 1, 0x1940);
        StampCheck_DrawDayNumberTile(s, s->day8_b60 + 1, 2, 0x4940);
        StampCheck_DrawDayNumberTile(s, s->day8_b60 + 6, 0, 0);
        StampCheck_DrawDayNumberTile(s, s->day8_b60 + 7, 1, 0x1800);
        StampCheck_DrawDayNumberTile(s, s->day8_b60 + 8, 2, 0x4800);
    }
    StampCheck_DrawGridBorders(s, mode, 0);
    StampCheck_DrawGridBorders(s, mode, 1);
    StampCheck_DrawGridBorders(s, mode, 2);
    StampCheck_DrawGridBorders(s, mode, 3);
}

/* --- stamp_check_draw_tiles.c --- */
void StampCheck_DrawDayNumberTile(void *arg, s32 day, s32 mode, s32 vram_off) {
    Scene31 *s = (Scene31 *)arg;
    s32 off;
    u8 *buf;
    u8 *dst;
    u8 *src;
    s32 i;

    if (s->day_b64 == 0 && mode == 0) {
        return;
    }
    if (s->day_b64 == 6 && mode == 2) {
        return;
    }
    if (day < 1) {
        return;
    }
    if ((u32)day > s->max_day_b68) {
        return;
    }

    switch (mode) {
    case 0:
        off = 0x800;
        break;
    case 1:
        off = 0;
        break;
    default:
        off = 0;
        break;
    }

    buf = (u8 *)AppHeap_AllocArray(0x1000);
    dst = (u8 *)G2S_GetBG0CharPtr() + vram_off;

    if (day < 8) {
        FileLoader_ReadSlice(data_020c9490, off + (day << 12), buf, 0x1000);
        src = buf;
        for (i = 0; i < 6; i++) {
            MIi_CpuCopy32(src, dst, 0x140);
            src += 0x140;
            dst += 0x400;
        }
        if (mode == 1) {
            s32 j;
            src = buf + 0x800;
            for (j = 0; j < 6; j++) {
                MIi_CpuCopy32(src, dst, 0x140);
                src += 0x140;
                dst += 0x400;
            }
        }
    } else if (day < 10) {
        s32 j;
        FileLoader_ReadSlice(data_020c94b4, off + ((day - 8) << 12), buf, 0x1000);
        src = buf;
        for (j = 0; j < 6; j++) {
            MIi_CpuCopy32(src, dst, 0x140);
            src += 0x140;
            dst += 0x400;
        }
        if (mode == 1) {
            s32 k;
            src = buf + 0x800;
            for (k = 0; k < 6; k++) {
                MIi_CpuCopy32(src, dst, 0x140);
                src += 0x140;
                dst += 0x400;
            }
        }
    } else {
        if (mode == 0) {
            s32 k;
            FileLoader_ReadSlice(data_020c94d8, ((day % 10) << 11) + 0x2000, buf, 0x800);
            src = buf;
            for (k = 0; k < 6; k++) {
                MIi_CpuCopy32(src, dst, 0x140);
                src += 0x140;
                dst += 0x400;
            }
        } else if (mode == 1) {
            s32 j, k;
            FileLoader_ReadSlice(data_020c94fc, ((day / 10) << 11) + 0x2000, buf, 0x800);
            src = buf;
            for (j = 0; j < 6; j++) {
                MIi_CpuCopy32(src, dst, 0x140);
                src += 0x140;
                dst += 0x400;
            }
            FileLoader_ReadSlice(data_020c9520, ((day % 10) << 11) + 0x2000, buf, 0x800);
            src = buf;
            for (k = 0; k < 6; k++) {
                MIi_CpuCopy32(src, dst, 0x140);
                src += 0x140;
                dst += 0x400;
            }
        } else {
            s32 k;
            FileLoader_ReadSlice(data_020c9544, ((day / 10) << 11) + 0x2000, buf, 0x800);
            src = buf;
            for (k = 0; k < 6; k++) {
                MIi_CpuCopy32(src, dst, 0x140);
                src += 0x140;
                dst += 0x400;
            }
        }
    }

    AppHeap_FreeArray(buf);
}

void StampCheck_DrawWeekdayTile(void *arg, s32 dow, s32 mode, s32 vram_off) {
    Scene31 *s = (Scene31 *)arg;
    s32 off;
    u8 *buf;
    u8 *src;
    u8 *dst;
    s32 i;
    (void)s;

    if (dow < 0) {
        return;
    }
    if (dow > 6) {
        return;
    }

    switch (mode) {
    case 0:
        off = 0x800;
        break;
    case 1:
        off = 0;
        break;
    default:
        off = 0;
        break;
    }

    buf = (u8 *)AppHeap_AllocArray(0x1000);
    off += dow << 12;
    FileLoader_ReadSlice(Locale_FormatAssetPath(data_020c9468, -1), off, buf, 0x1000);

    src = buf;
    dst = (u8 *)G2S_GetBG0CharPtr() + vram_off;
    for (i = 0; i < 6; i++) {
        MIi_CpuCopy32(src, dst, 0x140);
        src += 0x140;
        dst += 0x400;
    }
    if (mode == 1) {
        s32 j;
        src = buf + 0x800;
        for (j = 0; j < 6; j++) {
            MIi_CpuCopy32(src, dst, 0x140);
            src += 0x140;
            dst += 0x400;
        }
    }
    AppHeap_FreeArray(buf);
}

/* --- stamp_check_draw_borders.c --- */
void StampCheck_DrawGridBorders(void *arg, s32 arg1, s32 arg2) {
    Struct_02031654 *state = (Struct_02031654 *)arg;
    u8 *buf = (u8 *)AppHeap_AllocArray(0x200);
    s32 count;
    u8 *dst;
    u8 *src;

    FileLoader_ReadSlice(data_020c9444, 0x7000, buf, 0x200);
    dst = (u8 *)G2S_GetBG0CharPtr() + 0x63c0;
    MIi_CpuCopy32(buf + 0x1e0, dst, 0x20);

    src = buf;
    if (arg2 == 0) {
        if (arg1 == 2) {
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x6100;
            count = 0x14;
        } else {
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x6000;
            count = 0x1c;
        }
        if (state->unk_b64 == 0) {
            s32 i;
            for (i = 0; i < count; i++) {
                MIi_CpuCopy32(src + 0x20, dst, 0x20);
                dst += 0x20;
            }
            src = (arg1 == 2) ? buf : buf + 0x40;
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x60e0;
            MIi_CpuCopy32(src, dst, 0x20);
            src = (arg1 == 1) ? buf + 0x60 : buf + 0x40;
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x6280;
            MIi_CpuCopy32(src, dst, 0x20);
        } else {
            s32 i;
            for (i = 0; i < count; i++) {
                MIi_CpuCopy32(src + 0x1c0, dst, 0x20);
                dst += 0x20;
            }
            src = (arg1 == 2) ? buf + 0xa0 : buf + 0x1a0;
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x60e0;
            MIi_CpuCopy32(src, dst, 0x20);
            src = (arg1 == 1) ? buf + 0x180 : buf + 0x1a0;
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x6280;
            MIi_CpuCopy32(src, dst, 0x20);
        }
    } else if (arg2 == 1) {
        if (arg1 == 2) {
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x6500;
            count = 0x14;
        } else {
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x6400;
            count = 0x1c;
        }
        if (state->unk_b64 == 6) {
            s32 i;
            for (i = 0; i < count; i++) {
                MIi_CpuCopy32(src + 0xe0, dst, 0x20);
                dst += 0x20;
            }
            src = (arg1 == 2) ? buf + 0xc0 : buf + 0x100;
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x64e0;
            MIi_CpuCopy32(src, dst, 0x20);
            src = (arg1 == 1) ? buf + 0x120 : buf + 0x100;
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x6680;
            MIi_CpuCopy32(src, dst, 0x20);
        } else {
            s32 i;
            for (i = 0; i < count; i++) {
                MIi_CpuCopy32(src + 0x1c0, dst, 0x20);
                dst += 0x20;
            }
            src = (arg1 == 2) ? buf + 0xa0 : buf + 0x1a0;
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x64e0;
            MIi_CpuCopy32(src, dst, 0x20);
            src = (arg1 == 1) ? buf + 0x180 : buf + 0x1a0;
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x6680;
            MIi_CpuCopy32(src, dst, 0x20);
        }
    } else if (arg2 == 2) {
        s32 i;
        if (state->unk_b64 == 0) {
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x1bc0;
            count = 0x12;
        } else if (state->unk_b64 == 6) {
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x3c0;
            count = 0x12;
        } else {
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x3c0;
            count = 0x18;
        }
        if (arg1 == 2) {
            src += 0x80;
        } else {
            src += 0x140;
        }
        for (i = 0; i < count; i++) {
            MIi_CpuCopy32(src, dst, 0x20);
            dst += 0x400;
        }
    } else {
        s32 i;
        if (state->unk_b64 == 0) {
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x1be0;
            count = 0x12;
        } else if (state->unk_b64 == 6) {
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x3e0;
            count = 0x12;
        } else {
            dst = (u8 *)G2S_GetBG0CharPtr() + 0x3e0;
            count = 0x18;
        }
        if (arg1 == 1) {
            src += 0x160;
        } else {
            src += 0x140;
        }
        for (i = 0; i < count; i++) {
            MIi_CpuCopy32(src, dst, 0x20);
            dst += 0x400;
        }
    }

    AppHeap_FreeArray(buf);
}
