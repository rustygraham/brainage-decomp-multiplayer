#include "game/text_engine.h"
#include "sdk/hw_regs.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x6d0];
    void *tm_6d0;
    u8 pad6d4[0x108a0 - 0x6d4];
    s32 arr_108a0[0x154 / 4];
    void *buf_109f4[3];
    void *buf_10a00[3];
    s32 cur_10a0c;
} Scene78;

extern void GX_LoadBG1Char(const void *src, u32 offset, u32 szByte);
extern void GXS_LoadBG0Char(const void *src, u32 offset, u32 szByte);
extern void Gfx_SetMainWnd0Pos(int x1, int y1, int x2, int y2);
extern s32 TextMgr_GetRenderedLineCount(void *m, s32 is_main);
extern void TextMgr_SetStringTag(void *m, s32 idx, const void *str);
extern void TextMgr_SetLineSpacing(void *m, s32 is_main, s32 val, s32 is_bg);

static inline void set_wnd_plane(volatile u16 *reg, u32 mask, int eff) {
    u32 tmp = (*reg & ~0x3f) | mask;
    if (eff) {
        tmp |= 0x20;
    }
    *reg = (u16)tmp;
}

void DrawingQuiz_ShowReviewSlide(Scene78 *s, s32 idx) {
    const void *str = TextMgr_DrawMessageById(s->tm_6d0, 1, -(s->arr_108a0[s->cur_10a0c - 3 + idx] + 0x86), 0, 0, 0, 1, 1, 0x60, 0x80);
    TextMgr_SetStringTag(s->tm_6d0, 0, str);
    TextMgr_ClearWindow(s->tm_6d0, 1, 1);
    set_wnd_plane(&REG_WININ, 0x1e, 1);
    set_wnd_plane(&REG_WINOUT, 0x1f, 1);
    Gfx_SetMainWnd0Pos(0, 0, 0x36, 0xc0);
    REG_DISPCNT = (REG_DISPCNT & ~0xe000u) | 0x2000u;
    TextMgr_SetLineSpacing(s->tm_6d0, 1, -3, 1);
    TextMgr_DrawMessageById(s->tm_6d0, 1, 2, 0x22, 0x10, 0, 1, 1, 0x60, 0x80);
    if (TextMgr_GetRenderedLineCount(s->tm_6d0, 1) <= 2) {
        TextMgr_ClearWindow(s->tm_6d0, 1, 1);
        TextMgr_SetLineSpacing(s->tm_6d0, 1, 2, 1);
        TextMgr_DrawMessageById(s->tm_6d0, 1, 2, 0x1c, 0x10, 0, 1, 1, 0x60, 0x80);
    } else {
        TextMgr_ClearWindow(s->tm_6d0, 1, 1);
        TextMgr_SetLineSpacing(s->tm_6d0, 1, -3, 1);
        TextMgr_DrawMessageById(s->tm_6d0, 1, 2, 0x22, 0x10, 0, 1, 1, 0x60, 0x80);
    }
    REG_DISPCNT &= ~0xe000u;
    GX_LoadBG1Char(s->buf_10a00[idx], 0, 0x2800);
    GXS_LoadBG0Char(s->buf_109f4[idx], 0, 0x8000);
}
