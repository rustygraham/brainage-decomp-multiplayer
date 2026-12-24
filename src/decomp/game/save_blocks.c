#include "game/engine.h"
#include "portable_types.h"
#include "sdk/nitro.h"
#include "game/save_system.h"
#include "game/game_ids.h"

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
    u32 baseYear;
    u32 baseMonth;
    u32 pad08[6];
    u32 curYear;
    u32 curMonth;
} CalObj;

typedef struct {
    char b[16];
} Magic16;

typedef struct {
    u8 *buf;
} SaveObj;

typedef struct {
    u8 data[0x1a];
    u8 flag_1a;
    u8 pad[0x15];
} SlotInfo30;

extern const u8 data_020c6428[];
extern const s8 data_020c9198[];
extern const s8 data_020c91b8[];
extern u32 g_SudokuSuspendSave;
extern u32 g_SudokuRecordSave;
extern DrawingQuizStateSave *g_DrawingQuizStateSave;
extern u32 g_DlSudokuSaveData;
extern u32 g_SaveCorruptNoticeFlag;
extern RankingsSave *g_RankingsSave;
extern u32 g_ProfileCreatePendingFlag;
extern SaveDate g_CurrentDate;
extern DayRecordSave *g_TodayRecordSaves[];
extern ProfileMetaSave * volatile g_ProfileMetaSaves[];
extern ProfileHeaderSave *g_ProfileHeaderSaves[];
extern SignatureSave *g_SignatureSaves[];
extern void CARD_IdentifyBackup(u32 val);
extern u32 SaveSystem_GetEarliestPlayedDate(int idx);
ProfileMetaSave *ProfileMetaSave_Create(ProfileMetaSave *obj);
DrawingQuizStateSave *DrawingQuizStateSave_Create(DrawingQuizStateSave *obj);
RankingsSave *RankingsSave_Create(RankingsSave *obj);
DayRecordSave *DayRecordSave_Create(DayRecordSave *obj);
int StampSave_Load(SignatureSave *m, int slot);
SaveDataBuf *StampSave_Destroy(SaveDataBuf *w);
SaveDataBuf *StampSave_Create(SaveDataBuf *w);
int SignatureSave_Load(SignatureSave *m, int slot);
SaveDataBuf *SignatureSave_Create(SaveDataBuf *w);
int ProfileHeaderSave_Load(ProfileHeaderSave *m, int slot);
SaveDataBuf *ProfileHeaderSave_Create(SaveDataBuf *w);
int SaveHeader_Write(SaveHeaderSave *m);
int SaveHeader_Load(SaveHeaderSave *m);
SaveDataBuf *SaveHeader_Destroy(SaveDataBuf *w);
SaveDataBuf *SaveHeader_Create(SaveDataBuf *w);
void SaveSystem_VerifyClearRamCheck(int slot);
extern int Calendar_SetMonth(CalObj *cal, int year, int month, int day);
extern void Image_ScaleTiled4bpp(void *src, int sw, int sh, void *dst, int dw, int dh);
extern void FileLoader_ReadToBuffer(const s8 *input, void *destination, u32 count, int a3);
extern int Math_WrapInt(int value, int low, int high);
extern int Math_SignInt(int value);
extern int Math_AbsInt(int value);
extern SlotInfo30 g_ProfileMetaCache[];
extern const Magic16 data_020c63a0;
extern const Magic16 data_020c63b0;
extern int ProfileMetaSave_Write(ProfileMetaSave *mgr, int slot);
extern void ProfileMetaSave_Clear(ProfileMetaSave *p);
s32 ProfileMetaSave_Load(ProfileMetaSave *obj, s32 slot);
s32 DrawingQuizStateSave_Load(DrawingQuizStateSave *obj);
void DrawingQuizStateSave_Clear(DrawingQuizStateSave *obj);
s32 RankingsSave_Load(RankingsSave *obj);
void SaveSystem_WriteClearRamCheck(int slot);
extern u16 g_LastSavedGameId;
extern DayRecordBlock g_SlotDayRecordHistory[];
extern void SudokuRecordSave_InitBuf(void *buf);
void RankingsSave_GetTopThree(RankingsBlock *buf, s32 game, u16 *out_slots, u16 *out_scores);
s32 RankingsSave_Write(RankingsSave *obj);
s32 DayRecordSave_Write(DayRecordSave *obj, s32 slot, u16 idx);
extern const char data_020c6390[];
extern const MonthDaysTable data_020c63c0;
extern const MonthDaysTable data_020c63f0;
int SaveHeader_VerifyMagic(SaveHeaderSave *m);
extern u16 g_SaveMetaField0cCache;

/* --- save_profile_and_date_math.c --- */
int SaveSystem_RenderSignatureThumbnail(int slot, void *dst) {
    int ret = 0;
    u8 *buf1;
    u8 *buf2;
    int i;

    if (slot >= 4 || g_SaveBackupReady == 0) {
        return 0;
    }
    if (g_ProfileSlotExists[slot] != 0) {
        buf1 = (u8 *)AppHeap_AllocArray(0x6000);
        buf2 = (u8 *)AppHeap_AllocArray(0x6000);
        MI_DmaFill32(GXi_DmaId, buf2, 0, 0x6000);
        Image_Decompress1bppTo4bpp(g_SignatureSaves[slot]->buf, buf1, 0x6000);
        for (i = 0; i < 0x16; i++) {
            MI_CpuCopy8(buf1 + 0x5a0 + i * 0x400, buf2 + i * 0x400, 0x100);
        }
        Image_ScaleTiled4bpp(buf2, 0x100, 0xc0, dst, 0xa0, 0x78);
        AppHeap_FreeArray(buf1);
        AppHeap_FreeArray(buf2);
        ret = 1;
    }
    return ret;
}

int SaveSystem_GetPlayerAge(int slot) {
    ProfileHeaderBlock *info = g_ProfileHeaderSaves[slot]->buf;
    int age = (g_CurrentDate.year + 2000) - info->birthYear;
    if (info->birthMonth > (int)g_CurrentDate.month) {
        age--;
    }
    return age;
}

int SaveSystem_DateToDayNumber(u32 packed) {
    MonthDaysTable md = data_020c63f0;
    int year, month, day;
    int ydays, mdays, i;

    if (packed == 0) {
        year = g_CurrentDate.year;
        month = g_CurrentDate.month;
        day = g_CurrentDate.day;
    } else {
        year = (packed >> 16) & 0xff;
        month = (packed >> 8) & 0xff;
        day = packed & 0xff;
    }

    ydays = year * 365 + (year / 4 + 1);
    if (year % 4 == 0) {
        ydays--;
    }

    mdays = 0;
    for (i = 0; i < month - 1; i++) {
        mdays += md.days[i];
    }
    if (year % 4 == 0 && month > 2) {
        mdays++;
    }
    ydays += mdays;
    return ydays + (day - 1);
}

u32 SaveSystem_AddDaysToDate(int year, int month, int day, int delta) {
    MonthDaysTable md = data_020c63c0;
    if (delta >= 0) {
        int dim = md.days[month - 1];
        if (year % 4 == 0 && month == 2) {
            dim++;
        }
        day += delta;
        for (;;) {
            if (day <= dim) {
                break;
            }
            day -= dim;
            month++;
            if (month > 12) {
                year++;
                month = 1;
            }
            dim = md.days[month - 1];
            if (year % 4 == 0 && month == 2) {
                dim++;
            }
        }
    } else {
        for (;;) {
            day += delta;
            if (day > 0) {
                break;
            }
            month--;
            delta = day;
            if (month < 1) {
                if (year == 0) {
                    month = 1;
                    day = 1;
                    break;
                }
                year--;
                month = 12;
            }
            day = md.days[month - 1];
            if (year % 4 == 0 && month == 2) {
                day++;
            }
        }
    }
    return ((u32)year << 16) | ((u32)month << 8) | (u32)day;
}

void SaveSystem_UnlockTip(int slot, int bit) {
    ProfileMetaBlock *p = g_ProfileMetaSaves[slot]->buf;
    u32 mask = 1U << bit;
    if (p->unlockedTipsMask & mask) {
        return;
    }
    p->unlockedTipsMask |= mask;
    SaveSystem_FlushSlotMeta(slot);
}

int SaveSystem_IsTipUnlocked(int slot, int bit) {
    u32 flags = g_ProfileMetaSaves[slot]->buf->unlockedTipsMask;
    return (flags & (1 << bit)) ? 1 : 0;
}

SaveDataBuf *SaveHeader_Create(SaveDataBuf *w) {
    w->buf = (u8 *)AppHeap_AllocObj(0x10);
    return w;
}

SaveDataBuf *SaveHeader_Destroy(SaveDataBuf *w) {
    AppHeap_FreeObj(w->buf);
    return w;
}

int SaveHeader_Load(SaveHeaderSave *m) {
    int ret = 0xd;
    u32 addr;
    int fails;
    int i;

    if (g_SaveBackupReady == 0) {
        return 0xc;
    }

    CARD_LockBackup(g_CardBackupLockId);
    addr = 0;
    fails = 0;
    for (i = 0; i < 8; i++) {
        if (CARDi_ReadBackup(addr, m->buf, 0x10, 0, 0, 0) != 0) {
            if (SaveHeader_VerifyMagic(m) != 0) {
                ret = 0;
            }
        } else {
            fails++;
        }
        addr += 0x8000;
    }
    if (fails >= 8) {
        ret = 0xc;
    } else if (fails != 0) {
        ret = 0xb;
    }
    if (ret == 0xd) {
        g_SaveCorruptNoticeFlag = 1;
    }
    CARD_UnlockBackup(g_CardBackupLockId);
    return ret;
}

int SaveHeader_Write(SaveHeaderSave *m) {
    int ret = 3;
    int i;
    int fails;
    u32 addr;

    if (g_SaveBackupReady == 0) {
        return 0xc;
    }

    CARD_LockBackup(g_CardBackupLockId);
    for (i = 0; i < 0xe; i++) {
        m->buf->magic[i] = data_020c6390[i];
    }
    m->buf->version = 0x6d;
    g_SaveCorruptNoticeFlag = 1;

    fails = 0;
    addr = 0;
    for (i = 0; i < 8; i++) {
        if (CARDi_WriteBackup(addr, m->buf, 0x10, 0, 0, 0) == 0) {
            fails++;
        }
        addr += 0x8000;
    }
    if (fails >= 8) {
        ret = 0xb;
    }
    CARD_UnlockBackup(g_CardBackupLockId);
    return ret;
}

int SaveHeader_VerifyMagic(SaveHeaderSave *m) {
    int i;
    char *dst = m->buf->magic;
    const char *src = data_020c6390;
    for (i = 0; i < 0xe; i++) {
        if (*src != *dst) {
            return 0;
        }
        dst++;
        src++;
    }
    return m->buf->version == 0x6d;
}

SaveDataBuf *ProfileHeaderSave_Create(SaveDataBuf *w) {
    w->buf = (u8 *)AppHeap_AllocObj(0x10);
    return w;
}

int ProfileHeaderSave_Load(ProfileHeaderSave *m, int slot) {
    int ret = 0;
    int valid;
    u32 addr;
    int ok;
    int i;

    if (g_SaveBackupReady == 0) {
        return 0xc;
    }
    if (slot >= 4) {
        return 9;
    }

    valid = 0;
    addr = (slot << 15) + 0x100;
    ok = 1;
    CARD_LockBackup(g_CardBackupLockId);

    for (i = 0; i < 2; i++) {
        if (CARDi_ReadBackup(addr, m->buf, 0x10, 0, 0, 0) != 0) {
            if (SaveSystem_VerifyChecksum(m->buf, 0x10, m->buf->crc) != 0) {
                valid = 1;
                break;
            }
        } else {
            ok = 0;
            break;
        }
        addr += 0x20000;
    }

    CARD_UnlockBackup(g_CardBackupLockId);
    if (ok == 0) {
        SaveSystem_ShowFatalError(0);
    }
    if (valid == 0) {
        ret = 1;
    }
    return ret;
}

int ProfileHeaderSave_Write(SaveDataBuf *w, int slot) {
    u32 addr;
    int r1, r2;

    if (g_SaveBackupReady == 0) {
        return 0xc;
    }
    if (slot >= 4) {
        return 9;
    }

    SaveSystem_CheckCardAlive();
    addr = ((u32)slot << 15) + 0x100;
    *(u16 *)(w->buf + 0xe) = SaveSystem_CalcChecksum(w->buf, 0x10);

    CARD_LockBackup(g_CardBackupLockId);
    r1 = CARDi_WriteBackup(addr, w->buf, 0x10, 0, 0, 0);
    r2 = CARDi_WriteBackup(addr + 0x20000, w->buf, 0x10, 0, 0, 0);
    CARD_UnlockBackup(g_CardBackupLockId);

    if (r1 == 0 && r2 == 0) {
        SaveSystem_ShowFatalError(1);
    }
    SaveSystem_FlushSlotMeta(slot);
    return 3;
}

SaveDataBuf *SignatureSave_Create(SaveDataBuf *w) {
    w->buf = (u8 *)AppHeap_AllocObj(0x700);
    return w;
}

SaveDataBuf *SignatureSave_Destroy(SaveDataBuf *w) {
    AppHeap_FreeObj(w->buf);
    return w;
}

int SignatureSave_Load(SignatureSave *m, int slot) {
    int ret = 0;
    int valid;
    u32 addr;
    int ok;
    int i;

    if (g_SaveBackupReady == 0) {
        return 0xc;
    }
    if (slot >= 4) {
        return 9;
    }

    valid = 0;
    addr = (slot << 15) + 0x600;
    ok = 1;
    CARD_LockBackup(g_CardBackupLockId);

    for (i = 0; i < 2; i++) {
        if (CARDi_ReadBackup(addr, m->buf, 0x700, 0, 0, 0) != 0) {
            if (SaveSystem_VerifyChecksum(m->buf, 0x700, m->buf->crc) != 0) {
                valid = 1;
                break;
            }
        } else {
            ok = 0;
            break;
        }
        addr += 0x20000;
    }

    CARD_UnlockBackup(g_CardBackupLockId);
    if (ok == 0) {
        SaveSystem_ShowFatalError(0);
    }
    if (valid == 0) {
        ret = 1;
    }
    return ret;
}

int SignatureSave_Write(SaveDataBuf *w, int slot) {
    u32 addr;
    int r1, r2;

    if (g_SaveBackupReady == 0) {
        return 0xc;
    }
    if (slot >= 4) {
        return 9;
    }

    SaveSystem_CheckCardAlive();
    addr = ((u32)slot << 15) + 0x600;
    *(u16 *)(w->buf + 0x6fe) = SaveSystem_CalcChecksum(w->buf, 0x700);

    CARD_LockBackup(g_CardBackupLockId);
    r1 = CARDi_WriteBackup(addr, w->buf, 0x700, 0, 0, 0);
    r2 = CARDi_WriteBackup(addr + 0x20000, w->buf, 0x700, 0, 0, 0);
    CARD_UnlockBackup(g_CardBackupLockId);

    if (r1 == 0 && r2 == 0) {
        SaveSystem_ShowFatalError(1);
    }
    return 3;
}

SaveDataBuf *StampSave_Create(SaveDataBuf *w) {
    w->buf = (u8 *)AppHeap_AllocObj(0x700);
    return w;
}

SaveDataBuf *StampSave_Destroy(SaveDataBuf *w) {
    AppHeap_FreeObj(w->buf);
    return w;
}

int StampSave_Load(SignatureSave *m, int slot) {
    int ret = 0;
    int valid;
    u32 addr;
    int ok;
    int i;

    if (g_SaveBackupReady == 0) {
        return 0xc;
    }
    if (slot >= 4) {
        return 9;
    }

    valid = 0;
    addr = (slot << 15) + 0xd00;
    ok = 1;
    CARD_LockBackup(g_CardBackupLockId);

    for (i = 0; i < 2; i++) {
        if (CARDi_ReadBackup(addr, m->buf, 0x700, 0, 0, 0) != 0) {
            if (SaveSystem_VerifyChecksum(m->buf, 0x700, m->buf->crc) != 0) {
                valid = 1;
                break;
            }
        } else {
            ok = 0;
            break;
        }
        addr += 0x20000;
    }

    CARD_UnlockBackup(g_CardBackupLockId);
    if (ok == 0) {
        SaveSystem_ShowFatalError(0);
    }
    if (valid == 0) {
        g_ProfileHeaderSaves[slot]->buf->hasCustomStamp = 0;
        ret = 1;
    }
    return ret;
}

int StampSave_Write(SaveDataBuf *w, int slot) {
    u32 addr;
    int r1, r2;

    if (g_SaveBackupReady == 0) {
        return 0xc;
    }
    if (slot >= 4) {
        return 9;
    }

    SaveSystem_CheckCardAlive();
    addr = ((u32)slot << 15) + 0xd00;
    *(u16 *)(w->buf + 0x6fe) = SaveSystem_CalcChecksum(w->buf, 0x700);

    CARD_LockBackup(g_CardBackupLockId);
    r1 = CARDi_WriteBackup(addr, w->buf, 0x700, 0, 0, 0);
    r2 = CARDi_WriteBackup(addr + 0x20000, w->buf, 0x700, 0, 0, 0);
    CARD_UnlockBackup(g_CardBackupLockId);

    if (r1 == 0 && r2 == 0) {
        SaveSystem_ShowFatalError(1);
    }
    return 3;
}

SaveDataBuf *InterviewSave_Create(SaveDataBuf *w) {
    w->buf = (u8 *)AppHeap_AllocObj(0x700);
    return w;
}

SaveDataBuf *InterviewSave_Destroy(SaveDataBuf *w) {
    AppHeap_FreeObj(w->buf);
    return w;
}

int InterviewSave_Load(SignatureSave *m, int slot) {
    int ret = 0;
    int valid;
    u32 addr;
    int ok;
    int i;

    if (g_SaveBackupReady == 0) {
        return 0xc;
    }
    if (slot >= 4) {
        return 9;
    }

    valid = 0;
    addr = (slot << 15) + 0x1400;
    ok = 1;
    CARD_LockBackup(g_CardBackupLockId);

    for (i = 0; i < 2; i++) {
        if (CARDi_ReadBackup(addr, m->buf, 0x700, 0, 0, 0) != 0) {
            if (SaveSystem_VerifyChecksum(m->buf, 0x700, m->buf->crc) != 0) {
                valid = 1;
                break;
            }
        } else {
            ok = 0;
            break;
        }
        addr += 0x20000;
    }

    CARD_UnlockBackup(g_CardBackupLockId);
    if (ok == 0) {
        SaveSystem_ShowFatalError(0);
    }
    if (valid == 0) {
        ret = 1;
    }
    return ret;
}

/* --- save_rankings_day_drawing_io.c --- */
s32 InterviewSave_Write(SignatureSave *obj, s32 slot) {
    u32 addr;
    s32 r0, r1;
    SaveDate d;
    if (g_SaveBackupReady == 0) {
        return 12;
    }
    if (slot >= 4) {
        return 9;
    }
    SaveSystem_CheckCardAlive();
    addr = 0x1400u + (u32)(slot << 15);
    obj->buf->crc = SaveSystem_CalcChecksum(obj->buf, 0x700);
    CARD_LockBackup(g_CardBackupLockId);
    r0 = CARDi_WriteBackup(addr, obj->buf, 0x700, 0, 0, 0);
    r1 = CARDi_WriteBackup(addr + 0x20000u, obj->buf, 0x700, 0, 0, 0);
    CARD_UnlockBackup(g_CardBackupLockId);
    if (r0 == 0 && r1 == 0) {
        SaveSystem_ShowFatalError(1);
    }
    d = g_CurrentDate;
    g_ProfileMetaSaves[slot]->buf->interviewDone = 1;
    g_ProfileMetaSaves[slot]->buf->interviewYear = (u8)d.year;
    g_ProfileMetaSaves[slot]->buf->interviewMonth = (u8)d.month;
    g_ProfileMetaSaves[slot]->buf->interviewDay = (u8)d.day;
    g_ProfileMetaSaves[slot]->buf->interviewInterval = g_InterviewQuestionIdx;
    g_ProfileMetaSaves[slot]->buf->interviewCount++;
    SaveSystem_FlushSlotMeta(slot);
    return 3;
}

DrawingSave *DrawingSave_Create(DrawingSave *obj) {
    obj->buf = (DrawingSaveBlock *)AppHeap_AllocObj(0xc00);
    return obj;
}

DrawingSave *DrawingSave_Destroy(DrawingSave *obj) {
    AppHeap_FreeObj(obj->buf);
    return obj;
}

s32 DrawingSave_Load(DrawingSave *obj, s32 slot, s32 idx) {
    s32 mod = idx % 3;
    s32 ret = 0;
    u32 addr;
    s32 found;
    s32 read_ok;
    s32 i;
    if (g_SaveBackupReady == 0) {
        return 12;
    }
    if (slot >= 4) {
        return 9;
    }
    addr = ((u32)(mod * 0xc00) + (u32)(slot << 15)) + 0x4b00u;
    found = 0;
    read_ok = 1;
    CARD_LockBackup(g_CardBackupLockId);
    for (i = 0; i < 2; i++) {
        if (CARDi_ReadBackup(addr, obj->buf, 0xc00, 0, 0, 0) != 0) {
            if (SaveSystem_VerifyChecksum(obj->buf, 0xc00, obj->buf->crc) != 0) {
                found = 1;
                break;
            }
        } else {
            read_ok = 0;
            break;
        }
        addr += 0x20000u;
    }
    CARD_UnlockBackup(g_CardBackupLockId);
    if (read_ok == 0) {
        SaveSystem_ShowFatalError(0);
    }
    if (found == 0) {
        ret = 1;
    }
    return ret;
}

s32 DrawingSave_Write(DrawingSave *obj, s32 slot, s32 idx) {
    s32 mod = idx % 3;
    u32 addr;
    s32 r0, r1;
    if (g_SaveBackupReady == 0) {
        return 12;
    }
    if (slot >= 4) {
        return 9;
    }
    SaveSystem_CheckCardAlive();
    addr = ((u32)(mod * 0xc00) + (u32)(slot << 15)) + 0x4b00u;
    obj->buf->crc = SaveSystem_CalcChecksum(obj->buf, 0xc00);
    CARD_LockBackup(g_CardBackupLockId);
    r0 = CARDi_WriteBackup(addr, obj->buf, 0xc00, 0, 0, 0);
    r1 = CARDi_WriteBackup(addr + 0x20000u, obj->buf, 0xc00, 0, 0, 0);
    CARD_UnlockBackup(g_CardBackupLockId);
    if (r0 == 0 && r1 == 0) {
        SaveSystem_ShowFatalError(1);
    }
    if (idx == 2) {
        SaveDate d = g_CurrentDate;
        g_ProfileMetaSaves[slot]->buf->drawQuizPhase = 1;
        g_ProfileMetaSaves[slot]->buf->drawQuizYear = (u8)d.year;
        g_ProfileMetaSaves[slot]->buf->drawQuizMonth = (u8)d.month;
        g_ProfileMetaSaves[slot]->buf->drawQuizDay = (u8)d.day;
        g_ProfileMetaSaves[slot]->buf->drawQuizTheme = g_DrawingQuizTopicIdx;
        g_ProfileMetaSaves[slot]->buf->field_0c = g_SaveMetaField0cCache;
        SaveSystem_FlushSlotMeta(slot);
    }
    return 3;
}

DayRecordSave *DayRecordSave_Create(DayRecordSave *obj) {
    obj->buf = (DayRecordBlock *)AppHeap_AllocObj(0x20);
    return obj;
}

s32 DayRecordSave_Write(DayRecordSave *obj, s32 slot, u16 idx) {
    SaveDate d;
    u32 addr;
    s32 r0, r1;
    if (g_SaveBackupReady == 0) {
        return 12;
    }
    if (slot >= 4) {
        return 9;
    }
    SaveSystem_CheckCardAlive();
    d = g_CurrentDate;
    addr = ((u32)(idx << 5) + (u32)(slot << 15)) + 0x1b00u;
    obj->buf->year = (u8)d.year;
    obj->buf->month = (u8)d.month;
    obj->buf->day = (u8)d.day;
    obj->buf->crc = SaveSystem_CalcChecksum(obj->buf, 0x20);
    CARD_LockBackup(g_CardBackupLockId);
    r0 = CARDi_WriteBackup(addr, obj->buf, 0x20, 0, 0, 0);
    r1 = CARDi_WriteBackup(addr + 0x20000u, obj->buf, 0x20, 0, 0, 0);
    CARD_UnlockBackup(g_CardBackupLockId);
    if (r0 == 0 && r1 == 0) {
        SaveSystem_ShowFatalError(1);
    }
    SaveSystem_FlushSlotMeta(slot);
    return 3;
}

RankingsSave *RankingsSave_Create(RankingsSave *obj) {
    obj->buf = (RankingsBlock *)AppHeap_AllocObj(0x1ac);
    return obj;
}

s32 RankingsSave_Load(RankingsSave *obj) {
    s32 ret = 0;
    RankingsBlock *tmp;
    u32 best_seq;
    s32 bad_crc;
    s32 read_ok;
    s32 i, j;
    if (g_SaveBackupReady == 0) {
        return 12;
    }
    tmp = (RankingsBlock *)AppHeap_AllocObj(0x1ac);
    best_seq = 0;
    bad_crc = 0;
    read_ok = 1;
    CARD_LockBackup(g_CardBackupLockId);
    for (i = 0; i < 8; i++) {
        u32 off;
        for (j = 0, off = (u32)(i * 0x8000); j < 2; j++) {
            if (CARDi_ReadBackup(off + 0x200u, tmp, 0x1ac, 0, 0, 0) != 0) {
                if (SaveSystem_VerifyChecksum(tmp, 0x1ac, tmp->crc) != 0) {
                    if (tmp->seq > best_seq) {
                        best_seq = tmp->seq;
                        MI_CpuCopy8(tmp, obj->buf, 0x1ac);
                    }
                } else {
                    bad_crc++;
                }
            } else {
                read_ok = 0;
                break;
            }
            off += 0x200u;
        }
        if (read_ok == 0) {
            break;
        }
    }
    CARD_UnlockBackup(g_CardBackupLockId);
    if (read_ok == 0) {
        SaveSystem_ShowFatalError(0);
    }
    if (bad_crc >= 16) {
        ret = 1;
    }
    AppHeap_FreeObj(tmp);
    return ret;
}

s32 RankingsSave_Write(RankingsSave *obj) {
    s32 i;
    if (g_SaveBackupReady == 0) {
        return 12;
    }
    SaveSystem_CheckCardAlive();
    CARD_LockBackup(g_CardBackupLockId);
    for (i = 0; i < 16; i++) {
        u32 seq = obj->buf->seq;
        obj->buf->seq = seq + 1;
        obj->buf->crc = SaveSystem_CalcChecksum(obj->buf, 0x1ac);
        if (CARDi_WriteBackup((((seq & 1u) << 9) + (((seq & 0xfu) >> 1) << 15)) + 0x200u, obj->buf, 0x1ac, 0, 0, 0) != 0) {
            break;
        }
    }
    CARD_UnlockBackup(g_CardBackupLockId);
    if (i >= 16) {
        SaveSystem_ShowFatalError(1);
    }
    return 3;
}

/* --- save_rankings_top3.c --- */
void RankingsSave_GetTopThree(RankingsBlock *data, s32 game_id, u16 *out_slots, u16 *out_scores) {
    s32 asc;
    s32 i;

    switch (game_id) {
        case GAME_ID_CALC_20:
        case GAME_ID_CALC_100:
        case GAME_ID_VOICE_CALC:
        case GAME_ID_TRIANGLE_MATH:
        case GAME_ID_SYLLABLE_COUNT:
        case GAME_ID_TIME_LAPSE:
        case GAME_ID_BRAIN_AGE_CHECK:
        case GAME_ID_STROOP:
        case GAME_ID_CONNECT_MAZE:
        case GAME_ID_NUMBER_CRUNCHER:
        case GAME_ID_SPEED_COUNTING:
            asc = 1;
            break;
        case GAME_ID_READING_ALOUD:
        case GAME_ID_LOW_TO_HIGH:
        case GAME_ID_HEAD_COUNT:
        case GAME_ID_WORD_MEMORY:
            asc = 0;
            break;
    }

    for (i = 0; i < 3; i++) {
        out_slots[i] = 0;
        out_scores[i] = 0;
    }

    {
        s32 idx[4] = { 0, 0, 0, 0 };
        s32 rank;
        for (rank = 0; rank < 3; rank++) {
            s32 found = 0;
            s32 slot;
            for (slot = 0; slot < 4; slot++) {
                if (g_ProfileHeaderSaves[slot]->buf->isUsed != 0) {
                    if (idx[slot] < data->counts[game_id][slot]) {
                        if (found != 0) {
                            u16 val;
                            s32 better;
                            if (asc != 0) {
                                val = data->scores[game_id][slot][idx[slot]];
                                better = (val < out_scores[rank]) ? 1 : 0;
                            } else {
                                val = data->scores[game_id][slot][idx[slot]];
                                better = (val > out_scores[rank]) ? 1 : 0;
                            }
                            if (better != 0) {
                                out_scores[rank] = val;
                                out_slots[rank] = (u16)(slot + 1);
                            }
                        } else {
                            out_scores[rank] = data->scores[game_id][slot][idx[slot]];
                            out_slots[rank] = (u16)(slot + 1);
                        }
                        found = 1;
                    }
                }
            }
            if (found == 0) {
                return;
            }
            idx[out_slots[rank] - 1]++;
        }
    }
}

/* --- save_meta_and_quiz_io.c --- */
DrawingQuizStateSave *DrawingQuizStateSave_Create(DrawingQuizStateSave *obj) {
    obj->buf = (DrawingQuizGlobalState *)AppHeap_AllocObj(8);
    return obj;
}

s32 DrawingQuizStateSave_Load(DrawingQuizStateSave *obj) {
    s32 ret = 0;
    DrawingQuizGlobalState *tmp;
    u32 best_seq;
    s32 bad_crc;
    s32 read_ok;
    s32 i;
    u32 addr;
    if (g_SaveBackupReady == 0) {
        return 12;
    }
    tmp = (DrawingQuizGlobalState *)AppHeap_AllocObj(8);
    best_seq = 0;
    bad_crc = 0;
    read_ok = 1;
    CARD_LockBackup(g_CardBackupLockId);
    for (i = 0, addr = 0x80u; i < 8; i++, addr += 0x8000u) {
        if (CARDi_ReadBackup(addr, tmp, 8, 0, 0, 0) != 0) {
            if (SaveSystem_VerifyChecksum(tmp, 8, tmp->crc) != 0) {
                if (tmp->seq > best_seq) {
                    best_seq = tmp->seq;
                    MI_CpuCopy8(tmp, obj->buf, 8);
                }
            } else {
                bad_crc++;
            }
        } else {
            read_ok = 0;
            break;
        }
    }
    CARD_UnlockBackup(g_CardBackupLockId);
    if (read_ok == 0) {
        SaveSystem_ShowFatalError(0);
    }
    if (bad_crc >= 8) {
        ret = 1;
    }
    AppHeap_FreeObj(tmp);
    return ret;
}

s32 DrawingQuizStateSave_Write(DrawingQuizStateSave *obj) {
    s32 i;
    if (g_SaveBackupReady == 0) {
        return 12;
    }
    SaveSystem_CheckCardAlive();
    CARD_LockBackup(g_CardBackupLockId);
    for (i = 0; i < 8; i++) {
        u32 idx = obj->buf->seq & 7u;
        obj->buf->seq++;
        obj->buf->crc = SaveSystem_CalcChecksum(obj->buf, 8);
        if (CARDi_WriteBackup((idx << 15) + 0x80u, obj->buf, 8, 0, 0, 0) != 0) {
            break;
        }
    }
    CARD_UnlockBackup(g_CardBackupLockId);
    if (i >= 8) {
        SaveSystem_ShowFatalError(1);
    }
    return 3;
}

void DrawingQuizStateSave_Clear(DrawingQuizStateSave *obj) {
    MI_CpuFill8(obj->buf, 0, 8);
}

ProfileMetaSave *ProfileMetaSave_Create(ProfileMetaSave *obj) {
    obj->buf = (ProfileMetaBlock *)AppHeap_AllocObj(0x30);
    return obj;
}

s32 ProfileMetaSave_Load(ProfileMetaSave *obj, s32 slot) {
    s32 ret = 0;
    ProfileMetaBlock *tmp;
    u32 best_seq;
    s32 bad_crc;
    s32 read_ok;
    s32 i;
    if (g_SaveBackupReady == 0) {
        return 12;
    }
    if (slot >= 4) {
        return 9;
    }
    tmp = (ProfileMetaBlock *)AppHeap_AllocObj(0x30);
    best_seq = 0;
    bad_crc = 0;
    read_ok = 1;
    CARD_LockBackup(g_CardBackupLockId);
    for (i = 0; i < 32; i++) {
        if (CARDi_ReadBackup((((u32)(slot << 15) + 0x7000u) + (u32)((i / 16) << 17)) + (u32)((i % 16) << 6), tmp, 0x30, 0, 0, 0) != 0) {
            if (SaveSystem_VerifyChecksum(tmp, 0x30, tmp->crc) != 0) {
                if (tmp->seq > best_seq) {
                    best_seq = tmp->seq;
                    MI_CpuCopy8(tmp, obj->buf, 0x30);
                }
            } else {
                bad_crc++;
            }
        } else {
            read_ok = 0;
            break;
        }
    }
    CARD_UnlockBackup(g_CardBackupLockId);
    if (read_ok == 0) {
        SaveSystem_ShowFatalError(0);
    }
    if (bad_crc >= 32) {
        ret = 1;
    }
    AppHeap_FreeObj(tmp);
    return ret;
}
