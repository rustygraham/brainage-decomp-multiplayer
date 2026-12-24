#include "game/sudoku.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/ui_framework.h"
extern "C" {
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;


extern void GX_LoadBG2Scr(void);
extern void FileLoader_ReadToBuffer(const void *name, void *dst, s32 size, s32 a);
extern void *TextMgr_Create(void *obj, void *a, void *b, s32 c, void *d, void *e, s32 f, s32 g, s32 h, const void *i);
extern void TextMgr_LoadFont(void *obj, s32 a, const void *b);
extern void TextMgr_InitObjWindow(void *obj, s32 a, void *b, s32 c, s32 d, s32 e, s32 f);
extern void TextMgr_ClearWindow(void *obj, s32 a, s32 b);
extern void Gfx_LoadMainBg0Scr(void *buf, s32 a, s32 size);
extern void *HwrMgr_Create(void *obj, s32 a);
extern void HwrMgr_ResetAll(void *obj);
extern s32 HwrMgr_AddSlot(void *obj, s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g);
extern void HwrMgr_ClearAllSlots(void *obj);
extern void SudokuScene_LoadBoard(SudokuScene *s);
extern void SudokuScene_DrawMistakeCounter(SudokuScene *s);
extern int TextMgr_DrawMessageById(void *obj, s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g, s32 h, s32 i);

extern SudokuPuzzleList *g_SudokuPuzzleList;
extern const u8 data_020cb674[];
extern const u8 data_020cb698[];
extern const u8 data_020cb6bc[];
extern const u8 data_020cb6e0[];
extern const u8 data_020cb700[];
extern const u8 data_020cb720[];
extern const u8 data_020cb73c[];
extern const u8 data_020cb758[];
extern const u8 data_020cb774[];
extern const u8 data_020cb794[];
extern const u8 data_020cb7b0[];
extern const u8 data_020cb7cc[];
extern const u8 data_020cb7f0[];
extern const u8 data_020cb810[];
extern const u8 data_020cb828[];
extern const u8 data_020cb844[];
extern const u8 data_020cb860[];
extern const u8 data_020cb87c[];

static inline void GX_SetOBJVRamModeChar(u32 mode) {
    REG_DISPCNT = (REG_DISPCNT & ~0x300010u) | mode;
}

static inline void GXS_SetOBJVRamModeChar(u32 mode) {
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x300010u) | mode;
}

static inline void *G2_GetOBJCharPtr(void) {
    return HW_OBJ_VRAM;
}

static inline void *G2S_GetOBJCharPtr(void) {
    return HW_DB_OBJ_VRAM;
}

void SudokuScene_InitScene(SudokuScene *s, u8 flag) {
    s32 i;
    s->state = 0;
    s->substate = 0;
    s->field_6c0 = 0;
    s->field_6c4 = 0;
    s->field_6c8 = -1;
    s->field_6b4 = 0;
    s->mode = g_SudokuPuzzleList->curMode;
    s->isCleared = flag;
    s->timer = 0;
    s->mistakes = 0;
    s->curCell = 0;
    s->prevCell = 0;
    s->field_11cec = 0;
    s->dx = 0;
    s->dy = 0;
    s->field_11d1c = 0;
    s->flag_11d20 = 0;
    s->canEdit = 0;
    s->flag_11ccb = 0;
    for (i = 0; i < 3; i++) {
        s->hints[i].r = -1;
        s->hints[i].c = -1;
    }
    s->flag_11cf8 = 0;
    s->flag_11cf9 = 0;
    s->flag_11cfa = 0;
    s->field_11cfc = 0;
    s->field_11d00 = 0;
    s->field_11d04 = 0;
    s->field_11d08 = 0;

    Gfx_ResetDisplayMode(3);
    GX_SetOBJVRamModeChar(0);
    GXS_SetOBJVRamModeChar(0);
    SpriteGroup_Init(&s->spriteGroup);
    GX_SetGraphicsMode(1, 2, 0);

    REG_BG0CNT = (REG_BG0CNT & 0x43) | 0x0008;
    REG_BG1CNT = (REG_BG1CNT & 0x43) | 0x0110;
    REG_BG2CNT = (REG_BG2CNT & 0x43) | 0xe418;
    REG_BG3CNT = (REG_BG3CNT & 0x43) | 0xac18;

    FileLoader_LoadWithCallback(data_020cb674, (void *)GX_LoadBG2Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cb698, (void *)GX_LoadBG2Scr, 0, 0, 0);
    s->mem_11cf0 = AppHeap_AllocArray(0x1000);
    s->mem_11cf4 = AppHeap_AllocArray(0x1000);
    FileLoader_ReadToBuffer(data_020cb6bc, s->mem_11cf4, 0x1000, 0);

    REG_BG0CNT_SUB = (REG_BG0CNT_SUB & 0x43) | 0x8004;
    REG_BG1CNT_SUB = (REG_BG1CNT_SUB & 0x43) | 0x020c;
    REG_BG2CNT_SUB = (REG_BG2CNT_SUB & 0x43) | 0x0414;
    REG_BG3CNT_SUB = (REG_BG3CNT_SUB & 0x43) | 0x8614;

    MI_DmaFill32(GXi_DmaId, G2S_GetBG0ScrPtr(), 0, 0x1000);
    MI_DmaFill32(GXi_DmaId, G2S_GetBG0CharPtr(), 0, 0x20);
    MI_DmaFill32(GXi_DmaId, G2S_GetBG3ScrPtr(), 0, 0x1000);

    FileLoader_LoadWithCallback(data_020cb6e0, (void *)GXS_LoadBG3Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cb700, (void *)Gfx_LoadSubBg3Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cb720, (void *)GX_LoadOBJ, 0, 0, 0);
    SpriteGroup_LoadSlot(&s->spriteGroup, 0, 0, data_020cb73c, data_020cb758);
    FileLoader_LoadWithCallback(data_020cb774, (void *)GXS_LoadOBJ, 0, 0, 0);
    SpriteGroup_LoadSlot(&s->spriteGroup, 1, 0, data_020cb794, data_020cb7b0);

    if (s->isCleared != 0) {
        u8 *buf = (u8 *)AppHeap_AllocArray(0x800);
        FileLoader_ReadToBuffer(Locale_FormatAssetPath(data_020cb7cc, -1), buf, 0x800, 0);
        for (s32 j = 0; j < 13; j++) {
            MIi_CpuCopyFast(buf + j * 0x80, (u8 *)G2_GetOBJCharPtr() + 0x5180 + j * 0x400, 0x80);
            MIi_CpuCopyFast(buf + j * 0x80, (u8 *)G2S_GetOBJCharPtr() + 0x5180 + j * 0x400, 0x80);
        }
        AppHeap_FreeArray(buf);
    }

    {
        void *p = AppHeap_AllocObj(0xf8);
        if (p != 0) {
            p = TextMgr_Create(p, G2_GetBG1CharPtr(), G2_GetBG1ScrPtr(), 0xe, G2S_GetBG0CharPtr(), G2S_GetBG0ScrPtr(), 0xf, 2, 1, data_020cb7f0);
        }
        s->textMgr = p;
    }

    TextMgr_LoadFont(s->textMgr, 1, data_020cb810);
    TextMgr_InitObjWindow(s->textMgr, 1, (u8 *)G2_GetOBJCharPtr() + 0x3c0, 2, 0xe, 2, 1);
    TextMgr_InitObjWindow(s->textMgr, 0, (u8 *)G2S_GetOBJCharPtr() + 0x3c0, 2, 0xe, 2, 1);
    TextMgr_ClearWindow(s->textMgr, 1, 1);
    TextMgr_ClearWindow(s->textMgr, 0, 1);
    TextMgr_ClearWindow(s->textMgr, 1, 0);
    TextMgr_ClearWindow(s->textMgr, 0, 0);

    if (g_IsLeftHanded != 0) {
        MI_DmaFill32(GXi_DmaId, G2S_GetBG0ScrPtr(), 0, 0x200);
    }

    FileLoader_LoadWithCallback(data_020cb828, (void *)GX_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cb844, (void *)GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cb860, (void *)GX_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cb87c, (void *)GXS_LoadBGPltt, 0, 0, 0);

    Canvas_Init(s->canvas, 3, 1, 0);
    Canvas_Clear(s->canvas, 0);
    Canvas_AddDrawRect(s->canvas, 0x48, 0x28, 0x6e, 0x6e);

    TouchBtnMgr_Reset(s->btnMgr);
    TouchBtnMgr_AddButton(s->btnMgr, 9, 0, 0, 0, 0x20, 0x5c);
    TouchBtnMgr_AddButton(s->btnMgr, 0xe, 0, 0x20, 0, 0xc0, 0xc0);
    TouchBtnMgr_AddButton(s->btnMgr, 0xb, 0, 0xe0, 0x70, 0x20, 0x50);
    {
        s32 h = s->isCleared != 0 ? 0x68 : 0x40;
        TouchBtnMgr_AddButton(s->btnMgr, 0xc, 0, 0xe0, 0, 0x20, h);
    }

    s->field_6a8 = 8;
    s->field_6a4 = 0xc;
    s->field_6ac = 1;

    TouchBtnMgr_Reset(s->btnMgr1);
    TouchBtnMgr_AddButton(s->btnMgr1, 9, 0, 0, 0, 0x20, 0x5c);
    TouchBtnMgr_AddButton(s->btnMgr1, 0xa, 0, 0, 0x62, 0x20, 0x5e);
    TouchBtnMgr_AddButton(s->btnMgr1, 0xb, 0, 0xe0, 0x70, 0x20, 0x50);
    TouchBtnMgr_AddButton(s->btnMgr1, 0, 0, 0xc0, 0x28, 0x1a, 0x70);
    TouchBtnMgr_AddButton(s->btnMgr1, 1, 0, 0x26, 0x28, 0x1a, 0x70);
    TouchBtnMgr_AddButton(s->btnMgr1, 2, 0, 0x48, 6, 0x70, 0x1a);
    TouchBtnMgr_AddButton(s->btnMgr1, 3, 0, 0x48, 0xa0, 0x70, 0x1a);
    TouchBtnMgr_AddButton(s->btnMgr1, 4, 0, 0xc0, 6, 0x1a, 0x1a);
    TouchBtnMgr_AddButton(s->btnMgr1, 5, 0, 0xc0, 0xa0, 0x1a, 0x1a);
    TouchBtnMgr_AddButton(s->btnMgr1, 6, 0, 0x26, 6, 0x1a, 0x1a);
    TouchBtnMgr_AddButton(s->btnMgr1, 7, 0, 0x26, 0xa0, 0x1a, 0x1a);
    TouchBtnMgr_AddButton(s->btnMgr1, 0x11, 0, 0x48, 0x28, 0x6e, 0x6e);
    TouchBtnMgr_AttachCanvas(s->btnMgr1, s->canvas);

    TouchBtnMgr_Reset(s->btnMgr2);
    TouchBtnMgr_AddButton(s->btnMgr2, 0xf, 1, 0xa0, 0x60, 0x18, 0x48);
    TouchBtnMgr_AddButton(s->btnMgr2, 0x10, 1, 0x60, 0x60, 0x18, 0x48);

    TouchBtnMgr_Reset(s->btnMgr3);
    TouchBtnMgr_AddButton(s->btnMgr3, 0xd, 0, 0, 0x20, 0x20, 0x80);

    {
        void *tmp = AppHeap_AllocArray(0x800);
        NNS_G2dMapScrToCharText(tmp, 0x20, 0x20, 0, 0, 0x20, 0, 0);
        DC_FlushRange(tmp, 0x800);
        Gfx_LoadMainBg0Scr(tmp, 0, 0x800);
        AppHeap_FreeArray(tmp);
    }

    {
        void *p = AppHeap_AllocObj(0x238);
        if (p != 0) {
            p = HwrMgr_Create(p, 1);
        }
        s->hwrMgr = p;
    }

    HwrMgr_ResetAll(s->hwrMgr);
    s->field_108a0 = HwrMgr_AddSlot(s->hwrMgr, 2, 0x48, 0x28, 0xb7, 0x97, 0x68, 0x68);
    HwrMgr_ClearAllSlots(s->hwrMgr);
    SudokuScene_LoadBoard(s);

    if (s->mode == 1 || s->mode == 2) {
        SudokuScene_DrawMistakeCounter(s);
    }
    if (s->mode == 2) {
        TextMgr_DrawMessageById(s->textMgr, 1, 0xe4, 0x8a, 0x10, 0, 1, 3, 0x60, 0x80);
        TextMgr_DrawMessageById(s->textMgr, 1, 0xe9, 0x73, 0x10, 0, 1, 1, 0x60, 0x80);
    }

    REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1200;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1900;
}
}
