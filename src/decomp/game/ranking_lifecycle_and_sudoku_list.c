#include "sdk/nitro.h"
#include "game/sudoku.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/doc_dialog.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 base[0x290];
    u8 btn_mgr[0x444];
    u8 sub_6d4[0x104];
    void *obj_7d8;
} SudokuMenuScene;

extern const char data_020cb50c[];
extern const char data_020cb534[];
extern const char data_020cb55c[];
extern const char data_020cb584[];
extern u8 *g_DlSudokuSaveData;

extern void DC_FlushAll(void);
extern void SudokuPuzzleList_SelectIndex(SudokuPuzzleList *p, s32 idx);
extern void FileLoader_ReadSlice(const char *path, u32 off, void *dst, u32 sz);
extern int ScoreBoard_Destroy(void *sub);
extern void ScoreBoard_Construct(void *sub);

void SudokuPuzzleList_SelectIndex(SudokuPuzzleList *p, s32 idx) {
    p->curIdx = idx;
    if (p->curIdx >= 0 && p->curIdx < p->count && p->entries[p->curIdx].id != 0xffff) {
        MI_CpuFill8(&p->puzzleBuf, 0, 0x5c);
        if (p->entries[p->curIdx].srcType == 0) {
            const char *path;
            DC_FlushAll();
            switch (p->difficulty) {
            case 0: path = data_020cb50c; break;
            case 1: path = data_020cb534; break;
            case 2: path = data_020cb55c; break;
            case 3: path = data_020cb584; break;
            }
            FileLoader_ReadSlice(path, p->entries[p->curIdx].dataIdx * 0x5cu, &p->puzzleBuf, 0x5c);
        } else if (p->entries[p->curIdx].srcType == 1) {
            MI_CpuCopy8(&g_DlSudokuSaveData[p->entries[p->curIdx].dataIdx * 0x5c], &p->puzzleBuf, 0x5c);
        }
        p->curMode = p->entries[p->curIdx].cleared;
    }
    p->isResume = 0;
    p->useHints = 0;
}

s32 SudokuPuzzleList_GetEntryRecordIdx(SudokuPuzzleList *p, s32 idx) {
    if (idx >= 0 && idx < p->count && p->entries[idx].id != 0xffff) {
        return (p->entries[idx].record != 0xffff) ? p->entries[idx].record : -1;
    }
    return -1;
}

s32 SudokuPuzzleList_GetEntryId(SudokuPuzzleList *p, s32 idx) {
    if (idx >= 0 && idx < p->count && p->entries[idx].id != 0xffff) {
        return p->entries[idx].id;
    }
    return -1;
}

s32 SudokuPuzzleList_GetEntryMode(SudokuPuzzleList *p, s32 idx) {
    if (idx >= 0 && idx < p->count && p->entries[idx].id != 0xffff) {
        return p->entries[idx].cleared;
    }
    return -1;
}

s32 SudokuPuzzleList_SelectById(SudokuPuzzleList *p, s32 id) {
    s32 i;
    for (i = 0; i < p->count; i++) {
        if (id == p->entries[i].id) {
            SudokuPuzzleList_SelectIndex(p, i);
            return 1;
        }
    }
    SudokuPuzzleList_SelectIndex(p, -1);
    return 0;
}

s32 SudokuPuzzleList_GetCurrentPuzzleId(SudokuPuzzleList *p) {
    if (p->curIdx >= 0 && p->curIdx < p->count && p->entries[p->curIdx].id != 0xffff) {
        return p->entries[p->curIdx].id;
    }
    return -1;
}

s32 SudokuPuzzleList_GetCurrentRecordIdx(SudokuPuzzleList *p) {
    if (p->curIdx >= 0 && p->curIdx < p->count && p->entries[p->curIdx].id != 0xffff) {
        return (p->entries[p->curIdx].record != 0xffff) ? p->entries[p->curIdx].record : -1;
    }
    return -1;
}

void SudokuPuzzleList_SetAssistMode(SudokuPuzzleList *p, u32 val) {
    if (p->curIdx < 0 || p->curIdx >= p->count) {
        return;
    }
    if (p->entries[p->curIdx].cleared != 0) {
        return;
    }
    if (val <= 1u) {
        p->curMode = (s32)val;
    }
}

SudokuMenuScene *RankingScene_Create(SudokuMenuScene *s) {
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->btn_mgr);
    ScoreBoard_Construct(s->sub_6d4);
    return s;
}

static inline void del_obj(void *p) {
    if (p != 0) {
        DocDialog_Destroy(p);
        AppHeap_FreeObj(p);
    }
}
SudokuMenuScene *RankingScene_Destroy(SudokuMenuScene *s) {
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    del_obj(s->obj_7d8);
    ScoreBoard_Destroy(s->sub_6d4);
    TouchBtnMgr_Destroy(s->btn_mgr);
    SpriteGroup_Destroy(s);
    return s;
}
