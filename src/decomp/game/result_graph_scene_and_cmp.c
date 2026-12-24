#include "game/save_system.h"
#include "game/ui_framework.h"
#include "sdk/hw_regs.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x290];
    u8 sub_290[0x420];
    s32 f6b0;
    s32 f6b4;
    s32 f6b8;
    s32 f6bc;
    s32 f6c0;
    s32 f6c4;
    s32 pad6c8;
    union {
        void *obj_6cc;
        s32 slot_6cc;
    } u;
    s32 pad6d0;
    s32 cmp_flag_6d4;
    s32 pad6d8;
    void *graph_6dc;
} Obj2AAC0;

extern SaveDataBuf *g_ProfileHeaderSaves[4];
extern void *g_AppMode;

extern void GXS_LoadBG3Char(void);
extern void GXS_LoadBGPltt(void);
extern void RecordGraph_PlotPlayerSlot(void *graph, s32 slot, s32 color, s32 clear);
extern void ResultGraph_InitScene(void *p);
extern int ResultGraph_Destroy(void *p);
extern void *ResultGraph_Create(void *p);
extern void Gfx_LoadSubBg3Scr(void);
extern void Fade_SetBlank(s32 a0);
extern void AppHeap_FreeObj(void *p);
extern void *AppHeap_AllocObj(u32 sz);
extern void MenuBg_LoadHeaderBelt(void (*a0)(void), s32 a1, void (*a2)(void), s32 a3, s32 a4, s32 a5, void (*a6)(void), void *a7, s32 a8);

static inline void del_39ce0(void *p) {
    if (p != 0) {
        ResultGraph_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

static inline void GX_SetVisiblePlane(s32 plane) {
    REG_DISPCNT = (REG_DISPCNT & ~0x1f00U) | (u32)(plane << 8);
}

void RecordGraphScene_ToggleCompareMode(Obj2AAC0 *s) {
    s32 clear = 0;
    if (s->cmp_flag_6d4 == 0) {
        s32 color = 1;
        s32 i;
        for (i = 0; i < 4; i++) {
            if (i != s->u.slot_6cc && g_ProfileHeaderSaves[i]->buf[7] != 0) {
                RecordGraph_PlotPlayerSlot(s->graph_6dc, i, color, 0);
                color++;
            }
        }
        s->cmp_flag_6d4 = 1;
    } else {
        s->cmp_flag_6d4 = 0;
        clear = 1;
    }
    RecordGraph_PlotPlayerSlot(s->graph_6dc, s->u.slot_6cc, 0, clear);
}

Obj2AAC0 *ResultGraphScene_Create(Obj2AAC0 *s) {
    void *p;
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->sub_290);
    p = AppHeap_AllocObj(0x9d4);
    if (p != 0) {
        p = ResultGraph_Create(p);
    }
    s->u.obj_6cc = p;
    return s;
}

Obj2AAC0 *ResultGraphScene_Destroy(Obj2AAC0 *s) {
    del_39ce0(s->u.obj_6cc);
    TouchBtnMgr_Destroy(s->sub_290);
    SpriteGroup_Destroy(s);
    return s;
}

void ResultGraphScene_InitScene(Obj2AAC0 *s) {
    Fade_SetBlank(0);
    REG_DISPCNT &= 0xffcfffefU;
    REG_DISPCNT_SUB &= 0xffcfffefU;
    MenuBg_LoadHeaderBelt(Gfx_LoadSubBg3Scr, 0, GXS_LoadBG3Char, 0, 0, 1, GXS_LoadBGPltt, g_AppMode, 0);
    s->f6b4 = 0;
    s->f6b8 = 0;
    s->f6bc = 0;
    s->f6c0 = 0;
    s->f6c4 = -1;
    s->f6b0 = 0;
    ResultGraph_InitScene(s->u.obj_6cc);
    GX_SetVisiblePlane(0x17);
}
