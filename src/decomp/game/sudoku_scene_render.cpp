#include "sdk/nnsys.h"
#include "game/sudoku.h"
#include "sdk/nitro.h"
#include "game/engine.h"
#include "game/ui_framework.h"
extern "C" {
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;
typedef signed long long s64;


typedef struct {
    s32 id;
    s32 dx;
    s32 dy;
    s32 x;
    s32 y;
} ArrowInfo;

typedef struct {
    ArrowInfo a[8];
} ArrowTable;

extern SudokuCell *SudokuBoard_GetCell(void *b, s8 r, s8 c);
extern s32 SudokuCell_GetMemo(SudokuCell *c, s32 r, s32 col);
extern s32 SudokuCell_GetValue(SudokuCell *c);
extern void SudokuScene_SetSubBgScrollY(SudokuScene *s, s32 yOff);

extern SudokuPuzzleList *g_SudokuPuzzleList;
extern const ArrowTable data_020c65c4;

static inline s32 FX_Mul(s32 v1, s32 v2) {
    return (s32)(((s64)v1 * v2 + 0x800LL) >> 12);
}

static inline void SetPos(SudokuSpriteDraw *spr, s32 x, s32 y) {
    spr->x = x;
    spr->y = y;
}

void SudokuScene_RenderSprites(SudokuScene *s) {
    switch (s->state) {
    case 0:
        if (g_SudokuPuzzleList->useHints != 0) {
            SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 0x15);
            s->spriteGroup.x = 0x20000;
            s->spriteGroup.y = 0xa1000;
            SpriteGroup_SubmitSprite(&s->spriteGroup);
        } else {
            if (s->isCleared != 0) {
                SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 0xf);
            } else {
                SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 0x12);
            }
            s->spriteGroup.x = 0x100000;
            s->spriteGroup.y = 0;
            SpriteGroup_SubmitSprite(&s->spriteGroup);

            SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 6);
            s->spriteGroup.x = 0x20000;
            s->spriteGroup.y = 0;
            SpriteGroup_SubmitSprite(&s->spriteGroup);

            SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 9);
            s->spriteGroup.x = 0x20000;
            s->spriteGroup.y = 0xc0000;
            SpriteGroup_SubmitSprite(&s->spriteGroup);

            SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 0xc);
            s->spriteGroup.x = 0x100000;
            s->spriteGroup.y = 0xc0000;
            SpriteGroup_SubmitSprite(&s->spriteGroup);

            if (s->mode == 2) {
                SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 3);
                s->spriteGroup.x = 0x76000;
                s->spriteGroup.y = 0x56000;
                s->spriteGroup.f_268 = 1;
                NNS_G2dSetCellAnimationCurrentFrame(s->spriteGroup.f_250, 0x1000);
                s->spriteGroup.f_284 = 3;
                SpriteGroup_SubmitSprite(&s->spriteGroup);
            }
        }
        break;

    case 1:
    case 2: {
        s32 i;
        SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 1);
        for (i = 0; i < 3; i++) {
            SudokuCell *cell = SudokuBoard_GetCell(&s->board, s->hints[i].r, s->hints[i].c);
            if (cell != 0) {
                SetPos(&s->spriteGroup, cell->miniMapX << 12, cell->miniMapY << 12);
                SpriteGroup_SubmitSprite(&s->spriteGroup);
            }
        }
        SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0,
            (s->field_11d00 > 0) ? 0x14 : ((s->state == 1) ? 0x13 : 0x15));
        s->spriteGroup.x = 0x20000;
        s->spriteGroup.y = 0xa1000;
        SpriteGroup_SubmitSprite(&s->spriteGroup);
        break;
    }

    case 4:
    case 5:
    case 6:
    case 7:
    case 8: {
        s32 zoom;
        s32 slide;
        s32 scale;
        s32 slidePx;
        s32 offX;
        s32 offY;
        s32 baseX;
        s32 baseY;
        s32 centerR;
        s32 centerC;
        s32 r;
        s32 c;
        s32 cx;
        s32 cy;

        if (s->state == 8) {
            SpriteGroup_SelectSprite(&s->spriteGroup, 0, 0, (s->flag_11d21 != 0) ? 0x37 : 0x36);
            s->spriteGroup.x = 0x80000;
            s->spriteGroup.y = 0x60000;
            s->spriteGroup.f_28a = 1;
            s->spriteGroup.scaleX = 0x2000;
            s->spriteGroup.scaleY = 0x2000;
            s->spriteGroup.f_270 = 1;
            SpriteGroup_SubmitSprite(&s->spriteGroup);
        }

        switch (s->state) {
        case 4:
        case 8:
            zoom = 0x1000;
            slide = 0;
            break;
        case 5:
            zoom = FX_Div(s->substate << 12, 0x8000);
            slide = 0;
            break;
        case 6:
            zoom = 0x1000 - FX_Div(s->substate << 12, 0x8000);
            slide = 0;
            break;
        case 7:
            zoom = 0x1000;
            slide = 0x1000 - FX_Div(s->substate << 12, 0x10000);
            break;
        }

        scale = FX_Mul(zoom, 0x1adb) + 0x525;
        slidePx = FX_Mul(slide, 0x78000);
        offX = FX_Mul(0x1000 - zoom, (s->curCell->miniMapX - 0x76) << 12);
        offY = FX_Mul(0x1000 - zoom, (s->curCell->miniMapY - 0x56) << 12);
        baseX = offX + slidePx * s->dy + 0x80000;
        baseY = offY - slidePx * s->dx + 0x60000;

        centerR = (s->curCell->row << 12) + slide * s->dx;
        centerC = (s->curCell->col << 12) + slide * s->dy;

        for (r = ((centerR - 0x13bb) >> 12) + 1; r <= ((centerR + 0x13bb) >> 12); r++) {
            for (c = ((centerC - 0x13bb) >> 12) + 1; c <= ((centerC + 0x13bb) >> 12); c++) {
                s32 dr = r - s->curCell->row;
                s32 dc = c - s->curCell->col;
                SudokuCell *cell = SudokuBoard_GetCell(&s->board, (s8)r, (s8)c);
                if (cell != 0) {
                    s32 sr;
                    s32 sc;
                    s32 val;
                    for (sr = 0; sr < 3; sr++) {
                        for (sc = 0; sc < 3; sc++) {
                            s32 memo = SudokuCell_GetMemo(cell, sr, sc);
                            if (memo > 0) {
                                s32 x = baseX + FX_Mul((dc * -120 + (1 - sr) * -37) << 12, scale / 2);
                                s32 y = baseY + FX_Mul((dr * 120 + (1 - sc) * -37) << 12, scale / 2);
                                s32 px = x >> 12;
                                s32 py = y >> 12;
                                if (px >= 16 && px <= 240 && py >= -16 && py <= 208) {
                                    SpriteGroup_SelectSprite(&s->spriteGroup, 0, 0, memo);
                                    s->spriteGroup.x = x;
                                    s->spriteGroup.y = y;
                                    s->spriteGroup.f_28a = 0;
                                    s->spriteGroup.scaleX = scale;
                                    s->spriteGroup.scaleY = scale;
                                    s->spriteGroup.f_270 = (scale > 0x1000);
                                    s->spriteGroup.f_284 = 3;
                                    SpriteGroup_SubmitSprite(&s->spriteGroup);
                                }
                            }
                        }
                    }
                    val = SudokuCell_GetValue(cell);
                    if (val > 0) {
                        s32 x = baseX + FX_Mul((-(dc * 120)) << 12, scale / 2);
                        s32 y = baseY + FX_Mul((dr * 120) << 12, scale / 2);
                        s32 px = x >> 12;
                        s32 py = y >> 12;
                        if (px >= -16 && px <= 272 && py >= -32 && py <= 224) {
                            SpriteGroup_SelectSprite(&s->spriteGroup, 0, 0, val + 10);
                            s->spriteGroup.x = x;
                            s->spriteGroup.y = y;
                            s->spriteGroup.f_28a = 0;
                            s->spriteGroup.scaleX = scale;
                            s->spriteGroup.scaleY = scale;
                            s->spriteGroup.f_270 = (scale > 0x1000);
                            s->spriteGroup.f_284 = 3;
                            if (cell->state == 0) {
                                s->spriteGroup.f_280 = 1;
                            }
                            SpriteGroup_SubmitSprite(&s->spriteGroup);
                        }
                    }
                }
            }
        }

        if (s->state == 4 || s->state == 7 || s->state == 8) {
            ArrowTable arrows = data_020c65c4;
            SudokuCell *cur;
            s32 i;
            if (s->state == 4) {
                cur = s->curCell;
            } else {
                cur = SudokuBoard_GetCell(&s->board,
                    (s8)(s->dx + s->curCell->row),
                    (s8)(s->dy + s->curCell->col));
            }
            if (cur->row == 0) {
                arrows.a[1].id = arrows.a[2].id = arrows.a[3].id = -1;
            } else if (cur->row == 8) {
                arrows.a[5].id = arrows.a[6].id = arrows.a[7].id = -1;
            }
            if (cur->col == 0) {
                arrows.a[7].id = arrows.a[0].id = arrows.a[1].id = -1;
            } else if (cur->col == 8) {
                arrows.a[3].id = arrows.a[4].id = arrows.a[5].id = -1;
            }
            for (i = 0; i < 8; i++) {
                if (arrows.a[i].id >= 0) {
                    SpriteGroup_SelectSprite(&s->spriteGroup, 0, 0,
                        arrows.a[i].id + ((-s->dx == arrows.a[i].dx && -s->dy == arrows.a[i].dy) ? 1 : 0));
                    s->spriteGroup.x = arrows.a[i].x << 12;
                    s->spriteGroup.y = arrows.a[i].y << 12;
                    SpriteGroup_SubmitSprite(&s->spriteGroup);
                }
            }
        }

        if (s->state == 7) {
            SudokuCell *next = SudokuBoard_GetCell(&s->board,
                (s8)(s->dx + s->curCell->row),
                (s8)(s->dy + s->curCell->col));
            cx = (s->curCell->miniMapX << 12) + FX_Mul(slide, (next->miniMapX - s->curCell->miniMapX) << 12);
            cy = (s->curCell->miniMapY << 12) + FX_Mul(slide, (next->miniMapY - s->curCell->miniMapY) << 12);
        } else {
            cx = s->curCell->miniMapX << 12;
            cy = (s->curCell->miniMapY << 12) + s->field_11d1c * (g_IsLeftHanded != 0 ? -1 : 1);
        }
        if (cy >= -0x10000 && cy <= 0xd0000) {
            SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 2);
            s->spriteGroup.x = cx;
            s->spriteGroup.y = cy;
            s->spriteGroup.f_268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(s->spriteGroup.f_250, 0x1000);
            SpriteGroup_SubmitSprite(&s->spriteGroup);
        }

        if (s->mode == 2) {
            s32 my = 0x56000 + s->field_11d1c * (g_IsLeftHanded != 0 ? -1 : 1);
            if (my >= -0x10000 && my <= 0xd0000) {
                SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 3);
                s->spriteGroup.x = 0x76000;
                s->spriteGroup.y = my;
                s->spriteGroup.f_268 = 1;
                NNS_G2dSetCellAnimationCurrentFrame(s->spriteGroup.f_250, 0x1000);
                s->spriteGroup.f_284 = 3;
                SpriteGroup_SubmitSprite(&s->spriteGroup);
            }
        }

        if (s->isCleared != 0) {
            SpriteGroup_SelectSprite(&s->spriteGroup, 0, 0, (s->field_11cfc > 0) ? 0x21 : 0x22);
        } else {
            SpriteGroup_SelectSprite(&s->spriteGroup, 0, 0, (s->field_11cfc > 0) ? 0x24 : 0x25);
        }
        s->spriteGroup.x = 0x100000;
        s->spriteGroup.y = 0;
        SpriteGroup_SubmitSprite(&s->spriteGroup);

        SpriteGroup_SelectSprite(&s->spriteGroup, 0, 0,
            (s->flag_11cfa != 0) ? 0x18 : ((s->state == 4) ? 0x17 : 0x19));
        s->spriteGroup.x = 0x20000;
        s->spriteGroup.y = 0;
        SpriteGroup_SubmitSprite(&s->spriteGroup);

        if (s->state == 4) {
            SpriteGroup_SelectSprite(&s->spriteGroup, 0, 0,
                (s->canEdit != 0) ? ((s->flag_11cf8 != 0) ? 0x1b : 0x1a) : 0x1c);
        } else {
            SpriteGroup_SelectSprite(&s->spriteGroup, 0, 0, 0x1c);
        }
        s->spriteGroup.x = 0x20000;
        s->spriteGroup.y = 0xc0000;
        SpriteGroup_SubmitSprite(&s->spriteGroup);

        SpriteGroup_SelectSprite(&s->spriteGroup, 0, 0,
            (s->flag_11cf9 != 0) ? 0x1e : ((s->state == 4 && s->board.undoCell.row >= 0) ? 0x1d : 0x1f));
        s->spriteGroup.x = 0x100000;
        s->spriteGroup.y = 0xc0000;
        SpriteGroup_SubmitSprite(&s->spriteGroup);
        break;
    }

    case 3:
    case 9:
        if (s->field_11d18 > 0 && s->prevCell != 0) {
            SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 2);
            SetPos(&s->spriteGroup, s->prevCell->miniMapX << 12, s->prevCell->miniMapY << 12);
            s->spriteGroup.f_268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(s->spriteGroup.f_250, 0x1000);
            SpriteGroup_SubmitSprite(&s->spriteGroup);
        }
        if (s->mode == 2) {
            SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 3);
            s->spriteGroup.x = 0x76000;
            s->spriteGroup.y = 0x56000;
            s->spriteGroup.f_268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(s->spriteGroup.f_250, 0x1000);
            s->spriteGroup.f_284 = 3;
            SpriteGroup_SubmitSprite(&s->spriteGroup);
        }
        if (s->isCleared != 0) {
            SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, (s->field_11cfc > 0) ? 0xe : 0xd);
        } else {
            SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, (s->field_11cfc > 0) ? 0x11 : 0x10);
        }
        s->spriteGroup.x = 0x100000;
        s->spriteGroup.y = 0;
        SpriteGroup_SubmitSprite(&s->spriteGroup);

        SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, (s->flag_11cfa != 0) ? 5 : 6);
        s->spriteGroup.x = 0x20000;
        s->spriteGroup.y = 0;
        SpriteGroup_SubmitSprite(&s->spriteGroup);

        SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 9);
        s->spriteGroup.x = 0x20000;
        s->spriteGroup.y = 0xc0000;
        SpriteGroup_SubmitSprite(&s->spriteGroup);

        if (s->state == 9) {
            SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 0xc);
        } else {
            SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0,
                (s->flag_11cf9 != 0) ? 0xb : ((s->board.undoCell.row >= 0) ? 0xa : 0xc));
        }
        s->spriteGroup.x = 0x100000;
        s->spriteGroup.y = 0xc0000;
        SpriteGroup_SubmitSprite(&s->spriteGroup);
        break;

    case 10:
    case 11:
        SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, (s->field_11d04 > 0) ? 0x17 : 0x16);
        s->spriteGroup.x = 0xa0000;
        s->spriteGroup.y = 0x60000;
        s->spriteGroup.f_268 = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->spriteGroup.f_250, 0x1000);
        SpriteGroup_SubmitSprite(&s->spriteGroup);

        SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, (s->field_11d08 > 0) ? 0x19 : 0x18);
        s->spriteGroup.x = 0x60000;
        s->spriteGroup.y = 0x60000;
        s->spriteGroup.f_268 = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->spriteGroup.f_250, 0x1000);
        SpriteGroup_SubmitSprite(&s->spriteGroup);
        break;

    case 12:
    case 13:
    case 14:
        SpriteGroup_SelectSprite(&s->spriteGroup, 0, 0, 0x3b);
        s->spriteGroup.x = 0x80000;
        s->spriteGroup.y = 0x60000;
        s->spriteGroup.f_280 = (s->flag_11d22 != 0) ? 0xc : 0xd;
        SpriteGroup_SubmitSprite(&s->spriteGroup);

        if (s->mode == 2) {
            SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 3);
            s->spriteGroup.x = 0x76000;
            s->spriteGroup.y = 0x56000;
            s->spriteGroup.f_268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(s->spriteGroup.f_250, 0x1000);
            s->spriteGroup.f_284 = 3;
            SpriteGroup_SubmitSprite(&s->spriteGroup);
        }

        if (s->isCleared != 0) {
            SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 0xf);
        } else {
            SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 0x12);
        }
        s->spriteGroup.x = 0x100000;
        s->spriteGroup.y = 0;
        SpriteGroup_SubmitSprite(&s->spriteGroup);

        SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 6);
        s->spriteGroup.x = 0x20000;
        s->spriteGroup.y = 0;
        SpriteGroup_SubmitSprite(&s->spriteGroup);

        SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 9);
        s->spriteGroup.x = 0x20000;
        s->spriteGroup.y = 0xc0000;
        SpriteGroup_SubmitSprite(&s->spriteGroup);

        SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 0xc);
        s->spriteGroup.x = 0x100000;
        s->spriteGroup.y = 0xc0000;
        SpriteGroup_SubmitSprite(&s->spriteGroup);
        break;
    }

    switch (s->mode) {
    case 1:
    case 2:
        if (s->flag_11d20 != 0) {
            SpriteGroup_SelectSprite(&s->spriteGroup, 1, 0, 0);
        } else {
            SpriteGroup_SelectSprite(&s->spriteGroup, 0, 0, 0x38);
        }
        s->spriteGroup.x = 0x80000;
        s->spriteGroup.y = 0x60000;
        SpriteGroup_SubmitSprite(&s->spriteGroup);
        break;
    }

    if (s->mode == 2 && s->flag_11d20 == 0) {
        switch (s->state) {
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
            break;
        default:
            SpriteGroup_SelectSprite(&s->spriteGroup, 0, 0, 0x3a);
            s->spriteGroup.x = 0x80000;
            s->spriteGroup.y = 0x60000;
            s->spriteGroup.f_284 = 2;
            SpriteGroup_SubmitSprite(&s->spriteGroup);
            break;
        }
    }

    if (s->flag_11d20 == 0 && s->state != 10 && s->state != 11) {
        SpriteGroup_SelectSprite(&s->spriteGroup, 0, 0, 0x39);
        s->spriteGroup.x = 0x80000;
        s->spriteGroup.y = 0x60000;
        s->spriteGroup.f_284 = 2;
        SpriteGroup_SubmitSprite(&s->spriteGroup);
    }

    SudokuScene_SetSubBgScrollY(s, (-s->field_11d1c) >> 12);

    if (s->flag_11d20 != 0) {
        REG_POWCNT1 &= ~0x8000;
    } else {
        REG_POWCNT1 |= 0x8000;
    }
}
}
