typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s16 x[32];
    s16 y[32];
    s16 dx[32];
    s16 dy[32];
} HwrStroke;

typedef struct {
    HwrStroke *strokes[6];
    s32 count;
} HwrStrokeSet;

typedef struct {
    void *f00;
    u8 f04;
    u8 pad05[3];
    s32 f08;
    HwrStrokeSet *ss;
} HwrCtx;

typedef struct {
    s32 win;
    s32 f04;
} HwrRes;

extern void DecumaWord_CopyStrokeReversedFlipY(const HwrStroke *s, s16 *out_x, s16 *out_y, s16 *out_dx, s16 *out_dy, s32 n);
extern int DecumaWord_IsSharpCorner(const s16 *xs, const s16 *ys, int idx, u32 thr);
extern int DecumaWord_TraceMonotonicDownY(int a0, s16 *xs, s16 *ys, s16 *dxs, s16 *dys, s16 a5, s16 a6, s16 a7, s16 a8, int a9);
extern int DecumaWord_TraceMonotonicUpY(int a0, s16 *xs, s16 *ys, s16 *dxs, s16 *dys, s16 a5, s16 a6, s16 a7, s16 a8, int a9);
extern int DecumaWord_TraceMonotonicRightX(int a0, s16 *xs, s16 *ys, s16 *dxs, s16 *dys, s16 a5, s16 a6, s16 a7, s16 a8, int a9);
extern int DecumaWord_TraceMonotonicLeftX(int a0, s16 *xs, s16 *ys, s16 *dxs, s16 *dys, s16 a5, s16 a6, s16 a7, s16 a8, int a9);
extern double DecumaWord_CalcSignedCurveArea(const s16 *xs, const s16 *ys, int i1, int i2, int a4, int *outErr);
extern double DecumaWord_CalcTriangleArea(const s16 *xs, const s16 *ys, int i0, int i1, int i2, int *outErr);
extern double _ddiv(double a, double b);

void DecumaWord_DisambigRule10_ArchAreaRatio(HwrCtx *ctx, HwrRes *res) {
    s16 xs[32];
    s16 ys[32];
    s16 dxs[32];
    s16 dys[32];
    int err;
    int idx;
    int i0, i1, i2;
    double d1, d2;
    HwrStroke *st = ctx->ss->strokes[0];

    res->f04 = 0;
    res->win = 0;
    if (st == 0) {
        return;
    }
    if (ctx->ss->count > 1) {
        return;
    }
    DecumaWord_CopyStrokeReversedFlipY(st, xs, ys, dxs, dys, 32);
    idx = 0;
    while (DecumaWord_IsSharpCorner(dxs, dys, idx + 1, 50) != 0) {
        idx++;
    }
    idx = DecumaWord_TraceMonotonicRightX(idx, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    i0 = DecumaWord_TraceMonotonicLeftX(idx, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    i1 = DecumaWord_TraceMonotonicRightX(i0, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    i2 = DecumaWord_TraceMonotonicLeftX(i1, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    if (i2 < 0 || i2 >= 32 || i1 < 0 || i1 >= 32 || i0 < 0 || i0 >= 32) {
        return;
    }
    if (i2 <= i1 || i1 <= i0) {
        return;
    }
    if (ys[i2] <= ys[i0] || ys[i1] <= ys[i0]) {
        return;
    }
    if (xs[i1] <= xs[i2] || xs[i1] <= xs[i0]) {
        return;
    }
    d1 = DecumaWord_CalcSignedCurveArea(xs, ys, i1, i2, 0, &err);
    d2 = DecumaWord_CalcTriangleArea(xs, ys, i0, i1, i2, &err);
    if (err != 0) {
        return;
    }
    if (d2 < 0.0) {
        return;
    }
    if (_ddiv(d1, d2) >= 0.4) {
        res->win = ctx->f08;
    }
}

void DecumaWord_DisambigRule11_ZigzagSlopeDiff(HwrCtx *ctx, HwrRes *res) {
    s16 xs[32];
    s16 ys[32];
    s16 dxs[32];
    s16 dys[32];
    int idx;
    int i0, i1, i2, i3;
    HwrStroke *st = ctx->ss->strokes[0];

    res->f04 = 0;
    res->win = 0;
    if (st == 0) {
        return;
    }
    if (ctx->ss->count > 1) {
        return;
    }
    DecumaWord_CopyStrokeReversedFlipY(st, xs, ys, dxs, dys, 32);
    idx = 0;
    while (DecumaWord_IsSharpCorner(dxs, dys, idx + 1, 50) != 0) {
        idx++;
    }
    i0 = DecumaWord_TraceMonotonicDownY(idx, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    i1 = DecumaWord_TraceMonotonicUpY(i0, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    i2 = DecumaWord_TraceMonotonicDownY(i1, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    i3 = DecumaWord_TraceMonotonicUpY(i2, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    if (i3 < 0 || i3 >= 32 || i2 < 0 || i2 >= 32 || i1 < 0 || i1 >= 32 || i0 < 0 || i0 >= 32) {
        return;
    }
    if (i3 <= i2 || i2 <= i1 || i1 <= i0) {
        return;
    }
    if (ys[i3] <= ys[i2] || ys[i3] <= ys[i0] || ys[i1] <= ys[i2] || ys[i1] <= ys[i0]) {
        return;
    }
    if (ys[i2] - ys[i0] > ys[i3] - ys[i1]) {
        res->win = ctx->f08;
        return;
    }
    res->win = (ctx->f08 == 0) ? 1 : 0;
}

void DecumaWord_DisambigRule09_ZigzagHeightRatio(HwrCtx *ctx, HwrRes *res) {
    s16 xs[32];
    s16 ys[32];
    s16 dxs[32];
    s16 dys[32];
    int idx;
    int i0, i1, i2, i3;
    int dy1, dy3;
    HwrStroke *st = ctx->ss->strokes[0];

    res->f04 = 0;
    res->win = 0;
    if (st == 0) {
        return;
    }
    if (ctx->ss->count > 1) {
        return;
    }
    DecumaWord_CopyStrokeReversedFlipY(st, xs, ys, dxs, dys, 32);
    idx = 0;
    while (DecumaWord_IsSharpCorner(dxs, dys, idx + 1, 50) != 0) {
        idx++;
    }
    i0 = DecumaWord_TraceMonotonicDownY(idx, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    i1 = DecumaWord_TraceMonotonicUpY(i0, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    i2 = DecumaWord_TraceMonotonicDownY(i1, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    i3 = DecumaWord_TraceMonotonicUpY(i2, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    if (i3 < 0 || i3 >= 32 || i2 < 0 || i2 >= 32 || i1 < 0 || i1 >= 32 || i0 < 0 || i0 >= 32) {
        return;
    }
    if (i3 <= i2 || i2 <= i1 || i1 <= i0) {
        return;
    }
    if (ys[i3] <= ys[i2] || ys[i3] <= ys[i0] || ys[i1] <= ys[i2] || ys[i1] <= ys[i0]) {
        return;
    }
    if (xs[i0] <= xs[i2]) {
        return;
    }
    dy1 = ys[i1] - ys[i2];
    dy3 = ys[i3] - ys[i2];
    if (dy3 == 0) {
        return;
    }
    if ((dy1 * 100) / dy3 <= 68) {
        res->win = ctx->f08;
        return;
    }
    res->win = (ctx->f08 == 0) ? 1 : 0;
}
