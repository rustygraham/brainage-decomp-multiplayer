#include "sdk/nitro.h"
#include "game/ui_framework.h"
#include "game/engine.h"
#include "game/text_engine.h"
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef volatile u32 vu32;

typedef struct {
    u8 pad000[0x290];
    u8 btnMgr[0x420];
    s32 unk6b0;
    s32 state;
    s32 subTimer;
    s32 unk6bc;
    s32 unk6c0;
    s32 selBtn;
    s32 unk6c8;
    void *textMgr;
    s32 unk6d0;
    s32 unk6d4;
} Scene6b;

extern void *TextMgr_Create(void *m, void *a1, void *a2, s32 a3, s32 b1, s32 b2, s32 b3, s32 c1, s32 c2, const void *path);
extern s32 Locale_GetLanguage(s32 a0);

extern u32 data_020cfa78;
extern u32 data_020cfa98;
extern u32 data_020cfab8;
extern u32 data_020cfad8;
extern u32 data_020cfaf8;
extern u32 data_020cfb18;
extern u32 data_020cfb58;
extern u32 data_020cfb38;

void Counting_InitScene(Scene6b *s) {
    void *textMgr;

    REG_DISPCNT = REG_DISPCNT & ~0x1f00;
    REG_DISPCNT_SUB = REG_DISPCNT_SUB & ~0x1f00;
    Gfx_ResetDisplayMode(3);
    REG_DISPCNT = REG_DISPCNT & 0xffcfffef;
    REG_DISPCNT_SUB = REG_DISPCNT_SUB & 0xffcfffef;

    textMgr = AppHeap_AllocObj(0xf8);
    if (textMgr != 0) {
        textMgr = TextMgr_Create(textMgr, G2_GetBG0CharPtr(), G2_GetBG0ScrPtr(), 1, 0, 0, 0, 2, 1, &data_020cfa78);
    }
    s->textMgr = textMgr;

    FileLoader_LoadWithCallback(&data_020cfa98, (void *)GX_LoadBG1Char, Locale_GetLanguage(-1) << 12, 0, 0);
    FileLoader_LoadWithCallback(&data_020cfab8, (void *)Gfx_LoadMainBg1Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020cfad8, (void *)GX_LoadBGPltt, 0, 0, 0);
    TextMgr_LoadPalette(1, 1, 0, 8, 1);
    FileLoader_LoadWithCallback(&data_020cfaf8, (void *)GXS_LoadOBJ, Locale_GetLanguage(-1) << 12, 0, 0);
    FileLoader_LoadWithCallback(&data_020cfb18, (void *)GXS_LoadOBJPltt, 0, 0, 0);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, &data_020cfb38, &data_020cfb58);
    TextMgr_DrawMessageById(s->textMgr, 1, 0x20, 0xde, 8, 0, 1, 1, 0x60, 0x80);
    TouchBtnMgr_Reset(&s->btnMgr);
    TouchBtnMgr_AddButton(&s->btnMgr, 0, 1, 0x80, 0x60, 0x18, 0x48);

    REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x300;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1000;

    s->state = 0;
    s->subTimer = 0;
    s->unk6bc = 0;
    s->unk6c0 = 0;
    s->selBtn = -1;
    s->unk6b0 = 0;
    s->unk6d4 = 0;
}
