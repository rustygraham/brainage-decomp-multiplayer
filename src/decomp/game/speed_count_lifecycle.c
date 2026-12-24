#include "game/text_engine.h"
#include "game/engine.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct Obj6B {
    u8 pad0[0x250];
    void *f250;
    s32 f254;
    s32 f258;
    s32 f25c;
    s32 pad260[2];
    s32 f268;
    u8 pad26c[0x24];
    u8 sub_290[0x420];
    s32 f6b0;
    s32 f6b4;
    s32 f6b8;
    s32 f6bc;
    s32 f6c0;
    s32 f6c4;
    s32 pad6c8;
    TextMgr *f6cc;
    s32 f6d0;
    s32 f6d4;
} Obj6B;


static inline void del_6b078(TextMgr *p) {
    if (p != 0) {
        TextMgr_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

Obj6B *SpeedCount_Create(Obj6B *o) {
    SpriteGroup_Construct(o);
    TouchBtnMgr_Construct(o->sub_290);
    o->f6cc = 0;
    return o;
}

Obj6B *SpeedCount_Destroy(Obj6B *o) {
    TextMgr *t;
    SpriteGroup_UnloadSlot(o, 1, 0);
    t = o->f6cc;
    if (t != 0) {
        del_6b078(t);
        o->f6cc = 0;
    }
    TouchBtnMgr_Destroy(o->sub_290);
    SpriteGroup_Destroy(o);
    return o;
}
