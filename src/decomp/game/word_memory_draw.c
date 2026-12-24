#include "sdk/nnsys.h"
#include "game/recognition.h"
#include "game/ui_framework.h"
#include "game/word_memory.h"
#include "game/engine.h"
#include "game/text_engine.h"
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef signed long long s64;
typedef unsigned long long u64;




void WordMemory_DrawWordEntry(WordMemoryGame *s, s32 idx, s32 color);
void WordMemory_ClearCanvasAndHwr(WordMemoryGame *s);
void WordMemory_ClearMainText(WordMemoryGame *s);
void WordMemory_DrawSprite(WordMemoryGame *s, s32 screen, s32 x, s32 y, s32 animIdx, s32 prio, u8 stepFlag);

static inline void set_rg_pos(SpriteGroup *rg, s32 x, s32 y) {
    rg->renderX = x;
    rg->renderY = y;
}

static inline void set_rg_step(SpriteGroup *rg, u8 stepFlag) {
    rg->renderAnimFlag = stepFlag;
    if (stepFlag != 0) {
        NNS_G2dSetCellAnimationCurrentFrame(rg->renderInst, 0x1000);
    }
}

void WordMemory_DrawWordEntry(WordMemoryGame *s, s32 idx, s32 color) {
    s32 col = idx;
    s32 mod4;
    s32 is_main;
    s32 x;
    s32 y;

    if (idx >= 2) {
        col = idx + 2;
    }
    mod4 = col % 4;
    is_main = (mod4 < 2) ? 1 : 0;
    x = (mod4 % 2) * 0x5a + 0x14;
    y = 0xd6 - ((idx + 2) / 4) * 0x1e;
    if (g_IsLeftHanded != 0) {
        x = 0x8c - x;
    }
    TextMgr_DrawString(s->textMgr, is_main, s->words[idx], y, x, color, 1, 1, 0x60, 0x80);
}

void WordMemory_ClearCanvasAndHwr(WordMemoryGame *s) {
    Canvas_Clear(s->canvas, 0);
    HwrMgr_ClearAllSlots(s->hwrMgr);
}

void WordMemory_ClearMainText(WordMemoryGame *s) {
    TextMgr_ClearWindow(s->textMgr, 1, 1);
}

void WordMemory_DrawSprite(WordMemoryGame *s, s32 screen, s32 x, s32 y, s32 animIdx, s32 prio, u8 stepFlag) {
    SpriteGroup_SelectSprite(s->renderGroup, screen, (screen == 1) ? 1 : 0, animIdx);
    set_rg_pos(s->renderGroup, x << 12, y << 12);
    s->renderGroup->renderPrio = prio;
    set_rg_step(s->renderGroup, stepFlag);
    SpriteGroup_SubmitSprite(s->renderGroup);
}
