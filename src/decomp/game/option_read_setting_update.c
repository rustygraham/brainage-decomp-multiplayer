#include "sdk/nitro.h"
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
    u8 pad0[0x290];
    u8 btn_mgr[0x420];
    s32 f6b0;
    s32 state;
    s32 timer;
    s32 f6bc;
    s32 f6c0;
    s32 f6c4;
    s32 f6c8;
    void *f6cc;
    s32 f6d0;
    s32 f6d4;
    s32 f6d8;
} Obj3D1EC;

extern void OptionReadSetting_RenderFrame(Obj3D1EC *s);
extern void OptionReadSetting_HandleSelect(Obj3D1EC *s);
extern void *DocDialog_Create(void *p, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);



extern u32 data_020ca7f4;
extern u32 data_020ca81c;
extern u32 data_020ca83c;
extern u32 data_020ca85c;
extern u32 data_020ca878;
extern u32 data_020ca8a0;
extern u32 data_020ca8c4;
extern u32 data_020ca8e4;
extern u32 data_020ca908;
extern u32 data_020ca92c;
extern u32 data_020ca948;

void OptionReadSetting_InitScene(Obj3D1EC *s) {
    void *p;

    p = AppHeap_AllocObj(0x860);
    if (p != 0) {
        p = DocDialog_Create(p, g_AppMode, 0xcb, 4, 7, 1, 0, 1, 0);
    }
    s->f6cc = p;
    DocDialog_Init(s->f6cc);

    REG_DISPCNT_SUB &= ~0x00300010;
    Fade_SetBlank(0);

    MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg2Scr, 0, (void *)GXS_LoadBG2Char, 0, 0, 0, (void *)GXS_LoadBGPltt, g_AppMode, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020ca7f4, -1), (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020ca81c, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
    FileLoader_LoadWithCallback(&data_020ca83c, (void *)GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020ca85c, (void *)GXS_LoadOBJPltt, 0x1a0, 0x1a0, 0x40);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020ca878, -1), (void *)GXS_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020ca8a0, (void *)Gfx_LoadSubBg1Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020ca8c4, (void *)GXS_LoadBGPltt, 0, 0, 0);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, &data_020ca8e4, &data_020ca908);
    SpriteGroup_LoadSlot(s, 1, 1, &data_020ca92c, &data_020ca948);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);

    TouchBtnMgr_Reset(&s->btn_mgr);
    TouchBtnMgr_AddButton(&s->btn_mgr, 0, 0, 0xe0, 8, 0x20, 0x40);
    TouchBtnMgr_AddButton(&s->btn_mgr, 1, 1, 0x90, 0x60, 0x18, 0x40);
    TouchBtnMgr_AddButton(&s->btn_mgr, 2, 1, 0x50, 0x60, 0x18, 0x40);

    s->state = 0;
    s->timer = 0;
    s->f6bc = 0;
    s->f6c0 = 0;
    s->f6c4 = -1;
    s->f6b0 = 0;
    s->f6d0 = 0;
    s->f6d4 = 0;
    s->f6d8 = g_ActiveSaveSlot;

    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1600;
}

void OptionReadSetting_Update(Obj3D1EC *s) {
    s32 btn;

    btn = TouchBtnMgr_Update(&s->btn_mgr);
    OptionReadSetting_RenderFrame(s);
    DocDialog_Update(s->f6cc);

    switch (s->state) {
    case 0:
        if (s->timer == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = g_FadeNextMode;
                g_FadeDirection = 1;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            switch (g_FadeMode == 0) {
            case 0:
                break;
            default:
                s->state++;
                s->timer = -1;
                s->f6bc = 0;
                s->f6c0 = 0;
                break;
            }
        }
        break;
    case 1:
        if (TouchBtnMgr_IsTriggered(&s->btn_mgr) != 0) {
            s->f6c4 = btn;
            s->f6d0 = 1;
            OptionReadSetting_HandleSelect(s);
        }
        break;
    case 2:
        if (s->timer > 0xf) {
            s->state++;
            s->timer = -1;
            s->f6bc = 0;
            s->f6c0 = 0;
        }
        break;
    case 3:
        if (s->timer == 0) {
            if (s->f6d4 != 0) {
                if (g_FadeMode == 0) {
                    g_FadeMode = 4;
                    g_FadeDirection = 0;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x10;
                    g_FadeTimer = 0;
                }
            } else {
                if (g_FadeMode == 0) {
                    g_FadeMode = 3;
                    g_FadeDirection = 0;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x10;
                    g_FadeTimer = 0;
                }
            }
        } else {
            switch (g_FadeMode == 0) {
            case 0:
                break;
            default:
                s->f6c8 = 0x4a;
                g_NextSceneId = s->f6c8;
                break;
            }
        }
        break;
    case 4:
        if (s->timer > 0x1e) {
            s->state++;
            s->timer = -1;
            s->f6bc = 0;
            s->f6c0 = 0;
            s->state = 3;
        }
        break;
    }

    s->timer++;
}
