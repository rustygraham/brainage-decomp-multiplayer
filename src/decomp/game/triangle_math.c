#include "game/calc.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/recognition.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;
typedef int BOOL;

typedef struct {
    int v[2];
} Pair;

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

extern const Pair data_020c6388;
void TriangleMath_DrawSprite(void *unused, void *obj, int x, int y, int arg4, int arg5, int arg6);
extern void TriangleMath_CheckAnswer(TriangleMathWork *w, s32 answer);

/* --- triangle_math_problem_gen.c --- */
void TriangleMath_GenerateProblems(TriangleMathWork *base, int mode, int start, int end)
{
    int i, j;
    int run = 0;
    int prev = 4;
    int tbl[9];
    int a[3];

    for (i = start; i < end; i++) {
        Pair cnt = data_020c6388;
        switch (mode) {
        case 0:
        case 1:
        case 2:
        case 3:
            for (j = 0; j < 6; j++) {
                base->ops[i][j] = mode % 2;
            }
            break;
        case 4:
            for (j = 0; j < 6; j++) {
                int r = Rng_Next(2);
                if (run > 0 && r == prev) {
                    if (r == 0) {
                        r = 1;
                    } else {
                        r = 0;
                    }
                }
                if (r == prev) {
                    run++;
                } else {
                    run = 0;
                }
                base->ops[i][j] = r;
                prev = r;
            }
            break;
        default:
            for (j = 0; j < 6; j++) {
                int r = Rng_Next(2);
                if (cnt.v[r] == 0) {
                    if (r == 0) {
                        r = 1;
                    } else {
                        r = 0;
                    }
                }
                base->ops[i][j] = r;
                cnt.v[r]--;
            }
            break;
        }
    }

    {
    int m;
    for (m = start; m < end; m++) {
        int n = 9;
        for (j = 0; j < 9; j++) {
            tbl[j] = j + 1;
        }
        for (j = 0; j < 4; j++) {
            int r = Rng_Next(n);
            base->nums[m][j] = tbl[r];
            tbl[r] = tbl[--n];
        }
    }
    }

    if (mode == 0 || mode == 1 || mode == 4) {
        for (i = start; i < end; i++) {
            int k;
            for (k = 0; k < 2; k++) {
                if (base->ops[i][k] == 0) {
                    a[k] = base->nums[i][k] + base->nums[i][k + 1];
                } else {
                    a[k] = base->nums[i][k] - base->nums[i][k + 1];
                }
            }
            if (base->ops[i][k] == 0) {
                base->ans[i] = a[0] + a[1];
            } else {
                base->ans[i] = a[0] - a[1];
            }
        }
    } else {
        int b[2];
        for (i = start; i < end; i++) {
            for (j = 0; j < 3; j++) {
                if (base->ops[i][j] == 0) {
                    a[j] = base->nums[i][j] + base->nums[i][j + 1];
                } else {
                    a[j] = base->nums[i][j] - base->nums[i][j + 1];
                }
            }
            for (j = 0; j < 2; j++) {
                if (base->ops[i][j + 3] == 0) {
                    b[j] = a[j] + a[j + 1];
                } else {
                    b[j] = a[j] - a[j + 1];
                }
            }
            if (base->ops[i][j + 3] == 0) {
                base->ans[i] = b[0] + b[1];
            } else {
                base->ans[i] = b[0] - b[1];
            }
        }
    }
}

/* --- triangle_math_answer_setup.c --- */
/* Inferred unit: MWCC emits function sections in reverse definition order. */
typedef struct {
    u8 pad0[0x1ec];
    int f_1ec;
    u8 pad1[0x6c0];
    void *f_8b0;
    void *f_8b4;
    int f_8b8;
} GameWork;

extern void HwrMgr_DeactivateSlot(void *a, int b);
extern int HwrMgr_AddSlot(void *a, int b, int c, int d, int e, int f, int g, int h);
extern void HwrMgr_SetExpectedAnswer(void *a, int b, int c, int d);

void TriangleMath_SetupAnswerInput(void *arg, int answer) {
    GameWork *w = (GameWork *)arg;
    int absVal = (answer < 0) ? -answer : answer;
    w->f_8b8 = 0xff;
    w->f_1ec = 0;
    w->f_8b8 = HwrMgr_AddSlot(w->f_8b4, 0, 0x36, 6, 0xf7, 0xb7, 0x60, 0x90);
    HwrMgr_SetExpectedAnswer(w->f_8b4, w->f_8b8, 2, absVal);
}

void TriangleMath_ClearInputSlot(void *arg) {
    GameWork *w = (GameWork *)arg;
    HwrMgr_DeactivateSlot(w->f_8b4, w->f_8b8);
    Canvas_Clear(w->f_8b0, 0);
}

/* --- triangle_math_update.c --- */
typedef volatile u32 vu32;


extern void TriangleMath_HandleDigitInput(TriangleMathWork *w, s32 slot, s32 val);
extern s32 TriangleMath_ScrollToNextQuestion(TriangleMathWork *w);
extern void TriangleMath_DrawFrame(TriangleMathWork *w);

s32 TriangleMath_UpdateInput(TriangleMathWork *w);

void TriangleMath_Update(TriangleMathWork *w) {
    s32 btn = TouchBtnMgr_Update(w->btnMgr);

    if (w->state != 5 && (g_PadTriggered & 8)) {
        w->substate = 0;
        w->nextScene = 0x32;
        w->state = 5;
    }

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
                REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00u) | 0x1300u;
                break;
            case 0:
                break;
            }
        }
        break;
    case 1:
        if (TriangleMath_UpdateInput(w) == 0) {
            if (w->curQuestion < 9) {
                TriangleMath_SetupAnswerInput(w, w->ans[w->curQuestion + 1]);
            }
        }
        break;
    case 2:
        if (TriangleMath_ScrollToNextQuestion(w) == 0) {
            if (w->curQuestion < 10) {
                w->state = 1;
            } else {
                w->state = 4;
                w->finishFrame = w->frame;
                g_LastResultFrames = Math_MinInt(w->finishFrame, 0x8c9f);
                g_LastResultScore = Math_MinInt(w->correctCount, 0xffff);
            }
        }
        break;
    case 3:
        if (btn != w->field_14) {
            w->state = 1;
            w->field_14 = -1;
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
                g_NextSceneId = w->nextScene;
                return;
            case 0:
                break;
            }
        }
        break;
    }

    TriangleMath_DrawFrame(w);
}

s32 TriangleMath_UpdateInput(TriangleMathWork *w) {
    s32 update_ink = 1;
    s32 slot;

    if (TouchBtnMgr_IsTriggered(w->btnMgr) != 0) {
        Canvas_Clear(w->canvas, 0);
        HwrMgr_ClearAllSlots(w->hwrMgr);
        w->curA = 0xff;
        w->curB = 0xff;
        w->state = 3;
        w->waitTimer = 0;
        w->drawCnt = 0;
        w->field_14 = 0;
        Audio_PlaySeq(0x16);
        return update_ink;
    }

    if (w->waitTimer != 0) {
        w->waitTimer--;
        if (w->isCorrect == 0 && g_TouchState.touch != 0) {
            w->waitTimer = 0;
            w->drawCnt = 0;
        } else if (w->waitTimer == 0) {
            TriangleMath_ClearInputSlot(w);
            if (w->isCorrect != 0) {
                w->correctCount++;
                Audio_PlaySeq(0x12);
                w->curC = 0;
            } else {
                Audio_PlaySeq(0x13);
                w->curC = 1;
            }
            w->state = 2;
            w->waitTimer = 4;
            update_ink = 0;
        }
    }

    if (update_ink != 0) {
        Canvas_Update(w->canvas);
    }

    if (w->drawCnt != 0 && w->drawCnt < 8) {
        w->drawCnt++;
        if (w->drawCnt == 8) {
            Audio_PlaySeq(0x14);
        }
    }

    if (HwrMgr_Update(w->hwrMgr, &slot, update_ink) != 0) {
        TriangleMath_HandleDigitInput(w, slot, w->hwrMgr->slots[slot].resultVal);
    }

    return update_ink;
}

/* --- triangle_math_render_ui.c --- */
/* Inferred unit: MWCC emits function sections in reverse definition order. */
typedef unsigned char u8;
typedef unsigned int u32;


extern void TriangleMath_RenderPyramid(TriangleMathWork *w, void *sub, int idx);

void TriangleMath_RenderUI(TriangleMathWork *w);

int TriangleMath_ScrollToNextQuestion(TriangleMathWork *w) {
    int ret = 1;
    if (w->waitTimer != 0) {
        w->waitTimer--;
        return ret;
    }
    w->scrollY += 0x15;
    if (w->scrollY >= w->targetY) {
        w->scrollY = w->targetY;
        w->curQuestion++;
        w->curA = 0xff;
        w->curB = 0xff;
        ret = 0;
    }
    return ret;
}

void TriangleMath_DrawFrame(TriangleMathWork *w) {
    switch (w->state) {
    case 1:
        if (w->difficulty == 0) {
            w->scrollY = 0xc8;
        } else {
            w->scrollY = 0xe2;
        }
        w->targetY = w->scrollY + 0x100;
    case 2:
    case 3:
    case 4:
        TriangleMath_RenderUI(w);
        break;
    }
    GXS_LoadBG0Char(Canvas_GetPixelBuffer(w->canvas), 0, 0x6000);
    SpriteGroup_FlushPanel(w->renderGroup, 0);
    SpriteGroup_FlushPanel(w->renderGroup, 1);
}

void TriangleMath_RenderUI(TriangleMathWork *w) {
    if (w->state != 4) {
        if (w->difficulty == 0) {
            TriangleMath_RenderPyramid(w, w->renderGroup, 3);
        } else {
            TriangleMath_RenderPyramid(w, w->renderGroup, 4);
        }
    }
    SpriteGroup_SelectSprite(w->renderGroup, 1, 1, (w->field_14 == 0) ? 1 : 0);
    w->renderX = 0x2d000;
    w->renderY = 0x60000;
    SpriteGroup_SubmitSprite(w->renderGroup);
}

/* --- triangle_math_render_pyramid.c --- */
void TriangleMath_RenderPyramid(TriangleMathWork *self, void *obj, int count)
{
    int yBase;
    int opIdx = 0;
    int x = self->scrollY;
    int y;
    int i;

    if (count == 3) {
        yBase = 0x38;
    } else {
        yBase = 0x24;
    }

    for (i = 0, y = yBase; i < count; i++, y += 0x28) {
        TriangleMath_DrawSprite(self, obj, x, y, self->nums[self->curQuestion][i], 0, 1);
    }

    for (i = 0, y = yBase + 0x14; i < count - 1; i++, y += 0x28) {
        TriangleMath_DrawSprite(self, obj, x - 0x20, y, self->ops[self->curQuestion][opIdx++] + 0x15, 0, 1);
    }

    for (i = 0, y = yBase + 0x14; i < count - 1; i++, y += 0x28) {
        TriangleMath_DrawSprite(self, obj, x - 0x3e, y, 0x1a, 0, 1);
    }

    x -= 0x5c;
    for (i = 0, y = yBase + 0x28; i < count - 2; i++, y += 0x28) {
        TriangleMath_DrawSprite(self, obj, x, y, self->ops[self->curQuestion][opIdx++] + 0x15, 0, 1);
    }

    if (count == 4) {
        for (i = 0, y = yBase + 0x28; i < 2; i++, y += 0x28) {
            TriangleMath_DrawSprite(self, obj, x - 0x1e, y, 0x1a, 0, 1);
        }
        x -= 0x3c;
        TriangleMath_DrawSprite(self, obj, x, yBase + 0x3c, self->ops[self->curQuestion][opIdx] + 0x15, 0, 1);
    }

    if (self->ans[self->curQuestion] < 0) {
        TriangleMath_DrawSprite(self, obj, x - 0x2a, 0x30, 0x16, 0, 1);
    }

    TriangleMath_DrawSprite(self, obj, x - 0x2a, 0x60, 0x25, 0, 1);

    if (self->drawCnt >= 8) {
        TriangleMath_DrawSprite(self, obj, x - 0x2a, 0x60, 0x26, 0, 1);
    } else {
        int val = self->ans[self->curQuestion];
        if (val < 0) {
            val = -val;
        }
        y = (val > 9) ? 0x53 : 0x60;
        if (self->curA < 10 && val > 9) {
            TriangleMath_DrawSprite(self, obj, x - 0x2a, y, self->curA, 0, 1);
            y += 0x1a;
        }
        if (self->curB < 10) {
            TriangleMath_DrawSprite(self, obj, x - 0x2a, y, self->curB, 0, 1);
        }
    }

    if (self->state == 2) {
        TriangleMath_DrawSprite(self, obj, x - 0x2a, 0x60, self->curC + 0x1c, 1, 0);
    }
}

/* --- triangle_math_draw_sprite.c --- */
void TriangleMath_DrawSprite(void *unused, void *arg_obj, int x, int y, int arg4, int arg5, int arg6) {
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

/* --- triangle_math_digit_input.c --- */
void TriangleMath_HandleDigitInput(TriangleMathWork *w, s32 arg1, s32 arg2) {
    s32 val;

    w->curA = 0xff;
    w->curB = 0xff;
    w->waitTimer = 0;

    if (arg2 > 0x1000) {
        if (w->drawCnt == 0) {
            w->drawCnt++;
        }
        return;
    }

    w->drawCnt = 0;
    if (arg1 != w->hwrSlot) {
        return;
    }

    val = w->ans[w->curQuestion];
    if (val < 0) {
        val = -val;
    }

    if (val > 9) {
        if (arg2 > 9 && arg2 < 100) {
            w->curA = arg2 / 10;
            w->curB = arg2 % 10;
            TriangleMath_CheckAnswer(w, val);
        } else if (arg2 < 10) {
            w->curB = arg2;
        }
    } else {
        if (arg2 < 10) {
            w->curB = arg2;
            TriangleMath_CheckAnswer(w, val);
        } else if (w->drawCnt == 0) {
            w->drawCnt++;
        }
    }
}
