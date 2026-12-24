#include "sdk/nitro.h"
#include "game/save_system.h"
#include "game/records_graph.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/menus.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u8 d[12];
} Days12;

typedef struct {
    s32 v[4];
} Date4;


typedef struct {
    u8 pad0[4];
    u16 count;
    u8 pad6;
    u8 active;
} UserHdr;


typedef struct {
    s32 f00;
    s32 f04;
} Pair8;

extern void RecordGraph_LoadSingleGfx(RecordGraph *s);
extern void RecordGraph_LoadDualGfxRightHanded(RecordGraph *s);
extern void RecordGraph_LoadDualGfxLeftHanded(RecordGraph *s);
extern void RecordGraph_LoadPlayerNameTag(RecordGraph *g, s32 slot, s32 idx);
extern void RecordGraph_PlotCurrentPlayer(RecordGraph *g);
extern void Gfx_SetMainBg1Offset(s32 x, s32 y);
extern void Gfx_LoadMainBg3Scr(const void *src, u32 off, u32 size);
extern u32 SaveSystem_AddDaysToDate(s32 year, s32 month, s32 day, s32 delta);
extern int Canvas_DrawLine(void *ctx, s32 y0, s32 x0, s32 y1, s32 x1);

extern Pair8 data_020c6468[];
extern u32 data_020ca0e8;
extern u32 data_020ca0c4;
extern u32 data_020ca130;
extern u32 data_020ca10c;
extern Date4 g_CurrentDate;
extern UserHdr **g_ProfileHeaderSaves[];
extern u8 g_CalendarSelectedYear;
extern u8 g_CalendarSelectedMonth;

s32 ResultGraph_ScoreToY(ResultGraph *g, s32 score) {
    s32 x = score - 1;
    s32 y;

    switch (g->mode) {
    case 0:
        y = 0xb3 - x / 120;
        break;
    case 6:
        y = 0xb3 - x / 60;
        break;
    case 1:
        y = 0xb3 - (x - 0x14) * 3;
        break;
    case 5:
        y = x * 3;
        break;
    case 3:
        y = x * 0x1e;
        break;
    case 2:
        y = x;
        break;
    default:
        y = (x * 3) / 2;
        break;
    }

    y += 0x20;
    if (y > 0xd3) {
        y = 0xd3;
    }
    if (y < 0x20) {
        y = 0x20;
    }
    return y;
}

RecordGraph *RecordGraph_Create(RecordGraph *s) {
    void *p;

    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->btnMgr);
    s->f86c = 0;

    p = AppHeap_AllocObj(0x101b4);
    if (p != 0) {
        p = Canvas_Create(p);
    }
    s->fa68 = p;

    p = AppHeap_AllocObj(0x101b4);
    if (p != 0) {
        p = Canvas_Create(p);
    }
    s->fa6c = p;

    return s;
}

RecordGraph *RecordGraph_Destroy(RecordGraph *s) {
    {
        void *p = s->fa68;
        if (p != 0) {
            Canvas_Destroy(p);
            AppHeap_FreeObj(p);
        }
    }
    {
        void *p = s->fa6c;
        if (p != 0) {
            Canvas_Destroy(p);
            AppHeap_FreeObj(p);
        }
    }
    SpriteGroup_UnloadSlot(s, 0, 0);
    SpriteGroup_UnloadSlot(s, 1, 0);
    TouchBtnMgr_Destroy(s->btnMgr);
    SpriteGroup_Destroy(s);
    return s;
}

void RecordGraph_Setup(RecordGraph *s, s32 mode, s32 kind, s32 yr_arg, s32 mo_arg) {
    u8 yr;
    u8 mo;

    MenuBg_LoadHeaderBelt((void *)Gfx_LoadMainBg3Scr, 0, (void *)GX_LoadBG3Char, 0, data_020c6468[kind].f00, data_020c6468[kind].f04, (void *)GX_LoadBGPltt, g_AppMode, 0);

    if (s->f86c == 0) {
        u16 pal;
        Date4 d;
        s32 i;

        if (mode == 0) {
            if (g_IsLeftHanded == 0) {
                s->field_6e0 = 0;
            } else {
                s->field_6e0 = 1;
            }
            RecordGraph_LoadSingleGfx(s);
        } else {
            if (g_IsLeftHanded == 0) {
                s->field_6e0 = 2;
                RecordGraph_LoadDualGfxRightHanded(s);
            } else {
                s->field_6e0 = 3;
                RecordGraph_LoadDualGfxLeftHanded(s);
            }
        }

        pal = 0xffff;
        GX_LoadBGPltt(&pal, 0, 2);
        GXS_LoadBGPltt(&pal, 0, 2);

        SpriteGroup_Init(s);
        SpriteGroup_LoadSlot(s, 0, 0, &data_020ca0c4, &data_020ca0e8);
        SpriteGroup_LoadSlot(s, 1, 0, &data_020ca10c, &data_020ca130);

        Canvas_Init(s->fa68, 2, 1, 0);
        Canvas_AddDrawRect(s->fa68, 0, 0, 0x100, 0xc0);
        Canvas_Init(s->fa6c, 2, 1, 0);
        Canvas_AddDrawRect(s->fa6c, 0, 0, 0x100, 0xc0);

        s->field_6b4 = 0;
        s->field_6b8 = 0;
        s->field_6bc = 0;
        s->field_6c0 = 0;
        s->field_6c4 = -1;
        s->field_6b0 = 0;
        s->field_6e4 = g_ActiveSaveSlot;
        d = g_CurrentDate;
        s->field_6d0 = d.v[0];
        s->field_6d4 = d.v[1];
        s->field_6d8 = d.v[2];
        s->field_6dc = d.v[3];
        s->field_6f0 = (s->field_6d0 << 16) | (s->field_6d4 << 8) | s->field_6d8;
        s->field_6ec = 0;
        s->field_6e8 = 0;

        if (s->field_6e0 > 1) {
            for (i = 0; i < 4; i++) {
                if ((*g_ProfileHeaderSaves[i])->active != 0) {
                    if (i == s->field_6e4) {
                        RecordGraph_LoadPlayerNameTag(s, i, 0);
                    } else {
                        RecordGraph_LoadPlayerNameTag(s, i, s->field_6e8 + 1);
                        s->field_6e8++;
                    }
                }
            }
        }
    }

    s->f870 = kind;
    switch (s->f870) {
    case 0:
    case 3:
        s->f874 = 6;
        break;
    case 1:
    case 2:
    case 5:
    case 6:
    case 10:
    case 11:
    case 12:
    case 13:
        s->f874 = 0;
        break;
    case 9:
        s->f874 = 1;
        break;
    case 4:
        s->f874 = 2;
        break;
    case 8:
        s->f874 = 3;
        break;
    case 7:
        s->f874 = 4;
        break;
    case 14:
    default:
        s->f874 = 5;
        break;
    }

    if (mo_arg == 0) {
        yr = s->field_6d0;
        mo = s->field_6d4;
    } else {
        yr = yr_arg;
        mo = mo_arg;
    }

    if (mode == 0) {
        s->f770 = yr;
        s->f772 = mo;
        s->f771 = yr;
        s->f773 = mo;
        g_CalendarSelectedYear = yr;
        g_CalendarSelectedMonth = mo;
    } else {
        s->f771 = yr;
        s->f773 = mo;
        if (mo == 1) {
            if (yr != 0) {
                s->f770 = yr - 1;
                s->f772 = 12;
            } else {
                s->f770 = yr;
                s->f772 = mo;
                s->f771 = yr;
                s->f773 = mo + 1;
            }
        } else {
            s->f770 = yr;
            s->f772 = mo - 1;
        }
    }

    RecordGraph_PlotCurrentPlayer(s);
    Gfx_SetMainBg1Offset(0, 0);

    if (s->field_6e0 < 2) {
        GX_LoadBG1Char(Canvas_GetPixelBuffer(s->fa68), 0, 0x6000);
    } else if (s->field_6e0 == 2) {
        Gfx_SetSubBg1Offset(0, 0);
        GX_LoadBG1Char(Canvas_GetPixelBuffer(s->fa68), 0, 0x6000);
        GXS_LoadBG1Char(Canvas_GetPixelBuffer(s->fa6c), 0, 0x6000);
    } else if (s->field_6e0 == 3) {
        Gfx_SetSubBg1Offset(0, 0);
        GXS_LoadBG1Char(Canvas_GetPixelBuffer(s->fa68), 0, 0x6000);
        GX_LoadBG1Char(Canvas_GetPixelBuffer(s->fa6c), 0, 0x6000);
    }

    s->f86c = 1;
    REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1f00;
    if (mode != 0) {
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1f00;
    }
}
