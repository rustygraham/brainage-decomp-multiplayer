#include "sdk/nitro.h"
#include "game/engine.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;
typedef volatile u32 vu32;

typedef struct {
    u8 pad_00[0xf8];
    u8 render_f8[0x290];
    u8 btn_388[0x420];
    void *ink_7a8;
    void *hwr_7ac;
} GameWork;

extern const u16 data_020c64c4[2];
extern const s8 data_020ca334[];
extern const s8 data_020ca350[];
extern const s8 data_020ca36c[];
extern const s8 data_020ca388[];
extern const s8 data_020ca3a0[];
extern const s8 data_020ca3b8[];
extern const s8 data_020ca3d4[];
extern const s8 data_020ca3f0[];
extern const s8 data_020ca40c[];
extern const s8 data_020ca428[];
extern const s8 data_020ca444[];
extern const s8 data_020ca460[];
extern const s8 data_020ca47c[];
extern const s8 data_020ca494[];
extern const s8 data_020ca4ac[];
extern const s8 data_020ca4c8[];
extern const s8 data_020ca4e4[];
extern const s8 data_020ca500[];
extern const s8 data_020ca51c[];

extern void HwrMgr_ResetAll(void *hwr);

extern void Gfx_LoadMainBg0Scr(const void *src, u32 off, u32 size);

void TimeLapse_LoadGraphics(GameWork *w) {
    u16 pal[2];
    u16 *buf;
    s32 y;
    s32 x;

    pal[0] = data_020c64c4[0];
    pal[1] = data_020c64c4[1];

    FileLoader_LoadWithCallback(data_020ca334, (void *)GX_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ca350, (void *)GX_LoadOBJ, 0, 0x7000, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ca36c, -1), (void *)GX_LoadOBJ, 0, 0x5000, 0);

    SpriteGroup_Init(w->render_f8);
    SpriteGroup_LoadSlot(w->render_f8, 0, 0, data_020ca388, data_020ca3a0);

    FileLoader_LoadWithCallback(data_020ca3b8, (void *)GX_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ca3d4, (void *)GX_LoadBG0Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ca3f0, -1), (void *)GX_LoadBG0Char, 0, 0x5000, 0);
    FileLoader_LoadWithCallback(data_020ca40c, (void *)Gfx_LoadMainBg0Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ca428, (void *)GX_LoadBGPltt, 0, 0, 0);
    GX_LoadBGPltt(pal, 0, 2);

    FileLoader_LoadWithCallback(data_020ca444, (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ca460, -1), (void *)GXS_LoadOBJ, 0, 0x5000, 0);

    SpriteGroup_LoadSlot(w->render_f8, 1, 1, data_020ca47c, data_020ca494);

    FileLoader_LoadWithCallback(data_020ca4ac, (void *)GXS_LoadOBJPltt, 0, 0, 0);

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

    FileLoader_LoadWithCallback(data_020ca4c8, (void *)GXS_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020ca4e4, -1), (void *)GXS_LoadBG1Char, 0, 0x5000, 0);
    FileLoader_LoadWithCallback(data_020ca500, (void *)Gfx_LoadSubBg1Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020ca51c, (void *)GXS_LoadBGPltt, 0, 0, 0);
    GXS_LoadBGPltt(pal, 0, 4);

    TouchBtnMgr_Reset(w->btn_388);
    TouchBtnMgr_AddButton(w->btn_388, 0, 0, 0xac, 0x76, 0x40, 0x44);
    TouchBtnMgr_AddButton(w->btn_388, 1, 0, 0x2c, 0x76, 0x40, 0x44);

    Canvas_Init(w->ink_7a8, 4, 1, 0);
    Canvas_AddDrawRect(w->ink_7a8, 0x86, 5, 0x71, 0x6b);
    Canvas_AddDrawRect(w->ink_7a8, 0x06, 5, 0x71, 0x6b);

    TouchBtnMgr_AttachCanvas(w->btn_388, w->ink_7a8);
    HwrMgr_ResetAll(w->hwr_7ac);

    REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1100;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
}
