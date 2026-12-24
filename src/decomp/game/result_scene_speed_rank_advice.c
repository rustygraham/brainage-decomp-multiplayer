#include "sdk/nitro.h"
#include "game/ui_framework.h"
#include "game/engine.h"
#include "game/text_engine.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;
typedef volatile u16 vu16;
typedef volatile u32 vu32;

typedef struct {
    u8 pad0[0x6c4];
    s32 f_6c4;
    u8 pad1[0x798 - 0x6c8];
    u8 f_798[0xe68 - 0x798];
    s32 f_e68;
    u8 pad2[0xe9c - 0xe6c];
    s32 f_e9c;
} Obj71fec;

extern void SpeedRankAnim_LoadAndInit(void *sub, void *self, s32 a2, s32 a3);
extern void *TextMgr_Create(void *obj, s32 a1, s32 a2, s32 a3, void *a4, void *a5, s32 a6, s32 a7, s32 a8, const void *a9);
extern void Gfx_SetSubWnd0Pos(s32 a0, s32 a1, s32 a2, s32 a3);

extern u8 data_020d00dc[];
extern u8 data_020d00c0[];
extern u8 data_020d00f8[];
extern u8 data_020d0124[];
extern u8 data_020d0144[];
extern u8 data_020d0160[];
extern u8 data_020d018c[];
extern u8 data_020d01b4[];

static inline void MI_DmaClear32(u32 dmaNo, void *dest, u32 size) {
    MI_DmaFill32(dmaNo, dest, 0, size);
}

static inline void set_wnd_plane(vu16 *reg, u32 mask, int eff) {
    u32 tmp = (*reg & ~0x3f) | mask;
    if (eff) {
        tmp |= 0x20;
    }
    *reg = (u16)tmp;
}

void ResultScene_ShowSpeedRankAndAdvice(Obj71fec *self) {
    void *obj;
    s32 val;

    SpriteGroup_UnloadSlot(self, 1, 0);
    SpeedRankAnim_LoadAndInit(self->f_798, self, 1, 0);
    SpriteGroup_LoadSlot(self, 1, 1, data_020d00c0, data_020d00dc);
    SpriteGroup_SetSlotCharOffset(self, 1, 1, 0x300);

    FileLoader_LoadWithCallback(data_020d00f8, GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d0124, -1), GXS_LoadOBJ, 0, 0x6000, 0x2000);
    FileLoader_LoadWithCallback(data_020d0144, GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020d0160, GXS_LoadOBJPltt, 0, 0x20, 0x20);
    FileLoader_LoadWithCallback(data_020d018c, Gfx_LoadSubBg1Scr, 0, 0, 0x800);

    MI_DmaClear32(GXi_DmaId, (u8 *)G2S_GetBG1CharPtr() + 0x1000, 0x1000);

    obj = AppHeap_AllocObj(0xf8);
    if (obj != 0) {
        void *a = G2S_GetBG2CharPtr();
        void *b = G2S_GetBG2ScrPtr();
        obj = TextMgr_Create(obj, 0, 0, 0, a, b, 0, 2, 2, data_020d01b4);
    }

    val = self->f_e68;
    TextMgr_LoadPalette(0, 0, 1, 8, 1);

    set_wnd_plane(&REG_WININ_SUB, 0x1b, 1);
    set_wnd_plane(&REG_WINOUT_SUB, 0x1f, 1);
    Gfx_SetSubWnd0Pos(0, 0, 0x40, 0xc0);

    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0xe000) | 0x2000;
    TextMgr_ClearWindow(obj, 0, 1);

    if (val != -1) {
        REG_DISPCNT_SUB = REG_DISPCNT_SUB & ~0xe000;
        TextMgr_DrawMessageById(obj, 0, val + 0x2f, 4, 0, 0, 1, 7, 0x60, (val == 5) ? 0xc : 0x16);
    }

    if (obj != 0) {
        TextMgr_Destroy(obj);
        AppHeap_FreeObj(obj);
    }

    REG_BG1CNT_SUB = (u16)(REG_BG1CNT_SUB & ~3);
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1600;
    HW_DB_BG_PLTT_VU16[0] = 0x7fff;

    self->f_6c4 = -1;
    self->f_e9c = 1;
}
