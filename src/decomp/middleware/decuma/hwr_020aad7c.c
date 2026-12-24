typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s16 x[32];
    s16 y[32];
} HwrStroke;

typedef struct {
    HwrStroke *strokes[6];
    s32 count;
} HwrStrokeSet;

typedef struct {
    u8 pad0[0x0e];
    u8 fe;
    u8 pad0f[5];
    s16 f14;
} HwrIter;

extern int DecumaWord_GetStrokeSetPointCount(HwrStrokeSet *ss);
extern int DecumaWord_EvalPointWeightBit(int a0, int a1, int a2);
extern const s8 *DecumaWord_IterGetStrokeTemplate(HwrIter *it, int idx);
extern int _fneq(float a, float b);

static inline int perm_idx(const s8 *perm, int idx) {
    if (idx < 6) {
        int v = perm[idx];
        return (v < 0 ? -v : v) - 1;
    }
    return idx;
}

int DecumaWord_FitStrokeTrimStep(HwrStrokeSet *ss, HwrIter *it, int arg2, int strokeIdx, float *out1, float *out2, const s8 *perm, int flagSingle, int startPt, int endPt) {
    int arrA[6] = { 0 };
    float arrB[6] = { 0 };
    int arrC[4] = { 0 };
    int arrD[4] = { 0 };
    int arrE[4] = { 0 };

    int i, lo, hi;
    int count = 0;
    int j;
    int ptIdx;
    int sumX = 0;
    int sumY = 0;
    int sumTX = 0;
    int sumTY = 0;
    int sumT2 = 0;
    int denom;
    s16 *px;
    s16 *py;
    int step;
    int startIdx;
    const s8 *refData;
    s8 yOff;
    int rev;
    int dx, dy, dtx, dty;
    int tx, ty;
    int vx, vy;
    int dotVV;
    int t0, t1, t2, t3;

    denom = DecumaWord_GetStrokeSetPointCount(ss);

    if (flagSingle != 0) {
        arg2 = 0;
    } else {
        startPt = 0;
        endPt = 31;
    }

    if (flagSingle != 0) {
        lo = strokeIdx;
        hi = strokeIdx;
    } else {
        lo = 0;
        hi = ss->count - 1;
    }

    ptIdx = 0;
    for (i = lo; i <= hi; i++) {
        if (i < 6) {
            rev = (perm[i] <= 0) ? 1 : 0;
        } else {
            rev = 0;
        }

        if (rev != 0) {
            startIdx = 31;
            step = -1;
        } else {
            startIdx = 0;
            step = 1;
        }

        refData = DecumaWord_IterGetStrokeTemplate(it, i);
        yOff = (s8)((i < it->fe) ? 0 : it->f14);

        px = &ss->strokes[perm_idx(perm, i)]->x[startIdx];
        py = &ss->strokes[perm_idx(perm, i)]->y[startIdx];

        for (j = 0; j < 32; j++, px += step, py += step, ptIdx++) {
            if (j >= startPt && j <= endPt && DecumaWord_EvalPointWeightBit(arg2, denom, ptIdx) != 0) {
                sumX += *px;
                sumY += *py;
                sumTX += refData[j];
                sumTY += refData[j + 32] + yOff;
                count++;
            }
        }
    }

    ptIdx = 0;
    for (i = lo; i <= hi; i++) {
        if (i < 6) {
            rev = (perm[i] <= 0) ? 1 : 0;
        } else {
            rev = 0;
        }

        if (rev != 0) {
            startIdx = 31;
            step = -1;
        } else {
            startIdx = 0;
            step = 1;
        }

        refData = DecumaWord_IterGetStrokeTemplate(it, i);
        yOff = (s8)((i < it->fe) ? 0 : it->f14);

        px = &ss->strokes[perm_idx(perm, i)]->x[startIdx];
        py = &ss->strokes[perm_idx(perm, i)]->y[startIdx];

        for (j = 0; j < 32; j++, px += step, py += step, ptIdx++) {
            if (j >= startPt && j <= endPt && DecumaWord_EvalPointWeightBit(arg2, denom, ptIdx) != 0) {
                dx = (*px * count - sumX) / 16;
                dy = (*py * count - sumY) / 16;
                tx = refData[j];
                dtx = (tx * count - sumTX) / 16;
                ty = refData[j + 32] + yOff;
                dty = (ty * count - sumTY) / 16;

                arrC[0] += dtx * dx;
                arrC[1] += dty * dx;
                arrC[2] += dtx * dy;
                arrC[3] += dty * dy;
                sumT2 += dtx * dtx + dty * dty;
            }
        }
    }

    refData = DecumaWord_IterGetStrokeTemplate(it, strokeIdx);
    yOff = (s8)((strokeIdx < it->fe) ? 0 : it->f14);
    ptIdx = strokeIdx * 32;

    if (strokeIdx < 6) {
        rev = (perm[strokeIdx] <= 0) ? 1 : 0;
    } else {
        rev = 0;
    }

    if (rev != 0) {
        step = -1;
        startIdx = 31;
    } else {
        step = 1;
        startIdx = 0;
    }

    px = &ss->strokes[perm_idx(perm, strokeIdx)]->x[startIdx];
    py = &ss->strokes[perm_idx(perm, strokeIdx)]->y[startIdx];

    for (j = 0; j < 32; j++, px += step, py += step, ptIdx++) {
        if (j >= startPt && j <= endPt && DecumaWord_EvalPointWeightBit(arg2, denom, ptIdx) != 0) {
            dx = (*px * count - sumX) / 16;
            dy = (*py * count - sumY) / 16;
            tx = refData[j];
            dtx = (tx * count - sumTX) / 16;
            ty = refData[j + 32] + yOff;
            dty = (ty * count - sumTY) / 16;

            if (j < 31) {
                vx = ((*(px + step) - *px) * count) / 16;
                vy = ((*(py + step) - *py) * count) / 16;
            } else {
                vx = ((*px - *(px - step)) * count) / 16;
                vy = ((*py - *(py - step)) * count) / 16;
            }

            dotVV = vx * vx + vy * vy;

            arrA[3] += dotVV;
            t0 = dotVV * j;
            arrA[1] += t0;
            arrA[0] += t0 * j;
            t0 = dx * vx + dy * vy;
            arrA[5] += t0;
            arrA[2] += t0 * j;

            t0 = dtx * vx;
            t1 = dty * vx;
            t2 = dtx * vy;
            t3 = dty * vy;

            arrD[0] += t0;
            arrE[0] += t0 * j;
            arrD[1] += t1;
            arrE[1] += t1 * j;
            arrD[2] += t2;
            arrE[2] += t2 * j;
            arrD[3] += t3;
            arrE[3] += t3 * j;
        }
    }

    {
        float fE0, fE1;
        float fD0, fD1;
        int d0, d1, c1, c0;
        float a00, a01, a11, a10, b0, b1, det;

        arrA[4] = arrA[1];

        fE0 = (float)(arrE[0] + arrE[3]);
        fE1 = (float)(arrE[2] - arrE[1]);
        arrB[0] = fE0 * fE0 + fE1 * fE1;

        d1 = arrD[2] - arrD[1];
        d0 = arrD[0] + arrD[3];
        arrB[1] = fE0 * (float)d0 + fE1 * (float)d1;

        c1 = arrC[2] - arrC[1];
        c0 = arrC[0] + arrC[3];
        arrB[2] = fE0 * (float)c0 + fE1 * (float)c1;

        fD0 = (float)d0;
        fD1 = (float)d1;
        arrB[3] = fD0 * fD0 + fD1 * fD1;
        arrB[4] = arrB[1];
        arrB[5] = fD0 * (float)c0 + fD1 * (float)c1;

        a00 = (float)arrA[0] * (float)sumT2 - arrB[0];
        a01 = (float)arrA[1] * (float)sumT2 - arrB[1];
        a11 = (float)arrA[3] * (float)sumT2 - arrB[3];
        a10 = (float)arrA[4] * (float)sumT2 - arrB[4];
        b0 = (float)arrA[2] * (float)sumT2 - arrB[2];
        b1 = (float)arrA[5] * (float)sumT2 - arrB[5];

        det = a00 * a11 - a10 * a01;
        if (_fneq(0.0f, det) != 0) {
            *out1 = 1.0f + (-(a11 * b0 - a01 * b1) / det);
            *out2 = -(-a10 * b0 + a00 * b1) / det;
        } else {
            *out1 = 1.0f;
            *out2 = 0.0f;
        }
    }

    return 1;
}
