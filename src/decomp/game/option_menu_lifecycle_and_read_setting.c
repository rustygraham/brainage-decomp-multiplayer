#include "game/menus.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/doc_dialog.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;



static inline void del_7b76c(void *p) {
    if (p != 0) {
        DocDialog_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

static inline void next_state(MenuSceneBase *s) {
    s->state_6b4++;
    s->frame_6b8 = -1;
    s->f6bc = 0;
    s->f6c0 = 0;
}

void OptionReadSetting_HandleSelect(MenuSceneBase *s) {
    switch (s->sel_6c4) {
    case 0:
        next_state(s);
        s->flag_6d4 = 1;
        Audio_PlaySfx(0);
        break;
    case 1:
    case 2:
        SpriteGroup_ResetSlotAnims(s, 1, 0);
        g_ReadingTextSetting = (s->sel_6c4 == 1) ? 0 : 1;
        Audio_PlaySfx((s->sel_6c4 == 1) ? 0x1d : 0x1e);
        next_state(s);
        s->state_6b4 = 4;
        break;
    }
}

void OptionReadSetting_RenderFrame(MenuSceneBase *s) {
    SpriteGroup_SelectSprite(s, 1, 1, (s->sel_6c4 == 0) ? 1 : 0);
    s->pos_x = 0x100000;
    s->pos_y = 0;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, 1, 0, (s->sel_6c4 == 1) ? 1 : 0);
    s->field_268 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->obj_250, 0x1000);
    s->pos_x = 0x90000;
    s->pos_y = 0x60000;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_SelectSprite(s, 1, 0, (s->sel_6c4 == 2) ? 3 : 2);
    s->field_268 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->obj_250, 0x1000);
    s->pos_x = 0x50000;
    s->pos_y = 0x60000;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_FlushPanel(s, 1);
}

MenuSceneBase *OptionMenu_Create(MenuSceneBase *s) {
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->sub_290);
    return s;
}

MenuSceneBase *OptionMenu_Destroy(MenuSceneBase *s) {
    del_7b76c(s->obj_6cc);
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    TouchBtnMgr_Destroy(s->sub_290);
    SpriteGroup_Destroy(s);
    return s;
}
