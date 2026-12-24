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

typedef struct {
    u16 v[2];
} U16Arr2;

typedef struct {
    u16 v[5];
} U16Arr5;

typedef struct {
    u16 v[15];
} U16Arr15;

extern const U16Arr2 data_020d2acc;
extern const U16Arr5 data_020d2ad0;
extern const U16Arr5 data_020d2adc;
extern const U16Arr15 data_020d2ae8;

extern int DecumaWord_NodeGetLastStrokeId(const RecogNode *n);
extern int DecumaWord_NodeGetTotalScore(const RecogNode *n);
extern int DecumaWord_NodeGetStrokeCount(const RecogNode *n);
extern void DecumaWord_PushCommittedNode(RecogCtx *ctx, RecogNode *node);
extern int DecumaWord_GetBestLeafStrokeCount(const RecogNode *node);
extern void DecumaWord_PruneOtherChildren(RecogCtx *ctx, RecogNode *node, RecogNode *keep);
extern int DecumaWord_GetTopChildIndices(RecogNode *node, int max, int *outIndices);
extern int DecumaWord_ExpandNodeCandidates(RecogCtx *ctx, RecogNode *node, int a2, int a3);
extern int DecumaWord_DoesStrokeOverlapBlock(const CacheEntry *blk, void *stroke, const char *s1, const u16 *s2);
extern int DecumaWord_CandGetRefScale(const CandSlot *slot);
extern void DecumaWord_CandGetTemplateYBounds(const CandSlot *slot, s8 *outA, s8 *outB);
extern void DecumaWord_CandGetCaseScaleRatio(const CandSlot *slot, s8 *outA, s8 *outB);
extern void DecumaWord_CandGetCaseYOffset(const CandSlot *slot, s8 *out);
extern int DecumaWord_CandIsDualCase(const CandSlot *slot);
extern int DecumaWord_CandIsUpperCase(const CandSlot *slot);
extern int DecumaWord_CandIsLowerCase(const CandSlot *slot);
extern s16 DecumaWord_CandGetTotalScore(const CandSlot *slot);
extern int DecumaWord_StrLenU16(const u16 *s);

static inline int abs_i(int x) {
    return (x >= 0) ? x : -x;
}

int DecumaWord_CheckAdjacentOverlapRule(const u16 *s1, const CacheEntry *blk1, const u16 *s2, const CacheEntry *blk2, const char *arg4) {
    U16Arr5 a0 = data_020d2adc;
    U16Arr2 a1 = data_020d2acc;
    U16Arr15 b0 = data_020d2ae8;
    U16Arr5 b1 = data_020d2ad0;
    const u16 *t1[2];
    const u16 *t2[2];
    u32 i;

    t1[0] = a0.v;
    t1[1] = a1.v;
    t2[0] = b0.v;
    t2[1] = b1.v;

    if (blk1->count != 1 || blk2->count > 2 || DecumaWord_StrLenU16(s1) > 1 || DecumaWord_StrLenU16(s2) > 1) {
        return 0;
    }

    for (i = 0; i < 2; i++) {
        const u16 *p1 = t1[i];
        while (*p1 != 0 && *p1 != s1[0]) {
            p1++;
        }
        if (*p1 != 0) {
            const u16 *p2 = t2[i];
            while (*p2 != 0 && *p2 != s2[0]) {
                p2++;
            }
            if (*p2 != 0) {
                int j;
                for (j = 0; j < blk2->count; j++) {
                    if (DecumaWord_DoesStrokeOverlapBlock(blk1, blk2->strokes[j], arg4, s1) != 0) {
                        return 1;
                    }
                }
                return 0;
            }
        }
    }
    return 0;
}

void DecumaWord_SelectSecondCandCases(const CandSlot *cands, int count, int *outA, int *outB) {
    int sz = DecumaWord_CandGetRefScale(&cands[0]);
    const CandSlot *c1 = &cands[1];
    int half = sz / 2;
    s8 a0, b0, a1, b1, num, den, off;
    s8 y0, y1;
    s16 h0, sh0, h1, sh1;
    s8 sb0, sb1;

    *outA = 0;
    *outB = 0;
    {
        int dscore = DecumaWord_CandGetTotalScore(c1) - DecumaWord_CandGetTotalScore(&cands[0]);
        if (count < 1 || abs_i(dscore) >= 70) {
            return;
        }
    }

    DecumaWord_CandGetTemplateYBounds(&cands[0], &a0, &b0);
    DecumaWord_CandGetTemplateYBounds(c1, &a1, &b1);

    DecumaWord_CandGetCaseScaleRatio(&cands[0], &num, &den);
    DecumaWord_CandGetCaseYOffset(&cands[0], &off);
    y0 = b0;
    h0 = (s16)(y0 - a0);
    sh0 = (s16)((num * h0) / den);
    sb0 = (s8)((y0 * num) / den + sz * off);

    DecumaWord_CandGetCaseScaleRatio(c1, &num, &den);
    DecumaWord_CandGetCaseYOffset(c1, &off);
    y1 = b1;
    h1 = (s16)(y1 - a1);
    sh1 = (s16)((num * h1) / den);
    sb1 = (s8)((y1 * num) / den + sz * off);

    if (DecumaWord_CandIsLowerCase(c1) != 0 || DecumaWord_CandIsDualCase(c1) != 0) {
        *outA = 1;
        if (DecumaWord_CandIsLowerCase(&cands[0]) != 0 || DecumaWord_CandIsDualCase(&cands[0]) != 0) {
            if (abs_i(h0 - h1) <= half && abs_i(y0 - y1) <= half) {
                *outA = 0;
            }
        }
        if (DecumaWord_CandIsUpperCase(&cands[0]) != 0 || DecumaWord_CandIsDualCase(&cands[0]) != 0) {
            if (abs_i(sh0 - h1) <= half && abs_i(sb0 - y1) <= half) {
                *outA = 0;
            }
        }
    }

    if (DecumaWord_CandIsUpperCase(c1) != 0 || DecumaWord_CandIsDualCase(c1) != 0) {
        *outB = 1;
        if (DecumaWord_CandIsLowerCase(&cands[0]) != 0 || DecumaWord_CandIsDualCase(&cands[0]) != 0) {
            if (abs_i(h0 - sh1) <= half && abs_i(y0 - sb1) <= half) {
                *outB = 0;
            }
        }
        if (DecumaWord_CandIsUpperCase(&cands[0]) != 0 || DecumaWord_CandIsDualCase(&cands[0]) != 0) {
            if (abs_i(sh0 - sh1) <= half && abs_i(sb0 - sb1) <= half) {
                *outB = 0;
            }
        }
    }
}

int DecumaWord_BuildSearchTree(RecogCtx *ctx, RecogNode *node, int a2, int a3, int depth) {
    int i;
    RecogNode *child;
    int res;
    if (depth < 1) {
        return 0;
    }
    if (a2 > a3) {
        return 0;
    }
    res = DecumaWord_ExpandNodeCandidates(ctx, node, a2, a3);
    for (i = 0; i < node->numChildren && res == 0; i++) {
        child = node->children[i];
        {
            int nextA2 = a2 + DecumaWord_NodeGetStrokeCount(child);
            if (depth > 1 && nextA2 <= a3) {
                res = DecumaWord_BuildSearchTree(ctx, child, nextA2, a3, depth - 1);
            }
        }
    }
    return res;
}

void DecumaWord_CommitFinalizedPrefix(RecogCtx *ctx) {
    RecogNode *node = ctx->curNode;
    while ((node->flags & 1) && node->numChildren != 0) {
        RecogNode *next = node->children[node->bestChild];
        if ((next->flags & 1) == 0) {
            break;
        }
        DecumaWord_PushCommittedNode(ctx, node);
        DecumaWord_PruneOtherChildren(ctx, node, next);
        ctx->curNode = next;
        node = ctx->curNode;
    }
}

void DecumaWord_EvalBestPath(RecogNode *node, int *outScore, int *outCount, int targetId, int strict) {
    int indices[2];
    int prevBest = node->bestChild;
    int num = DecumaWord_GetTopChildIndices(node, 2, indices);
    if (num > 0) {
        int i;
        RecogNode *cur;
        int bestIdx = 0;
        int bestCnt = 0;
        int bestScore = 1;
        for (i = 0; i < num; i++) {
            int sc;
            int cnt;
            DecumaWord_EvalBestPath(node->children[indices[i]], &sc, &cnt, targetId, strict);
            if (sc * bestCnt < bestScore * cnt) {
                bestIdx = indices[i];
                bestScore = sc;
                bestCnt = cnt;
            }
        }
        if (node->children[bestIdx]->block->count < node->children[prevBest]->block->count &&
            DecumaWord_GetBestLeafStrokeCount(node->children[bestIdx]) == 1) {
            bestIdx = prevBest;
            bestCnt = 1;
            cur = node->children[prevBest];
            bestScore = DecumaWord_NodeGetTotalScore(cur);
            while (cur->numChildren != 0) {
                bestCnt++;
                cur = cur->children[cur->bestChild];
                bestScore += DecumaWord_NodeGetTotalScore(cur);
            }
        }
        node->bestChild = (u8)bestIdx;
        if (outScore != 0) {
            *outScore = bestScore + DecumaWord_NodeGetTotalScore(node);
        }
        if (outCount != 0) {
            *outCount = bestCnt + 1;
        }
    } else {
        if (outScore != 0) {
            if (targetId != DecumaWord_NodeGetLastStrokeId(node) && strict != 0) {
                *outScore = 10000;
            } else {
                *outScore = DecumaWord_NodeGetTotalScore(node);
            }
        }
        if (outCount != 0) {
            *outCount = 1;
        }
    }
}
