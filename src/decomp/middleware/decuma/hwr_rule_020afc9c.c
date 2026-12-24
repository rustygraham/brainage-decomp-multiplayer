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

extern void DecumaWord_CopyStrokeFlipY(const HwrStroke *s, s16 *out_x, s16 *out_y, s16 *out_dx, s16 *out_dy, s32 n);
extern void DecumaWord_CopyStrokeReversedFlipY(const HwrStroke *s, s16 *out_x, s16 *out_y, s16 *out_dx, s16 *out_dy, s32 n);
extern int DecumaWord_ArrayArgMinS16(const s16 *arr, int n);
extern int DecumaWord_ArrayArgMaxS16(const s16 *arr, int n);
extern u32 DecumaWord_ISqrtU32(u32 x);
extern double DecumaWord_CalcSignedCurveArea(const s16 *xs, const s16 *ys, int i1, int i2, int a4, int *outErr);

#define ABS(x) ((x) >= 0 ? (x) : -(x))
#define FABS(x) ((x) >= 0.0 ? (x) : (0.0 - (x)))

void DecumaWord_DisambigRule12_HookCurve(HwrCtx *ctx, HwrRes *res) {
    s16 xs[32];
    s16 ys[32];
    s16 dxs[32];
    s16 dys[32];
    int err;
    HwrStroke *st;
    double d1, d2, h, len1, len2;
    int mid, maxY, minY, maxX, minX;
    s16 px, py;

    res->f04 = 0;
    res->win = 0;
    st = ctx->ss->strokes[0];
    if (st == 0) {
        return;
    }
    DecumaWord_CopyStrokeFlipY(st, xs, ys, dxs, dys, 32);
    minY = DecumaWord_ArrayArgMinS16(ys, 32);
    maxY = DecumaWord_ArrayArgMaxS16(ys, 32);
    h = (double)(ABS(ys[maxY] - ys[minY]));
    if (ctx->ss->count > 1) {
        int dy;
        st = ctx->ss->strokes[1];
        DecumaWord_CopyStrokeFlipY(st, xs, ys, dxs, dys, 32);
        minY = DecumaWord_ArrayArgMinS16(ys, 32);
        maxY = DecumaWord_ArrayArgMaxS16(ys, 32);
        dy = ys[maxY] - ys[minY];
        if ((double)(ABS(dy)) > h) {
            h = (double)(ABS(dy));
        } else {
            st = ctx->ss->strokes[0];
            DecumaWord_CopyStrokeFlipY(st, xs, ys, dxs, dys, 32);
            minY = DecumaWord_ArrayArgMinS16(ys, 32);
            maxY = DecumaWord_ArrayArgMaxS16(ys, 32);
        }
    }
    if (ys[0] < ys[31]) {
        DecumaWord_CopyStrokeReversedFlipY(st, xs, ys, dxs, dys, 32);
        minY = DecumaWord_ArrayArgMinS16(ys, 32);
        maxY = DecumaWord_ArrayArgMaxS16(ys, 32);
    }
    mid = maxY;
    while (FABS((double)(ys[mid] - ys[minY])) > 0.5 * h && mid < 32) {
        mid++;
    }
    maxX = DecumaWord_ArrayArgMaxS16(xs, 32 - mid);
    minX = mid + DecumaWord_ArrayArgMinS16(&xs[mid], 32 - mid);
    px = xs[maxY];
    py = ys[maxY];
    len1 = 0.0;
    for (; maxY > -1; maxY--) {
        int dy = py - ys[maxY];
        int dx = px - xs[maxY];
        len1 = len1 + (double)(DecumaWord_ISqrtU32(dx * dx + dy * dy));
        px = xs[maxY];
        py = ys[maxY];
    }
    px = xs[minY];
    py = ys[minY];
    len2 = 0.0;
    for (; minY < 32; minY++) {
        int dy = py - ys[minY];
        int dx = px - xs[minY];
        len2 = len2 + (double)(DecumaWord_ISqrtU32(dx * dx + dy * dy));
        px = xs[minY];
        py = ys[minY];
    }
    d1 = DecumaWord_CalcSignedCurveArea(xs, ys, maxX, mid, 0, &err);
    d2 = DecumaWord_CalcSignedCurveArea(xs, ys, mid, 31, 0, &err);
    if (err != 0) {
        return;
    }
    if (FABS(d2) <= 1.0) {
        int dx;
        s16 xMid;
        if (len1 > 0.2 * h) {
            res->win = ctx->f08;
            return;
        }
        xMid = xs[mid];
        dx = xs[maxX] - xMid;
        if ((double)(ABS(dx)) > 0.15 * h) {
            res->win = ctx->f08;
            return;
        }
        if ((double)(ABS(dx)) > 0.1 * h && (double)(xMid - xs[minX]) <= -0.05 * h) {
            res->win = ctx->f08;
            return;
        }
        res->win = (ctx->f08 == 0) ? 1 : 0;
        return;
    }
    if ((d1 / FABS(d2)) > 1.7 && len1 > 0.1 * h) {
        res->win = ctx->f08;
        return;
    }
    if ((d1 / FABS(d2)) > 2.0 && (double)(xs[maxX] - xs[mid]) > 0.1 * h) {
        res->win = ctx->f08;
        return;
    }
    if (d1 <= 0.0) {
        res->win = (ctx->f08 == 0) ? 1 : 0;
        return;
    }
    if (len2 > 0.2 * h && (double)(xs[minX] - xs[mid]) <= -0.1 * h) {
        res->win = ctx->f08;
        return;
    }
    if (len2 <= 0.1 * h) {
        res->win = (ctx->f08 == 0) ? 1 : 0;
        return;
    }
    res->win = (ctx->f08 == 0) ? 1 : 0;
}
