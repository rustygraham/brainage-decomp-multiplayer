#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/save_system.h"
#include "game/doc_dialog.h"
#include "game/menus.h"
#include "game/ui_framework.h"
#include "game/engine.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;


extern ProfileMetaBlock **g_ProfileMetaSaves[];
extern s32 g_AppMode;

extern const char data_020cac1c[];
extern const char data_020cac44[];
extern const char data_020cac64[];
extern const char data_020cac84[];
extern const char data_020caca0[];
extern const char data_020cacc0[];
extern const char data_020cace8[];
extern const char data_020cad10[];
extern const char data_020cad2c[];

extern DocDialog *DocDialog_Create(DocDialog *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);

extern void OptionTips_RenderFrame(OptionTipsScene *s);
extern void OptionTips_HandleSelect(OptionTipsScene *s);

void OptionTips_InitScene(OptionTipsScene *s) {
    DocDialog *dlg;
    s32 x, y, i;

    dlg = (DocDialog *)AppHeap_AllocObj(0x860);
    if (dlg != 0) {
        dlg = DocDialog_Create(dlg, g_AppMode, 0xce, 4, 3, 1, 0, 1, 0);
    }
    s->docDialog = dlg;
    DocDialog_Init(s->docDialog);

    REG_DISPCNT_SUB &= 0xffcfffefu;
    Fade_SetBlank(0);
    MenuBg_LoadHeaderBelt(Gfx_LoadSubBg0Scr, 0, GXS_LoadBG0Char, 0, 0, 2, GXS_LoadBGPltt, g_AppMode, 0);

    FileLoader_LoadWithCallback(data_020cac1c, GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cac44, -1), GXS_LoadOBJ, 0, 0x7000, 0x1000);
    FileLoader_LoadWithCallback(data_020cac64, GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cac84, GXS_LoadOBJPltt, 0x120, 0x120, 0xc0);
    FileLoader_LoadWithCallback(data_020caca0, GXS_LoadBGPltt, 0, 0, 0);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, data_020cacc0, data_020cace8);
    SpriteGroup_LoadSlot(s, 1, 1, data_020cad10, data_020cad2c);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);

    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->sel = -1;
    s->field_6b0 = 0;
    s->field_6d0 = 0;
    s->fadeType = 0;
    s->selectedTip = -1;
    s->unlockedTipsMask = (*g_ProfileMetaSaves[g_ActiveSaveSlot])->unlockedTipsMask;

    TouchBtnMgr_Reset(s->btnMgr);
    s->btnKeyMask = 0xcf3;
    s->btnKeyId = 1;
    TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0xe0, 8, 0x20, 0x40);
    TouchBtnMgr_AddButton(s->btnMgr, 1, 0, 0xe0, 0x78, 0x20, 0x40);

    x = 0xca;
    y = 0x1e;
    for (i = 0; i < 0x17; i++) {
        if (s->unlockedTipsMask & (1u << i)) {
            TouchBtnMgr_AddButton(s->btnMgr, i + 2, 1, x, y, 0x10, 0x10);
        }
        if (i % 4 == 3) {
            x -= 0x24;
            y = 0x1e;
        } else {
            y += 0x2c;
        }
    }

    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00u) | 0x1100u;
}

void OptionTips_Update(OptionTipsScene *s) {
    s32 btn = TouchBtnMgr_Update(s->btnMgr);
    if (s->docDialog != 0) {
        s->btnKeyEnabled = (s->docDialog->textState == 1);
    }
    OptionTips_RenderFrame(s);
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
            default:
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                break;
            case 0:
                break;
            }
        }
        break;
    case 1:
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
            s->field_6d0 = 1;
            s->sel = btn;
            OptionTips_HandleSelect(s);
        }
        if (s->selectedTip >= 0) {
            switch (s->docDialog->textState == 4) {
            default:
                s->sel = -1;
                s->selectedTip = -1;
                break;
            case 0:
                break;
            }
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
            if (s->fadeType != 0) {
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
            default:
                g_NextSceneId = s->nextScene;
                break;
            case 0:
                break;
            }
        }
        break;
    }
    s->timer++;
}

void OptionTips_HandleSelect(OptionTipsScene *s) {
    switch (s->sel) {
    case 0:
        s->state++;
        s->timer = -1;
        s->field_6bc = 0;
        s->field_6c0 = 0;
        s->fadeType = 1;
        s->nextScene = 0x49;
        Audio_PlaySfx(0);
        break;
    case 1:
        switch (s->docDialog->textState == 1) {
        default:
            DocDialog_AdvancePage(s->docDialog);
            Audio_PlaySfx(0x13);
            break;
        case 0:
            break;
        }
        break;
    default:
        switch (s->docDialog->textState == 4) {
        default:
            s->selectedTip = s->sel - 2;
            if (s->unlockedTipsMask & (1u << s->selectedTip)) {
                DocDialog_EnqueueMessage(s->docDialog, s->selectedTip + 0x86);
                DocDialog_AdvancePage(s->docDialog);
                Audio_PlaySfx(0x28);
            }
            break;
        case 0:
            break;
        }
        break;
    }
}

void OptionTips_RenderFrame(OptionTipsScene *s) {
    s32 x, y, i;

    SpriteGroup_SelectSprite(s, 1, 1, (s->sel == 0) ? 1 : 0);
    s->renderX = 0x100000;
    s->renderY = 0;
    SpriteGroup_SubmitSprite(s);

    if (s->selectedTip >= 0) {
        SpriteGroup_SelectSprite(s, 1, 1, ((u32)(s->docDialog->textState == 1)) ? 4 : 5);
    } else {
        switch (s->docDialog->textState == 4) {
        case 0:
            SpriteGroup_SelectSprite(s, 1, 1, ((u32)(s->docDialog->textState == 1)) ? 4 : 5);
            break;
        default:
            SpriteGroup_SelectSprite(s, 1, 1, 0xb);
            break;
        }
    }
    s->renderAnimFlag = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
    s->renderX = 0x100000;
    s->renderY = 0xc0000;
    SpriteGroup_SubmitSprite(s);

    x = 0xca;
    y = 0x1e;
    for (i = 0; i < 0x17; i++) {
        if (s->unlockedTipsMask & (1u << i)) {
            SpriteGroup_SelectSprite(s, 1, 0, (s->selectedTip == i) ? (i * 2 + 1) : (i * 2));
            if (s->selectedTip >= 0 && s->selectedTip != i) {
                s->renderPal = 5;
            }
            s->renderX = x << 12;
            s->renderY = y << 12;
            SpriteGroup_SubmitSprite(s);
        }
        if (i % 4 == 3) {
            x -= 0x24;
            y = 0x1e;
        } else {
            y += 0x2c;
        }
    }

    SpriteGroup_SelectSprite(s, 1, 0, 0x3c);
    s->renderX = 0x16000;
    s->renderY = 0xa2000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_FlushPanel(s, 1);
}
