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
    u8 pad0[0x28];
    u8 f28;
    u8 f29;
    u8 f2a;
} User4A;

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
    s32 f28;
    s32 f2c;
    u8 pal_30[6][0x20];
    u32 ff0;
    u8 rg_f4[0x250];
    void *f344;
    s32 pad348;
    s32 f34c;
    s32 f350;
    u8 pad354[8];
    s32 f35c;
    u8 pad360[0x18];
    s32 f378;
    u8 pad37c[8];
    u8 btn_384[0x410];
    s32 f794;
    s32 f798;
    s32 f79c;
    s32 pad7a0;
    DocDialog *doc;
} Scene4A;

extern void SudokuPuzzleList_FreeGlobal(void);
extern DocDialog *DocDialog_Create(DocDialog *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern void Gfx_SetSubBg0Offset(s32 x, s32 y);
extern void FileLoader_ReadSlice(const void *input, s32 offset, void *destination, u32 count);

extern User4A **g_ProfileMetaSaves[];
extern u32 data_020cbb34;
extern u32 data_020cbb60;
extern u32 data_020cbb80;
extern u32 data_020cbbac;
extern u32 data_020cbbc8;
extern u32 data_020cbbf4;
extern u32 data_020cbc20;
extern u32 data_020cbc48;
extern u32 data_020cbc70;
extern u32 data_020cbc9c;
extern u32 data_020cbcf0;
extern u32 data_020cbcc8;
extern u32 data_020cbd34;
extern u32 data_020cbd18;

void SudokuLesson_RenderFrame(Scene4A *s);

void SudokuLesson_InitScene(Scene4A *s) {
    Gfx_ResetDisplayMode(3);

    if (g_CurSceneId == SCENE_SUDOKU_LESSON) {
        DocDialog *d = (DocDialog *)AppHeap_AllocObj(0x860);
        if (d != 0) {
            d = DocDialog_Create(d, g_AppMode, 0xf0, 5, 2, 1, 0, 1, 0);
        }
        s->doc = d;
        s->f20 = 9;
        s->f28 = 2;
    } else if (g_CurSceneId == SCENE_SUDOKU_LESSON_ALT1) {
        DocDialog *d = (DocDialog *)AppHeap_AllocObj(0x860);
        if (d != 0) {
            d = DocDialog_Create(d, g_AppMode, 0xf1, 5, 3, 1, 0, 1, 0);
        }
        s->doc = d;
        s->f20 = 8;
        s->f28 = 0xc;
    } else if (g_CurSceneId == SCENE_SUDOKU_LESSON_ALT2) {
        DocDialog *d = (DocDialog *)AppHeap_AllocObj(0x860);
        if (d != 0) {
            d = DocDialog_Create(d, g_AppMode, 0xf2, 5, 4, 1, 0, 1, 0);
        }
        s->doc = d;
        s->f20 = 0xa;
        s->f28 = 0x15;
    }

    DocDialog_Init(s->doc);
    REG_DISPCNT_SUB &= 0xffcfffef;
    Fade_SetBlank(0);

    MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg2Scr, 0, (void *)GXS_LoadBG2Char, 0, 0, 2, (void *)GXS_LoadBGPltt, g_AppMode, 0);
    FileLoader_LoadWithCallback(&data_020cbb34, (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cbb60, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
    FileLoader_LoadWithCallback(&data_020cbb80, (void *)GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020cbbac, (void *)GXS_LoadOBJPltt, 0x1a0, 0x1a0, 0x40);
    FileLoader_LoadWithCallback(&data_020cbbc8, (void *)GXS_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020cbbf4, (void *)Gfx_LoadSubBg1Scr, 0, 0, 0);

    MI_DmaFill32(GXi_DmaId, G2S_GetBG0CharPtr(), 0, 0x4000);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cbc20, -1), (void *)GXS_LoadBG0Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cbc48, -1), (void *)Gfx_LoadSubBg0Scr, 0, 0, 0);
    Gfx_SetSubBg0Offset(0, 4);
    FileLoader_LoadWithCallback(&data_020cbc70, (void *)GXS_LoadBGPltt, 0, 0, 0);
    FileLoader_ReadSlice(&data_020cbc9c, 0, s->pal_30, 0xc0);

    HW_DB_BG_PLTT_VU16[0] = 0x7fff;
    SpriteGroup_Init(s->rg_f4);
    SpriteGroup_LoadSlot(s->rg_f4, 1, 0, &data_020cbcc8, &data_020cbcf0);
    SpriteGroup_LoadSlot(s->rg_f4, 1, 1, &data_020cbd18, &data_020cbd34);
    SpriteGroup_SetSlotCharOffset(s->rg_f4, 1, 1, 0x380);

    TouchBtnMgr_Reset(s->btn_384);
    TouchBtnMgr_AddButton(s->btn_384, 0, 0, 0xe0, 8, 0x20, 0x40);
    TouchBtnMgr_AddButton(s->btn_384, 1, 0, 0xe0, 0x80, 0x20, 0x40);
    s->f798 = 0xcf3;
    s->f794 = 1;
    TouchBtnMgr_AddButton(s->btn_384, 2, 0, 0, 0, 0xdf, 0xbf);

    s->f00 = 0;
    s->f04 = 0;
    s->f08 = 0;
    s->f0c = 0;
    s->f14 = -1;
    s->f18 = 0;
    s->f2c = 0;
    s->ff0 = 0;
    if (g_CurSceneId == SCENE_SUDOKU_LESSON) {
        s->f1c = -1;
        s->f24 = -1;
    } else {
        s->f1c = 0;
        s->f24 = 1;
    }

    G2x_SetBlendAlpha_((volatile u32 *)&REG_BLDCNT_SUB, 1, 0x1e, 0xe, 2);
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1600;
}

void SudokuLesson_Update(Scene4A *s) {
    s32 touch;

    touch = TouchBtnMgr_Update(s->btn_384);
    if (s->doc != 0) {
        s->f79c = (s->doc->textState == 1);
    }
    DocDialog_Update(s->doc);
    s->f00 = 0;

    if (s->f04 == 0) {
        switch ((int)(s->doc->textState == 4)) {
        case 0:
            break;
        default:
            s->f04 = 1;
            SpriteGroup_ResetSlotAnims(s->rg_f4, 1, 0);
            break;
        }
    }

    if (s->doc->diagramStep >= 0 && s->f24 != s->doc->diagramStep) {
        s->f24 = s->doc->diagramStep;
        if (s->f1c < s->f20) {
            s->f1c++;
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
        if (TouchBtnMgr_IsTriggered(s->btn_384) != 0) {
            switch (touch) {
            case 0:
                s->f14 = touch;
                s->f18 = 0;
                s->f08 = 3;
                if (g_AppMode == APP_MODE_QUICK_PLAY) {
                    s->f10 = 4;
                } else {
                    s->f10 = 0x7c;
                    SudokuPuzzleList_FreeGlobal();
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
                            s->f10 = 0x7d;
                            if (g_CurSceneId == SCENE_SUDOKU_LESSON) {
                                (*g_ProfileMetaSaves[slot])->f28 = 1;
                            } else if (g_CurSceneId == SCENE_SUDOKU_LESSON_ALT1) {
                                (*g_ProfileMetaSaves[slot])->f29 = 1;
                            } else if (g_CurSceneId == SCENE_SUDOKU_LESSON_ALT2) {
                                (*g_ProfileMetaSaves[slot])->f2a = 1;
                            }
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
        } else if (TouchBtnMgr_IsHeld(s->btn_384) != 0) {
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

    SudokuLesson_RenderFrame(s);
    if (s->f18 != 0) {
        s->f18--;
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1700;
    } else {
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1600;
    }
}

void SudokuLesson_RenderFrame(Scene4A *s) {
    if (s->f2c++ >= 6) {
        s->f2c = 0;
        s->ff0++;
        if (s->ff0 > 5) {
            s->ff0 = 0;
        }
        GXS_LoadOBJPltt(s->pal_30[s->ff0], 0x160, 0x20);
    }

    SpriteGroup_SelectSprite(s->rg_f4, 1, 1, (s->f14 == 0) ? 1 : 0);
    s->f34c = 0x100000;
    s->f350 = 0;
    SpriteGroup_SubmitSprite(s->rg_f4);

    {
        s32 st = s->doc->textState;
        switch ((int)(st == 4)) {
        default:
            SpriteGroup_SelectSprite(s->rg_f4, 1, 1, (s->f14 == 1) ? 3 : 2);
            break;
        case 0:
            switch ((int)(st == 1)) {
            default:
                SpriteGroup_SelectSprite(s->rg_f4, 1, 1, 4);
                break;
            case 0:
                SpriteGroup_SelectSprite(s->rg_f4, 1, 1, (s->f14 == 1) ? 5 : 0xb);
                break;
            }
            break;
        }
    }
    s->f35c = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->f344, 0x1000);
    s->f34c = 0x100000;
    s->f350 = 0xc0000;
    SpriteGroup_SubmitSprite(s->rg_f4);

    if (s->f24 > 0) {
        SpriteGroup_SelectSprite(s->rg_f4, 1, 0, s->f28 + s->f1c);
        s->f35c = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->f344, 0x1000);
        s->f378 = 1;
        s->f34c = 0x80000;
        s->f350 = 0x60000;
        SpriteGroup_SubmitSprite(s->rg_f4);
    }

    if (s->f18 != 0) {
        SpriteGroup_SelectSprite(s->rg_f4, 1, 0, 0);
        s->f35c = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->f344, 0x1000);
        s->f34c = 0x100000;
        s->f350 = 0xc0000;
        SpriteGroup_SubmitSprite(s->rg_f4);

        SpriteGroup_SelectSprite(s->rg_f4, 1, 0, 1);
        s->f35c = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->f344, 0x1000);
        s->f34c = 0x80000;
        s->f350 = 0x60000;
        SpriteGroup_SubmitSprite(s->rg_f4);
    }

    SpriteGroup_FlushPanel(s->rg_f4, 1);
}