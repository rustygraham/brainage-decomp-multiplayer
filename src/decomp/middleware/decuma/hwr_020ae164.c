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
    u8 pad0[8];
    s16 f8;
    s16 fa;
    u32 padc;
    s32 f10;
} HwrSubNode;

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
extern s8 *DecumaWord_IterGetStrokeTemplate(HwrIter *it, int idx);
extern int DecumaWord_HypotInt(int x, int y);
extern void DecumaWord_CalcFineDistance(s16 *out, s32 a1, s32 a2, s32 a3, float a4, u32 a5);
extern void DecumaWord_ComputeMatchTransform(void *out, HwrStrokeSet *ss, s32 a2, s32 a3, s32 a4, u32 a5, float a6, s32 a7, s32 a8, s32 a9);
extern HwrSubNode *DecumaWord_IterGetSubNode(HwrIter *it);
extern int DecumaWord_IterGetTemplateNormSq(HwrIter *it);

void DecumaWord_ScoreTemplateFine(s16 *outScore, void *outF28, HwrStrokeSet *ss, HwrIter *it, const s8 *perm) {
    s32 sumDot = 0;
    s32 sumCross = 0;
    s32 sumPen = 0;
    s32 totalPts;
    s32 flags = DecumaWord_IterGetStrokeFlags(it);
    int i;

    totalPts = 0;
    for (i = 0; i < ss->count; i++) {
        int idx;
        HwrStroke *st;
        s32 dot;
        s32 cross;
        s8 *tmpl;
        int rev;
        const s16 *px;
        const s16 *py;
        int j;
        const s16 *pdx;
        const s16 *pdy;

        if (i < 6) {
            int v = perm[i];
            if (v < 0) v = -v;
            idx = v - 1;
        } else {
            idx = i;
        }
        st = ss->strokes[idx];
        dot = 0;
        cross = 0;
        tmpl = DecumaWord_IterGetStrokeTemplate(it, i);
        if (i < 6) {
            rev = (perm[i] <= 0) ? 1 : 0;
        } else {
            rev = 0;
        }

        if (rev != 0) {
            px = st->x + 31;
            py = st->y;
            py += 31;
            for (j = 0; j < 32; j++, px--, py--) {
                s8 tx = tmpl[j];
                s8 ty = tmpl[j + 32];
                s16 x = *px;
                s16 y = *py;
                dot += tx * x + ty * y;
                cross += ty * x - tx * y;
            }
            pdx = st->dx;
            pdy = st->dy;
            pdx += 31;
            pdy += 31;
            for (j = 0; j < 31; j++, pdx--, pdy--) {
                s8 tdx = (s8)(tmpl[j + 1] - tmpl[j]);
                s8 tdy = (s8)(tmpl[j + 33] - tmpl[j + 32]);
                dot -= tdx * (*pdx) + tdy * (*pdy);
                cross -= tdy * (*pdx) - tdx * (*pdy);
            }
            {
                s8 tdx = (s8)(tmpl[j] - tmpl[j - 1]);
                s8 tdy = (s8)(tmpl[j + 32] - tmpl[j + 31]);
                dot -= tdx * (*pdx) + tdy * (*pdy);
                cross -= tdy * (*pdx) - tdx * (*pdy);
            }
        } else {
            px = st->x;
            py = st->y;
            for (j = 0; j < 32; j++, px++, py++) {
                s8 tx = tmpl[j];
                s8 ty = tmpl[j + 32];
                dot += tx * (*px) + ty * (*py);
                cross += ty * (*px) - tx * (*py);
            }
            pdx = st->dx;
            pdy = st->dy;
            for (j = 0; j < 31; j++, pdx++, pdy++) {
                s8 tdx = (s8)(tmpl[j + 1] - tmpl[j]);
                s8 tdy = (s8)(tmpl[j + 33] - tmpl[j + 32]);
                dot += tdx * (*pdx) + tdy * (*pdy);
                cross += tdy * (*pdx) - tdx * (*pdy);
            }
            {
                s8 tdx = (s8)(tmpl[j] - tmpl[j - 1]);
                s8 tdy = (s8)(tmpl[j + 32] - tmpl[j + 31]);
                dot += tdx * (*pdx) + tdy * (*pdy);
                cross += tdy * (*pdx) - tdx * (*pdy);
            }
        }

        totalPts += 32;
        if (i >= it->fe) {
            dot += it->f12 * st->sumX;
            dot += it->f14 * st->sumY;
            cross += it->f14 * st->sumX;
            cross -= it->f12 * st->sumY;
        }

        if ((flags >> i) & 1) {
            s32 sx = 0;
            s32 sy = 0;
            s32 d2, c2;
            for (j = 0; j < 32; j++) {
                sx += tmpl[j];
                sy += tmpl[j + 32];
            }
            if (i >= it->fe) {
                sx += it->f12 * 32;
                sy += it->f14 * 32;
            }
            d2 = st->sumX * sx + st->sumY * sy;
            c2 = st->sumX * sy - st->sumY * sx;
            sumPen += ss->count * DecumaWord_HypotInt(dot * 32 - d2, cross * 32 - c2);
            sumDot += d2 / 32;
            sumCross += c2 / 32;
        } else {
            sumDot += dot;
            sumCross += cross;
        }
    }

    {
        s32 tx = ((it->f10 != 0) ? (DecumaWord_IterGetSubNode(it)->f8 + (it->f12 * it->f10) * 32) : 0)
               + ((it->fe != 0) ? it->f18[2] : 0);
        s32 ty = ((it->f10 != 0) ? (DecumaWord_IterGetSubNode(it)->fa + (it->f14 * it->f10) * 32) : 0)
               + ((it->fe != 0) ? it->f18[3] : 0);
        s32 subSq, mainSq, totalSq, denom;

        sumDot *= ss->totalCount;
        sumDot -= ss->sumX * tx;
        sumDot -= ss->sumY * ty;
        sumCross *= ss->totalCount;
        sumCross -= ss->sumX * ty;
        sumCross += ss->sumY * tx;

        subSq = (it->f10 != 0) ? DecumaWord_IterGetSubNode(it)->f10 : 0;
        mainSq = (it->fe != 0) ? *(const s32 *)((const u8 *)it->f18 + 0xc) : 0;
        totalSq = ss->f1c * (mainSq + subSq) + DecumaWord_IterGetTemplateNormSq(it);
        denom = totalPts * totalSq - tx * tx - ty * ty;

        if (outScore != 0) {
            DecumaWord_CalcFineDistance(outScore, sumDot, sumCross, sumPen, ss->variance, denom);
        }
        if (outF28 != 0) {
            DecumaWord_ComputeMatchTransform(outF28, ss, sumDot, sumCross, sumPen, denom, ss->variance, ss->totalCount, tx, ty);
        }
    }
}
