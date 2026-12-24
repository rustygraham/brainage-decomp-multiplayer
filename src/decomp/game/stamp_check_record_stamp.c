#include "sdk/nitro.h"
#include "game/save_system.h"
#pragma opt_propagation off

#ifdef __cplusplus
extern "C" {
#endif
typedef unsigned char u8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u8 pad0[0xb40];
    s16 f_b40;
    s16 f_b42;
    u8 pad1[0xb58 - 0xb44];
    s32 f_b58;
    s32 f_b5c;
    s32 f_b60;
} GameWork;

typedef struct {
    u8 pad0[0x14];
    u8 f_14;
    u8 f_15;
    u8 f_16;
    u8 f_17;
    s16 f_18;
    s16 f_1a;
    u8 pad1[0x20 - 0x1c];
} DataObjA;

typedef struct {
    u8 pad0[0x12];
    u16 f_12;
    u16 f_14;
} DataObjB;

typedef struct {
    u8 raw[0x20];
} DataEntry32;

extern DataObjA ** volatile g_TodayRecordSaves[];
extern DataObjB ** volatile g_ProfileMetaSaves[];
extern DataEntry32 g_SlotDayRecordHistory[];

extern int DayRecordSave_Write(DataObjA **p, s32 idx, u16 v);

void StampCheck_RecordDailyStamp(GameWork *w) {
    s32 idx = g_ActiveSaveSlot;
    u16 cnt;
    u16 flags;
    DataObjB *b;
    DataEntry32 *tbl;
    s32 v;

    (*g_TodayRecordSaves[idx])->f_17 = 1;
    (*g_TodayRecordSaves[idx])->f_18 = (s16)(w->f_b40 / 4);
    (*g_TodayRecordSaves[idx])->f_1a = (s16)(w->f_b42 / 4);
    (*g_TodayRecordSaves[idx])->f_14 = (u8)w->f_b58;
    (*g_TodayRecordSaves[idx])->f_15 = (u8)w->f_b5c;
    (*g_TodayRecordSaves[idx])->f_16 = (u8)w->f_b60;

    b = *g_ProfileMetaSaves[idx];
    cnt = (u16)(b->f_12 + 1);
    if (cnt <= 60) {
        flags = b->f_14;
        switch (cnt) {
        case 1:
            flags |= 0x001;
            break;
        case 2:
            flags |= 0x002;
            break;
        case 3:
            flags |= 0x004;
            break;
        case 5:
            flags |= 0x200;
            break;
        case 7:
            flags |= 0x400;
            break;
        case 9:
            flags |= 0x008;
            break;
        case 11:
            flags |= 0x010;
            break;
        case 13:
            flags |= 0x020;
            break;
        case 15:
            flags |= 0x040;
            break;
        case 17:
            flags |= 0x080;
            break;
        case 20:
            flags |= 0x100;
            break;
        }
        b->f_14 = flags;
    }

    (*g_ProfileMetaSaves[idx])->f_12 = cnt;
    v = g_TodayRecordHistoryIdx;
    tbl = g_SlotDayRecordHistory;
    DayRecordSave_Write(g_TodayRecordSaves[idx], idx, (u16)v);
    MI_CpuCopy8(*g_TodayRecordSaves[idx], &tbl[v], 0x20);
}
#ifdef __cplusplus
}
#endif
