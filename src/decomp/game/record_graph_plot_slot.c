#include "game/save_system.h"
#include "game/engine.h"
#include "sdk/nitro.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x100a0];
    u8 color_a0;
} Canvas36;

typedef struct {
    u8 pad0[0x290];
    u8 sub_290[0x448];
    void *obj_6d8;
    void *obj_6dc;
    union {
        void *obj_6e0;
        s32 mode_6e0;
    } u;
    s32 slot_6e4;
    s32 pad6e8;
    s32 flag_6ec;
    u32 max_date_6f0;
    u16 scores_6f4[0x3e];
    u8 year0_770;
    u8 year1_771;
    u8 month0_772;
    u8 month1_773;
    s32 ypos_774[0x3e];
    s32 flag_86c;
    s32 game_idx_870;
    s32 scale_type_874;
    u8 pad878[0x1f0];
    Canvas36 *canvas_a68;
    Canvas36 *canvas_a6c;
} GraphObj;

extern SaveDataBuf *g_ProfileMetaSaves[4];

extern void SaveSystem_LoadSlotHistory(s32 slot, void *dst);
extern s32 RecordGraph_CollectMonthlyScores(GraphObj *g, s32 count, DayRecordBlock *entries);
extern s32 RecordGraph_ScoreToY(GraphObj *g, s32 score);
extern void RecordGraph_DrawCurve(GraphObj *g, s32 count, s32 count2);

void RecordGraph_PlotPlayerSlot(GraphObj *g, s32 slot, s32 colorIdx, s32 clear) {
    u16 count = *(u16 *)(g_ProfileMetaSaves[slot]->buf + 4);
    s32 i;
    s32 limit;
    DayRecordBlock *entries;
    s32 c1;
    s32 c2;
    u8 col;

    if (clear == 0) {
        g->flag_6ec = 1;
    } else {
        Canvas_Clear(g->canvas_a68, 0);
        Canvas_Clear(g->canvas_a6c, 0);
        g->flag_6ec = 0;
    }
    for (i = 0; i < 0x3e; i++) {
        g->scores_6f4[i] = 0;
        g->ypos_774[i] = 0;
    }
    limit = (g->u.mode_6e0 < 2) ? 0x1f : 0x3e;
    entries = (DayRecordBlock *)AppHeap_AllocArray(0x3000);
    SaveSystem_LoadSlotHistory(slot, entries);
    c2 = RecordGraph_CollectMonthlyScores(g, count, entries);
    AppHeap_FreeArray(entries);
    c1 = -1;
    for (i = 0; i < limit; i++) {
        if (g->scores_6f4[i] != 0) {
            g->ypos_774[i] = RecordGraph_ScoreToY(g, g->scores_6f4[i]);
            c1++;
        }
    }
    col = (u8)(colorIdx + 1);
    g->canvas_a68->color_a0 = col;
    g->canvas_a6c->color_a0 = col;
    RecordGraph_DrawCurve(g, c1, c2);
    if (g->u.mode_6e0 < 2) {
        GX_LoadBG1Char(Canvas_GetPixelBuffer(g->canvas_a68), 0, 0x6000);
    } else if (g->u.mode_6e0 == 2) {
        Gfx_SetSubBg1Offset(0, 0);
        GX_LoadBG1Char(Canvas_GetPixelBuffer(g->canvas_a68), 0, 0x6000);
        GXS_LoadBG1Char(Canvas_GetPixelBuffer(g->canvas_a6c), 0, 0x6000);
    } else if (g->u.mode_6e0 == 3) {
        Gfx_SetSubBg1Offset(0, 0);
        GXS_LoadBG1Char(Canvas_GetPixelBuffer(g->canvas_a68), 0, 0x6000);
        GX_LoadBG1Char(Canvas_GetPixelBuffer(g->canvas_a6c), 0, 0x6000);
    }
}
