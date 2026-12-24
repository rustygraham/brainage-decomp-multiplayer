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

void DecumaWord_ClearCandItem(HwrCandItem *item) {
    memset(item, 0, sizeof(HwrCandItem));
    item->it.fc = -1;
}

void DecumaWord_ClearCandArray(HwrCandItem *items, int n) {
    memset(items, 0, n * sizeof(HwrCandItem));
    if (n > 0) {
        items->it.fc = -1;
    }
}

void DecumaWord_ResetCandArrayMaxScore(HwrCandItem *items, int n) {
    int i;
    memset(items, 0, n * sizeof(HwrCandItem));
    for (i = 0; i < n; i++, items++) {
        items->score = 0x7fff;
        items->it.fc = -1;
    }
}

HwrRec8 *DecumaWord_FindCandFilterList(const HwrIter *it) {
    HwrRec8 *rec;
    int n, i;
    u16 key;
    if (it->f10 != 0) {
        return 0;
    }
    n = DecumaWord_SubDictGetFilterTable(it->subDict, &rec);
    key = *it->f18;
    for (i = 0; i < n; i++, rec++) {
        if (rec->f0 == key) {
            return rec;
        }
    }
    return 0;
}

int DecumaWord_FilterListContains(const HwrFilterList *list, const HwrIter *it) {
    if (list != 0) {
        int i;
        u16 key = *it->f18;
        const u16 *p = list->items;
        for (i = 0; i < list->count; i++) {
            if (key == p[i]) {
                return 1;
            }
        }
    }
    return 0;
}
