#include "game/ui_framework.h"
#include "game/recognition.h"
/* Inferred unit: MWCC emits function sections in reverse definition order. */
typedef unsigned char u8;
typedef unsigned int u32;

typedef struct {
    void *f0;
    u8 pad0[0x1fc];
    u8 sub200[0x290];
    u8 sub490[0x420];
    void *f_8b0;
    void *f_8b4;
} GameWork;

extern void AppHeap_FreeObj(void *a);
extern void *AppHeap_AllocObj(u32 size);

GameWork *TriangleMath_Create(GameWork *w, void *arg) {
    void *p;
    SpriteGroup_Construct(w->sub200);
    TouchBtnMgr_Construct(w->sub490);
    w->f0 = arg;
    p = AppHeap_AllocObj(0x101b4);
    if (p != 0) {
        p = Canvas_Create(p);
    }
    w->f_8b0 = p;
    p = AppHeap_AllocObj(0x238);
    if (p != 0) {
        p = HwrMgr_Create(p, 1);
    }
    w->f_8b4 = p;
    return w;
}

GameWork *TriangleMath_Destroy(GameWork *w) {
    void *p;
    SpriteGroup_UnloadSlot(w->sub200, 0, 0);
    SpriteGroup_UnloadSlot(w->sub200, 1, 1);
    p = w->f_8b0;
    if (p != 0) {
        Canvas_Destroy(p);
        AppHeap_FreeObj(p);
    }
    p = w->f_8b4;
    if (p != 0) {
        HwrMgr_Destroy(p);
        AppHeap_FreeObj(p);
    }
    TouchBtnMgr_Destroy(w->sub490);
    SpriteGroup_Destroy(w->sub200);
    return w;
}
