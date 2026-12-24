#include "game/calc.h"
#include "game/ui_framework.h"
#include "sdk/hw_regs.h"
/* Inferred unit: MWCC emits function sections in reverse definition order. */
typedef unsigned char u8;
typedef unsigned int u32;


extern void MicRec_SetMode(void *a, int b);
extern void HwrMgr_ResetAll(void *a);

void Calc_SetupHandwritingInput(CalcWork *w) {
    volatile u32 *dispA = &REG_DISPCNT;
    volatile u32 *dispB = &REG_DISPCNT_SUB;
    TouchBtnMgr_Reset(w->btnMgr);
    TouchBtnMgr_AddButton(w->btnMgr, 0, 0, 0, 0, 0x30, 0xc0);
    Canvas_Init(w->canvas, 4, 1, 0);
    Canvas_AddDrawRect(w->canvas, 0x36, 6, 0xc1, 0xb1);
    TouchBtnMgr_AttachCanvas(w->btnMgr, w->canvas);
    HwrMgr_ResetAll(w->hwrMgr);
    *dispA = (*dispA & ~0x1f00U) | 0x1000U;
    *dispB = (*dispB & ~0x1f00U) | 0x1100U;
}

void Calc_SetupVoiceInput(CalcWork *w) {
    volatile u32 *dispA = &REG_DISPCNT;
    volatile u32 *dispB = &REG_DISPCNT_SUB;
    TouchBtnMgr_Reset(w->btnMgr);
    TouchBtnMgr_AddButton(w->btnMgr, 0, 0, 0xe0, 8, 0x20, 0x40);
    if (w->isVoiceMode != 0) {
        MicRec_SetMode(w->micRec, 1);
    }
    *dispA = (*dispA & ~0x1f00U) | 0x1000U;
    *dispB = (*dispB & ~0x1f00U) | 0x1000U;
}
