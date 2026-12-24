#include "game/scene_ids.h"
#include "sdk/nnsys.h"
#include "game/ui_framework.h"
#include "game/engine.h"
#include "game/doc_dialog.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x708];
    s32 state_708;
} Obj6d8;

typedef struct {
    u8 pad0[0x14];
    s32 val_14;
    s32 f_18;
    s32 step_1c;
    u8 pad20[0x28 - 0x20];
    u8 grp_28[0xf4 - 0x28];
    u8 grp_f4[0x278 - 0xf4];
    void *f_278;
    u8 pad27c[0x280 - 0x27c];
    s32 x_280;
    s32 y_284;
    u8 pad288[0x290 - 0x288];
    s32 f_290;
    u8 pad294[0x2ac - 0x294];
    s32 f_2ac;
    u8 pad2b0[0x384 - 0x2b0];
    u8 btn_384[0x6d8 - 0x384];
    Obj6d8 *obj_6d8;
    u8 pad6dc[0x7a4 - 0x6dc];
    void *obj_7a4;
} Scene4b;

extern const s8 data_020cbd50[];
extern const s8 data_020cbd78[];
extern const s8 data_020cbd9c[];
extern const s8 data_020cbdc4[];
extern const s8 data_020cbde8[];
extern const s8 data_020cbe10[];
extern const s8 data_020cbe34[];
extern const s8 data_020cbe5c[];
extern const s8 data_020cbe80[];
extern const s8 data_020cbea8[];
extern const s8 data_020cbecc[];
extern const s8 data_020cbef4[];
extern const s8 data_020cbf18[];
extern const s8 data_020cbf40[];
extern s32 g_AppMode;


void SudokuGuide_RenderFrame(Scene4b *s) {
    SpriteGroup_SelectSprite(s->grp_28, 1, 1, s->val_14 == 0);
    s->x_280 = 0x100000;
    s->y_284 = 0;
    SpriteGroup_SubmitSprite(s->grp_28);
    switch (s->obj_6d8->state_708 == 4) {
    default:
        SpriteGroup_SelectSprite(s->grp_28, 1, 1, (s->val_14 == 1) ? 3 : 2);
        break;
    case 0:
        switch (s->obj_6d8->state_708 == 1) {
        default:
            SpriteGroup_SelectSprite(s->grp_28, 1, 1, 4);
            break;
        case 0:
            SpriteGroup_SelectSprite(s->grp_28, 1, 1, (s->val_14 == 1) ? 5 : 11);
            break;
        }
        break;
    }
    s->f_290 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->f_278, 0x1000);
    s->x_280 = 0x100000;
    s->y_284 = 0xc0000;
    SpriteGroup_SubmitSprite(s->grp_28);
    SpriteGroup_SelectSprite(s->grp_28, 1, 0, s->step_1c + 0x2d);
    s->f_2ac = 1;
    s->f_290 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->f_278, 0x1000);
    s->x_280 = 0x80000;
    s->y_284 = 0x60000;
    SpriteGroup_SubmitSprite(s->grp_28);
    if (s->f_18 != 0) {
        SpriteGroup_SelectSprite(s->grp_28, 1, 0, 0x29);
        s->f_290 = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->f_278, 0x1000);
        s->x_280 = 0x100000;
        s->y_284 = 0xc0000;
        SpriteGroup_SubmitSprite(s->grp_28);
        SpriteGroup_SelectSprite(s->grp_28, 1, 0, 0x2a);
        s->f_290 = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->f_278, 0x1000);
        s->x_280 = 0x80000;
        s->y_284 = 0x60000;
        SpriteGroup_SubmitSprite(s->grp_28);
    }
    SpriteGroup_FlushPanel(s->grp_28, 1);
}

void SudokuGuide_AdvanceDiagram(Scene4b *s) {
    s->step_1c++;
    switch (s->step_1c) {
    case 4:
        if (g_AppMode == APP_MODE_QUICK_PLAY) {
            FileLoader_LoadWithCallback(data_020cbd50, Gfx_LoadSubBg1Scr, 0, 0, 0);
        } else {
            FileLoader_LoadWithCallback(data_020cbd78, Gfx_LoadSubBg1Scr, 0, 0, 0);
        }
        break;
    case 5:
        if (g_AppMode == APP_MODE_QUICK_PLAY) {
            FileLoader_LoadWithCallback(data_020cbd9c, Gfx_LoadSubBg1Scr, 0, 0, 0);
        } else {
            FileLoader_LoadWithCallback(data_020cbdc4, Gfx_LoadSubBg1Scr, 0, 0, 0);
        }
        break;
    case 6:
        if (g_AppMode == APP_MODE_QUICK_PLAY) {
            FileLoader_LoadWithCallback(data_020cbde8, Gfx_LoadSubBg1Scr, 0, 0, 0);
        } else {
            FileLoader_LoadWithCallback(data_020cbe10, Gfx_LoadSubBg1Scr, 0, 0, 0);
        }
        break;
    case 7:
        if (g_AppMode == APP_MODE_QUICK_PLAY) {
            FileLoader_LoadWithCallback(data_020cbe34, Gfx_LoadSubBg1Scr, 0, 0, 0);
        } else {
            FileLoader_LoadWithCallback(data_020cbe5c, Gfx_LoadSubBg1Scr, 0, 0, 0);
        }
        break;
    case 8:
        if (g_AppMode == APP_MODE_QUICK_PLAY) {
            FileLoader_LoadWithCallback(data_020cbe80, Gfx_LoadSubBg1Scr, 0, 0, 0);
        } else {
            FileLoader_LoadWithCallback(data_020cbea8, Gfx_LoadSubBg1Scr, 0, 0, 0);
        }
        break;
    case 9:
        if (g_AppMode == APP_MODE_QUICK_PLAY) {
            FileLoader_LoadWithCallback(data_020cbecc, Gfx_LoadSubBg1Scr, 0, 0, 0);
        } else {
            FileLoader_LoadWithCallback(data_020cbef4, Gfx_LoadSubBg1Scr, 0, 0, 0);
        }
        break;
    case 10:
        if (g_AppMode == APP_MODE_QUICK_PLAY) {
            FileLoader_LoadWithCallback(data_020cbf18, Gfx_LoadSubBg1Scr, 0, 0, 0);
            s->step_1c++;
        } else {
            FileLoader_LoadWithCallback(data_020cbf40, Gfx_LoadSubBg1Scr, 0, 0, 0);
        }
        break;
    }
}

Scene4b *SudokuLesson_Create(Scene4b *s) {
    SpriteGroup_Construct(s->grp_f4);
    TouchBtnMgr_Construct(s->btn_384);
    return s;
}

Scene4b *SudokuLesson_Destroy(Scene4b *s) {
    if (s->obj_7a4 != 0) {
        void *p = s->obj_7a4;
        DocDialog_Destroy(p);
        AppHeap_FreeObj(p);
    }
    SpriteGroup_UnloadSlot(s->grp_f4, 1, 0);
    SpriteGroup_UnloadSlot(s->grp_f4, 1, 1);
    TouchBtnMgr_Destroy(s->btn_384);
    SpriteGroup_Destroy(s->grp_f4);
    return s;
}
