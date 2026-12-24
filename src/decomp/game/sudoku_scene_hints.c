#include "game/engine.h"
#include "game/ui_framework.h"
#include "sdk/nitro.h"
#include "game/sudoku.h"
#include "portable_types.h"
#include "game/text_engine.h"
#include "game/recognition.h"
#include "sdk/msl.h"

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
    s32 m[4];
} MtxFx22;

typedef struct {
    s32 x;
    s32 y;
} Vec2i;

typedef struct {
    s32 f00;
    s32 f04;
    s8 f08;
    s8 f09;
    u8 f0a;
    u8 f0b;
} Sub44100;

typedef struct {
    u8 pad0[0x6b8];
    s32 state_6b8;
    s32 frame_6bc;
    u8 pad6c0[0x14];
    s32 mode_6d4;
    s32 pad6d8;
    s32 count_6dc;
    s32 pad6e0;
    s32 val_6e4;
    u8 pad6e8[0x101bc];
    u8 sub_108a4[0x7b4];
    Sub44100 *ptr_11058;
    s32 f1105c;
    void *f11060;
    u8 sub_11064[0xc66];
    u8 f11cca;
    u8 f11ccb;
    u8 f11ccc;
    u8 pad11ccd[3];
    s32 f11cd0;
    u8 sub_11cd4[0x18];
    s32 f11cec;
    u8 pad11cf0[8];
    u8 f11cf8;
    u8 pad11cf9;
    u8 f11cfa;
    u8 pad11cfb[0x11];
    s32 f11d0c;
    s32 f11d10;
    s32 f11d14;
    s32 f11d18;
    s32 f11d1c;
    u8 f11d20;
    u8 f11d21;
} Obj44100;

typedef struct {
    s8 x;
    s8 y;
} HintCell;

typedef struct {
    u8 pad0[0x6dc];
    s32 count_6dc;
    s32 pad6e0;
    void *text_6e4;
    u8 pad6e8[0x101bc];
    u8 sub_108a4[0x7b4];
    SudokuHintCell *cur_11058;
    u8 pad1105c[0xc68];
    HintCell hints_11cc4[3];
    u8 pad11cca[0x26];
    u8 *dst_11cf0;
    u8 *src_11cf4;
} Obj43658;

typedef struct {
    u8 b[3];
} Str3;

extern Vec2i g_SudokuDirOffsets[];
extern s32 FX_Inv(s32 x);
extern void SudokuScene_SetSubBgScrollY(void *s, s32 y);
extern void SudokuScene_SetBgAffine(void *s, s32 bg, const void *m, s32 x, s32 y);
extern void SudokuScene_UpdateZoomGridBg(void *arg);
extern void SudokuScene_DrawMistakeCounter(void *arg);
void SudokuScene_FinishCellSlide(void *arg);
void SudokuScene_BeginCellSlide(void *arg, void *cell_arg);
void SudokuScene_BeginZoomOut(void *arg);
extern void SudokuBoard_MarkUndoDirty(void *p);
extern SudokuHintCell *SudokuBoard_GetCell(void *p, s8 x, s8 y);
extern int SudokuCell_Copy(void *p, void *q);
extern void SudokuCell_DrawMiniMap(void *p, s32 a1);
extern const char data_020cb650[];
extern void SudokuBoard_ClearUndo(SudokuBoard *b);
extern u8 SudokuCell_IsWrong(SudokuCell *c);
extern void FileLoader_ReadSlice(void *arc, u32 off, void *dst, u32 sz);
extern void SpriteGroup_ResetAnim(void *base, s32 a1, s32 a2, s32 a3);
extern const Str3 data_020c6580;
extern const char data_020cb64c[];

/* --- sudoku_scene_zoom_and_slide.c --- */
static inline s32 FX_Mul(s32 a, s32 b) {
    return (s32)(((s64)a * b + 0x800) >> 12);
}

static inline void GX_SetVisiblePlane(s32 plane) {
    REG_DISPCNT = (REG_DISPCNT & ~0x1f00U) | (u32)(plane << 8);
}

static inline void GXS_SetVisiblePlane(s32 plane) {
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00U) | (u32)(plane << 8);
}

static inline s32 check_end(Obj44100 *s) {
    if (s->f11cca == 0) {
        return 0;
    }
    if (s->mode_6d4 == 1) {
        return 1;
    }
    if (s->mode_6d4 == 2) {
        if (s->ptr_11058->f08 == 4 && s->ptr_11058->f09 == 4) {
            return 1;
        }
    }
    return 0;
}

void SudokuScene_ApplyZoomTransform(Obj44100 *s, s32 t) {
    s32 inv;
    MtxFx22 m1, m2;
    s32 inv_t;
    s32 dx, dy;

    if (TouchBtnMgr_Update(s->sub_11064) != 9) {
        s->f11cfa = 0;
    }
    inv = FX_Inv(FX_Mul(t, 0x1adb) + 0x525);
    m1.m[0] = inv;
    m1.m[3] = inv;
    m1.m[1] = 0;
    m1.m[2] = 0;
    m2.m[1] = 0;
    m2.m[2] = 0;
    m2.m[0] = inv << 1;
    m2.m[3] = inv << 1;

    inv_t = 0x1000 - t;
    dx = FX_Mul(inv_t, -((s->ptr_11058->f0a - 0x76) << 12)) >> 12;
    dy = FX_Mul(inv_t, -((s->ptr_11058->f0b - 0x56) << 12)) >> 12;

    SudokuScene_SetBgAffine(s, 2, &m1, dx, dy);
    SudokuScene_SetBgAffine(s, 3, &m2, dx, dy);
    s->f11d1c = FX_Mul(inv_t, 0xc0000);
}

void SudokuScene_UpdateCellSlide(Obj44100 *s) {
    s32 btn = TouchBtnMgr_Update(s->sub_11064);
    s32 dist;
    MtxFx22 mtx;

    if (s->f11d0c >= 0) {
        if (TouchBtnMgr_IsHeld(s->sub_11064) == 0 || btn != s->f11d0c) {
            s->f11d0c = -1;
        }
    }
    dist = FX_Mul(0x1000 - FX_Div(s->frame_6bc << 12, 0x10000), 0x78000) >> 12;
    MTX_Identity22_(&mtx);
    SudokuScene_SetBgAffine(s, 3, &mtx, -s->f11d14 * dist, s->f11d10 * dist);

    if (s->frame_6bc >= 0x10) {
        if (s->f11d0c >= 0) {
            s32 nx = g_SudokuDirOffsets[s->f11d0c].x;
            s32 ny = g_SudokuDirOffsets[s->f11d0c].y;
            void *res = SudokuBoard_GetCell(s->sub_108a4, (s8)(nx + s->ptr_11058->f08), (s8)(ny + s->ptr_11058->f09));
            if (res != 0) {
                Audio_PlaySeq(0x1e);
                SudokuScene_BeginCellSlide(s, res);
                s->state_6b8 = 7;
                s->frame_6bc = -1;
                return;
            }
            SudokuScene_FinishCellSlide(s);
            s->state_6b8 = 4;
            s->frame_6bc = -1;
        } else {
            SudokuScene_FinishCellSlide(s);
            s->state_6b8 = 4;
            s->frame_6bc = -1;
        }
    }
}

void SudokuScene_UpdateAnswerCheck(Obj44100 *s) {
    s32 btn = TouchBtnMgr_Update(s->sub_11064);
    if (btn != 9) {
        s->f11cfa = 0;
    }
    if (s->f11d0c >= 0) {
        if (TouchBtnMgr_IsHeld(s->sub_11064) == 0 || btn != s->f11d0c) {
            s->f11d0c = -1;
        }
    }
    switch (s->frame_6bc) {
    case 0:
        if (s->f11d21 != 0) {
            Audio_PlaySeq(0x13);
        } else {
            Audio_PlaySeq(0x12);
        }
        break;
    case 5:
        if (s->f11d21 != 0) {
            SudokuCell_Copy(s->ptr_11058, s->sub_11cd4);
            SudokuCell_DrawMiniMap(s->ptr_11058, s->val_6e4);
            s->count_6dc++;
            SudokuScene_DrawMistakeCounter(s);
        }
        break;
    case 10:
        if (s->f11060 == 0 || s->count_6dc >= 5 || (s->mode_6d4 == 2 && s->f11d21 == 0 && check_end(s))) {
            SudokuScene_BeginZoomOut(s);
            s->state_6b8 = 6;
            s->frame_6bc = -1;
        } else {
            Audio_PlaySeq(0x1e);
            SudokuScene_BeginCellSlide(s, s->f11060);
            s->state_6b8 = 7;
            s->frame_6bc = -1;
        }
        s->f11060 = 0;
        break;
    }
}

void SudokuScene_BeginZoomIn(Obj44100 *s, Sub44100 *p) {
    MtxFx22 m1, m2;

    s->f1105c = 0;
    s->ptr_11058 = p;
    s->f11cca = (s->ptr_11058->f00 != 0) ? 1 : 0;
    if (s->mode_6d4 == 1) {
        u8 *pf = &s->f11cca;
        *pf = (*pf & (s->ptr_11058->f00 != 1)) != 0;
    }
    s->f11ccb = 0;
    s->f11cec = 0;
    s->f11ccc = 0;
    s->f11cf8 = 0;
    s->f11d18 = 0;
    s->f11d1c = 0xc0000;
    s->f11d20 = 1;
    SudokuBoard_MarkUndoDirty(s->sub_108a4);
    s->f11cd0 = -1;
    Audio_PlaySeq(0x1a);
    SudokuScene_UpdateZoomGridBg(s);

    m1.m[1] = 0;
    m1.m[2] = 0;
    m2.m[1] = 0;
    m2.m[2] = 0;
    m1.m[0] = 0xc71c;
    m2.m[0] = 0x638e;
    m2.m[3] = 0x638e;
    m1.m[3] = 0xc71c;

    SudokuScene_SetSubBgScrollY(s, (-s->f11d1c) >> 12);
    SudokuScene_SetBgAffine(s, 2, &m1, -(s->ptr_11058->f0a - 0x76), -(s->ptr_11058->f0b - 0x56));
    SudokuScene_SetBgAffine(s, 3, &m2, -(s->ptr_11058->f0a - 0x76), -(s->ptr_11058->f0b - 0x56));
    GX_SetVisiblePlane(0x1d);
    GXS_SetVisiblePlane(0x19);
}

/* --- sudoku_scene_prompts_and_slides.c --- */
static inline s32 can_copy_cell(SudokuScene *s) {
    if (!s->canEdit) {
        return 0;
    }
    if (s->mode == 1) {
        return 1;
    }
    if (s->mode == 2) {
        if (s->curCell->row == 4 && s->curCell->col == 4) {
            return 1;
        }
    }
    return 0;
}
void SudokuScene_FinishZoomIn(SudokuScene *s) {
    if (can_copy_cell(s)) {
        SudokuCell_Copy(&s->scratchCell, s->curCell);
    }
    s->field_11d1c = 0;
    s->field_11d0c = -1;
}

void SudokuScene_BeginZoomOut(void *arg) {
    SudokuScene *s = (SudokuScene *)arg;
    Canvas_Clear(s->canvas, 0);
    HwrMgr_ClearAllSlots(s->hwrMgr);
    SudokuBoard_MarkUndoDirty(&s->board);
    if (s->mode == 1 && s->board.undoCell.row >= 0 && s->board.undoCell.state == 1) {
        SudokuBoard_ClearUndo(&s->board);
    }
    s->canEdit = 0;
    s->flag_11ccb = 0;
    s->field_11d1c = 0;
    Audio_PlaySeq(0x1b);
}

void SudokuScene_FinishZoomOut(SudokuScene *s) {
    s->prevCell = s->curCell;
    s->curCell = 0;
    s->field_11d18 = 0x78;
    s->field_11d1c = 0;
    s->flag_11d20 = 0;
    REG_DISPCNT = (REG_DISPCNT & ~0x1f00u) | 0x1200u;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00u) | 0x1900u;
}

void SudokuScene_BeginCellSlide(void *arg, void *cell_arg) {
    SudokuScene *s = (SudokuScene *)arg;
    SudokuCell *cell = (SudokuCell *)cell_arg;
    SudokuCell *old = s->curCell;
    u32 mtx[4];
    s->curCell = cell;
    s->canEdit = (u8)(s->curCell->state != 0);
    if (s->mode == 1) {
        u8 *p = &s->canEdit;
        *p = (u8)((*p & (s->curCell->state != 1)) != 0);
    }
    Canvas_Clear(s->canvas, 0);
    HwrMgr_ClearAllSlots(s->hwrMgr);
    s->flag_11ccb = 0;
    s->field_11cec = 0;
    s->flag_11ccc = 0;
    s->flag_11cf8 = 0;
    SudokuBoard_MarkUndoDirty(&s->board);
    s->field_11cd0 = -1;
    if (s->mode == 1 && s->board.undoCell.row >= 0 && s->board.undoCell.state == 1) {
        SudokuBoard_ClearUndo(&s->board);
    }
    s->dx = old->row - s->curCell->row;
    s->dy = old->col - s->curCell->col;
    SudokuScene_UpdateZoomGridBg(s);
    MTX_Identity22_(mtx);
    SudokuScene_SetBgAffine(s, 3, mtx, -s->dy * 0x78, s->dx * 0x78);
}

void SudokuScene_FinishCellSlide(void *arg) {
    SudokuScene *s = (SudokuScene *)arg;
    if (s->canEdit != 0 && (s->mode == 1 || s->mode == 2)) {
        SudokuCell_Copy(&s->scratchCell, s->curCell);
    }
    s->dx = 0;
    s->dy = 0;
}

void SudokuScene_StartAnswerCheck(SudokuScene *s, s32 a1) {
    s->field_11060 = a1;
    SudokuBoard_ClearUndo(&s->board);
    SpriteGroup_ResetAnim((u8 *)&s->spriteGroup, 0, 0, 0x37);
    s->flag_11d21 = SudokuCell_IsWrong(s->curCell);
    s->field_11cd0 = -1;
}

void SudokuScene_ShowResultBanner(SudokuScene *s, u8 flag) {
    u32 off;
    u8 *buf;
    s32 i;
    s->flag_11d22 = flag;
    if (flag != 0) {
        Audio_PlaySeq(0x22);
    } else {
        Audio_PlaySeq(0x23);
    }
    off = 0;
    if (flag == 0) {
        off += 0x2000;
    }
    buf = (u8 *)AppHeap_AllocArray(0x2000);
    FileLoader_ReadSlice(Locale_FormatAssetPath(data_020cb650, -1), off, buf, 0x2000);
    for (i = 0; i < 8; i++) {
        u32 row_off = (u32)(i * 0x400);
        MIi_CpuCopyFast(buf + row_off, (void *)(HW_OBJ_VRAM_U8 + row_off), 0x300);
    }
    AppHeap_FreeArray(buf);
    REG_DISPCNT = (REG_DISPCNT & ~0x1f00u) | 0x1000u;
}

void SudokuScene_ShowSaveConfirmPrompt(SudokuScene *s) {
    u16 white;
    TextMgr_ClearWindow(s->textMgr, 1, 1);
    TextMgr_DrawMessageById(s->textMgr, 1, 0xe8, 0x80, 0x10, 0, 1, 1, 0x60, 0x80);
    white = 0x7fff;
    GX_LoadBGPltt(&white, 0, 2);
    GXS_LoadBGPltt(&white, 0, 2);
    REG_DISPCNT = (REG_DISPCNT & ~0x1f00u) | 0x1200u;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00u) | 0x1000u;
}

/* --- sudoku_scene_pick_hints.c --- */
void SudokuScene_PickRandomHintCells(Obj43658 *s) {
    s32 n = 0;
    while (1) {
        s8 x = (s8)Rng_Next(9);
        s8 y = (s8)Rng_Next(9);
        s32 dup;
        s32 i;
        if (SudokuBoard_GetCell(s->sub_108a4, x, y)->f00 != 3) {
            continue;
        }
        dup = 0;
        for (i = 0; i < n; i++) {
            if (x == s->hints_11cc4[i].x && y == s->hints_11cc4[i].y) {
                dup = 1;
                break;
            }
        }
        if (dup != 0) {
            continue;
        }
        s->hints_11cc4[n].x = x;
        s->hints_11cc4[n].y = y;
        n++;
        if (n >= 3) {
            break;
        }
    }
}

