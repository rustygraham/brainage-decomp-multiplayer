#include "game/scene_ids.h"
#include "game/calc.h"
#include "game/engine.h"
#include "sdk/nitro.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s32 v[3];
} OpCounts;


extern const OpCounts data_020c62a4;

extern void Calc_GenerateProblemsVoice(CalcWork *g);
extern void Calc_GenerateProblemsStandard(CalcWork *g);
extern void Calc_GenerateProblemsWithDiv(CalcWork *g);
extern void Rng_Init(u32 seed);
extern s32 g_VsQuestionCount;
extern int WebNet_IsOnlineActive(void);
extern u32 WebNet_GetMatchSeed(void);
extern s32 Calc_ComputeAnswer(const CalcWork *w, s32 idx);
extern void Calc_SetupAnswerInput(CalcWork *w, s32 answer);

void Calc_GenerateQuestionSet(CalcWork *w);

void Calc_ResetSession(CalcWork *w) {
    s32 i;
    s32 ans;

    w->state = 0;
    w->substate = 0;
    w->frame = 0;
    w->field_18 = 0;
    w->field_1c = 0;
    w->curQuestion = 0;
    w->correctCount = 0;
    w->waitTimer = 0;
    w->scroll = 0xda;
    w->field_568 = 0;
    w->field_56c = 0;
    w->drawCnt = 0;
    w->field_28 = -1;
    w->voiceRetry = 0;

    if (g_AppMode == APP_MODE_WIRELESS) {
        s32 q = g_VsQuestionCount;
        if (q < 1) {
            q = 30;
        } else if (q > 100) {
            q = 100;
        }
        w->totalQuestions = q;
    } else if (g_AppMode == APP_MODE_QUICK_PLAY || w->mode == 1) {
        w->totalQuestions = 20;
    } else if (w->isVoiceMode != 0) {
        w->totalQuestions = 50;
    } else {
        w->totalQuestions = 100;
    }

    for (i = 0; i < 2; i++) {
        w->inputA[i] = 0xff;
        w->inputB[i] = 0xff;
        w->inputC[i] = 0xff;
    }

    if (g_AppMode != APP_MODE_WIRELESS) {
        u32 t[4];
        RTC_GetTime(t);
        Rng_Init(t[0] + t[1] + t[2]);
    } else if (WebNet_IsOnlineActive()) {
        Rng_Init(WebNet_GetMatchSeed());
    }

    Calc_GenerateQuestionSet(w);
    ans = Calc_ComputeAnswer(w, w->curQuestion);
    if (ans >= 0) {
        w->curAns = ans;
        w->nextAns = ans;
        Calc_SetupAnswerInput(w, ans);
    }
}

void Calc_GenerateQuestionSet(CalcWork *w) {
    OpCounts rem = data_020c62a4;
    s32 bag[12];
    s32 bag_cnt = 0;
    s32 streak = 0;
    s32 prev = 4;
    s32 out_cnt = 0;

    do {
        s32 k;
        s32 empty;
        do {
            s32 i;
            empty = 0;
            if (bag_cnt > 9) {
                break;
            }
            for (i = 0; i < 3; i++) {
                if (rem.v[i] == 0) {
                    empty++;
                } else {
                    bag[bag_cnt] = i;
                    rem.v[i]--;
                    bag_cnt++;
                }
            }
        } while (empty < 3);

        for (k = 0; k < 10; k++) {
            s32 idx = (s32)Rng_Next((u32)bag_cnt);
            s32 op;
            if (streak > 0 && prev == bag[idx]) {
                s32 j;
                for (j = 0; j < bag_cnt; j++) {
                    if (j != idx && bag[idx] != bag[j]) {
                        idx = j;
                        break;
                    }
                }
            }
            op = bag[idx];
            w->ops[out_cnt++] = op;
            if (prev == op) {
                streak++;
            } else {
                streak = 0;
            }
            prev = op;
            bag_cnt--;
            if (bag_cnt == 0) {
                break;
            }
            bag[idx] = bag[bag_cnt];
        }
    } while (out_cnt < w->totalQuestions);

    if (w->isVoiceMode != 0) {
        Calc_GenerateProblemsVoice(w);
    } else if (w->mode < 2) {
        Calc_GenerateProblemsStandard(w);
    } else {
        Calc_GenerateProblemsWithDiv(w);
    }
}
