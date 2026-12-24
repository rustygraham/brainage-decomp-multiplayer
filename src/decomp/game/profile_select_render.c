#include "game/scene_ids.h"
#include "sdk/nnsys.h"
#include "game/ui_framework.h"
#include "game/engine.h"
#include "sdk/hw_regs.h"
typedef unsigned char u8;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad_00[0x708];
    s32 state_708;
} DialogObj;

typedef struct {
    u8 pad_00[0x250];
    void *inst_250;
    u8 pad_254[4];
    s32 x_258;
    s32 y_25c;
    u8 pad_260[8];
    s32 z_268;
    u8 pad_26c[0x448];
    s32 state_6b4;
    s32 timer_6b8;
    u8 pad_6bc[4];
    s32 anim_ok_6c0;
    s32 sel_6c4;
    u8 pad_6c8[4];
    s32 anim_6cc;
    s32 anim_back_6d0;
    u8 pad_6d4[4];
    DialogObj *dialog_6d8;
    s32 count_6dc;
    u8 pad_6e0[4];
    s32 arr_6e4[4];
    s32 x_6f4[4];
    s32 x2_704[4];
    s32 y_714[3];
} ProfileScene;



static inline void set_pos27(ProfileScene *s, s32 x, s32 y) {
    s->x_258 = x;
    s->y_25c = y;
}

void ProfileSelect_RenderFrame(ProfileScene *s) {
    s32 i, j;

    if (s->state_6b4 < 0x64) {
        SpriteGroup_SelectSprite(s, 1, 1, (s->sel_6c4 == 0) ? 1 : 0);
    } else {
        SpriteGroup_SelectSprite(s, 1, 1, (s->anim_back_6d0 != 0) ? 1 : 0);
    }
    s->x_258 = 0x100000;
    s->y_25c = 0;
    SpriteGroup_SubmitSprite(s);

    if (s->state_6b4 >= 0x64) {
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00u) | 0x1200u;
        if (s->state_6b4 == 0x66 || s->state_6b4 == 0x67) {
            SpriteGroup_SelectSprite(s, 1, 1, (s->anim_ok_6c0 != 0) ? 3 : 2);
        } else if (s->state_6b4 == 0x65 || s->state_6b4 == 0x68) {
            SpriteGroup_SelectSprite(s, 1, 1, (s->anim_ok_6c0 != 0) ? 5 : 4);
        } else {
            SpriteGroup_SelectSprite(s, 1, 1, 0xb);
        }
    } else {
        switch (s->dialog_6d8->state_708 == 1) {
        default:
            goto draw_ok_45;
        case 0:
            if (s->anim_ok_6c0 != 0) {
            draw_ok_45:
                SpriteGroup_SelectSprite(s, 1, 1, (s->anim_ok_6c0 != 0) ? 5 : 4);
            } else {
                SpriteGroup_SelectSprite(s, 1, 1, 0xb);
            }
            break;
        }
    }
    s->x_258 = 0x100000;
    s->y_25c = 0xc0000;
    s->z_268 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->inst_250, 0x1000);
    SpriteGroup_SubmitSprite(s);

    for (i = 0; i < s->count_6dc; i++) {
        if (s->sel_6c4 != i + 1) {
            for (j = 2; j >= 0; j--) {
                if (g_PlayMode == PLAY_MODE_SUDOKU) {
                    if (j < 2) {
                        SpriteGroup_SelectSprite(s, 1, 0, s->arr_6e4[i] * 5 + j + 9);
                    } else {
                        SpriteGroup_SelectSprite(s, 1, 0, s->arr_6e4[i] * 2 + 0x3a);
                    }
                } else {
                    SpriteGroup_SelectSprite(s, 1, 0, s->arr_6e4[i] * 5 + j + 9);
                }
                s->z_268 = 0;
                set_pos27(s, s->x_6f4[i] << 12, s->y_714[j] << 12);
                SpriteGroup_SubmitSprite(s);

                SpriteGroup_SelectSprite(s, 1, 0, j + 5);
                set_pos27(s, s->x2_704[i] << 12, s->y_714[j] << 12);
                SpriteGroup_SubmitSprite(s);
            }
        } else {
            if (g_PlayMode == PLAY_MODE_SUDOKU) {
                SpriteGroup_SelectSprite(s, 1, 0, s->arr_6e4[i] * 2 + 0x3b);
            } else {
                SpriteGroup_SelectSprite(s, 1, 0, (s->anim_6cc != 0) ? (s->arr_6e4[i] * 5 + 0xc) : (s->arr_6e4[i] * 5 + 0xd));
            }
            if (s->state_6b4 > 0x64 || (s->state_6b4 == 0x64 && s->timer_6b8 > 0x3c)) {
                s->z_268 = 0;
            } else {
                s->z_268 = 1;
                NNS_G2dSetCellAnimationCurrentFrame(s->inst_250, 0x1000);
            }
            s->x_258 = s->x_6f4[i] << 12;
            s->y_25c = 0x60000;
            SpriteGroup_SubmitSprite(s);

            SpriteGroup_SelectSprite(s, 1, 0, 8);
            s->x_258 = s->x2_704[i] << 12;
            s->y_25c = 0x60000;
            SpriteGroup_SubmitSprite(s);
        }
    }

    if (g_PlayMode != PLAY_MODE_SUDOKU) {
        for (i = s->count_6dc; i < 4; i++) {
            if (s->sel_6c4 != i + 1) {
                for (j = 0; j < 3; j++) {
                    SpriteGroup_SelectSprite(s, 1, 0, j);
                    s->z_268 = 0;
                    set_pos27(s, s->x_6f4[i] << 12, s->y_714[j] << 12);
                    SpriteGroup_SubmitSprite(s);
                }
            } else {
                SpriteGroup_SelectSprite(s, 1, 0, (s->anim_6cc != 0) ? 3 : 4);
                s->z_268 = 1;
                NNS_G2dSetCellAnimationCurrentFrame(s->inst_250, 0x1000);
                s->x_258 = s->x_6f4[i] << 12;
                s->y_25c = 0x60000;
                SpriteGroup_SubmitSprite(s);
            }
        }
    }

    SpriteGroup_FlushPanel(s, 1);
}
