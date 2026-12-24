typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef int s32;

typedef struct {
    s16 x[32];
    s16 y[32];
    s16 dx[32];
    s16 dy[32];
} HwrStroke;

typedef struct {
    s32 pad00[3];
    s16 code_0c;
    u8 pad0e[0x12];
    s16 score0;
    s16 score1;
    u8 pad24[4];
    u8 sub_28[0x18];
    s8 f40;
    s8 f41;
    s8 stroke_idx;
    u8 pad43[9];
} HwrCand;

typedef struct {
    void *f00;
    u8 f04;
    u8 pad05[3];
    s32 f08;
    void **f0c;
    HwrCand *cands;
    HwrStroke **strokes;
    void *f18;
} HwrCtx;

typedef struct {
    s32 win;
    s32 f04;
} HwrRes;

extern int DecumaWord_OptimizeStrokeTrim(HwrCand *cand, void *f00, u8 f04, s32 a3, void **f0c, HwrStroke **strokes, s32 a6, s32 a7, s32 a8, s32 a9, void *f18);
extern void DecumaWord_ScoreMaskedMatch(s16 *score, void *sub28, HwrStroke **strokes, HwrCand *orig, void *f00, u8 f04, s8 *p_idx);

void DecumaWord_DisambigRule06_MaskedRescore(HwrCtx *ctx, HwrRes *res) {
    HwrCand local[2];
    s32 i;

    res->f04 = 0;
    res->win = 0;
    for (i = 0; i < 2; i++) {
        void *cands = ctx->cands;
        local[i] = ctx->cands[i];
        local[i].score1 = 0;
        DecumaWord_OptimizeStrokeTrim(&local[i], ctx->f00, ctx->f04, 0, ctx->f0c, ctx->strokes, 0, 0, 0, 0, ctx->f18);
        DecumaWord_ScoreMaskedMatch(&local[i].score0, local[i].sub_28, ctx->strokes, &((HwrCand *)cands)[i], ctx->f00, ctx->f04, &local[i].stroke_idx);
    }
    if (local[0].score0 + local[0].score1 > local[1].score0 + local[1].score1) {
        res->win = 1;
    }
}
