#include "game/engine.h"
#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/line_connect.h"
#include "game/ui_framework.h"
#include "game/text_engine.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;
typedef long long s64;

extern const s16 FX_SinCosTable_[];
extern const u16 *data_020cfb78;
extern const char data_020cfbb4[];
extern const char data_020cfbd8[];
extern const char data_020cfbf8[];
extern const char data_020cfc18[];
extern const char data_020cfc30[];
extern const char data_020cfc48[];
extern const char data_020cfc60[];
extern const char data_020cfc78[];
extern const char data_020cfc90[];
extern const char data_020cfca8[];
extern const char data_020cfcc0[];
extern const char data_020cfcd8[];
extern const char data_020cfcf8[];
extern const char data_020cfd10[];
extern const char data_020cfd30[];
extern const char data_020cfd48[];
extern const char data_020cfd64[];
extern const char data_020cfd7c[];
extern const char data_020cfd94[];
extern const char data_020cfdb4[];
extern const char data_020cfdd4[];
extern const char data_020cfdec[];

extern u8 g_TouchTriggered;
extern TouchState g_TouchState;

extern void Canvas_SetDrawSfxEnabled(void *context, s32 setting);
extern u32 Util_SwapU16(u32 value);
extern int Math_Remap(int value, int low, int high, int output_low, int output_high);
extern int Math_WrapInt(int value, int low, int high);
extern int Math_AbsInt(int value);
extern void TouchBtnMgr_SetSize(void *m, s32 id, s32 w, s32 h);
extern s32 TouchBtnMgr_IsJustEntered(void *m);
extern void TextMgr_DrawChar(void *m, s32 is_main, s32 a2, s32 a3, s32 a4, s32 is_bg);
extern void TextMgr_InitObjWindow(void *m, s32 is_main, void *a2, s32 a3, s32 a4, s32 a5, s32 a6);
extern void TextMgr_ReplaceFont(void *m, const char *path);
extern void *TextMgr_Create(void *m, void *a1, void *a2, s32 a3, void *b1, void *b2, s32 b3, s32 c1, s32 c2, const char *path);

extern void LineConnect_SetupStage(LineConnectGame *s);
extern void LineConnect_RenderFrame(LineConnectGame *s);

static inline s32 fx_mul(s32 a, s32 b) {
    return (s32)(((s64)a * b + 0x800) >> 12);
}

static inline void *get_sub_obj_char_ptr(void) {
    return HW_DB_OBJ_VRAM;
}

static inline void set_pos6c(LineConnectGame *s, s32 x, s32 y) {
    s->renderX = x;
    s->renderY = y;
}

static inline void set_char_name6c(LineConnectGame *s, s32 idx) {
    s->f_274 = idx + s->f_278;
}

void LineConnect_InitScene(LineConnectGame *s) {
    void *tm;
    Gfx_ResetDisplayMode(3);
    REG_DISPCNT &= 0xffcfffef;
    REG_DISPCNT_SUB &= 0xffcfffef;
    tm = AppHeap_AllocObj(0xf8);
    if (tm != 0) {
        void *a1 = G2_GetBG0CharPtr();
        void *a2 = G2_GetBG0ScrPtr();
        void *b1 = G2S_GetBG0CharPtr();
        void *b2 = G2S_GetBG0ScrPtr();
        tm = TextMgr_Create(tm, a1, a2, 0xf, b1, b2, 0, 2, 1, data_020cfbf8);
    }
    s->textMgr = tm;
    FileLoader_LoadWithCallback(data_020cfc18, GX_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cfc30, GX_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cfc48, Gfx_LoadMainBg1Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cfc60, GXS_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cfc78, GXS_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cfc90, Gfx_LoadSubBg1Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cfca8, GX_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cfcc0, GX_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cfcd8, GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cfcf8, GXS_LoadOBJ, 0, 0x1000, 0);
    FileLoader_LoadWithCallback(data_020cfd10, GXS_LoadOBJPltt, 0, 0x1e0, 0x20);
    FileLoader_LoadWithCallback(data_020cfd30, GXS_LoadOBJPltt, 0, 0, 0x60);
    FileLoader_LoadWithCallback(data_020cfd48, GXS_LoadOBJPltt, 0, 0x1c0, 0x20);
    TextMgr_InitObjWindow(s->textMgr, 0, (u8 *)get_sub_obj_char_ptr() + 0x2000, 0x20, 0x18, 0, 0);
    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 0, 0, data_020cfd64, data_020cfd7c);
    SpriteGroup_LoadSlot(s, 1, 0, data_020cfd94, data_020cfdb4);
    SpriteGroup_LoadSlot(s, 1, 1, data_020cfdd4, data_020cfdec);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x80);
    LineConnect_SetupStage(s);
}

void LineConnect_SetupStage(LineConnectGame *s) {
    int x, y;
    int i;
    void *buf;

    s->count = Math_MinInt(0x1a, 0x1e);
    s->anim = 0;
    TouchBtnMgr_Reset(s->btnMgr);
    TextMgr_ClearWindow(s->textMgr, 1, 1);
    TextMgr_ClearWindow(s->textMgr, 0, 1);
    TextMgr_ClearWindow(s->textMgr, 0, 0);
    TextMgr_DrawMessageById(s->textMgr, 1, 0x23, 0xe0, 8, 0, 1, 1, 0x60, 0x80);
    TextMgr_ReplaceFont(s->textMgr, data_020cfbb4);

    for (i = 0; i < s->count; i++) {
        int overlap;
        do {
            int j;
            overlap = 0;
            x = Rng_Next(0xdc) + 0x12;
            y = Rng_Next(0x9c) + 0x12;
            if (i > 0) {
                for (j = 0; j < i; j++) {
                    if (Math_AbsInt(s->nodes[j].x - x) < 0x1b &&
                        Math_AbsInt(s->nodes[j].y - y) < 0x1b) {
                        overlap = 1;
                        break;
                    }
                }
            }
        } while (overlap != 0);

        s->nodes[i].x = x;
        s->nodes[i].y = y;
        TouchBtnMgr_AddButton(s->btnMgr, i, 2, x, y, 8, 8);

        switch (s->stage) {
        case 0:
            TextMgr_DrawChar(s->textMgr, 0, Util_SwapU16(*(const u16 *)((const u8 *)data_020cfb78 + i * 2)), (i % 8) * 32 + 4, (i / 8) * 32 + 6, 0);
            break;
        case 1:
            if ((i & 1) == 0) {
                TextMgr_DrawChar(s->textMgr, 0, (u16)((i / 2) + 'A'), (i % 8) * 32 + 5, (i / 8) * 32 + 6, 0);
            } else {
                int num = i / 2 + 1;
                int tens = num / 10;
                int ones = num % 10;
                u16 c1 = (u16)(tens + '0');
                u16 c2;
                if (c1 != '0') {
                    TextMgr_DrawChar(s->textMgr, 0, c1, (i % 8) * 32 + 5, (i / 8) * 32, 0);
                }
                c2 = (u16)(ones + '0');
                TextMgr_DrawChar(s->textMgr, 0, c2, (i % 8) * 32 + 5, (tens == 0) ? ((i / 8) * 32 + 6) : ((i / 8) * 32 + 10), 0);
            }
            break;
        }
    }

    TouchBtnMgr_SetSize(s->btnMgr, 0, 0x12, 0x12);
    TextMgr_DrawChar(s->textMgr, 1, 'A', 0xb2, 0x16, 1);
    TextMgr_DrawChar(s->textMgr, 1, '1', 0xb2, 0x42, 1);
    TextMgr_DrawChar(s->textMgr, 1, 'B', 0xb1, 0x6e, 1);
    TextMgr_DrawChar(s->textMgr, 1, '2', 0xb2, 0x9a, 1);
    TextMgr_DrawChar(s->textMgr, 1, 'M', 0x98, 0x6e, 1);
    TextMgr_DrawChar(s->textMgr, 1, '1', 0x98, 0x94, 1);
    TextMgr_DrawChar(s->textMgr, 1, '3', 0x98, 0x9d, 1);
    Canvas_Init(s->canvas, 2, 0xa, 0);
    Canvas_AddDrawRect(s->canvas, 0, 0, 0x100, 0xc0);
    s->curIdx = 0;
    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->field_6c4 = -1;
    s->field_6b0 = 0;
    s->touchX = -1;
    s->touchY = -1;
    s->drawing = 1;
    buf = AppHeap_AllocArray(0x800);
    NNS_G2dMapScrToCharText(buf, 0x20, 0x20, 0, 0, 0x20, 0, 0xf);
    DC_FlushRange(buf, 0x800);
    Gfx_LoadSubBg0Scr(buf, 0, 0x800);
    FileLoader_LoadWithCallback(data_020cfbd8, GXS_LoadBGPltt, 0, 0x1e0, 0);
    AppHeap_FreeArray(buf);
    REG_DISPCNT = (REG_DISPCNT & ~0x1f00u) | 0x1300u;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00u) | 0x1300u;
}

void LineConnect_Update(LineConnectGame *s) {
    int btn = TouchBtnMgr_Update(s->btnMgr);
    int i;
    LineConnect_RenderFrame(s);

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
            default:
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                break;
            case 0:
                break;
            }
        }
        break;
    case 1:
        if (g_TouchTriggered == 0) {
            break;
        }
        s->state++;
        s->timer = -1;
        s->field_6bc = 0;
        s->field_6c0 = 0;
        /* fallthrough */
    case 2:
        if (g_TouchState.touch != 0 && s->drawing != 0) {
            Canvas_Update(s->canvas);
        }
        if (g_TouchState.touch != 0) {
            if (s->drawing != 0) {
                if (TouchBtnMgr_IsJustEntered(s->btnMgr) != 0) {
                    if (btn == s->curIdx) {
                        s->curIdx++;
                        if (s->curIdx == s->count) {
                            s->time = s->timer;
                            s->state++;
                            s->timer = -1;
                            s->field_6bc = 0;
                            s->field_6c0 = 0;
                            Canvas_SetDrawSfxEnabled(s->canvas, 0);
                            Audio_PlaySfx(0x29);
                        } else {
                            Audio_PlaySeq(0x12);
                        }
                        s->anim = 0x78;
                    } else if (btn != Math_MaxInt(s->curIdx - 1, 0)) {
                        s->anim = -0x78;
                        Audio_PlaySeq(0x13);
#ifdef AVOID_UB
                        if (g_TouchState.x != 0xffff && g_TouchState.y != 0xffff) {
#else
                        if (g_TouchState.x != -1 && g_TouchState.y != -1) {
#endif
                            s->drawing = 0;
                            TouchBtnMgr_AddButton(s->btnMgr, 500, 2, g_TouchState.x, g_TouchState.y, 0xc, 0xc);
                            Canvas_SetDrawSfxEnabled(s->canvas, 0);
                        }
                    }
                }
                s->touchX = g_TouchState.x;
                s->touchY = g_TouchState.y;
            } else {
                if (TouchBtnMgr_IsJustEntered(s->btnMgr) != 0 && btn == 500) {
                    TouchBtnMgr_RemoveButton(s->btnMgr, 500);
                    s->drawing = 1;
                    Canvas_SetDrawSfxEnabled(s->canvas, 1);
                }
            }
        } else {
            if (s->touchX != -1 && s->touchY != -1) {
                s->drawing = 0;
                TouchBtnMgr_AddButton(s->btnMgr, 500, 2, s->touchX, s->touchY, 0xc, 0xc);
                Canvas_SetDrawSfxEnabled(s->canvas, 0);
            }
        }
        break;
    case 3:
        Canvas_Clear(s->canvas, 0);
        s->state++;
        s->timer = -1;
        s->field_6bc = 0;
        s->field_6c0 = 0;
        break;
    case 4:
        if (s->stage == 0) {
            if (s->timer >= 0x3c) {
                s->stage = 1;
                s->stage1Time = s->time;
                LineConnect_SetupStage(s);
                s->state = 1;
                s->timer = -1;
            }
        } else {
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 5:
        if (s->timer == 0x46) {
            Audio_PlaySeq(8);
        } else if (s->timer >= 0xb4) {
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
    case 6:
        switch (g_FadeMode == 0) {
        default:
            g_LastResultFrames = Math_MinInt(s->time, 35999);
            if (g_PlayMode == PLAY_MODE_FIRST_CHECK) {
                g_NextSceneId = SCENE_SIGNATURE_ENTRY;
            } else {
                g_NextSceneId = SCENE_RESULT;
            }
            break;
        case 0:
            break;
        }
        break;
    }

    for (i = 0; i < s->count; i++) {
        TouchBtnMgr_SetSize(s->btnMgr, i, 8, 8);
    }
    TouchBtnMgr_SetSize(s->btnMgr, s->curIdx, 0x12, 0x12);
    s->anim = Math_Approach(s->anim, 0, 1);
    s->timer++;
}

void LineConnect_RenderFrame(LineConnectGame *s) {
    s32 scale;
    int i;

    GXS_LoadBG0Char(Canvas_GetPixelBuffer(s->canvas), 0, 0x6000);
    if (s->touchX != -1 && s->touchY != -1) {
        SpriteGroup_SelectSprite(s, 1, 0, 0);
        set_pos6c(s, s->touchX << 12, s->touchY << 12);
        s->f_27c = 0xf;
        SpriteGroup_SubmitSprite(s);
    }

    for (i = 0; i < s->count; i++) {
        if (s->anim > 0 && i == Math_MaxInt(s->curIdx - 1, 0)) {
            s32 amp = Math_Remap(s->anim << 12, 0x78000, 0, 0x555, 0);
            s32 ang = Math_WrapInt((0x78 - s->anim) << 12, 0, 0xffff);
            scale = fx_mul(amp, FX_SinCosTable_[(ang >> 4) * 2]) + 0x1000;
            if (scale == 0x1000) {
                scale += 0x10;
            }
        } else {
            scale = 0x1000;
        }
        SpriteGroup_SelectSprite(s, 1, 1, 0);
        set_pos6c(s, s->nodes[i].x << 12, s->nodes[i].y << 12);
        set_char_name6c(s, ((i / 8) * 0x1000 + (i % 8) * 0x80) / 32 + 0x80);
        s->f_27c = 0xe;
        if (scale != 0x1000) {
            s->f_270 = 1;
        }
        s->scaleX = scale;
        s->scaleY = scale;
        SpriteGroup_SubmitSprite(s);

        SpriteGroup_SelectSprite(s, 1, 1, 0);
        set_pos6c(s, s->nodes[i].x << 12, s->nodes[i].y << 12);
        if (scale != 0x1000) {
            s->f_270 = 1;
        }
        s->scaleX = scale;
        s->scaleY = scale;
        SpriteGroup_SubmitSprite(s);
    }

    if (s->anim != 0) {
        SpriteGroup_SelectSprite(s, 0, 0, (s->anim > 0) ? 1 : 2);
        s->renderX = 0x80000;
        s->renderY = 0x60000;
        SpriteGroup_SubmitSprite(s);
    }

    SpriteGroup_SelectSprite(s, 0, 0, 0);
    {
        int k;
        for (k = 0; k < 4; k++) {
            set_pos6c(s, 0xbc000, (0x20 + k * 0x2c) << 12);
            SpriteGroup_SubmitSprite(s);
        }
    }
    {
        int k;
        for (k = 0; k < 2; k++) {
            set_pos6c(s, 0xa3000, (0x20 + (k + 2) * 0x2c) << 12);
            SpriteGroup_SubmitSprite(s);
        }
    }

    SpriteGroup_SelectSprite(s, 0, 0, 3);
    {
        int k, j;
        for (k = 0; k < 2; k++) {
            for (j = 0; j < 3; j++) {
                set_pos6c(s, (0xbb - k * 0x19) << 12, (0x36 + j * 0x2c) << 12);
                SpriteGroup_SubmitSprite(s);
            }
        }
    }

    SpriteGroup_SelectSprite(s, 0, 0, 4);
    s->renderX = 0xa2000;
    s->renderY = 0x4c000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_FlushPanel(s, 0);
    SpriteGroup_FlushPanel(s, 1);
}
