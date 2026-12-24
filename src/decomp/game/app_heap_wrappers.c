#include "sdk/nnsys.h"
typedef unsigned int u32;
typedef int s32;

extern void *g_AppHeapHandle;
extern void *NNS_FndAllocFromExpHeapEx(void *heap, u32 sz, s32 align);

void AppHeap_Free(void *p) {
    NNS_FndFreeToExpHeap(g_AppHeapHandle, p);
}

void *AppHeap_AllocObj(u32 sz) {
    return NNS_FndAllocFromExpHeapEx(g_AppHeapHandle, sz, 4);
}

void *AppHeap_AllocEx2(u32 sz, s32 align) {
    return NNS_FndAllocFromExpHeapEx(g_AppHeapHandle, sz, align);
}

void *AppHeap_AllocArray(u32 sz) {
    return NNS_FndAllocFromExpHeapEx(g_AppHeapHandle, sz, 4);
}

void *AppHeap_AllocEx(u32 sz, s32 align) {
    return NNS_FndAllocFromExpHeapEx(g_AppHeapHandle, sz, align);
}

void AppHeap_FreeObj(void *p) {
    NNS_FndFreeToExpHeap(g_AppHeapHandle, p);
}

void AppHeap_FreeArray(void *p) {
    NNS_FndFreeToExpHeap(g_AppHeapHandle, p);
}
