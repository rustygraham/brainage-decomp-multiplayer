#include "game/save_system.h"
#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/doc_dialog.h"
#include "game/drawing_quiz.h"
#include "game/ui_framework.h"
#include "game/engine.h"
#include "game/text_engine.h"
#include "game/menus.h"
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef volatile u16 vu16;
typedef volatile u32 vu32;

typedef struct {
    u8 pad00[0x6];
    u16 unk06;
} Unk7180Data;

typedef struct {
    Unk7180Data *data;
} Unk7180Ptr;

typedef struct {
    ProfileMetaBlock *data;
} SaveSlotPtr;



extern void DocDialog_SetStringArg(DocDialog *s, s32 idx, const void *str);
extern void DrawingQuiz_SaveDrawing(void *s, s32 idx);
extern void DrawingQuiz_ClearCanvas(void *s);
extern void Canvas_SetDrawSfxEnabled(void *context, s32 setting);
extern void DrawingQuiz_ShowReviewSlide(DrawingQuizScene *s, s32 idx);
extern void Gfx_SetMainBg0Offset(s32 x, s32 y);
extern void Gfx_SetMainBg1Offset(s32 x, s32 y);
extern DocDialog *DocDialog_Create(DocDialog *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern void *TextMgr_Create(void *m, void *a1, void *a2, s32 a3, s32 b1, s32 b2, s32 b3, s32 c1, s32 c2, const void *path);
extern void Gfx_LoadMainBg3Scr(const void *src, u32 off, u32 size);
extern void Rng_Init(u32 seed);
extern void Str_Snprintf(char *dst, s32 size, const char *fmt, ...);
extern void FileLoader_ReadToBuffer(const void *input, void *destination, u32 count, s32 arg3);
extern void Gfx_SetMainBg3Offset(s32 x, s32 y);

extern u32 data_020d0f74;
extern u32 data_020d0f98;
extern u32 data_020d0fb4;
extern u32 data_020d0fd4;
extern u32 data_020d0ff0;
extern u32 data_020d100c;
extern u32 data_020d1028;
extern u32 data_020d1064;
extern u32 data_020d1048;
extern Unk7180Ptr *g_SudokuSuspendSave;
extern SaveSlotPtr *g_ProfileMetaSaves[];
extern s32 g_AppMode;
extern u32 data_020d1080;
extern u32 data_020d10a0;
extern u32 data_020d10bc;
extern u32 data_020d10dc;
extern u32 data_020d10fc;
extern u32 data_020d1118;
extern u32 data_020d113c;
extern u32 data_020d1160;
extern u32 data_020d117c;
extern u32 data_020d1198;
extern u32 data_020d11b8;
extern u32 data_020d11d8;
extern u32 data_020d11f8;
extern u32 data_020d1214;
extern u32 data_020d124c;
extern u32 data_020d1230;
extern u32 data_020d1284;
extern u32 data_020d1268;
extern s32 data_020c7944[];
extern u32 data_020d12a0;

void DrawingQuiz_RenderFrame(DrawingQuizScene *s);

void DrawingQuiz_Update(DrawingQuizScene *s) {
    s32 btn;

    btn = TouchBtnMgr_Update(&s->btnMgr);
    if (s->dialog != 0) {
        s->dialogReady = (s->dialog->textState == 1) ? 1 : 0;
    }
    DrawingQuiz_RenderFrame(s);

    if (s->isPractice != 0) {
        switch (s->state) {
            case 0:
                if (s->subTimer == 0) {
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
                            s->subTimer = -1;
                            s->field_6bc = 0;
                            s->field_6c0 = 0;
                            break;
                    }
                }
                break;

            case 1:
                if (TouchBtnMgr_IsTriggered(&s->btnMgr) != 0 && btn == s->nextBtnId) {
                    switch (s->dialog->textState == 1) {
                        case 0:
                            break;
                        default:
                            DocDialog_AdvancePage(s->dialog);
                            s->field_6c0 = 0x14;
                            Audio_PlaySfx(0x13);
                            break;
                    }
                }
                switch (s->dialog->textState == 4) {
                    case 0:
                        break;
                    default:
                        if (s->field_6bc == 0) {
                            const void *str = TextMgr_DrawMessageById(s->textMgr, 1, -(s->themeIds[s->themeOffset] + 0x35), 0, 0, 0, 1, 1, 0x60, 0x80);
                            DocDialog_SetStringArg(s->dialog, 1, str);
                            DocDialog_EnqueueMessage(s->dialog, 0x45);
                            s->field_6bc++;
                        } else {
                            Audio_StopBgm(0x28);
                            Canvas_AddDrawRect(&s->canvas, 0x38, 0x14, 0x98, 0x98);
                            s->showClearBtn = 1;
                            s->state++;
                            s->subTimer = -1;
                            s->field_6bc = 0;
                            s->field_6c0 = 0;
                            REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1700;
                        }
                        break;
                }
                break;

            case 2:
                REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
                if (TouchBtnMgr_IsTriggered(&s->btnMgr) != 0) {
                    if (btn == 0) {
                        Canvas_Clear(&s->canvas, 0);
                        s->field_6c0 = -0x14;
                        Audio_PlaySeq(0x16);
                    } else if (btn == s->nextBtnId && s->canvas.unk9c != 0) {
                        s->state++;
                        s->subTimer = -1;
                        s->field_6bc = 0;
                        s->field_6c0 = 0;
                        s->field_6c0 = 0x14;
                        s->canvas.unk90 = 0;
                        Audio_PlaySeq(0x11);
                    }
                }
                if (TouchBtnMgr_IsTriggered(&s->btnMgr) != 0 && btn == 0) {
                    s->selBtn = 0;
                }
                if (btn != 0) {
                    s->selBtn = -1;
                }
                s->drawTimer++;
                break;

            case 3:
                switch (s->field_6bc) {
                    case 0:
                        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1f00;
                        MI_DmaCopy32(GXi_DmaId, Canvas_GetPixelBuffer(&s->canvas), s->drawBufs[s->drawIdx], 0x8000);
                        DrawingQuiz_SaveDrawing(s, s->drawIdx);
                        s->showClearBtn = 0;
                        DrawingQuiz_RenderFrame(s);
                        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1c00;
                        s->drawIdx++;
                        s->themeOffset++;
                        DrawingQuiz_ClearCanvas(s);
                        if (s->drawIdx < 3) {
                            const void *str = TextMgr_DrawMessageById(s->textMgr, 1, -(s->themeIds[s->themeOffset] + 0x35), 0, 0, 0, 1, 1, 0x60, 0x80);
                            DocDialog_SetStringArg(s->dialog, 1, str);
                            DocDialog_EnqueueMessage(s->dialog, 0x45);
                            DocDialog_AdvancePage(s->dialog);
                            s->field_6bc++;
                        } else {
                            Canvas_SetDrawSfxEnabled(&s->canvas, 0);
                            s->state++;
                            s->subTimer = -1;
                            s->field_6bc = 0;
                            s->field_6c0 = 0;
                            s->field_6c0 = 0x3e8;
                        }
                        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1400;
                        break;

                    case 1:
                        switch (s->dialog->textState == 4) {
                            case 0:
                                break;
                            default:
                                s->showClearBtn = 1;
                                s->state = 2;
                                s->subTimer = -1;
                                Canvas_AddDrawRect(&s->canvas, 0x38, 0x14, 0x98, 0x98);
                                REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1700;
                                break;
                        }
                        break;
                }
                break;

            case 4:
                if (s->subTimer >= 5) {
                    if (g_FadeMode == 0) {
                        g_FadeMode = 3;
                        g_FadeDirection = 0;
                        g_FadeScreenMask = 3;
                        g_FadeDuration = 0x10;
                        g_FadeTimer = 0;
                    }
                    s->state++;
                    s->subTimer = -1;
                    s->field_6bc = 0;
                    s->field_6c0 = 0;
                    s->field_6c0 = 0x3e8;
                }
                break;

            case 5:
                switch (g_FadeMode == 0) {
                    case 0:
                        break;
                    default:
                        REG_DISPCNT = REG_DISPCNT & ~0x1f00;
                        REG_DISPCNT_SUB = REG_DISPCNT_SUB & ~0x1f00;
                        {
                            DocDialog *d = s->dialog;
                            if (d != 0) {
                                DocDialog_Destroy(d);
                                AppHeap_FreeObj(d);
                            }
                        }
                        s->dialog = 0;
                        HW_BG_PLTT_VU16[1] = 0;
                        HW_BG_PLTT_VU16[2] = 0x7fff;
                        GX_SetGraphicsMode(1, 0, 0);
                        FileLoader_LoadWithCallback(&data_020d0f74, (void *)Gfx_LoadMainBg1Scr, 0, 0, 0);
                        DrawingQuiz_ShowReviewSlide(s, s->reviewIdx);
                        FileLoader_LoadWithCallback(&data_020d0f98, (void *)GX_LoadOBJ, 0, 0, 0);
                        FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020d0fb4, -1), (void *)GX_LoadOBJ, 0, 0x5000, 0);
                        FileLoader_LoadWithCallback(&data_020d0fd4, (void *)GX_LoadOBJPltt, 0, 0, 0);
                        if (g_PlayMode == PLAY_MODE_SUDOKU) {
                            FileLoader_LoadWithCallback(&data_020d0ff0, (void *)GX_LoadOBJPltt, 0x100, 0x180, 0x20);
                        }
                        FileLoader_LoadWithCallback(&data_020d100c, (void *)GXS_LoadOBJ, 0, 0, 0);
                        FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020d1028, -1), (void *)GXS_LoadOBJ, 0, 0x5000, 0);
                        SpriteGroup_LoadSlot(s, 0, 0, &data_020d1048, &data_020d1064);
                        if (g_FadeMode == 0) {
                            g_FadeMode = g_FadeNextMode;
                            g_FadeDirection = 1;
                            g_FadeScreenMask = 3;
                            g_FadeDuration = 0x10;
                            g_FadeTimer = 0;
                        }
                        Gfx_SetMainBg0Offset(0, 0);
                        Gfx_SetMainBg1Offset(0, 0);
                        REG_DISPCNT = REG_DISPCNT & ~0xe000;
                        REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1f00;
                        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1500;
                        s->state++;
                        s->subTimer = -1;
                        s->field_6bc = 0;
                        s->field_6c0 = 0;
                        break;
                }
                break;

            case 6:
                switch (g_FadeMode == 0) {
                    case 0:
                        break;
                    default:
                        Audio_PlaySeq(7);
                        s->state++;
                        s->subTimer = -1;
                        s->field_6bc = 0;
                        s->field_6c0 = 0;
                        break;
                }
                break;

            case 7:
                if (TouchBtnMgr_IsTriggered(&s->btnMgr) != 0 && btn == s->nextBtnId && s->subTimer > 0x14) {
                    if (s->reviewIdx == 2) {
                        s->state++;
                        s->subTimer = -1;
                        s->field_6bc = 0;
                        s->field_6c0 = 0;
                        s->field_6c0 = 0x3e8;
                    } else {
                        s->reviewIdx = Math_ClampInt(s->reviewIdx + 1, 0, 2);
                        s->state = 0x64;
                        s->subTimer = -1;
                        s->field_6c0 = 0x14;
                    }
                    Audio_PlaySfx(0x13);
                }
                break;

            case 0x64:
                REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1c00;
                REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1400;
                DrawingQuiz_ShowReviewSlide(s, s->reviewIdx);
                REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1f00;
                REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1500;
                s->state = 7;
                s->subTimer = -1;
                s->field_6c0 = 0x13;
                break;

            case 8:
                if (s->subTimer >= 0xa) {
                    if (g_FadeMode == 0) {
                        g_FadeMode = 3;
                        g_FadeDirection = 0;
                        g_FadeScreenMask = 3;
                        g_FadeDuration = 0x10;
                        g_FadeTimer = 0;
                    }
                    s->state++;
                    s->subTimer = -1;
                    s->field_6bc = 0;
                    s->field_6c0 = 0;
                    s->field_6c0 = 0x3e8;
                }
                break;

            case 9:
                switch (g_FadeMode == 0) {
                    case 0:
                        break;
                    default:
                        g_NextSceneId = SCENE_DRAWING_QUIZ_REVIEW;
                        break;
                }
                break;
        }
    } else {
        switch (s->state) {
            case 0:
                if (s->subTimer == 0) {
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
                            s->subTimer = -1;
                            s->field_6bc = 0;
                            s->field_6c0 = 0;
                            break;
                    }
                }
                break;

            case 1:
                if (TouchBtnMgr_IsTriggered(&s->btnMgr) != 0 && btn == s->nextBtnId) {
                    switch (s->dialog->textState == 1) {
                        default:
                            if (s->dialog->pageIdx == 2 && g_PlayMode != PLAY_MODE_SUDOKU && g_ProfileDaysPlayed[g_ActiveSaveSlot] >= 0x16e) {
                                DocDialog_EnqueueMessage(s->dialog, 0xa6);
                            }
                            DocDialog_AdvancePage(s->dialog);
                            s->field_6c0 = 0x14;
                            Audio_PlaySfx(0x13);
                            break;
                        case 0:
                            switch (s->dialog->textState == 4) {
                                case 0:
                                    break;
                                default:
                                    s->state++;
                                    s->subTimer = -1;
                                    s->field_6bc = 0;
                                    s->field_6c0 = 0;
                                    s->field_6c0 = 0x3e8;
                                    Audio_PlaySfx(0x13);
                                    Audio_StopBgm(0x28);
                                    break;
                            }
                            break;
                    }
                }
                break;

            case 2:
                if (s->subTimer >= 0x10) {
                    if (g_FadeMode == 0) {
                        g_FadeMode = 3;
                        g_FadeDirection = 0;
                        g_FadeScreenMask = 3;
                        g_FadeDuration = 0x10;
                        g_FadeTimer = 0;
                    }
                    s->state++;
                    s->subTimer = -1;
                    s->field_6bc = 0;
                    s->field_6c0 = 0;
                    s->field_6c0 = 0x3e8;
                }
                break;

            case 3:
                switch (g_FadeMode == 0) {
                    case 0:
                        break;
                    default:
                        if (g_PlayMode == PLAY_MODE_SUDOKU) {
                            if (g_SudokuSuspendSave->data->unk06 != 0xffff) {
                                g_NextSceneId = SCENE_SUDOKU_SUSPEND_RESUME_MENU;
                            } else if (g_ProfileMetaSaves[g_ActiveSaveSlot]->data->sudokuTutorialSeen == 0) {
                                g_NextSceneId = SCENE_SUDOKU_GUIDE;
                            } else {
                                g_NextSceneId = SCENE_SUDOKU_MENU;
                            }
                        } else {
                            g_NextSceneId = SCENE_HOME_MENU;
                        }
                        break;
                }
                break;
        }
    }

    s->field_6c0 = Math_Approach(s->field_6c0, 0, 1);
    s->subTimer++;
}

void DrawingQuiz_RenderFrame(DrawingQuizScene *s) {
    if (s->dialog != 0) {
        DocDialog_Update(s->dialog);
    }

    if (s->state < 5) {
        Canvas_Update(&s->canvas);
        GXS_LoadBG0Char(Canvas_GetPixelBuffer(&s->canvas), 0, 0x6000);
    }

    if (s->isPractice != 0) {
        if (s->state <= 1) {
            switch (s->dialog->textState == 1) {
                case 0:
                    if (s->field_6c0 == 0) {
                        goto practice_0xb;
                    }
                default:
                    SpriteGroup_SelectSprite(s, 1, 1, s->field_6c0 > 0 ? 5 : 4);
                    break;
            }
            if (0) {
            practice_0xb:
                SpriteGroup_SelectSprite(s, 1, 1, 0xb);
            }
        } else if (s->state < 5) {
            s32 idx;
            if (s->canvas.unk9c != 0) {
                idx = s->field_6c0 > 0 ? 5 : 4;
            } else {
                idx = (s->field_6c0 > 0 || s->state >= 4) ? 5 : 6;
            }
            SpriteGroup_SelectSprite(s, 1, 0, idx);
        } else if (s->state >= 6) {
            SpriteGroup_SelectSprite(s, 0, 0, 7);
            s->renderX = 0x80000;
            s->renderY = 0x60000;
            SpriteGroup_SubmitSprite(s);
            SpriteGroup_FlushPanel(s, 0);

            SpriteGroup_SelectSprite(s, 1, 0, 7);
            s->renderX = 0x80000;
            s->renderY = 0x60000;
            SpriteGroup_SubmitSprite(s);

            SpriteGroup_SelectSprite(s, 1, 0, (s->field_6c0 > 0 || s->field_6bc >= 8) ? 0xe : 0xd);
        }

        s->renderAnimFlag = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
        s->renderX = 0x100000;
        s->renderY = 0xc0000;
        SpriteGroup_SubmitSprite(s);

        if (s->showClearBtn != 0) {
            SpriteGroup_SelectSprite(s, 1, 0, s->selBtn == 0 ? 3 : 2);
            s->renderX = 0x80000;
            s->renderY = 0x60000;
            SpriteGroup_SubmitSprite(s);

            SpriteGroup_SelectSprite(s, 1, 0, 7);
            s->renderX = 0x80000;
            s->renderY = 0x60000;
            s->renderPrio = 1;
            SpriteGroup_SubmitSprite(s);
        }
    } else {
        switch (s->dialog->textState == 4) {
            default:
                SpriteGroup_SelectSprite(s, 1, 1, (s->field_6c0 > 0 || s->field_6bc >= 2) ? 3 : 2);
                break;
            case 0:
                switch (s->dialog->textState == 1) {
                    case 0:
                        if (s->field_6c0 == 0) {
                            goto normal_0xb;
                        }
                    default:
                        SpriteGroup_SelectSprite(s, 1, 1, s->field_6c0 > 0 ? 5 : 4);
                        break;
                }
                if (0) {
                normal_0xb:
                    SpriteGroup_SelectSprite(s, 1, 1, 0xb);
                }
                break;
        }

        s->renderAnimFlag = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
        s->renderX = 0x100000;
        s->renderY = 0xc0000;
        SpriteGroup_SubmitSprite(s);
    }

    SpriteGroup_FlushPanel(s, 1);
}
