#include "game/sudoku.h"
#include "game/engine.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;


extern TouchState g_TouchState;

extern SudokuCell *SudokuBoard_GetCellAtScreenPos(SudokuBoard *b, s32 x, s32 y);
extern void SudokuScene_BeginZoomIn(SudokuScene *s, SudokuCell *c);
extern SudokuCell *SudokuBoard_Undo(SudokuBoard *b);
extern void SudokuCell_DrawMiniMap(SudokuCell *c, void *t);

void SudokuScene_UpdateBoardOverview(SudokuScene *s) {
    s32 btn = TouchBtnMgr_Update(s->btnMgr);
    if (btn != 9) {
        s->flag_11cfa = 0;
    }
    if (btn != 0xb) {
        s->flag_11cf9 = 0;
    }
    if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
        switch (btn) {
        case 0xe: {
            SudokuCell *cell = SudokuBoard_GetCellAtScreenPos(&s->board, g_TouchState.x, g_TouchState.y);
            if (cell != 0) {
                SudokuScene_BeginZoomIn(s, cell);
                s->state = 5;
                s->substate = -1;
            }
            break;
        }
        case 0xb:
            if (s->board.undoCell.row >= 0) {
                SudokuCell *cell = SudokuBoard_Undo(&s->board);
                if (cell != 0) {
                    SudokuCell_DrawMiniMap(cell, s->textMgr);
                }
                s->flag_11cf9 = 1;
                Audio_PlaySeq(0x1c);
            }
            break;
        case 0xc:
            Audio_PlaySeq(0x1d);
            s->state = 9;
            s->substate = -1;
            s->field_11cfc = 20;
            break;
        }
    }
    if (s->field_11d18 > 0) {
        s->field_11d18--;
    }
}
