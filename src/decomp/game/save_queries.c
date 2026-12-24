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

extern ProfileMetaSave * volatile g_ProfileMetaSaves[];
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

extern s32 SaveSystem_CheckDrawingQuizEvent(s32 slot);
extern s32 SaveSystem_CheckInterviewEvent(s32 slot);

/* --- save_date_queries.c --- */
int SaveSystem_CheckDailyEvent(int slot) {
#ifdef AVOID_UB
    int ret = 0;
#else
    int ret;
#endif
    ProfileMetaBlock *p = g_ProfileMetaSaves[slot]->buf;
    if ((((u32)p->lastLoginYear << 16) | ((u32)p->lastLoginMonth << 8) | p->lastLoginDay) != 0) {
        if (p->stampDays & 1) {
            ret = SaveSystem_CheckDrawingQuizEvent(slot);
            if (ret == 0) {
                ret = SaveSystem_CheckInterviewEvent(slot);
            }
        } else {
            ret = SaveSystem_CheckInterviewEvent(slot);
            if (ret == 0) {
                ret = SaveSystem_CheckDrawingQuizEvent(slot);
            }
        }
    }
    g_ProfileMetaSaves[slot]->buf->lastLoginYear = (u8)g_CurrentDate.year;
    g_ProfileMetaSaves[slot]->buf->lastLoginMonth = (u8)g_CurrentDate.month;
    g_ProfileMetaSaves[slot]->buf->lastLoginDay = (u8)g_CurrentDate.day;
    SaveSystem_FlushSlotMeta(slot);
    return ret;
}

u32 SaveSystem_GetLatestPlayedDate(int idx) {
    int n = g_ProfileMetaSaves[g_ActiveSaveSlot]->buf->dayRecordCount;
    u32 maxDate = 0;
    u32 today = (g_CurrentDate.year << 16) | (g_CurrentDate.month << 8) | g_CurrentDate.day;
    DayRecordBlock *p = g_SlotDayRecordHistory;
    int i;
    for (i = 0; i < n; i++, p++) {
        if (p->scores[idx] != 0 || idx < 0) {
            u32 d = ((u32)p->year << 16) | ((u32)p->month << 8) | p->day;
            if (maxDate < d && d <= today) {
                maxDate = d;
            }
        }
    }
    return maxDate;
}

u32 SaveSystem_GetEarliestPlayedDate(int idx) {
    int n = g_ProfileMetaSaves[g_ActiveSaveSlot]->buf->dayRecordCount;
    u32 minDate = 0x00ffffff;
    DayRecordBlock *p = g_SlotDayRecordHistory;
    int i;
    for (i = 0; i < n; i++, p++) {
        if (p->scores[idx] != 0 || idx < 0) {
            u32 d = ((u32)p->year << 16) | ((u32)p->month << 8) | p->day;
            if (minDate > d && d >= 0x00000101) {
                minDate = d;
            }
        }
    }
    return minDate;
}

int SaveSystem_GetDaysSinceDate(int idx) {
    int a = SaveSystem_DateToDayNumber(0);
    int b = SaveSystem_DateToDayNumber(idx);
    return a - b;
}

int SaveSystem_GetLatestGameScore(int idx) {
    int n = g_ProfileMetaSaves[g_ActiveSaveSlot]->buf->dayRecordCount;
    u32 today = (g_CurrentDate.year << 16) | (g_CurrentDate.month << 8) | g_CurrentDate.day;
    u32 bestDate = 0;
    int bestVal = -1;
    DayRecordBlock *p = g_SlotDayRecordHistory;
    int i;
    for (i = 0; i < n; i++, p++) {
        u16 val = p->scores[idx];
        if (val != 0 || idx < 0) {
            u32 d = ((u32)p->year << 16) | ((u32)p->month << 8) | p->day;
            if (bestDate < d && d <= today) {
                bestDate = d;
                bestVal = val - 1;
            }
        }
    }
    return bestVal;
}

int SaveSystem_HasFutureDateRecord(void) {
    int n = g_ProfileMetaSaves[g_ActiveSaveSlot]->buf->dayRecordCount;
    u32 today = (g_CurrentDate.year << 16) | (g_CurrentDate.month << 8) | g_CurrentDate.day;
    int ret = 0;
    DayRecordBlock *p = g_SlotDayRecordHistory;
    int i;
    for (i = 0; i < n; i++, p++) {
        u32 d = ((u32)p->year << 16) | ((u32)p->month << 8) | p->day;
        if (d > today) {
            ret = 1;
            break;
        }
    }
    return ret;
}

int SaveSystem_CountPlayedDaysForGame(int idx) {
    int n = g_ProfileDaysPlayed[g_ActiveSaveSlot];
    int count = 0;
    DayRecordBlock *p = g_SlotDayRecordHistory;
    int i;
    for (i = 0; i < n; i++) {
        if (p[i].scores[idx] != 0) {
            count++;
        }
    }
    return count;
}

void SaveSystem_CheckCardAlive(void) {
    void *buf = AppHeap_AllocObj(0x10);
    int res;
    CARD_LockBackup(g_CardBackupLockId);
    res = CARDi_ReadBackup(0, buf, 4, 0, 0, 0);
    CARD_UnlockBackup(g_CardBackupLockId);
    if (res == 0) {
        SaveSystem_ShowFatalError(1);
    }
    AppHeap_FreeObj(buf);
}

/* --- save_fatal_error.c --- */
typedef struct TextMgr TextMgr;

extern TextMgr *TextMgr_Create(TextMgr *m, s32 a1, s32 a2, s32 a3, void *b1, void *b2, s32 b3, s32 c1, s32 c2, const char *path);
extern const char data_020c9178[];

void SaveSystem_ShowFatalError(s32 mode) {
    u16 color;
    TextMgr *mgr;

    Gfx_ResetDisplayMode(3);
    OS_DisableIrqMask(2);
    GX_HBlankIntr(0);

    color = 0x7fff;
    GX_LoadBGPltt(&color, 0, 2);
    GXS_LoadBGPltt(&color, 0, 2);

    mgr = (TextMgr *)AppHeap_AllocObj(0xf8);
    if (mgr != 0) {
        void *p1 = G2S_GetBG1CharPtr();
        void *p2 = G2S_GetBG1ScrPtr();
        mgr = TextMgr_Create(mgr, 0, 0, 0, p1, p2, 8, 2, 1, data_020c9178);
    }

    TextMgr_LoadPalette(0, 8, 1, 8, 1);
    TextMgr_ClearWindow(mgr, 0, 1);

    if (mode == 0) {
        TextMgr_DrawMessageById(mgr, 0, 0, 0xb4, 0x19, 0, 1, 1, 0x60, 0x80);
    } else {
        TextMgr_DrawMessageById(mgr, 0, 0xee, 0xb4, 0x19, 0, 1, 1, 0x60, 0x80);
    }

    REG_BLDCNT_SUB = 0;
    GXx_SetMasterBrightness_(&REG_MASTER_BRIGHT_SUB, 0);
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x200;

    NNS_SndStopSoundAll();
    OS_Terminate();
    OS_Terminate();

    if (mgr != 0) {
        TextMgr_Destroy(mgr);
        AppHeap_FreeObj(mgr);
    }
}

/* --- save_sudoku_and_today_mgr.c --- */
static inline void del_2cfb0(void *p) {
    if (p != 0) {
        DlSudokuSave_Destroy(p);
        AppHeap_FreeObj(p);
    }
}
static inline void del_2d584(SaveObjA *p) {
    if (p != 0) {
        SudokuRecordSave_Destroy(p);
        AppHeap_FreeObj(p);
    }
}
static inline void del_2d238(void *p) {
    if (p != 0) {
        SudokuSuspendSave_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

void SaveSystem_LoadSlotTodayRecord(s32 slot) {
    DayRecordBlock *buf0;
    DayRecordBlock *buf1;
    DayRecordBlock *p0;
    DayRecordBlock *p1;
    u32 addr;
    s32 count;
    s32 i;
    if (slot == g_ActiveSaveSlot) {
        return;
    }
    buf0 = (DayRecordBlock *)AppHeap_AllocArray(0x3000);
    buf1 = (DayRecordBlock *)AppHeap_AllocArray(0x3000);
    count = g_ProfileMetaSaves[slot]->buf->dayRecordCount;
    addr = 0x1b00u + (u32)(slot << 15);
    SaveSystem_ReadRaw(addr, buf0, (u32)(count << 5));
    SaveSystem_ReadRaw(addr + 0x20000u, buf1, (u32)(count << 5));
    p0 = buf0;
    p1 = buf1;
    for (i = 0; i < count; i++, p0++, p1++) {
        if (SaveSystem_VerifyChecksum(p0, 0x20, p0->crc) == 0) {
            if (SaveSystem_VerifyChecksum(p1, 0x20, p1->crc) != 0) {
                MI_CpuCopy8(p1, p0, 0x20);
            } else {
                MI_CpuFill8(p0, 0, 0x20);
            }
        }
    }
    MI_CpuFill8(g_TodayRecordSaves[slot]->buf, 0, 0x20);
    p0 = buf0;
    for (i = 0; i < count; i++, p0++) {
        if (g_CurrentDate.year == p0->year &&
            g_CurrentDate.month == p0->month &&
            g_CurrentDate.day == p0->day) {
            MI_CpuCopy8(p0, g_TodayRecordSaves[slot]->buf, 0x20);
            break;
        }
    }
    AppHeap_FreeArray(buf0);
    AppHeap_FreeArray(buf1);
}

void SaveSystem_LoadSudokuData(s32 slot) {
    void *p;
    SaveObjA *pa;
    if (g_DlSudokuSaveData != 0) {
        del_2cfb0(g_DlSudokuSaveData);
    }
    p = AppHeap_AllocEx2(0x600, -4);
    if (p != 0) {
        p = DlSudokuSave_Construct(p);
    }
    g_DlSudokuSaveData = p;
    if (DlSudokuSave_Load(p) != 0) {
        DlSudokuSave_Clear(g_DlSudokuSaveData);
    }

    if (g_SudokuRecordSave != 0) {
        del_2d584(g_SudokuRecordSave);
    }
    pa = (SaveObjA *)AppHeap_AllocEx2(4, -4);
    if (pa != 0) {
        pa = SudokuRecordSave_Create(pa);
    }
    g_SudokuRecordSave = pa;
    if (SudokuRecordSave_Load(pa, slot) != 0) {
        SudokuRecordSave_Clear(g_SudokuRecordSave);
        g_SudokuRecordSave->buf->field_02 = DlSudokuSave_HasHardPuzzle(g_DlSudokuSaveData);
    }

    if (g_SudokuSuspendSave != 0) {
        del_2d238(g_SudokuSuspendSave);
    }
    p = AppHeap_AllocEx2(4, -4);
    if (p != 0) {
        p = SudokuSuspendSave_Create(p);
    }
    g_SudokuSuspendSave = p;
    if (SudokuSuspendSave_Load(p, slot) != 0) {
        SudokuSuspendSave_Clear(g_SudokuSuspendSave);
    }
}

void SaveSystem_UnloadSudokuData(void) {
    del_2d584(g_SudokuRecordSave);
    del_2d238(g_SudokuSuspendSave);
    del_2cfb0(g_DlSudokuSaveData);
    g_SudokuRecordSave = 0;
    g_SudokuSuspendSave = 0;
    g_DlSudokuSaveData = 0;
}

s32 SaveSystem_GetSudokuCompletionPercent(s32 slot) {
    s32 total = 120;
    void *p = AppHeap_AllocObj(0x600);
    SaveObjA obj;
    if (p != 0) {
        p = DlSudokuSave_Construct(p);
    }
    if (DlSudokuSave_Load(p) == 0) {
        total += DlSudokuSave_CountValidPuzzles(p);
    }
    del_2cfb0(p);
    SudokuRecordSave_Create(&obj);
    if (SudokuRecordSave_Load(&obj, slot) == 0) {
        s32 cnt = obj.buf->count;
        s32 pct;
        if (cnt <= 0) {
            SudokuRecordSave_Destroy(&obj);
            return 0;
        }
        if (cnt >= total) {
            SudokuRecordSave_Destroy(&obj);
            return 100;
        }
        pct = (cnt * 100) / total;
        if (pct < 1) {
            SudokuRecordSave_Destroy(&obj);
            return 1;
        }
        if (pct > 99) {
            SudokuRecordSave_Destroy(&obj);
            return 99;
        }
        SudokuRecordSave_Destroy(&obj);
        return pct;
    }
    SudokuRecordSave_Destroy(&obj);
    return 0;
}

void SaveSystem_StartDownloadSudokuSave(s32 a0) {
    g_DlSudokuSaveSrc = a0;
    g_SudokuDlSaveThreadStack = (u8 *)AppHeap_AllocArray(0x1000);
    g_DlSudokuSaveBusy = 1;
    OS_CreateThread(g_SudokuDlSaveThread, SaveSystem_DownloadSudokuWorkerThread, 0, g_SudokuDlSaveThreadStack + 0x1000, 0x1000, 0x18);
    OS_WakeupThreadDirect(g_SudokuDlSaveThread);
}

u8 SaveSystem_IsAsyncSaveBusy(void) {
    return g_DlSudokuSaveBusy;
}

s32 SaveSystem_FinishDownloadSudokuSave(void) {
    if (OS_IsThreadTerminated(g_SudokuDlSaveThread) == 0) {
        OS_JoinThread(g_SudokuDlSaveThread);
    }
    AppHeap_FreeArray(g_SudokuDlSaveThreadStack);
    return g_DlSudokuSaveResult;
}

/* --- save_dl_sudoku_worker.c --- */
void SaveSystem_DownloadSudokuWorkerThread(void *arg) {
    DlSudokuPuzzleSet set; W a; W b;
    s32 src = g_DlSudokuSaveSrc;
    s32 r, i;
    (void)arg;
    DlSudokuSave_Construct(&set);
    r = DlSudokuSave_WriteAll(&set, src);
    if (r != 3) { g_DlSudokuSaveResult = r; g_DlSudokuSaveBusy = 0; DlSudokuSave_Destroy(&set); return; }
    SudokuRecordSave_Create(&a);
    SudokuSuspendSave_Create(&b);
    for (i = 0; i < 4; i++) {
        if (SudokuRecordSave_Load(&a, i) != 0) {
            SudokuRecordSave_Clear(&a);
            a.p[2] = DlSudokuSave_HasHardPuzzle(&set);
        }
        SudokuRecordSave_ResetDownloadedEntries(&a, &set);
        r = SudokuRecordSave_Write(&a, i);
        if (r != 3) { g_DlSudokuSaveResult = r; g_DlSudokuSaveBusy = 0; SudokuSuspendSave_Destroy(&b); SudokuRecordSave_Destroy(&a); DlSudokuSave_Destroy(&set); return; }
        if (SudokuSuspendSave_Load(&b, i) != 0) SudokuSuspendSave_Clear(&b);
        {
            u32 v = *(u16 *)(b.p + 6);
            if (v >= 0x78 && v != 0xffff) {
                SudokuSuspendSave_Clear(&b);
                r = SudokuSuspendSave_Write(&b, i);
                if (r != 3) { g_DlSudokuSaveResult = r; g_DlSudokuSaveBusy = 0; SudokuSuspendSave_Destroy(&b); SudokuRecordSave_Destroy(&a); DlSudokuSave_Destroy(&set); return; }
            }
        }
    }
    g_DlSudokuSaveResult = 3; g_DlSudokuSaveBusy = 0;
    SudokuSuspendSave_Destroy(&b); SudokuRecordSave_Destroy(&a); DlSudokuSave_Destroy(&set);
}
