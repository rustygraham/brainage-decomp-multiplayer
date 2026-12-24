#include "game/save_system.h"
#include "game/engine.h"
#include "sdk/nitro.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 *buf;
} SaveObj;

typedef struct {
    u8 data[0x1a];
    u8 flag_1a;
    u8 pad[0x15];
} SlotInfo30;

extern u16 g_LastSavedGameId;
extern RankingsSave *g_RankingsSave;
extern SaveDate g_CurrentDate;
extern SaveObj *g_TodayRecordSaves[4];
extern SaveObj *g_ProfileMetaSaves[4];
extern SaveObj *g_ProfileHeaderSaves[4];
extern SlotInfo30 g_ProfileMetaCache[4];
extern DayRecordBlock g_SlotDayRecordHistory[];

extern void SudokuRecordSave_InitBuf(void *buf);
extern void ProfileMetaSave_Clear(SaveObj *obj);
extern void RankingsSave_GetTopThree(RankingsBlock *buf, s32 game, u16 *out_slots, u16 *out_scores);
extern int RankingsSave_Write(RankingsSave *obj);
extern s32 DayRecordSave_Write(SaveObj *obj, s32 slot, u16 day_idx);

void SaveSystem_ResetSlotMeta(s32 slot);
void SaveSystem_ResetSlotSudoku(s32 slot);
s32 SaveSystem_UpdateRankings(s32 slot, s32 game, u16 score);

void SaveSystem_EraseSlot(s32 slot) {
    u32 addr;
    s32 r1, r2;
    s32 i;
    RankingsBlock *rb;

    SaveSystem_CheckCardAlive();
    addr = (u32)(slot << 15) + 0x100;
    MI_CpuFill8(g_ProfileHeaderSaves[slot]->buf, 0, 0x10);
    CARD_LockBackup(g_CardBackupLockId);
    r1 = CARDi_WriteBackup(addr, g_ProfileHeaderSaves[slot]->buf, 0x10, 0, 0, 0);
    r2 = CARDi_WriteBackup(addr + 0x20000, g_ProfileHeaderSaves[slot]->buf, 0x10, 0, 0, 0);
    CARD_UnlockBackup(g_CardBackupLockId);
    if (r1 == 0 && r2 == 0) {
        SaveSystem_ShowFatalError(1);
    }

    g_ProfileSlotExists[slot] = 0;
    rb = g_RankingsSave->buf;
    for (i = 0; i < 15; i++) {
        s32 j;
        for (j = 0; j < 3; j++) {
            rb->scores[i][slot][j] = 0;
        }
        rb->counts[i][slot] = 0;
    }
    RankingsSave_Write(g_RankingsSave);
    SaveSystem_ResetSlotMeta(slot);
    SaveSystem_ResetSlotSudoku(slot);
}

void SaveSystem_ResetSlotMeta(s32 slot) {
    void *tmp = AppHeap_AllocArray(0x10);
    MI_CpuFill8(tmp, 0, 0x10);
    SaveSystem_WriteRaw((u32)(slot << 15) + 0x180, tmp, 0x10);
    AppHeap_FreeArray(tmp);
    g_ProfileMetaValidFlags[slot] = 0;
    g_TodayRecordHistoryIdx = 0;
    g_ProfileDaysPlayed[slot] = 0;
    ProfileMetaSave_Clear(g_ProfileMetaSaves[slot]);
    MI_CpuFill8(&g_ProfileMetaCache[slot], 0, 0x30);
    g_ProfileMetaCache[slot].flag_1a = 0xff;
}

void SaveSystem_ResetSlotSudoku(s32 slot) {
    u8 buf1[0x228];
    u8 buf2[0x1a4];
    u32 base;
    s32 i;

    SudokuRecordSave_InitBuf(buf1);
    base = (u32)(slot << 15);
    SaveSystem_WriteRaw(base + 0x7400, buf1, 0x228);
    SaveSystem_WriteRaw(base + 0x27400, buf1, 0x228);
    MI_CpuFill8(buf2, 0, 0x1a4);
    *(u16 *)(buf2 + 6) = 0xffff;
    {
        u32 a1 = base + 0x7800;
        u32 a2 = base + 0x27800;
        for (i = 0; i < 4; i++) {
            SaveSystem_WriteRaw(a1, buf2, 0x1a4);
            SaveSystem_WriteRaw(a2, buf2, 0x1a4);
            a1 += 0x200;
            a2 += 0x200;
        }
    }
}

s32 SaveSystem_RecordGameScore(s32 slot, s32 game, u16 score, s32 mark_played, s32 extra) {
    u16 day_idx = g_TodayRecordHistoryIdx;
    s32 rank = 0;
    u16 capped = score;

    g_LastSavedGameId = (u16)game;
    if (slot >= 4) {
        return 0;
    }
    if (score > 0xfff0) {
        capped = 0xfff0;
    }
    if (game <= 9) {
        if (((u16 *)g_TodayRecordSaves[slot]->buf)[game] == 0) {
            rank = SaveSystem_UpdateRankings(slot, game, capped);
        }
    } else {
        if (game == 14) {
            *(u16 *)(g_ProfileMetaSaves[slot]->buf + 0x10) += 1;
        }
        rank = SaveSystem_UpdateRankings(slot, game, capped);
    }

    if (mark_played != 0) {
        u8 *ebuf = g_ProfileMetaSaves[slot]->buf;
        u32 mask = 1 << game;
        if ((*(u16 *)(ebuf + 6) & mask) == 0) {
            *(u16 *)(ebuf + 6) |= mask;
        }
    }

    if (((u16 *)g_TodayRecordSaves[slot]->buf)[game] == 0) {
        if (game == 9) {
            g_ProfileMetaSaves[slot]->buf[0x20] = (u8)score;
            g_ProfileMetaSaves[slot]->buf[0x21] = (u8)g_CurrentDate.year;
            g_ProfileMetaSaves[slot]->buf[0x22] = (u8)g_CurrentDate.month;
            g_ProfileMetaSaves[slot]->buf[0x23] = (u8)g_CurrentDate.day;
        }
        if (game <= 9 && mark_played != 0) {
            ((u16 *)g_TodayRecordSaves[slot]->buf)[game] = (u16)(capped + 1);
            *(u16 *)(g_ProfileMetaSaves[slot]->buf + 4) = g_ProfileDaysPlayed[slot];
            if (DayRecordSave_Write(g_TodayRecordSaves[slot], slot, day_idx) != 3) {
                return rank;
            }
        }
        MI_CpuCopy8(g_TodayRecordSaves[slot]->buf, &g_SlotDayRecordHistory[day_idx], 0x20);
        {
            u16 new_flags;
            u8 *ebuf = g_ProfileMetaSaves[slot]->buf;
            u16 flags = *(u16 *)(ebuf + 0x14);
            new_flags = flags;
            if (game == 1) {
                if (capped < 0x1518) {
                    new_flags |= 0x10;
                }
                if (capped < 0x12c0 && extra != 0) {
                    new_flags |= 0x20;
                }
            }
            if (new_flags != flags) {
                *(u16 *)(ebuf + 0x14) = new_flags;
            }
        }
    }
    SaveSystem_FlushSlotMeta(slot);
    return rank;
}

s32 SaveSystem_IsFeatureUnlocked(s32 slot, s32 bit) {
    u16 mask = *(u16 *)(g_ProfileMetaSaves[slot]->buf + 0x14);
    if ((mask & (1 << bit)) == 0) {
        return 0;
    }
    return 1;
}

s32 SaveSystem_UpdateRankings(s32 slot, s32 game, u16 score) {
    s32 asc;
    s32 pos;
    s32 i;
    RankingsBlock *rb;
    u16 out_slots[3];
    u16 out_scores[3];
    s32 global_rank;
    s32 seen;

    switch (game) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 5:
    case 6:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
        asc = 1;
        break;
    case 4:
    case 7:
    case 8:
    case 14:
        asc = 0;
        break;
    }

    i = 0;
    rb = g_RankingsSave->buf;
    pos = rb->counts[game][slot];
    for (; i < rb->counts[game][slot]; i++) {
        s32 better;
        if (asc != 0) {
            better = (score < rb->scores[game][slot][i]);
        } else {
            better = (score > rb->scores[game][slot][i]);
        }
        if (better) {
            pos = i;
            break;
        }
    }

    if (pos < 3) {
        s32 j;
        for (j = 1; j >= pos; j--) {
            rb->scores[game][slot][j + 1] = rb->scores[game][slot][j];
        }
        rb->scores[game][slot][pos] = score;
        {
            s32 n = rb->counts[game][slot] + 1;
            if (n >= 3) {
                n = 3;
            }
            rb->counts[game][slot] = (u8)n;
        }
        RankingsSave_Write(g_RankingsSave);
    }

    RankingsSave_GetTopThree(g_RankingsSave->buf, game, out_slots, out_scores);
    global_rank = 0;
    seen = 0;
    for (i = 0; i < 3; i++) {
        if (slot + 1 == out_slots[i]) {
            seen++;
            if (seen == pos + 1) {
                global_rank = i + 1;
                break;
            }
        }
    }

    return global_rank | ((pos == 0) ? 0x10 : 0);
}
