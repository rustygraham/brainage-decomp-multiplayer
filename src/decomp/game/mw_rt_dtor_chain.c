/* Inferred unit: MWCC emits function sections in reverse definition order. */
#include "game/runtime_utils.h"
typedef unsigned int u32;

extern MwDtorChain *g_MwGlobalDtorChain;

void MwRt_DestroyGlobalChain(void) {
    MwDtorChain *g;
    while ((g = g_MwGlobalDtorChain) != 0) {
        g_MwGlobalDtorChain = g->next;
        g->dtor(g->obj, -1);
    }
}

const MwExceptionIndex *MwExcept_SearchExceptionIndex(const MwExceptionIndex *table, int count, u32 pc) {
    int low = 0;
    int high = count - 1;

    while (low <= high) {
        int mid = (low + high) >> 1;
        const MwExceptionIndex *e = &table[mid];
        if (pc < e->functionAddr) {
            high = mid - 1;
        } else if (pc > e->functionAddr + (e->flags & ~1U)) {
            low = mid + 1;
        } else {
            return e;
        }
    }
    return 0;
}
