#include "sdk/nitro.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/save_system.h"
#include "game/doc_dialog.h"
#include "game/menus.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 base_00[0x250];
    void *obj_250;
    s32 pad254;
    s32 pos_x;
    s32 pos_y;
    u8 pad260[8];
    s32 field_268;
    u8 pad26c[0x24];
    u8 btn_290[0x420];
    s32 field_6b0;
    s32 state_6b4;
    s32 state_6b8;
    s32 field_6bc;
    s32 field_6c0;
    s32 sel;
    s32 next_scene;
    void *obj_6cc;
    s32 anim_flag;
    s32 field_6d4;
    s32 slot;
    u8 val_6dc;
    u8 val_6dd;
} MenuScene3e;

extern void *DocDialog_Create(void *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);


static inline void GXS_SetOBJVRamModeChar(u32 mode) {
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x00300010u) | mode;
}

static inline void GXS_SetVisiblePlane(int plane) {
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00u) | (plane << 8);
}

extern const char data_020caaf4[];
extern const char data_020cab18[];
extern const char data_020cab40[];
extern const char data_020cab60[];
extern const char data_020cab80[];
extern const char data_020cab9c[];
extern const char data_020cabc0[];
extern const char data_020cabe4[];
extern const char data_020cac00[];

void OptionSetup_InitScene(MenuScene3e *s) {
    void *p = AppHeap_AllocObj(0x860);
    if (p != 0) {
        p = DocDialog_Create(p, g_AppMode, 0xca, 4, 1, 1, 0, 1, 0);
    }
    s->obj_6cc = p;
    DocDialog_Init(s->obj_6cc);

    GXS_SetOBJVRamModeChar(0);
    Fade_SetBlank(0);

    MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg1Scr, 0, (void *)GXS_LoadBG1Char, 0, 0, 0, (void *)GXS_LoadBGPltt, g_AppMode, 0);
    FileLoader_LoadWithCallback(data_020caaf4, (void *)GXS_LoadOBJ, 0, 0x4000, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cab18, -1), (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cab40, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
    FileLoader_LoadWithCallback(data_020cab60, (void *)GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cab80, (void *)GXS_LoadOBJPltt, 0x1a0, 0x1a0, 0x40);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, data_020cab9c, data_020cabc0);
    SpriteGroup_LoadSlot(s, 1, 1, data_020cabe4, data_020cac00);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);

    TouchBtnMgr_Reset(s->btn_290);
    TouchBtnMgr_AddButton(s->btn_290, 0, 0, 0xe0, 8, 0x20, 0x40);
    TouchBtnMgr_AddButton(s->btn_290, 1, 1, 0xb4, 0x60, 0x14, 0x58);
    TouchBtnMgr_AddButton(s->btn_290, 2, 1, 0x70, 0x60, 0x14, 0x58);
    TouchBtnMgr_AddButton(s->btn_290, 3, 1, 0x2c, 0x60, 0x14, 0x58);

    s->state_6b4 = 0;
    s->state_6b8 = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->sel = -1;
    s->field_6b0 = 0;
    s->anim_flag = 0;
    s->field_6d4 = 0;
    s->slot = g_ActiveSaveSlot;
    s->val_6dc = (u8)g_ReadingTextSetting;
    s->val_6dd = g_IsLeftHanded;
    GXS_SetVisiblePlane(0x12);
}

#ifdef __cplusplus
}
#endif
