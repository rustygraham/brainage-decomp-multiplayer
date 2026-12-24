#include "game/menus.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/doc_dialog.h"
#include "game/text_engine.h"
#include "sdk/nitro.h"
#include "game/scene_ids.h"
#include "game/sudoku.h"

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
    u8 pad_00[6];
    u16 f_06;
} GlobalBInner;

typedef struct {
    GlobalBInner *f_00;
} GlobalB;

typedef struct {
    s32 field_00;
    s32 difficulty_04;
    u8 pad_08[0x1e4];
    s32 count_1ec;
} PuzzleList;

extern void SudokuPuzzleList_FreeGlobal(void);
extern PuzzleList *g_SudokuPuzzleList;
extern GlobalB *g_SudokuSuspendSave;
extern u8 data_020cb8a0[];
extern u8 data_020cb8c8[];
extern u8 data_020cb8f0[];
extern u8 data_020cb910[];
extern u8 data_020cb938[];
extern u8 data_020cb958[];
extern u8 data_020cb978[];
extern u8 data_020cb9a0[];
extern u8 data_020cb9c8[];
extern u8 data_020cb9e4[];
extern u8 data_020cba00[];
extern void *DocDialog_Create(void *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern void *TextMgr_Create(void *m, s32 a1, s32 a2, s32 a3, void *b1, void *b2, s32 b3, s32 c1, s32 c2, const void *path);
void SudokuSelect_LoadPage(SudokuSelectScene *s, s32 page);
extern void *g_SudokuRecordSave;
extern u8 *g_DlSudokuSaveData;
extern s32 g_KawashimaPendingGuideId;
extern SudokuRecord SudokuRecordSave_GetRecord(const void *m, s32 idx);
extern s32 SudokuPuzzleList_GetEntryMode(void *p, s32 idx);
extern s32 SudokuPuzzleList_GetEntryId(void *p, s32 idx);
extern s32 SudokuPuzzleList_GetEntryRecordIdx(void *p, s32 idx);
extern void SudokuPuzzleList_SelectIndex(void *p, s32 idx);
extern void DocDialog_SetIntArg(DocDialog *s, s32 idx, s32 val, s32 pad);
void SudokuSelect_RenderSprites(SudokuSelectScene *s);

/* --- sudoku_select_create.c --- */
static inline void del_7b76c(void *p) {
    if (p != 0) {
        DocDialog_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

static inline void next_state(MenuSceneBase *s) {
    s->state_6b4++;
    s->frame_6b8 = -1;
    s->f6bc = 0;
    s->f6c0 = 0;
}
MenuSceneBase *SudokuSelect_Create(MenuSceneBase *s) {
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->sub_290);
    return s;
}

/* --- sudoku_select_destroy.c --- */
void *SudokuSelect_Destroy(SudokuSelectScene *s) {
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    if (s->docDialog != 0) {
        void *d = s->docDialog;
        DocDialog_Destroy(d);
        AppHeap_FreeObj(d);
    }
    if (s->textMgr != 0) {
        void *t = s->textMgr;
        TextMgr_Destroy(t);
        AppHeap_FreeObj(t);
    }
    if (s->needSave) {
        SudokuPuzzleList_FreeGlobal();
    }
    TouchBtnMgr_Destroy(s->btnMgr);
    SpriteGroup_Destroy(s);
    return s;
}

