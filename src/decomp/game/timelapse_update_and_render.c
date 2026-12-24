#include "game/engine.h"
#include "sdk/nnsys.h"
#include "game/recognition.h"
#include "game/time_lapse.h"
#include "game/ui_framework.h"
#include "sdk/nitro.h"
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;


extern void TimeLapse_RenderClearButtons(TimeLapseGame *g);
extern void Canvas_ClearRect(void *context, u32 argument, s32 first, s32 second, u32 extra_first, u32 extra_second);
extern void HwrMgr_ClearSlot(HwrMgr *m, s32 idx);
extern void TimeLapse_CheckAnswer(TimeLapseGame *g, s32 dh, s32 dm);
extern void TimeLapse_ClearInputSlots(TimeLapseGame *g);
extern void TimeLapse_HandleDigitInput(TimeLapseGame *g, s32 slot, s32 val);
extern void Canvas_SetDrawSfxEnabled(void *context, s32 setting);
extern void TimeLapse_SetupQuestionInput(TimeLapseGame *g, s32 idx);

extern TouchState g_TouchState;

void TimeLapse_RenderClocksAndUI(TimeLapseGame *g);
void TimeLapse_DrawFrame(TimeLapseGame *g);
s32 TimeLapse_AdvanceQuestion(TimeLapseGame *g);
s32 TimeLapse_HandleQuestionInput(TimeLapseGame *g, s32 btn);

void TimeLapse_Update(TimeLapseGame *g) {
    s32 btn = TouchBtnMgr_Update(g->f388);
    if (g->state != 6 && (g_PadTriggered & 8) != 0) {
        g->substate = 0;
        g->f10 = 0x32;
        g->state = 6;
        NNS_SndPlayerStopSeqBySeqArcIdx(0, 9, 0);
    }
    if (g->state == 1) {
        Canvas_SetDrawSfxEnabled(g->canvas, 1);
    } else {
        Canvas_SetDrawSfxEnabled(g->canvas, 0);
    }

    switch (g->state) {
    case 0:
        if (g->substate++ == 0) {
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
                g->state = 1;
                g->substate = 0;
                g->timer = 0;
                break;
            case 0:
                break;
            }
        }
        break;
    case 1:
        g->timer++;
        if (TimeLapse_HandleQuestionInput(g, btn) == 0 && g->curQuestion < 9) {
            TimeLapse_SetupQuestionInput(g, g->curQuestion + 1);
        }
        break;
    case 2:
        if (g->fd4 == g->deltaHours[g->curQuestion] && g->deltaMins[g->curQuestion] <= g->fd8) {
            if (g->substate++ >= 2) {
                g->state = 3;
                if (g->fdc != 0) {
                    g->f08 = 0x32;
                    g->score++;
                    g->ff4 = 0;
                    Audio_PlaySfx(0xa);
                } else {
                    g->f08 = 0x1e;
                    g->ff4 = 1;
                    Audio_PlaySeq(0x13);
                }
            }
        } else {
            g->clockMins[g->curQuestion] += 2;
            if (g->clockMins[g->curQuestion] >= 60) {
                g->clockHours[g->curQuestion]++;
                g->clockMins[g->curQuestion] -= 60;
            }
            if (g->clockHours[g->curQuestion] >= 12) {
                g->clockHours[g->curQuestion] -= 12;
            }
            g->fd8 += 2;
            if (g->fd8 >= 60) {
                g->fd4++;
                g->fd8 -= 60;
            }
            if (g->fd4 >= 12) {
                g->fd4 -= 12;
            }
            if (g->fd4 == g->deltaHours[g->curQuestion] && g->deltaMins[g->curQuestion] <= g->fd8) {
                g->fe4 = 0;
                g->fd8 = g->deltaMins[g->curQuestion];
                g->clockMins[g->curQuestion] = g->clockMins[g->curQuestion + 1];
            }
        }
        break;
    case 3:
        if (TimeLapse_AdvanceQuestion(g) == 0) {
            g->fdc = 0;
            g->fe4 = 1;
            g->substate = 0;
            if (g->curQuestion < 10) {
                g->state = 1;
                g->fe0 = 0;
            }
        }
        break;
    case 4:
        if (btn != g->f0c) {
            g->state = 1;
            if (g->f0c != 0) {
                TouchBtnMgr_AddButton(g->f388, 0, 0, 0xac, 0x76, 0x40, 0x44);
            } else {
                TouchBtnMgr_AddButton(g->f388, 1, 0, 0x2c, 0x76, 0x40, 0x44);
            }
            g->f0c = -1;
        }
        break;
    case 5:
        if (g->substate++ >= 0x6e) {
            g->state = 6;
            g->substate = 0;
            g->f10 = 0x2b;
        }
        break;
    case 6:
        if (g->substate++ == 0) {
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
                g_NextSceneId = g->f10;
                return;
            case 0:
                break;
            }
        }
        break;
    }

    TimeLapse_DrawFrame(g);
}

s32 TimeLapse_HandleQuestionInput(TimeLapseGame *g, s32 btn) {
    s32 ret = 1;
    s32 i;
    s32 idx;

    if (TouchBtnMgr_IsTriggered(g->f388) != 0) {
        g->state = 4;
        g->f0c = btn;
        g->f08 = 0;
        if (btn == 0) {
            g->fe8 = 0xff;
            g->f18[0] = 0;
            TouchBtnMgr_RemoveButton(g->f388, 1);
            Canvas_ClearRect(g->canvas, 0, 0x80, 0, 0x80, 0x88);
            HwrMgr_ClearSlot(g->hwrMgr, g->slotHour);
            if (g->deltaHours[g->curQuestion] == 0) {
                if (g->deltaMins[g->curQuestion] > 9) {
                    if (g->fec != 0xff && g->fec > 0 && g->ff0 != 0xff) {
                        TimeLapse_CheckAnswer(g, g->deltaHours[g->curQuestion], g->deltaMins[g->curQuestion]);
                    }
                } else {
                    if (g->ff0 != 0xff) {
                        TimeLapse_CheckAnswer(g, g->deltaHours[g->curQuestion], g->deltaMins[g->curQuestion]);
                    }
                }
            }
        } else {
            g->fec = 0xff;
            g->ff0 = 0xff;
            g->f18[1] = 0;
            TouchBtnMgr_RemoveButton(g->f388, 0);
            Canvas_ClearRect(g->canvas, 0, 0, 0, 0x80, 0x88);
            HwrMgr_ClearSlot(g->hwrMgr, g->slotMin);
        }
        Audio_PlaySeq(0x16);
        return 1;
    }

    if (g->f08 != 0) {
        g->f08--;
        if (g->fdc == 0 && g_TouchState.touch != 0) {
            g->f08 = 0;
        } else if (g->f08 == 0) {
            TimeLapse_ClearInputSlots(g);
            g->state = 2;
            g->f08 = 8;
            ret = 0;
            g->fd4 = 0;
            g->fd8 = 0;
            g->f18[0] = 0;
            g->f18[1] = 0;
            Audio_PlaySfx(9);
        }
    }

    if (ret != 0) {
        Canvas_Update(g->canvas);
    }

    for (i = 0; i < 2; i++) {
        if (g->f18[i] != 0 && g->f18[i] < 8) {
            g->f18[i]++;
            if (g->f18[i] == 8) {
                Audio_PlaySeq(0x14);
            }
        }
    }

    if (HwrMgr_Update(g->hwrMgr, &idx, 1) != 0) {
        g->fe0 = 1;
        TimeLapse_HandleDigitInput(g, idx, g->hwrMgr->slots[idx].resultVal);
    }

    return ret;
}

s32 TimeLapse_AdvanceQuestion(TimeLapseGame *g) {
    s32 ret = 1;
    if (g->f08 != 0) {
        g->f08--;
        if (g->f08 == 0) {
            if (g->curQuestion < 9) {
                Audio_PlaySeq(0x15);
            } else {
                g->state = 5;
                g->f28 = g->timer;
                g->substate = 0;
                g_LastResultFrames = Math_MinInt(g->f28, 0x8c9f);
                g_LastResultScore = Math_MinInt(g->score, 0xffff);
                Audio_PlaySeq(8);
            }
        }
        return 1;
    } else {
        g->f14 += 6;
        if (g->f14 >= 0x161) {
            g->f14 = 0xcb;
            g->curQuestion++;
            g->fe8 = 0xff;
            g->fec = 0xff;
            g->ff0 = 0xff;
            g->ff4 = 0xff;
            ret = 0;
        }
    }
    return ret;
}

void TimeLapse_DrawFrame(TimeLapseGame *g) {
    TimeLapse_RenderClocksAndUI(g);
    TimeLapse_RenderClearButtons(g);
    GXS_LoadBG0Char(Canvas_GetPixelBuffer(g->canvas), 0, 0x6000);
    SpriteGroup_FlushPanel(g->f0f8, 0);
    SpriteGroup_FlushPanel(g->f0f8, 1);
}

void TimeLapse_RenderClocksAndUI(TimeLapseGame *g) {
    s32 baseX = g->f14;

    if (g->ff4 != 0xff && g->state == 3) {
        SpriteGroup_SelectSprite(g->f0f8, 0, 0, g->ff4 == 0 ? 0xf : 0x10);
        g->f360 = 1;
        NNS_G2dSetCellAnimationCurrentFrame(g->f348, 0x1000);
        g->f350 = 0x80000;
        g->f354 = 0x60000;
        SpriteGroup_SubmitSprite(g->f0f8);
    }

    if (g->state == 2 || g->state == 3) {
        SpriteGroup_SelectSprite(g->f0f8, 0, 0, g->fd4);
        g->f350 = 0xcb000;
        g->f354 = 0x1c000;
        SpriteGroup_SubmitSprite(g->f0f8);

        SpriteGroup_SelectSprite(g->f0f8, 0, 0, g->fd8 / 10);
        g->f350 = 0xcb000;
        g->f354 = 0x6c000;
        SpriteGroup_SubmitSprite(g->f0f8);

        SpriteGroup_SelectSprite(g->f0f8, 0, 0, g->fd8 % 10);
        g->f350 = 0xcb000;
        g->f354 = 0x84000;
        SpriteGroup_SubmitSprite(g->f0f8);

        SpriteGroup_SelectSprite(g->f0f8, 0, 0, 0x13);
        g->f350 = 0x80000;
        g->f354 = 0x60000;
        SpriteGroup_SubmitSprite(g->f0f8);
    }

    if (g->fe0 == 0) {
        SpriteGroup_SelectSprite(g->f0f8, 0, 0, 0xe);
        g->f350 = 0x80000;
        g->f354 = 0x60000;
        SpriteGroup_SubmitSprite(g->f0f8);
    } else {
        if (g->f18[0] >= 8) {
            SpriteGroup_SelectSprite(g->f0f8, 0, 0, 0xa);
            g->f350 = 0x80000;
            g->f354 = 0x1c000;
            SpriteGroup_SubmitSprite(g->f0f8);
        } else if (g->fe8 != 0xff) {
            SpriteGroup_SelectSprite(g->f0f8, 0, 0, g->fe8);
            g->f350 = 0x80000;
            g->f354 = 0x1c000;
            SpriteGroup_SubmitSprite(g->f0f8);
        }

        if (g->f18[1] >= 8) {
            SpriteGroup_SelectSprite(g->f0f8, 0, 0, 0xa);
            g->f350 = 0x80000;
            g->f354 = 0x78000;
            SpriteGroup_SubmitSprite(g->f0f8);
        } else {
            if (g->fec != 0xff) {
                SpriteGroup_SelectSprite(g->f0f8, 0, 0, g->fec);
                g->f350 = 0x80000;
                g->f354 = 0x6c000;
                SpriteGroup_SubmitSprite(g->f0f8);
            }
            if (g->ff0 != 0xff) {
                SpriteGroup_SelectSprite(g->f0f8, 0, 0, g->ff0);
                g->f350 = 0x80000;
                g->f354 = 0x84000;
                SpriteGroup_SubmitSprite(g->f0f8);
            }
        }
    }

    if (g->fe4 != 0) {
        s32 h, m;
        u32 ha, ma;

        SpriteGroup_SelectSprite(g->f0f8, 0, 0, 0x14);
        g->f350 = baseX << 12;
        g->f354 = 0x60000;
        SpriteGroup_SubmitSprite(g->f0f8);

        h = g->clockHours[g->curQuestion];
        m = g->clockMins[g->curQuestion];
        ha = ((((h % 12) * 0x10000) / 12) + ((m * (0x10000 / 12)) / 60)) & 0xffff;
        ma = ((m * 0x10000) / 60) & 0xffff;
        if (g_IsLeftHanded != 0) {
            ha = (ha + 0x8000) & 0xffff;
            ma = (ma + 0x8000) & 0xffff;
            if (ha == 0) {
                ha++;
            }
            if (ma == 0) {
                ma++;
            }
        }

        SpriteGroup_SelectSprite(g->f0f8, 0, 0, 0xc);
        g->f368 = 1;
        g->f380 = (u16)ma;
        g->f350 = baseX << 12;
        g->f354 = 0x60000;
        SpriteGroup_SubmitSprite(g->f0f8);

        SpriteGroup_SelectSprite(g->f0f8, 0, 0, 0xd);
        g->f368 = 1;
        g->f380 = (u16)ha;
        g->f350 = baseX << 12;
        g->f354 = 0x60000;
        SpriteGroup_SubmitSprite(g->f0f8);

        SpriteGroup_SelectSprite(g->f0f8, 0, 0, 0xb);
        g->f350 = baseX << 12;
        g->f354 = 0x60000;
        SpriteGroup_SubmitSprite(g->f0f8);
    }

    {
        s32 h, m;
        u32 ha, ma;

        SpriteGroup_SelectSprite(g->f0f8, 0, 0, 0x14);
        g->f350 = (baseX - 0x96) << 12;
        g->f354 = 0x60000;
        g->f37c = 1;
        SpriteGroup_SubmitSprite(g->f0f8);

        h = g->clockHours[g->curQuestion + 1];
        m = g->clockMins[g->curQuestion + 1];
        ha = ((((h % 12) * 0x10000) / 12) + ((m * (0x10000 / 12)) / 60)) & 0xffff;
        ma = ((m * 0x10000) / 60) & 0xffff;
        if (g_IsLeftHanded != 0) {
            ha = (ha + 0x8000) & 0xffff;
            ma = (ma + 0x8000) & 0xffff;
            if (ha == 0) {
                ha++;
            }
            if (ma == 0) {
                ma++;
            }
        }

        SpriteGroup_SelectSprite(g->f0f8, 0, 0, 0xc);
        g->f368 = 1;
        g->f380 = (u16)ma;
        g->f350 = (baseX - 0x96) << 12;
        g->f354 = 0x60000;
        g->f37c = 1;
        SpriteGroup_SubmitSprite(g->f0f8);

        SpriteGroup_SelectSprite(g->f0f8, 0, 0, 0xd);
        g->f368 = 1;
        g->f380 = (u16)ha;
        g->f350 = (baseX - 0x96) << 12;
        g->f354 = 0x60000;
        g->f37c = 1;
        SpriteGroup_SubmitSprite(g->f0f8);

        SpriteGroup_SelectSprite(g->f0f8, 0, 0, 0xb);
        g->f350 = (baseX - 0x96) << 12;
        g->f354 = 0x60000;
        g->f37c = 1;
        SpriteGroup_SubmitSprite(g->f0f8);
    }

    if (g->curQuestion < 10) {
        s32 h, m;
        u32 ha, ma;

        SpriteGroup_SelectSprite(g->f0f8, 0, 0, 0x14);
        g->f350 = (baseX - 0x12c) << 12;
        g->f354 = 0x60000;
        g->f37c = 1;
        SpriteGroup_SubmitSprite(g->f0f8);

        h = g->clockHours[g->curQuestion + 2];
        m = g->clockMins[g->curQuestion + 2];
        ha = ((((h % 12) * 0x10000) / 12) + ((m * (0x10000 / 12)) / 60)) & 0xffff;
        ma = ((m * 0x10000) / 60) & 0xffff;
        if (g_IsLeftHanded != 0) {
            ha = (ha + 0x8000) & 0xffff;
            ma = (ma + 0x8000) & 0xffff;
            if (ha == 0) {
                ha++;
            }
            if (ma == 0) {
                ma++;
            }
        }

        SpriteGroup_SelectSprite(g->f0f8, 0, 0, 0xc);
        g->f368 = 1;
        g->f380 = (u16)ma;
        g->f350 = (baseX - 0x12c) << 12;
        g->f354 = 0x60000;
        g->f37c = 1;
        SpriteGroup_SubmitSprite(g->f0f8);

        SpriteGroup_SelectSprite(g->f0f8, 0, 0, 0xd);
        g->f368 = 1;
        g->f380 = (u16)ha;
        g->f350 = (baseX - 0x12c) << 12;
        g->f354 = 0x60000;
        g->f37c = 1;
        SpriteGroup_SubmitSprite(g->f0f8);

        SpriteGroup_SelectSprite(g->f0f8, 0, 0, 0xb);
        g->f350 = (baseX - 0x12c) << 12;
        g->f354 = 0x60000;
        g->f37c = 1;
        SpriteGroup_SubmitSprite(g->f0f8);
    }
}
