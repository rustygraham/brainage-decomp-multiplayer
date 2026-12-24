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
    s32 sumX;
    s32 sumY;
    u32 sumSq;
    s32 count;
    u32 pad110[2];
    u8 minXIdx;
    u8 maxXIdx;
    u8 minYIdx;
    u8 maxYIdx;
} HwrStroke;

typedef struct {
    HwrStroke *strokes[6];
    s32 count;
    s16 f1c;
    u16 pad1e;
    s32 f20;
    s32 sumX;
    s32 sumY;
    s32 totalCount;
    float variance;
} HwrStrokeSet;

typedef struct {
    void *mainDict;
    void *subDict;
    u8 *f8;
    s16 fc;
    u8 fe;
    s8 ff;
    u8 f10;
    u8 pad11;
    s16 f12;
    s16 f14;
    u16 pad16;
    const s16 *f18;
    void *f1c;
} HwrIter;

extern u8 DecumaWord_IterGetStrokeFlags(HwrIter *it);
extern s32 DecumaWord_GetStrokeSetPointCount(HwrStrokeSet *ss);
extern s8 *DecumaWord_IterGetStrokeTemplate(HwrIter *it, int idx);
extern int DecumaWord_EvalPointWeightBit(void *mask, s32 a1, s32 ptIdx);
extern int DecumaWord_HypotInt(int x, int y);
extern void DecumaWord_CalcFineDistance(s16 *out, s32 a1, s32 a2, s32 a3, float a4, u32 a5);
extern void DecumaWord_ComputeMatchTransform(void *out, HwrStrokeSet *ss, s32 a2, s32 a3, s32 a4, u32 a5, float a6, s32 a7, s32 a8, s32 a9);

#pragma opt_lifetimes off
void DecumaWord_ScoreMaskedMatch(s16 *outScore, void *outF28, HwrStrokeSet *ss, HwrIter *it, void *mask, u8 weight, const s8 *perm) {
    s32 sumDot = 0;
    s32 sumCross = 0;
    s32 sumSq = 0;
    s32 sumPen = 0;
    s32 sumTx = 0;
    s32 sumTy = 0;
    int k;
    HwrStroke *st;
    const s16 *pdx;
    const s16 *pdy;
    const s16 *px;
    const s16 *py;
    s32 ptIdx;
    s32 dot;
    s32 cross;
    s32 sx;
    s32 sy;
    s32 cnt;
    s32 v6c;
    u8 flags;
    s8 ty;
    int i;

    flags = DecumaWord_IterGetStrokeFlags(it);
    v6c = DecumaWord_GetStrokeSetPointCount(ss);
    ptIdx = 0;

    for (i = 0; i < ss->count; i++) {
        int idx;
        int rev;
        int j;
        int step;
        s8 *tmpl;

        dot = 0;
        cross = 0;
        sx = 0;
        sy = 0;

        if (i < 6) {
            int v = perm[i];
            if (v < 0) v = -v;
            idx = v - 1;
        } else {
            idx = i;
        }
        st = ss->strokes[idx];
        cnt = 0;
        tmpl = DecumaWord_IterGetStrokeTemplate(it, i);
        if (i < 6) {
            rev = (perm[i] <= 0) ? 1 : 0;
        } else {
            rev = 0;
        }

        if (rev != 0) {
            k = 31;
            step = -1;
        } else {
            k = 0;
            step = 1;
        }

        px = st->x + k;
        py = st->y + k;
        pdx = st->dx + k;
        pdy = st->dy + k;

        for (j = 0; j < 32; j++, k += step, px += step, py += step, pdx += step, pdy += step, ptIdx++) {
            s8 tx = tmpl[j];
            ty = tmpl[j + 32];
            if (DecumaWord_EvalPointWeightBit(mask, v6c, ptIdx) != 0) {
                s8 tdx;
                s8 tdy;
                cnt++;
                if (j + 1 == 32) {
                    tdx = (s8)(tx - tmpl[j - 1]);
                    tdy = (s8)(ty - tmpl[j + 31]);
                } else {
                    tdx = (s8)(tmpl[j + 1] - tx);
                    tdy = (s8)(tmpl[j + 33] - ty);
                }
                tx = (s8)(tx + ((i < it->fe) ? 0 : it->f12));
                ty = (s8)(ty + ((i < it->fe) ? 0 : it->f14));
                dot += tdx * ((*pdx) * step);
                dot += tdy * ((*pdy) * step);
                cross -= tdx * ((*pdy) * step);
                cross += tdy * ((*pdx) * step);
                dot += tx * (*px);
                dot += ty * (*py);
                cross -= tx * (*py);
                cross += ty * (*px);
                sumSq += tx * tx + ty * ty + weight * (tdx * tdx + tdy * tdy);
                sx += tx;
                sy += ty;
            }
        }

        sumTx += sx;
        sumTy += sy;
        if (((flags >> i) & 1) && cnt != 0) {
            s32 d2 = st->sumX * sx + st->sumY * sy;
            s32 c2 = st->sumX * sy - st->sumY * sx;
            sumPen += (ss->totalCount * DecumaWord_HypotInt(cnt * dot - d2, cnt * cross - c2)) / cnt;
            sumDot += d2 / cnt;
            sumCross += c2 / cnt;
        } else {
            sumDot += dot;
            sumCross += cross;
        }
    }

    {
        s32 denom;
        s32 c = sumCross * ss->totalCount - ss->sumX * sumTy;
        denom = sumSq * ss->totalCount - sumTx * sumTx - sumTy * sumTy;
        sumDot = sumDot * ss->totalCount - ss->sumX * sumTx;
        sumDot -= ss->sumY * sumTy;
        sumCross = c + ss->sumY * sumTx;

        if (outScore != 0) {
            DecumaWord_CalcFineDistance(outScore, sumDot, sumCross, sumPen, ss->variance, denom);
        }
        if (outF28 != 0) {
            DecumaWord_ComputeMatchTransform(outF28, ss, sumDot, sumCross, sumPen, denom, ss->variance, ss->totalCount, sumTx, sumTy);
        }
    }
}
