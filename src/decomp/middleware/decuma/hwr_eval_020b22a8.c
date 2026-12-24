#include "portable_types.h"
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
} HwrCand;  /* size = 0x4c, align = 4 */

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

extern const s32 data_020c84f0[];
extern const s32 data_020c84f4[];
extern const s32 data_020c84f8[];

extern void DecumaWord_WeightStrokeSet(HwrStroke **strokes, void *f00, u8 f04);
extern void DecumaWord_ResampleStrokeSubrange(HwrStroke *dst, void *src, s32 a2, s32 a3);
extern int DecumaWord_OptimizeStrokeTrim(HwrCand *cand, void *a1, s32 a2, s32 a3, void **f0c, HwrStroke **strokes, s32 a6, s32 a7, s32 a8, s32 a9, void *f18);
extern void DecumaWord_ScoreSubrangeMatch(s16 *score, void *sub28, HwrStroke **strokes, HwrCand *orig, s32 a4, s32 a5, s32 a6, s32 a7, s8 *p_idx);
extern void DecumaWord_ScoreMaskedMatch(s16 *score, void *sub28, HwrStroke **strokes, HwrCand *orig, void *f00, u8 f04, s8 *p_idx);

#define MIN2(a, b) ((a) < (b) ? (a) : (b))
#define MAX2(a, b) ((a) > (b) ? (a) : (b))

void DecumaWord_DisambigRule04_SubrangeDipRatio(HwrCtx *ctx, HwrRes *res) {
    HwrCand local[2];
    s32 max_y = -100000;
    s32 min_first;
    s32 min_mid = 100000;
    s32 a0 = 0;
    s32 j0 = 0;
    s32 a1 = 1;
    s32 a2 = 8;
    s32 i;

    min_first = min_mid;

    res->f04 = 0;
    res->win = 0;
    for (i = 0; i < 2; i++) {
        s32 j = j0;
        s32 flag = a1;
        s32 p0, p1;
        s32 sidx;
        HwrStroke *st;

        local[i] = ctx->cands[i];
        while (j < 0 && flag != 0) {
            if (local[i].code_0c == data_020c84f4[j]) {
                flag = 0;
            }
            j++;
        }
        if (flag != 0) {
            return;
        }
        p0 = data_020c84f0[j - 1];
        p1 = data_020c84f8[j - 1];
        sidx = (local[i].stroke_idx < 0 ? -local[i].stroke_idx : local[i].stroke_idx) - 1;
        DecumaWord_OptimizeStrokeTrim(&local[i], (void *)(uptr)a0, a2, sidx, ctx->f0c, ctx->strokes, a0, a1, p0, p1, ctx->f18);
        if (local[i].stroke_idx <= 0) {
            s32 tmp = p1;
            p1 = 31 - p0;
            p0 = 31 - tmp;
        }
        st = ctx->strokes[sidx];
        if (max_y <= st->y[p0]) {
            max_y = st->y[p0];
        }
        if (max_y <= st->y[p1]) {
            max_y = st->y[p1];
        }
        if (min_mid >= st->y[(p0 + p1) / 2]) {
            min_mid = st->y[(p0 + p1) / 2];
        }
        if (min_first >= st->y[0]) {
            min_first = st->y[0];
        }
    }
    {
        s32 ratio = (max_y == min_first) ? 0 : (((max_y - min_mid) << 5) / (max_y - min_first));
        if (ratio < 0x16) {
            res->win = ctx->f08;
            return;
        }
        res->win = (ctx->f08 == 0) ? 1 : 0;
    }
}

void DecumaWord_DisambigRule07_SubrangeScore(HwrCtx *ctx, HwrRes *res) {
    HwrCand local[2];
    s32 a0 = 0;
    s32 a1 = 1;
    s32 a2 = 8;
    s32 a3 = 0;
    s32 j0 = 0;
    s32 i;

    res->f04 = 0;
    res->win = 0;
    for (i = 0; i < 2; i++) {
        s32 flag = a1;
        s32 j = j0;
        s32 p0, p1;
        s32 sidx;
        HwrCand *orig;

        local[i] = ctx->cands[i];
        orig = &ctx->cands[i];
        while (j < 0 && flag != 0) {
            if (local[i].code_0c == data_020c84f4[j]) {
                flag = 0;
            }
            j++;
        }
        if (flag != 0) {
            return;
        }
        p0 = data_020c84f0[j - 1];
        p1 = data_020c84f8[j - 1];
        sidx = (local[i].stroke_idx < 0 ? -local[i].stroke_idx : local[i].stroke_idx) - 1;
        DecumaWord_OptimizeStrokeTrim(&local[i], (void *)(uptr)a0, a2, sidx, ctx->f0c, ctx->strokes, a0, a1, p0, p1, ctx->f18);
        DecumaWord_ScoreSubrangeMatch(&local[i].score0, local[i].sub_28, ctx->strokes, orig, p0, p1, a3, a2, &local[i].stroke_idx);
    }
    if (local[0].score0 + local[0].score1 > local[1].score0 + local[1].score1) {
        res->win = 1;
    }
}

void DecumaWord_DisambigRule05_ForceWinner(HwrCtx *ctx, HwrRes *res) {
    res->f04 = 0;
    res->win = ctx->f08;
}
