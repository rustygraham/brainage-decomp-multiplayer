#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/recognition.h"
#include "game/flash_memory.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/text_engine.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;


extern void NumberCrunch_RenderFrame(NumberCrunchScene *s);
extern s32 Math_InRange(s32 value, s32 low, s32 high);
extern void SpriteGroup_ResetAnim(void *group, s32 panel, s32 slot, s32 index);
extern s32 Math_Remap(s32 value, s32 low, s32 high, s32 output_low, s32 output_high);
extern void NumberCrunch_StartRound(NumberCrunchScene *s, s32 round_idx);
extern void *TextMgr_Create(void *m, void *a1, void *a2, s32 a3, s32 b1, s32 b2, s32 b3, s32 c1, s32 c2, const void *path);
extern void HwrMgr_ResetAll(HwrMgr *m);
extern s32 HwrMgr_AddSlot(HwrMgr *m, s32 kind, s32 x, s32 y, s32 w, s32 h, s32 topY, s32 botY);
extern void NumberCrunch_GenerateRounds(NumberCrunchScene *s);

extern TouchState g_TouchState;
extern s32 g_LastResultMistakes;
extern u32 data_020d097c;
extern u32 data_020d099c;
extern u32 data_020d09b8;
extern u32 data_020d09d4;
extern u32 data_020d09f0;
extern u32 data_020d0a18;
extern u32 data_020d0a40;
extern u32 data_020d0a68;
extern u32 data_020d0a84;
extern u32 data_020d0aa0;
extern u32 data_020d0ac8;
extern u32 data_020d0af4;
extern u32 data_020d0b38;
extern u32 data_020d0b1c;
extern u32 data_020d0b78;
extern u32 data_020d0b54;

NumberCrunchScene *NumberCrunch_Create(NumberCrunchScene *s) {
    HwrMgr *h;

    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->btnMgr);
    Canvas_Create(s->canvas);
    h = (HwrMgr *)AppHeap_AllocObj(0x238);
    if (h != 0) {
        h = HwrMgr_Create(h, 1);
    }
    s->hwrMgr = h;
    s->textMgr = 0;
    return s;
}

NumberCrunchScene *NumberCrunch_Destroy(NumberCrunchScene *s) {
    SpriteGroup_UnloadSlot(s, 0, 0);
    SpriteGroup_UnloadSlot(s, 1, 0);
    {
        void *p = s->textMgr;
        if (p != 0) {
            if (p != 0) {
                TextMgr_Destroy(p);
                AppHeap_FreeObj(p);
            }
        }
    }
    {
        HwrMgr *p = s->hwrMgr;
        if (p != 0) {
            HwrMgr_Destroy(p);
            AppHeap_FreeObj(p);
        }
    }
    Canvas_Destroy(s->canvas);
    TouchBtnMgr_Destroy(s->btnMgr);
    SpriteGroup_Destroy(s);
    return s;
}

void NumberCrunch_InitScene(NumberCrunchScene *s) {
    void *scr;

    Gfx_ResetDisplayMode(3);
    REG_DISPCNT &= 0xffcfffef;
    REG_DISPCNT_SUB &= 0xffcfffef;

    {
        void *tm = AppHeap_AllocObj(0xf8);
        if (tm != 0) {
            void *a1 = G2_GetBG0CharPtr();
            void *a2 = G2_GetBG0ScrPtr();
            tm = TextMgr_Create(tm, a1, a2, 0xf, 0, 0, 0, 2, 1, &data_020d097c);
        }
        s->textMgr = tm;
    }

    FileLoader_LoadWithCallback(&data_020d099c, (void *)GX_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d09b8, (void *)Gfx_LoadMainBg1Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d09d4, (void *)GX_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d09f0, (void *)GXS_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d0a18, (void *)Gfx_LoadSubBg1Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d0a40, (void *)GXS_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d0a68, (void *)GX_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d0a84, (void *)GX_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d0aa0, (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020d0ac8, -1), (void *)GXS_LoadOBJ, 0, 0x1c00, 0);
    FileLoader_LoadWithCallback(&data_020d0af4, (void *)GXS_LoadOBJPltt, 0, 0, 0);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 0, 0, &data_020d0b1c, &data_020d0b38);
    SpriteGroup_LoadSlot(s, 1, 0, &data_020d0b54, &data_020d0b78);

    Canvas_Init(s->canvas, 4, 1, 0);
    Canvas_AddDrawRect(s->canvas, 0x36, 6, 0xc1, 0xb1);

    scr = AppHeap_AllocArray(0x800);
    NNS_G2dMapScrToCharText(scr, 0x20, 0x20, 0, 0, 0x20, 0, 0);
    DC_FlushRange(scr, 0x800);
    Gfx_LoadSubBg0Scr(scr, 0, 0x800);
    AppHeap_FreeArray(scr);

    HwrMgr_ResetAll(s->hwrMgr);
    s->hwrSlotId = HwrMgr_AddSlot(s->hwrMgr, 0, 0x36, 6, 0xf7, 0xb7, 0x60, 0x90);

    TouchBtnMgr_Reset(s->btnMgr);
    TouchBtnMgr_AddButton(s->btnMgr, 0, 1, 0x18, 0x60, 0x18, 0x60);
    TouchBtnMgr_AttachCanvas(s->btnMgr, s->canvas);

    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->field_6c4 = -1;
    s->field_6b0 = 0;
    s->itemCount = 3;
    s->totalRounds = 0x19;
    s->roundIdx = 0;
    s->answer = 0;
    s->f9e8 = 0;
    s->f9ec = 0;
    s->roundTimer = 0;
    s->f9fc = 0;
    s->fa00 = 0;
    s->displayNum = 0xffff;
    s->f9f4 = 0;
    s->hwrErr = 0;

    NumberCrunch_GenerateRounds(s);
    NumberCrunch_StartRound(s, s->roundIdx);

    REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1300;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
}

void NumberCrunch_Update(NumberCrunchScene *s) {
    s32 touch;

    NumberCrunch_RenderFrame(s);
    touch = TouchBtnMgr_Update(s->btnMgr);

    switch (s->state) {
    case 0:
        if (s->timer == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = g_FadeNextMode;
                g_FadeDirection = 1;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            switch (g_FadeMode == 0) {
            case 0:
                break;
            default:
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                break;
            }
        }
        break;
    case 1:
        {
            s32 out_id;
            s32 done = 0;

            Canvas_Update(s->canvas);
            if (HwrMgr_Update(s->hwrMgr, &out_id, 1) != 0 && out_id == s->hwrSlotId) {
                u32 ans = (u16)s->hwrMgr->slots[out_id].resultVal;
                s->hwrErr = 0;
                s->displayNum = 0xffff;
                if (ans == (u32)s->answer) {
                    s->f9fc = 0x14;
                    s->displayNum = ans;
                } else if (ans != 0xffff) {
                    s->f9fc = -0x14;
                    if (Math_InRange(ans, 0, 0x63) != 0) {
                        s->displayNum = ans;
                    } else {
                        s->hwrErr = 1;
                    }
                } else {
                    s->hwrErr = 1;
                    Audio_PlaySeq(0x14);
                }
                if (s->hwrErr != 0) {
                    s->f9fc = 0;
                }
            }

            if (s->f9fc != 0) {
                s->f9fc = Math_Approach(s->f9fc, 0, 1);
                if (s->f9fc == 1) {
                    s->fa00 = 0x1e;
                    done = 1;
                    s->f9f4 = 1;
                    SpriteGroup_ResetAnim(s, 0, 0, 0x20);
                    Audio_PlaySeq(0x12);
                } else if (s->f9fc == -1) {
                    s->fa00 = 0x28;
                    s->f9f4 = 0;
                    done = 1;
                    SpriteGroup_ResetAnim(s, 0, 0, 0x21);
                    Audio_PlaySeq(0x13);
                }
            }

            if (done != 0) {
                if (s->f9f4 == 0) {
                    s->f9ec++;
                } else {
                    s->roundIdx++;
                    s->f9e8++;
                    s->state++;
                    s->timer = -1;
                    s->field_6bc = 0;
                    s->field_6c0 = 0;
                }
            }

            if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
                if (s->state == 1) {
                    if (touch == 0) {
                        Canvas_Clear(s->canvas, 0);
                        HwrMgr_ClearAllSlots(s->hwrMgr);
                        s->displayNum = 0xffff;
                        s->hwrErr = 0;
                        s->f9fc = 0;
                        s->fa00 = 0;
                        Audio_PlaySeq(0x16);
                    }
                    s->field_6c4 = touch;
                }
            } else if (TouchBtnMgr_IsHeld(s->btnMgr) == 0) {
                s->field_6c4 = -1;
            }

            if (g_TouchState.touch != 0) {
                s->f9fc = 0;
            }
            s->roundTimer++;
        }
        break;
    case 2:
        if (s->timer >= 0x1e) {
            if (s->roundIdx < s->totalRounds) {
                s->itemCount = Math_Remap(s->roundIdx, 0, 0x18, 3, 0xf);
                NumberCrunch_StartRound(s, s->roundIdx);
                s->displayNum = 0xffff;
                s->state = 1;
                s->timer = -1;
            } else {
                s->itemCount = 0;
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
            }
        }
        s->roundTimer++;
        break;
    case 3:
        if (s->timer == 0xa) {
            Audio_PlaySeq(8);
        } else if (s->timer >= 0x78) {
            if (g_FadeMode == 0) {
                g_FadeMode = 3;
                g_FadeDirection = 0;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 4:
        switch (g_FadeMode == 0) {
        case 0:
            break;
        default:
            g_LastResultFrames = Math_MinInt(s->roundTimer, 0x8c9f);
            g_LastResultCount = Math_MinInt(s->totalRounds, 0xffff);
            g_LastResultScore = Math_MinInt(s->f9e8, 0xffff);
            g_LastResultMistakes = Math_MinInt(s->f9ec, 0xffff);
            g_NextSceneId = SCENE_RESULT;
            break;
        }
        break;
    }

    s->fa00 = Math_Approach(s->fa00, 0, 1);
    s->timer++;
}
