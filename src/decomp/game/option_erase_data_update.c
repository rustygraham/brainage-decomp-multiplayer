#include "sdk/nitro.h"
#include "game/doc_dialog.h"
#include "game/profile_scenes.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/save_system.h"
#include "game/menus.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;


extern void OptionEraseData_RenderFrame(OptionEraseDataScene *s);
extern void OptionEraseData_HandleSelect(OptionEraseDataScene *s);
extern DocDialog *DocDialog_Create(void *p, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);



extern u32 data_020ca964;
extern u32 data_020ca988;
extern u32 data_020ca9b0;
extern u32 data_020ca9d0;
extern u32 data_020ca9f0;
extern u32 data_020caa0c;
extern u32 data_020caa30;
extern u32 data_020caa54;
extern u32 data_020caa74;
extern u32 data_020caa98;
extern u32 data_020caabc;
extern u32 data_020caad8;

void OptionEraseData_InitScene(OptionEraseDataScene *s) {
    void *p;

    p = AppHeap_AllocObj(0x860);
    if (p != 0) {
        p = DocDialog_Create(p, g_AppMode, 0xc7, 4, 5, 1, 0, 1, 0);
    }
    s->docDialog = (DocDialog *)p;
    DocDialog_Init(s->docDialog);

    REG_DISPCNT_SUB &= ~0x00300010;
    Fade_SetBlank(0);

    MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, 0, (void *)GXS_LoadBGPltt, g_AppMode, 0);
    FileLoader_LoadWithCallback(&data_020ca964, (void *)GXS_LoadOBJ, 0, 0x4000, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020ca988, -1), (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020ca9b0, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
    FileLoader_LoadWithCallback(&data_020ca9d0, (void *)GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020ca9f0, (void *)GXS_LoadOBJPltt, 0x1a0, 0x1a0, 0x40);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020caa0c, -1), (void *)GXS_LoadBG3Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020caa30, -1), (void *)Gfx_LoadSubBg3Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020caa54, (void *)GXS_LoadBGPltt, 0, 0, 0);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, &data_020caa74, &data_020caa98);
    SpriteGroup_LoadSlot(s, 1, 1, &data_020caabc, &data_020caad8);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);

    TouchBtnMgr_Reset(&s->btnMgr);
    TouchBtnMgr_AddButton(&s->btnMgr, 0, 0, 0xe0, 8, 0x20, 0x40);
    TouchBtnMgr_AddButton(&s->btnMgr, 1, 1, 0x90, 0x60, 0x18, 0x40);
    TouchBtnMgr_AddButton(&s->btnMgr, 2, 1, 0x50, 0x60, 0x18, 0x40);

    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->field_6c4 = -1;
    s->field_6b0 = 0;
    s->field_6d0 = 0;
    s->field_6d4 = 0;
    s->field_6d8 = g_ActiveSaveSlot;

    REG_BG3CNT_SUB = (REG_BG3CNT_SUB & ~3) | 0;
    REG_BG0CNT_SUB = (REG_BG0CNT_SUB & ~3) | 1;
    REG_BG1CNT_SUB = (REG_BG1CNT_SUB & ~3) | 2;
    REG_BG2CNT_SUB = (REG_BG2CNT_SUB & ~3) | 3;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
}

void OptionEraseData_Update(OptionEraseDataScene *s) {
    s32 btn;

    btn = TouchBtnMgr_Update(&s->btnMgr);
    OptionEraseData_RenderFrame(s);
    DocDialog_Update(s->docDialog);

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
                s->state = 8;
                s->timer = -1;
                break;
            }
        }
        break;
    case 1:
    case 6:
        if (TouchBtnMgr_IsTriggered(&s->btnMgr) != 0) {
            s->field_6c4 = btn;
            OptionEraseData_HandleSelect(s);
        }
        break;
    case 2:
        if (s->timer > 0xf) {
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 3:
        if (s->timer == 0) {
            if (s->field_6d4 != 0) {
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
                g_NextSceneId = s->field_6c8;
                break;
            }
        }
        break;
    case 4:
        if (s->timer > 0xf) {
            DocDialog_EnqueueMessage(s->docDialog, 0xc8);
            DocDialog_AdvancePage(s->docDialog);
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 5:
        if (s->timer > 0xf) {
            s->field_6c4 = -1;
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 7:
        if (s->timer == 0) {
            DocDialog_EnqueueMessage(s->docDialog, 0xc9);
            DocDialog_AdvancePage(s->docDialog);
        } else if (s->timer > 0x1e) {
            s->state = 2;
            s->timer = -1;
            s->field_6c8 = 3;
            Audio_StopBgm(0x28);
        }
        break;
    case 8:
        switch (s->docDialog->textState == 4) {
        case 0:
            break;
        default:
            s->state = 1;
            s->timer = -1;
            break;
        }
        break;
    }

    s->timer++;
}
