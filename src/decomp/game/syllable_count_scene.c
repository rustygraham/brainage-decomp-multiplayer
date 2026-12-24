#include "game/engine.h"
#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "game/recognition.h"
#include "game/ui_framework.h"
#include "game/text_engine.h"
#include "game/word_memory.h"
#include "game/save_system.h"
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef volatile u32 vu32;

extern void SyllableCount_SetupPhrase(SyllableCountGame *s);
extern void SyllableCount_DrawSprite(SyllableCountGame *s, s32 panel, s32 x, s32 y, s32 idx, s32 a5, u8 anim);
extern void HwrMgr_ResetAll(HwrMgr *m);
extern s32 HwrMgr_AddSlot(HwrMgr *m, s32 kind, s32 x, s32 y, s32 w, s32 h, s32 topY, s32 botY);
extern s32 Canvas_AddTouchButton(void *context, s32 x, s32 y, s32 width, s32 height);

extern TouchState g_TouchState;
extern u8 data_020cca9c[];
extern u8 data_020ccab8[];
extern u8 data_020ccad4[];
extern u8 data_020ccaf0[];
extern u8 data_020ccb0c[];
extern u8 data_020ccb28[];
extern u8 data_020ccb44[];
extern u8 data_020ccb6c[];
extern u8 data_020ccb98[];
extern u8 data_020ccbc0[];
extern u8 data_020ccbe8[];
extern u8 data_020ccc10[];
extern u16 data_020cca98;

static inline void set_rg_pos(SpriteGroup *rg, s32 x, s32 y) {
    rg->renderX = x << 12;
    rg->renderY = y << 12;
}

static inline u8 get_btn_trig(CanvasState *c, s32 id) {
    if (id >= 0) {
        return c->btnTrig[id];
    }
    return 0;
}

static inline u8 get_btn_hold(CanvasState *c, s32 id) {
    if (id >= 0) {
        return c->btnHeld[id];
    }
    return 0;
}

static inline s32 is_fade_done(void) {
    return (g_FadeMode == 0);
}

static inline u16 get_pad_trig(u16 mask) {
    return (u16)(g_PadTriggered & mask);
}

void SyllableCount_InitScene(SyllableCountGame *s) {
    s32 picks[10];
    u16 *buf;
    u16 idx;
    s32 lineIdx;
    s8 *p;
    s8 *lineStart;
    s32 i;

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
    for (idx = 0; idx < 0x300; idx++) {
        buf[idx] = idx;
    }
    DC_FlushRange(buf, 0x600);
    Gfx_LoadSubBg0Scr(buf, 0, 0x600);
    AppHeap_FreeArray(buf);

    FileLoader_LoadWithCallback(data_020cca9c, GX_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ccab8, GX_LoadOBJ, 0, 0x7000, 0);
    FileLoader_LoadWithCallback(data_020ccad4, GX_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ccaf0, GX_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ccb0c, GX_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ccb28, Gfx_LoadMainBg1Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ccb44, GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ccb6c, -1), GXS_LoadOBJ, 0, 0x1c00, 0);
    FileLoader_LoadWithCallback(data_020ccb98, GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ccbc0, GXS_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ccbe8, GXS_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ccc10, Gfx_LoadSubBg1Scr, 0, 0, 0);

    GX_LoadBGPltt(&data_020cca98, 0, 2);
    GXS_LoadBGPltt(&data_020cca98, 0, 2);
    TextMgr_LoadPalette(1, 0xf, 0, 8, 1);

    SpriteGroup_SelectSprite(s->renderGroup, 0, 0, 2);
    set_rg_pos(s->renderGroup, 0x180, 0);
    SpriteGroup_SubmitSprite(s->renderGroup);
    SpriteGroup_FlushPanel(s->renderGroup, 0);

    SpriteGroup_SelectSprite(s->renderGroup, 1, 1, 0);
    set_rg_pos(s->renderGroup, 0x180, 0);
    SpriteGroup_SubmitSprite(s->renderGroup);
    SpriteGroup_FlushPanel(s->renderGroup, 1);

    lineIdx = 0;
    s->state = 0;
    s->probIdx = 0;
    s->correctCount = 0;
    s->frameCount = 0;
    s->clearBtnState = 0;

    for (i = 0; i < 10; i++) {
        picks[i] = i * 17 + (SaveSystem_DateToDayNumber(0) % 17);
    }

    p = s->textBuf + 3;
    lineStart = p;
    while (lineIdx < 0xaa) {
        if (*p == 0xd) {
            s32 j;
            for (j = 0; j < 10; j++) {
                if (lineIdx == picks[j]) {
                    s->lines[j] = lineStart;
                    *p = 0;
                }
            }
            p++;
            lineIdx++;
            lineStart = p + 1;
        }
        p++;
    }

    SyllableCount_SetupPhrase(s);
}

void SyllableCount_Update(SyllableCountGame *s) {
    switch (s->state) {
    case 0: {
        s32 boxId;
        s->frameCount++;
        Canvas_Update(s->canvas);
        DC_FlushRange(Canvas_GetPixelBuffer(s->canvas), 0x6000);
        GXS_LoadBG0Char(Canvas_GetPixelBuffer(s->canvas), 0, 0x6000);

        if (HwrMgr_Update(s->hwrMgr, &boxId, 1) != 0 && boxId == s->hwrSlotId) {
            s->inputVal = (u16)s->hwrMgr->slots[boxId].resultVal;
            s->timer = 0;
        }

        if (get_btn_trig(s->canvas, s->clearBtnId) != 0) {
            Canvas_Clear(s->canvas, 0);
            HwrMgr_ClearAllSlots(s->hwrMgr);
            s->inputVal = 0xfffe;
            s->clearBtnState = 1;
            Audio_PlaySeq(0x16);
        } else {
            s->clearBtnState = get_btn_hold(s->canvas, s->clearBtnId);
        }

        if (s->inputVal < 100 && s->inputVal > 3) {
            if (g_TouchState.touch != 0 || s->hwrMgr->slots[s->hwrSlotId].delayTimer > 0) {
                s->timer = 0;
            } else {
                s->timer++;
            }
            if (s->timer > 40) {
                s->state = 1;
                s->timer = 0;
                s->pad_60 = 0;
                s->syllableCount = 0;
                s->pad_68 = 0;
                TextMgr_ClearWindow(s->textMgr, 1, 1);
            }
        }
        break;
    }
    case 1: {
        if (s->syllableCount < s->answer && s->timer % 12 == 0) {
            s8 wordBuf[32];
            s32 bufIdx;
            s32 sylIdx;
            s32 wordIdx;
            s8 *p;

            s->syllableCount++;
            bufIdx = 0;
            p = s->lines[s->probIdx];
            sylIdx = 0;
            wordIdx = 0;
            while (*p != 0) {
                if (*p != ' ' || p[1] == '!' || p[1] == '?' || p[1] == ':') {
                    if (*p == '=') {
                        wordBuf[bufIdx] = '-';
                    } else {
                        wordBuf[bufIdx] = *p;
                    }
                    bufIdx++;
                    wordBuf[bufIdx] = 0;
                }
                if (*p == '-' || *p == '=' || (*p == ' ' && p[1] != '!' && p[1] != '?' && p[1] != ':')) {
                    sylIdx++;
                    if (sylIdx == s->syllableCount) {
                        break;
                    }
                }
                if (*p == ' ' && (p[1] == '!' || p[1] == '?')) {
                    TextMgr_DrawString(s->textMgr, 1, wordBuf, s->wordPos[wordIdx].x, s->wordPos[wordIdx].y, 0, 1, 1, 0x60, 0x80);
                }
                if (*p == ' ') {
                    bufIdx = 0;
                    wordIdx++;
                }
                p++;
            }
            TextMgr_DrawString(s->textMgr, 1, wordBuf, s->wordPos[wordIdx].x, s->wordPos[wordIdx].y, 0, 1, 1, 0x60, 0x80);

            if (s->syllableCount == s->answer) {
                s->timer = 0;
                if (s->inputVal == s->answer) {
                    Audio_PlaySfx(7);
                    s->correctCount++;
                } else {
                    Audio_PlaySeq(0x13);
                }
            } else {
                Audio_PlaySfx(6);
            }
        } else if (s->syllableCount == s->answer && s->timer > 60) {
            TextMgr_ClearWindow(s->textMgr, 1, 1);
            Canvas_Clear(s->canvas, 0);
            HwrMgr_ClearAllSlots(s->hwrMgr);
            s->probIdx++;
            if (s->probIdx == 10) {
                s->state = 2;
                s->waitTimer = 0;
                Audio_PlaySeq(8);
            } else {
                s->state = 0;
                SyllableCount_SetupPhrase(s);
            }
        }

        if (s->syllableCount < 10) {
            SyllableCount_DrawSprite(s, 0, 0x1a, 0x3b, s->syllableCount, 0, 0);
        } else {
            SyllableCount_DrawSprite(s, 0, 0x1a, 0x23, s->syllableCount / 10, 0, 0);
            SyllableCount_DrawSprite(s, 0, 0x1a, 0x3b, s->syllableCount % 10, 0, 0);
        }

        if (s->state == 1 && s->syllableCount == s->answer) {
            SyllableCount_DrawSprite(s, 0, 0x1a, 0x90, (s->inputVal == s->answer) ? 0xf : 0x10, 0, 1);
        }

        s->timer++;
        break;
    }
    case 2:
        s->waitTimer++;
        if (s->waitTimer >= 0x6e) {
            s->state = 3;
            if (g_FadeMode == 0) {
                g_FadeMode = 3;
                g_FadeDirection = 0;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        }
        break;
    case 3:
        switch (g_FadeMode == 0) {
        case 0:
            break;
        default:
            g_LastResultFrames = Math_MinInt(s->frameCount, 0x8c9f);
            g_LastResultScore = Math_MinInt(s->correctCount, 0xffff);
            g_LastResultCount = Math_MinInt(s->probIdx, 0xffff);
            g_NextSceneId = SCENE_RESULT;
            break;
        }
        break;
    }

    if ((u32)s->state <= 3) {
        if (s->inputVal == 0xffff) {
            SyllableCount_DrawSprite(s, 0, 0x1a, 0x91, 0xa, 0, 0);
        } else if (s->inputVal != 0xfffe) {
            if (s->inputVal < 10) {
                SyllableCount_DrawSprite(s, 0, 0x1a, 0x9b, s->inputVal, 0, 0);
            } else {
                SyllableCount_DrawSprite(s, 0, 0x1a, 0x83, (s32)s->inputVal / 10, 0, 0);
                SyllableCount_DrawSprite(s, 0, 0x1a, 0x9b, (s32)s->inputVal % 10, 0, 0);
            }
        }
        SyllableCount_DrawSprite(s, 1, 0x2d, 0x60, s->clearBtnState, 0, 0);
    }

    SpriteGroup_FlushPanel(s->renderGroup, 0);
    SpriteGroup_FlushPanel(s->renderGroup, 1);

    if (get_pad_trig(8) != 0 && s->state != 2 && s->state != 3) {
        g_PlayMode = PLAY_MODE_TRAINING;
        g_NextSceneId = SCENE_GAME_SELECT;
    }
}
