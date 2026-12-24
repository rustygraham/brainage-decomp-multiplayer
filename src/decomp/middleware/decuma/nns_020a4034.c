typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed short s16;
typedef signed int s32;

typedef struct {
    u8 pad0[0x0c];
    s32 f0c;
} RecogNode;

typedef struct {
    s32 n;
    const void *pts;
} StrokeIn;

typedef struct {
    u8 pad0[0x33d8];
    u8 pool[0xab0];
    s32 f3e88;
    u8 pad3e8c[0x5618];
    RecogNode *f94a4;
    s16 f94a8;
    u16 f94aa;
    s32 f94ac;
    s32 f94b0;
} HwrSession;

extern s32 DecumaWord_ValidateSession(HwrSession *s);
extern void DecumaWord_ClearCommittedNodes(HwrSession *s);
extern void DecumaWord_EvalBestPath(RecogNode *node, int *outScore, int *outCount, int targetId, int strict);
extern void DecumaWord_PruneShorterBranches(HwrSession *s, RecogNode *node);
extern RecogNode *DecumaWord_GetBestLeafNode(RecogNode *node);
extern int DecumaWord_NodeGetLastStrokeId(const RecogNode *n);
extern void DecumaWord_AdvanceBestRoot(HwrSession *ctx);
extern int DecumaWord_BuildSearchTree(HwrSession *ctx, RecogNode *node, int a2, int a3, int depth);
extern void DecumaWord_CommitBestPathNodes(HwrSession *ctx, int count);
extern s32 DecumaWord_FormatCommittedString(HwrSession *s, u16 *buf, s32 cap);
extern int DecumaWord_AddStrokeToPool(void *pool, const void *pts, int n, int f8c, int a4, int a5, int a6);
extern void DecumaWord_CommitFinalizedPrefix(HwrSession *ctx);
extern int DecumaWord_FormatBestPath(const RecogNode *node, int count, u16 *dst, int maxLen);
extern void *DecumaWord_FindStrokeBuf(void *pool, int id);
extern s32 DecumaWord_CheckStrokeSpan(void *b);

s32 Decuma_AddStrokeAndRecognize(HwrSession *s, StrokeIn *in, s32 a2, u16 *outBuf1, s32 outCap1, s32 *outCount1, u16 *outBuf2, s32 outCap2, s32 *outCount2) {
    s32 count1 = 0;
    s32 count2 = 0;
    s32 ret;
    s32 nodeCount;

    ret = DecumaWord_ValidateSession(s);
    if (ret == 0 && in->pts == 0) {
        ret = 8;
    }

    if (ret == 0) {
        s32 nextId;
        s32 strokeId;

        DecumaWord_ClearCommittedNodes(s);
        nextId = DecumaWord_NodeGetLastStrokeId(s->f94a4) + 1;
        strokeId = DecumaWord_AddStrokeToPool(s->pool, in->pts, in->n, a2, s->f94ac, s->f94b0, s->f94aa);
        while (DecumaWord_BuildSearchTree(s, s->f94a4, nextId, strokeId, 6) != 0) {
            DecumaWord_AdvanceBestRoot(s);
            nextId = DecumaWord_NodeGetLastStrokeId(s->f94a4) + 1;
        }
        DecumaWord_EvalBestPath(s->f94a4, 0, &nodeCount, strokeId, 1);
        DecumaWord_PruneShorterBranches(s, s->f94a4);
        DecumaWord_CommitFinalizedPrefix(s);
        count2 = nodeCount - s->f94a8 - 1;
        if (outBuf1 != 0) {
            DecumaWord_FormatCommittedString(s, outBuf1, outCap1);
        }
        count1 = s->f94a8;
        if (outBuf2 != 0) {
            DecumaWord_FormatBestPath(s->f94a4, count2 + 1, outBuf2, outCap2);
        }
        ret = DecumaWord_CheckStrokeSpan(DecumaWord_FindStrokeBuf(s->pool, strokeId));
    } else {
        if (outBuf1 != 0) {
            *outBuf1 = 0;
        }
        if (outBuf2 != 0) {
            *outBuf2 = 0;
        }
    }

    if (outCount1 != 0) {
        *outCount1 = count1;
    }
    if (outCount2 != 0) {
        *outCount2 = count2;
    }
    return ret;
}

s32 DecumaWord_FinalizeRecognition(HwrSession *s, u16 *outBuf, s32 outCap, s32 *outCount) {
    s32 count = 0;
    s32 ret;
    s32 nodeCount;

    ret = DecumaWord_ValidateSession(s);
    if (ret == 0) {
        RecogNode *root = s->f94a4;
        RecogNode *leaf;

        DecumaWord_ClearCommittedNodes(s);
        DecumaWord_EvalBestPath(root, 0, &nodeCount, s->f3e88, 0);
        DecumaWord_PruneShorterBranches(s, s->f94a4);
        leaf = DecumaWord_GetBestLeafNode(root);
        if (leaf->f0c != 0) {
            while (s->f3e88 != DecumaWord_NodeGetLastStrokeId(leaf)) {
                RecogNode *cur;
                DecumaWord_AdvanceBestRoot(s);
                cur = s->f94a4;
                DecumaWord_BuildSearchTree(s, cur, DecumaWord_NodeGetLastStrokeId(cur) + 1, s->f3e88, 6);
                DecumaWord_EvalBestPath(cur, 0, &nodeCount, s->f3e88, 0);
                DecumaWord_PruneShorterBranches(s, s->f94a4);
                leaf = DecumaWord_GetBestLeafNode(cur);
            }
        }
        DecumaWord_CommitBestPathNodes(s, nodeCount);
        if (outBuf != 0) {
            DecumaWord_FormatCommittedString(s, outBuf, outCap);
        }
        count = s->f94a8;
    } else {
        if (outBuf != 0) {
            *outBuf = 0;
        }
    }

    if (outCount != 0) {
        *outCount = count;
    }
    return ret;
}
