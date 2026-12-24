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
extern void DecumaWord_CopyStrokeFlipY(const HwrStroke *s, s16 *out_x, s16 *out_y, s16 *out_dx, s16 *out_dy, s32 n);
extern int DecumaWord_ArrayArgMinS16(const s16 *arr, int n);
extern int DecumaWord_ArrayArgMaxS16(const s16 *arr, int n);
extern s16 DecumaWord_ArrayMinS16(const s16 *arr, int n);
extern s16 DecumaWord_ArrayMaxS16(const s16 *arr, int n);
extern int DecumaWord_IsSharpCorner(const s16 *xs, const s16 *ys, int idx, u32 thr);
extern int DecumaWord_TraceMonotonicDownY(int a0, s16 *xs, s16 *ys, s16 *dxs, s16 *dys, s16 a5, s16 a6, s16 a7, s16 a8, int a9);
extern int DecumaWord_TraceMonotonicUpY(int a0, s16 *xs, s16 *ys, s16 *dxs, s16 *dys, s16 a5, s16 a6, s16 a7, s16 a8, int a9);
extern int DecumaWord_TraceMonotonicRightX(int a0, s16 *xs, s16 *ys, s16 *dxs, s16 *dys, s16 a5, s16 a6, s16 a7, s16 a8, int a9);
extern int DecumaWord_TraceMonotonicLeftX(int a0, s16 *xs, s16 *ys, s16 *dxs, s16 *dys, s16 a5, s16 a6, s16 a7, s16 a8, int a9);
extern s32 DecumaWord_CalcMaxHorizontalWidth(const s16 *xs, const s16 *ys, s32 lo, s32 hi, s32 mid);
extern double DecumaWord_CalcTriangleArea(const s16 *xs, const s16 *ys, int i0, int i1, int i2, int *outErr);
extern double DecumaWord_CalcSignedCurveArea(const s16 *xs, const s16 *ys, int i1, int i2, int a4, int *outErr);
extern double _s2d(int v);
extern double _dadd(double a, double b);
extern double _dsub(double a, double b);
extern double _dmul(double a, double b);
extern double _ddiv(double a, double b);
extern int MslRt__dneq(double a, double b);

#define ABS(x) ((x) < 0 ? -(x) : (x))

void DecumaWord_DisambigRule00_LoopClosure55(HwrCtx *ctx, HwrRes *res) {
    s16 xs[32];
    s16 ys[32];
    s16 dxs[32];
    s16 dys[32];
    HwrStroke *st = ctx->ss->strokes[0];
    s16 x1;
    int idx, i1, i2;
    int dx, d;

    res->f04 = 0;
    res->win = 0;
    if (st == 0) {
        return;
    }
    DecumaWord_CopyStrokeReversedFlipY(st, xs, ys, dxs, dys, 32);
    idx = 0;
    while (DecumaWord_IsSharpCorner(dxs, dys, idx + 1, 50) != 0) {
        idx++;
    }
    idx = DecumaWord_TraceMonotonicDownY(idx, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    i1 = DecumaWord_TraceMonotonicUpY(idx, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    if (i1 < 0 || i1 >= 31) {
        return;
    }
    while (DecumaWord_IsSharpCorner(dxs, dys, i1 + 1, 50) != 0) {
        i1++;
    }
    if (i1 < 0 || i1 >= 32) {
        return;
    }
    i2 = DecumaWord_TraceMonotonicDownY(i1, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    idx = DecumaWord_TraceMonotonicUpY(i2, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, ys[i2] + ((ys[i1] - ys[i2]) * 7) / 10, 1);
    x1 = xs[i1];
    idx = DecumaWord_TraceMonotonicUpY(idx, xs, ys, dxs, dys, -0x8000, x1, -0x8000, 0x7fff, 1);
    if (DecumaWord_IsSharpCorner(dxs, dys, idx, 80) == 0) {
        idx = DecumaWord_TraceMonotonicRightX(idx, xs, ys, dxs, dys, -0x8000, x1, -0x8000, 0x7fff, 1);
    }
    while (dxs[idx] < 0 && dys[idx] > 0 && ((ABS(dys[idx]) * 10000) / (ABS(dxs[idx]) * 100 + 1)) < 100) {
        idx--;
        if (idx < 0) {
            return;
        }
    }
    if (ys[i1] <= ys[i2] || ys[idx] <= ys[i2]) {
        return;
    }
    if (i1 >= i2 || i2 >= idx) {
        return;
    }
    if (idx * 2 < 32) {
        return;
    }
    dx = ABS(xs[idx] - xs[i1]);
    d = DecumaWord_CalcMaxHorizontalWidth(xs, ys, i1, idx, i2);
    if (d == 0) {
        return;
    }
    if ((dx * 100) / d <= 55) {
        res->win = ctx->f08;
        return;
    }
    res->win = (ctx->f08 == 0) ? 1 : 0;
}

void DecumaWord_DisambigRule01_LoopClosure60(HwrCtx *ctx, HwrRes *res) {
    s16 xs[32];
    s16 ys[32];
    s16 dxs[32];
    s16 dys[32];
    HwrStroke *st = ctx->ss->strokes[0];
    s16 x1;
    int idx, i1, i2, i3, minYIdx, maxYIdx, dx, d;

    res->f04 = 0;
    res->win = 0;
    if (st == 0) {
        return;
    }
    DecumaWord_CopyStrokeReversedFlipY(st, xs, ys, dxs, dys, 32);
    idx = 0;
    minYIdx = DecumaWord_ArrayArgMinS16(ys, 32);
    maxYIdx = DecumaWord_ArrayArgMaxS16(ys, 32);
    while (idx < 30 && (DecumaWord_IsSharpCorner(dxs, dys, idx + 1, 50) != 0 || DecumaWord_IsSharpCorner(dxs, dys, idx + 2, 50) != 0)) {
        idx++;
    }
    idx = DecumaWord_TraceMonotonicDownY(idx, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    idx = DecumaWord_TraceMonotonicLeftX(idx, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    idx = DecumaWord_TraceMonotonicDownY(idx, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    idx = DecumaWord_TraceMonotonicUpY(idx, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, ys[minYIdx] + ((ys[maxYIdx] - ys[minYIdx]) * 3) / 10, 1);
    while (idx < 32 && ((ys[idx] - ys[minYIdx]) * 10000) / (ABS(ys[maxYIdx] - ys[minYIdx]) * 1000 + 1) < 4) {
        idx++;
    }
    i1 = DecumaWord_TraceMonotonicUpY(idx, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 0);
    i2 = DecumaWord_TraceMonotonicDownY(i1, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    idx = DecumaWord_TraceMonotonicUpY(i2, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, ys[i2] + ((ys[i1] - ys[i2]) * 7) / 10, 1);
    x1 = xs[i1];
    i3 = DecumaWord_TraceMonotonicUpY(idx, xs, ys, dxs, dys, -0x8000, x1, -0x8000, 0x7fff, 1);
    if (DecumaWord_IsSharpCorner(dxs, dys, i3, 80) == 0) {
        i3 = DecumaWord_TraceMonotonicRightX(i3, xs, ys, dxs, dys, -0x8000, x1, -0x8000, 0x7fff, 1);
    }
    while (dxs[i3] < 0 && dys[i3] > 0 && ((ABS(dys[i3]) * 10000) / (ABS(dxs[i3]) * 100 + 1)) < 100) {
        i3--;
        if (i3 < 0) {
            return;
        }
    }
    if (ys[i1] <= ys[i2] || ys[i3] <= ys[i2]) {
        return;
    }
    if (i1 > i2 || i2 >= i3) {
        return;
    }
    if (i3 * 2 < 32) {
        return;
    }
    dx = ABS(xs[i3] - xs[i1]);
    d = DecumaWord_CalcMaxHorizontalWidth(xs, ys, i1, i3, i2);
    if (d == 0) {
        return;
    }
    if ((dx * 100) / d <= 60) {
        res->win = ctx->f08;
        return;
    }
    res->win = (ctx->f08 == 0) ? 1 : 0;
}

void DecumaWord_DisambigRule02_TailCurveRatio(HwrCtx *ctx, HwrRes *res) {
    s16 xs[32];
    s16 ys[32];
    s16 dxs[32];
    s16 dys[32];
    int err;
    int idx, i0, i1;
    s16 minY;
    double area, d1, d2, diff, num;
    HwrStroke *st = ctx->ss->strokes[0];

    res->f04 = 0;
    res->win = 0;
    if (st == 0) {
        return;
    }
    DecumaWord_CopyStrokeFlipY(st, xs, ys, dxs, dys, 32);
    idx = 0;
    while (DecumaWord_IsSharpCorner(dxs, dys, idx + 1, 50) != 0) {
        idx++;
    }
    i1 = DecumaWord_TraceMonotonicUpY(idx, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    i0 = i1;
    minY = DecumaWord_ArrayMinS16(&ys[i1], 32 - i1);
    while (i1 < 31) {
        if (minY == ys[i1]) {
            break;
        }
        i1++;
    }
    while (i1 < 31) {
        if (ys[i1] > minY) {
            break;
        }
        i1++;
    }
    if (i1 > 0) {
        i1--;
    }
    if (ys[i1] > ys[i0] || ys[i1] > ys[31]) {
        return;
    }
    if (xs[i0] >= xs[31]) {
        return;
    }
    if (i1 <= i0 || i1 >= 31) {
        return;
    }
    area = DecumaWord_CalcTriangleArea(xs, ys, i0, i1, 31, &err);
    d1 = DecumaWord_CalcSignedCurveArea(xs, ys, i0, i1, 1, &err);
    d2 = DecumaWord_CalcSignedCurveArea(xs, ys, i1, 31, 1, &err);
    if (err != 0) {
        return;
    }
    num = d2;
    diff = area - d2;
    if (d1 > 0.0) {
        num = num + _dmul(0.5, d1);
        diff = diff - d1;
    }
    if (diff < 0.0) {
        res->win = ctx->f08;
        return;
    }
    if (_ddiv(num, diff) > 0.38 && d2 > 0.0) {
        res->win = ctx->f08;
        return;
    }
    res->win = (ctx->f08 == 0) ? 1 : 0;
}

void DecumaWord_DisambigRule03_BottomCurveRatio(HwrCtx *ctx, HwrRes *res) {
    s16 xs[32];
    s16 ys[32];
    s16 dxs[32];
    s16 dys[32];
    int err;
    int idx, i0, i1, i2, dy;
    s16 minY;
    double area, d1, d2, sum;
    HwrStroke *st = ctx->ss->strokes[0];

    res->f04 = 0;
    res->win = 0;
    if (st == 0) {
        return;
    }
    DecumaWord_CopyStrokeFlipY(st, xs, ys, dxs, dys, 32);
    idx = 0;
    while (DecumaWord_IsSharpCorner(dxs, dys, idx + 1, 50) != 0) {
        idx++;
    }
    idx = DecumaWord_TraceMonotonicUpY(idx, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    i0 = idx;
    minY = DecumaWord_ArrayMinS16(&ys[idx], 32 - idx);
    while (idx < 32) {
        if (minY == ys[idx]) {
            break;
        }
        idx++;
    }
    while (idx < 32) {
        if (ys[idx] > minY) {
            break;
        }
        idx++;
    }
    if (idx > 0) {
        idx--;
    }
    minY = ys[idx];
    i1 = idx;
    dy = DecumaWord_ArrayMaxS16(ys, 32) - minY;
    if (dy == 0) {
        return;
    }
    if (_ddiv(0.0, _s2d(dy)) <= 0.5) {
        do {
            if (idx == 31) {
                break;
            }
            idx++;
        } while (_ddiv(_s2d(ys[idx] - ys[i1]), _s2d(dy)) <= 0.5);
    }
    i2 = DecumaWord_TraceMonotonicUpY(idx, xs, ys, dxs, dys, -0x8000, 0x7fff, -0x8000, 0x7fff, 1);
    if (ys[i1] > ys[i0] || ys[i1] > ys[i2]) {
        return;
    }
    if (xs[i0] >= xs[i2]) {
        return;
    }
    if (i1 <= i0 || i2 <= i1) {
        return;
    }
    area = DecumaWord_CalcTriangleArea(xs, ys, i0, i1, i2, &err);
    d1 = DecumaWord_CalcSignedCurveArea(xs, ys, i0, i1, 0, &err);
    d2 = DecumaWord_CalcSignedCurveArea(xs, ys, i1, i2, 0, &err);
    sum = _dadd(d2, _dadd(area, d1));
    if (err != 0) {
        return;
    }
    if (MslRt__dneq(area, 0.0) == 0) {
        return;
    }
    if (_ddiv(sum, area) > 1.5 && d1 > 0.0 && d2 > 0.0) {
        res->win = ctx->f08;
        return;
    }
    res->win = (ctx->f08 == 0) ? 1 : 0;
}
