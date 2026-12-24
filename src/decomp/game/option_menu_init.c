#include "sdk/nnsys.h"
#include "game/menus.h"
#include "game/ui_framework.h"
#include "sdk/nitro.h"
#include "game/engine.h"
#include "game/save_system.h"
#include "game/doc_dialog.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef unsigned char u8;
typedef unsigned int u32;
typedef int s32;


extern void *DocDialog_Create(void *obj, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern s32 SaveSystem_IsFeatureUnlocked(s32 a0, s32 a1);


extern s32 g_AppMode;
extern const u8 data_020ca6cc[];
extern const u8 data_020ca6f0[];
extern const u8 data_020ca718[];
extern const u8 data_020ca738[];
extern const u8 data_020ca758[];
extern const u8 data_020ca774[];
extern const u8 data_020ca798[];
extern const u8 data_020ca7bc[];
extern const u8 data_020ca7d8[];

static inline void GXS_SetOBJVRamModeChar(u32 mode) {
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x00300010u) | mode;
}

void OptionMenu_InitScene(OptionMenuScene *self) {
    void *p;

    p = AppHeap_AllocObj(0x860);
    if (p != 0) {
        p = DocDialog_Create(p, g_AppMode, 0xc4, 4, 0, 1, 0, 1, 0);
    }
    self->docDialog = p;
    DocDialog_Init(self->docDialog);

    GXS_SetOBJVRamModeChar(0);
    Fade_SetBlank(0);
    MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg1Scr, 0, (void *)GXS_LoadBG1Char, 0, 0, 0, (void *)GXS_LoadBGPltt, g_AppMode, 0);

    FileLoader_LoadWithCallback(data_020ca6cc, (void *)GXS_LoadOBJ, 0, 0x5000, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ca6f0, -1), (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ca718, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
    FileLoader_LoadWithCallback(data_020ca738, (void *)GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ca758, (void *)GXS_LoadOBJPltt, 0x1a0, 0x1a0, 0x40);

    SpriteGroup_Init(self);
    SpriteGroup_LoadSlot(self, 1, 0, data_020ca774, data_020ca798);
    SpriteGroup_LoadSlot(self, 1, 1, data_020ca7bc, data_020ca7d8);
    SpriteGroup_SetSlotCharOffset(self, 1, 1, 0x380);

    self->state = 0;
    self->timer = 0;
    self->field_6bc = 0;
    self->field_6c0 = 0;
    self->sel = -1;
    self->field_6b0 = 0;
    self->field_6d0 = 0;
    self->hasStampOption = 0;
    self->hasTipsOption = 0;
    self->field_6dc = 0;

    TouchBtnMgr_Reset(&self->btnMgr);
    TouchBtnMgr_AddButton(&self->btnMgr, 0, 0, 0xe0, 8, 0x20, 0x40);
    TouchBtnMgr_AddButton(&self->btnMgr, 1, 0, 0xa4, 8, 0x30, 0xb0);
    TouchBtnMgr_AddButton(&self->btnMgr, 2, 0, 0x84, 8, 0x30, 0xb0);

    if (SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 10) != 0) {
        TouchBtnMgr_AddButton(&self->btnMgr, 3, 0, 0x3c, 8, 0x30, 0xb0);
        self->hasStampOption = 1;
    }
    if (SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 9) != 0) {
        TouchBtnMgr_AddButton(&self->btnMgr, 4, 0, 8, 8, 0x30, 0x80);
        self->hasTipsOption = 1;
    }
    TouchBtnMgr_AddButton(&self->btnMgr, 5, 0, 8, 0x90, 0x30, 0x28);

    if (NNS_SndPlayerCountPlayingSeqBySeqNo(4) == 0) {
        Audio_PlaySeq(4);
    }
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1200;
}
#ifdef __cplusplus
}
#endif
