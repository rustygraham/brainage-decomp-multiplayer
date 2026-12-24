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
extern ProfileMetaSave *g_ProfileMetaSaves[];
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
s32 DayRecordSave_Write(DayRecordSave *obj, s32 slot, s32 idx);
extern const char data_020c6390[];
extern const MonthDaysTable data_020c63c0;
extern const MonthDaysTable data_020c63f0;
int SaveHeader_VerifyMagic(SaveHeaderSave *m);
extern u16 g_SaveMetaField0cCache;

/* --- calendar_date_utils.c --- */
s32 Calendar_IsLeapYear(void *s, s32 year);

s32 Calendar_GetDaysInMonth(void *s, s32 year, s32 month) {
    s32 days = data_020c6428[month - 1];
    if (month == 2) {
        if (Calendar_IsLeapYear(s, year) != 0) {
            days++;
        }
    }
    return days;
}

s32 Calendar_IsLeapYear(void *s, s32 year) {
    s32 ret = 0;
    if (year % 400 == 0) {
        return 1;
    }
    if (year % 100 == 0) {
        return 0;
    }
    if (year % 4 == 0) {
        ret = 1;
    }
    return ret;
}

/* --- save_init_and_calendar_gfx.c --- */
void Calendar_LoadSignatureGraphic(void *unused) {
    (void)unused;
    void *buf;
    int slot = g_ActiveSaveSlot;
    buf = AppHeap_AllocArray(0x6000);
    if (SaveSystem_RenderSignatureThumbnail(slot, buf) == 0) {
        MI_DmaFill32(GXi_DmaId, buf, 0, 0x6000);
    }
    DC_FlushRange(buf, 0x6000);
    GX_LoadBG1Char(buf, 0, 0x6000);
    AppHeap_FreeArray(buf);
}

void Calendar_LoadStampGraphics(void *a0, int flag) {
    u8 *buf1 = (u8 *)AppHeap_AllocArray(0x6000);
    u8 *buf2 = (u8 *)AppHeap_AllocArray(0x6000);
    u8 *buf3 = (u8 *)AppHeap_AllocArray(0x6000);
    int slot = g_ActiveSaveSlot;
    u8 mode = ((u8 *)g_ProfileHeaderSaves[slot]->buf)[9];
    MI_DmaFill32(GXi_DmaId, buf1, 0, 0x6000);
    MI_DmaFill32(GXi_DmaId, buf2, 0, 0x6000);
    if (mode == 1) {
        SaveDataBuf *mgr = (SaveDataBuf *)AppHeap_AllocObj(4);
        if (mgr != 0) {
            mgr = StampSave_Create(mgr);
        }
        if (StampSave_Load((SignatureSave *)mgr, slot) != 0) {
            FileLoader_ReadToBuffer(data_020c9198, buf2, 0x6000, 0);
        } else {
            u8 *src;
            int i;
            Image_Decompress1bppTo4bpp(mgr->buf, buf1, 0x6000);
            for (i = 0; i < 12; i++) {
                u32 off = (u32)(i * 0x400);
                src = buf1 + off + 0x19a0;
                MI_CpuCopy8(src, buf2 + off, 0x180);
                if (flag != 0) {
                    MI_CpuCopy8(src, (void *)(HW_DB_OBJ_VRAM_U8 + off), 0x180);
                }
            }
        }
        if (mgr != 0) {
            StampSave_Destroy(mgr);
            AppHeap_FreeObj(mgr);
        }
    } else {
        FileLoader_ReadToBuffer(data_020c91b8, buf2, 0x6000, 0);
    }
    MI_DmaFill32(GXi_DmaId, buf3, 0, 0x6000);
    {
        int i;
        for (i = 0; i < 12; i++) {
            MI_CpuCopy8(buf2 + i * 0x400, buf3 + i * 0x400 + 0x840, 0x180);
        }
    }
    MI_DmaFill32(GXi_DmaId, buf1, 0, 0x6000);
    Image_ScaleTiled4bpp(buf3, 0x100, 0xc0, buf1, 0x40, 0x30);
    {
        int i;
        for (i = 0; i < 4; i++) {
            u32 off = (u32)(i * 0x400);
            u8 *dst = (HW_OBJ_VRAM_U8 + off);
            MI_CpuCopy8(buf1 + off, dst + 0x3380, 0x80);
        }
    }
    MI_DmaFill32(GXi_DmaId, buf1, 0, 0x6000);
    Image_ScaleTiled4bpp(buf2, 0x100, 0xc0, buf1, 0x56, 0x40);
    {
        int i;
        for (i = 0; i < 4; i++) {
            u32 off = (u32)(i * 0x400);
            u8 *dst = (HW_OBJ_VRAM_U8 + off);
            MI_CpuCopy8(buf1 + off, dst + 0x7180, 0x80);
        }
    }
    AppHeap_FreeArray(buf1);
    AppHeap_FreeArray(buf2);
    AppHeap_FreeArray(buf3);
}

void Calendar_ShiftMonth(CalObj *cal, int delta) {
    int year = (int)cal->curYear + 2000;
    int month = (int)cal->curMonth;
    int step = Math_SignInt(delta);
    int count = Math_AbsInt(delta);
    int mode = 0;
    u32 firstDate = SaveSystem_GetEarliestPlayedDate(-1);

    if (delta < 0) {
        if ((u8)(cal->curYear < (firstDate >> 16))) {
            mode = 1;
        } else if ((u8)(cal->curYear == (firstDate >> 16)) && cal->curMonth <= ((firstDate >> 8) & 0xff)) {
            mode = 1;
        }
    } else {
        if (cal->curYear > cal->baseYear) {
            mode = 2;
        } else if (cal->curYear == cal->baseYear && cal->curMonth >= cal->baseMonth) {
            mode = 2;
        }
    }

    if (mode == 0) {
        int i;
        for (i = 0; i < count; i++) {
            month = Math_WrapInt(month + step, 1, 12);
            if (delta < 0 && month == 12) {
                year--;
            } else if (delta > 0 && month == 1) {
                year++;
            }
        }
    } else if (mode == 1) {
        if ((firstDate & 0x00ffff00) >= ((cal->baseYear << 16) | (cal->baseMonth << 8))) {
            return;
        }
        year = (int)((firstDate >> 16) & 0x8cf);
        month = (int)((firstDate >> 8) & 0xff);
    } else {
        year = (int)cal->baseYear + 2000;
        month = (int)cal->baseMonth;
    }
    Calendar_SetMonth(cal, year, month, 1);
}

static inline int check_0200de64(void) {
    return ((u8)CARD_GetCurrentBackupType() == 2);
}

void SaveSystem_Init(void) {
    int i;
    u16 lockId;
    s32 lockRes;
    SaveDataBuf *hdr;

    for (i = 0; i < 5; i++) {
        void *w = AppHeap_AllocObj(4);
        if (w != 0) w = ProfileHeaderSave_Create((SaveDataBuf *)w);
        g_ProfileHeaderSaves[i] = (ProfileHeaderSave *)w;
        w = AppHeap_AllocObj(4);
        if (w != 0) w = SignatureSave_Create((SaveDataBuf *)w);
        g_SignatureSaves[i] = (SignatureSave *)w;
    }
    for (i = 0; i < 4; i++) {
        void *w = AppHeap_AllocObj(4);
        if (w != 0) w = DayRecordSave_Create((DayRecordSave *)w);
        g_TodayRecordSaves[i] = (DayRecordSave *)w;
        w = AppHeap_AllocObj(4);
        if (w != 0) w = ProfileMetaSave_Create((ProfileMetaSave *)w);
        g_ProfileMetaSaves[i] = (ProfileMetaSave *)w;
    }
    {
        void *w = AppHeap_AllocObj(4);
        if (w != 0) w = RankingsSave_Create((RankingsSave *)w);
        g_RankingsSave = (RankingsSave *)w;
    }
    {
        void *w = AppHeap_AllocObj(4);
        if (w != 0) w = DrawingQuizStateSave_Create((DrawingQuizStateSave *)w);
        g_DrawingQuizStateSave = (DrawingQuizStateSave *)w;
    }

    lockId = (u16)OS_GetLockID();
    CARD_LockBackup(lockId);
    CARD_IdentifyBackup(0x1202);
    CARD_UnlockBackup(lockId);

    g_SaveBackupReady = 1;
    g_SaveCorruptNoticeFlag = 0;
    g_ProfileCreatePendingFlag = 0;

    if (check_0200de64() == 0) {
        g_SaveBackupReady = 0;
    }
    lockRes = OS_GetLockID();
    if (lockRes < 0) {
        g_SaveBackupReady = 0;
    }
    g_CardBackupLockId = (u16)lockRes;
    RTC_GetDate(&g_CurrentDate);

    hdr = (SaveDataBuf *)AppHeap_AllocObj(4);
    if (hdr != 0) {
        hdr = SaveHeader_Create(hdr);
    }
    if ((u32)(SaveHeader_Load((SaveHeaderSave *)hdr) - 11) <= 1) {
        g_SaveBackupReady = 0;
    }
    if (hdr != 0) {
        SaveHeader_Destroy(hdr);
        AppHeap_FreeObj(hdr);
    }
    g_SudokuRecordSave = 0;
    g_SudokuSuspendSave = 0;
    g_DlSudokuSaveData = 0;
}

void SaveSystem_WriteHeader(void) {
    SaveDataBuf *hdr = (SaveDataBuf *)AppHeap_AllocObj(4);
    if (hdr != 0) {
        hdr = SaveHeader_Create(hdr);
    }
    if (SaveHeader_Write((SaveHeaderSave *)hdr) != 3) {
        g_SaveBackupReady = 0;
    }
    if (hdr != 0) {
        SaveHeader_Destroy(hdr);
        AppHeap_FreeObj(hdr);
    }
}

void SaveSystem_LoadAllProfiles(void) {
    int i;
    int ok1, ok2, j;
    for (i = 0; i < 4; i++) {
        SaveSystem_VerifyClearRamCheck(i);
    }
    for (j = 0; j < 5; j++) {
        ok1 = 1;
        ok2 = 1;
        if (ProfileHeaderSave_Load(g_ProfileHeaderSaves[j], j) != 0) {
            MI_CpuFill8(g_ProfileHeaderSaves[j]->buf, 0, 0x10);
            ok2 = 0;
        }
        if (((u8 *)g_ProfileHeaderSaves[j]->buf)[8] != 1) {
            MI_CpuFill8(g_SignatureSaves[j]->buf, 0, 0x700);
            ok1 = 0;
        } else if (SignatureSave_Load(g_SignatureSaves[j], j) != 0) {
            MI_CpuFill8(g_SignatureSaves[j]->buf, 0, 0x700);
            ok1 = 0;
        }
        if (j < 4) {
            g_ProfileSlotExists[j] = (u8)ok1;
            if (ok2 == 0) {
                g_ProfileMetaValidFlags[j] = (u8)ok2;
            }
        }
    }
}

/* --- save_crc_and_raw_io.c --- */
void SaveSystem_LoadAllSlotMeta(void) {
    int i;
    for (i = 0; i < 4; i++) {
        if (g_ProfileHeaderSaves[i]->buf->isUsed != 1) {
            ProfileMetaSave_Clear(g_ProfileMetaSaves[i]);
        } else if (ProfileMetaSave_Load(g_ProfileMetaSaves[i], i) != 0) {
            ProfileMetaSave_Clear(g_ProfileMetaSaves[i]);
        }
        MI_CpuCopy8(g_ProfileMetaSaves[i]->buf, &g_ProfileMetaCache[i], 0x30);
        g_ProfileDaysPlayed[i] = g_ProfileMetaSaves[i]->buf->dayRecordCount;
    }
}

void SaveSystem_LoadRankings(void) {
    if (RankingsSave_Load(g_RankingsSave) != 0) {
        MI_CpuFill8(g_RankingsSave->buf, 0, 0x1ac);
    }
}

void SaveSystem_LoadDrawingQuizState(void) {
    if (DrawingQuizStateSave_Load(g_DrawingQuizStateSave) != 0) {
        DrawingQuizStateSave_Clear(g_DrawingQuizStateSave);
    }
}

int SaveSystem_ZeroMirroredRegion(u32 addr, u32 len) {
    void *buf = AppHeap_AllocArray(0x1000);
    int ret = 7;
    int i;
    SaveSystem_CheckCardAlive();
    MI_CpuFill8(buf, 0, 0x1000);
    CARD_LockBackup(g_CardBackupLockId);
    for (i = 0; i < 8; i++) {
        if (CARDi_WriteBackup(addr, buf, len, 0, 0, 0) == 0) {
            ret = 8;
            break;
        }
        addr += 0x8000;
    }
    CARD_UnlockBackup(g_CardBackupLockId);
    if (ret != 7) {
        SaveSystem_ShowFatalError(1);
    }
    AppHeap_FreeArray(buf);
    return ret;
}

void SaveSystem_VerifyClearRamCheck(int slot) {
    Magic16 magic = data_020c63a0;
    u8 *buf = (u8 *)AppHeap_AllocArray(0x10);
    u8 *p = buf;
    g_ProfileMetaValidFlags[slot] = 0;
    if (SaveSystem_ReadRaw((slot << 15) + 0x180, buf, 0x10) == 0) {
        int match = 1;
        int i;
        for (i = 0; i < 0x10; i++) {
            if (*p++ != magic.b[i]) {
                match = 0;
                break;
            }
        }
        if (match != 0) {
            g_ProfileMetaValidFlags[slot] = 1;
        }
    }
    AppHeap_FreeArray(buf);
}

void SaveSystem_WriteClearRamCheck(int slot) {
    u32 addr = (slot << 15) + 0x180;
    Magic16 magic = data_020c63b0;
    u8 *buf = (u8 *)AppHeap_AllocArray(0x10);
    u8 *dst = buf;
    int i;
    for (i = 0; i < 0x10; i++) {
        *dst++ = (u8)magic.b[i];
    }
    if (SaveSystem_WriteRaw(addr, buf, 0x10) == 3) {
        g_ProfileMetaValidFlags[slot] = 1;
    }
    AppHeap_FreeArray(buf);
}

void SaveSystem_ClearSlotStep(int slot, int idx) {
    void *buf = AppHeap_AllocArray(0x40);
    SaveSystem_CheckCardAlive();
    if (idx > 0x1f) {
        ProfileMetaSave_Clear(g_ProfileMetaSaves[slot]);
        g_ProfileDaysPlayed[slot] = 1;
        g_TodayRecordHistoryIdx = 0;
        SaveSystem_WriteClearRamCheck(slot);
    } else {
        int ok;
        MI_CpuFill8(buf, 0, 0x40);
        CARD_LockBackup(g_CardBackupLockId);
        ok = CARDi_WriteBackup(((slot << 15) + 0x7000) + (((idx % 0x20) / 0x10) << 17) + ((idx % 0x10) << 6), buf, 0x30, 0, 0, 0);
        CARD_UnlockBackup(g_CardBackupLockId);
        if (ok == 0) {
            SaveSystem_ShowFatalError(1);
        }
    }
    AppHeap_FreeArray(buf);
}

int SaveSystem_VerifyChecksum(const void *buf, int len, u16 crc) {
    const u8 *p = (const u8 *)buf;
    u16 sum = 0;
    int i;
    for (i = 0; i < len - 2; i++) {
        sum += *p++;
    }
    return crc == (u16)(0xffff - sum);
}

u16 SaveSystem_CalcChecksum(const void *buf, int len) {
    const u8 *p = (const u8 *)buf;
    u16 sum = 0;
    int i;
    for (i = 0; i < len - 2; i++) {
        sum += *p++;
    }
    return (u16)(0xffff - sum);
}

int SaveSystem_ReadRaw(u32 src, void *dst, u32 len) {
    int ok;
    if (g_SaveBackupReady == 0) {
        return 0xc;
    }
    CARD_LockBackup(g_CardBackupLockId);
    ok = CARDi_ReadBackup(src, dst, len, 0, 0, 0);
    CARD_UnlockBackup(g_CardBackupLockId);
    if (ok == 0) {
        SaveSystem_ShowFatalError(0);
    }
    return 0;
}

int SaveSystem_WriteRaw(u32 dst, const void *src, u32 len) {
    int ok;
    if (g_SaveBackupReady == 0) {
        return 0xc;
    }
    SaveSystem_CheckCardAlive();
    CARD_LockBackup(g_CardBackupLockId);
    ok = CARDi_WriteBackup(dst, src, len, 0, 0, 0);
    CARD_UnlockBackup(g_CardBackupLockId);
    if (ok == 0) {
        SaveSystem_ShowFatalError(1);
    }
    return 3;
}

void SaveSystem_FlushSlotMeta(int slot) {
    u8 *cur = (u8 *)g_ProfileMetaSaves[slot]->buf;
    u8 *cached = g_ProfileMetaCache[slot].data;
    int dirty = 0;
    u32 i;
    for (i = 0; i < 0x30; i++) {
        if (*cur++ != *cached++) {
            dirty = 1;
            break;
        }
    }
    if (dirty == 0) {
        return;
    }
    if (ProfileMetaSave_Write(g_ProfileMetaSaves[slot], slot) == 3) {
        MI_CpuCopy8(g_ProfileMetaSaves[slot]->buf, &g_ProfileMetaCache[slot], 0x30);
    }
}

