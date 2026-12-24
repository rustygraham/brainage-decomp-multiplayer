#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/save_system.h"
#include "game/doc_dialog.h"
#include "game/menus.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u8 pad0[2];
    u8 f02;
} Data7184Sub;

typedef struct {
    u8 pad0[0x290];
    u8 sub_290[0x420];
    s32 f6b0;
    s32 f6b4;
    s32 f6b8;
    s32 f6bc;
    s32 f6c0;
    s32 f6c4;
    s32 f6c8;
    s32 f6cc;
    u8 f6d0;
    u8 pad6d1[3];
    void *f6d4;
    u8 f6d8;
} Obj4A2F4;

extern Data7184Sub **g_SudokuRecordSave;
extern u32 data_020cba20;
extern u32 data_020cba4c;
extern u32 data_020cba6c;
extern u32 data_020cbab8;
extern u32 data_020cba90;
extern u32 data_020cbafc;
extern u32 data_020cbae0;
extern u32 data_020cbb18;

extern void *DocDialog_Create(void *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern void Gfx_LoadMainBg3Scr(const void *src, u32 off, u32 size);
extern void Gfx_SetMainBg3Offset(s32 x, s32 y);
extern void SaveSystem_UnloadSudokuData(void);

static inline void del_7b76c(void *p) {
    if (p != 0) {
        DocDialog_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

Obj4A2F4 *SudokuMenu_Destroy(Obj4A2F4 *s) {
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    del_7b76c(s->f6d4);
    if (s->f6d8 != 0) {
        SaveSystem_UnloadSudokuData();
    }
    TouchBtnMgr_Destroy(s->sub_290);
    SpriteGroup_Destroy(s);
    return s;
}

void SudokuMenu_InitScene(Obj4A2F4 *s) {
    void *d;
    void *buf;

    s->f6b4 = 0;
    s->f6b8 = 0;
    s->f6bc = 0;
    s->f6c0 = 0;
    s->f6c4 = -1;
    s->f6b0 = 0;
    s->f6cc = -1;
    s->f6c8 = 0;
    g_PlayMode = PLAY_MODE_SUDOKU;
    s->f6d8 = 0;
    SaveSystem_LoadSudokuData(g_ActiveSaveSlot);
    s->f6d0 = ((*g_SudokuRecordSave)->f02 != 0);
    Fade_SetBlank(0);
    Gfx_ResetDisplayMode(3);

    MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg1Scr, 0, (void *)GXS_LoadBG1Char, 0, 0, 0, (void *)GXS_LoadBGPltt, g_AppMode, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cba20, -1), (void *)GXS_LoadOBJ, 0, 0, 0x4000);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cba4c, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
    FileLoader_LoadWithCallback(&data_020cba6c, (void *)GXS_LoadOBJPltt, 0, 0, 0);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, &data_020cba90, &data_020cbab8);
    SpriteGroup_LoadSlot(s, 1, 1, &data_020cbae0, &data_020cbafc);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);

    d = AppHeap_AllocObj(0x860);
    if (d != 0) {
        d = DocDialog_Create(d, g_AppMode, 0xed, 0, 4, 1, 0, 1, 1);
    }
    s->f6d4 = d;
    DocDialog_Init(s->f6d4);

    buf = AppHeap_Alloc(0x800, 0);
    NNS_G2dMapScrToCharText(buf, 0x20, 0x10, 0, 0, 0x20, 0, 0xf);
    MI_DmaFill32(GXi_DmaId, G2_GetBG3ScrPtr(), 0, 0x800);
    DC_FlushRange(buf, 0x400);
    Gfx_LoadMainBg3Scr(buf, 0, 0x400);
    AppHeap_Free(buf);

    buf = AppHeap_Alloc(0x6000, 0);
    if (SaveSystem_RenderSignatureThumbnail(g_ActiveSaveSlot, buf) == 0) {
        MI_DmaFill32(GXi_DmaId, buf, 0, 0x6000);
    }
    MI_DmaFill32(GXi_DmaId, G2_GetBG3CharPtr(), 0, 0x4000);
    DC_FlushRange(buf, 0x6000);
    GX_LoadBG3Char(buf, 0, 0x4000);
    AppHeap_Free(buf);

    FileLoader_LoadWithCallback(&data_020cbb18, (void *)GX_LoadBGPltt, 0x1e0, 0x1e0, 0x20);
    Gfx_SetMainBg3Offset(0x29, 0xd7);

    TouchBtnMgr_Reset(s->sub_290);
    TouchBtnMgr_AddButton(s->sub_290, 0, 0, 0xe0, 8, 0x20, 0x40);
    TouchBtnMgr_AddButton(s->sub_290, 1, 0, 0xac, 8, 0x30, 0xb0);
    TouchBtnMgr_AddButton(s->sub_290, 2, 0, 0x75, 8, 0x30, 0x80);
    TouchBtnMgr_AddButton(s->sub_290, 5, 0, 0x75, 0x88, 0x30, 0x30);
    TouchBtnMgr_AddButton(s->sub_290, 3, 0, 0x3e, 8, 0x30, 0x80);
    TouchBtnMgr_AddButton(s->sub_290, 6, 0, 0x3e, 0x88, 0x30, 0x30);
    if (s->f6d0 != 0) {
        TouchBtnMgr_AddButton(s->sub_290, 4, 0, 7, 8, 0x30, 0x80);
        TouchBtnMgr_AddButton(s->sub_290, 7, 0, 7, 0x88, 0x30, 0x30);
    }

    if (NNS_SndPlayerCountPlayingSeqBySeqNo(2) == 0) {
        Audio_PlaySeq(2);
    }

    REG_DISPCNT = (REG_DISPCNT & ~0x1f00U) | 0x1f00U;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00U) | 0x1200U;
}
