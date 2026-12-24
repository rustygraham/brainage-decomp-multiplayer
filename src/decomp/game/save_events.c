#include "game/save_system.h"
#include "game/engine.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/text_engine.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;
typedef unsigned long long u64;
typedef signed long long s64;
typedef volatile u8 vu8;
typedef volatile u16 vu16;
typedef volatile u32 vu32;
typedef int BOOL;

typedef struct {
    u16 count;
    u8 field_02;
} SaveSubA;

typedef struct {
    SaveSubA *buf;
} SaveObjA;

typedef struct { u8 *p; } W;

extern ProfileMetaSave *g_ProfileMetaSaves[];
extern DayRecordBlock g_SlotDayRecordHistory[];
extern DayRecordSave *g_TodayRecordSaves[];
extern SaveDate g_CurrentDate;
extern u32 SaveSystem_AddDaysToDate(u8 y, u8 m, u8 d, s32 add_days);
extern ProfileHeaderSave *g_ProfileHeaderSaves[4];
extern DrawingQuizStateSave *g_DrawingQuizStateSave;
extern int DrawingQuizStateSave_Write(DrawingQuizStateSave *w);
extern void *g_SudokuSuspendSave;
extern SaveObjA *g_SudokuRecordSave;
extern void *g_DlSudokuSaveData;
extern u8 *g_SudokuDlSaveThreadStack;
extern u8 g_SudokuDlSaveThread[];
extern void OS_JoinThread(void *th);
extern void OS_CreateThread(void *th, void (*fn)(void *), void *arg, void *stackTop, u32 stackSize, u32 prio);
void SaveSystem_DownloadSudokuWorkerThread(void *arg);
extern u8 DlSudokuSave_HasHardPuzzle(void *p);
extern s32 DlSudokuSave_CountValidPuzzles(void *p);
extern void DlSudokuSave_Clear(void *p);
extern s32 DlSudokuSave_Load(void *p);
extern void DlSudokuSave_Destroy(void *p);
extern void *DlSudokuSave_Construct(void *p);
extern void SudokuSuspendSave_Clear(void *p);
extern s32 SudokuSuspendSave_Load(void *p, s32 slot);
extern int SudokuSuspendSave_Destroy(void *p);
extern void *SudokuSuspendSave_Create(void *p);
extern void SudokuRecordSave_Clear(void *p);
extern s32 SudokuRecordSave_Load(void *p, s32 slot);
extern int SudokuRecordSave_Destroy(void *p);
extern void *SudokuRecordSave_Create(void *p);
extern void *AppHeap_AllocEx2(u32 sz, s32 align);
extern s32 DlSudokuSave_WriteAll(DlSudokuPuzzleSet *, s32);
extern void SudokuRecordSave_ResetDownloadedEntries(W *, DlSudokuPuzzleSet *);
extern s32 SudokuRecordSave_Write(W *, s32);
extern s32 SudokuSuspendSave_Write(W *, s32);

/* --- save_load_slot_history.c --- */
void SaveSystem_LoadCurrentSlotHistory(s32 idx) {
    s32 n = g_ProfileMetaSaves[idx]->buf->dayRecordCount;
    DayRecordBlock *buf = AppHeap_AllocArray(0x3000);
    s32 i;
    DayRecordBlock *a, *b;
    u32 base = (idx << 15) + 0x1b00;
    MI_CpuFill8(g_SlotDayRecordHistory, 0, 0x3000);
    SaveSystem_ReadRaw(base, g_SlotDayRecordHistory, n << 5);
    SaveSystem_ReadRaw(base + 0x20000, buf, n << 5);
    b = buf; a = g_SlotDayRecordHistory;
    for (i = 0; i < n; i++) {
        if (SaveSystem_VerifyChecksum(a, 0x20, a->crc) == 0) {
            if (SaveSystem_VerifyChecksum(b, 0x20, b->crc) != 0) MI_CpuCopy8(b, a, 0x20);
            else MI_CpuFill8(a, 0, 0x20);
        }
        a++; b++;
    }
    AppHeap_FreeArray(buf);
    MI_CpuFill8(g_TodayRecordSaves[idx]->buf, 0, 0x20);
    for (i = 0; i < n; i++) {
        if (g_CurrentDate.year == g_SlotDayRecordHistory[i].year && g_CurrentDate.month == g_SlotDayRecordHistory[i].month && g_CurrentDate.day == g_SlotDayRecordHistory[i].day) {
            MI_CpuCopy8(&g_SlotDayRecordHistory[i], g_TodayRecordSaves[idx]->buf, 0x20);
            break;
        }
    }
    g_TodayRecordHistoryIdx = i;
    if (i == n) {
        g_ProfileDaysPlayed[idx] = g_ProfileMetaSaves[idx]->buf->dayRecordCount + 1;
        MI_CpuFill8(g_TodayRecordSaves[idx]->buf, 0, 0x20);
    } else {
        g_ProfileDaysPlayed[idx] = g_ProfileMetaSaves[idx]->buf->dayRecordCount;
    }
}

/* --- save_history_and_flags.c --- */
void SaveSystem_LoadSlotHistory(s32 slot, u8 *dst) {
    u16 count = *(u16 *)((u8 *)g_ProfileMetaSaves[slot]->buf + 4);
    u8 *bak = (u8 *)AppHeap_AllocArray(0x3000);
    u32 addr = (u32)(slot << 15) + 0x1b00;
    s32 i;
    u8 *p_bak;
    MI_CpuFill8(dst, 0, 0x3000);
    SaveSystem_ReadRaw(addr, dst, count * 0x20);
    SaveSystem_ReadRaw(addr + 0x20000, bak, count * 0x20);
    p_bak = bak;
    for (i = 0; i < count; i++, dst += 0x20, p_bak += 0x20) {
        if (SaveSystem_VerifyChecksum(dst, 0x20, *(u16 *)(dst + 0x1e)) == 0) {
            if (SaveSystem_VerifyChecksum(p_bak, 0x20, *(u16 *)(p_bak + 0x1e)) != 0) {
                MI_CpuCopy8(p_bak, dst, 0x20);
            } else {
                MI_CpuFill8(dst, 0, 0x20);
            }
        }
    }
    AppHeap_FreeArray(bak);
}

s32 SaveSystem_IsFirstTimePlayingGame(s32 slot, s32 bit) {
    u16 mask = *(u16 *)((u8 *)g_ProfileMetaSaves[slot]->buf + 6);
    if (((1 << bit) & mask) != 0) {
        return 0;
    }
    return 1;
}

s32 SaveSystem_HasPlayedGameToday(s32 slot, s32 idx) {
    u16 *arr = (u16 *)g_TodayRecordSaves[slot]->buf;
    return arr[idx] != 0;
}

s32 SaveSystem_CheckInterviewEvent(s32 slot) {
    s32 ret = 0;
    u8 *buf = (u8 *)g_ProfileMetaSaves[slot]->buf;
    u8 flag = buf[0x1b];
    u16 days = *(u16 *)(buf + 0x12);
    if (flag == 0) {
        if (days != 0 && (days & 1) == 0) {
            ret = 3;
        }
    } else {
        u32 cur_date = (g_CurrentDate.year << 16) | (g_CurrentDate.month << 8) | g_CurrentDate.day;
        u32 target;
        u8 y = buf[0x1c];
        u8 m = buf[0x1d];
        u8 d = buf[0x1e];
        switch (buf[0x1f]) {
        case 0:
        case 5:
        case 6:
            target = SaveSystem_AddDaysToDate(y, m, d, 5);
            break;
        case 1:
            target = SaveSystem_AddDaysToDate(y, m, d, 4);
            break;
        case 2:
        case 3:
        case 4:
            target = SaveSystem_AddDaysToDate(y, m, d, 3);
            break;
        }
        if (target <= cur_date) {
            ret = 3;
        }
    }
    return ret;
}

/* --- save_check_drawing_quiz.c --- */
s32 SaveSystem_CheckDrawingQuizEvent(s32 slot) {
    s32 today = SaveSystem_DateToDayNumber(0);
    u8 active[4];
    s32 i;
    s32 cnt;
    s32 ret;
    DrawingQuizGlobalState *s88;
    ProfileMetaBlock *cur;

    for (i = 0; i < 4; i++) {
        active[i] = 0;
        if (g_ProfileHeaderSaves[i]->buf->isUsed != 0) {
            ProfileHeaderBlock *p = g_ProfileHeaderSaves[i]->buf;
            ProfileMetaBlock *e = g_ProfileMetaSaves[i]->buf;
            u32 d2 = (e->lastLoginYear << 16) | (e->lastLoginMonth << 8) | e->lastLoginDay;
            u32 d1 = (p->createdYear << 16) | (p->createdMonth << 8) | p->createdDay;
            if (d2 < d1) {
                d2 = d1;
            }
            {
                s32 day = (d2 == 0) ? -10 : SaveSystem_DateToDayNumber(d2);
                if (day <= today && (today - day) <= 5) {
                    active[i] = 1;
                }
            }
        }
    }

    s88 = g_DrawingQuizStateSave->buf;
    cur = g_ProfileMetaSaves[slot]->buf;
    if (active[slot] == 0) {
        if (cur->drawQuizPhase == 1 && cur->drawQuizTheme != s88->themeIdx) {
            cur->drawQuizPhase = 0;
        }
        active[slot] = 1;
    }

    if (s88->phase == 0) {
        s32 all = 1;
        s32 j;
        for (j = 0; j < 4; j++) {
            if (active[j] != 0 && g_ProfileMetaSaves[j]->buf->drawQuizPhase == 0) {
                all = 0;
            }
        }
        if (all != 0) {
            s88->phase = 1;
            DrawingQuizStateSave_Write(g_DrawingQuizStateSave);
        }
    } else if (s88->phase == 1) {
        s32 all = 1;
        s32 j;
        for (j = 0; j < 4; j++) {
            if (active[j] != 0 && g_ProfileMetaSaves[j]->buf->drawQuizPhase == 1) {
                all = 0;
            }
        }
        if (all != 0) {
            s88->phase = 0;
            s88->themeIdx = (s88->themeIdx + 1) % 27;
            DrawingQuizStateSave_Write(g_DrawingQuizStateSave);
            for (j = 0; j < 4; j++) {
                g_ProfileMetaSaves[j]->buf->drawQuizPhase = 0;
            }
        }
    }

    cnt = 0;
    for (i = 0; i < 4; i++) {
        if (g_ProfileHeaderSaves[i]->buf->isUsed != 0) {
            if (s88->themeIdx == g_ProfileMetaSaves[i]->buf->drawQuizTheme) {
                cnt++;
            }
        }
    }

    ret = 0;
    if (s88->phase == 0 && cur->drawQuizPhase == 0) {
        u32 d = (cur->drawQuizYear << 16) | (cur->drawQuizMonth << 8) | cur->drawQuizDay;
        s32 day = (d == 0) ? -10 : SaveSystem_DateToDayNumber(d);
        if (day + 1 <= today) {
            if (cnt > 0 || (cur->stampDays & 1)) {
                g_DrawingQuizTopicIdx = s88->themeIdx;
                ret = 1;
                cur->drawQuizPhase = 1;
            }
        }
    } else if (s88->phase == 1 && cur->drawQuizPhase == 1) {
        if (cur->drawQuizTheme == s88->themeIdx && cnt >= 2) {
            g_DrawingQuizTopicIdx = s88->themeIdx;
            ret = 2;
        }
        cur->drawQuizPhase = 0;
    }

    for (i = 0; i < 4; i++) {
        SaveSystem_FlushSlotMeta(i);
    }
    return ret;
}


