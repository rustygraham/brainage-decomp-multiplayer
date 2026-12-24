#include "game/doc_dialog.h"
#include "game/scene_ids.h"
#include "game/menus.h"
#include "game/sudoku.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/text_engine.h"
#include "sdk/nitro.h"
#include "game/recognition.h"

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
    s32 field_00;
    s32 difficulty_04;
    u8 pad_08[0x1e4];
    s32 count_1ec;
} PuzzleList;

typedef struct SaveMgr {
    SudokuSuspendSlot *cur;
} SaveMgr;

extern SudokuPuzzleList *g_SudokuPuzzleList;
extern void *g_SudokuRecordSave;
extern u8 *g_DlSudokuSaveData;
extern s32 g_KawashimaPendingGuideId;
extern SudokuRecord SudokuRecordSave_GetRecord(const void *m, s32 idx);
extern s32 SudokuPuzzleList_GetEntryMode(void *p, s32 idx);
extern s32 SudokuPuzzleList_GetEntryId(void *p, s32 idx);
extern s32 SudokuPuzzleList_GetEntryRecordIdx(void *p, s32 idx);
extern void SudokuPuzzleList_SelectIndex(void *p, s32 idx);
extern void DocDialog_SetIntArg(DocDialog *s, s32 idx, s32 val, s32 pad);
void SudokuSelect_LoadPage(SudokuSelectScene *s, s32 page);
void SudokuSelect_RenderSprites(SudokuSelectScene *s);
extern void *data_020cb504;
extern SaveMgr *g_SudokuSuspendSave;
extern void *g_ActiveSaveSlot;
extern void SudokuSuspendSave_Clear(SaveMgr *mgr);
extern int SudokuSuspendSave_Write(SaveMgr *mgr, void *a1);
extern u32 SudokuPuzzleList_GetCurrentPuzzleId(SudokuPuzzleList *p);
extern void SudokuBoard_DeserializeProgress(SudokuBoard *board, const u8 *src);
extern void SudokuBoard_SerializeProgress(SudokuBoard *board, u8 *dst);
SudokuCell *SudokuBoard_GetCell(SudokuBoard *board, s8 r, s8 c);
void SudokuBoard_InitFromPuzzle(SudokuBoard *board, void *text_mgr, const u8 *sol, const u8 *giv);
SudokuBoard *SudokuBoard_Destroy(SudokuBoard *board);
SudokuBoard *SudokuBoard_Construct(SudokuBoard *board);
void SudokuCell_DrawMiniMap(SudokuCell *cell, void *text_mgr);
void SudokuCell_Destroy(void *sub);
void SudokuCell_Construct(void *sub);
void SudokuScene_RestoreSuspendSave(SudokuScene *s);
extern void TextMgr_ClearRect(TextMgr *m, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6);
extern void TextMgr_SetWindowFont(TextMgr *m, s32 a1, s32 a2, s32 a3);
extern int sprintf(char *, const char *, ...);
extern char data_020cb898[];
extern char data_020cb89c[];
extern void MwRt_DestroyArray(void *arr, int count, int size, void *dtor);
extern void MwRt_ConstructArray(void *arr, int count, int size, void *ctor, void *dtor);
s32 SudokuBoard_IsBoxValid(SudokuBoard *b, s32 br, s32 bc);
s32 SudokuBoard_IsRowValid(SudokuBoard *b, s32 r);
s32 SudokuBoard_IsColValid(SudokuBoard *b, s32 c);
void SudokuBoard_NoOp(SudokuBoard *b);
s32 SudokuCell_Equals(SudokuCell *dst, SudokuCell *src);
SudokuCell *SudokuCell_Copy(SudokuCell *dst, SudokuCell *src);
void SudokuCell_Init(SudokuCell *cell, void *b, s8 row, s8 col, u8 a4, u8 a5);

/* --- sudoku_select_update.c --- */
void SudokuSelect_Update(SudokuSelectScene *s) {
    DocDialog_Update(s->docDialog);
    if (s->animNext > 0) {
        s->animNext--;
    }
    if (s->animPrev > 0) {
        s->animPrev--;
    }
    SudokuSelect_RenderSprites(s);

    switch ((int)(s->state)) {
    case 0:
        if (s->timer == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = g_FadeNextMode;
                g_FadeDirection = 1;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            switch ((int)(g_FadeMode == 0)) {
            default:
                s->state = 1;
                s->timer = -1;
                break;
            case 0:
                break;
            }
        }
        break;
    case 1: {
        s32 btn = TouchBtnMgr_Update(s->btnMgr);
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
            switch (btn) {
            case 0:
                if (s->sel >= 0) {
                    PuzzleList *pl;
                    s32 id;
                    g_LastGameSceneId = SCENE_SUDOKU_PLAY;
                    pl = (PuzzleList *)g_SudokuPuzzleList;
                    SudokuPuzzleList_SelectIndex(pl, s->sel);
                    id = SudokuPuzzleList_GetEntryId(pl, s->sel);
                    if (s->suspendPuzzleId >= 0) {
                        if (id == s->suspendPuzzleId) {
                            s->nextScene = 0x83;
                        } else {
                            s->nextScene = 0x84;
                        }
                        if (pl->field_00 == 2) {
                            g_KawashimaPendingGuideId = 0x43;
                        } else {
                            g_KawashimaPendingGuideId = 0x80;
                        }
                    } else {
                        if (pl->field_00 == 2) {
                            s->nextScene = 0x43;
                        } else {
                            s->nextScene = 0x80;
                        }
                    }
                    s->animStart = 0x14;
                    Audio_PlaySfx(0x13);
                    if (s->nextScene == 0x43) {
                        Audio_StopBgm(0x28);
                    }
                }
                break;
            case 1:
                s->nextScene = 0x7c;
                s->animBack = 0x14;
                g_PlayMode = PLAY_MODE_SUDOKU;
                Audio_PlaySfx(0);
                s->needSave = 1;
                break;
            case 2:
                if (s->hasNext) {
                    SudokuSelect_LoadPage(s, s->page + 1);
                    s->animNext = 0x14;
                    Audio_PlaySfx(0x3e);
                }
                break;
            case 3:
                if (s->hasPrev) {
                    SudokuSelect_LoadPage(s, s->page - 1);
                    s->animPrev = 0x14;
                    Audio_PlaySfx(0x3f);
                }
                break;
            default:
                switch ((int)(((DocDialog *)s->docDialog)->textState == 4)) {
                default: {
                    s32 slot = btn - 4;
                    s32 idx = s->page * 20 + slot - s->colOff * 4;
                    if (slot < s->colOff * 4 || SudokuPuzzleList_GetEntryId(g_SudokuPuzzleList, idx) < 0) {
                        idx = -1;
                    }
                    if (idx >= 0) {
                        s->sel = idx;
                        if (SudokuPuzzleList_GetEntryMode(g_SudokuPuzzleList, idx) == 2) {
                            DocDialog_EnqueueMessage(s->docDialog, 0xf5);
                            DocDialog_AdvancePage(s->docDialog);
                        } else {
                            s32 rec_idx = SudokuPuzzleList_GetEntryRecordIdx(g_SudokuPuzzleList, idx);
                            if (rec_idx >= 0) {
                                SudokuRecord rec = SudokuRecordSave_GetRecord(g_SudokuRecordSave, rec_idx);
                                switch (rec.flags) {
                                case 2:
                                    DocDialog_EnqueueMessage(s->docDialog, 0xf6);
                                    DocDialog_AdvancePage(s->docDialog);
                                    break;
                                case 3: {
                                    u32 frames;
                                    u32 secs;
                                    s32 mins;
                                    u32 sec_rem;
                                    if (rec.diff == 0) {
                                        DocDialog_EnqueueMessage(s->docDialog, 0xf7);
                                    } else {
                                        DocDialog_EnqueueMessage(s->docDialog, 0xf8);
                                    }
                                    frames = rec.time;
                                    secs = frames / 60u;
                                    mins = (s32)(frames / 3600u);
                                    sec_rem = secs % 60u;
                                    if (mins >= 1000) {
                                        mins = 999;
                                        sec_rem = 59u;
                                    }
                                    DocDialog_SetIntArg(s->docDialog, 7, mins, 0);
                                    DocDialog_SetIntArg(s->docDialog, 8, (s32)sec_rem, 1);
                                    DocDialog_AdvancePage(s->docDialog);
                                    break;
                                }
                                case 1:
                                    DocDialog_EnqueueMessage(s->docDialog, 0xf9);
                                    DocDialog_AdvancePage(s->docDialog);
                                    s->sel = -1;
                                    break;
                                }
                            } else {
                                DocDialog_EnqueueMessage(s->docDialog, 0xf6);
                                DocDialog_AdvancePage(s->docDialog);
                            }
                        }
                        Audio_PlaySeq(0x21);
                    }
                    break;
                }
                case 0:
                    break;
                }
                break;
            }
            if (s->nextScene != 0) {
                s->state = 2;
                s->timer = -1;
            }
        }
        break;
    }
    case 2:
        if (s->timer > 0xf) {
            s->state = 3;
            s->timer = -1;
        }
        break;
    case 3:
        if (s->timer == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = 3;
                g_FadeDirection = 0;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            switch ((int)(g_FadeMode == 0)) {
            default:
                g_NextSceneId = s->nextScene;
                break;
            case 0:
                break;
            }
        }
        break;
    }
    SpriteGroup_FlushPanel(s, 1);
    s->timer++;
}

void SudokuSelect_RenderSprites(SudokuSelectScene *s) {
    s32 i, j;
    PuzzleList *pl;

    SpriteGroup_SelectSprite(s, 1, 1, (s->animBack > 0) ? 1 : 0);
    s->renderX = 0x100000;
    s->renderY = 0;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 1, (s->sel < 0) ? 0xa : ((s->animStart > 0) ? 3 : 2));
    s->renderX = 0x100000;
    s->renderY = 0xc0000;
    s->renderZ = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
    SpriteGroup_SubmitSprite(s);

    pl = (PuzzleList *)g_SudokuPuzzleList;
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 4; j++) {
            s32 slot = i * 4 + j;
            s32 idx = s->page * 20 + slot;
            s32 id = SudokuPuzzleList_GetEntryId(pl, idx);
            s32 icon = s->icons[slot];
            if (icon >= 0) {
                if (id >= 0) {
                    if (icon != 0x3e) {
                        if (s->sel == idx) {
                            icon += 1;
                        }
                        if (s->suspendPuzzleId == id) {
                            icon += 2;
                        }
                    }
                    SpriteGroup_SelectSprite(s, 1, 0, icon);
                } else {
                    SpriteGroup_SelectSprite(s, 1, 0, 0x40);
                }
                s->renderX = (0xcd - (i + s->colOff) * 0x25) << 12;
                s->renderY = (0x1e + j * 0x2c) << 12;
                s->renderZ = 1;
                NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
                SpriteGroup_SubmitSprite(s);
            }
        }
    }

    SpriteGroup_SelectSprite(s, 1, 0, s->hasPrev ? ((s->animPrev > 0) ? 0x42 : 0x41) : ((s->animPrev > 0) ? 0x45 : 0x46));
    s->renderX = 0x11000;
    s->renderY = 0x1e000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, s->hasNext ? ((s->animNext > 0) ? 0x44 : 0x43) : ((s->animNext > 0) ? 0x47 : 0x48));
    s->renderX = 0x11000;
    s->renderY = 0xa2000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, s->page + 0x4b);
    s->renderX = 0x11000;
    s->renderY = 0x6c000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, s->totalPages + 0x4a);
    s->renderX = 0x11000;
    s->renderY = 0x86000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, 0x49);
    s->renderX = 0x11000;
    s->renderY = 0x60000;
    SpriteGroup_SubmitSprite(s);
}

void SudokuSelect_LoadPage(SudokuSelectScene *s, s32 page) {
    s32 i;
    s32 idx;
    PuzzleList *pl = (PuzzleList *)g_SudokuPuzzleList;

    s->page = page;
    s->hasPrev = (page > 0) ? 1 : 0;
    s->hasNext = (pl->count_1ec > (s->page + 1) * 20) ? 1 : 0;

    for (i = 0; i < 20; i++) {
        idx = s->page * 20 + i;
        if (SudokuPuzzleList_GetEntryId(pl, idx) >= 0) {
            s32 rec_idx = SudokuPuzzleList_GetEntryRecordIdx(pl, idx);
            if (rec_idx >= 0) {
                SudokuRecord rec = SudokuRecordSave_GetRecord(g_SudokuRecordSave, rec_idx);
                s32 kind = SudokuPuzzleList_GetEntryMode(pl, idx);
                switch (rec.flags) {
                case 2:
                    s->icons[i] = (kind == 2) ? 0x36 : 0x2e;
                    break;
                case 3:
                    s->icons[i] = (kind == 2) ? 0x3a : 0x32;
                    break;
                case 1:
                    s->icons[i] = 0x3e;
                    break;
                }
            } else {
                s->icons[i] = 0x2e;
            }
        } else {
            s->icons[i] = -1;
        }
    }

    TextMgr_ClearWindow(s->textMgr, 0, 1);
    switch (page) {
    case 0:
    case 1:
        s->colOff = 0;
        break;
    case 2:
        s->colOff = 1;
        TextMgr_DrawMessageById(s->textMgr, 0, 0xe6, 0xc2, 8, 0, 1, 3, 0x60, 0x80);
        TextMgr_DrawString(s->textMgr, 0, g_DlSudokuSaveData + 0x5c0, 0x4c, 8, 0, 1, 3, 0x60, 0x80);
        break;
    }
}

/* --- sudoku_scene_lifecycle.c --- */
SudokuScene *SudokuScene_Create(SudokuScene *s) {
    u8 *base = (u8 *)&s->spriteGroup;
    SpriteGroup_Construct(base);
    TouchBtnMgr_Construct(base + 0x290);
    s->vtable = &data_020cb504;
    Canvas_Create(s->canvas);
    SudokuBoard_Construct(&s->board);
    TouchBtnMgr_Construct(s->btnMgr1);
    TouchBtnMgr_Construct(s->btnMgr2);
    TouchBtnMgr_Construct(s->btnMgr3);
    SudokuCell_Construct(&s->scratchCell);
    return s;
}

SudokuScene *SudokuScene_Destroy(SudokuScene *s) {
    void *p;
    s->vtable = &data_020cb504;
    SpriteGroup_UnloadSlot((u8 *)&s->spriteGroup, 0, 0);
    SpriteGroup_UnloadSlot((u8 *)&s->spriteGroup, 1, 0);
    p = s->textMgr;
    if (p != 0) {
        TextMgr_Destroy(p);
        AppHeap_FreeObj(p);
    }
    p = s->hwrMgr;
    if (p != 0) {
        HwrMgr_Destroy(p);
        AppHeap_FreeObj(p);
    }
    AppHeap_FreeArray(s->mem_11cf0);
    AppHeap_FreeArray(s->mem_11cf4);
    SudokuCell_Destroy(&s->scratchCell);
    TouchBtnMgr_Destroy(s->btnMgr3);
    TouchBtnMgr_Destroy(s->btnMgr2);
    TouchBtnMgr_Destroy(s->btnMgr1);
    SudokuBoard_Destroy(&s->board);
    Canvas_Destroy(s->canvas);
    TouchBtnMgr_Destroy(s->btnMgr);
    SpriteGroup_Destroy((u8 *)&s->spriteGroup);
    return s;
}

SudokuScene *SudokuScene_DeletingDestructor(SudokuScene *s) {
    void *p;
    s->vtable = &data_020cb504;
    SpriteGroup_UnloadSlot((u8 *)&s->spriteGroup, 0, 0);
    SpriteGroup_UnloadSlot((u8 *)&s->spriteGroup, 1, 0);
    p = s->textMgr;
    if (p != 0) {
        TextMgr_Destroy(p);
        AppHeap_FreeObj(p);
    }
    p = s->hwrMgr;
    if (p != 0) {
        HwrMgr_Destroy(p);
        AppHeap_FreeObj(p);
    }
    AppHeap_FreeArray(s->mem_11cf0);
    AppHeap_FreeArray(s->mem_11cf4);
    SudokuCell_Destroy(&s->scratchCell);
    TouchBtnMgr_Destroy(s->btnMgr3);
    TouchBtnMgr_Destroy(s->btnMgr2);
    TouchBtnMgr_Destroy(s->btnMgr1);
    SudokuBoard_Destroy(&s->board);
    Canvas_Destroy(s->canvas);
    TouchBtnMgr_Destroy(s->btnMgr);
    SpriteGroup_Destroy((u8 *)&s->spriteGroup);
    AppHeap_FreeObj(s);
    return s;
}

void SudokuScene_LoadBoard(SudokuScene *s) {
    SudokuPuzzleList *p = g_SudokuPuzzleList;
    s->puzzleIdx = SudokuPuzzleList_GetCurrentPuzzleId(p);
    switch (s->mode) {
    case 0:
        SudokuBoard_InitFromPuzzle(&s->board, s->textMgr, p->puzzleBuf.solution, 0);
        break;
    case 1:
    case 2:
        SudokuBoard_InitFromPuzzle(&s->board, s->textMgr, p->puzzleBuf.solution, p->puzzleBuf.clues);
        break;
    }
    if (p->isResume != 0) {
        SudokuScene_RestoreSuspendSave(s);
    } else if (g_AppMode == APP_MODE_DAILY_TRAINING) {
        SaveMgr *mgr = g_SudokuSuspendSave;
        if (mgr->cur->puzzleId != 0xffff) {
            SudokuSuspendSave_Clear(mgr);
            SudokuSuspendSave_Write(mgr, g_ActiveSaveSlot);
        }
    }
}

void SudokuScene_WriteSuspendSave(SudokuScene *s) {
    SudokuSuspendSlot *slot = g_SudokuSuspendSave->cur;
    MI_CpuFill8(slot, 0, 0x1a4);
    slot->puzzleId = 0xffff;
    slot->mode = (u8)s->mode;
    slot->difficulty = (u8)g_SudokuPuzzleList->difficulty;
    slot->puzzleId = (u16)s->puzzleIdx;
    slot->timer = s->timer;
    slot->mistakes = (u8)s->mistakes;
    SudokuBoard_SerializeProgress(&s->board, slot->boardData);
    SudokuSuspendSave_Write(g_SudokuSuspendSave, g_ActiveSaveSlot);
}

void SudokuScene_RestoreSuspendSave(SudokuScene *s) {
    SudokuSuspendSlot *slot = g_SudokuSuspendSave->cur;
    s32 r, c;
    if (slot->puzzleId == 0xffff) {
        return;
    }
    if (slot->mode != s->mode) {
        return;
    }
    if (slot->puzzleId != s->puzzleIdx) {
        return;
    }
    s->timer = slot->timer;
    s->mistakes = slot->mistakes;
    SudokuBoard_DeserializeProgress(&s->board, slot->boardData);
    for (r = 0; r < 9; r++) {
        for (c = 0; c < 9; c++) {
            SudokuCell_DrawMiniMap(SudokuBoard_GetCell(&s->board, (s8)r, (s8)c), s->textMgr);
        }
    }
}

void SudokuCell_Construct(void *sub) {
}

void SudokuCell_Destroy(void *sub) {
}

void SudokuCell_Init(SudokuCell *c, void *board, s8 row, s8 col, u8 digit, u8 given) {
    s32 i, j;
    c->board = board;
    c->row = row;
    c->col = col;
    c->miniMapX = (u8)((0xc8 - col * 20) - (col / 3) * 2);
    c->miniMapY = (u8)((row * 20 + 4) + (row / 3) * 2);
    c->val = digit;
    c->answer = given;
    if (digit != 0) {
        c->state = 0;
    } else {
        c->state = 3;
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            c->memo[i][j] = 0;
        }
    }
}

/* --- sudoku_cell_minimap.c --- */
void SudokuCell_DrawMiniMap(SudokuCell *t, void *m_arg) {
    TextMgr *m = (TextMgr *)m_arg;
    char buf[2]; char buf2[2];
    s32 i, j, x, y, z;
    TextMgr_ClearRect(m, 0, t->miniMapX, t->miniMapY, 20, 20, 1);
    switch (t->state) {
    case 0:
    case 1:
        TextMgr_SetWindowFont(m, 0, 0, 1);
        sprintf(buf, data_020cb898, t->val);
        x = t->miniMapX; z = x - 1; y = t->miniMapY + 5; if (t->val == 1) y += 2; TextMgr_DrawString(m, 0, buf, z, y, t->state == 0, 1, 1, 0x60, 0x80);
        break;
    case 2:
        TextMgr_SetWindowFont(m, 0, 1, 1);
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                if (t->memo[i][j] != 0) {
                    sprintf(buf2, data_020cb89c, t->memo[i][j]);
                    TextMgr_DrawString(m, 0, buf2, t->miniMapX + 2 + i * 6, t->miniMapY + 1 + j * 6, 0, 1, 1, 0x60, 0x80);
                }
            }
        }
        break;
    }
}

/* --- sudoku_cell_logic.c --- */
void SudokuCell_SetValue(SudokuCell *c, u8 v) {
    if (c->state != 0) {
        int i, j;
        c->val = v;
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                c->memo[i][j] = 0;
            }
        }
        c->state = 1;
    }
}

void SudokuCell_SetMemo(SudokuCell *c, u8 v, int r, int col) {
    if (c->state == 0) {
        return;
    }
    if (v >= 1 && v <= 9) {
        c->val = 0;
        c->memo[r][col] = v;
        c->state = 2;
    } else if (v == 0 && c->state != 1) {
        BOOL empty = 1;
        int i, j;
        c->val = 0;
        c->memo[r][col] = 0;
        for (i = 0; empty && i < 3; i++) {
            for (j = 0; empty && j < 3; j++) {
                if (c->memo[i][j] != 0) {
                    empty = 0;
                }
            }
        }
        if (empty) {
            c->state = 3;
        }
    }
}

void SudokuCell_Clear(SudokuCell *c) {
    if (c->state != 0) {
        int i, j;
        c->val = 0;
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                c->memo[i][j] = 0;
            }
        }
        c->state = 3;
    }
}

void SudokuCell_OnClearHook(void *unused) {
    (void)unused;
}

u8 SudokuCell_GetValue(SudokuCell *c) {
    switch (c->state) {
    case 0:
    case 1:
        return c->val;
    default:
        return 0;
    }
}

u8 SudokuCell_GetMemo(SudokuCell *c, int r, int col) {
    switch (c->state) {
    case 2:
        return c->memo[r][col];
    default:
        return 0;
    }
}

SudokuCell *SudokuCell_Copy(SudokuCell *dst, SudokuCell *src) {
    int i, j;
    dst->state = src->state;
    dst->board = src->board;
    dst->row = src->row;
    dst->col = src->col;
    dst->miniMapX = src->miniMapX;
    dst->miniMapY = src->miniMapY;
    dst->val = src->val;
    dst->answer = src->answer;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            dst->memo[i][j] = src->memo[i][j];
        }
    }
    return dst;
}

BOOL SudokuCell_Equals(SudokuCell *a, SudokuCell *b) {
    int i, j;
    if (a->state != b->state) return 0;
    if (a->row != b->row) return 0;
    if (a->col != b->col) return 0;
    if (a->val != b->val) return 0;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            if (a->memo[i][j] != b->memo[i][j]) return 0;
        }
    }
    return 1;
}

BOOL SudokuCell_IsWrong(SudokuCell *c) {
    return (c->val != 0 && c->answer != 0 && c->val != c->answer);
}

void SudokuCell_RevealHint(SudokuCell *c) {
    if (c->answer != 0 && c->state == 3) {
        int i, j;
        c->state = 0;
        c->val = c->answer;
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                c->memo[i][j] = 0;
            }
        }
    }
}

SudokuBoard *SudokuBoard_Construct(SudokuBoard *b) {
    MwRt_ConstructArray(b->cells, 0x51, 0x18, (void *)SudokuCell_Construct, (void *)SudokuCell_Destroy);
    SudokuCell_Construct(&b->undoCell);
    return b;
}

SudokuBoard *SudokuBoard_Destroy(SudokuBoard *b) {
    SudokuCell_Destroy(&b->undoCell);
    MwRt_DestroyArray(b->cells, 0x51, 0x18, (void *)SudokuCell_Destroy);
    return b;
}

/* --- sudoku_board_logic.c --- */
void SudokuBoard_InitFromPuzzle(SudokuBoard *b, void *a1, const u8 *sol, const u8 *giv) {
    s32 has_giv = (giv != 0);
    s32 r, c;
    for (r = 0; r < 9; r++) {
        for (c = 0; c < 9; c++) {
            s32 idx = r * 9 + c;
            s8 sv, gv;
            if ((idx % 2) == 0) {
                sv = (s8)(sol[idx / 2] >> 4);
                gv = (s8)(has_giv ? (giv[idx / 2] >> 4) : 0);
            } else {
                sv = (s8)(sol[idx / 2] & 0xf);
                gv = (s8)(has_giv ? (giv[idx / 2] & 0xf) : 0);
            }
            SudokuCell_Init(&b->cells[r][c], b, (s8)r, (s8)c, (u8)sv, (u8)gv);
            SudokuCell_DrawMiniMap(&b->cells[r][c], a1);
        }
    }
    SudokuCell_Init(&b->undoCell, b, -1, -1, 0, 0);
    b->dirty = 1;
    SudokuBoard_NoOp(b);
}

SudokuCell *SudokuBoard_GetCell(SudokuBoard *b, s8 r, s8 c) {
    if (r >= 0 && r < 9 && c >= 0 && c < 9) {
        return &b->cells[r][c];
    }
    return 0;
}

SudokuCell *SudokuBoard_GetCellAtScreenPos(SudokuBoard *b, s32 x, s32 y) {
    s32 col, row;
    if (x >= 0x24 && x < 0x60) {
        col = 8 - (x - 0x24) / 20;
    } else if (x >= 0x62 && x < 0x9e) {
        col = 5 - (x - 0x62) / 20;
    } else if (x >= 0xa0 && x < 0xdc) {
        col = 2 - (x - 0xa0) / 20;
    } else {
        return 0;
    }
    if (y >= 4 && y < 0x40) {
        row = (y - 4) / 20;
    } else if (y >= 0x42 && y < 0x7e) {
        row = (y - 0x42) / 20 + 3;
    } else if (y >= 0x80 && y < 0xbc) {
        row = (y - 0x80) / 20 + 6;
    } else {
        return 0;
    }
    return &b->cells[row][col];
}

s32 SudokuBoard_IsSolved(SudokuBoard *b) {
    s32 i, j, k;
    for (i = 0; i < 9; i++) {
        if (!SudokuBoard_IsColValid(b, i)) {
            return 0;
        }
    }
    for (i = 0; i < 9; i++) {
        if (!SudokuBoard_IsRowValid(b, i)) {
            return 0;
        }
    }
    for (j = 0; j < 3; j++) {
        for (k = 0; k < 3; k++) {
            if (!SudokuBoard_IsBoxValid(b, j, k)) {
                return 0;
            }
        }
    }
    return 1;
}

s32 SudokuBoard_IsColValid(SudokuBoard *b, s32 c) {
    u8 seen[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    s32 r;
    for (r = 0; r < 9; r++) {
        u32 st = b->cells[r][c].state;
        if (st == 0 || st == 1) {
            u8 d = b->cells[r][c].val;
            if (seen[d - 1] != 0) {
                return 0;
            }
            seen[d - 1] = 1;
        } else {
            return 0;
        }
    }
    return 1;
}

s32 SudokuBoard_IsRowValid(SudokuBoard *b, s32 r) {
    u8 seen[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    s32 c;
    for (c = 0; c < 9; c++) {
        u32 st = b->cells[r][c].state;
        if (st == 0 || st == 1) {
            u8 d = b->cells[r][c].val;
            if (seen[d - 1] != 0) {
                return 0;
            }
            seen[d - 1] = 1;
        } else {
            return 0;
        }
    }
    return 1;
}

s32 SudokuBoard_IsBoxValid(SudokuBoard *b, s32 br, s32 bc) {
    u8 seen[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    s32 r, c;
    for (r = br * 3; r < (br + 1) * 3; r++) {
        for (c = bc * 3; c < (bc + 1) * 3; c++) {
            u32 st = b->cells[r][c].state;
            if (st == 0 || st == 1) {
                u8 d = b->cells[r][c].val;
                if (seen[d - 1] != 0) {
                    return 0;
                }
                seen[d - 1] = 1;
            } else {
                return 0;
            }
        }
    }
    return 1;
}

void SudokuBoard_NoOp(SudokuBoard *b) {
}

void SudokuBoard_SaveUndoSnapshot(SudokuBoard *b, s32 r, s32 c) {
    SudokuCell *cell;
    if (!b->dirty) {
        return;
    }
    cell = &b->cells[r][c];
    if (SudokuCell_Equals(&b->undoCell, cell) == 0) {
        SudokuCell_Copy(&b->undoCell, cell);
        b->dirty = 0;
    }
}

SudokuCell *SudokuBoard_Undo(SudokuBoard *b) {
    b->dirty = 1;
    if (b->undoCell.row < 0) {
        return 0;
    } else {
        SudokuCell *c = &b->cells[b->undoCell.row][b->undoCell.col];
        SudokuCell_Copy(c, &b->undoCell);
        SudokuCell_Init(&b->undoCell, b, -1, -1, 0, 0);
        return c;
    }
}

void SudokuBoard_MarkUndoDirty(SudokuBoard *b) {
    b->dirty = 1;
}

void SudokuBoard_ClearUndo(SudokuBoard *b) {
    SudokuCell_Init(&b->undoCell, b, -1, -1, 0, 0);
}
