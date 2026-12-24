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

void DecumaWord_CandPoolInit(HwrCandPool *pool, HwrCandItem *items, int cap, int dupLimit) {
    int i;
    pool->items = items;
    pool->maxCap = (cap < 15) ? cap : 15;
    pool->dupLimit = dupLimit;
    pool->head = 0;
    for (i = 0; i < cap - 1; i++) {
        pool->nodes[i].next = &pool->nodes[i + 1];
        pool->nodes[i].item = &pool->items[i];
    }
    pool->nodes[cap - 1].next = 0;
    pool->nodes[cap - 1].item = &pool->items[cap - 1];
    pool->freeList = &pool->nodes[0];
    pool->count = 0;
}

void DecumaWord_CandPoolRemoveNode(HwrCandNode **pp, HwrCandPool *pool) {
    HwrCandNode *node = *pp;
    *pp = node->next;
    node->next = pool->freeList;
    pool->freeList = node;
    pool->count--;
}

void DecumaWord_CandPoolLinkNode(HwrCandNode **pp, HwrCandNode *node, HwrCandPool *pool) {
    node->next = *pp;
    *pp = node;
    pool->count++;
}

HwrCandNode *DecumaWord_CandPoolAllocNode(HwrCandPool *pool, const HwrCandItem *item, int score) {
    HwrCandNode *node = pool->freeList;
    if (node == 0) {
        return 0;
    }
    pool->freeList = node->next;
    *node->item = *item;
    node->score = score;
    return node;
}

int DecumaWord_CandPoolEnforceDupLimit(const HwrCandItem *item, HwrCandNode **pp, int flag, HwrCandNode **delPp, HwrCandPool *pool) {
    HwrCandNode *cur = (*pp)->next;
    int rem = pool->dupLimit - flag;
    while (cur != 0 && rem != 0) {
        if (DecumaWord_StrCmpU16(cur->item->str, item->str) == 0) {
            rem--;
        }
        cur = cur->next;
    }
    if (rem == 0) {
        if (flag == 0) {
            return 1;
        }
        if (*pp == *delPp) {
            *pp = (HwrCandNode *)delPp;
        }
        DecumaWord_CandPoolRemoveNode(delPp, pool);
        return 0;
    }
    return 0;
}
