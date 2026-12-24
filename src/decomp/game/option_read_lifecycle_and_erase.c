#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/doc_dialog.h"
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
    u8 pad26c[0x18];
    s32 field_284;
    s32 pad288;
    s32 pad28c;
    u8 sub_290[0x424];
    s32 state_6b4;
    s32 frame_6b8;
    u8 pad6bc[8];
    s32 sel_6c4;
    s32 next_6c8;
    void *obj_6cc;
    s32 pad6d0;
    s32 flag_6d4;
    s32 slot_6d8;
} Obj3D754;

extern void SaveSystem_EraseSlot(s32 slot);

static inline void del_7b76c(void *p) {
    if (p != 0) {
        DocDialog_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

void OptionEraseData_HandleSelect(Obj3D754 *s) {
    SpriteGroup_ResetSlotAnims(s, 1, 0);
    switch (s->sel_6c4) {
    case 0:
    case 2:
        s->state_6b4 = 2;
        s->frame_6b8 = -1;
        s->flag_6d4 = 1;
        s->next_6c8 = 0x4a;
        Audio_PlaySfx(0);
        break;
    case 1:
        if (s->state_6b4 == 1) {
            s->state_6b4 = 4;
            s->frame_6b8 = -1;
            Audio_PlaySeq(0x10);
        } else {
            s->state_6b4 = 7;
            s->frame_6b8 = -1;
            SaveSystem_EraseSlot(s->slot_6d8);
            SpriteGroup_ResetSlotAnims(s, 1, 0);
            Audio_PlaySfx(0xe);
        }
        break;
    }
}

void OptionEraseData_RenderFrame(Obj3D754 *s) {
    SpriteGroup_SelectSprite(s, 1, 1, (s->sel_6c4 == 0) ? 1 : 0);
    s->pos_x = 0x100000;
    s->pos_y = 0;
    SpriteGroup_SubmitSprite(s);
    if (s->state_6b4 != 0 && s->state_6b4 != 5 && s->state_6b4 != 8) {
        SpriteGroup_SelectSprite(s, 1, 0, (s->sel_6c4 == 1) ? 0xa : 9);
        s->field_268 = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->obj_250, 0x1000);
        s->field_284 = 1;
        s->pos_x = 0x90000;
        s->pos_y = 0x60000;
        SpriteGroup_SubmitSprite(s);
        SpriteGroup_SelectSprite(s, 1, 0, (s->sel_6c4 == 2) ? 0xd : 0xc);
        s->field_268 = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->obj_250, 0x1000);
        s->field_284 = 1;
        s->pos_x = 0x50000;
        s->pos_y = 0x60000;
        SpriteGroup_SubmitSprite(s);
    }
    SpriteGroup_FlushPanel(s, 1);
}

Obj3D754 *OptionReadSetting_Create(Obj3D754 *s) {
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->sub_290);
    return s;
}

Obj3D754 *OptionReadSetting_Destroy(Obj3D754 *s) {
    del_7b76c(s->obj_6cc);
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    TouchBtnMgr_Destroy(s->sub_290);
    SpriteGroup_Destroy(s);
    return s;
}
