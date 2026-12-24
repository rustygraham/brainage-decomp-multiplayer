typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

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

int DecumaWord_CompactAndSortCandPool(HwrCandPool *pool) {
    int order[15];
    HwrCandItem tmp;
    HwrCandItem *items = pool->items;
    HwrCandNode *cur;
    int j, rank, k, nextDst;

    cur = pool->head;
    rank = pool->count - 1;
    while (cur != 0) {
        order[cur->item - items] = rank;
        cur = cur->next;
        rank--;
    }

    j = pool->count;
    while (order[j] == -1 && j < pool->maxCap) {
        j++;
    }
    for (rank = 0; rank < pool->count && j < pool->maxCap; rank++) {
        if (order[rank] == -1) {
            items[rank] = items[j];
            order[rank] = order[j];
            order[j] = -1;
            while (order[j] == -1 && j < pool->maxCap) {
                j++;
            }
        }
    }

    {
        HwrCandItem *p = items;
        for (k = 0; k < pool->count; p++, k++) {
            while (k != order[k]) {
                int dst = order[k];
                tmp = items[dst];
                nextDst = order[dst];
                items[dst] = *p;
                order[dst] = dst;
                *p = tmp;
                order[k] = nextDst;
            }
        }
    }

    pool->head = 0;
    return pool->count;
}
