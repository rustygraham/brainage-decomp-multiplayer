#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/records_graph.h"
#include "game/ui_framework.h"
#include "game/engine.h"
#include "game/save_system.h"
#include "game/menus.h"
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

typedef struct {
    s32 v[4];
} Vec4i;


typedef void (*LoaderCb)(const void *src, u32 offset, u32 szByte);

extern void ResultGraph_PlotLast30Days(ResultGraph *s);

extern u8 data_020ca154[];
extern u8 data_020ca178[];
extern u8 data_020ca19c[];
extern u8 data_020ca1c0[];
extern u8 data_020ca1e4[];
extern s32 g_AppMode;
extern u8 data_020ca208[];
extern u8 data_020ca22c[];
extern u8 data_020ca254[];
extern u8 data_020ca278[];
extern u8 data_020ca298[];
extern u8 data_020ca2d8[];
extern u8 data_020ca2b4[];
extern u8 data_020ca318[];
extern u8 data_020ca2fc[];
extern Vec4i g_CurrentDate;
extern u16 g_LastSavedGameId;

void ResultGraph_LoadAndPlot(ResultGraph *s) {
    u16 white;
    u16 *buf;
    s32 y;
    s32 x;
    Vec4i tmp;

    FileLoader_LoadWithCallback(data_020ca154, GXS_LoadBG0Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ca178, Gfx_LoadSubBg0Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ca19c, GXS_LoadBG2Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ca1c0, Gfx_LoadSubBg2Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ca1e4, GXS_LoadBGPltt, 0, 0, 0);
    MenuBg_LoadHeaderBelt(Gfx_LoadSubBg3Scr, 0, GXS_LoadBG3Char, 0, 0, 1, GXS_LoadBGPltt, g_AppMode, 1);
    FileLoader_LoadWithCallback(data_020ca208, GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ca22c, -1), GXS_LoadOBJ, 0, 0x6000, 0);
    FileLoader_LoadWithCallback(data_020ca254, GXS_LoadOBJPltt, 0, 0, 0);

    s->field_6cc = 1;
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ca278, -1), GXS_LoadOBJ, 0, 0x7000, 0x1000);
    FileLoader_LoadWithCallback(data_020ca298, GXS_LoadOBJPltt, 0x120, 0x120, 0xe0);

    white = 0xffff;
    GX_LoadBGPltt(&white, 0, 2);
    GXS_LoadBGPltt(&white, 0, 2);

    buf = (u16 *)AppHeap_AllocArray(0x800);
    for (y = 0; y < 32; y++) {
        for (x = 0; x < 32; x++) {
            buf[y * 32 + x] = (u16)((y * 32 + x) | 0x4000);
        }
    }
    DC_FlushRange(buf, 0x800);
    Gfx_LoadSubBg1Scr(buf, 0, 0x800);
    AppHeap_FreeArray(buf);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, data_020ca2b4, data_020ca2d8);
    SpriteGroup_LoadSlot(s, 1, 1, data_020ca2fc, data_020ca318);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);

    Canvas_Init(s->canvas, 2, 1, 0);
    Canvas_AddDrawRect(s->canvas, 0, 0, 0x100, 0xc0);

    s->slot = g_ActiveSaveSlot;
    tmp = g_CurrentDate;
    s->year = tmp.v[0];
    s->month = tmp.v[1];
    s->day = tmp.v[2];
    s->field_6dc = tmp.v[3];
    s->gameIdx = g_LastSavedGameId;

    switch (s->gameIdx) {
    case 0:
    case 3:
        s->mode = 6;
        break;
    case 1:
    case 2:
    case 5:
    case 6:
    case 10:
    case 11:
    case 12:
    case 13:
        s->mode = 0;
        break;
    case 9:
        s->mode = 1;
        break;
    case 4:
        s->mode = 2;
        break;
    case 8:
        s->mode = 3;
        break;
    case 7:
        s->mode = 4;
        break;
    case 14:
    default:
        s->mode = 5;
        break;
    }

    ResultGraph_PlotLast30Days(s);
    GXS_LoadBG1Char(Canvas_GetPixelBuffer(s->canvas), 0, 0x6000);
}

static inline void set_pos(ResultGraph *s, s32 x, s32 y) {
    s->renderX = x << 12;
    s->renderY = y << 12;
}

void ResultGraph_RenderSprites(ResultGraph *s) {
    s32 i;
    s32 y;
    s32 gx;
    s32 icon;

    SpriteGroup_SelectSprite(s, 1, 0, 0x1a);
    set_pos(s, s->lastY + 1, s->lastX + 1);
    s->renderAnimFlag = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
    SpriteGroup_SubmitSprite(s);

    for (i = 0; i < 30; i++) {
        if (s->yCoords[i] != 0) {
            SpriteGroup_SelectSprite(s, 1, 0, 0x23);
            set_pos(s, s->yCoords[i] + 1, 0x21 + i * 5);
            SpriteGroup_SubmitSprite(s);
        }
    }

    gx = 0x22;
    switch (s->mode) {
    case 0: {
        s32 k;
        for (k = 0; k < 6; k++, gx += 0x1e) {
            SpriteGroup_SelectSprite(s, 1, 0, 6 - k);
            s->renderX = gx << 12;
            s->renderY = 0x14000;
            SpriteGroup_SubmitSprite(s);
        }
        break;
    }
    case 6: {
        s32 k;
        for (k = 0; k < 3; k++, gx += 0x3c) {
            SpriteGroup_SelectSprite(s, 1, 0, 3 - k);
            s->renderX = gx << 12;
            s->renderY = 0x14000;
            SpriteGroup_SubmitSprite(s);
        }
        break;
    }
    case 1: {
        s32 k;
        for (k = 0; k < 6; k++) {
            SpriteGroup_SelectSprite(s, 1, 0, 8 - k);
            s->renderX = gx << 12;
            s->renderY = 0x10000;
            SpriteGroup_SubmitSprite(s);
            SpriteGroup_SelectSprite(s, 1, 0, 0);
            s->renderX = gx << 12;
            s->renderY = 0x18000;
            SpriteGroup_SubmitSprite(s);
            gx += 0x1e;
        }
        break;
    }
    case 2: {
        s32 k;
        for (k = 0; k < 4; k++) {
            SpriteGroup_SelectSprite(s, 1, 0, k * 3);
            s->renderX = gx << 12;
            s->renderY = 0x18000;
            SpriteGroup_SubmitSprite(s);
            gx += 0x1e;
        }
        SpriteGroup_SelectSprite(s, 1, 0, 1);
        s->renderX = gx << 12;
        s->renderY = 0x10000;
        SpriteGroup_SubmitSprite(s);
        SpriteGroup_SelectSprite(s, 1, 0, 2);
        s->renderX = gx << 12;
        s->renderY = 0x18000;
        SpriteGroup_SubmitSprite(s);
        SpriteGroup_SelectSprite(s, 1, 0, 1);
        s->renderX = (gx + 0x1e) << 12;
        s->renderY = 0x10000;
        SpriteGroup_SubmitSprite(s);
        SpriteGroup_SelectSprite(s, 1, 0, 5);
        s->renderX = (gx + 0x1e) << 12;
        s->renderY = 0x18000;
        SpriteGroup_SubmitSprite(s);
        break;
    }
    case 3: {
        s32 k;
        for (k = 0; k < 6; k++, gx += 0x1e) {
            SpriteGroup_SelectSprite(s, 1, 0, k);
            s->renderX = gx << 12;
            s->renderY = 0x14000;
            SpriteGroup_SubmitSprite(s);
        }
        break;
    }
    case 4: {
        s32 k;
        for (k = 0; k < 5; k++) {
            if (k != 0) {
                SpriteGroup_SelectSprite(s, 1, 0, k * 2);
                s->renderX = gx << 12;
                s->renderY = 0x10000;
                SpriteGroup_SubmitSprite(s);
            }
            SpriteGroup_SelectSprite(s, 1, 0, 0);
            s->renderX = gx << 12;
            s->renderY = 0x18000;
            SpriteGroup_SubmitSprite(s);
            gx += 0x1e;
        }
        SpriteGroup_SelectSprite(s, 1, 0, 1);
        s->renderX = gx << 12;
        s->renderY = 0xc000;
        SpriteGroup_SubmitSprite(s);
        SpriteGroup_SelectSprite(s, 1, 0, 0);
        s->renderX = gx << 12;
        s->renderY = 0x13000;
        SpriteGroup_SubmitSprite(s);
        SpriteGroup_SelectSprite(s, 1, 0, 0);
        s->renderX = gx << 12;
        s->renderY = 0x1b000;
        SpriteGroup_SubmitSprite(s);
        break;
    }
    case 5: {
        s32 k;
        for (k = 0; k < 4; k++, gx += 0x1e) {
            if (k != 0) {
                SpriteGroup_SelectSprite(s, 1, 0, k);
                s->renderX = gx << 12;
                s->renderY = 0x10000;
                SpriteGroup_SubmitSprite(s);
            }
            SpriteGroup_SelectSprite(s, 1, 0, 0);
            s->renderX = gx << 12;
            s->renderY = 0x18000;
            SpriteGroup_SubmitSprite(s);
        }
        break;
    }
    }

    y = 0x25;
    if (s->months[0] > 9) {
        SpriteGroup_SelectSprite(s, 1, 0, (s32)s->months[0] / 10 + 0x10);
        s->renderX = 0x1a000;
        s->renderY = y << 12;
        SpriteGroup_SubmitSprite(s);
        y += 6;
    }
    SpriteGroup_SelectSprite(s, 1, 0, (s32)s->months[0] % 10 + 0x10);
    s->renderX = 0x1a000;
    s->renderY = y << 12;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, 1, 0, 0xf);
    s->renderX = 0x1a000;
    s->renderY = (y + 6) << 12;
    SpriteGroup_SubmitSprite(s);
    y += 0xd;
    if (s->days[0] > 9) {
        SpriteGroup_SelectSprite(s, 1, 0, (s32)s->days[0] / 10 + 0x10);
        s->renderX = 0x1a000;
        s->renderY = y << 12;
        SpriteGroup_SubmitSprite(s);
        y += 8;
    }
    SpriteGroup_SelectSprite(s, 1, 0, (s32)s->days[0] % 10 + 0x10);
    s->renderX = 0x1a000;
    s->renderY = y << 12;
    SpriteGroup_SubmitSprite(s);

    y = 0x70;
    if (s->months[15] > 9) {
        SpriteGroup_SelectSprite(s, 1, 0, (s32)s->months[15] / 10 + 0x10);
        s->renderX = 0x1a000;
        s->renderY = y << 12;
        SpriteGroup_SubmitSprite(s);
        y += 6;
    }
    SpriteGroup_SelectSprite(s, 1, 0, (s32)s->months[15] % 10 + 0x10);
    s->renderX = 0x1a000;
    s->renderY = y << 12;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, 1, 0, 0xf);
    s->renderX = 0x1a000;
    s->renderY = (y + 6) << 12;
    SpriteGroup_SubmitSprite(s);
    y += 0xd;
    if (s->days[15] > 9) {
        SpriteGroup_SelectSprite(s, 1, 0, (s32)s->days[15] / 10 + 0x10);
        s->renderX = 0x1a000;
        s->renderY = y << 12;
        SpriteGroup_SubmitSprite(s);
        y += 8;
    }
    SpriteGroup_SelectSprite(s, 1, 0, (s32)s->days[15] % 10 + 0x10);
    s->renderX = 0x1a000;
    s->renderY = y << 12;
    SpriteGroup_SubmitSprite(s);

    switch (s->field_7e8) {
    case 0:
        icon = (s->field_7e4 == 0) ? 0xb : 0xa;
        break;
    case 1:
        icon = (s->field_7e4 == 0) ? 4 : 2;
        break;
    case 2:
        icon = (s->field_7e4 == 0) ? 5 : 3;
        break;
    }
    SpriteGroup_SelectSprite(s, 1, 1, icon);
    s->renderX = 0x100000;
    s->renderY = 0xc0000;
    s->renderAnimFlag = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_FlushPanel(s, 1);
}
