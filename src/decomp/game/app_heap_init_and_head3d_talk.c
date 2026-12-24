#include "portable_types.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u32 pad0;
    u32 pad4;
    u32 *ptr_08;
    u32 padc;
    u8 pad10;
    u8 flag_11;
    u8 pad12[2];
} CamItem;

typedef struct {
    u8 pad0[0xcc];
    CamItem *items;
    u32 pad_d0;
    s32 cur_item;
    s32 idx;
} CamObj;

extern void *g_AppHeapHandle;
extern u8 data_020c6760[];
extern s32 data_020c67ec[];

extern u32 NNS_FndGetTotalFreeSizeForExpHeap(void *heap);
extern void *OS_GetArenaLo(s32 id);
extern void *OS_GetArenaHi(s32 id);
extern void *NNS_FndCreateExpHeapEx(void *memory, u32 size, u16 flags);
extern void Kawashima3D_SetAnim(CamObj *c, s32 idx);

void Kawashima3D_SetTalkingAnim(CamObj *c, s32 flag) {
    s32 idx = c->idx;
    if (idx >= 0 && data_020c6760[idx] != 0) {
        if (c->items[c->cur_item].flag_11 != 0) {
            u32 saved = *c->items[c->cur_item].ptr_08;
            s32 target = data_020c67ec[idx];
            if (flag == 0) {
                target--;
            }
            Kawashima3D_SetAnim(c, target);
            *c->items[c->cur_item].ptr_08 = saved;
        }
    }
}

void AppHeap_Init(void) {
    void *lo = OS_GetArenaLo(0);
    void *hi = OS_GetArenaHi(0);
    g_AppHeapHandle = NNS_FndCreateExpHeapEx(lo, (u32)(uptr)hi - (u32)(uptr)OS_GetArenaLo(0), 0);
}

void *AppHeap_GetHandle(void) {
    return g_AppHeapHandle;
}

u32 AppHeap_GetFreeSize(void) {
    return NNS_FndGetTotalFreeSizeForExpHeap(g_AppHeapHandle);
}
