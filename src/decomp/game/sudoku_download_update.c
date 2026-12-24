#include "game/scene_ids.h"
#include "sdk/nnsys.h"
#include "game/doc_dialog.h"
#include "game/wireless.h"
#include "game/menu_scenes.h"
#include "game/ui_framework.h"
#include "sdk/nitro.h"
#include "game/engine.h"
#include "game/save_system.h"
#include "game/text_engine.h"
#include "game/menus.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;


extern WhCommCtx *g_WhCommCtx;
extern void *g_WbtDownloadBuf;
extern s32 g_WbtDownloadSize;
extern s32 g_WbtDownloadStatus;
extern s32 g_WhCommDisconnectFlag;
extern s32 g_AppMode;

extern const s8 data_020d1f08[];
extern const s8 data_020d1f28[];
extern const s8 data_020d1f58[];
extern const s8 data_020d1f78[];
extern const s8 data_020d1fa8[];
extern const s8 data_020d1fc4[];
extern const s8 data_020d1ff0[];
extern const s8 g_SudokuDlSprPath0[];
extern const s8 g_SudokuDlSprPath1[];
extern const s8 g_SudokuDlSubBg2CharPath[];
extern const s8 g_SudokuDlSubBg2ScrPath[];
extern const s8 g_SudokuDlSubBg3CharPath[];
extern const s8 g_SudokuDlSubBg3ScrPath[];
extern const s8 g_SudokuDlSubBgPlttPath[];

extern u8 SaveSystem_IsAsyncSaveBusy(void);
extern void WhComm_SetMode(void *ctx, s32 mode);
extern s32 TextMgr_CountLines(void *m, const void *str);
extern void SaveSystem_StartDownloadSudokuSave(void *a0);
extern s32 SaveSystem_FinishDownloadSudokuSave(void);
extern void TextMgr_ClearRect(void *m, s32 is_main, s32 a2, s32 a3, s32 a4, s32 a5, s32 is_bg);
extern DocDialog *DocDialog_Create(void *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern void *TextMgr_Create(void *m, s32 a1, s32 a2, s32 a3, void *b1, void *b2, s32 b3, s32 c1, s32 c2, const void *path);
extern void Gfx_SetSubBg2Offset(s32 x, s32 y);
extern void Gfx_SetSubBg3Offset(s32 x, s32 y);

void SudokuDownload_RenderSprites(SudokuDownloadScene *s);

void SudokuDownload_Update(SudokuDownloadScene *s) {
    s32 btn;

    btn = TouchBtnMgr_Update(s->btnMgr);
    if (s->docDialog != 0) {
        s->btnKeyEnabled = (s->docDialog->textState == 1);
    }
    SudokuDownload_RenderSprites(s);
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
            TextMgr_ClearWindow(s->textMgr, 0, 1);
            TextMgr_DrawMessageById(s->textMgr, 0, 0xea, 0x77, 0, 0, 1, 7, 0x60, 0x77);
        } else {
            switch (g_FadeMode == 0) {
            default:
                WhComm_SetMode(g_WhCommCtx, 4);
                g_WbtDownloadBuf = s->dlBuf;
                g_WbtDownloadSize = 0x800;
                s->state = 1;
                s->timer = -1;
                break;
            case 0:
                break;
            }
        }
        break;
    case 1:
        switch (s->docDialog->textState == 4) {
        default:
            if (s->field_6bc == 0) {
                DocDialog_EnqueueMessage(s->docDialog, 0x103);
                s->field_6bc++;
            } else if (s->field_6bc == 1) {
                if (s->field_6e0 != 0) {
                    DocDialog_EnqueueMessage(s->docDialog, 0x104);
                    DocDialog_AdvancePage(s->docDialog);
                    s->field_6bc++;
                }
                s->field_6dc++;
            }
            break;
        case 0:
            break;
        }
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
            switch (btn) {
            case 0:
                g_WhCommCtx->abortFlag = 1;
                s->state = 5;
                s->timer = -1;
                Audio_PlaySfx(0);
                break;
            case 1:
                switch (s->docDialog->textState == 1) {
                default:
                    DocDialog_AdvancePage(s->docDialog);
                    s->field_6c0 = 0x14;
                    Audio_PlaySfx(0x13);
                    if (s->field_6bc == 1) {
                        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1b00;
                    }
                    break;
                case 0:
                    break;
                }
                break;
            case 2:
                if (s->field_6e0 != 0 && s->field_6bc == 2) {
                    switch (s->docDialog->textState == 4) {
                    default:
                        s->state = 2;
                        s->timer = -1;
                        Audio_PlaySeq(0x10);
                        s->field_6d8 = 1;
                        DocDialog_EnqueueMessage(s->docDialog, 0x105);
                        DocDialog_AdvancePage(s->docDialog);
                        break;
                    case 0:
                        break;
                    }
                }
                break;
            }
            s->field_6c4 = btn;
        } else {
            s32 v = g_WbtDownloadStatus;
            if (s->field_6dc >= 0x3c && v == 1) {
                switch (s->docDialog->textState == 4) {
                default:
                    if (s->field_6e0 == 0) {
                        u8 *str = s->dlBuf + 0x40;
                        s32 lines = TextMgr_CountLines(s->textMgr, str);
                        TextMgr_ClearWindow(s->textMgr, 0, 1);
                        TextMgr_DrawString(s->textMgr, 0, str, 0xa0, 0x10, 0, 1, 7, 0x60, (lines <= 1) ? 0xb0 : 0xba);
                        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
                    }
                    s->field_6e0 = 1;
                    break;
                case 0:
                    break;
                }
            }
        }
        break;
    case 2:
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
            if (btn == 0) {
                g_WhCommCtx->abortFlag = 1;
                s->state = 5;
                s->timer = -1;
                s->field_6c4 = btn;
            }
        } else if (s->timer >= 0xb4) {
            switch (g_WhCommCtx->mode != 0) {
            default:
                g_WhCommCtx->abortFlag = 1;
                break;
            case 0:
                if (s->field_6e8 == 0) {
                    switch (s->docDialog->textState == 4) {
                    default:
                        s->field_6e8 = 1;
                        s->field_6d8 = 0xf;
                        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1700;
                        SudokuDownload_RenderSprites(s);
                        SaveSystem_StartDownloadSudokuSave(s->dlBuf);
                        s->state = 3;
                        s->timer = -1;
                        s->field_6bc = 0;
                        break;
                    case 0:
                        break;
                    }
                }
                break;
            }
        }
        break;
    case 3:
        if (SaveSystem_IsAsyncSaveBusy() == 0) {
            if (s->field_6bc == 0) {
                if (SaveSystem_FinishDownloadSudokuSave() == 3) {
                    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1b00;
                    TextMgr_ClearRect(s->textMgr, 0, 0x5f, 0, 0x30, 0xc0, 1);
                    TextMgr_DrawMessageById(s->textMgr, 0, 0xec, 0x77, 0, 0, 1, 7, 0x60, 0x77);
                    DocDialog_EnqueueMessage(s->docDialog, 0x106);
                    DocDialog_AdvancePage(s->docDialog);
                } else {
                    SaveSystem_ShowFatalError(1);
                }
                s->field_6bc++;
            } else if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0 && btn == 0) {
                g_WhCommCtx->abortFlag = 1;
                s->state = 5;
                s->timer = -1;
                Audio_PlaySfx(0);
                s->field_6c4 = btn;
            }
        }
        break;
    case 4:
        if (s->field_6bc == 0) {
            switch (s->docDialog->textState == 1) {
            default:
                goto do_108;
            case 0:
                switch (s->docDialog->textState == 4) {
                default:
                do_108:
                    DocDialog_EnqueueMessage(s->docDialog, 0x108);
                    DocDialog_AdvancePage(s->docDialog);
                    s->field_6bc++;
                    break;
                case 0:
                    break;
                }
                break;
            }
        }
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0 && btn == 0) {
            g_WhCommCtx->abortFlag = 1;
            s->state = 5;
            s->timer = -1;
            Audio_PlaySfx(0);
            s->field_6c4 = btn;
        }
        break;
    case 5:
        if (s->timer == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = 3;
                g_FadeDirection = 0;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            switch (g_FadeMode == 0) {
            default:
                switch (g_WhCommCtx->mode == 0) {
                default:
                    g_NextSceneId = SCENE_WIRELESS_MENU;
                    break;
                case 0:
                    break;
                }
                break;
            case 0:
                break;
            }
        }
        break;
    }

    if (s->field_6e4 == 0 && g_WhCommDisconnectFlag != 0) {
        s->state = 4;
        s->timer = -1;
        TextMgr_ClearWindow(s->textMgr, 0, 1);
        TextMgr_DrawMessageById(s->textMgr, 0, 0xed, 0x77, 0, 0, 1, 7, 0x60, 0x77);
        s->field_6bc = 0;
    }
    s->field_6e4 = g_WhCommDisconnectFlag;

    if (s->field_6d8 != 0) {
        s->field_6d8 = Math_Approach(s->field_6d8, 0xf, 1);
    }
    s->field_6c0 = Math_Approach(s->field_6c0, 0, 1);
    s->timer++;
}

void SudokuDownload_RenderSprites(SudokuDownloadScene *s) {
    SpriteGroup_SelectSprite(s, 1, 1, (s->field_6c4 == 0) ? 1 : 0);
    s->renderX = 0x100000;
    s->renderY = 0;
    if (s->state == 3 && SaveSystem_IsAsyncSaveBusy() != 0) {
        s->renderField280 = 9;
    }
    SpriteGroup_SubmitSprite(s);

    switch (s->docDialog->textState == 1) {
    default:
        goto draw_45;
    case 0:
        if (s->field_6c0 != 0) {
        draw_45:
            SpriteGroup_SelectSprite(s, 1, 1, (s->field_6c0 != 0) ? 5 : 4);
        } else {
            SpriteGroup_SelectSprite(s, 1, 1, 0xb);
        }
        break;
    }
    s->renderAnimFlag = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
    s->renderX = 0x100000;
    s->renderY = 0xc0000;
    SpriteGroup_SubmitSprite(s);

    if (s->field_6e4 == 0 && s->field_6e0 != 0 && s->field_6e8 == 0) {
        SpriteGroup_SelectSprite(s, 1, 0, (s->field_6d8 != 0) ? 1 : 0);
        s->renderX = 0x60000;
        s->renderY = 0x60000;
        s->renderAnimFlag = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
        SpriteGroup_SubmitSprite(s);
    }

    SpriteGroup_FlushPanel(s, 1);
}
