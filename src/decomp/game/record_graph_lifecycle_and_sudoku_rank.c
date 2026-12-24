#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/save_system.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u32 flags : 2;
    u32 mode : 2;
    u32 score : 28;
} RecordEntry;

typedef struct {
    u8 *buf;
} SaveSlotData;

typedef struct {
    u8 pad0[0x290];
    u8 sub_290[0x44c];
    void *obj_6dc;
} Obj2B128;

typedef struct {
    s32 f00;
    s32 f04;
} StateDa378;

extern StateDa378 *g_SudokuPuzzleList;
extern SaveSlotData *g_SudokuRecordSave;
extern void *g_DlSudokuSaveData;
extern SaveSlotData *g_ProfileHeaderSaves[4];

extern u8 DlSudokuSave_HasHardPuzzle(void *p);
extern RecordEntry SudokuRecordSave_GetRecord(SaveSlotData *s, s32 idx);
extern void SudokuRecordSave_Clear(SaveSlotData *s);
extern int SudokuRecordSave_Write(SaveSlotData *s, s32 slot);
extern s32 SudokuRecordSave_Load(SaveSlotData *s, s32 slot);
extern int SudokuRecordSave_Destroy(SaveSlotData *s);
extern int SudokuRecordSave_Create(SaveSlotData *s);
extern s32 SudokuRecord_Compare(RecordEntry *a, RecordEntry *b);
extern int RecordGraph_Destroy(void *p);
extern void *RecordGraph_Create(void *p);
extern s32 SudokuPuzzleList_GetCurrentRecordIdx(StateDa378 *p);

static inline RecordEntry get_rec(SaveSlotData *s, s32 idx) {
    return SudokuRecordSave_GetRecord(s, idx);
}

static inline void del_38aa4(void *p) {
    if (p != 0) {
        RecordGraph_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

s32 Sudoku_CheckHardModeUnlock(u32 score) {
    s32 ret = 0;
    SaveSlotData *s = g_SudokuRecordSave;
    if (g_SudokuPuzzleList->f00 != 2 && g_SudokuPuzzleList->f04 == 2) {
        if ((s->buf[2] ? 1 : 0) == 0) {
            if (score < 0xd32cU) {
                ret = 1;
            } else {
                s32 all_three = 1;
                s32 i;
                for (i = 0x2c; i < 0x50; i++) {
                    if (SudokuRecordSave_GetRecord(s, i).flags != 3) {
                        all_three = 0;
                        break;
                    }
                }
                if (all_three != 0) {
                    ret = 2;
                }
            }
        }
        if (ret != 0) {
            s->buf[2] = 1;
        }
    }
    if (ret != 0) {
        SudokuRecordSave_Write(s, g_ActiveSaveSlot);
    }
    return ret;
}

s32 Sudoku_CompareScoreAgainstSlots(u32 score) {
    s32 idx = SudokuPuzzleList_GetCurrentRecordIdx(g_SudokuPuzzleList);
    if (idx >= 0) {
        RecordEntry records[4];
        SaveSlotData tmp;
        RecordEntry cur;
        s32 i;
        s32 slot = g_ActiveSaveSlot;
        for (i = 0; i < 4; i++) {
            if (i == slot) {
                records[i] = get_rec(g_SudokuRecordSave, idx);
            } else {
                SudokuRecordSave_Create(&tmp);
                if (SudokuRecordSave_Load(&tmp, i) != 0 || g_ProfileHeaderSaves[i]->buf[7] != 1) {
                    SudokuRecordSave_Clear(&tmp);
                    tmp.buf[2] = DlSudokuSave_HasHardPuzzle(g_DlSudokuSaveData);
                }
                records[i] = get_rec(&tmp, idx);
                SudokuRecordSave_Destroy(&tmp);
            }
        }
        cur.flags = 3;
        cur.mode = g_SudokuPuzzleList->f00;
        cur.score = score;
        if (SudokuRecord_Compare(&cur, &records[slot]) < 0) {
            return 2;
        }
        {
            s32 j;
            for (j = 0; j < 4; j++) {
                if (SudokuRecord_Compare(&cur, &records[j]) < 0) {
                    return 1;
                }
            }
        }
        return 0;
    }
    return 2;
}

Obj2B128 *RecordGraphScene_Create(Obj2B128 *s) {
    void *p;
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->sub_290);
    p = AppHeap_AllocObj(0xa70);
    if (p != 0) {
        p = RecordGraph_Create(p);
    }
    s->obj_6dc = p;
    return s;
}

Obj2B128 *RecordGraphScene_Destroy(Obj2B128 *s) {
    del_38aa4(s->obj_6dc);
    TouchBtnMgr_Destroy(s->sub_290);
    SpriteGroup_Destroy(s);
    return s;
}
