typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u32 pad0;
    s16 x;
    s16 y;
} HwrSubInfo;

typedef struct {
    u32 pad0[2];
    s16 x;
    s16 y;
} HwrSubNode;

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
    HwrSubInfo *f18;
    void *f1c;
} HwrIter;

typedef struct {
    HwrIter it;
    s16 score;
    s16 penalty;
    u16 *str;
    int f28;
    int f2c;
    int f30;
    int f34;
    int f38;
    int f3c;
    s8 f40;
    s8 f41;
    s8 f42[6];
    int mode;
} HwrCandItem;

typedef struct {
    void *strokes[6];
    int count;
    s16 f1c;
    u16 pad1e;
    int f20;
    int sumX;
    int sumY;
    int totalCount;
    int f30;
} HwrStrokeSet;

extern void DecumaWord_ClearCandItem(HwrCandItem *item);
extern int DecumaWord_IterGetPermutations(const HwrIter *it, const s8 **out, int a2);
extern HwrSubNode *DecumaWord_IterGetSubNode(const HwrIter *it);
extern u16 *DecumaWord_IterGetSymbolStr(const HwrIter *it);

void DecumaWord_InitDotCandItem(HwrCandItem *item, const HwrStrokeSet *ss, int a2, const HwrIter *it) {
    const s8 *p;
    int i;
    DecumaWord_ClearCandItem(item);
    item->it = *it;
    DecumaWord_IterGetPermutations(it, &p, 1);
    for (i = 0; i < ss->count; i++) {
        item->f42[i] = p[i];
    }
    item->f38 = (ss->sumX * 32) / ss->totalCount;
    item->f3c = (ss->sumY * 32) / ss->totalCount;
    item->f30 = (((it->fe ? it->f18->x : 0) + (it->f10 ? DecumaWord_IterGetSubNode(it)->x + it->f12 * it->f10 * 32 : 0)) * 32) / ss->totalCount;
    item->f34 = (((it->fe ? it->f18->y : 0) + (it->f10 ? DecumaWord_IterGetSubNode(it)->y + it->f14 * it->f10 * 32 : 0)) * 32) / ss->totalCount;
    item->f28 = 0x200;
    item->score = a2;
    item->str = DecumaWord_IterGetSymbolStr(it);
}
