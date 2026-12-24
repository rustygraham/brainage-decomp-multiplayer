#include "game/ui_framework.h"
#include "game/engine.h"
#include "game/text_engine.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s32 m[3][6];
} Tbl3x6;

typedef struct {
    s32 count;       /* +0x0c in parent */
    s32 pad10;       /* +0x10 */
    s32 vals[3];     /* +0x14 */
    s32 pad20[2];    /* +0x20 */
    s32 grid[3][6];  /* +0x28 */
    u16 ids[4];      /* +0x70 */
} Entry6CB30;        /* size = 0x6c */

typedef struct {
    s32 f00;
    s32 pad04[2];
    Entry6CB30 entries[2]; /* 0x0c .. 0xe4 */
    u8 *base_e4;
    u8 *ptrs_e8[1];
} DrawObj6CB30;

typedef struct {
    u8 pad0[0x290];
    u8 sub_290[0x52c];
    s32 f7bc;
    u8 pad7c0[0x14];
    void *obj_7d4;
    u8 sub_7d8[4];
} Scene6CB30;

extern const Tbl3x6 data_020c7658;

extern void GXS_LoadOBJ(void *src, s32 dst, s32 len);
extern void MI_DmaFill32(s32 dma, void *dst, u32 val, s32 len);

static inline void del_6b078(void *p) {
    if (p != 0) {
        TextMgr_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

Scene6CB30 *ConnectMaze_Create(Scene6CB30 *s, s32 unused) {
    (void)unused;
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->sub_290);
    Canvas_Create(s->sub_7d8);
    s->f7bc = 1;
    s->obj_7d4 = 0;
    return s;
}

Scene6CB30 *ConnectMaze_Destroy(Scene6CB30 *s) {
    SpriteGroup_UnloadSlot(s, 0, 0);
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    if (s->obj_7d4 != 0) {
        del_6b078(s->obj_7d4);
        s->obj_7d4 = 0;
    }
    Canvas_Destroy(s->sub_7d8);
    TouchBtnMgr_Destroy(s->sub_290);
    SpriteGroup_Destroy(s);
    return s;
}
