#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "game/recognition.h"
#include "game/ui_framework.h"
#include "game/minigame_scenes.h"
#include "game/engine.h"
#include "game/text_engine.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;
typedef volatile u16 vu16;
typedef volatile u32 vu32;


extern u8 g_TouchTriggered;
extern TouchState g_TouchState;
extern s32 data_020c6a00[];

extern const u16 data_020cccf0[];
extern const s8 data_020cccf4[];
extern const s8 data_020ccd0c[];
extern const s8 data_020ccd24[];
extern const s8 data_020ccd3c[];
extern const s8 data_020ccd54[];
extern const s8 data_020ccd6c[];
extern const s8 data_020ccd94[];
extern const s8 data_020ccdc0[];
extern const s8 data_020ccde8[];
extern const s8 data_020cce10[];
extern const s8 data_020cce38[];

extern void HeadCount_DrawSprite(HeadCountScene *s, s32 a1, s32 x, s32 y, s32 a4, s32 a5, u8 a6, s32 a7);
extern void HeadCount_DrawPeopleInHouse(HeadCountScene *s, s32 filled);
extern void HeadCount_ClearInput(HeadCountScene *s);
extern void HwrMgr_ResetAll(HwrMgr *m);
extern s32 HwrMgr_AddSlot(HwrMgr *m, s32 kind, s32 x, s32 y, s32 w, s32 h, s32 topY, s32 botY);
extern s32 Canvas_AddTouchButton(void *context, s32 x, s32 y, s32 width, s32 height);


void HeadCount_ResetRound(HeadCountScene *s);
void HeadCount_GenerateWave(HeadCountScene *s);

void HeadCount_InitScene(HeadCountScene *s, s32 mode) {
    u16 *buf;
    u16 i;

    s->difficultyMode = mode;
    if (g_FadeMode == 0) {
        g_FadeMode = g_FadeNextMode;
        g_FadeDirection = 1;
        g_FadeScreenMask = 3;
        g_FadeDuration = 0x10;
        g_FadeTimer = 0;
    }

    Gfx_ResetDisplayMode(3);
    REG_DISPCNT &= ~0x00300010;
    REG_DISPCNT_SUB &= ~0x00300010;
    REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1300;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;

    HwrMgr_ResetAll(s->hwrMgr);
    s->hwrSlotId = HwrMgr_AddSlot(s->hwrMgr, 0, 0x36, 6, 0xf9, 0xb9, 0x60, 0x90);

    Canvas_Init(s->canvas, 4, 1, 0);
    Canvas_AddDrawRect(s->canvas, 0x36, 6, 0xc1, 0xb1);
    s->clearBtnId = Canvas_AddTouchButton(s->canvas, 0, 0, 0x28, 0xc0);
    Canvas_Clear(s->canvas, 0);
    GXS_LoadBG0Char(Canvas_GetPixelBuffer(s->canvas), 0, 0x6000);

    buf = (u16 *)AppHeap_AllocArray(0x600);
    for (i = 0; i < 0x300; i++) {
        buf[i] = i;
    }
    DC_FlushRange(buf, 0x600);
    Gfx_LoadSubBg0Scr(buf, 0, 0x600);
    AppHeap_FreeArray(buf);

    FileLoader_LoadWithCallback(data_020cccf4, (void *)GX_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ccd0c, (void *)GX_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ccd24, (void *)GX_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ccd3c, (void *)GX_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ccd54, (void *)Gfx_LoadMainBg1Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ccd6c, (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ccd94, -1), (void *)GXS_LoadOBJ, 0, 0x1c00, 0);
    FileLoader_LoadWithCallback(data_020ccdc0, (void *)GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ccde8, (void *)GXS_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cce10, (void *)GXS_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cce38, (void *)Gfx_LoadSubBg1Scr, 0, 0, 0);

    GX_LoadBGPltt(data_020cccf0, 0, 2);
    GXS_LoadBGPltt(data_020cccf0, 0, 2);
    TextMgr_LoadPalette(1, 0xf, 0, 8, 1);

    SpriteGroup_SelectSprite(s->renderGroup, 0, 0, 2);
    {
        SpriteGroup *r = s->renderGroup;
        r->renderX = 0x180000;
        r->renderY = 0;
    }
    SpriteGroup_SubmitSprite(s->renderGroup);
    SpriteGroup_FlushPanel(s->renderGroup, 0);

    SpriteGroup_SelectSprite(s->renderGroup, 1, 1, 0);
    {
        SpriteGroup *r = s->renderGroup;
        r->renderX = 0x180000;
        r->renderY = 0;
    }
    SpriteGroup_SubmitSprite(s->renderGroup);
    SpriteGroup_FlushPanel(s->renderGroup, 1);

    s->state = 0;
    s->timer = 0;
    s->round = 0;
    s->score = 0;
    s->btnPressed = 0;
    HeadCount_ResetRound(s);
}

void HeadCount_Update(HeadCountScene *s) {
    s32 show_roof = 0;
    s32 roof_y = 0xa0;

    switch (s->state) {
    case 0:
        break;
    case 1:
        roof_y = 0xa0 - s->timer;
        show_roof = 1;
        break;
    case 2:
    case 3:
        roof_y = 0;
        show_roof = 1;
        break;
    case 4:
        roof_y = s->timer;
        show_roof = 1;
        break;
    }

    if (show_roof != 0) {
        HeadCount_DrawSprite(s, 0, roof_y + 0x38, 0x60, 0x19, 0, 0, 0);
    }

    switch (s->state) {
    case 0: {
        s32 sec_before = s->timer / 40;
        s32 sec_after;
        switch (g_FadeMode == 0) {
        case 0:
            break;
        default:
            if (s->timer == 0) {
                TextMgr_DrawMessageById(s->textMgr, 1, 0x2d, 0xe0, 8, 0, 1, 1, 0x60, 0x80);
                GXx_SetMasterBrightness_(&REG_MASTER_BRIGHT_SUB, -8);
            }
            s->timer++;
            break;
        }
        sec_after = s->timer / 40;
        if ((sec_after != sec_before && sec_after != 3) || s->timer == 1) {
            Audio_PlaySfx(data_020c6a00[sec_after]);
        }
        HeadCount_DrawSprite(s, 0, 0xe0, 0xa0, 0x1d - sec_before, -2, 0, 0);
        HeadCount_DrawPeopleInHouse(s, 0);
        if (s->timer >= 120 || g_TouchTriggered != 0) {
            TextMgr_ClearWindow(s->textMgr, 1, 1);
            s->state = 1;
            s->timer = 0;
            s->roofVel = 0;
            Audio_PlaySeq(0x17);
            GXx_SetMasterBrightness_(&REG_MASTER_BRIGHT_SUB, -8);
        }
        break;
    }
    case 1:
        HeadCount_DrawPeopleInHouse(s, 0);
        s->roofVel += 2;
        s->timer += s->roofVel >> 3;
        if (s->timer >= 0xa0) {
            s->state = 2;
            s->wavesLeft = s->round + 3;
            HeadCount_GenerateWave(s);
            s->timer = 0;
            Audio_PlaySfx(2);
        }
        break;
    case 2: {
        s32 i;

        if (s->in0 > 0) {
            if (s->cooldowns[0] < 18) {
                s->cooldowns[0] += (s->round == 4) + 1;
            }
            if (s->cooldowns[0] >= 18) {
                for (i = 0; i < 32; i++) {
                    if (s->walkX[i] == -33) {
                        s->walkX[i] = -32;
                        s->in0--;
                        s->cooldowns[0] = 0;
                        Audio_PlaySeq(0x19);
                        break;
                    }
                }
            }
        }

        if (s->out0 > 0) {
            if (s->cooldowns[1] < 18) {
                s->cooldowns[1] += (s->round == 4) + 1;
            }
            if (s->cooldowns[1] >= 18) {
                for (i = 0; i < 32; i++) {
                    if (s->walkX[i] == -33) {
                        s->walkX[i] = 0x80;
                        s->inHouseCount--;
                        s->out0--;
                        s->cooldowns[1] = 0;
                        Audio_PlaySeq(0x19);
                        break;
                    }
                }
            }
        }

        if (s->in1 > 0) {
            if (s->cooldowns[2] < 40) {
                s->cooldowns[2] += (s->round == 4) + 1;
            }
            if (s->cooldowns[2] >= 40) {
                for (i = 0; i < 32; i++) {
                    if (s->walkY[i] == 192) {
                        s->walkY[i] = 191;
                        s->walkDir[i] = 0;
                        s->in1--;
                        s->cooldowns[2] = 0;
                        Audio_PlaySeq(0x19);
                        break;
                    }
                }
            }
        }

        if (s->out1 > 0) {
            if (s->cooldowns[3] < 40) {
                s->cooldowns[3] += (s->round == 4) + 1;
            }
            if (s->cooldowns[3] >= 40) {
                for (i = 0; i < 32; i++) {
                    if (s->walkY[i] == 192) {
                        s->walkY[i] = 80;
                        s->walkDir[i] = 1;
                        s->inHouseCount--;
                        s->out1--;
                        s->cooldowns[3] = 0;
                        Audio_PlaySeq(0x19);
                        break;
                    }
                }
            }
        }

        {
            s32 active = 0;
            for (i = 0; i < 32; i++) {
                if (s->walkX[i] >= -32) {
                    s->walkX[i] += (s->round == 4) + 1;
                    if (s->walkX[i] < 0x60) {
                        if (s->walkX[i] > 0x40) {
                            s->inHouseCount++;
                            s->walkX[i] = -33;
                        }
                    } else if (s->walkX[i] > 0xd0) {
                        s->walkX[i] = -33;
                    }
                }
            }

            for (i = 0; i < 32; i++) {
                if (s->walkY[i] < 192) {
                    if (s->walkDir[i] != 0) {
                        s->walkY[i] += (s->round == 4) + 1;
                        if (s->walkY[i] > 192) {
                            s->walkY[i] = 192;
                        }
                    } else {
                        s->walkY[i] -= (s->round == 4) + 1;
                        if (s->walkY[i] < 80) {
                            s->inHouseCount++;
                            s->walkY[i] = 192;
                        }
                    }
                }
            }

            for (i = 0; i < 32; i++) {
                if (s->walkX[i] >= -32) {
                    HeadCount_DrawSprite(s, 0, 0x38, s->walkX[i], 0x18, 0, 0, 0);
                    active = 1;
                }
                if (s->walkY[i] < 192) {
                    HeadCount_DrawSprite(s, 0, s->walkY[i], 0x79, 0x18, 0, 0, 0);
                    active = 1;
                }
            }

            if (active == 0 && s->in0 == 0 && s->out0 == 0 && s->in1 == 0 && s->out1 == 0) {
            if (s->wavesLeft > 0) {
                s->timer++;
                if (s->timer > 30) {
                    s->wavesLeft--;
                    HeadCount_GenerateWave(s);
                    s->timer = 0;
                }
            } else {
                s->state = 3;
                HeadCount_ClearInput(s);
                GXx_SetMasterBrightness_(&REG_MASTER_BRIGHT_SUB, 0);
                TextMgr_DrawMessageById(s->textMgr, 1, 0x2e, 0xe0, 8, 0, 1, 1, 0x60, 0x80);
            }
        }
        }
        break;
    }
    case 3: {
        s32 slot;
        Canvas_Update(s->canvas);
        DC_FlushRange(Canvas_GetPixelBuffer(s->canvas), 0x6000);
        GXS_LoadBG0Char(Canvas_GetPixelBuffer(s->canvas), 0, 0x6000);

        if (HwrMgr_Update(s->hwrMgr, &slot, 1) != 0 && slot == s->hwrSlotId) {
            s->answer = s->hwrMgr->slots[slot].resultVal;
            s->answerWait = 0;
        }

        {
            s32 btn = s->clearBtnId;
            CanvasState *ink = s->canvas;
            if ((btn >= 0 ? ink->btnTrig[btn] : 0) != 0) {
                HeadCount_ClearInput(s);
                s->btnPressed = 1;
                Audio_PlaySeq(0x16);
            } else {
                s->btnPressed = (btn >= 0 ? ink->btnHeld[btn] : 0);
            }
        }

        if (s->answer < 100) {
            if (g_TouchState.touch != 0) {
                s->answerWait = 0;
            } else {
                s->answerWait++;
            }
            if (s->answerWait > 50) {
                s->state = 4;
                s->answerWait = 0;
                s->timer = 0;
                s->roofVel = 0;
                Audio_PlaySeq(0x18);
            }
        }
        break;
    }
    case 4:
        s->timer += s->roofVel >> 3;
        s->roofVel += 3;
        if (s->timer > 0xa0) {
            TextMgr_ClearWindow(s->textMgr, 1, 1);
            s->state = 5;
            s->timer = 0;
        }
        HeadCount_DrawPeopleInHouse(s, 0);
        break;
    case 5: {
        s32 prev = s->timer;
        s->timer = prev + 1;
        if ((prev >> 3) != (s->timer >> 3)) {
            Audio_PlaySfx(3);
        }
        HeadCount_DrawPeopleInHouse(s, s->timer >> 3);
        HeadCount_DrawSprite(s, 0, 0xe0, 0x48, s->timer >> 3, -2, 0, 0);
        HeadCount_DrawSprite(s, 0, 0xe0, 0x48, 0x1a, -2, 0, 0);
        if ((s->timer >> 3) == s->inHouseCount) {
            s->state = 6;
            s->timer = 0;
        }
        break;
    }
    case 6:
        s->timer++;
        HeadCount_DrawSprite(s, 0, 0xe0, 0x48, s->inHouseCount, -2, 0, 0);
        HeadCount_DrawSprite(s, 0, 0xe0, 0x48, 0x1a, -2, 0, 0);
        if (s->timer == 30) {
            if (s->inHouseCount == s->answer) {
                s->score++;
                Audio_PlaySfx(4);
            } else {
                Audio_PlaySfx(5);
            }
        }
        if (s->inHouseCount == s->answer) {
            HeadCount_DrawSprite(s, 0, 0xe0, 0x9e, 0x16, -2, 1, 0);
        } else {
            HeadCount_DrawSprite(s, 0, 0xe0, 0x9e, 0x17, -2, 1, 0);
        }
        if ((g_TouchTriggered != 0 && s->timer > 30) || s->timer > 90) {
            s->round++;
            if (s->round > 4) {
                s->state = 7;
                Audio_PlaySeq(8);
                s->timer = 0;
            } else {
                s->state = 0;
                s->timer = 0;
                HeadCount_ResetRound(s);
                HeadCount_ClearInput(s);
            }
        }
        HeadCount_DrawPeopleInHouse(s, s->inHouseCount);
        break;
    case 7:
        s->timer++;
        if (s->timer >= 110) {
            s->state = 8;
            if (g_FadeMode == 0) {
                g_FadeMode = 3;
                g_FadeDirection = 0;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        }
        break;
    case 8:
        switch (g_FadeMode == 0) {
        case 0:
            break;
        default:
            g_LastResultScore = Math_MinInt(s->score, 0xffff);
            g_NextSceneId = SCENE_RESULT;
            break;
        }
        break;
    }

    if ((u32)(s->state - 3) <= 3) {
        if (s->answer == 0xffff) {
            HeadCount_DrawSprite(s, 0, 0xe0, 0x9f, 0xa, -2, 0, 0);
        } else if (s->answer != 0xfffe) {
            if (s->answer < 10) {
                HeadCount_DrawSprite(s, 0, 0xe0, 0x9e, s->answer, -2, 0, 0);
            } else {
                HeadCount_DrawSprite(s, 0, 0xe0, 0x94, s->answer / 10 + 0xb, -2, 0, 0);
                HeadCount_DrawSprite(s, 0, 0xe0, 0xac, s->answer % 10 + 0xb, -2, 0, 0);
            }
        }
        HeadCount_DrawSprite(s, 0, 0x80, 0x60, 0x1a, -1, 0, 0);
    }

    HeadCount_DrawSprite(s, 1, 0x2d, 0x60, s->btnPressed, -2, 0, 0);
    SpriteGroup_FlushPanel(s->renderGroup, 0);
    SpriteGroup_FlushPanel(s->renderGroup, 1);

    if ((u16)(g_PadTriggered & 8) != 0 && s->state != 7 && s->state != 8) {
        g_PlayMode = PLAY_MODE_TRAINING;
        g_NextSceneId = SCENE_GAME_SELECT;
    }
}

void HeadCount_ResetRound(HeadCountScene *s) {
    s32 i;
    for (i = 0; i < 32; i++) {
        s->walkX[i] = -33;
        s->walkY[i] = 192;
    }
    s->inHouseCount = (s32)Rng_Next(4) + 2;
}

void HeadCount_GenerateWave(HeadCountScene *s) {
    switch (s->difficultyMode) {
    case 0:
        if (s->round > 1 && s->wavesLeft < 4) {
            s->in0 = (s32)Rng_Next(3) + 1;
            s->out0 = (s32)Rng_Next(3) + 1;
        } else if ((Rng_Next(2) != 0 || s->inHouseCount >= 9) && s->inHouseCount > 0) {
            s->in0 = 0;
            s->out0 = (s32)Rng_Next(3) + 1;
        } else {
            s->in0 = (s32)Rng_Next(4) + 2;
            s->out0 = 0;
        }
        s->in1 = 0;
        s->out1 = 0;
        break;
    case 1:
        if (s->round > 1 && s->wavesLeft < 4) {
            s->in0 = (s32)Rng_Next(3) + 1;
            s->out0 = (s32)Rng_Next(3) + 1;
            if (Rng_Next(2) != 0) {
                s->in1 = 0;
                s->out1 = (s32)Rng_Next(2) + 1;
            } else {
                s->in1 = (s32)Rng_Next(3) + 2;
                s->out1 = 0;
            }
        } else {
            s->in0 = (s32)Rng_Next(3) + 1;
            s->out0 = (s32)Rng_Next(3) + 1;
            s->in1 = 0;
            s->out1 = 0;
        }
        break;
    }

    if (s->inHouseCount < s->out0 + s->out1) {
        s->out0 = s->inHouseCount - s->out1;
        if (s->out0 < 0) {
            s->out1 += s->out0;
            s->out0 = 0;
            if (s->out1 < 0) {
                s->out1 = 0;
            }
        }
    }

    if (s->inHouseCount + s->in0 + s->in1 >= 10) {
        s->in0 = 9 - s->inHouseCount - s->in1;
        if (s->in0 < 0) {
            s->in1 += s->in0;
            s->in0 = 0;
            if (s->in1 < 0) {
                s->in1 = 0;
            }
        }
    }

    s->cooldowns[0] = 0;
    s->cooldowns[1] = 0;
    s->cooldowns[2] = 0;
    s->cooldowns[3] = 0;
}
