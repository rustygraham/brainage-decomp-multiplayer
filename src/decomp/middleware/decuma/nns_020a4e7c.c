typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed short s16;
typedef signed int s32;

typedef struct {
    u8 raw[0x4c];
} CandSlot;

typedef struct {
    CandSlot *slot;
    s32 num;
} HwrCandList;

typedef struct {
    u8 pad0[0x18];
    u8 f18;
    u8 pad19[0x0f];
    u8 f28;
    u8 pad29;
    s16 scores[2];
    u8 pad2e[2];
    CandSlot cands[2];
} CharBlock;

typedef struct {
    u8 raw[0x1c];
} TmpBlock;

typedef struct {
    u8 pad0[0x33d8];
    u8 pool[0x60dc];
    s32 f94b4;
    u8 pad94b8[4];
    u8 cfg[0x20];
    void *workBuf;
} RecogCtx;

extern int DecumaWord_CacheHasEntry(const RecogCtx *ctx, u32 id, int n);
extern CandSlot *DecumaWord_CacheLookupCands(RecogCtx *ctx, int *outNum, u32 id, int n);
extern void DecumaWord_FillCharBlock(void *pool, CharBlock *blk, const int *ids, int count);
extern void DecumaWord_ComputeBlockBounds(CharBlock *blk);
extern int DecumaWord_IsSplitWideBlock(const CharBlock *blk, const RecogCtx *ctx);
extern void DecumaWord_CopyBlockStrokes(TmpBlock *dst, const CharBlock *src);
extern s32 DecumaWord_RecognizeStrokeBlock(CandSlot *items, s32 maxItems, const void *cfg, const TmpBlock *blk, HwrCandList *prev, void *workBuf);
extern void DecumaWord_InitFallbackCand(const void *cfg, CandSlot *slot, const u16 *str);
extern void DecumaWord_GetBlockBBox(const CharBlock *blk, int count, s16 *outMinX, s16 *outMaxX, s16 *outMinY, s16 *outMaxY);
extern int DecumaWord_HasDisconnectedStrokes(const CharBlock *ce);
extern const u16 *DecumaWord_CandGetSymbolStr(const CandSlot *slot);
extern s16 DecumaWord_CandGetTotalScore(const CandSlot *slot);
extern u16 data_020c84d0[];

void DecumaWord_RecognizeBlock(RecogCtx *ctx, CharBlock *blk, u32 startId, s32 count) {
    s32 ids[6];
    HwrCandList prev[2];
    HwrCandList *pPrev = prev;
    TmpBlock tmpBlk;
    s32 penalty = 0;
    s32 i;
    s32 j;
    s32 num;

    for (i = 0; i < count; i++) {
        ids[i] = (s32)(startId + i);
    }

    for (j = 1; j <= 2; j++) {
        if (DecumaWord_CacheHasEntry(ctx, startId, count - j) != 0) {
            num = 0;
            pPrev[j - 1].slot = DecumaWord_CacheLookupCands(ctx, &num, startId, count - j);
            pPrev[j - 1].num = num;
        } else {
            pPrev[j - 1].num = -1;
        }
    }

    DecumaWord_FillCharBlock(ctx->pool, blk, ids, count);
    DecumaWord_ComputeBlockBounds(blk);
    if (DecumaWord_IsSplitWideBlock(blk, ctx) != 0) {
        blk->f28 = 0;
        return;
    }

    DecumaWord_CopyBlockStrokes(&tmpBlk, blk);
    blk->f28 = (u8)DecumaWord_RecognizeStrokeBlock(blk->cands, 2, ctx->cfg, &tmpBlk, pPrev, ctx->workBuf);
    if (blk->f28 == 0 && count == 1) {
        DecumaWord_InitFallbackCand(ctx->cfg, blk->cands, data_020c84d0);
        blk->f28 = 1;
        penalty = 1000;
    }

    if (ctx->f94b4 != 0) {
        s16 minX;
        s16 maxX;
        DecumaWord_GetBlockBBox(blk, blk->f18, &minX, &maxX, 0, 0);
        if ((maxX - minX + 1) * 10 > ctx->f94b4 * 11) {
            penalty += 500;
        }
    }

    for (i = 0; i < blk->f28; i++) {
        CandSlot *pCand = &blk->cands[i];
        s16 *pScore = &blk->scores[i];
        *pScore = (s16)penalty;
        if (DecumaWord_HasDisconnectedStrokes(blk) != 0) {
            if (*DecumaWord_CandGetSymbolStr(pCand) != 0x22) {
                *pScore += DecumaWord_CandGetTotalScore(pCand);
            }
        }
    }
}
