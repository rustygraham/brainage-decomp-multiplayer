#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef short s16;
typedef int s32;

typedef struct {
    u8 pad0[0x250];
    void *obj_250;
    s32 pad254;
    s32 pos_x;
    s32 pos_y;
    u8 pad260[8];
    s32 field_268;
    u8 pad26c[0x18];
    s32 field_284;
} RenderObj;

typedef struct {
    u8 pad0[0x6b4];
    s32 state_6b4;
    s32 frame_6b8;
    s32 f6bc;
    s32 f6c0;
    s32 pad6c4;
    s32 pad6c8;
    RenderObj *spr_6cc;
    s32 pad6d0;
    s32 panel_6d4;
    s32 slot_6d8;
    s32 f6dc;
    s32 pad6e0;
    s32 flag_6e4;
    s32 pad6e8;
    s32 x_6ec;
    s32 y_6f0;
    s32 x0_6f4;
    s32 pad6f8;
    s32 x2_6fc;
    s32 y2_700;
} Obj825A8;

extern const s16 FX_SinCosTable_[];

extern s32 Math_WrapInt(s32 val, s32 low, s32 high);

static inline void set_pos(RenderObj *o, s32 x, s32 y) {
    o->pos_x = x;
    o->pos_y = y;
}

static inline void set_anim(RenderObj *o, s32 v) {
    o->field_268 = v;
    if (v != 0) {
        NNS_G2dSetCellAnimationCurrentFrame(o->obj_250, 0x1000);
    }
}

void SpeedRankAnim_UpdateRocket(Obj825A8 *s) {
    s32 idx1 = 0;
    s32 idx2 = 0;

    switch (s->state_6b4) {
    case 0:
        s->x_6ec = s->x2_6fc = 0x80000;
        s->y_6f0 = s->y2_700 = 0x60000;
        s->x0_6f4 = 0x168000;
        idx2 = 2;
        if (s->frame_6b8 == 0x3c) {
            s->state_6b4++;
            s->frame_6b8 = -1;
            s->f6bc = 0;
            s->f6c0 = 0;
        }
        break;
    case 1:
        idx1 = 1;
        idx2 = 2;
        if (s->frame_6b8 == 0xa) {
            Audio_PlaySfx(0x37);
        } else if (s->frame_6b8 == 0x4b) {
            s->state_6b4++;
            s->frame_6b8 = -1;
            s->f6bc = 0;
            s->f6c0 = 0;
        }
        break;
    case 2:
        idx1 = 1;
        idx2 = 3;
        if (s->frame_6b8 == 0) {
            Audio_PlaySfx(0x38);
        }
        if (s->frame_6b8 == 0x3c) {
            s->state_6b4++;
            s->frame_6b8 = -1;
            s->f6bc = 0;
            s->f6c0 = 0;
        }
        break;
    case 3:
        idx1 = 1;
        idx2 = 3;
        s->x0_6f4 -= Math_ClampInt(s->frame_6b8 / 48, 0, 2) << 12;
        if (s->f6dc == 0) {
            s->x_6ec += Math_ClampInt(s->frame_6b8 / 48, 0, 2) << 12;
            s->x_6ec = Math_MinInt(s->x_6ec, 0xb4000);
            if (s->x_6ec == 0xb4000) {
                s->f6dc++;
            }
        } else {
            s32 ang = Math_WrapInt(s->f6dc << 8, 0, 0xffff);
            s->x_6ec = FX_SinCosTable_[(ang >> 4) * 2] * 6 + 0xb4000;
            s->f6dc++;
        }
        s->x2_6fc -= Math_ClampInt(s->frame_6b8 / 42, 0, 3) << 12;
        break;
    }

    SpriteGroup_SelectSprite(s->spr_6cc, s->panel_6d4, s->slot_6d8, idx1);
    set_pos(s->spr_6cc, s->x_6ec - 0x38000, s->y_6f0);
    set_anim(s->spr_6cc, 1);
    SpriteGroup_SubmitSprite(s->spr_6cc);

    SpriteGroup_SelectSprite(s->spr_6cc, s->panel_6d4, s->slot_6d8, idx2);
    set_pos(s->spr_6cc, s->x2_6fc - 0x38000, s->y2_700);
    set_anim(s->spr_6cc, 1);
    if (s->x2_6fc + 0x28000 >= -0x40000 && s->x2_6fc + 0x40000 <= 0x100000) {
        SpriteGroup_SubmitSprite(s->spr_6cc);
    }

    if (s->x0_6f4 <= 0x100000) {
        SpriteGroup_SelectSprite(s->spr_6cc, s->panel_6d4, s->slot_6d8, 5);
        set_pos(s->spr_6cc, s->x0_6f4, 0x60000);
        s->spr_6cc->field_284 = 1;
        SpriteGroup_SubmitSprite(s->spr_6cc);
    }

    SpriteGroup_SelectSprite(s->spr_6cc, s->panel_6d4, s->slot_6d8, 6);
    set_pos(s->spr_6cc, s->x0_6f4, 0x60000);
    s->spr_6cc->field_284 = 1;
    SpriteGroup_SubmitSprite(s->spr_6cc);

    if (s->x0_6f4 + 0x100000 <= 0x100000) {
        SpriteGroup_SelectSprite(s->spr_6cc, s->panel_6d4, s->slot_6d8, 5);
        set_pos(s->spr_6cc, s->x0_6f4 + 0x100000, 0x60000);
        s->spr_6cc->field_284 = 1;
        SpriteGroup_SubmitSprite(s->spr_6cc);
    }

    if (s->x0_6f4 + 0x100000 <= 0x180000) {
        SpriteGroup_SelectSprite(s->spr_6cc, s->panel_6d4, s->slot_6d8, 6);
        set_pos(s->spr_6cc, s->x0_6f4 + 0x100000, 0x60000);
        s->spr_6cc->field_284 = 1;
        SpriteGroup_SubmitSprite(s->spr_6cc);
    }

    if (s->flag_6e4 != 0) {
        Audio_PlaySfx(0x39);
    }
}
