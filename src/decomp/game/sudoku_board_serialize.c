#include "game/sudoku.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

extern s32 SudokuCell_GetValue(SudokuCell *c);
extern s32 SudokuCell_GetMemo(SudokuCell *c, s32 mr, s32 mc);

void SudokuBoard_SerializeProgress(SudokuBoard *b, u8 *dst) {
    s32 r;
    s32 c;

    for (r = 0; r < 9; r++) {
        for (c = 0; c < 9; c++) {
            u8 *p = &dst[(c * 9 + r) * 5];
            SudokuCell *cell = &b->cells[r][c];
            switch (cell->state) {
            case 1:
                p[0] = (u8)((SudokuCell_GetValue(cell) << 4) & 0xf0);
                break;
            case 2:
                p[0] = (u8)(SudokuCell_GetMemo(cell, 0, 0) & 0xf);
                p[1] = (u8)(((SudokuCell_GetMemo(cell, 0, 1) << 4) & 0xf0) | (SudokuCell_GetMemo(cell, 0, 2) & 0xf));
                p[2] = (u8)(((SudokuCell_GetMemo(cell, 1, 0) << 4) & 0xf0) | (SudokuCell_GetMemo(cell, 1, 1) & 0xf));
                p[3] = (u8)(((SudokuCell_GetMemo(cell, 1, 2) << 4) & 0xf0) | (SudokuCell_GetMemo(cell, 2, 0) & 0xf));
                p[4] = (u8)(((SudokuCell_GetMemo(cell, 2, 1) << 4) & 0xf0) | (SudokuCell_GetMemo(cell, 2, 2) & 0xf));
                break;
            case 0:
            case 3:
                break;
            }
        }
    }
}

void SudokuBoard_DeserializeProgress(SudokuBoard *b, const u8 *src) {
    s32 r;
    s32 c;

    for (r = 0; r < 9; r++) {
        for (c = 0; c < 9; c++) {
            const u8 *p = &src[(c * 9 + r) * 5];
            SudokuCell *cell = &b->cells[r][c];
            if (cell->state != 0) {
                cell->val = (u8)(p[0] >> 4);
                cell->memo[0][0] = (u8)(p[0] & 0xf);
                cell->memo[0][1] = (u8)(p[1] >> 4);
                cell->memo[0][2] = (u8)(p[1] & 0xf);
                cell->memo[1][0] = (u8)(p[2] >> 4);
                cell->memo[1][1] = (u8)(p[2] & 0xf);
                cell->memo[1][2] = (u8)(p[3] >> 4);
                cell->memo[2][0] = (u8)(p[3] & 0xf);
                cell->memo[2][1] = (u8)(p[4] >> 4);
                cell->memo[2][2] = (u8)(p[4] & 0xf);
                if (cell->val != 0) {
                    cell->state = 1;
                } else {
                    s32 empty = 1;
                    s32 mr;
                    s32 mc;
                    for (mr = 0; empty != 0 && mr < 3; mr++) {
                        for (mc = 0; empty != 0 && mc < 3; mc++) {
                            if (cell->memo[mr][mc] != 0) {
                                empty = 0;
                            }
                        }
                    }
                    if (empty != 0) {
                        cell->state = 3;
                    } else {
                        cell->state = 2;
                    }
                }
            }
        }
    }
}
