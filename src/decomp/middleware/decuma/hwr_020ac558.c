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

extern int DecumaWord_FilterListContains(const HwrFilterList *list, const HwrIter *it);
extern const HwrFilterList *DecumaWord_FindCandFilterList(const HwrIter *it);
extern int DecumaWord_CandPoolEnforceDupLimit(const HwrCandItem *item, HwrCandNode ***pp, int flag, HwrCandNode **delPp, HwrCandPool *pool);
extern HwrCandNode *DecumaWord_CandPoolAllocNode(HwrCandPool *pool, const HwrCandItem *item, int score);
extern void DecumaWord_CandPoolLinkNode(HwrCandNode **pp, HwrCandNode *node, HwrCandPool *pool);
extern void DecumaWord_CandPoolRemoveNode(HwrCandNode **pp, HwrCandPool *pool);
extern int DecumaWord_StrCmpU16(const u16 *a, const u16 *b);

void DecumaWord_CandPoolInsert(HwrCandPool *pool, int score, const HwrCandItem *item, int useFilter) {
    int dupCount = 0;
    HwrCandNode **pp = &pool->head;
    HwrCandNode **delPp = 0;
    const HwrFilterList *list = 0;

    if (useFilter != 0) {
        list = DecumaWord_FindCandFilterList(&item->it);
    }
    while (*pp != 0 &&
           (((*pp)->score > score && (useFilter == 0 || DecumaWord_FilterListContains(list, &(*pp)->item->it) == 0)) ||
            (useFilter != 0 && DecumaWord_FilterListContains(DecumaWord_FindCandFilterList(&(*pp)->item->it), &item->it) != 0))) {
        if (DecumaWord_StrCmpU16(item->str, (*pp)->item->str) == 0) {
            if (dupCount == 0) {
                delPp = pp;
            }
            dupCount++;
        }
        pp = &(*pp)->next;
    }
    if (pp == &pool->head) {
        if (pool->freeList == 0) {
            return;
        }
        if (DecumaWord_CandPoolEnforceDupLimit(item, &pp, 0, 0, pool) != 0) {
            return;
        }
        DecumaWord_CandPoolLinkNode(&pool->head, DecumaWord_CandPoolAllocNode(pool, item, score), pool);
    } else {
        if (DecumaWord_CandPoolEnforceDupLimit(item, &pp, dupCount, delPp, pool) != 0) {
            return;
        }
        if (pool->freeList == 0) {
            if (pp == &pool->head->next) {
                pp = &pool->head;
            }
            DecumaWord_CandPoolRemoveNode(&pool->head, pool);
        }
        DecumaWord_CandPoolLinkNode(pp, DecumaWord_CandPoolAllocNode(pool, item, score), pool);
    }
}
