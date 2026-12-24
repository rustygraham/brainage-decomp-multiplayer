#include "portable_types.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s16 x;
    s16 y;
} StrokePt;

typedef struct {
    StrokePt pts[32];
    s32 sumX;
    s32 sumY;
    s32 weightSum;
    s32 f8c;
    s32 id;
    u8 minXIdx;
    u8 maxXIdx;
    u8 minYIdx;
    u8 maxYIdx;
} StrokeBuf;

typedef struct {
    StrokeBuf *strokes[6];
    u8 count;
} CacheEntry;

typedef struct {
    s16 x[32];
    s16 y[32];
    u32 pad80[32];
    s32 sumX;
    s32 sumY;
    u32 sumSq;
    s32 count;
    u32 pad110[2];
    u8 minXIdx;
    u8 maxXIdx;
    u8 minYIdx;
    u8 maxYIdx;
} HwrStroke;

typedef struct {
    HwrStroke *strokes[6];
    s32 count;
    s16 f1c;
    u16 pad1e;
    s32 f20;
    s32 sumX;
    s32 sumY;
    s32 totalCount;
    float variance;
} HwrStrokeSet;

typedef struct {
    u32 a;
    u32 b;
} HwrFilter;

typedef struct {
    HwrFilter filter;
    void *f08;
    void *f0c;
    s16 minY;
    s16 maxY;
    void *dict;
    void *useSub;
    void *subDict;
} HwrCfg;

typedef struct {
    u8 pad0[0x20];
} HwrIter;

typedef struct {
    HwrIter it;
    s16 score;
    s16 penalty;
    s32 f24;
    u32 f28;
    s32 f2c;
    s32 f30;
    s32 f34;
    s32 f38;
    s32 f3c;
    s8 f40;
    s8 f41;
    u8 perm[6];
    s32 mode;
} HwrCandItem;

typedef struct {
    HwrCandItem *items;
    s32 count;
} HwrCandList;

typedef struct {
    HwrStrokeSet ss;
    HwrStroke strokes[6];
    HwrCfg cfg;
    HwrCandItem prevCands[2][2];
    HwrCandList prevLists[2];
    u8 rest[0xe70 - 0x83c];
} HwrWork;

extern void *memset(void *dst, int val, csize n);
extern s32 DecumaWord_RecognizeStrokeSet(HwrCandItem *items, s32 maxItems, HwrStrokeSet *ss, HwrCandList *prev, HwrCfg *cfg, HwrWork *work);
extern void DecumaWord_ComputeStrokeSetStats(HwrStrokeSet *ss, s32 a1, s16 a2);
extern void DecumaWord_ComputeStrokeDerivsAndStats(HwrStroke *st, s32 a1, const s16 *buf);
extern void DecumaWord_ClearCandArray(HwrCandItem *items, s32 n);

s32 DecumaWord_GetWorkBufSize(void) {
    return sizeof(HwrWork);
}

s32 DecumaWord_RecognizeStrokeBlock(HwrCandItem *items, s32 maxItems, const HwrCfg *cfg, const CacheEntry *blk, HwrCandList *prev, void *workBuf) {
    s32 minX, minY, i, j, maxX, maxY;
    s32 span;
    u8 shift;
    HwrCandList *prevArg;
    s32 count;
    HwrWork *work = (HwrWork *)workBuf;

    memset(work, 0, sizeof(HwrWork));
    work->cfg = *cfg;
    memset(&work->ss, 0, sizeof(HwrStrokeSet));
    work->ss.count = blk->count;

    minX = 0x7fff;
    minY = 0x7fff;
    maxX = -0x8000;
    maxY = -0x8000;
    for (i = 0; i < blk->count; i++) {
        StrokeBuf *st = blk->strokes[i];
        for (j = 0; j < 32; j++) {
            s16 x = st->pts[j].x;
            s16 y = st->pts[j].y;
            if (x < minX) minX = x;
            if (y < minY) minY = y;
            if (x > maxX) maxX = x;
            if (y > maxY) maxY = y;
        }
    }

    if (minX == 0x7fff) minX = 0;
    if (minY == 0x7fff) minY = 0;
    if (maxX == -0x8000) maxX = 0;
    if (maxY == -0x8000) maxY = 0;

    span = (maxX - minX > maxY - minY) ? (maxX - minX) : (maxY - minY);
    shift = 0;
    if (span > 1000) {
        shift++;
        while ((span >> shift) > 1000) {
            shift++;
        }
    }

    work->cfg.filter.b |= 1;
    if (work->cfg.maxY != 0 || work->cfg.minY != 0) {
        work->cfg.maxY -= minY - 1;
        work->cfg.minY -= minY - 1;
        work->cfg.maxY >>= shift;
        work->cfg.minY >>= shift;
    }

    for (i = 0; i < work->ss.count; i++) {
        StrokeBuf *src = blk->strokes[i];
        HwrStroke *dst = &work->strokes[i];
        work->ss.strokes[i] = dst;
        for (j = 0; j < 32; j++) {
            dst->x[j] = src->pts[j].x - (minX - 1);
            dst->y[j] = src->pts[j].y - (minY - 1);
            dst->x[j] >>= shift;
            dst->y[j] >>= shift;
        }
        DecumaWord_ComputeStrokeDerivsAndStats(dst, 8, 0);
    }

    DecumaWord_ComputeStrokeSetStats(&work->ss, 0, 8);
    DecumaWord_ClearCandArray(items, maxItems);

    if (prev != 0) {
        s32 n;
        HwrCandItem *dst = work->prevCands[0];
        s32 k;
        for (k = 0; k < 2; k++) {
            n = prev[k].count;
            if (n >= 2) {
                n = 2;
            }
            work->prevLists[k].count = n;
            work->prevLists[k].items = dst;
            for (j = 0; j < n; j++) {
                work->prevLists[k].items[j] = prev[k].items[j];
            }
            dst += 2;
        }
        for (i = 0; i < 2; i++) {
            for (j = 0; j < work->prevLists[i].count; j++) {
                HwrCandItem *c = &work->prevLists[i].items[j];
                c->f38 -= minX * 32;
                c->f3c -= minY * 32;
                c->f38 >>= shift;
                c->f3c >>= shift;
                c->f28 <<= shift;
            }
        }
        prevArg = work->prevLists;
    } else {
        prevArg = 0;
    }

    count = DecumaWord_RecognizeStrokeSet(items, maxItems, &work->ss, prevArg, &work->cfg, work);
    for (i = 0; i < count; i++, items++) {
        items->f38 <<= shift;
        items->f3c <<= shift;
        items->f28 >>= shift;
        items->f28 = (items->f28 > 1) ? items->f28 : 1;
        items->f38 += minX * 32;
        items->f3c += minY * 32;
    }
    return count;
}
