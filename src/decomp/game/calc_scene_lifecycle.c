#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "game/calc.h"
#include "game/ui_framework.h"
#include "game/engine.h"
#include "game/recognition.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u16 a;
    u16 b;
} Pal2;

typedef struct {
    u8 pad_00[0x10];
    s32 field_10;
} Mgr428;


extern Pal2 data_020c62a0;
extern const char data_020c8c14[];
extern const char data_020c8c3c[];
extern const char data_020c8c64[];
extern const char data_020c8c88[];
extern const char data_020c8cac[];
extern const char data_020c8cd4[];
extern const char data_020c8cfc[];
extern const char data_020c8d28[];
extern const char data_020c8d4c[];
extern const char data_020c8d70[];
extern const char data_020c8d98[];
extern const char data_020c8dc0[];
extern const char data_020c8de8[];
extern const char data_020c8e10[];

extern s32 g_AppMode;
extern Mgr428 *g_WhCommCtx;

extern void Calc_ResetSession(CalcWork *w);
extern void Calc_SetupVoiceInput(CalcWork *w);
extern void Calc_SetupHandwritingInput(CalcWork *w);
extern void Gfx_SetSubBg0Offset(s32 x, s32 y);
extern void *MicRec_Destroy(void *s);
extern void *MicRec_Create(void *s, s32 disabled);
extern void Audio_StopStream(void);

CalcWork *Calc_Create(CalcWork *w, s32 a1, s32 a2, s32 a3, s32 a4) {
    SpriteGroup_Construct(w->renderGroup);
    TouchBtnMgr_Construct(w->btnMgr);
    w->mode = a1;
    w->isVoiceMode = a4;
    w->field_08 = a2;
    w->field_08 = 0;
    w->field_0c = a3;
    if (a4 != 0) {
        void *p = AppHeap_AllocObj(0x44);
        if (p != 0) {
            p = MicRec_Create(p, 0);
        }
        w->micRec = p;
    } else {
        void *p = AppHeap_AllocObj(0x101b4);
        if (p != 0) {
            p = Canvas_Create(p);
        }
        w->canvas = p;
        p = AppHeap_AllocObj(0x238);
        if (p != 0) {
            p = HwrMgr_Create(p, 1);
        }
        w->hwrMgr = p;
    }
    return w;
}

CalcWork *Calc_Destroy(CalcWork *w) {
    SpriteGroup_UnloadSlot(w->renderGroup, 0, 0);
    SpriteGroup_UnloadSlot(w->renderGroup, 1, 1);
    if (w->field_0c != 0) {
        Audio_StopStream();
    }
    if (w->isVoiceMode != 0) {
        if (w->micRec != 0) {
            void *p = w->micRec;
            MicRec_Destroy(p);
            AppHeap_FreeObj(p);
        }
    } else {
        if (w->canvas != 0) {
            void *p = w->canvas;
            Canvas_Destroy(p);
            AppHeap_FreeObj(p);
        }
        if (w->hwrMgr != 0) {
            void *p = w->hwrMgr;
            HwrMgr_Destroy(p);
            AppHeap_FreeObj(p);
        }
    }
    TouchBtnMgr_Destroy(w->btnMgr);
    SpriteGroup_Destroy(w->renderGroup);
    return w;
}

void Calc_InitScene(CalcWork *w) {
    Pal2 pal;
    u16 *scr;
    s32 i, j;

    Gfx_ResetDisplayMode(3);
    Fade_SetBlank(0);
    REG_DISPCNT &= 0xffcfffefu;
    REG_DISPCNT_SUB &= 0xffcfffefu;

    pal = data_020c62a0;
    FileLoader_LoadWithCallback(data_020c8c14, GX_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020c8c3c, -1), GX_LoadOBJ, 0, 0x6000, 0);
    SpriteGroup_Init(w->renderGroup);
    SpriteGroup_LoadSlot(w->renderGroup, 0, 0, data_020c8c64, data_020c8c88);
    FileLoader_LoadWithCallback(data_020c8cac, GX_LoadOBJPltt, 0, 0, 0);
    GX_LoadBGPltt(&pal, 0, 2);
    FileLoader_LoadWithCallback(data_020c8cd4, GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020c8cfc, -1), GXS_LoadOBJ, 0, 0x1c00, 0);
    SpriteGroup_LoadSlot(w->renderGroup, 1, 1, data_020c8d28, data_020c8d4c);
    FileLoader_LoadWithCallback(data_020c8d70, GXS_LoadOBJPltt, 0, 0, 0);

    MI_DmaFill32(GXi_DmaId, G2S_GetBG0CharPtr(), 0, 0x6000);

    scr = (u16 *)AppHeap_AllocArray(0x800);
    for (i = 0; i < 0x20; i++) {
        for (j = 0; j < 0x20; j++) {
            scr[i * 0x20 + j] = (u16)(i * 0x20 + j);
        }
    }
    DC_FlushRange(scr, 0x800);
    Gfx_LoadSubBg0Scr(scr, 0, 0x800);
    AppHeap_FreeArray(scr);

    Gfx_SetSubBg0Offset(0, 0);
    Gfx_SetSubBg1Offset(0, 0);
    FileLoader_LoadWithCallback(data_020c8d98, GXS_LoadBG1Char, 0, 0, 0);
    if (w->isVoiceMode == 0) {
        FileLoader_LoadWithCallback(data_020c8dc0, Gfx_LoadSubBg1Scr, 0, 0, 0);
    } else {
        FileLoader_LoadWithCallback(data_020c8de8, Gfx_LoadSubBg1Scr, 0, 0, 0);
    }
    FileLoader_LoadWithCallback(data_020c8e10, GXS_LoadBGPltt, 0, 0, 0);
    GXS_LoadBGPltt(&pal, 0, 4);

    SpriteGroup_SelectSprite(w->renderGroup, 0, 0, 0);
    w->renderX = 0x180000;
    w->renderY = 0;
    SpriteGroup_SubmitSprite(w->renderGroup);
    SpriteGroup_FlushPanel(w->renderGroup, 0);

    SpriteGroup_SelectSprite(w->renderGroup, 1, 1, 0);
    w->renderX = 0x180000;
    w->renderY = 0;
    SpriteGroup_SubmitSprite(w->renderGroup);
    SpriteGroup_FlushPanel(w->renderGroup, 1);

    if (w->isVoiceMode != 0) {
        Calc_SetupVoiceInput(w);
    } else {
        Calc_SetupHandwritingInput(w);
    }

    if (g_AppMode == APP_MODE_WIRELESS) {
        g_WhCommCtx->field_10 = 8;
        for (i = 0; i < 0x10; i++) {
            w->whScores[i] = -1;
        }
        w->whCount = 0;
    }

    Calc_ResetSession(w);
    g_LastResultFrames = Math_MinInt(0, 0x8c9f);
    g_LastResultScore = Math_MinInt(0, 0xffff);
    g_LastResultCount = Math_MinInt(w->totalQuestions, 0xffff);
}
