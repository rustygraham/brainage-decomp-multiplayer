#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "game/minigame_scenes.h"
#include "game/ui_framework.h"
#include "game/engine.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;
typedef volatile u16 vu16;
typedef volatile u32 vu32;


extern const char data_020cf7d4[];
extern const char data_020cf7fc[];
extern const char data_020cf824[];
extern const char data_020cf84c[];
extern const char data_020cf874[];
extern const char data_020cf89c[];
extern const char data_020cf8c4[];
extern const char data_020cf8e0[];
extern const char data_020cf8fc[];
extern const char data_020cf91c[];
extern const char data_020cf93c[];
extern const char data_020cf958[];
extern const char data_020cf974[];
extern const char data_020cf990[];

extern void MicRec_SetMode(void *s, s32 mode);
extern s32 MicRec_Start(void *r, s32 target);

extern void Gfx_LoadMainBg0Scr(const void *src, u32 off, u32 size);

void Stroop_InitScene(StroopScene *s, s32 mode, s32 unused) {
    (void)unused;
    s32 i;

    s->mode = mode;
    if (g_LastGameSceneId == SCENE_STROOP_20) {
        s->totalQuestions = 20;
    } else {
        s->totalQuestions = 50;
    }

    Fade_SetBlank(0);

    for (i = 0; i < 5; i++) {
        s->questions[i].color = -1;
    }

    s->curPos = -1;
    s->feedback = 0;
    s->curIdx = 0;
    s->solvedCount = 0;
    s->missTotal = 0;
    s->missStreak = 0;
    s->milestone = 0;
    s->milestonePos = -1;
    s->scroll = 0;

    REG_DISPCNT &= ~0x1f00u;
    REG_DISPCNT_SUB &= ~0x1f00u;
    Gfx_ResetDisplayMode(3);
    REG_POWCNT1 |= 0x8000;
    REG_DISPCNT &= 0xffcfffefu;
    REG_DISPCNT_SUB &= 0xffcfffefu;

    FileLoader_LoadWithCallback(data_020cf7d4, (void *)GX_LoadBG0Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cf7fc, (void *)Gfx_LoadMainBg0Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cf824, (void *)GX_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cf84c, (void *)GXS_LoadBG0Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cf874, (void *)Gfx_LoadSubBg0Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cf89c, (void *)GXS_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cf8c4, (void *)GX_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020cf8e0, (void *)GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cf8fc, -1), (void *)GX_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cf91c, -1), (void *)GXS_LoadOBJ, 0, 0, 0);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 0, 0, data_020cf93c, data_020cf958);
    SpriteGroup_LoadSlot(s, 1, 0, data_020cf974, data_020cf990);

    HW_BG_PLTT_VU16[0] = 0x7fff;
    HW_DB_BG_PLTT_VU16[0] = 0x7fff;
    REG_DISPCNT = (REG_DISPCNT & ~0x1f00u) | 0x1100u;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00u) | 0x1100u;

    MicRec_SetMode(s->micRec, 0);
    MicRec_Start(s->micRec, -1);
    TouchBtnMgr_Reset(s->btnMgr);
    TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0xe0, 8, 0x20, 0x40);

    s->state = 0;
    s->substate = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->cancelFlag = -1;
    s->field_6b0 = 0;
    s->okPos = -1;
    s->timer = 0;
}