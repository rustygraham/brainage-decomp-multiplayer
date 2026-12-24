#include "sdk/nnsys.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad_00[0x250];
    void *inst_250;
    u8 pad_254[4];
    s32 x_258;
    s32 y_25c;
    u8 pad_260[8];
    s32 flag_268;
    u8 pad_26c[0x460];
    s32 sel_6cc;
    u8 unlocked_6d0;
} Menu49;


void SudokuMenu_RenderFrame(Menu49 *w) {
    SpriteGroup_SelectSprite(w, 1, 1, w->sel_6cc == 0 ? 1 : 0);
    w->x_258 = 0x100000;
    w->y_25c = 0;
    SpriteGroup_SubmitSprite(w);

    SpriteGroup_SelectSprite(w, 1, 0, w->sel_6cc == 1 ? 7 : 6);
    w->x_258 = 0xdc000;
    w->y_25c = 0x60000;
    w->flag_268 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(w->inst_250, 0x1000);
    SpriteGroup_SubmitSprite(w);

    SpriteGroup_SelectSprite(w, 1, 0, w->sel_6cc == 5 ? 1 : 0);
    w->x_258 = 0xa5000;
    w->y_25c = 0x60000;
    w->flag_268 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(w->inst_250, 0x1000);
    SpriteGroup_SubmitSprite(w);

    SpriteGroup_SelectSprite(w, 1, 0, w->sel_6cc == 2 ? 9 : 8);
    w->x_258 = 0xa5000;
    w->y_25c = 0x60000;
    w->flag_268 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(w->inst_250, 0x1000);
    SpriteGroup_SubmitSprite(w);

    SpriteGroup_SelectSprite(w, 1, 0, w->sel_6cc == 6 ? 3 : 2);
    w->x_258 = 0x6e000;
    w->y_25c = 0x60000;
    w->flag_268 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(w->inst_250, 0x1000);
    SpriteGroup_SubmitSprite(w);

    SpriteGroup_SelectSprite(w, 1, 0, w->sel_6cc == 3 ? 0xb : 0xa);
    w->x_258 = 0x6e000;
    w->y_25c = 0x60000;
    w->flag_268 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(w->inst_250, 0x1000);
    SpriteGroup_SubmitSprite(w);

    if (w->unlocked_6d0 != 0) {
        SpriteGroup_SelectSprite(w, 1, 0, w->sel_6cc == 7 ? 5 : 4);
        w->x_258 = 0x37000;
        w->y_25c = 0x60000;
        w->flag_268 = 1;
        NNS_G2dSetCellAnimationCurrentFrame(w->inst_250, 0x1000);
        SpriteGroup_SubmitSprite(w);

        SpriteGroup_SelectSprite(w, 1, 0, w->sel_6cc == 4 ? 0xd : 0xc);
        w->x_258 = 0x37000;
        w->y_25c = 0x60000;
        w->flag_268 = 1;
        NNS_G2dSetCellAnimationCurrentFrame(w->inst_250, 0x1000);
        SpriteGroup_SubmitSprite(w);
    } else {
        SpriteGroup_SelectSprite(w, 1, 0, 0xe);
        w->x_258 = 0x37000;
        w->y_25c = 0x60000;
        SpriteGroup_SubmitSprite(w);
    }
}
