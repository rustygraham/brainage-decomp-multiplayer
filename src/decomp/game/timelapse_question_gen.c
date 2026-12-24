#include "game/save_system.h"
#include "game/time_lapse.h"
#include "sdk/nitro.h"
#include "game/engine.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

extern void TimeLapse_SetupQuestionInput(TimeLapseGame *g, s32 idx);
extern void TimeLapse_GenerateQuestions(TimeLapseGame *g);
extern void Rng_Init(u32 seed);
extern s32 Rng_Range(s32 lo, s32 hi);
extern void HwrMgr_DeactivateSlot(void *mgr, s32 slot);
extern void HwrMgr_SetExpectedAnswer(void *mgr, s32 slot, s32 mode, s32 val);
extern s32 HwrMgr_AddSlot(void *mgr, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7);

void TimeLapse_ResetSession(TimeLapseGame *g) {
    SaveTime t;
    g->state = 0;
    g->substate = 0;
    g->timer = 0;
    g->curQuestion = 0;
    g->score = 0;
    g->f08 = 0;
    g->fe0 = 0;
    g->fe4 = 1;
    g->fdc = 0;
    g->f14 = 0xcb;
    g->f18[0] = 0;
    g->f18[1] = 0;
    g->fe8 = 0xff;
    g->fec = 0xff;
    g->ff0 = 0xff;
    g->ff4 = 0xff;
    RTC_GetTime(&t);
    Rng_Init(t.second + (t.hour + t.minute));
    TimeLapse_GenerateQuestions(g);
    TimeLapse_SetupQuestionInput(g, g->curQuestion);
}

void TimeLapse_GenerateQuestions(TimeLapseGame *g) {
    s32 i;
    g->clockHours[0] = 0;
    g->clockMins[0] = 0;
    for (i = 1; i < 11; i++) {
        if (i < 3) {
            g->deltaHours[i - 1] = Rng_Next(3);
            g->deltaMins[i - 1] = Rng_Range(1, 6) * 10;
        } else if (i < 5) {
            g->deltaHours[i - 1] = Rng_Next(3);
            g->deltaMins[i - 1] = Rng_Range(1, 12) * 5;
        } else if (i < 8) {
            g->deltaHours[i - 1] = Rng_Range(2, 6);
            g->deltaMins[i - 1] = Rng_Range(1, 12) * 5;
        } else {
            g->deltaHours[i - 1] = Rng_Range(6, 9);
            g->deltaMins[i - 1] = Rng_Range(1, 12) * 5;
        }
        g->clockHours[i] = g->clockHours[i - 1] + g->deltaHours[i - 1];
        g->clockMins[i] = g->clockMins[i - 1] + g->deltaMins[i - 1];
        if (g->clockMins[i] >= 60) {
            g->clockHours[i]++;
            g->clockMins[i] -= 60;
        }
        if (g->clockHours[i] >= 12) {
            g->clockHours[i] -= 12;
        }
    }
}

void TimeLapse_SetupQuestionInput(TimeLapseGame *g, s32 idx) {
    g->slotHour = HwrMgr_AddSlot(g->hwrMgr, 0, 0x86, 5, 0xf6, 0x6f, 0xa0, 0xc0);
    HwrMgr_SetExpectedAnswer(g->hwrMgr, g->slotHour, 2, g->deltaHours[idx]);
    g->slotMin = HwrMgr_AddSlot(g->hwrMgr, 0, 6, 5, 0x76, 0x6f, 0xa0, 0xc0);
    HwrMgr_SetExpectedAnswer(g->hwrMgr, g->slotMin, 2, g->deltaMins[idx]);
}

void TimeLapse_ClearInputSlots(TimeLapseGame *g) {
    HwrMgr_DeactivateSlot(g->hwrMgr, g->slotHour);
    HwrMgr_DeactivateSlot(g->hwrMgr, g->slotMin);
    Canvas_Clear(g->canvas, 0);
}
