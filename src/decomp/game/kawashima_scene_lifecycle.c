#include "game/engine.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;

extern void *DocDialog_Destroy(void *s);
extern void *Kawashima3D_Destroy(void *h);
extern void *TextMgr_Destroy(void *m);
extern void *ResultGraph_Destroy(void *s);
extern void *MicRec_Destroy(void *s);
extern void *SpeedRankAnim_Destroy(void *s);
extern void *SpeedRankAnim_Create(void *s);
extern void  WebLobby_Destroy(void);

void *KawashimaScene_Create(u8 *self) {
    SpriteGroup_Construct(self);
    TouchBtnMgr_Construct(self + 0x290);
    SpeedRankAnim_Create(self + 0x794);
    *(void **)(self + 0x6e4) = 0;
    *(void **)(self + 0x6e8) = 0;
    *(void **)(self + 0x6ec) = 0;
    *(void **)(self + 0x78c) = 0;
    *(void **)(self + 0xe9c) = 0;
    *(void **)(self + 0xe98) = 0;
    return self;
}

void *KawashimaScene_Destroy(u8 *self) {
    void *p;

    WebLobby_Destroy();

    p = *(void **)(self + 0x6e8);
    if (p) {
        if (p) {
            DocDialog_Destroy(p);
            AppHeap_FreeObj(p);
        }
    }
    p = *(void **)(self + 0x6e4);
    if (p) {
        if (p) {
            Kawashima3D_Destroy(p);
            AppHeap_FreeObj(p);
        }
    }
    p = *(void **)(self + 0x6ec);
    if (p) {
        if (p) {
            TextMgr_Destroy(p);
            AppHeap_FreeObj(p);
        }
    }
    if (*(void **)(self + 0x78c)) {
        AppHeap_Free(*(void **)(self + 0x78c));
    }
    p = *(void **)(self + 0xe9c);
    if (p) {
        if (p) {
            ResultGraph_Destroy(p);
            AppHeap_FreeObj(p);
        }
    }
    p = *(void **)(self + 0xe98);
    if (p) {
        if (p) {
            MicRec_Destroy(p);
            AppHeap_FreeObj(p);
        }
    }
    SpriteGroup_UnloadSlot(self, 1, 0);
    SpriteGroup_UnloadSlot(self, 1, 1);
    SpriteGroup_UnloadSlot(self, 1, 2);
    SpeedRankAnim_Destroy(self + 0x794);
    TouchBtnMgr_Destroy(self + 0x290);
    SpriteGroup_Destroy(self);
    return self;
}
