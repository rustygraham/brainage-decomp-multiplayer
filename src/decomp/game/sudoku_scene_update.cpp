#include "game/scene_ids.h"
#include "game/sudoku.h"
#include "sdk/nitro.h"
#include "game/ui_framework.h"
#include "game/save_system.h"
extern "C" {
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;


typedef struct {
    u8 pad0[4];
    u16 f_04;
} PadState;


extern void SudokuScene_RenderSprites(SudokuScene *s);
extern void SudokuScene_DrawMistakeCounter(SudokuScene *s);
extern void SudokuScene_PickRandomHintCells(SudokuScene *s);
extern SudokuCell *SudokuBoard_GetCell(void *b, s32 r, s32 c);
extern void SudokuCell_RevealHint(SudokuCell *c);
extern void SudokuCell_DrawMiniMap(SudokuCell *c, void *m);
extern void SudokuScene_UpdateBoardOverview(SudokuScene *s);
extern void SudokuScene_UpdateZoomedCell(SudokuScene *s);
extern void SudokuScene_ApplyZoomTransform(SudokuScene *s, s32 t);
extern void SudokuScene_FinishZoomIn(SudokuScene *s);
extern void SudokuScene_FinishZoomOut(SudokuScene *s);
extern s32 SudokuBoard_IsSolved(void *b);
extern void SudokuScene_ShowResultBanner(SudokuScene *s, u8 flag);
extern s32 SudokuCell_IsWrong(SudokuCell *c);
extern void SudokuScene_UpdateCellSlide(SudokuScene *s);
extern void SudokuScene_UpdateAnswerCheck(SudokuScene *s);
extern void SudokuScene_ShowSaveConfirmPrompt(SudokuScene *s);
extern void SudokuScene_WriteSuspendSave(SudokuScene *s);
extern void *Audio_PlaySeq(int argument);
extern int Math_MinInt(int value, int ceiling);
extern void SudokuSuspendSave_Clear(void *w);
extern int SudokuSuspendSave_Write(void *m, int slot);
extern s32 SudokuPuzzleList_GetCurrentRecordIdx(SudokuPuzzleList *p);
extern SudokuRecord SudokuRecordSave_GetRecord(void *m, int idx);
extern int SudokuRecord_Compare(const SudokuRecord *a, const SudokuRecord *b);
extern void SudokuRecordSave_SetRecord(void *m, int idx, SudokuRecord rec);
extern int SudokuRecordSave_Write(void *w, int slot);

extern PadState g_TouchState;
extern s32 g_FadeMode;
extern s32 g_FadeNextMode;
extern s32 g_FadeDirection;
extern s32 g_FadeScreenMask;
extern s32 g_FadeDuration;
extern s32 g_FadeTimer;
extern SudokuPuzzleList *g_SudokuPuzzleList;
extern s32 g_NextSceneId;
extern s32 g_AppMode;
extern void *g_SudokuSuspendSave;
extern void *g_SudokuRecordSave;
extern s32 g_LastResultFrames;
extern s32 g_LastResultMistakes;
extern s32 g_LastResultCount;

static inline SudokuRecord get_rec(void *m, int idx) {
    return SudokuRecordSave_GetRecord(m, idx);
}

#define START_FADE(mode, dir, screen, frames) \
    if (g_FadeMode == 0) {                 \
        g_FadeMode = (mode);               \
        g_FadeDirection = (dir);                \
        g_FadeScreenMask = (screen);             \
        g_FadeDuration = (frames);             \
        g_FadeTimer = 0;                    \
    }

void SudokuScene_Update(SudokuScene *s) {
    if (g_TouchState.f_04 == 0) {
        s->flag_11cf9 = 0;
        s->flag_11cfa = 0;
    }
    if (s->field_11cfc > 0) {
        s->field_11cfc--;
    }
    if (s->field_11d00 > 0) {
        s->field_11d00--;
    }
    if (s->field_11d04 > 0) {
        s->field_11d04--;
    }
    if (s->field_11d08 > 0) {
        s->field_11d08--;
    }

    SudokuScene_RenderSprites(s);

    switch (s->state) {
    case 0:
        if (s->substate == 0) {
            if (s->mode == 1 || s->mode == 2) {
                SudokuScene_DrawMistakeCounter(s);
            }
            START_FADE(g_FadeNextMode, 1, 3, 0x10);
        } else {
            switch (g_FadeMode == 0) {
            default:
                if (g_SudokuPuzzleList->useHints != 0) {
                    s->state = 1;
                    s->substate = -1;
                } else {
                    s->state = 3;
                    s->substate = -1;
                }
                break;
            case 0:
                break;
            }
        }
        break;

    case 1: {
        s32 btn = TouchBtnMgr_Update(s->btnMgr3);
        if (TouchBtnMgr_IsTriggered(s->btnMgr3) != 0 && btn == 13) {
            s->state = 2;
            s->substate = -1;
            s->field_11d00 = 0x14;
        }
        if (s->state == 1 && (s->substate % 5) == 0) {
            SudokuScene_PickRandomHintCells(s);
        }
        break;
    }

    case 2:
        if (s->substate == 0x3c) {
            s32 i;
            for (i = 0; i < 3; i++) {
                SudokuCell *cell = SudokuBoard_GetCell(&s->board, s->hints[i].r, s->hints[i].c);
                SudokuCell_RevealHint(cell);
                SudokuCell_DrawMiniMap(cell, s->textMgr);
            }
        } else if (s->substate >= 0x78) {
            s->state = 3;
            s->substate = -1;
        }
        break;

    case 3:
        s->timer++;
        SudokuScene_UpdateBoardOverview(s);
        break;

    case 4:
        s->timer++;
        SudokuScene_UpdateZoomedCell(s);
        break;

    case 5:
        s->timer++;
        SudokuScene_ApplyZoomTransform(s, FX_Div(s->substate << 12, 0x8000));
        if (s->substate >= 8) {
            SudokuScene_FinishZoomIn(s);
            s->state = 4;
            s->substate = -1;
        }
        break;

    case 6:
        s->timer++;
        SudokuScene_ApplyZoomTransform(s, 0x1000 - FX_Div(s->substate << 12, 0x8000));
        if (s->substate >= 8) {
            SudokuScene_FinishZoomOut(s);
            switch (s->mode) {
            case 0:
                if (SudokuBoard_IsSolved(&s->board) == 0) {
                    s->state = 3;
                    s->substate = -1;
                } else {
                    SudokuScene_ShowResultBanner(s, 1);
                    s->state = 12;
                    s->substate = -1;
                }
                break;
            case 1:
                if (s->mistakes >= 5) {
                    SudokuScene_ShowResultBanner(s, 0);
                    s->state = 12;
                    s->substate = -1;
                } else if (SudokuBoard_IsSolved(&s->board) == 0) {
                    s->state = 3;
                    s->substate = -1;
                } else {
                    SudokuScene_ShowResultBanner(s, 1);
                    s->state = 12;
                    s->substate = -1;
                }
                break;
            case 2: {
                SudokuCell *cell = SudokuBoard_GetCell(&s->board, 4, 4);
                if (cell->state == 1 && SudokuCell_IsWrong(cell) == 0) {
                    SudokuScene_ShowResultBanner(s, 1);
                    s->state = 12;
                    s->substate = -1;
                } else if (s->mistakes < 5) {
                    s->state = 3;
                    s->substate = -1;
                } else {
                    SudokuScene_ShowResultBanner(s, 0);
                    s->state = 12;
                    s->substate = -1;
                }
                break;
            }
            }
        }
        break;

    case 7:
        s->timer++;
        SudokuScene_UpdateCellSlide(s);
        break;

    case 8:
        s->timer++;
        SudokuScene_UpdateAnswerCheck(s);
        break;

    case 9:
        if (s->substate >= 15) {
            if (s->isCleared != 0) {
                s->state = 10;
                s->substate = -1;
                SudokuScene_ShowSaveConfirmPrompt(s);
            } else {
                g_NextSceneId = SCENE_QUICK_PLAY_INTRO;
            }
        }
        break;

    case 10: {
        s32 btn = TouchBtnMgr_Update(s->btnMgr2);
        if (TouchBtnMgr_IsTriggered(s->btnMgr2) != 0) {
            switch (btn) {
            case 15:
                SudokuScene_WriteSuspendSave(s);
                s->field_11d04 = 0x14;
                s->state = 11;
                s->substate = -1;
                Audio_PlaySeq(0x10);
                break;
            case 16:
                s->field_11d08 = 0x14;
                s->state = 11;
                s->substate = -1;
                Audio_PlaySeq(0x10);
                break;
            }
        }
        break;
    }

    case 11:
        if (s->substate == 15) {
            START_FADE(3, 0, 3, 0x10);
        } else if (s->substate > 15) {
            switch (g_FadeMode == 0) {
            default:
                g_NextSceneId = SCENE_SUDOKU_SELECT;
                break;
            case 0:
                break;
            }
        }
        break;

    case 12:
        if (s->substate > 150) {
            s->state = 13;
            s->substate = -1;
        }
        break;

    case 13:
        if (s->substate == 10) {
            Audio_PlaySeq(8);
        } else if (s->substate >= 120) {
            START_FADE(3, 0, 3, 0x10);
            s->state = 14;
            s->substate = -1;
        }
        break;

    case 14:
        switch (g_FadeMode == 0) {
        default: {
            s32 slot;
            s32 t = s->timer;
            s32 total;
            if (s->mode == 1 || s->mode == 2) {
                t += s->mistakes * 72000;
            }
            total = Math_MinInt(t, 0x36ee7f);
            if (g_AppMode == APP_MODE_DAILY_TRAINING) {
                slot = g_ActiveSaveSlot;
                SudokuSuspendSave_Clear(g_SudokuSuspendSave);
                SudokuSuspendSave_Write(g_SudokuSuspendSave, slot);
                if (s->mode == 0 || s->mistakes < 5) {
                    s32 idx = SudokuPuzzleList_GetCurrentRecordIdx(g_SudokuPuzzleList);
                    if (idx >= 0) {
                        SudokuRecord recs[2];
                        recs[0] = SudokuRecordSave_GetRecord(g_SudokuRecordSave, idx);
                        recs[1].flags = 3;
                        recs[1].diff = s->mode;
                        recs[1].time = total;
                        if (SudokuRecord_Compare(&recs[1], &recs[0]) > 0) {
                            SudokuRecordSave_SetRecord(g_SudokuRecordSave, idx, recs[1]);
                            SudokuRecordSave_Write(g_SudokuRecordSave, slot);
                        }
                    }
                }
            }
            g_LastResultFrames = Math_MinInt(s->timer, 0x36ee7f);
            g_LastResultMistakes = Math_MinInt(s->mistakes, 0xffff);
            g_LastResultCount = Math_MinInt(g_SudokuPuzzleList->difficulty, 0xffff);
            switch (s->mode) {
            case 0:
            case 1:
                g_NextSceneId = SCENE_RESULT;
                break;
            case 2:
                g_NextSceneId = SCENE_SUDOKU_SELECT;
                break;
            }
            break;
        }
        case 0:
            break;
        }
        break;
    }

    GX_LoadBG0Char(Canvas_GetPixelBuffer(s->canvas), 0, 0x6000);
    SpriteGroup_FlushPanel(&s->spriteGroup, 0);
    SpriteGroup_FlushPanel(&s->spriteGroup, 1);
    s->substate++;
}
}
