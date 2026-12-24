#include "sdk/nitro.h"
#include "game/save_system.h"
#include "game/sudoku.h"
#include "game/engine.h"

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
    u16 clearCount;
    u8 f2;
    u8 f3;
    SudokuRecord records[0x88];
    u8 pad224[2];
    u16 crc;
} SudokuSave;

typedef struct {
    SudokuSave *save;
} SudokuMgr;

typedef struct {
    void *buf;
} SaveWrapper;

typedef struct {
    u8 data[0x3e];
    u16 crc;
} DlHdrBlock;

typedef struct {
    u16 id;
    u16 field_02;
    u8 field_04;
    u8 diff;
    u8 field_06;
    u8 board1[0x29];
    u8 board2[0x29];
    u8 pad59;
    u16 crc;
} DlPuzzle;

typedef struct {
    DlPuzzle puzzles[16];
    u8 flag_5c0;
} DlPuzzleSet;

s32 DlSudokuSave_HasHardPuzzle(void *arg);
void SudokuRecordSave_ResetEntry(SudokuMgr *m, int idx);
void SudokuRecordSave_InitBuf(SudokuSave *s);
s32 DlSudokuSave_WriteHeaders(DlPuzzleSet *set, DlHdrBlock *hdrs);
s32 DlSudokuSave_WritePuzzles(DlPuzzleSet *set);

/* --- save_sudoku_record_and_meta.c --- */
int ProfileMetaSave_Write(ProfileMetaSave *m, int slot) {
    int i;
    u32 base;

    if (g_SaveBackupReady == 0) {
        return 0xc;
    }
    if (slot >= 4) {
        return 9;
    }

    SaveSystem_CheckCardAlive();
    CARD_LockBackup(g_CardBackupLockId);
    base = (slot << 15) + 0x7000;

    for (i = 0; i < 0x20; i++) {
        u32 seq = m->buf->seq++;
        m->buf->crc = SaveSystem_CalcChecksum(m->buf, 0x30);
        if (CARDi_WriteBackup(base + (((seq & 0x1f) >> 4) << 17) + ((seq & 0xf) << 6), m->buf, 0x30, 0, 0, 0) != 0) {
            break;
        }
    }

    CARD_UnlockBackup(g_CardBackupLockId);
    if (i >= 0x20) {
        SaveSystem_ShowFatalError(1);
    }
    return 3;
}

void ProfileMetaSave_Clear(SaveWrapper *w) {
    u8 *p = (u8 *)w->buf;
    MI_CpuFill8(p, 0, 0x30);
    p[0x1a] = 0xff;
}

void SudokuRecordSave_InitBuf(SudokuSave *s) {
    int i;
    for (i = 0; i < 0x88; i++) {
        s->records[i].flags = 2;
        s->records[i].time = 0;
    }
    s->clearCount = 0;
    s->f2 = 0;
    s->f3 = 0;
}

int SudokuRecord_Compare(const SudokuRecord *a, const SudokuRecord *b) {
    if (a->flags == b->flags) {
        if (a->diff == b->diff) {
            if (a->time == b->time) {
                return 0;
            }
            return (a->time < b->time) ? 1 : -1;
        }
        return (a->diff < b->diff) ? 1 : -1;
    }
    return (a->flags < b->flags) ? -1 : 1;
}

SaveWrapper *SudokuRecordSave_Create(SaveWrapper *w) {
    w->buf = AppHeap_AllocObj(0x228);
    return w;
}

SaveWrapper *SudokuRecordSave_Destroy(SaveWrapper *w) {
    AppHeap_FreeObj(w->buf);
    return w;
}

int SudokuRecordSave_Load(SudokuMgr *m, int slot) {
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
    addr = (slot << 15) + 0x7400;
    ok = 1;
    CARD_LockBackup(g_CardBackupLockId);

    for (i = 0; i < 2; i++) {
        if (CARDi_ReadBackup(addr, m->save, 0x228, 0, 0, 0) != 0) {
            if (SaveSystem_VerifyChecksum(m->save, 0x228, m->save->crc) != 0) {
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

int SudokuRecordSave_Write(SaveWrapper *w, int slot) {
    int ret = 3;
    u32 addr;
    int r1, r2;

    if (g_SaveBackupReady == 0) {
        return 12;
    }
    if (slot >= 4) {
        return 9;
    }

    SaveSystem_CheckCardAlive();
    addr = ((u32)slot << 15) + 0x7400;
    *(u16 *)((u8 *)w->buf + 0x226) = SaveSystem_CalcChecksum(w->buf, 0x228);

    CARD_LockBackup(g_CardBackupLockId);
    r1 = CARDi_WriteBackup(addr, w->buf, 0x228, 0, 0, 0);
    r2 = CARDi_WriteBackup(addr + 0x20000, w->buf, 0x228, 0, 0, 0);
    CARD_UnlockBackup(g_CardBackupLockId);

    if (r1 == 0 && r2 == 0) {
        SaveSystem_ShowFatalError(1);
        ret = 4;
    }
    return ret;
}

void SudokuRecordSave_Clear(SudokuMgr *m) {
    SudokuRecordSave_InitBuf(m->save);
}

SudokuRecord SudokuRecordSave_GetRecord(const SudokuMgr *m, int idx) {
    return m->save->records[idx];
}

void SudokuRecordSave_SetRecord(SudokuMgr *m, int idx, SudokuRecord rec) {
    int i;
    *(u32 *)&m->save->records[idx] = *(u32 *)&rec;
    m->save->clearCount = 0;
    for (i = 0; i < 0x88; i++) {
        if (m->save->records[i].flags == 3) {
            m->save->clearCount++;
        }
    }
}

void SudokuRecordSave_ResetDownloadedEntries(SudokuMgr *m, void *arg) {
    int i;
    for (i = 0; i < 16; i++) {
        SudokuRecordSave_ResetEntry(m, i + 0x78);
    }
    if (DlSudokuSave_HasHardPuzzle(arg)) {
        m->save->f2 = 1;
    }
    m->save->clearCount = 0;
    {
        int j;
        for (j = 0; j < 0x88; j++) {
            if (m->save->records[j].flags == 3) {
                m->save->clearCount++;
            }
        }
    }
}

void SudokuRecordSave_ResetEntry(SudokuMgr *m, int idx) {
    m->save->records[idx].flags = 2;
    m->save->records[idx].time = 0;
}

SaveWrapper *SudokuSuspendSave_Create(SaveWrapper *w) {
    w->buf = AppHeap_AllocObj(0x1a4);
    return w;
}

SaveWrapper *SudokuSuspendSave_Destroy(SaveWrapper *w) {
    AppHeap_FreeObj(w->buf);
    return w;
}

/* --- save_sudoku_suspend_load.c --- */
s32 SudokuSuspendSave_Load(void **dstPtr, s32 slot) {
    s32 ret = 0;
    s32 ok;
    SudokuSuspendBlock *buf;
    u32 maxVer;
    s32 failCnt;
    s32 i;

    if (g_SaveBackupReady == 0) {
        return 12;
    }
    if (slot >= 4) {
        return 9;
    }

    buf = (SudokuSuspendBlock *)AppHeap_AllocObj(0x1a4);
    maxVer = 0;
    failCnt = 0;
    ok = 1;
    CARD_LockBackup(g_CardBackupLockId);

    for (i = 0; i < 8; i++) {
        u32 addr = (u32)((slot << 15) + 0x7800 + ((i / 4) << 17) + ((i % 4) << 9));
        if (CARDi_ReadBackup(addr, buf, 0x1a4, 0, 0, 0) != 0) {
            if (SaveSystem_VerifyChecksum((const u8 *)buf, 0x1a4, buf->crc) != 0) {
                if (buf->seq > maxVer) {
                    maxVer = buf->seq;
                    MI_CpuCopy8(buf, *dstPtr, 0x1a4);
                }
            } else {
                failCnt++;
            }
        } else {
            ok = 0;
            break;
        }
    }

    CARD_UnlockBackup(g_CardBackupLockId);
    if (ok == 0) {
        SaveSystem_ShowFatalError(0);
    }
    if (failCnt >= 8) {
        ret = 1;
    }
    AppHeap_FreeObj(buf);
    return ret;
}

/* --- save_sudoku_suspend_write.c --- */
int SudokuSuspendSave_Write(SudokuSuspendSave *m, int slot) {
    int i;
    u32 base;

    if (g_SaveBackupReady == 0) {
        return 0xc;
    }
    if (slot >= 4) {
        return 9;
    }

    SaveSystem_CheckCardAlive();
    CARD_LockBackup(g_CardBackupLockId);
    base = (slot << 15) + 0x7800;

    for (i = 0; i < 8; i++) {
        u32 seq = m->buf->seq++;
        m->buf->crc = SaveSystem_CalcChecksum(m->buf, 0x1a4);
        if (CARDi_WriteBackup(base + (((seq & 7) >> 2) << 17) + ((seq & 3) << 9), m->buf, 0x1a4, 0, 0, 0) != 0) {
            break;
        }
    }

    CARD_UnlockBackup(g_CardBackupLockId);
    if (i >= 8) {
        SaveSystem_ShowFatalError(1);
    }
    return 3;
}

void SudokuSuspendSave_Clear(SudokuSuspendSave *w) {
    u8 *p = (u8 *)w->buf;
    MI_CpuFill8(p, 0, 0x1a4);
    *(u16 *)(p + 6) = 0xffff;
}

void *DlSudokuSave_Construct(void *self) {
    return self;
}

void DlSudokuSave_Destroy(void *self) {
    (void)self;
}

/* --- save_dl_sudoku_load.c --- */
typedef s32 BOOL;

typedef struct {
    u8 data[0x5a];
    u16 crc;
} SaveEntry;

typedef struct {
    u8 data[0x3e];
    u16 crc;
} SaveFooter;

typedef struct {
    SaveEntry entries[16];
    SaveFooter footer;
} SaveBuf;


s32 DlSudokuSave_Load(SaveBuf *buf) {
    s32 ret = 0;
    s32 read_ok;
    s32 crc_ok;
    s32 i;
    u32 addr;
    s32 ok;
    s32 j;

    if (g_SaveBackupReady == 0) {
        return 0xc;
    }

    CARD_LockBackup(g_CardBackupLockId);
    read_ok = 1;
    crc_ok = 1;

    for (i = 0; i < 16; i++) {
        ok = 1;
        addr = 0x79a4 + (i / 4) * 0x8000 + (i % 4) * 0x200;
        for (j = 0; j < 2; j++) {
            if (CARDi_ReadBackup(addr, &buf->entries[i], 0x5c, 0, 0, 0) != 0) {
                if (SaveSystem_VerifyChecksum((const u8 *)&buf->entries[i], 0x5c, buf->entries[i].crc) != 0) {
                    break;
                }
                ok = 0;
            } else {
                read_ok = 0;
                break;
            }
            addr += 0x20000;
        }
        if (!read_ok) {
            break;
        }
        if (!ok) {
            crc_ok = 0;
            break;
        }
    }

    if (read_ok) {
        u32 addr = 0x77c0;
        s32 ok = 1;
        for (j = 0; j < 2; j++) {
            if (CARDi_ReadBackup(addr, &buf->footer, 0x40, 0, 0, 0) != 0) {
                if (SaveSystem_VerifyChecksum((const u8 *)&buf->footer, 0x40, buf->footer.crc) != 0) {
                    break;
                }
                ok = 0;
            } else {
                read_ok = 0;
                break;
            }
            addr += 0x20000;
        }
        if (!ok) {
            crc_ok = 0;
        }
    }

    CARD_UnlockBackup(g_CardBackupLockId);

    if (!read_ok) {
        SaveSystem_ShowFatalError(0);
    }
    if (!crc_ok) {
        ret = 1;
    }
    return ret;
}

/* --- save_dl_sudoku_write.c --- */
void DlSudokuSave_Clear(DlPuzzleSet *set) {
    s32 i;
    for (i = 0; i < 16; i++) {
        set->puzzles[i].id = 0xffff;
        set->puzzles[i].field_02 = 0xffff;
        set->puzzles[i].field_04 = 0;
        set->puzzles[i].diff = 2;
        set->puzzles[i].field_06 = 0;
        MI_CpuFill8(set->puzzles[i].board1, 0, 0x29);
        MI_CpuFill8(set->puzzles[i].board2, 0, 0x29);
    }
    set->flag_5c0 = 0;
}

s32 DlSudokuSave_WriteAll(DlPuzzleSet *set, const void *src) {
    DlHdrBlock *hdrs = (DlHdrBlock *)AppHeap_AllocArray(0x200);
    u32 off = 0;
    s32 i, j;
    s32 res;
    for (i = 0; i < 8; i++) {
        MI_CpuCopy8((const u8 *)src + off, &hdrs[i], 0x40);
        off += 0x40;
    }
    for (j = 0; j < 16; j++) {
        MI_CpuCopy8((const u8 *)src + off, &set->puzzles[j], 0x5c);
        off += 0x5c;
    }
    res = DlSudokuSave_WriteHeaders(set, hdrs);
    if (res == 3) {
        res = DlSudokuSave_WritePuzzles(set);
    }
    AppHeap_FreeArray(hdrs);
    return res;
}

s32 DlSudokuSave_CountValidPuzzles(DlPuzzleSet *set) {
    s32 cnt = 0;
    s32 i;
    for (i = 0; i < 16; i++) {
        if (set->puzzles[i].id != 0xffff) {
            cnt++;
        }
    }
    return cnt;
}

s32 DlSudokuSave_WritePuzzles(DlPuzzleSet *set) {
    s32 i;
    if (g_SaveBackupReady == 0) {
        return 12;
    }
    SaveSystem_CheckCardAlive();
    CARD_LockBackup(g_CardBackupLockId);
    for (i = 0; i < 16; i++) {
        u32 addr = (0x79a4u + (u32)((i / 4) << 15)) + (u32)((i % 4) << 9);
        s32 r0, r1;
        set->puzzles[i].crc = SaveSystem_CalcChecksum(&set->puzzles[i], 0x5c);
        r0 = CARDi_WriteBackup(addr, &set->puzzles[i], 0x5c, 0, 0, 0);
        r1 = (CARDi_WriteBackup(addr + 0x20000u, &set->puzzles[i], 0x5c, 0, 0, 0) != 0) ? 1 : 0;
        if (r0 == 0 && r1 == 0) {
            CARD_UnlockBackup(g_CardBackupLockId);
            SaveSystem_ShowFatalError(1);
            return 4;
        }
    }
    CARD_UnlockBackup(g_CardBackupLockId);
    return 3;
}

s32 DlSudokuSave_WriteHeaders(DlPuzzleSet *set, DlHdrBlock *hdrs) {
    s32 i;
    (void)set;
    if (g_SaveBackupReady == 0) {
        return 12;
    }
    SaveSystem_CheckCardAlive();
    CARD_LockBackup(g_CardBackupLockId);
    for (i = 0; i < 8; i++) {
        u32 addr = (0x7780u + (u32)((i / 2) << 15)) + (u32)((i % 2) << 6);
        s32 r0, r1;
        hdrs[i].crc = SaveSystem_CalcChecksum(&hdrs[i], 0x40);
        r0 = CARDi_WriteBackup(addr, &hdrs[i], 0x40, 0, 0, 0);
        r1 = (CARDi_WriteBackup(addr + 0x20000u, &hdrs[i], 0x40, 0, 0, 0) != 0) ? 1 : 0;
        if (r0 == 0 && r1 == 0) {
            CARD_UnlockBackup(g_CardBackupLockId);
            SaveSystem_ShowFatalError(1);
            return 4;
        }
    }
    CARD_UnlockBackup(g_CardBackupLockId);
    return 3;
}

s32 DlSudokuSave_HasHardPuzzle(void *arg) {
    DlPuzzleSet *set = (DlPuzzleSet *)arg;
    s32 i;
    for (i = 0; i < 16; i++) {
        if (set->puzzles[i].id != 0xffff && set->puzzles[i].diff == 3) {
            return 1;
        }
    }
    return 0;
}
