typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s16 x[32];
    s16 y[32];
    u32 pad80[32];
    int sumX;
    int sumY;
    int pad108;
    int count;
    u32 pad110[2];
    u8 minXIdx;
    u8 maxXIdx;
    u8 minYIdx;
    u8 maxYIdx;
} HwrStroke;

typedef struct {
    HwrStroke *strokes[6];
    int count;
    s16 f1c;
    u16 pad1e;
    int f20;
    int f24;
    int f28;
    int f2c;
    int f30;
} HwrStrokeSet;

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
    void *f18;
    void *f1c;
} HwrIter;

typedef struct {
    HwrIter it;
    s16 score;
    s16 penalty;
    u32 pad24[7];
    s8 f40;
    s8 f41;
    u16 pad42;
    u32 pad44;
    int mode;
} HwrCandItem;

typedef struct HwrCandNode {
    struct HwrCandNode *next;
    int score;
    HwrCandItem *item;
} HwrCandNode;

typedef struct {
    u32 pad0[49];
    HwrCandNode *head;
    u32 padc8[4];
    int count;
} HwrCandPool;

typedef struct {
    int x;
    int y;
} Vec2i;

typedef struct {
    u8 a;
    u8 b;
} Pair2;

extern const Pair2 data_020c862c[];

extern void DecumaIso_GetStrokeSetCentroid(const HwrStrokeSet *s, int lo, int hi, s16 *outX, s16 *outY);
extern int DecumaIso_EvalPointWeightBit(int idx, int denom, int step);
extern HwrCandItem *DecumaIso_CandPoolGetBest(HwrCandPool *pool, int *outScore);
extern HwrCandItem *DecumaIso_CandPoolNext(HwrCandPool *pool, int *outScore);
extern HwrCandItem *DecumaIso_CandPoolFirst(HwrCandPool *pool, int *outScore);
extern int DecumaIso_TraceMonotonicSegment(int a0, int a1, int a2, int a3, int a4, s16 a5, s16 a6, s16 a7, s16 a8, int a9, int dir);
extern int DecumaIso_TraceMonotonicRightX(int a0, int a1, int a2, int a3, int a4, s16 a5, s16 a6, s16 a7, s16 a8, int a9);
extern int DecumaIso_TraceMonotonicLeftX(int a0, int a1, int a2, int a3, int a4, s16 a5, s16 a6, s16 a7, s16 a8, int a9);
extern void DecumaIso_ApplyTransform(Vec2i *dst, const Vec2i *src, const void *mat);
extern u8 *DecumaIso_IterGetSubNode(HwrIter *it);
extern int DecumaIso_SubDictGetNodeCount(void *sub, int b);
extern int DecumaIso_MainDictGetNodeCount(void *mainDict, int a);

int DecumaIso_CalcPruneKeepCount(HwrCandPool *pool) {
    int tailScore;
    int curScore;
    int rem;
    int limit;
    DecumaIso_CandPoolGetBest(pool, &tailScore);
    limit = tailScore;
    rem = pool->count;
    if (limit > 0) {
        HwrCandItem *it = DecumaIso_CandPoolFirst(pool, &curScore);
        while (it != 0 && rem > 8 && curScore > tailScore + limit) {
            rem--;
            it = DecumaIso_CandPoolNext(pool, &curScore);
        }
    }
    return rem;
}

void DecumaIso_CopyStrokeSet(HwrStrokeSet *dst, const HwrStrokeSet *src) {
    int i;
    for (i = 0; i < src->count; i++) {
        if (dst->strokes[i] != src->strokes[i]) {
            *dst->strokes[i] = *src->strokes[i];
        }
    }
    dst->f1c = src->f1c;
    dst->f2c = src->f2c;
    dst->f20 = src->f20;
    dst->count = src->count;
    dst->f30 = src->f30;
    dst->f24 = src->f24;
    dst->f28 = src->f28;
}

int DecumaIso_GetStrokeSetPointCount(const HwrStrokeSet *s) {
    int sum = 0;
    int i;
    for (i = 0; i < s->count; i++) {
        sum += 32;
    }
    return sum;
}
