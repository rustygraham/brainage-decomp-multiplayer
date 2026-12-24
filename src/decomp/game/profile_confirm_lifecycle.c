#include "game/ui_framework.h"
#include "game/doc_dialog.h"
typedef unsigned char u8;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x290];
    u8 sub_290[0x444];
    void *obj_6d4;
} Obj347EC;

extern void *g_AppMode;

extern void AppHeap_FreeObj(void *p);
extern void *AppHeap_AllocObj(u32 sz);
extern void *DocDialog_Create(void *p, void *a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);

static inline void del_7b76c(void *p) {
    if (p != 0) {
        DocDialog_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

Obj347EC *ProfileConfirm_Create(Obj347EC *s) {
    void *p;
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->sub_290);
    p = AppHeap_AllocObj(0x860);
    if (p != 0) {
        p = DocDialog_Create(p, g_AppMode, 0xf, 3, 2, 1, 0, 1, 0);
    }
    s->obj_6d4 = p;
    return s;
}

Obj347EC *ProfileConfirm_Destroy(Obj347EC *s) {
    del_7b76c(s->obj_6d4);
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    TouchBtnMgr_Destroy(s->sub_290);
    SpriteGroup_Destroy(s);
    return s;
}
