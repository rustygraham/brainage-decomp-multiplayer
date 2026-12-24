#include "game/doc_dialog.h"
#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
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

typedef struct {
    u8 pad0[0x27];
    u8 f27;
} User4B;

typedef struct {
    s32 f00;
    s32 f04;
    s32 f08;
    s32 f0c;
    s32 f10;
    s32 f14;
    s32 f18;
    s32 f1c;
    s32 f20;
    s32 f24;
    u8 rg_28[0x290];
    u8 btn_2b8[0x410];
    s32 f6c8;
    s32 f6cc;
    s32 f6d0;
    s32 pad6d4;
    DocDialog *doc;
} Scene4B;

extern void SudokuGuide_AdvanceDiagram(Scene4B *s);
extern void SudokuGuide_RenderFrame(Scene4B *s);
extern DocDialog *DocDialog_Create(DocDialog *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern void Gfx_SetSubBg0Offset(s32 x, s32 y);

extern User4B **g_ProfileMetaSaves[];
extern u32 data_020cbf64;
extern u32 data_020cbf84;
extern u32 data_020cbfa8;
extern u32 data_020cbfc8;
extern u32 data_020cbfe8;
extern u32 data_020cc004;
extern u32 data_020cc028;
extern u32 data_020cc050;
extern u32 data_020cc078;
extern u32 data_020cc09c;
extern u32 data_020cc0c4;
extern u32 data_020cc0ec;
extern u32 data_020cc10c;
extern u32 data_020cc128;
extern u32 data_020cc144;
extern u32 data_020cc160;
extern u32 data_020cc198;
extern u32 data_020cc17c;
extern u32 data_020cc1d0;
extern u32 data_020cc1b4;

void SudokuGuide_InitScene(Scene4B *s) {
    Gfx_ResetDisplayMode(3);

    if (g_AppMode == APP_MODE_QUICK_PLAY) {
        DocDialog *d = (DocDialog *)AppHeap_AllocObj(0x860);
        if (d != 0) {
            d = DocDialog_Create(d, g_AppMode, 0xef, 5, 1, 1, 0, 1, 0);
        }
        s->doc = d;
    } else {
        DocDialog *d = (DocDialog *)AppHeap_AllocObj(0x860);
        if (d != 0) {
            d = DocDialog_Create(d, g_AppMode, 0xee, 5, 0, 1, 0, 1, 0);
        }
        s->doc = d;
    }

    DocDialog_Init(s->doc);
    REG_DISPCNT_SUB &= 0xffcfffef;
    Fade_SetBlank(0);

    MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg2Scr, 0, (void *)GXS_LoadBG2Char, 0, 0, 2, (void *)GXS_LoadBGPltt, g_AppMode, 0);
    FileLoader_LoadWithCallback(&data_020cbf64, (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cbf84, -1), (void *)GXS_LoadOBJ, 0, 0x3000, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cbfa8, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
    FileLoader_LoadWithCallback(&data_020cbfc8, (void *)GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020cbfe8, (void *)GXS_LoadOBJPltt, 0x1a0, 0x1a0, 0x40);
    FileLoader_LoadWithCallback(&data_020cc004, (void *)GXS_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cc028, -1), (void *)GXS_LoadBG1Char, 0, 0x5000, 0);

    if (g_AppMode == APP_MODE_QUICK_PLAY) {
        FileLoader_LoadWithCallback(&data_020cc050, (void *)Gfx_LoadSubBg1Scr, 0, 0, 0);
    } else {
        FileLoader_LoadWithCallback(&data_020cc078, (void *)Gfx_LoadSubBg1Scr, 0, 0, 0);
    }

    MI_DmaFill32(GXi_DmaId, G2S_GetBG0CharPtr(), 0, 0x4000);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cc09c, -1), (void *)GXS_LoadBG0Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cc0c4, -1), (void *)Gfx_LoadSubBg0Scr, 0, 0, 0);
    Gfx_SetSubBg0Offset(0, 4);
    FileLoader_LoadWithCallback(&data_020cc0ec, (void *)GXS_LoadBGPltt, 0, 0, 0);

    if (g_AppMode != APP_MODE_QUICK_PLAY) {
        FileLoader_LoadWithCallback(&data_020cc10c, (void *)GXS_LoadBGPltt, 0x100, 0x180, 0x20);
        FileLoader_LoadWithCallback(&data_020cc128, (void *)GX_LoadBGPltt, 0x100, 0x180, 0x20);
    } else {
        FileLoader_LoadWithCallback(&data_020cc144, (void *)GXS_LoadBGPltt, 0x160, 0x180, 0x20);
        FileLoader_LoadWithCallback(&data_020cc160, (void *)GX_LoadBGPltt, 0x160, 0x180, 0x20);
    }

    HW_DB_BG_PLTT_VU16[0] = 0x7fff;
    SpriteGroup_Init(s->rg_28);
    SpriteGroup_LoadSlot(s->rg_28, 1, 0, &data_020cc17c, &data_020cc198);
    SpriteGroup_LoadSlot(s->rg_28, 1, 1, &data_020cc1b4, &data_020cc1d0);
    SpriteGroup_SetSlotCharOffset(s->rg_28, 1, 1, 0x380);

    TouchBtnMgr_Reset(s->btn_2b8);
    TouchBtnMgr_AddButton(s->btn_2b8, 0, 0, 0xe0, 8, 0x20, 0x40);
    TouchBtnMgr_AddButton(s->btn_2b8, 1, 0, 0xe0, 0x80, 0x20, 0x40);
    s->f6cc = 0xcf3;
    s->f6c8 = 1;
    TouchBtnMgr_AddButton(s->btn_2b8, 2, 0, 0, 0, 0xdf, 0xbf);

    s->f00 = 0;
    s->f04 = 0;
    s->f08 = 0;
    s->f0c = 0;
    s->f14 = -1;
    s->f1c = 0;
    s->f20 = 1;
    s->f18 = 0;
    s->f24 = 0;

    G2x_SetBlendAlpha_((volatile u32 *)&REG_BLDCNT_SUB, 1, 0x1e, 0xe, 2);
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1600;

    if (g_AppMode == APP_MODE_DAILY_TRAINING && NNS_SndPlayerCountPlayingSeqBySeqNo(2) == 0) {
        Audio_PlaySeq(2);
    }
}

void SudokuGuide_Update(Scene4B *s) {
    s32 touch;

    touch = TouchBtnMgr_Update(s->btn_2b8);
    if (s->doc != 0) {
        s->f6d0 = (s->doc->textState == 1);
    }
    DocDialog_Update(s->doc);
    s->f00 = 0;

    if (s->f04 == 0) {
        switch ((int)(s->doc->textState == 4)) {
        case 0:
            break;
        default:
            s->f04 = 1;
            SpriteGroup_ResetSlotAnims(s->rg_28, 1, 0);
            break;
        }
    }

    if (s->doc->diagramStep >= 0 && s->f20 != s->doc->diagramStep) {
        s->f20 = s->doc->diagramStep;
        if (s->f1c < 0xa) {
            SudokuGuide_AdvanceDiagram(s);
        }
    }

    switch ((int)(s->f08)) {
    case 0:
        if (s->f0c++ == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = g_FadeNextMode;
                g_FadeDirection = 1;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            switch ((int)(g_FadeMode == 0)) {
            case 0:
                break;
            default:
                s->f08 = 1;
                s->f0c = 0;
                break;
            }
        }
        break;
    case 1:
        {
            s32 st = s->doc->textState;
            switch ((int)(st == 4)) {
            default:
                goto set_f00;
            case 0:
                switch ((int)(st == 1)) {
                case 0:
                    break;
                default:
                set_f00:
                    s->f00 = 1;
                    break;
                }
                break;
            }
        }
        if (TouchBtnMgr_IsTriggered(s->btn_2b8) != 0) {
            switch (touch) {
            case 0:
                s->f14 = touch;
                s->f18 = 0;
                s->f08 = 3;
                if (g_AppMode == APP_MODE_QUICK_PLAY) {
                    s->f10 = 4;
                } else {
                    if ((*g_ProfileMetaSaves[g_ActiveSaveSlot])->f27 != 0) {
                        s->f10 = 0x7c;
                    } else {
                        s->f10 = 0x19;
                    }
                }
                Audio_PlaySfx(0);
                break;
            case 1:
                if (s->f00 != 0) {
                    s32 st;
                    s->f14 = touch;
                    s->f08 = 2;
                    st = s->doc->textState;
                    switch ((int)(st == 4)) {
                    default:
                        s->f08 = 3;
                        if (g_AppMode == APP_MODE_QUICK_PLAY) {
                            s->f10 = 0x43;
                            Audio_StopBgm(0x28);
                        } else {
                            s32 slot = g_ActiveSaveSlot;
                            s->f10 = 0x7c;
                            (*g_ProfileMetaSaves[slot])->f27 = 1;
                            SaveSystem_FlushSlotMeta(slot);
                        }
                        Audio_PlaySfx(0x13);
                        break;
                    case 0:
                        switch ((int)(st == 1)) {
                        case 0:
                            break;
                        default:
                            DocDialog_AdvancePage(s->doc);
                            s->f18 = 0;
                            Audio_PlaySfx(0x13);
                            break;
                        }
                        break;
                    }
                }
                break;
            case 2:
                s->f18 = 0x50;
                break;
            }
        } else if (TouchBtnMgr_IsHeld(s->btn_2b8) != 0) {
            if (touch == 2) {
                s->f18 = 0x50;
            }
        }
        break;
    case 2:
        if (s->f0c++ > 0x14) {
            s->f08 = 1;
            s->f14 = -1;
            s->f0c = 0;
        }
        break;
    case 3:
        if (s->f0c++ > 0xf) {
            s->f08 = 4;
            s->f0c = 0;
        }
        break;
    case 4:
        if (s->f0c++ == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = 3;
                g_FadeDirection = 0;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            switch ((int)(g_FadeMode == 0)) {
            case 0:
                break;
            default:
                g_NextSceneId = s->f10;
                break;
            }
        }
        break;
    }

    SudokuGuide_RenderFrame(s);
    if (s->f18 != 0) {
        s->f18--;
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1700;
    } else {
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1600;
    }
}
