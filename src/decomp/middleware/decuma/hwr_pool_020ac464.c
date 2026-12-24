#include "portable_types.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u16 f0;
    u8 count;
    u8 pad3;
    u16 items[1];
} HwrFilterList;

typedef struct {
    void *mainDict;
    void *subDict;
    u8 *f8;
    s16 fc;
    u8 fe;
    s8 ff;
    u8 f10;
    u8 pad11;
    s16 f12;
    s16 f14;
    u16 pad16;
    u16 *f18;
    void *f1c;
} HwrIter;

typedef struct {
    HwrIter it;
    s16 score;
    u16 pad22;
    const u16 *str;
    u32 pad28[9];
} HwrCandItem;

typedef struct HwrCandNode {
    struct HwrCandNode *next;
    int score;
    HwrCandItem *item;
} HwrCandNode;

typedef struct {
    HwrCandItem *items;
    HwrCandNode nodes[15];
    HwrCandNode *freeList;
    u32 padbc[2];
    HwrCandNode *head;
    u32 padc8[2];
    int maxCap;
    int dupLimit;
    int count;
    HwrCandNode *cursor;
} HwrCandPool;

typedef struct {
    u16 f0;
    u16 f2;
    u32 f4;
} HwrRec8;

extern void *memset(void *dst, int val, csize size);
extern int DecumaWord_StrCmpU16(const u16 *a, const u16 *b);
extern int DecumaWord_SubDictGetFilterTable(void *sub, HwrRec8 **out);
extern void DecumaWord_CandPoolRemoveNode(HwrCandNode **pp, HwrCandPool *pool);

HwrCandItem *DecumaWord_CandPoolFirst(HwrCandPool *pool, int *outScore) {
    pool->cursor = pool->head;
    if (pool->cursor != 0) {
        if (outScore != 0) {
            *outScore = pool->cursor->score;
        }
        return pool->cursor->item;
    }
    return 0;
}

HwrCandItem *DecumaWord_CandPoolNext(HwrCandPool *pool, int *outScore) {
    if (pool->cursor != 0 && pool->cursor->next != 0) {
        pool->cursor = pool->cursor->next;
        if (outScore != 0) {
            *outScore = pool->cursor->score;
        }
        return pool->cursor->item;
    }
    return 0;
}

HwrCandItem *DecumaWord_CandPoolGetBest(HwrCandPool *pool, int *outScore) {
    HwrCandNode *cur = pool->head;
    if (cur == 0) {
        return 0;
    }
    while (cur->next != 0) {
        cur = cur->next;
    }
    if (outScore != 0) {
        *outScore = cur->score;
    }
    return cur->item;
}

void DecumaWord_PruneCandPool(HwrCandPool *pool, int keep) {
    int n = pool->count - keep;
    while (n > 0) {
        DecumaWord_CandPoolRemoveNode(&pool->head, pool);
        n--;
    }
}
