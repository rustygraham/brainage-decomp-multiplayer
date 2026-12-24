typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 data[0x4c];
} CandSlot;

typedef struct {
    void *strokes[6];
    u8 count;
    u8 pad19[0xf];
    u8 numCands;
    u8 pad29[7];
    CandSlot cands[2];
} CacheEntry;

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
    u8 pad0[0x3e88];
    int f3e88;
    u8 pad3e8c[0x94a4 - 0x3e8c];
    RecogNode *curNode;
} RecogCtx;

extern int DecumaWord_NodeFormatSymbol(u16 *dst, const RecogNode *n, int max, int withPrefix, int useAlt);
extern void DecumaWord_PushCommittedNode(RecogCtx *ctx, RecogNode *node);
extern void DecumaWord_PruneOtherChildren(RecogCtx *ctx, RecogNode *node, RecogNode *keep);
extern void DecumaWord_EvalBestPath(RecogNode *node, int *outScore, int *outCount, int targetId, int strict);

RecogNode *DecumaWord_GetBestLeafNode(RecogNode *node) {
    while (node->numChildren != 0) {
        node = node->children[node->bestChild];
    }
    return node;
}

void DecumaWord_AdvanceBestRoot(RecogCtx *ctx) {
    RecogNode *node = ctx->curNode;
    DecumaWord_EvalBestPath(node, 0, 0, ctx->f3e88, 0);
    DecumaWord_PushCommittedNode(ctx, node);
    DecumaWord_PruneOtherChildren(ctx, node, node->children[node->bestChild]);
    ctx->curNode = node->children[node->bestChild];
}

void DecumaWord_CommitBestPathNodes(RecogCtx *ctx, int count) {
    RecogNode *next;
    RecogNode *node = ctx->curNode;
    int i;
    for (i = 0; i < count - 1; i++) {
        next = node->children[node->bestChild];
        DecumaWord_PruneOtherChildren(ctx, node, next);
        DecumaWord_PushCommittedNode(ctx, node);
        node = next;
    }
    ctx->curNode = node;
}

int DecumaWord_FormatBestPath(const RecogNode *node, int count, u16 *dst, int maxLen) {
    int i;
    int total = 0;
    for (i = 0; i < count - 1; i++) {
        node = node->children[node->bestChild];
        total += DecumaWord_NodeFormatSymbol(dst + total, node, maxLen - total, 1, 0);
    }
    if (total < maxLen) {
        dst[total] = 0;
    }
    return total;
}
