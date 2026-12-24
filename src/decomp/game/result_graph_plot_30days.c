#include "game/records_graph.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned long u32;
typedef signed long s32;

typedef struct {
    u8 d[12];
} Days12;


typedef struct {
    u16 f00;
    u16 f02;
    u16 count;
} SaveHeader;

typedef struct {
    u16 scores[9];
    u16 pad12;
    u8 year;
    u8 month;
    u8 day;
    u8 valid;
    s16 f18;
    s16 f1a;
    u32 pad1c;
} DayRecord;

extern u32 SaveSystem_AddDaysToDate(int year, int month, int day, int delta);
extern s32 ResultGraph_ScoreToY(ResultGraph *g, s32 score);
extern int Canvas_DrawLine(void *ctx, s32 y0, s32 x0, s32 y1, s32 x1);

extern SaveHeader **g_ProfileMetaSaves[];
extern const Days12 data_020c64b8;
extern DayRecord g_SlotDayRecordHistory[];

void ResultGraph_PlotLast30Days(ResultGraph *g) {
    u16 count = (*g_ProfileMetaSaves[g->slot])->count;
    Days12 daysInMonth = data_020c64b8;
    s32 started;
    s32 year;
    s32 month;
    s32 day;
    u32 endDate;
    u32 startDate;
    s32 maxDay;
    s32 i;
    u32 d;
    s32 idx;
    s32 prevValid;
    s32 prevY;
    s32 prevX;
    s32 x;
    DayRecord *rec;

    year = g->year;
    month = g->month;
    day = g->day;
    endDate = ((u32)year << 16) | ((u32)month << 8) | (u32)day;
    started = 0;
    g->entryCount = 0;
    for (i = 0; i < 30; i++) {
        g->scores[i] = 0;
        g->yCoords[i] = 0;
    }

    startDate = SaveSystem_AddDaysToDate(year & 0xff, month & 0xff, day & 0xff, -29);
    year = (startDate >> 16) & 0xff;
    month = (startDate >> 8) & 0xff;
    day = startDate & 0xff;

    rec = g_SlotDayRecordHistory;
    for (i = 0; i < count; i++, rec++) {
        u16 score = rec->scores[g->gameIdx];
        if (score != 0) {
            d = ((u32)rec->year << 16) | ((u32)rec->month << 8) | rec->day;
            if (d >= startDate && d <= endDate) {
                g->entries[g->entryCount].score = score;
                g->entries[g->entryCount].year = rec->year;
                g->entries[g->entryCount].month = rec->month;
                g->entries[g->entryCount].day = rec->day;
                g->entryCount++;
            }
        }
        if (g->entryCount >= 30) {
            break;
        }
    }

    maxDay = daysInMonth.d[(u32)(month - 1)];
    if (month == 2 && (year % 4) == 0) {
        maxDay++;
    }

    idx = 0;
    do {
        d = (year << 16) | (month << 8) | day;
        if (d <= endDate) {
            for (i = 0; i < g->entryCount; i++) {
                u32 ed = ((u32)g->entries[i].year << 16) | ((u32)g->entries[i].month << 8) | g->entries[i].day;
                if (ed == d) {
                    g->scores[idx] = g->entries[i].score;
                    g->yCoords[idx] = ResultGraph_ScoreToY(g, g->scores[idx]);
                    started = 1;
                    break;
                }
            }
        }
        if (started != 0) {
            g->months[idx] = (u8)month;
            g->days[idx] = (u8)day;
            idx++;
        }
        day++;
        if (day > maxDay) {
            day = 1;
            if (month == 12) {
                month = 1;
                year++;
            } else {
                month++;
            }
            maxDay = daysInMonth.d[(u32)(month - 1)];
            if (month == 2 && (year % 4) == 0) {
                maxDay++;
            }
        }
    } while (idx < 30);

    prevValid = 0;
    x = 0x20;
    for (i = 0; i < 30; i++) {
        if (g->scores[i] != 0) {
            s32 y = g->yCoords[i];
            if (prevValid != 0) {
                Canvas_DrawLine(g->canvas, prevY, prevX, y, x);
            }
            g->lastY = y;
            g->lastX = x;
            prevY = y;
            prevX = x;
            prevValid = 1;
        }
        x += 5;
    }
}
