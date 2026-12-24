#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/doc_dialog.h"
typedef unsigned char u8;
typedef int s32;

typedef struct {
    u8 pad0[0x290];
    u8 btn_290[0x444];
    void *obj_6d4;
} Scene41A2C;


static inline void del_6d4(void *p) {
    if (p != 0) {
        DocDialog_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

Scene41A2C *QuickPlayMenu_Destroy(Scene41A2C *s) {
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    del_6d4(s->obj_6d4);
    TouchBtnMgr_Destroy(s->btn_290);
    SpriteGroup_Destroy(s);
    return s;
}
