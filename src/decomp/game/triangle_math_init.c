#include "sdk/nitro.h"
#include "game/calc.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;
typedef volatile u32 vu32;


extern const u16 data_020c6384[2];
extern u32 GXi_DmaId;
extern const char data_020c8f7c[];
extern const char data_020c8fa4[];
extern const char data_020c8fcc[];
extern const char data_020c8ff0[];
extern const char data_020c9014[];
extern const char data_020c903c[];
extern const char data_020c9064[];
extern const char data_020c9090[];
extern const char data_020c90b4[];
extern const char data_020c90d8[];
extern const char data_020c9100[];
extern const char data_020c9128[];
extern const char data_020c9150[];
extern s32 g_LastResultFrames;
extern s32 g_LastResultScore;
extern s32 g_LastResultCount;

extern void TriangleMath_GenerateProblems(TriangleMathWork *w, s32 type, s32 start, s32 end);
extern void Rng_Init(u32 seed);
extern void TriangleMath_SetupAnswerInput(TriangleMathWork *w, s32 answer);
extern void FileLoader_LoadWithCallback(const char *input, void *callback, u32 offset, void *argument, u32 count);
extern const char *Locale_FormatAssetPath(const char *format, s32 arg);
extern void *AppHeap_AllocArray(u32 sz);
extern void Gfx_LoadSubBg0Scr(const void *src, u32 off, u32 size);
extern void AppHeap_FreeArray(void *p);
extern void Gfx_SetSubBg1Offset(s32 x, s32 y);
extern void HwrMgr_ResetAll(void *hwr);
extern void Gfx_LoadSubBg1Scr(const void *src, u32 off, u32 size);
extern void Gfx_ResetDisplayMode(s32 arg);
extern void Fade_SetBlank(s32 arg);
extern s32 Math_MinInt(s32 value, s32 ceiling);

void TriangleMath_ResetSession(TriangleMathWork *w);
void TriangleMath_LoadGraphics(TriangleMathWork *w);

void TriangleMath_InitScene(TriangleMathWork *w) {
    Gfx_ResetDisplayMode(3);
    Fade_SetBlank(0);
    REG_DISPCNT &= 0xffcfffefu;
    REG_DISPCNT_SUB &= 0xffcfffefu;
    TriangleMath_LoadGraphics(w);
    TriangleMath_ResetSession(w);
    SpriteGroup_SelectSprite(w->renderGroup, 0, 0, 0);
    w->renderX = 0x180000;
    w->renderY = 0;
    SpriteGroup_SubmitSprite(w->renderGroup);
    SpriteGroup_FlushPanel(w->renderGroup, 0);
    g_LastResultFrames = Math_MinInt(0, 0x8c9f);
    g_LastResultScore = Math_MinInt(0, 0xffff);
    g_LastResultCount = Math_MinInt(10, 0xffff);
}

void TriangleMath_LoadGraphics(TriangleMathWork *w) {
    u16 pal[2];
    u16 *buf;
    s32 y, x;

    pal[0] = data_020c6384[0];
    pal[1] = data_020c6384[1];

    FileLoader_LoadWithCallback(data_020c8f7c, (void *)GX_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020c8fa4, -1), (void *)GX_LoadOBJ, 0, (void *)0x6000, 0);
    SpriteGroup_Init(w->renderGroup);
    SpriteGroup_LoadSlot(w->renderGroup, 0, 0, data_020c8fcc, data_020c8ff0);
    FileLoader_LoadWithCallback(data_020c9014, (void *)GX_LoadOBJPltt, 0, 0, 0);
    GX_LoadBGPltt(pal, 0, 2);

    FileLoader_LoadWithCallback(data_020c903c, (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020c9064, -1), (void *)GXS_LoadOBJ, 0, (void *)0x1c00, 0);
    SpriteGroup_LoadSlot(w->renderGroup, 1, 1, data_020c9090, data_020c90b4);
    FileLoader_LoadWithCallback(data_020c90d8, (void *)GXS_LoadOBJPltt, 0, 0, 0);

    MI_DmaFill32(GXi_DmaId, G2S_GetBG0CharPtr(), 0, 0x8000);
    buf = (u16 *)AppHeap_AllocArray(0x800);
    for (y = 0; y < 32; y++) {
        for (x = 0; x < 32; x++) {
            buf[y * 32 + x] = (u16)(y * 32 + x);
        }
    }
    DC_FlushRange(buf, 0x800);
    Gfx_LoadSubBg0Scr(buf, 0, 0x800);
    AppHeap_FreeArray(buf);

    Gfx_SetSubBg1Offset(0, 0);
    FileLoader_LoadWithCallback(data_020c9100, (void *)GXS_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020c9128, (void *)Gfx_LoadSubBg1Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020c9150, (void *)GXS_LoadBGPltt, 0, 0, 0);
    GXS_LoadBGPltt(pal, 0, 4);

    TouchBtnMgr_Reset(w->btnMgr);
    TouchBtnMgr_AddButton(w->btnMgr, 0, 0, 0, 0, 0x30, 0xc0);
    Canvas_Init(w->canvas, 4, 1, 0);
    Canvas_AddDrawRect(w->canvas, 0x36, 6, 0xc1, 0xb1);
    TouchBtnMgr_AttachCanvas(w->btnMgr, w->canvas);
    HwrMgr_ResetAll(w->hwrMgr);

    REG_DISPCNT = (REG_DISPCNT & ~0x1f00u) | 0x1000u;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00u) | 0x1100u;
}

void TriangleMath_ResetSession(TriangleMathWork *w) {
    u32 time[3];

    w->state = 0;
    w->substate = 0;
    w->frame = 0;
    w->curQuestion = 0;
    w->correctCount = 0;
    w->waitTimer = 0;
    w->drawCnt = 0;
    w->field_14 = -1;
    w->curA = 0xff;
    w->curB = 0xff;

    RTC_GetTime(time);
    Rng_Init(time[2] + (time[0] + time[1]));

    if (w->difficulty == 0) {
        TriangleMath_GenerateProblems(w, 0, 0, 8);
        TriangleMath_GenerateProblems(w, 4, 8, 10);
    } else {
        TriangleMath_GenerateProblems(w, 2, 0, 8);
        TriangleMath_GenerateProblems(w, 5, 8, 10);
    }

    TriangleMath_SetupAnswerInput(w, w->ans[w->curQuestion]);
}
