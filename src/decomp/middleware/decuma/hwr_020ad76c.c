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

extern s8 *DecumaWord_IterGetStrokeTemplate(HwrIter *it, int idx);
extern void DecumaWord_CalcFineDistance(s16 *out, s32 a1, s32 a2, s32 a3, float a4, u32 a5);
extern void DecumaWord_ComputeMatchTransform(void *out, HwrStrokeSet *ss, s32 a2, s32 a3, s32 a4, u32 a5, float a6, s32 a7, s32 a8, s32 a9);

void DecumaWord_ScoreSubrangeMatch(s16 *outScore, void *outF28, HwrStrokeSet *ss, HwrIter *it, int start, int end, int i, u8 weight, const s8 *perm) {
    s32 sumDot = 0;
    s32 sumCross = 0;
    s32 sumTmplSq = 0;
    s32 sumStrokeSq = 0;
    s32 cnt = 0;
    s32 sumTx = 0;
    s32 sumTy = 0;
    s32 sumSx = 0;
    s32 sumSy = 0;
    int idx;
    int rev;
    int k;
    int step;
    int j;
    HwrStroke *st;
    s8 *tmpl;
    const s16 *px;
    const s16 *py;
    s8 tdx;
    s8 tdy;
    s8 tx;
    s8 ty;
    s16 sdx;
    s16 sdy;
    s16 sx;
    s16 sy;
    s32 tmplVar;
    s32 strokeVar;

    if (i < 6) {
        int v = perm[i];
        if (v < 0) v = -v;
        idx = v - 1;
    } else {
        idx = i;
    }
    st = ss->strokes[idx];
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

    for (j = 0; j < 32; j++, px += step, py += step) {
        sx = *px;
        sy = *py;
        tx = tmpl[j];
        ty = tmpl[j + 32];
        if (j >= start && j <= end) {
            if (j + 1 == 32) {
                tdx = (s8)(tx - tmpl[j - 1]);
                tdy = (s8)(ty - tmpl[j + 31]);
                sdy = (s16)(sy - *(py - step));
                sdx = (s16)(sx - *(px - step));
            } else {
                tdx = (s8)(tmpl[j + 1] - tx);
                tdy = (s8)(tmpl[j + 33] - ty);
                sdy = (s16)(*(py + step) - sy);
                sdx = (s16)(*(px + step) - sx);
            }
            tx += (i < it->fe) ? 0 : it->f12;
            ty += (i < it->fe) ? 0 : it->f14;
            sumDot += weight * (tdx * sdx + tdy * sdy);
            sumDot += tx * sx + ty * sy;
            sumCross += weight * (tdy * sdx - tdx * sdy);
            sumCross += ty * sx - tx * sy;
            sumTmplSq += tx * tx + ty * ty + weight * (tdx * tdx + tdy * tdy);
            sumStrokeSq += sx * sx + sy * sy + weight * (sdx * sdx + sdy * sdy);
            sumTx += tx;
            sumTy += ty;
            sumSy += sy;
            sumSx += sx;
            cnt++;
        }
    }

    sumCross *= cnt;
    sumCross -= sumSx * sumTy;
    tmplVar = sumTmplSq * cnt - sumTx * sumTx - sumTy * sumTy;
    strokeVar = sumStrokeSq * cnt - sumSx * sumSx - sumSy * sumSy;
    sumDot *= cnt;
    sumDot -= sumSx * sumTx;
    sumDot -= sumSy * sumTy;
    sumCross += sumSy * sumTx;

    if (outScore != 0) {
        DecumaWord_CalcFineDistance(outScore, sumDot, sumCross, 0, (float)strokeVar, tmplVar);
    }
    if (outF28 != 0) {
        DecumaWord_ComputeMatchTransform(outF28, ss, sumDot, sumCross, 0, tmplVar, (float)strokeVar, cnt, sumTx, sumTy);
    }
}
