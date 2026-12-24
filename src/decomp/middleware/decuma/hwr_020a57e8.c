typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

typedef struct RecogNode {
    struct RecogNode *children[4];
    u8 pad10[0x16];
    u8 childCount;
    u8 pad27;
    u8 flags;
    u8 depth;
} RecogNode;

typedef struct {
    u8 pad00[0x2a];
    s16 scores[1];
} CacheEntry;

typedef struct {
    u8 data[0x4c];
} CandSlot;

typedef struct {
    u32 flags;
    u8 pad04[0x0c];
    s16 a;
    s16 b;
} HwrConfig;

typedef struct {
    u8 pad0000[0x94bc];
    HwrConfig cfg;
} RecogCtx;

extern int DecumaWord_NodeGetTotalScore(const RecogNode *n);
extern CacheEntry *DecumaWord_CacheGetOrRecognize(RecogCtx *ctx, CandSlot **outCands, s32 *outNum, u32 id, s32 n);
extern int DecumaWord_IsSmallDotBlock(const RecogNode *node, const CacheEntry *blk, const RecogCtx *ctx);
extern int DecumaWord_CandIsDotSymbol(const CandSlot *slot, const HwrConfig *cfg);
extern int DecumaWord_AddChildCandidate(RecogCtx *ctx, RecogNode *parent, CacheEntry *blk, u8 slotIdx, s32 flag1, s32 flag2, s32 flag3);
extern void DecumaWord_InitCandSlotOrder(RecogNode *node, CandSlot *cands, s32 *candCount, u8 *arr1, s32 *arr2);
extern int DecumaWord_CandIsLowerCase(const CandSlot *slot);
extern int DecumaWord_CandIsUpperCase(const CandSlot *slot);
extern int DecumaWord_CandIsDualCase(const CandSlot *slot);
extern void DecumaWord_SelectSecondCandCases(const CandSlot *cands, s32 count, s32 *outA, s32 *outB);
extern void DecumaWord_UpdateNodeMaxDepth(RecogNode *node, s32 depth);

s32 DecumaWord_ExpandNodeCandidates(RecogCtx *ctx, RecogNode *node, u32 startIdx, u32 endIdx) {
    s32 maxLen;
    CacheEntry *blk;
    s32 depth;
    s32 hasGood;
    s32 ret;

    maxLen = (s32)(endIdx - startIdx) + 1;
    if (maxLen >= 6) {
        maxLen = 6;
    }

    hasGood = 0;
    ret = 0;
    for (depth = node->depth + 1; depth <= maxLen && ret == 0; depth++) {
        u8 slotIdx[2];
        CandSlot *cands;
        s32 candCount;
        s32 flagVal[2];
        s32 outA;
        s32 outB;
        s32 skipFlag;

        if (node->flags & 1) {
            break;
        }

        blk = DecumaWord_CacheGetOrRecognize(ctx, &cands, &candCount, startIdx, depth);
        skipFlag = 0;
        if (ctx->cfg.flags & 0x0018e0a0) {
            if (DecumaWord_IsSmallDotBlock(node, blk, ctx) != 0) {
                if (candCount == 0 || DecumaWord_CandIsDotSymbol(cands, &ctx->cfg) == 0) {
                    skipFlag = 1;
                }
            }
        }

        if (depth == 6) {
            hasGood = 0;
        } else if (depth < 3 && candCount > 0) {
            hasGood = 1;
        } else {
            s32 i;
            for (i = 0; i < candCount; i++) {
                if (blk->scores[i] < 100) {
                    hasGood = 1;
                }
            }
        }

        if (hasGood == 0) {
            node->flags |= 1;
        }

        if (candCount != 0) {
            if (skipFlag != 0) {
                DecumaWord_AddChildCandidate(ctx, node, blk, 0, 0, 1, 0);
            } else {
                DecumaWord_InitCandSlotOrder(node, cands, &candCount, slotIdx, flagVal);
                if (DecumaWord_CandIsLowerCase(&cands[slotIdx[0]]) != 0) {
                    ret = DecumaWord_AddChildCandidate(ctx, node, blk, slotIdx[0], 0, 0, flagVal[0]);
                } else if (DecumaWord_CandIsUpperCase(&cands[slotIdx[0]]) != 0) {
                    ret = DecumaWord_AddChildCandidate(ctx, node, blk, slotIdx[0], 1, 0, flagVal[0]);
                } else if (DecumaWord_CandIsDualCase(&cands[slotIdx[0]]) != 0) {
                    DecumaWord_AddChildCandidate(ctx, node, blk, slotIdx[0], 0, 0, flagVal[0]);
                    ret = DecumaWord_AddChildCandidate(ctx, node, blk, slotIdx[0], 1, 0, 0);
                }

                if (ctx->cfg.a == ctx->cfg.b) {
                    DecumaWord_SelectSecondCandCases(cands, candCount, &outA, &outB);
                    if (outA != 0) {
                        ret = DecumaWord_AddChildCandidate(ctx, node, blk, slotIdx[1], 0, 0, flagVal[1]);
                    }
                    if (outB != 0) {
                        ret = DecumaWord_AddChildCandidate(ctx, node, blk, slotIdx[1], 1, 0, flagVal[1]);
                    }
                }
            }

            if (ret == 0) {
                DecumaWord_UpdateNodeMaxDepth(node, depth);
            }
        }
    }

    return ret;
}
