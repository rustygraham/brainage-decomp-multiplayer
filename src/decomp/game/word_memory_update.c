#include "game/scene_ids.h"
#include "game/recognition.h"
#include "game/ui_framework.h"
#include "game/word_memory.h"
#include "sdk/nitro.h"
#include "game/text_engine.h"
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef signed long long s64;
typedef unsigned long long u64;


typedef struct {
    u16 x;
    u16 y;
    u16 touch;
    u16 validity;
} TpData;

extern void WordMemory_DrawSprite(WordMemoryGame *s, s32 screen, s32 x, s32 y, s32 animIdx, s32 prio, u8 stepFlag);
extern void WordMemory_ClearMainText(WordMemoryGame *s);
extern void WordMemory_ClearCanvasAndHwr(WordMemoryGame *s);
extern void WordMemory_DrawWordEntry(WordMemoryGame *s, s32 idx, s32 color);
extern int Audio_PlaySfx(s32 id);
extern int Audio_PlaySeq(s32 id);
extern void FileLoader_LoadWithCallback(const void *input, void *callback, u32 offset, void *argument, u32 count);
extern void Gfx_LoadSubBg2Scr(const void *src, u32 off, u32 size);
extern int NNS_G2dCharCanvasDrawChar(void *surface, void *rangeCtx, s32 x, s32 y, s32 a4, u16 ch);
extern void SpriteGroup_ResetAnim(SpriteGroup *group, s32 panel, s32 slot, s32 index);
extern void HwrMgr_SetCandidateWordList(HwrMgr *m, s32 idx, const u16 **list, u32 cnt);
extern void Canvas_SetDrawSfxEnabled(void *context, s32 flag);
extern u32 Math_MinInt(s32 count, s32 maxVal);

extern u8 g_IsLeftHanded;
extern u8 g_TouchTriggered;
extern u16 g_PadTriggered;
extern u32 g_FadeDuration;
extern u32 g_LastResultScore;
extern u32 g_FadeTimer;
extern u32 g_NextSceneId;
extern u32 g_FadeMode;
extern u32 g_FadeNextMode;
extern u32 g_FadeDirection;
extern u32 g_FadeScreenMask;
extern TpData g_TouchState;

extern u32 data_020cc88c;
extern u32 data_020cc8a8;

static inline u8 canvas_btn_trig(CanvasState *c, s32 id) {
    if (id >= 0) {
        return c->btnTrig[id];
    }
    return 0;
}

static inline u8 canvas_btn_hold(CanvasState *c, s32 id) {
    if (id >= 0) {
        return c->btnHeld[id];
    }
    return 0;
}

void WordMemory_Update(WordMemoryGame *s) {
    if (s->state == 0 || s->state == 1) {
        s32 totalSec = (s->timer + 59) / 60;
        s32 minutes = totalSec / 60;
        if (minutes > 0) {
            WordMemory_DrawSprite(s, 1, 0xd8, 0x18, minutes + 2, 0, 0);
            if (totalSec >= 10) {
                WordMemory_DrawSprite(s, 1, 0xd8, 0x58, (totalSec % 60) / 10 + 2, 0, 0);
            }
            WordMemory_DrawSprite(s, 1, 0xd8, 0x6c, (totalSec % 10) + 2, 0, 0);
            WordMemory_DrawSprite(s, 1, 0x80, 0x60, 0, 0, 0);
        } else {
            if (totalSec >= 10) {
                WordMemory_DrawSprite(s, 1, 0xd8, 0x3c, (totalSec % 60) / 10 + 2, 0, 0);
            }
            WordMemory_DrawSprite(s, 1, 0xd8, 0x50, (totalSec % 10) + 2, 0, 0);
            WordMemory_DrawSprite(s, 1, 0x80, 0x60, 1, 0, 0);
        }
    }

    switch (s->state) {
    case 0:
        s->timer--;
        if (s->timer == 0 || (u16)(g_PadTriggered & 4) != 0) {
            Audio_PlaySfx(0x3a);
            s->state = 1;
            s->timer = 0x2a30;
            REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1600;
            REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1700;
            TextMgr_ClearWindow(s->textMgr, 1, 1);
            TextMgr_ClearWindow(s->textMgr, 0, 1);
            FileLoader_LoadWithCallback(&data_020cc88c, Gfx_LoadSubBg2Scr, 0, 0, 0);
            WordMemory_ClearCanvasAndHwr(s);
            WordMemory_ClearMainText(s);
        }
        break;

    case 1: {
        s32 i;
        s32 count;
        s->timer--;
        if (s->lockTimer > 0) {
            s->lockTimer--;
        } else {
            s32 recogBoxId;
            Canvas_Update(s->canvas);
            if (HwrMgr_Update(s->hwrMgr, &recogBoxId, 1) != 0) {
                if (recogBoxId == s->hwrSlotId) {
                    s8 utf8Buf[32];
                    s32 utf8Len = 0;
                    s32 idx;
                    u16 *recogStr = s->hwrMgr->slots[recogBoxId].wordA;

                    TextMgr_ClearWindow(s->textMgr, 1, 1);
                    for (idx = 0; recogStr[idx] != 0; idx++) {
                        u16 ch = recogStr[idx];
                        if (ch >= 0x800) {
                            utf8Buf[utf8Len] = ((ch >> 12) & 0x0f) | 0xe0;
                            utf8Buf[utf8Len + 1] = ((ch >> 6) & 0x3f) | 0x80;
                            utf8Buf[utf8Len + 2] = (ch & 0x3f) | 0x80;
                            utf8Len += 3;
                        } else if (ch < 0x80) {
                            utf8Buf[utf8Len] = ch & 0x7f;
                            utf8Len += 1;
                        } else {
                            utf8Buf[utf8Len] = ((ch >> 6) & 0x1f) | 0xc0;
                            utf8Buf[utf8Len + 1] = (ch & 0x3f) | 0x80;
                            utf8Len += 2;
                        }
                        NNS_G2dCharCanvasDrawChar(s->surface, s->rangeCtx, 0x70, idx * 0x2e + 7, 0, ch);
                    }
                    utf8Buf[utf8Len] = 0;

                    for (i = 0; i < 30; i++) {
                        s32 j;
                        s32 match = (utf8Buf[0] != 0) ? 1 : 0;
                        for (j = 0; s->words[i][j] != 0; j++) {
                            s8 c1 = s->words[i][j];
                            s8 c2 = utf8Buf[j];
                            if (c1 >= 'A' && c1 <= 'Z') {
                                c1 += 0x20;
                            }
                            if (c2 >= 'A' && c2 <= 'Z') {
                                c2 += 0x20;
                            }
                            if (c2 == 0 || c2 != c1) {
                                match = 0;
                                break;
                            }
                        }
                        if (match != 0) {
                            if (s->found[i] != 0) {
                                TextMgr_DrawMessageById(s->textMgr, 1, 0x2c, 0xe0, 8, 0, 1, 1, 0x60, 0x80);
                                s->dupMsgTimer = 0x78;
                                s->lockTimer = 0x14;
                                Audio_PlaySfx(0x20);
                                break;
                            } else {
                                s32 prevFound = 0;
                                s32 k;
                                s32 m;
                                s32 n;
                                s->found[i] = 1;
                                WordMemory_ClearCanvasAndHwr(s);
                                s->lockTimer = 0x14;
                                s->okAnimTimer = 0x5a;
                                SpriteGroup_ResetAnim(s->renderGroup, 0, 0, 0xe);
                                for (k = 0; k < i; k++) {
                                    if (s->found[k] != 0) {
                                        prevFound++;
                                    }
                                }
                                s->foundCount++;
                                for (m = i - prevFound; m < 30 - s->foundCount; m++) {
                                    for (n = 0; n < 4; n++) {
                                        s->utf16Words[m][n] = s->utf16Words[m + 1][n];
                                    }
                                }
                                HwrMgr_SetCandidateWordList(s->hwrMgr, s->hwrSlotId, (const u16 **)s->utf16Words, 30u - s->foundCount);
                                Audio_PlaySeq(0x12);
                                break;
                            }
                        }
                    }
                }
            }
        }

        if (s->okAnimTimer > 0) {
            s->okAnimTimer--;
            if (s->lockTimer == 0 && g_TouchState.touch != 0 && g_TouchState.y >= 0x10 && g_TouchState.y < 0x5a) {
                s->okAnimTimer = 0;
            }
            if (s->okAnimTimer == 0) {
                WordMemory_ClearMainText(s);
            }
            WordMemory_DrawSprite(s, 0, 0x80, 0x60, 0xe, 0, 1);
        }

        if (s->dupMsgTimer > 0) {
            s->dupMsgTimer--;
            if (s->lockTimer == 0 && g_TouchState.touch != 0) {
                s->dupMsgTimer = 0;
            }
            if (s->dupMsgTimer <= 0) {
                TextMgr_ClearWindow(s->textMgr, 1, 1);
            }
        }

        if (s->lockTimer == 0 && g_TouchState.touch != 0) {
            if (canvas_btn_trig(s->canvas, s->clearBtnId) != 0) {
                WordMemory_ClearCanvasAndHwr(s);
                WordMemory_ClearMainText(s);
                s->clearBtnState = 1;
                Audio_PlaySeq(0x16);
            } else {
                s->clearBtnState = canvas_btn_hold(s->canvas, s->clearBtnId);
            }
        } else {
            s->clearBtnState = 0;
        }

        WordMemory_DrawSprite(s, 1, 0x2d, 0x60, (s->clearBtnState != 0) ? 0xd : 0xc, 0, 0);

        count = 0;
        for (i = 0; i < 30; i++) {
            if (s->found[i] != 0) {
                count++;
            }
        }
        if (s->timer == 0 || count == 30 || (u16)(g_PadTriggered & 4) != 0) {
            s->state = 4;
            s->timer = 0;
            Audio_PlaySeq(8);
            Canvas_SetDrawSfxEnabled(s->canvas, 0);
        }

        DC_FlushRange(Canvas_GetPixelBuffer(s->canvas), 0x6000);
        GXS_LoadBG0Char(Canvas_GetPixelBuffer(s->canvas), 0, 0x6000);
        break;
    }

    case 4:
        s->timer++;
        if (s->timer >= 0x6e) {
            s->state = 2;
            if (g_FadeMode == 0) {
                g_FadeMode = 3;
                g_FadeDirection = 0;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        }
        WordMemory_DrawSprite(s, 1, 0x2d, 0x60, (s->clearBtnState != 0) ? 0xd : 0xc, 0, 0);
        break;

    case 2:
        switch (g_FadeMode == 0) {
        case 0:
            break;
        default: {
            s32 i;
            REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1200;
            REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1600;
            FileLoader_LoadWithCallback(&data_020cc8a8, Gfx_LoadSubBg2Scr, 0, 0, 0);
            TextMgr_ClearWindow(s->textMgr, 1, 1);
            TextMgr_ClearWindow(s->textMgr, 0, 1);
            TextMgr_DrawMessageById(s->textMgr, 0, 0xd7, 0xdd, 0xe, 0, 1, 1, 0x60, 0x80);
            for (i = 0; i < 30; i++) {
                WordMemory_DrawWordEntry(s, i, s->found[i]);
            }
            s->state = 3;
            s->timer = 0;
            if (g_FadeMode == 0) {
                g_FadeMode = g_FadeNextMode;
                g_FadeDirection = 1;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
            Audio_PlaySfx(0xc);
            break;
        }
        }
        break;

    case 3: {
        s32 i;
        s32 foundIdx;
        s->timer++;
        for (i = 0, foundIdx = 0; i < 30; i++) {
            if (s->found[i] != 0) {
                foundIdx++;
                if (foundIdx == (s->timer >> 3)) {
                    typedef enum { SCR_0 = 0, SCR_1 = 1 } Scr;
                    s32 col = (i < 2) ? i : (i + 2);
                    s32 mod4 = col % 4;
                    s32 is_main = (mod4 < 2) ? 1 : 0;
                    s32 x = (mod4 % 2) * 0x5a + 0x2c;
                    s32 y = 0xf2 - ((i + 2) / 4) * 0x1e;
                    Scr screen;
                    if (g_IsLeftHanded != 0) {
                        x = 0xbc - x;
                    }
                    if (is_main != 0) {
                        screen = SCR_0;
                    } else {
                        screen = SCR_1;
                    }
                    WordMemory_DrawSprite(s, screen, y, x, 0xe, 0, 1);
                    if ((s->timer & 7) == 0) {
                        Audio_PlaySfx(0x3b);
                    }
                }
            }
        }
        switch (g_FadeMode == 0) {
        default:
            if (g_TouchTriggered != 0 && g_TouchState.x >= 0xe0 && g_TouchState.y >= 0x80) {
                s->state = 5;
                s->timer = 0;
                Audio_PlaySfx(0x13);
                WordMemory_DrawSprite(s, 1, 0x100, 0xc0, 0x10, 0, 0);
                break;
            }
        case 0:
            WordMemory_DrawSprite(s, 1, 0x100, 0xc0, 0xf, 0, 0);
            break;
        }
        break;
    }

    case 5:
        WordMemory_DrawSprite(s, 1, 0x100, 0xc0, 0x10, 0, 0);
        switch (g_FadeMode == 0) {
        case 0:
            break;
        default: {
            s32 i;
            s32 count = 0;
            for (i = 0; i < 30; i++) {
                if (s->found[i] != 0) {
                    count++;
                }
            }
            g_LastResultScore = Math_MinInt(count, 0xffff);
            g_NextSceneId = SCENE_RESULT;
            break;
        }
        }
        break;
    }

    SpriteGroup_FlushPanel(s->renderGroup, 0);
    SpriteGroup_FlushPanel(s->renderGroup, 1);
}
