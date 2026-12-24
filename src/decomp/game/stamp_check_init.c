#include "sdk/nitro.h"
#include "game/engine.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;
typedef volatile u32 vu32;

typedef struct {
    s32 val_00;
    s32 pad_04;
    s16 x_08;
    s16 y_0a;
} CalNode;

typedef struct {
    u8 render_00[0x290];
    u8 cal_290[0x1c];
    s32 cal_flag_2ac;
    u8 pad_2b0[0x2f4];
    CalNode nodes_5a4[31];
    u8 btn_718[0x420];
    s32 cur_val_b38;
    u8 pad_b3c[4];
    u16 cur_x_b40;
    u16 cur_y_b42;
    u8 pad_b44[0xc];
    s32 day_b50;
    u8 pad_b54[4];
    s32 year_b58;
    s32 month_b5c;
    u8 pad_b60[4];
    s32 dow_b64;
    s32 days_b68;
} Scene32;

extern const s8 data_020c95b4[];
extern const s8 data_020c95d4[];
extern const s8 data_020c95f8[];
extern const s8 data_020c9618[];
extern const s8 data_020c9638[];
extern const u16 data_020c6434[2];
extern const s8 data_020c9658[];
extern const s8 data_020c9678[];

extern void StampCheck_ResetDateState(Scene32 *s);
extern void Calendar_Init(void *cal, s32 screen);
extern s32 Calendar_SetMonth(void *cal, s32 year, s32 month, s32 flag);
extern void StampCheck_BuildZoomGrid(Scene32 *s);
extern void Calendar_LoadStampGraphics(void *cal, s32 flag);
extern void FileLoader_ReadSlice(const s8 *input, s32 offset, void *destination, u32 count);


void StampCheck_InitScene(Scene32 *w) {
    u16 pal[2];
    u8 *buf;

    Gfx_ResetDisplayMode(3);
    Fade_SetBlank(0);

    REG_DISPCNT &= ~0x00300010;
    REG_DISPCNT_SUB &= ~0x00300010;

    MI_DmaFill32(GXi_DmaId, G2S_GetBG0CharPtr(), 0, 0x8000);

    FileLoader_LoadWithCallback(data_020c95b4, (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020c95d4, -1), (void *)GXS_LoadOBJ, 0, 0x6000, 0);
    FileLoader_LoadWithCallback(data_020c95f8, (void *)GXS_LoadOBJPltt, 0, 0, 0);

    SpriteGroup_Init(w->render_00);
    SpriteGroup_LoadSlot(w->render_00, 1, 0, data_020c9618, data_020c9638);

    TouchBtnMgr_Reset(w->btn_718);
    TouchBtnMgr_AddButton(w->btn_718, 0, 0, 0x48, 0x38, 0x50, 0x50);

    StampCheck_ResetDateState(w);
    Calendar_Init(w->cal_290, 0);
    w->cal_flag_2ac = 1;
    w->days_b68 = Calendar_SetMonth(w->cal_290, w->year_b58 + 2000, w->month_b5c, 1);
    StampCheck_BuildZoomGrid(w);
    Calendar_LoadStampGraphics(w->cal_290, 1);

    w->cur_val_b38 = w->nodes_5a4[w->day_b50 - 1].val_00;
    w->cur_x_b40 = (u16)(w->nodes_5a4[w->day_b50 - 1].x_08 << 2);
    w->cur_y_b42 = (u16)(w->nodes_5a4[w->day_b50 - 1].y_0a << 2);

    pal[0] = data_020c6434[0];
    pal[1] = data_020c6434[1];

    buf = (u8 *)AppHeap_AllocArray(0x60);
    FileLoader_LoadWithCallback(data_020c9658, (void *)GXS_LoadBGPltt, 0, 0, 0);
    FileLoader_ReadSlice(data_020c9678, 0x20, buf, 0x60);

    if (w->dow_b64 != 1) {
        GXS_LoadBGPltt(buf, 0x60, 0x20);
    }
    if (w->dow_b64 == 0) {
        GXS_LoadBGPltt(buf + 0x40, 0x20, 0x20);
    }
    if (w->dow_b64 == 6) {
        GXS_LoadBGPltt(buf + 0x20, 0x20, 0x20);
    }
    if (w->dow_b64 != 5) {
        GXS_LoadBGPltt(buf, 0x40, 0x20);
    }
    GXS_LoadBGPltt(pal, 0, 2);
    AppHeap_FreeArray(buf);

    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
}
