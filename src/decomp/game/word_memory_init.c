#include "sdk/nitro.h"
#include "game/recognition.h"
#include "game/ui_framework.h"
#include "game/word_memory.h"
#include "game/runtime_utils.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/save_system.h"
#include "game/text_engine.h"
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef signed long long s64;
typedef unsigned long long u64;



extern void WordMemory_DrawWordEntry(WordMemoryGame *s, s32 idx, s32 color);
extern void HwrMgr_SetCandidateWordList(HwrMgr *m, s32 idx, const u16 **list, u32 cnt);
extern void HwrMgr_ResetAll(HwrMgr *m);
extern s32 HwrMgr_AddSlot(HwrMgr *m, s32 kind, s32 x, s32 y, s32 w, s32 h, s32 topY, s32 botY);
extern s32 Canvas_AddTouchButton(void *context, s32 x, s32 y, s32 width, s32 height);
extern void Gfx_LoadMainBg2Scr(const void *src, u32 off, u32 size);


extern u32 data_020cc888;
extern u32 data_020cc8cc;
extern u32 data_020cc8e8;
extern u32 data_020cc904;
extern u32 data_020cc920;
extern u32 data_020cc93c;
extern u32 data_020cc958;
extern u32 data_020cc974;
extern u32 data_020cc990;
extern u32 data_020cc9ac;
extern u32 data_020cc9c8;

static inline void MATH_InitRand32(RngContext *ctx, s32 seed) {
    ctx->x = seed;
    ctx->mul = 0x5d588b656c078965ULL;
    ctx->add = 0x00269ec3ULL;
}

static inline u32 MATH_Rand32(RngContext *ctx, u32 max) {
    ctx->x = ctx->mul * ctx->x + ctx->add;
    if (max == 0) {
        return (u32)(ctx->x >> 32);
    } else {
        return (u32)(((ctx->x >> 32) * max) >> 32);
    }
}

void WordMemory_InitScene(WordMemoryGame *s) {
    s32 i;
    u8 order[300];
    u16 *buf;
    u16 j;
    RngContext rand;
    s8 *p;
    s32 wordIdx;
    s32 charIdx;

    if (g_FadeMode == 0) {
        g_FadeMode = g_FadeNextMode;
        g_FadeDirection = 1;
        g_FadeScreenMask = 3;
        g_FadeDuration = 0x10;
        g_FadeTimer = 0;
    }

    Gfx_ResetDisplayMode(3);

    REG_DISPCNT &= 0xffcfffef;
    REG_DISPCNT_SUB &= 0xffcfffef;
    REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1200;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1600;

    HwrMgr_ResetAll(s->hwrMgr);
    s->hwrSlotId = HwrMgr_AddSlot(s->hwrMgr, 1, 0x36, 6, 0xc1, 0xb9, 0x70, 0x96);

    Canvas_Init(s->canvas, 3, 1, 0);
    Canvas_AddDrawRect(s->canvas, 0x36, 6, 0x8a, 0xb2);
    s->clearBtnId = Canvas_AddTouchButton(s->canvas, 0, 0, 0x28, 0xc0);
    Canvas_Clear(s->canvas, 0);
    GXS_LoadBG0Char(Canvas_GetPixelBuffer(s->canvas), 0, 0x6000);

    NNS_G2dCharCanvasInitForBG(s->surface, G2_GetBG1CharPtr(), 0x20, 0x18, 4);

    buf = (u16 *)AppHeap_AllocArray(0x600);
    for (j = 0; j < 0x300; j++) {
        buf[j] = j;
    }
    DC_FlushRange(buf, 0x600);
    Gfx_LoadSubBg0Scr(buf, 0, 0x600);
    AppHeap_FreeArray(buf);

    FileLoader_LoadWithCallback(&data_020cc8cc, GX_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020cc8e8, GX_LoadBG2Char, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020cc904, GX_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020cc920, GX_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020cc93c, Gfx_LoadMainBg2Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020cc958, GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020cc974, GXS_LoadBG2Char, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020cc990, GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020cc9ac, GXS_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020cc9c8, Gfx_LoadSubBg2Scr, 0, 0, 0);

    GX_LoadBGPltt(&data_020cc888, 0, 2);
    GXS_LoadBGPltt(&data_020cc888, 0, 2);

    TextMgr_LoadPalette(1, 0xf, 1, 8, 1);
    TextMgr_LoadPalette(0, 0xf, 1, 8, 1);

    s->state = 0;
    s->timer = 0x1c20;
    s->lockTimer = 0;
    s->okAnimTimer = 0;
    s->dupMsgTimer = 0;
    s->clearBtnState = 0;

    wordIdx = 0;
    charIdx = 0;
    MATH_InitRand32(&rand, SaveSystem_DateToDayNumber(0) + 0x01317cb6);
    for (i = 0; i < 300; i++) {
        if (i < 30) {
            order[i] = i;
        } else {
            order[i] = 0xff;
        }
    }

    {
        s32 k;
        for (k = 0; k < 0x1000; k++) {
            u32 a = MATH_Rand32(&rand, 300);
            u32 b = MATH_Rand32(&rand, 300);
            u8 tmp = order[a];
            order[a] = order[b];
            order[b] = tmp;
        }
    }

    p = s->wordListBuf;
    do {
        if (*p == '\r') {
            if (order[wordIdx] != 0xff) {
                s->words[order[wordIdx]][charIdx] = 0;
            }
            wordIdx++;
            charIdx = 0;
            p++;
        } else {
            if (order[wordIdx] != 0xff) {
                s->words[order[wordIdx]][charIdx] = *p;
            }
            charIdx++;
        }
        p++;
    } while (wordIdx < 300);

    for (i = 0; i < 30; i++) {
        s->found[i] = 0;
        WordMemory_DrawWordEntry(s, i, 0);
    }

    s->foundCount = 0;
    {
        s32 w;
        for (w = 0; w < 30; w++) {
            s32 srcIdx = 0;
            s32 dstIdx = 0;
            while (s->words[w][srcIdx] != 0) {
                s8 c = s->words[w][srcIdx];
                if ((c & 0xf0) == 0xe0) {
                    s8 c1 = s->words[w][srcIdx + 1];
                    s8 c2 = s->words[w][srcIdx + 2];
                    s->utf16Words[w][dstIdx] = (c2 & 0x3f) | (((c & 0x0f) << 12) | ((c1 & 0x3f) << 6));
                    srcIdx += 2;
                } else if ((c & 0xe0) == 0xc0) {
                    s8 c1 = s->words[w][srcIdx + 1];
                    s->utf16Words[w][dstIdx] = ((c & 0x1f) << 6) | (c1 & 0x3f);
                    srcIdx += 1;
                } else {
                    s->utf16Words[w][dstIdx] = c;
                }
                srcIdx++;
                dstIdx++;
            }
        }
    }

    HwrMgr_SetCandidateWordList(s->hwrMgr, s->hwrSlotId, (const u16 **)s->utf16Words, 30);
}
