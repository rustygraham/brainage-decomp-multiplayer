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
    void *mainDict;
    u8 *subDict;
    u8 *f8;
    s16 fc;
    u8 fe;
    s8 ff;
    u8 f10;
    u8 pad11;
    s16 f12;
    s16 f14;
    u16 pad16;
    u8 *f18;
    void *f1c;
} HwrIter;

typedef struct {
    HwrIter it;
    s16 score;
    s16 penalty;
    const u16 *str;
    u8 metrics[0x1a];
    u8 f42[6];
    int mode;
} CandSlot;

typedef struct {
    StrokeBuf *strokes[6];
    u8 count;
    u8 pad19[0xf];
    u8 numCands;
    u8 pad29[7];
    CandSlot cands[2];
} CacheEntry;

typedef struct {
    CacheEntry entries[18][6];
    u32 ids[18][6];
} CacheTable;

typedef struct RecogNode {
    struct RecogNode *children[3];
    CacheEntry *block;
    u8 slotIdx;
    u8 pad11[0xd];
    s16 f1e;
    s16 f20;
    s16 f22;
    u16 f24;
    u8 numChildren;
    u8 bestChild;
    u8 flags;
    u8 depth;
    u16 pad2a;
} RecogNode;

typedef struct {
    u8 pad0[0x3390];
    int ids3390[18];
    u8 pad33d8[0x3e90 - 0x33d8];
    CacheTable cache;
    RecogNode *freeList;
    RecogNode *curNode;
    s16 f94a8;
    s16 f94aa;
    u8 pad94ac[0x20];
    s16 f94cc;
    s16 f94ce;
} RecogCtx;

typedef struct {
    u8 pad0[0x10];
    s16 f10;
    s16 f12;
    void *dict;
    const u32 *extra18;
    const u32 *extra1c;
} HwrConfig;

typedef struct {
    u8 f0;
    u8 pad1;
    u16 f2;
} SubEntry4;

extern void *memset(void *dst, int val, csize size);
extern CandSlot *DecumaWord_NodeGetCandSlot(const RecogNode *n);
extern const char *DecumaWord_NodeGetStrokeOrder(const RecogNode *n);
extern const u16 *DecumaWord_NodeGetSymbolStr(const RecogNode *n);
extern int DecumaWord_NodeGetTotalScore(const RecogNode *n);
extern void DecumaWord_FreeRecogNode(RecogNode **pp, RecogNode *node);
extern RecogNode *DecumaWord_AllocRecogNode(RecogNode **pp);
extern void DecumaWord_RecognizeBlock(RecogCtx *ctx, CacheEntry *entry, u32 id, int n);
extern int DecumaWord_CacheHasEntry(const RecogCtx *ctx, u32 id, int n);
extern void DecumaWord_GetBlockBBox(const CacheEntry *blk, int count, s16 *outMinX, s16 *outMaxX, s16 *outMinY, s16 *outMaxY);
extern void DecumaWord_FreeNodeSubtree(RecogCtx *ctx, RecogNode *node);
extern int DecumaWord_FindWorstChildIdx(const RecogNode *node);
extern void DecumaWord_ScoreNodeTransition(RecogNode *parent, RecogNode *child, RecogCtx *ctx);
extern int DecumaWord_DoesStrokeOverlapBlock(CacheEntry *parentBlk, StrokeBuf *firstStroke, const char *s1, const u16 *s2);
extern int DecumaWord_CandGetRefScale(const CandSlot *slot);
extern int DecumaWord_ApproxHypotInt(int dx, int dy);
extern void DecumaWord_InitIdentityTransform(void *p);
extern int DecumaWord_ValidateDict(const void *dict);
extern u8 *DecumaWord_GetSubDict(const void *dict);
extern u16 DecumaWord_IterGetAnglePeriod(const CandSlot *slot);
extern SubEntry4 *DecumaWord_SubDictGetDotStartTable(const u8 *sub);
extern u8 *DecumaWord_IterGetMainRec(const CandSlot *slot);
extern int DecumaWord_IterGetSizeConstraint(const CandSlot *slot);
extern int DecumaWord_IterGetTemplateYBounds(const CandSlot *slot);
extern void DecumaWord_IterInitDefault(const void *dict, CandSlot *slot);
extern int DecumaWord_IsValidCategoryTable(const u32 *p);
extern int DecumaWord_IsValidUserDict(const u32 *p);

void DecumaWord_PruneOtherChildren(RecogCtx *ctx, RecogNode *node, RecogNode *keep) {
    int i;
    for (i = 0; i < node->numChildren; i++) {
        if (node->children[i] != 0 && node->children[i] != keep) {
            DecumaWord_FreeNodeSubtree(ctx, node->children[i]);
            node->children[i] = 0;
        }
    }
}

int DecumaWord_AddChildCandidate(RecogCtx *ctx, RecogNode *parent, CacheEntry *blk, u8 slotIdx, int flag2, int flag4, int unusedFlag) {
    RecogNode *child;
    (void)unusedFlag;
    if (ctx->freeList == 0) {
        return 1;
    }
    child = DecumaWord_AllocRecogNode(&ctx->freeList);
    child->block = blk;
    child->slotIdx = slotIdx;
    if (flag2 != 0) {
        child->flags |= 2;
    }
    if (flag4 != 0) {
        child->flags |= 4;
    }
    DecumaWord_ScoreNodeTransition(parent, child, ctx);
    if (parent->block != 0 && child->block->count == 1) {
        const char *s1 = DecumaWord_NodeGetStrokeOrder(parent);
        const u16 *s2 = DecumaWord_NodeGetSymbolStr(parent);
        if (DecumaWord_DoesStrokeOverlapBlock(parent->block, child->block->strokes[0], s1, s2) != 0) {
            parent->f22 += 200;
        }
    }
    if (parent->numChildren < 3) {
        parent->children[parent->numChildren++] = child;
    } else {
        int worst = DecumaWord_FindWorstChildIdx(parent);
        if (DecumaWord_NodeGetTotalScore(child) < DecumaWord_NodeGetTotalScore(parent->children[worst])) {
            DecumaWord_FreeNodeSubtree(ctx, parent->children[worst]);
            parent->children[worst] = child;
        } else {
            DecumaWord_FreeNodeSubtree(ctx, child);
        }
    }
    return 0;
}

int DecumaWord_FindWorstChildIdx(const RecogNode *node) {
    int bestScore = (int)0x80000000;
    int i;
    int bestIdx = 0;
    for (i = 0; i < node->numChildren; i++) {
        int sc = (node->children[i] != 0) ? DecumaWord_NodeGetTotalScore(node->children[i]) : (int)0x80000000;
        if (sc > bestScore) {
            bestScore = sc;
            bestIdx = i;
        }
    }
    return bestIdx;
}

void DecumaWord_FreeNodeSubtree(RecogCtx *ctx, RecogNode *node) {
    int i;
    for (i = 0; i < node->numChildren; i++) {
        if (node->children[i] != 0) {
            DecumaWord_FreeNodeSubtree(ctx, node->children[i]);
        }
    }
    DecumaWord_FreeRecogNode(&ctx->freeList, node);
}

void DecumaWord_UpdateNodeMaxDepth(RecogNode *node, int depth) {
    if (depth > node->depth) {
        node->depth = (u8)depth;
    }
}

int DecumaWord_GetBestLeafStrokeCount(const RecogNode *node) {
    while (node->numChildren != 0) {
        node = node->children[node->bestChild];
    }
    return node->block->count;
}

void DecumaWord_PushCommittedNode(RecogCtx *ctx, int id) {
    if ((u32)ctx->f94a8 < 18) {
        ctx->ids3390[ctx->f94a8] = id;
        ctx->f94a8++;
    }
}

int DecumaWord_IsSmallDotBlock(const RecogNode *node, const CacheEntry *blk, const RecogCtx *ctx) {
    s16 y0, y1, x0, x1;
    if (ctx->f94cc == ctx->f94ce && (node->f20 & 8) && blk->count == 1) {
        int limit = (DecumaWord_CandGetRefScale(DecumaWord_NodeGetCandSlot(node)) << 9) / 2;
        int w;
        DecumaWord_GetBlockBBox(blk, blk->count, &x0, &x1, &y0, &y1);
        w = (node->f1e > 1) ? node->f1e : 1;
        return w * DecumaWord_ApproxHypotInt(x1 - x0 + 1, y1 - y0 + 1) <= limit;
    }
    return 0;
}

void DecumaWord_ClearSessionCache(RecogCtx *ctx) {
    memset(ctx->cache.ids, 0, sizeof(ctx->cache.ids));
}

void DecumaWord_ClearCacheTable(CacheTable *tbl) {
    memset(tbl->ids, 0, sizeof(tbl->ids));
}

CandSlot *DecumaWord_CacheLookupCands(RecogCtx *ctx, int *outNum, u32 id, int n) {
    CacheEntry *entry;
    if (DecumaWord_CacheHasEntry(ctx, id, n) == 0) {
        *outNum = 0;
        return 0;
    }
    entry = &ctx->cache.entries[(id - 1) % 18][n - 1];
    *outNum = entry->numCands;
    return entry->cands;
}

CacheEntry *DecumaWord_CacheGetOrRecognize(RecogCtx *ctx, CandSlot **outCands, int *outNum, u32 id, int n) {
    u32 row = (id - 1) % 18;
    int col = n - 1;
    CacheEntry *entry = &ctx->cache.entries[row][col];
    if (DecumaWord_CacheHasEntry(ctx, id, n) == 0) {
        DecumaWord_RecognizeBlock(ctx, entry, id, n);
        ctx->cache.ids[row][col] = id;
    }
    *outNum = entry->numCands;
    *outCands = entry->cands;
    return entry;
}

void DecumaWord_GetBlockBBox(const CacheEntry *blk, int count, s16 *outMinX, s16 *outMaxX, s16 *outMinY, s16 *outMaxY) {
    int i;
    int minX = 0x7fff;
    int maxX = -0x8000;
    int minY = 0x7fff;
    int maxY = -0x8000;
    for (i = 0; i < count; i++) {
        StrokeBuf *st = blk->strokes[i];
        s16 v;
        v = st->pts[st->minXIdx].x;
        if (v < minX) minX = v;
        v = st->pts[st->maxXIdx].x;
        if (v > maxX) maxX = v;
        v = st->pts[st->minYIdx].y;
        if (v < minY) minY = v;
        v = st->pts[st->maxYIdx].y;
        if (v > maxY) maxY = v;
    }
    if (outMinX != 0) *outMinX = (s16)minX;
    if (outMaxX != 0) *outMaxX = (s16)maxX;
    if (outMinY != 0) *outMinY = (s16)minY;
    if (outMaxY != 0) *outMaxY = (s16)maxY;
}

int DecumaWord_CacheHasEntry(const RecogCtx *ctx, u32 id, int n) {
    u32 row = (id - 1) % 18;
    return ctx->cache.ids[row][n - 1] == id;
}
