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
MenuSceneBase *CountdownScene_Create(MenuSceneBase *s) {
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->sub_290);
    return s;
}
