#include "portable_types.h"
typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef int s32;

typedef struct { s16 x[32]; s16 y[32]; s16 dx[32]; s16 dy[32]; } HwrStroke;
typedef struct {
    s32 pad00[3]; s16 code_0c; u8 pad0e[0x12]; s16 score0; s16 score1;
    u8 pad24[4]; u8 sub_28[0x18]; s8 f40; s8 f41; s8 stroke_idx; u8 pad43[9];
} HwrCand;
typedef struct {
    void *f00; u8 f04; u8 pad05[3]; s32 f08; void **f0c; HwrCand *cands; HwrStroke **strokes; void *f18;
} HwrCtx;
typedef struct { s32 win; s32 f04; } HwrRes;

extern void DecumaWord_WeightStrokeSet(HwrStroke **strokes, void *f00, u8 f04);
extern void DecumaWord_ResampleStrokeSubrange(HwrStroke *dst, void *src, s32 a2, s32 a3);
extern void DecumaWord_ScoreMaskedMatch(s16 *score, void *sub28, HwrStroke **strokes, void *orig, void *f00, u8 f04, s8 *p_idx);

#define MIN2(a, b) ((a) < (b) ? (a) : (b))
#define MAX2(a, b) ((a) > (b) ? (a) : (b))

void DecumaWord_DisambigRule08_CommonTrimScore(HwrCtx *ctx, HwrRes *res) {
    HwrCand local[2];
    s32 min40 = MAX2(MIN2(ctx->cands[0].f40, ctx->cands[1].f40), 0);
    s32 min41 = MAX2(MIN2(ctx->cands[0].f41, ctx->cands[1].f41), 0);
    s32 a0 = 0;
    s32 a1 = 0;
    s32 i;
    HwrCand *p = local;

    res->f04 = 0;
    res->win = 0;
    for (i = 0; i < 2; i++) {
        s32 sidx, v40, v41;
        local[i] = ctx->cands[i];
        local[i].score1 = (s16)a0;
        local[i].f40 = MIN2(local[i].f40, min40);
        local[i].f41 = MIN2(local[i].f41, min41);
        v40 = ((local[i].f40 << 7) + 15) / 31;
        v41 = ((local[i].f41 << 7) + 15) / 31;
        sidx = (local[i].stroke_idx < 0 ? -local[i].stroke_idx : local[i].stroke_idx) - 1;
        DecumaWord_ResampleStrokeSubrange(ctx->strokes[sidx], ctx->f0c[sidx], v40, 128 - v41);
        DecumaWord_WeightStrokeSet(ctx->strokes, ctx->f00, ctx->f04);
        DecumaWord_ScoreMaskedMatch(&local[i].score0, (void *)(uptr)a1, ctx->strokes, &p[i], ctx->f00, ctx->f04, &local[i].stroke_idx);
    }
    if (local[0].score0 + local[0].score1 > local[1].score0 + local[1].score1) {
        res->win = 1;
    }
}
