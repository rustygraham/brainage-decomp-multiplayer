#include "game/save_system.h"
#include "game/calc.h"
#include "game/engine.h"
#include "sdk/nitro.h"
#include "game/ui_framework.h"
#include "game/scene_ids.h"
#include "game/recognition.h"
#include "sdk/nnsys.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;
typedef int BOOL;

typedef struct {
    s32 vals[3];
} OpCounts;

typedef struct {
    s32 f00;
    s32 f04;
    s32 f08;
} DataA428;

typedef struct {
    s32 v[4][3][4];
} Tbl62C4;

typedef struct {
    s32 v[5];
} Tbl62B0;

extern const OpCounts data_020c62a4;
void Calc_SetupAnswerInput(CalcWork *w, int answer);
int Calc_ComputeAnswer(const CalcWork *w, int idx);
void Calc_GenerateProblemsWithDiv(CalcWork *g);
void Calc_GenerateProblemsStandard(CalcWork *g);
void Calc_GenerateProblemsVoice(CalcWork *g);
extern void Calc_GenerateQuestionSet(CalcWork *g);
extern void Rng_Init(u32 seed);
extern s32 Rng_Range(s32 lo, s32 hi);
void Calc_RenderProblemsAndUI(CalcWork *w);
extern s32 Locale_GetLanguage(s32 a0);
void Calc_DrawSprite(void *unused, void *arg_obj, int x, int y, int arg4, int arg5, int arg6);
extern s32 WhComm_GetLinkLevel(void);
extern DataA428 *g_WhCommCtx;
extern Tbl62C4 data_020c62c4;
extern Tbl62B0 data_020c62b0;

/* --- calc_problem_gen.c --- */
void Calc_GenerateProblemsVoice(CalcWork *g) {
    s32 zero_quota = 3;
    s32 i;
    for (i = 0; i < g->totalQuestions; i++) {
        s32 a, b;
        switch (g->ops[i]) {
        case 0:
            {
                s32 t;
                a = Rng_Next(10);
                t = Rng_Next(10);
                if (t < a) {
                    t = a;
                }
                b = t - a;
            }
            break;
        case 2:
        case 3:
            b = Rng_Range(1, 10);
            a = Rng_Next(10);
            a *= b;
            g->ops[i] = 3;
            break;
        default:
            a = Rng_Next(19);
            b = Rng_Next(10);
            if (a - b > 9 || a < b) {
                i--;
                continue;
            }
            break;
        }
        if (a < 1 || b < 1) {
            if (zero_quota == 0 || a == b) {
                i--;
                continue;
            }
            zero_quota--;
        }
        if (i != 0 && a == g->lhs[i - 1] && b == g->rhs[i - 1] && g->ops[i] == g->ops[i - 1]) {
            i--;
            continue;
        }
        g->lhs[i] = a;
        g->rhs[i] = b;
    }
}

void Calc_GenerateProblemsStandard(CalcWork *g) {
    s32 zero_quota = 3;
    s32 i;
    for (i = 0; i < g->totalQuestions; i++) {
        s32 a, b;
        switch (g->ops[i]) {
        case 0:
        case 2:
            a = Rng_Next(10);
            b = Rng_Next(10);
            break;
        case 3:
            b = Rng_Range(1, 10);
            a = Rng_Next(10);
            a *= b;
            break;
        default:
            a = Rng_Next(19);
            b = Rng_Next(10);
            if (a - b > 9 || a < b) {
                i--;
                continue;
            }
            break;
        }
        if (a < 1 || b < 1) {
            if (zero_quota == 0 || a == b) {
                i--;
                continue;
            }
            zero_quota--;
        }
        if (i != 0 && a == g->lhs[i - 1] && b == g->rhs[i - 1] && g->ops[i] == g->ops[i - 1]) {
            i--;
            continue;
        }
        g->lhs[i] = a;
        g->rhs[i] = b;
    }
}

void Calc_GenerateProblemsWithDiv(CalcWork *g) {
    s32 zero_quota = 3;
    s32 i;
    for (i = 0; i < 4; i++) {
        s32 rem = 25;
        s32 j;
        for (j = 0; j < 3; j++) {
            s32 idx = Rng_Next(rem);
            idx += i * 25;
            g->ops[idx] = 3;
            rem--;
        }
    }
    {
        s32 k;
        for (k = 0; k < g->totalQuestions; k++) {
            s32 a, b;
            switch (g->ops[k]) {
            case 0:
            case 2:
                a = Rng_Next(10);
                b = Rng_Next(10);
                break;
            case 3:
                b = Rng_Range(1, 10);
                a = Rng_Next(10);
                a *= b;
                break;
            default:
                a = Rng_Next(19);
                b = Rng_Next(10);
                if (a - b > 9 || a < b) {
                    k--;
                    continue;
                }
                break;
            }
            if (a < 1 || b < 1) {
                if (zero_quota == 0 || a == b) {
                    k--;
                    continue;
                }
                zero_quota--;
            }
            if (k != 0 && a == g->lhs[k - 1] && b == g->rhs[k - 1] && g->ops[k] == g->ops[k - 1]) {
                k--;
                continue;
            }
            g->lhs[k] = a;
            g->rhs[k] = b;
        }
    }
}

/* --- calc_answer_setup.c --- */
/* Inferred unit: MWCC emits function sections in reverse definition order. */
extern void HwrMgr_DeactivateSlot(void *a, int b);
extern int HwrMgr_AddSlot(void *a, int b, int c, int d, int e, int f, int g, int h);
extern void HwrMgr_SetExpectedAnswer(void *a, int b, int c, int d);
extern int MicRec_Start(void *a, u16 b);

int Calc_ComputeAnswer(const CalcWork *w, int idx) {
    if (idx >= w->totalQuestions) {
        return -1;
    }
    switch (w->ops[idx]) {
    case 0:
        return w->lhs[idx] + w->rhs[idx];
    case 1:
        return w->lhs[idx] - w->rhs[idx];
    case 2:
        return w->lhs[idx] * w->rhs[idx];
    default:
        return w->lhs[idx] / w->rhs[idx];
    }
}

void Calc_SetupAnswerInput(CalcWork *w, int answer) {
    w->hwrSlotA = 0xff;
    w->hwrSlotB = 0xff;
    w->isCorrect = 0;
    if (w->isVoiceMode == 0) {
        w->hwrSlotB = HwrMgr_AddSlot(w->hwrMgr, 0, 0x36, 6, 0xf7, 0xb7, 0x60, 0x90);
        HwrMgr_SetExpectedAnswer(w->hwrMgr, w->hwrSlotB, 2, answer);
    } else {
        MicRec_Start(w->micRec, (u16)answer);
    }
}

void Calc_ClearInputSlot(CalcWork *w) {
    HwrMgr_DeactivateSlot(w->hwrMgr, w->hwrSlotB);
    Canvas_Clear(w->canvas, 0);
}

/* --- calc_update.c --- */
typedef volatile u32 vu32;


extern s32 g_LastResultRankValue;

extern s32 MicRec_PollResult(void *s);
void Calc_CheckAnswer(CalcWork *w);
void Calc_HandleDigitInput(CalcWork *w, int unused, int val);
extern void WhComm_SetSendPacket(void *ctx, s32 cmd, void *data);
extern s32 WhComm_GetRecvPacket(void *ctx, s32 aid, void *out_hdr, void *out_payload);
extern void Canvas_SetDrawSfxEnabled(void *context, s32 setting);
void Calc_DrawFrame(CalcWork *w);

s32 Calc_ScrollToNextQuestion(CalcWork *w);
s32 Calc_UpdateVoiceInput(CalcWork *w);
s32 Calc_UpdateHandwritingInput(CalcWork *w);

void Calc_Update(CalcWork *w) {
    s32 btn;

    if (g_AppMode == APP_MODE_WIRELESS) {
        if (g_PlayMode == PLAY_MODE_VS_CALC) {
            union {
                u32 raw;
                u8 type;
            } hdr;
            s32 i;
            WhComm_SetSendPacket(g_WhCommCtx, 3, &w->curQuestion);
            if (WhComm_GetRecvPacket(g_WhCommCtx, 0, &hdr, 0) != 0) {
                w->whCount = MATH_CountPopulation(hdr.raw >> 8);
            }
            for (i = 0; i < 16; i++) {
                s32 payload;
                if (WhComm_GetRecvPacket(g_WhCommCtx, i, &hdr, &payload) != 0) {
                    if (hdr.type == 3) {
                        w->whScores[i] = payload;
                    } else if (hdr.type == 4) {
                        w->whScores[i] = 999;
                    }
                }
            }
        }
    } else {
        if (w->state != 5 && (g_PadTriggered & 8)) {
            if (g_PlayMode == PLAY_MODE_QUICK_CALC) {
                w->substate = 0;
                w->nextScene = 4;
                w->state = 5;
            } else if (g_PlayMode == PLAY_MODE_TRAINING) {
                w->substate = 0;
                w->nextScene = 0x32;
                w->state = 5;
            }
        }
    }

    btn = TouchBtnMgr_Update(w->btnMgr);
    w->frame++;

    switch (w->state) {
    case 0:
        if (w->substate++ == 0) {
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
                w->state = 1;
                w->substate = 0;
                w->frame = 0;
                w->hwrBuf[0] = 0xff;
                w->hwrBuf[1] = 0xff;
                if (w->isVoiceMode == 0) {
                    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00u) | 0x1300u;
                } else {
                    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00u) | 0x1200u;
                }
                break;
            case 0:
                break;
            }
        }
        break;
    case 1:
        if (w->isVoiceMode != 0) {
            Calc_UpdateVoiceInput(w);
        } else {
            Calc_UpdateHandwritingInput(w);
        }
        if (w->state == 2) {
            s32 ans = Calc_ComputeAnswer(w, w->curQuestion + 1);
            if (ans >= 0) {
                w->nextAns = ans;
                Calc_SetupAnswerInput(w, ans);
            }
            w->hwrTimer = 0;
        }
        break;
    case 2:
        if (Calc_ScrollToNextQuestion(w) == 0) {
            if (w->curQuestion < w->totalQuestions) {
                w->state = 1;
                w->curAns = w->nextAns;
            } else {
                w->state = 4;
                w->finishFrame = w->frame;
                if (w->isVoiceMode == 0) {
                    Canvas_SetDrawSfxEnabled(w->canvas, 0);
                }
                g_LastResultFrames = Math_MinInt(w->finishFrame, 0x8c9f);
                g_LastResultScore = Math_MinInt(w->correctCount, 0xffff);
                REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00u) | 0x1200u;
            }
        }
        break;
    case 3:
        if (btn != w->field_28) {
            w->state = 1;
            w->field_28 = -1;
        }
        break;
    case 4:
        if (w->substate++ >= 110) {
            w->state = 5;
            w->substate = 0;
            w->nextScene = 0x2b;
        } else if (w->substate == 10) {
            Audio_PlaySeq(8);
        }
        break;
    case 5:
        if (w->substate++ == 0) {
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
                if (g_PlayMode != PLAY_MODE_FIRST_CHECK) {
                    g_NextSceneId = w->nextScene;
                    return;
                }
                g_LastResultRankValue = Math_MinInt((20 - w->correctCount) * 300 + w->finishFrame, 0x8c9f);
                g_NextSceneId = SCENE_SIGNATURE_ENTRY;
                return;
            case 0:
                break;
            }
        }
        break;
    }

    Calc_DrawFrame(w);
}

s32 Calc_UpdateHandwritingInput(CalcWork *w) {
    s32 update_ink = 1;
    s32 slot;

    if (TouchBtnMgr_IsTriggered(w->btnMgr) != 0) {
        Canvas_Clear(w->canvas, 0);
        HwrMgr_ClearAllSlots(w->hwrMgr);
        w->inputA[1] = 0xff;
        w->inputB[1] = 0xff;
        w->inputC[1] = 0xff;
        w->state = 3;
        w->waitTimer = 0;
        w->drawCnt = 0;
        w->field_28 = 0;
        Audio_PlaySeq(0x16);
        return update_ink;
    }

    if (w->waitTimer != 0) {
        w->waitTimer--;
        if (w->isCorrect == 0 && g_TouchState.touch != 0) {
            w->waitTimer = 0;
            w->drawCnt = 0;
        } else if (w->waitTimer == 0) {
            if (w->isCorrect != 0) {
                Calc_ClearInputSlot(w);
                w->correctCount++;
                Audio_PlaySeq(0x12);
                update_ink = 0;
                w->inputC[1] = 0;
                w->state = 2;
            } else {
                if (g_AppMode != APP_MODE_WIRELESS) {
                    Calc_ClearInputSlot(w);
                    w->state = 2;
                    update_ink = 0;
                }
                Audio_PlaySeq(0x13);
                w->inputC[1] = 1;
            }
        }
    }

    if (update_ink != 0) {
        Canvas_Update(w->canvas);
    }

    if (w->drawCnt != 0 && w->drawCnt < 8) {
        w->drawCnt++;
        if (w->isVoiceMode == 0 && w->drawCnt == 8) {
            Audio_PlaySeq(0x14);
        }
    }

    if (HwrMgr_Update(w->hwrMgr, &slot, update_ink) != 0) {
        Calc_HandleDigitInput(w, slot, w->hwrMgr->slots[slot].resultVal);
    } else {
        s32 i;
        for (i = 0; i < 2; i++) {
            if (w->hwrBuf[i] != 0xff) {
                Calc_HandleDigitInput(w, i, w->hwrBuf[i]);
                w->hwrBuf[i] = 0xff;
            }
        }
    }

    return 1;
}

s32 Calc_UpdateVoiceInput(CalcWork *w) {
    s32 res;

    if (TouchBtnMgr_IsTriggered(w->btnMgr) != 0) {
        w->state = 5;
        w->field_28 = 0;
        w->substate = 0;
        w->nextScene = 0x32;
        Audio_PlaySfx(0);
        return 1;
    }

    if (w->voiceRetry >= 8) {
        w->state = 5;
        w->substate = 0;
        w->nextScene = 0x66;
        return 1;
    }

    if (w->waitTimer != 0) {
        w->waitTimer--;
        if (w->waitTimer == 0) {
            if (w->isCorrect != 0) {
                w->correctCount++;
                w->inputC[1] = 0;
                w->state = 2;
                w->field_1c = 0;
                w->voiceRetry = 0;
            } else {
                w->inputC[1] = 1;
                w->field_1c = 0x3c;
                w->voiceRetry++;
                w->hwrSlotA = 0xff;
                w->hwrSlotB = 0xff;
                MicRec_Start(w->micRec, (u16)w->curAns);
            }
        }
        return 1;
    }

    res = MicRec_PollResult(w->micRec);
    if (res >= 0 && res < 10) {
        w->inputB[1] = res;
        Calc_CheckAnswer(w);
    }

    return 1;
}

s32 Calc_ScrollToNextQuestion(CalcWork *w) {
    s32 ret = 1;
    s32 do_hwr = 1;
    s32 slot;

    w->scroll += 15;
    if (w->scroll >= 0x134) {
        w->scroll = 0x134;
        w->inputA[0] = w->inputA[1];
        w->inputA[1] = 0xff;
        w->inputB[0] = w->inputB[1];
        w->inputB[1] = 0xff;
        w->inputC[0] = w->inputC[1];
        w->inputC[1] = 0xff;
        w->curQuestion++;
        switch (w->curQuestion) {
        case 10:
        case 30:
        case 50:
        case 70:
        case 90:
            if (w->totalQuestions > 40) {
                w->field_18 = 60;
            }
            break;
        }
        ret = 0;
    }

    if (w->isVoiceMode != 0) {
        return ret;
    }

    if (w->hwrTimer++ < 2) {
        do_hwr = 0;
    }

    if (do_hwr != 0) {
        Canvas_Update(w->canvas);
    }

    if (HwrMgr_Update(w->hwrMgr, &slot, do_hwr) != 0) {
        w->hwrBuf[slot] = (u16)w->hwrMgr->slots[slot].resultVal;
    }

    return ret;
}

/* --- calc_draw_frame.c --- */
void Calc_DrawFrame(CalcWork *w) {
    switch (w->state) {
    case 1:
        w->scroll = 0xda;
    case 2:
    case 3:
    case 4:
    case 5:
        Calc_RenderProblemsAndUI(w);
        break;
    }
    if (w->isVoiceMode == 0) {
        GXS_LoadBG0Char(Canvas_GetPixelBuffer(w->canvas), 0, 0x6000);
    }
    SpriteGroup_FlushPanel(w->renderGroup, 0);
    SpriteGroup_FlushPanel(w->renderGroup, 1);
}

/* --- calc_render_problems.c --- */
void Calc_RenderProblemRow(CalcWork *s, void *grp, s32 idx, s32 x, s32 row);
void Calc_RenderVsRank(CalcWork *s, s32 score);

void Calc_RenderProblemsAndUI(CalcWork *s) {
    s32 i;
    s32 y;
    s32 idx;
    s32 k;

    idx = s->curQuestion - 1;
    y = s->scroll;
    if (s->field_1c != 0) {
        s->field_1c--;
        SpriteGroup_SelectSprite(&s->renderGroup, 1, 1, 0x1b);
        s->renderX = 0x80000;
        s->renderY = 0x60000;
        SpriteGroup_SubmitSprite(&s->renderGroup);
    }

    if (s->curQuestion < s->totalQuestions) {
        if (s->lhs[s->curQuestion] > 9 || s->rhs[s->curQuestion] > 9) {
            SpriteGroup_SelectSprite(&s->renderGroup, 0, 0, 0x1f);
        } else {
            SpriteGroup_SelectSprite(&s->renderGroup, 0, 0, 0x1e);
        }
        s->renderPrio = 1;
        s->renderX = 0x80000;
        s->renderY = 0x60000;
        SpriteGroup_SubmitSprite(&s->renderGroup);
    }

    if (s->field_18 != 0) {
        k = (s->curQuestion - 10) / 20;
        s->field_18--;
        SpriteGroup_SelectSprite(&s->renderGroup, 0, 0, k + 0x20);
        s->renderX = 0xbc000;
        s->renderY = 0x60000;
        SpriteGroup_SubmitSprite(&s->renderGroup);
        if (s->isVoiceMode == 0 && s->field_18 == 0x3b) {
            if (k + 0x20 == 2) {
                Audio_PlaySfx(0x19);
            } else {
                Audio_PlaySfx(0x18);
            }
        }
    }

    for (i = 0; i < 4; i++) {
        if (idx >= s->totalQuestions) {
            break;
        }
        if (idx >= 0) {
            Calc_RenderProblemRow(s, &s->renderGroup, idx, y, i);
        }
        idx++;
        y -= 0x5a;
    }

    Calc_RenderVsRank(s, s->curQuestion);

    if (s->isVoiceMode != 0) {
        SpriteGroup_SelectSprite(&s->renderGroup, 1, 1, (s->field_28 == 0) ? 0x1a : 0x19);
        s->renderX = 0x100000;
        s->renderY = 0;
        SpriteGroup_SubmitSprite(&s->renderGroup);
    } else {
        SpriteGroup_SelectSprite(&s->renderGroup, 1, 1, (s->field_28 == 0) ? 1 : 0);
        s->renderX = 0x2d000;
        s->renderY = 0x60000;
        SpriteGroup_SubmitSprite(&s->renderGroup);
    }

    switch (g_WhCommCtx->f08 != 0) {
    case 0:
        break;
    default:
        SpriteGroup_SelectSprite(&s->renderGroup, 0, 0, WhComm_GetLinkLevel() + 0x27);
        s->renderX = 0x10000;
        s->renderY = 0xb0000;
        SpriteGroup_SubmitSprite(&s->renderGroup);
        break;
    }
}

void Calc_RenderProblemRow(CalcWork *s, void *grp, s32 idx, s32 x, s32 row) {
    s32 y;
    s32 drawn;

    y = 0x14;
    if (s->lhs[idx] > 9) {
        Calc_DrawSprite(s, grp, x, y, s->lhs[idx] / 10, 0, 1);
        y += 0x18;
    }
    Calc_DrawSprite(s, grp, x, y, s->lhs[idx] % 10, 0, 1);
    Calc_DrawSprite(s, grp, x, y + 0x1c, s->ops[idx] + 0x15, 0, 1);

    y += 0x38;
    if (s->rhs[idx] > 9) {
        Calc_DrawSprite(s, grp, x, y, s->rhs[idx] / 10, 0, 1);
        y += 0x18;
    }
    Calc_DrawSprite(s, grp, x, y, s->rhs[idx] % 10, 0, 1);
    Calc_DrawSprite(s, grp, x, y + 0x1c, 0x19, 0, 1);

    y += 0x3c;
    if (row > 1) {
        return;
    }

    if (row == 0) {
        if (s->inputA[row] > 0 && s->inputA[row] < 10) {
            Calc_DrawSprite(s, grp, x, y + 0x10, s->inputC[row] + 0x1c, 1, 0);
            Calc_DrawSprite(s, grp, x, y, s->inputA[row] + 0xa, 0, 1);
            Calc_DrawSprite(s, grp, x, y + 0x20, s->inputB[row] + 0xa, 0, 1);
        } else {
            Calc_DrawSprite(s, grp, x, y, s->inputC[row] + 0x1c, 1, 0);
            Calc_DrawSprite(s, grp, x, y, s->inputB[row] + 0xa, 0, 1);
        }
        return;
    }

    if (s->drawCnt >= 8) {
        Calc_DrawSprite(s, grp, x, y, 0x14, 0, 1);
        return;
    }

    drawn = 0;
    if (s->inputA[row] < 10 && (s->isVoiceMode != 0 || s->curAns > 9)) {
        if (s->inputC[row] < 0xf) {
            Calc_DrawSprite(s, grp, x, y + 0x10, s->inputC[row] + 0x1c, 1, 0);
            drawn++;
        }
        Calc_DrawSprite(s, grp, x, y, s->inputA[row] + 0xa, 0, 1);
        y += 0x20;
    }

    if (s->inputB[row] >= 10) {
        return;
    }
    if (drawn == 0 && s->inputC[row] < 0xf) {
        Calc_DrawSprite(s, grp, x, y, s->inputC[row] + 0x1c, 1, 0);
    }
    Calc_DrawSprite(s, grp, x, y, s->inputB[row] + 0xa, 0, 1);
}

void Calc_RenderVsRank(CalcWork *s, s32 score) {
    s32 my_id;
    s32 rank;
    s32 mode;
    Tbl62C4 t14;
    Tbl62B0 t00;
    s32 i;
    s32 cat;
    s32 id2;

    if (g_AppMode != APP_MODE_WIRELESS) {
        return;
    }

    my_id = g_WhCommCtx->f04;
    rank = 0;
    mode = Math_ClampInt(Locale_GetLanguage(-1), 0, 3);
    t14 = data_020c62c4;
    t00 = data_020c62b0;

    for (i = 0; i < 16; i++) {
        if (s->whScores[i] >= 0 && i != my_id) {
            if (score < s->whScores[i]) {
                rank++;
            }
        }
    }

    if (s->whCount > 9) {
        if (rank + 1 > 9) {
            cat = 0;
        } else {
            cat = 1;
        }
    } else {
        cat = 2;
    }

    if (s->whCount > 9) {
        SpriteGroup_SelectSprite(&s->renderGroup, 1, 1, 0x10);
        s->renderX = 0xe0000;
        s->renderY = t14.v[mode][cat][2];
        SpriteGroup_SubmitSprite(&s->renderGroup);
    }

    SpriteGroup_SelectSprite(&s->renderGroup, 1, 1, (s->whCount % 10) + 0xf);
    s->renderX = 0xe0000;
    s->renderY = t14.v[mode][cat][3];
    SpriteGroup_SubmitSprite(&s->renderGroup);

    if (rank + 1 > 9) {
        SpriteGroup_SelectSprite(&s->renderGroup, 1, 1, 6);
        s->renderX = 0xe0000;
        s->renderY = t14.v[mode][cat][0];
        SpriteGroup_SubmitSprite(&s->renderGroup);
    }

    SpriteGroup_SelectSprite(&s->renderGroup, 1, 1, ((rank + 1) % 10) + 5);
    s->renderX = 0xe0000;
    s->renderY = t14.v[mode][cat][1];
    SpriteGroup_SubmitSprite(&s->renderGroup);

    id2 = Locale_GetLanguage(-1);
    SpriteGroup_SelectSprite(&s->renderGroup, 1, 1, t00.v[id2] + cat);
    s->renderX = 0x80000;
    s->renderY = 0x60000;
    SpriteGroup_SubmitSprite(&s->renderGroup);
}

/* --- calc_input_check.c --- */
/* Inferred unit: MWCC emits function sections in reverse definition order. */
typedef struct {
    u8 pad0[0x250];
    void *f250;
    int pad1;
    int x;
    int y;
    u8 pad2[8];
    int f268;
    u8 pad3[0x18];
    int f284;
} GameObj;


void Calc_DrawSprite(void *unused, void *arg_obj, int x, int y, int arg4, int arg5, int arg6) {
    GameObj *obj = (GameObj *)arg_obj;
    (void)unused;
    SpriteGroup_SelectSprite(obj, 0, 0, arg4);
    obj->f268 = arg5;
    if (arg5 != 0) {
        NNS_G2dSetCellAnimationCurrentFrame(obj->f250, 0x1000);
    }
    obj->f284 = arg6;
    obj->x = x << 12;
    obj->y = y << 12;
    SpriteGroup_SubmitSprite(obj);
}

void Calc_HandleDigitInput(CalcWork *w, int unused, int val) {
    (void)unused;
    w->inputA[1] = 0xff;
    w->inputB[1] = 0xff;
    w->waitTimer = 0;
    if (val > 0x1000) {
        if (w->drawCnt == 0) {
            w->drawCnt++;
        }
        return;
    }
    w->drawCnt = 0;
    if (w->curAns > 9) {
        if (val > 9 && val < 100) {
            w->inputA[1] = val / 10;
            w->inputB[1] = val % 10;
            Calc_CheckAnswer(w);
        } else if (val < 10) {
            w->inputB[1] = val;
        }
    } else {
        if (val >= 10) {
            w->drawCnt++;
            return;
        }
        w->inputB[1] = val;
        Calc_CheckAnswer(w);
    }
}

void Calc_CheckAnswer(CalcWork *w) {
    int wrong = 0;
    if (w->inputB[1] > 9) {
        return;
    }
    if (w->curAns > 9) {
        if (w->isVoiceMode == 0) {
            if (w->inputA[1] < 1 || w->inputA[1] > 9) {
                return;
            }
        }
        if (w->inputA[1] != w->curAns / 10) {
            wrong = 1;
        }
    }
    if (w->inputB[1] != w->curAns % 10) {
        wrong = 1;
    }
    if (wrong == 0) {
        w->waitTimer = 1;
        w->isCorrect = 1;
    } else {
        if (w->isVoiceMode != 0) {
            w->waitTimer = 1;
        } else {
            w->waitTimer = 30;
        }
        w->isCorrect = 0;
    }
}
