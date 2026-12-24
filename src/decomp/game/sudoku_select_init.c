#include "game/menus.h"
#include "sdk/nnsys.h"
#include "game/ui_framework.h"
#include "sdk/nitro.h"
#include "game/doc_dialog.h"
#include "game/text_engine.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef volatile u32 vu32;

typedef struct {
    s32 f_00;
    s32 f_04;
    u8 pad_08[0x1e4];
    s32 f_1ec;
} GlobalA;

typedef struct {
    u8 pad_00[6];
    u16 f_06;
} GlobalBInner;

typedef struct {
    GlobalBInner *f_00;
} GlobalB;

extern GlobalA *g_SudokuPuzzleList;
extern GlobalB *g_SudokuSuspendSave;
extern s32 g_AppMode;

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

extern void Fade_SetBlank(s32 screens);
extern void Gfx_ResetDisplayMode(s32 a0);
extern void FileLoader_LoadWithCallback(const void *input, void *callback, u32 offset, u32 argument, u32 count);
extern void *Locale_FormatAssetPath(const void *format, ...);
extern void *AppHeap_AllocObj(u32 sz);
extern void *DocDialog_Create(void *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern void *TextMgr_Create(void *m, s32 a1, s32 a2, s32 a3, void *b1, void *b2, s32 b3, s32 c1, s32 c2, const void *path);
extern void SudokuSelect_LoadPage(SudokuSelectScene *s, s32 page);
extern void *Audio_PlaySeq(s32 argument);
extern void Gfx_LoadSubBg1Scr(const void *src, u32 off, u32 size);


void SudokuSelect_InitScene(SudokuSelectScene *s) {
    s32 i;
    s32 j;
    s32 mode;
    void *mem;

    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->field_6c4 = -1;
    s->field_6b0 = 0;
    s->animStart = 0;
    s->animBack = 0;
    s->animPrev = 0;
    s->animNext = 0;
    s->nextScene = 0;
    s->sel = -1;
    s->needSave = 0;

    s->curMode = g_SudokuPuzzleList->f_00;
    s->totalPages = (g_SudokuPuzzleList->f_1ec - 1) / 20 + 1;
    s->suspendPuzzleId = -1;
    if (g_SudokuSuspendSave->f_00->f_06 != 0xffff) {
        s->suspendPuzzleId = g_SudokuSuspendSave->f_00->f_06;
    }

    Fade_SetBlank(0);
    Gfx_ResetDisplayMode(3);

    REG_DISPCNT &= ~0x00300010;
    REG_DISPCNT_SUB &= ~0x00300010;

    FileLoader_LoadWithCallback(data_020cb8a0, (void *)GXS_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cb8c8, (void *)Gfx_LoadSubBg1Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cb8f0, (void *)GXS_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cb910, (void *)GXS_LoadOBJ, 0, 0, 0x7000);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cb938, -1), (void *)GXS_LoadOBJ, 0x1000, 0x7000, 0x1000);
    FileLoader_LoadWithCallback(data_020cb958, (void *)GXS_LoadOBJPltt, 0, 0, 0);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, data_020cb978, data_020cb9a0);
    SpriteGroup_LoadSlot(s, 1, 1, data_020cb9c8, data_020cb9e4);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);

    switch (g_SudokuPuzzleList->f_04) {
    case 1:
        mode = 2;
        break;
    case 2:
        mode = 3;
        break;
    case 3:
        mode = 4;
        break;
    }

    mem = AppHeap_AllocObj(0x860);
    if (mem != 0) {
        mem = DocDialog_Create(mem, g_AppMode, 0xf4, 5, mode, 1, 0, 1, 0);
    }
    s->docDialog = mem;
    DocDialog_Init(s->docDialog);

    TouchBtnMgr_Reset(s->btnMgr);
    TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0xe0, 0x80, 0x20, 0x40);
    TouchBtnMgr_AddButton(s->btnMgr, 1, 0, 0xe0, 0x08, 0x20, 0x40);
    TouchBtnMgr_AddButton(s->btnMgr, 2, 1, 0x11, 0xa2, 0x10, 0x10);
    TouchBtnMgr_AddButton(s->btnMgr, 3, 1, 0x11, 0x1e, 0x10, 0x10);

    for (i = 0; i < 5; i++) {
        for (j = 0; j < 4; j++) {
            TouchBtnMgr_AddButton(s->btnMgr, i * 4 + j + 4, 1, 205 - i * 37, 30 + j * 44, 16, 16);
        }
    }

    mem = AppHeap_AllocObj(0xf8);
    if (mem != 0) {
        mem = TextMgr_Create(mem, 0, 0, 15, G2S_GetBG0CharPtr(), G2S_GetBG0ScrPtr(), 15, 2, 1, data_020cba00);
    }
    s->textMgr = mem;
    TextMgr_ClearWindow(s->textMgr, 0, 1);

    SudokuSelect_LoadPage(s, 0);
    if (NNS_SndPlayerCountPlayingSeqBySeqNo(2) == 0) {
        Audio_PlaySeq(2);
    }

    REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1f00;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
}
