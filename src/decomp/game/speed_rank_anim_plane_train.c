#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef int s32;

typedef struct {
    s32 v[3];
} Offs3;

typedef struct {
    s32 v[4];
} Offs4;

typedef struct {
    u8 pad0[0x250];
    void *obj_250;
    s32 pad254;
    s32 pos_x;
    s32 pos_y;
    u8 pad260[8];
    s32 field_268;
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
    u8 pad6dc[8];
    s32 flag_6e4;
    s32 pad6e8;
    s32 x_6ec;
    s32 y_6f0;
    s32 x0_6f4;
    s32 pad6f8;
    s32 x2_6fc;
} Obj829D0;

extern const Offs3 data_020c7b08;
extern const Offs4 data_020c7b14;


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

void SpeedRankAnim_UpdateTrain(Obj829D0 *s) {
    Offs4 offs = data_020c7b14;
    s32 base = 0;
    s32 i;

    switch (s->state_6b4) {
    case 0:
        if (s->frame_6b8 == 0) {
            s->y_6f0 = 0x12c000;
        }
        s->y_6f0 = Math_ClampInt(s->y_6f0 - 0x2000, 0x140000, -0x78000);
        base = 4;
        if (s->y_6f0 == -0x78000) {
            s->state_6b4++;
            s->frame_6b8 = -1;
            s->f6bc = 0;
            s->f6c0 = 0;
        }
        break;
    case 1:
        base = 4;
        if (s->frame_6b8 >= 16) {
            s->state_6b4++;
            s->frame_6b8 = -1;
            s->f6bc = 0;
            s->f6c0 = 0;
        }
        break;
    case 2:
        s->y_6f0 = Math_ClampInt(s->y_6f0 + 0x2000, -0x78000, 0x140000);
        if (s->y_6f0 == 0x140000) {
            s->state_6b4++;
            s->frame_6b8 = -1;
            s->f6bc = 0;
            s->f6c0 = 0;
        }
        break;
    case 3:
        if (s->frame_6b8 >= 16) {
            s->state_6b4 = 0;
            s->frame_6b8 = -1;
        }
        break;
    }

    for (i = 0; i < 4; i++) {
        SpriteGroup_SelectSprite(s->spr_6cc, s->panel_6d4, s->slot_6d8, base + i);
        set_pos(s->spr_6cc, s->x_6ec, s->y_6f0);
        set_anim(s->spr_6cc, 1);
        if (s->y_6f0 + offs.v[i] >= -0x40000 && s->y_6f0 + offs.v[i] < 0xc0000) {
            SpriteGroup_SubmitSprite(s->spr_6cc);
        }
    }

    if (s->state_6b4 == 0) {
        if (s->frame_6b8 >= 10 && (s->frame_6b8 - 10) % 60 == 0) {
            Audio_PlaySfx(0x31);
        }
    } else if (s->state_6b4 == 2) {
        if (s->frame_6b8 >= 40 && (s->frame_6b8 - 40) % 60 == 0) {
            Audio_PlaySfx(0x31);
        }
    }

    if (s->flag_6e4 != 0) {
        Audio_PlaySfx(0x32);
    }
}

void SpeedRankAnim_UpdatePlane(Obj829D0 *s) {
    Offs3 offs = data_020c7b08;
    s32 base = 0;
    s32 cnt = 3;
    s32 is_multi = 1;

    switch (s->state_6b4) {
    case 0:
        if (s->frame_6b8 == 0) {
            s->y_6f0 = 0x100000;
        }
        s->x_6ec = s->x0_6f4;
        s->y_6f0 = Math_ClampInt(s->y_6f0 - 0x1800, 0x100000, -0x20000);
        base = 0;
        is_multi = 0;
        cnt = 1;
        if (s->y_6f0 == -0x20000) {
            s->state_6b4++;
            s->frame_6b8 = -1;
            s->f6bc = 0;
            s->f6c0 = 0;
        }
        break;
    case 1:
        is_multi = 0;
        if (s->frame_6b8 >= 0x22) {
            s->state_6b4++;
            s->frame_6b8 = -1;
            s->f6bc = 0;
            s->f6c0 = 0;
        }
        break;
    case 2:
        if (s->frame_6b8 == 0) {
            s->y_6f0 = -0x52000;
        }
        s->x_6ec = s->x2_6fc;
        s->y_6f0 = Math_ClampInt(s->y_6f0 + 0x3000, -0x52000, 0x118000);
        base = 1;
        if (s->y_6f0 == 0x118000) {
            s->state_6b4++;
            s->frame_6b8 = -1;
            s->f6bc = 0;
            s->f6c0 = 0;
        }
        break;
    case 3:
        base = 1;
        if (s->frame_6b8 >= 12) {
            s->state_6b4 = 0;
            s->frame_6b8 = -1;
        }
        break;
    }

    if (is_multi != 0) {
        s32 i;
        for (i = 0; i < cnt; i++) {
            SpriteGroup_SelectSprite(s->spr_6cc, s->panel_6d4, s->slot_6d8, base + i);
            set_pos(s->spr_6cc, s->x_6ec, s->y_6f0);
            set_anim(s->spr_6cc, 1);
            if (s->y_6f0 + offs.v[i] >= -0x40000 && s->y_6f0 + offs.v[i] < 0xc0000) {
                SpriteGroup_SubmitSprite(s->spr_6cc);
            }
        }
    } else {
        SpriteGroup_SelectSprite(s->spr_6cc, s->panel_6d4, s->slot_6d8, base);
        set_pos(s->spr_6cc, s->x_6ec, s->y_6f0);
        set_anim(s->spr_6cc, 1);
        if (s->y_6f0 >= -0x40000 && s->y_6f0 < 0xd4000) {
            SpriteGroup_SubmitSprite(s->spr_6cc);
        }
    }

    if (s->state_6b4 == 0 && s->frame_6b8 == 20) {
        Audio_PlaySfx(0x35);
    } else if (s->state_6b4 == 1 && s->frame_6b8 == 30) {
        Audio_PlaySfx(0x33);
    }

    if (s->flag_6e4 != 0) {
        if (s->state_6b4 < 2) {
            Audio_PlaySfx(0x36);
        } else {
            Audio_PlaySfx(0x34);
        }
    }
}
