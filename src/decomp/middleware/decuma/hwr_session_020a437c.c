#include "portable_types.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u32 lo;
    u32 hi;
} Mask64;

typedef struct {
    int f0;
    int f4;
    int f8;
    int fc;
    int f10;
    int f14;
} Metrics24;

typedef struct {
    s16 x;
    s16 y;
} StrokePt;

typedef struct {
    StrokePt pts[32];
    int sumX;
    int sumY;
    int weightSum;
    int f8c;
    int id;
    u8 minXIdx;
    u8 maxXIdx;
    u8 minYIdx;
    u8 maxYIdx;
} StrokeBuf;

typedef struct {
    StrokeBuf bufs[18];
    int nextId;
    int activeCount;
} StrokePool;

typedef struct {
    u8 data[0x4c];
} CandSlot;

typedef struct {
    StrokeBuf *strokes[6];
    u8 count;
    u8 minXStroke;
    u8 maxXStroke;
    u8 minYStroke;
    u8 maxYStroke;
    u8 pad1d[3];
    int sumX;
    int weightSum;
    u16 pad28;
    s16 scores[2];
    u16 pad2e;
    CandSlot cands[2];
} CharBlock;

typedef struct RecogNode {
    struct RecogNode *next;
    u32 pad4[2];
    CharBlock *block;
    u8 slotIdx;
    u8 pad11[0x11];
    s16 f22;
    u16 f24;
    u16 pad26;
    u8 flags;
    u8 pad29[3];
} RecogNode;

typedef struct {
    u8 pad0[0x33d8];
    StrokePool strokePool;
    u8 sub3e90[0x94a0 - 0x3e90];
    RecogNode *freeList;
    RecogNode *curNode;
    u16 pad94a8;
    s16 f94aa;
    int f94ac;
    int f94b0;
    int f94b4;
    int f94b8;
    u8 sub94bc[0x10];
    s16 f94cc;
    s16 f94ce;
    u32 pad94d0[3];
    void *endPtr;
} RecogCtx;

extern const u16 data_020c84c8[];
extern const u16 data_020c84cc[];

extern void OSi_ReferSymbol(void *p);
extern void *memset(void *dst, int val, csize size);
extern int DecumaWord_InitConfig(void *sub, void *a1, Mask64 m);
extern void DecumaWord_ClearCommittedNodes(RecogCtx *ctx);
extern int DecumaWord_ValidateSession(RecogCtx *ctx);
extern int DecumaWord_FinalizeRecognition(RecogCtx *ctx, int a, int b, int c);
extern void DecumaWord_ComputeStrokeBounds(StrokeBuf *buf, const s16 *weights);
extern StrokeBuf *DecumaWord_AllocStrokeBuf(StrokePool *pool);
extern StrokeBuf *DecumaWord_FindStrokeBuf(StrokePool *pool, int id);
extern void DecumaWord_FreeStrokeBuf(StrokePool *pool, int id);
extern void DecumaWord_ResetStrokePool(StrokePool *pool);
extern s16 *DecumaWord_NodeGetPenaltyPtr(const RecogNode *n);
extern CandSlot *DecumaWord_NodeGetAltCandSlot(const RecogNode *n);
extern CandSlot *DecumaWord_NodeGetCandSlot(const RecogNode *n);
extern const u16 *DecumaWord_NodeGetAltSymbolStr(const RecogNode *n, int *outFlag);
extern const u16 *DecumaWord_NodeGetSymbolStr(const RecogNode *n);
extern RecogNode *DecumaWord_AllocRecogNode(RecogNode **pp);
extern RecogNode *DecumaWord_InitRecogNodePool(RecogNode *arr, int n);
extern void DecumaWord_GetBlockBBox(const CharBlock *blk, int count, s16 *outX0, s16 *outX1, s16 *outY0, s16 *outY1);
extern void DecumaWord_ClearCacheTable(void *p);
extern void DecumaWord_ClearSessionCache(RecogCtx *ctx);
extern int DecumaWord_HasDisconnectedStrokes(const CharBlock *blk);
extern int DecumaWord_CandGetSizeConstraint(CandSlot *slot);
extern const char *DecumaWord_CandGetStrokeOrder(CandSlot *slot);
extern Metrics24 *DecumaWord_CandGetTransform(CandSlot *slot);
extern int DecumaWord_CandIsUpperCase(CandSlot *slot);
extern int DecumaWord_CandGetTotalScore(CandSlot *slot);
extern int DecumaWord_CandGetAdvanceWidth(CandSlot *slot);
extern int DecumaWord_CandGetAnglePeriod(CandSlot *slot);
extern const u16 *DecumaWord_CandGetSymbolStr(CandSlot *slot);
extern void DecumaWord_ResampleStrokeArcLen(const void *pts, int n, StrokeBuf *dst, int dstN, int a4, int a5, int a6);
extern int DecumaWord_CopyStrUpperU16(u16 *dst, const u16 *src, int max);
extern int DecumaWord_CopyStrU16(u16 *dst, const u16 *src, int max);
extern int DecumaWord_CopyStrUpperU16Alt(u16 *dst, const u16 *src, int max);
extern int DecumaWord_CopyStrU16Alt(u16 *dst, const u16 *src, int max);
extern const char *DecumaWord_GetDefaultDotOrder(void);
extern const u16 *DecumaWord_GetDefaultDotStr(void);

void DecumaWord_CopyBlockStrokes(CharBlock *dst, const CharBlock *src) {
    int i;
    dst->count = src->count;
    for (i = 0; i < dst->count; i++) {
        dst->strokes[i] = src->strokes[i];
    }
}

void DecumaWord_ComputeBlockBounds(CharBlock *blk) {
    int i;
    int minX, maxX, minY, maxY;
    int iMinX, iMaxX, iMinY, iMaxY;
    StrokeBuf *st;
    blk->sumX = 0;
    blk->weightSum = 0;
    if (blk->count == 0) {
        return;
    }
    st = blk->strokes[0];
    iMinX = 0;
    iMaxX = 0;
    minX = st->pts[st->minXIdx].x;
    maxX = st->pts[st->maxXIdx].x;
    minY = st->pts[st->minYIdx].y;
    maxY = st->pts[st->maxYIdx].y;
    iMinY = 0;
    iMaxY = 0;
    for (i = 0; i < blk->count; i++) {
        StrokeBuf *s = blk->strokes[i];
        int v;
        blk->sumX += s->sumX;
        blk->weightSum += s->weightSum;
        v = s->pts[s->minXIdx].x;
        if (minX > v) {
            minX = v;
            iMinX = i;
        }
        v = s->pts[s->maxXIdx].x;
        if (maxX < v) {
            maxX = v;
            iMaxX = i;
        }
        v = s->pts[s->minYIdx].y;
        if (minY > v) {
            minY = v;
            iMinY = i;
        }
        v = s->pts[s->maxYIdx].y;
        if (maxY < v) {
            maxY = v;
            iMaxY = i;
        }
    }
    blk->minXStroke = (u8)iMinX;
    blk->maxXStroke = (u8)iMaxX;
    blk->minYStroke = (u8)iMinY;
    blk->maxYStroke = (u8)iMaxY;
}

int DecumaWord_IsSplitWideBlock(const CharBlock *blk, const RecogCtx *ctx) {
    s16 x0, x1;
    if (ctx->f94cc != ctx->f94ce && blk->count >= 2) {
        DecumaWord_GetBlockBBox(blk, blk->count, &x0, &x1, 0, 0);
        if (x1 - x0 > (ctx->f94cc - ctx->f94ce) * 2) {
            if (DecumaWord_HasDisconnectedStrokes(blk) != 0) {
                return 1;
            }
        }
        return 0;
    }
    return 0;
}

RecogNode *DecumaWord_InitRecogNodePool(RecogNode *arr, int n) {
    int i;
    for (i = 0; i < n - 1; i++) {
        arr[i].next = &arr[i + 1];
    }
    arr[n - 1].next = 0;
    return arr;
}

RecogNode *DecumaWord_AllocRecogNode(RecogNode **pp) {
    RecogNode *node = *pp;
    *pp = node->next;
    memset(node, 0, sizeof(RecogNode));
    return node;
}

void DecumaWord_FreeRecogNode(RecogNode **pp, RecogNode *node) {
    node->next = *pp;
    *pp = node;
}

int DecumaWord_NodeGetStrokeCount(const RecogNode *n) {
    if (n->block != 0) {
        return n->block->count;
    }
    return 0;
}

int DecumaWord_NodeFormatSymbol(u16 *dst, const RecogNode *n, int max, int withPrefix, int useAlt) {
    int flag;
    int len = 0;
    const u16 *s;
    if (withPrefix != 0 && n->f24 != 0 && max > 0) {
        dst[len++] = n->f24;
        dst[len] = 0;
    }
    if (useAlt == 0) {
        s = DecumaWord_NodeGetSymbolStr(n);
        flag = n->flags & 2;
    } else {
        s = DecumaWord_NodeGetAltSymbolStr(n, &flag);
    }
    if (s == 0) {
        s = data_020c84cc;
    }
    if (flag != 0) {
        len += DecumaWord_CopyStrUpperU16(dst + len, s, max - len);
    } else {
        len += DecumaWord_CopyStrU16(dst + len, s, max - len);
    }
    return len;
}

int DecumaWord_NodeFormatSymbolRaw(u16 *dst, const RecogNode *n, int max) {
    int len = 0;
    const u16 *s = DecumaWord_NodeGetSymbolStr(n);
    int flag = n->flags & 2;
    if (s == 0) {
        s = data_020c84c8;
    }
    if (flag != 0) {
        len += DecumaWord_CopyStrUpperU16Alt(dst, s, max);
    } else {
        len += DecumaWord_CopyStrU16Alt(dst, s, max);
    }
    return len;
}

int DecumaWord_NodeGetTotalScore(const RecogNode *n) {
    int sc;
    if (n->flags & 4) {
        sc = 200;
    } else {
        sc = DecumaWord_CandGetTotalScore(DecumaWord_NodeGetCandSlot(n)) + *DecumaWord_NodeGetPenaltyPtr(n);
    }
    return sc + n->f22;
}

const u16 *DecumaWord_NodeGetSymbolStr(const RecogNode *n) {
    const u16 *res = 0;
    if (n->block != 0) {
        if (n->flags & 4) {
            res = DecumaWord_GetDefaultDotStr();
        } else {
            res = DecumaWord_CandGetSymbolStr(DecumaWord_NodeGetCandSlot(n));
        }
    }
    return res;
}

const u16 *DecumaWord_NodeGetAltSymbolStr(const RecogNode *n, int *outFlag) {
    const u16 *res = 0;
    *outFlag = 0;
    if (n->block != 0) {
        if (n->flags & 4) {
            res = DecumaWord_GetDefaultDotStr();
        } else {
            CandSlot *slot = DecumaWord_NodeGetAltCandSlot(n);
            res = DecumaWord_CandGetSymbolStr(slot);
            if (DecumaWord_CandIsUpperCase(slot) != 0) {
                *outFlag = 1;
            }
        }
    }
    return res;
}

Metrics24 DecumaWord_NodeGetTransform(const RecogNode *n) {
    if (n->block != 0 && (n->flags & 4)) {
        Metrics24 m = *DecumaWord_CandGetTransform(DecumaWord_NodeGetCandSlot(n));
        m.f8 = 28;
        m.fc = -29;
        return m;
    }
    return *DecumaWord_CandGetTransform(DecumaWord_NodeGetCandSlot(n));
}

int DecumaWord_NodeGetAnglePeriod(const RecogNode *n) {
    if (n->block != 0 && (n->flags & 4)) {
        return 0;
    }
    return DecumaWord_CandGetAnglePeriod(DecumaWord_NodeGetCandSlot(n));
}

const char *DecumaWord_NodeGetStrokeOrder(const RecogNode *n) {
    if (n->block != 0 && (n->flags & 4)) {
        return DecumaWord_GetDefaultDotOrder();
    }
    return DecumaWord_CandGetStrokeOrder(DecumaWord_NodeGetCandSlot(n));
}

int DecumaWord_NodeGetAdvanceWidth(const RecogNode *n) {
    if (n->block != 0 && (n->flags & 4)) {
        return 2;
    }
    return DecumaWord_CandGetAdvanceWidth(DecumaWord_NodeGetCandSlot(n));
}

int DecumaWord_NodeGetLastStrokeId(const RecogNode *n) {
    CharBlock *blk = n->block;
    if (blk != 0 && (int)blk->count >= 1) {
        return blk->strokes[blk->count - 1]->id;
    }
    return 0;
}

CandSlot *DecumaWord_NodeGetCandSlot(const RecogNode *n) {
    return &n->block->cands[n->slotIdx];
}

CandSlot *DecumaWord_NodeGetAltCandSlot(const RecogNode *n) {
    int other = (n->slotIdx == 0) ? 1 : 0;
    return &n->block->cands[other];
}

s16 *DecumaWord_NodeGetPenaltyPtr(const RecogNode *n) {
    return &n->block->scores[n->slotIdx];
}

int DecumaWord_NodeGetSizeConstraint(const RecogNode *n) {
    if (n->flags & 4) {
        return 3;
    }
    return DecumaWord_CandGetSizeConstraint(&n->block->cands[n->slotIdx]);
}

void DecumaWord_ResetStrokePool(StrokePool *pool) {
    pool->nextId = 0;
    pool->activeCount = 0;
}

int DecumaWord_AddStrokeToPool(StrokePool *pool, const void *pts, int n, int f8c, int a4, int a5, int a6) {
    StrokeBuf *b = DecumaWord_AllocStrokeBuf(pool);
    DecumaWord_ResampleStrokeArcLen(pts, n, b, 32, a4, a5, a6);
    DecumaWord_ComputeStrokeBounds(b, 0);
    b->f8c = f8c;
    return b->id;
}

void DecumaWord_FreeStrokeBuf(StrokePool *pool, int id) {
    StrokeBuf *b = DecumaWord_FindStrokeBuf(pool, id);
    b->id = 0;
    pool->activeCount--;
}

void DecumaWord_FillCharBlock(StrokePool *pool, CharBlock *blk, const int *ids, int count) {
    int i;
    memset(blk, 0, 0x28);
    blk->count = (u8)count;
    for (i = 0; i < count; i++) {
        blk->strokes[i] = DecumaWord_FindStrokeBuf(pool, ids[i]);
    }
}

StrokeBuf *DecumaWord_FindStrokeBuf(StrokePool *pool, int id) {
    StrokeBuf *end = &pool->bufs[18];
    StrokeBuf *b = pool->bufs;
    while (b != end && b->id != id) {
        b++;
    }
    if (end == b) {
        return 0;
    }
    return b;
}

StrokeBuf *DecumaWord_AllocStrokeBuf(StrokePool *pool) {
    StrokeBuf *b = pool->bufs;
    while (b->id != 0) {
        b++;
    }
    pool->nextId++;
    b->id = pool->nextId;
    pool->activeCount++;
    return b;
}

void DecumaWord_ComputeStrokeBounds(StrokeBuf *buf, const s16 *weights) {
    int wSum = 0;
    int sumX = 0;
    int sumY = 0;
    int minX = 0x7fff;
    int maxX = -0x8000;
    int minY = 0x7fff;
    int maxY = -0x8000;
    u32 i;
    for (i = 0; i < 32; i++) {
        int x, y;
        if (weights != 0) {
            if (*weights == 0) {
                weights++;
                continue;
            }
            wSum += *weights;
            weights++;
        } else {
            wSum++;
        }
        x = buf->pts[i].x;
        y = buf->pts[i].y;
        if (x < minX) {
            minX = x;
            buf->minXIdx = (u8)i;
        }
        if (x > maxX) {
            buf->maxXIdx = (u8)i;
            maxX = x;
        }
        if (y < minY) {
            buf->minYIdx = (u8)i;
            minY = y;
        }
        sumX += x;
        sumY += y;
        if (y > maxY) {
            maxY = y;
            buf->maxYIdx = (u8)i;
        }
    }
    buf->sumX = sumX;
    buf->sumY = sumY;
    buf->weightSum = wSum;
}

extern const char SDK_VersionStr_DecumaSc[];

int Decuma_BeginSession(RecogCtx *ctx, void *dict, Mask64 mask) {
    void *end = (u8 *)ctx + sizeof(RecogCtx);
    int err;
    OSi_ReferSymbol((void *)SDK_VersionStr_DecumaSc);
    if (ctx == 0) {
        return 2;
    }
    memset(ctx, 0, sizeof(RecogCtx));
    ctx->endPtr = end;
    err = DecumaWord_InitConfig(ctx->sub94bc, dict, mask);
    if (err != 0) {
        return err;
    }
    DecumaWord_ClearSessionCache(ctx);
    ctx->freeList = DecumaWord_InitRecogNodePool((RecogNode *)ctx, 300);
    ctx->curNode = DecumaWord_AllocRecogNode(&ctx->freeList);
    ctx->f94ac = 0;
    ctx->f94b0 = 0;
    ctx->f94aa = 0;
    ctx->f94b4 = 0;
    ctx->f94b8 = 1;
    return 0;
}

int Decuma_EndSession(RecogCtx *ctx) {
    int err = DecumaWord_ValidateSession(ctx);
    if (err == 0) {
        memset(ctx, 0, sizeof(RecogCtx));
    }
    return err;
}

int Decuma_ClearSession(RecogCtx *ctx) {
    int err = DecumaWord_FinalizeRecognition(ctx, 0, 0, 0);
    if (err == 0) {
        int i;
        CharBlock *blk;
        DecumaWord_ClearCommittedNodes(ctx);
        blk = ctx->curNode->block;
        if (blk != 0) {
            for (i = 0; i < blk->count; i++) {
                DecumaWord_FreeStrokeBuf(&ctx->strokePool, blk->strokes[i]->id);
            }
            ctx->curNode->block = 0;
        }
        memset(ctx->curNode, 0, sizeof(RecogNode));
        DecumaWord_ResetStrokePool(&ctx->strokePool);
        DecumaWord_ClearCacheTable(ctx->sub3e90);
    }
    return err;
}
