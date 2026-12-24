#include "game/save_system.h"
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
extern DayRecordBlock g_SlotDayRecordHistory[];

extern s32 RecordGraph_CollectMonthlyScores(GraphObj *g, s32 count, DayRecordBlock *entries);
extern void Canvas_DrawBrushDot(Canvas36 *c, s32 y, s32 x);
extern int Canvas_DrawLine(Canvas36 *c, s32 y0, s32 x0, s32 y1, s32 x1);

s32 RecordGraph_ScoreToY(GraphObj *g, s32 score);
void RecordGraph_DrawCurve(GraphObj *g, s32 count, s32 count2);

void RecordGraph_PlotCurrentPlayer(GraphObj *g) {
    u16 count = *(u16 *)(g_ProfileMetaSaves[g->slot_6e4]->buf + 4);
    s32 i;
    s32 limit;
    s32 c1;
    s32 c2;

    if (g->flag_86c != 0) {
        Canvas_Clear(g->canvas_a68, 0);
    }
    for (i = 0; i < 0x3e; i++) {
        g->scores_6f4[i] = 0;
        g->ypos_774[i] = 0;
    }
    limit = (g->u.mode_6e0 < 2) ? 0x1f : 0x3e;
    c2 = RecordGraph_CollectMonthlyScores(g, count, g_SlotDayRecordHistory);
    c1 = -1;
    for (i = 0; i < limit; i++) {
        if (g->scores_6f4[i] != 0) {
            g->ypos_774[i] = RecordGraph_ScoreToY(g, g->scores_6f4[i]);
            c1++;
        }
    }
    RecordGraph_DrawCurve(g, c1, c2);
}

void RecordGraph_DrawCurve(GraphObj *g, s32 count, s32 count2) {
    s32 i;

    if (count < 0) {
        return;
    }
    if (count == 0) {
        if (count2 == 0) {
            for (i = 0; i < 0x1f; i++) {
                if (g->scores_6f4[i] != 0) {
                    Canvas_DrawBrushDot(g->canvas_a68, g->ypos_774[i], 0x20 + i * 5);
                }
            }
        } else {
            for (i = 0; i < 0x1f; i++) {
                if (g->scores_6f4[i + 0x1f] != 0) {
                    Canvas_DrawBrushDot(g->canvas_a6c, g->ypos_774[i + 0x1f], 0x20 + i * 5);
                }
            }
        }
    } else if (g->u.mode_6e0 < 2) {
        s32 hasPrev = 0;
        s32 prevY;
        s32 prevX;
        for (i = 0; i < 0x1f; i++) {
            if (g->scores_6f4[i] != 0) {
                s32 y = g->ypos_774[i];
                if (hasPrev != 0) {
                    Canvas_DrawLine(g->canvas_a68, prevY, prevX, y, 0x20 + i * 5);
                }
                prevY = y;
                prevX = 0x20 + i * 5;
                hasPrev = 1;
            }
        }
    } else {
        s32 lastIdx;
        s32 needBridge = 0;
        s32 prevY;
        s32 prevX;
        s32 hasPrev = 0;
        s32 x2;
        s32 y;
        for (i = 0; i < 0x1f; i++) {
            if (g->scores_6f4[i] != 0) {
                y = g->ypos_774[i];
                if (hasPrev != 0) {
                    Canvas_DrawLine(g->canvas_a68, prevY, prevX, y, 0x20 + i * 5);
                }
                prevY = y;
                prevX = 0x20 + i * 5;
                hasPrev = 1;
                lastIdx = i;
                needBridge = 1;
            }
        }
        if (count2 == 0) {
            return;
        }
        for (; i < 0x3e; i++) {
            if (g->scores_6f4[i] != 0) {
                x2 = 0x20 + (i - 0x1f) * 5;
                y = g->ypos_774[i];
                if (needBridge != 0) {
                    s32 midY = prevY + ((0x1f - lastIdx) * (y - prevY)) / (i - lastIdx + 3);
                    needBridge = 0;
                    Canvas_DrawLine(g->canvas_a68, prevY, prevX, midY, 0xbc);
                    prevY = midY;
                    prevX = 4;
                }
                if (hasPrev != 0) {
                    Canvas_DrawLine(g->canvas_a6c, prevY, prevX, y, x2);
                }
                hasPrev = 1;
                prevY = y;
                prevX = x2;
            }
        }
    }
}

s32 RecordGraph_ScoreToY(GraphObj *g, s32 score) {
    s32 v = score - 1;
    s32 res;
    switch (g->scale_type_874) {
    case 0:
        res = 0xb3 - v / 120;
        break;
    case 6:
        res = 0xb3 - v / 60;
        break;
    case 1:
        res = 0xb3 - (v - 20) * 3;
        break;
    case 5:
        res = v * 3;
        break;
    case 3:
        res = v * 30;
        break;
    case 2:
        res = v;
        break;
    case 4:
    default:
        res = (v * 3) / 2;
        break;
    }
    res += 0x20;
    if (res > 0xd3) {
        res = 0xd3;
    }
    if (res < 0x20) {
        res = 0x20;
    }
    return res;
}
