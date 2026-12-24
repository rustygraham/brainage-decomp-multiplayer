#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x250];
    void *obj_250;
    s32 pad254;
    s32 pos_x;
    s32 pos_y;
    u8 pad260[8];
    s32 field_268;
} Spr82;

typedef struct {
    u8 pad0[0x6b4];
    s32 state_6b4;
    s32 frame_6b8;
    s32 f6bc;
    s32 f6c0;
    u8 pad6c4[8];
    Spr82 *spr_6cc;
    s32 pad6d0;
    s32 a1_6d4;
    s32 a2_6d8;
    u8 pad6dc[8];
    s32 sfx_flag_6e4;
    s32 pad6e8;
    s32 pos_x_6ec;
    s32 pos_y_6f0;
    s32 pad6f4;
    s32 max_y_6f8;
    s32 pad6fc;
    s32 min_y_700;
} AnimObj82;


static inline void next_state(AnimObj82 *s) {
    s->state_6b4++;
    s->frame_6b8 = -1;
    s->f6bc = 0;
    s->f6c0 = 0;
}

static inline void spr_set_pos(Spr82 *spr, s32 x, s32 y) {
    spr->pos_x = x;
    spr->pos_y = y;
}

static inline void spr_set_anim(Spr82 *spr, s32 a) {
    spr->field_268 = a;
    if (a != 0) {
        NNS_G2dSetCellAnimationCurrentFrame(spr->obj_250, 0x1000);
    }
}

static inline void draw_spr(AnimObj82 *s, s32 anim) {
    SpriteGroup_SelectSprite(s->spr_6cc, s->a1_6d4, s->a2_6d8, anim);
    spr_set_pos(s->spr_6cc, s->pos_x_6ec, s->pos_y_6f0);
    spr_set_anim(s->spr_6cc, 1);
    SpriteGroup_SubmitSprite(s->spr_6cc);
}

void SpeedRankAnim_UpdateWalking(AnimObj82 *s) {
    s32 anim = 1;
    s32 play = 1;
    switch (s->state_6b4) {
    case 0:
        s->pos_y_6f0 = Math_ClampInt(s->pos_y_6f0 - 0x580, s->max_y_6f8, s->min_y_700);
        anim = 1;
        if (s->pos_y_6f0 == s->min_y_700) {
            next_state(s);
        }
        break;
    case 1:
        if (s->frame_6b8 >= 0x10) {
            next_state(s);
        }
        play = 0;
        break;
    case 2:
        s->pos_y_6f0 = Math_ClampInt(s->pos_y_6f0 + 0x580, s->max_y_6f8, s->min_y_700);
        anim = 0;
        if (s->pos_y_6f0 == s->max_y_6f8) {
            next_state(s);
        }
        break;
    case 3:
        if (s->frame_6b8 >= 0x10) {
            s->state_6b4 = 0;
            s->frame_6b8 = -1;
        }
        play = 0;
        break;
    }
    draw_spr(s, anim);
    if (play != 0 && s->frame_6b8 >= 0x14 && (s->frame_6b8 - 0x14) % 40 == 0) {
        Audio_PlaySfx(0x2b);
    }
    if (s->sfx_flag_6e4 != 0) {
        Audio_PlaySfx(0x2c);
    }
}

void SpeedRankAnim_UpdateBicycle(AnimObj82 *s) {
    s32 anim = 1;
    s32 play = 1;
    switch (s->state_6b4) {
    case 0:
        s->pos_y_6f0 = Math_ClampInt(s->pos_y_6f0 - 0x1000, s->max_y_6f8, s->min_y_700);
        anim = 1;
        if (s->pos_y_6f0 == s->min_y_700) {
            next_state(s);
        }
        break;
    case 1:
        if (s->frame_6b8 >= 0x10) {
            next_state(s);
        }
        play = 0;
        break;
    case 2:
        s->pos_y_6f0 = Math_ClampInt(s->pos_y_6f0 + 0x1000, s->max_y_6f8, s->min_y_700);
        anim = 0;
        if (s->pos_y_6f0 == s->max_y_6f8) {
            next_state(s);
        }
        break;
    case 3:
        if (s->frame_6b8 >= 0x10) {
            s->state_6b4 = 0;
            s->frame_6b8 = -1;
        }
        play = 0;
        break;
    }
    draw_spr(s, anim);
    if (play != 0 && s->frame_6b8 >= 0x1e && (s->frame_6b8 - 0x1e) % 40 == 0) {
        Audio_PlaySfx(0x2d);
    }
    if (s->sfx_flag_6e4 != 0) {
        Audio_PlaySfx(0x2e);
    }
}

void SpeedRankAnim_UpdateCar(AnimObj82 *s) {
    s32 anim = 1;
    s32 play = 1;
    switch (s->state_6b4) {
    case 0:
        s->pos_y_6f0 = Math_ClampInt(s->pos_y_6f0 - 0x2000, 0xd0000, -0x1c000);
        anim = 1;
        if (s->pos_y_6f0 == -0x1c000) {
            next_state(s);
        }
        break;
    case 1:
        s->pos_y_6f0 = -0x100000;
        if (s->frame_6b8 >= 0x10) {
            next_state(s);
        }
        play = 0;
        break;
    case 2:
        s->pos_y_6f0 = Math_ClampInt(s->pos_y_6f0 + 0x2000, -0x10000, 0xdc000);
        anim = 0;
        if (s->pos_y_6f0 == 0xdc000) {
            next_state(s);
        }
        break;
    case 3:
        s->pos_y_6f0 = 0x200000;
        anim = 0;
        if (s->frame_6b8 >= 0x10) {
            s->state_6b4 = 0;
            s->frame_6b8 = -1;
        }
        play = 0;
        break;
    }
    if (s->pos_y_6f0 >= -0x20000 && s->pos_y_6f0 <= 0xe0000) {
        draw_spr(s, anim);
    }
    if (play != 0 && s->frame_6b8 == 0) {
        Audio_PlaySfx(0x2f);
    }
    if (s->sfx_flag_6e4 != 0) {
        Audio_PlaySfx(0x30);
    }
}
