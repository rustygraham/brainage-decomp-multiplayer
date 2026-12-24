typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

typedef struct {
    s16 x[32];
    s16 y[32];
} HwrStroke;

typedef struct {
    HwrStroke *strokes[6];
    int count;
    s16 f1c;
    u16 pad1e;
    int f20;
    int sumX;
    int sumY;
    int totalCount;
    float variance;
} HwrStrokeSet;

typedef struct {
    u8 pad00[0x1c];
    s16 f1c;
    s16 f1e;
} HwrSubTpl;

typedef struct {
    u8 pad00[0x0e];
    u8 f0e;
    u8 pad0f;
    u8 f10;
    u8 pad11;
    s16 dx;
    s16 dy;
    u16 pad16;
    HwrSubTpl *f18;
} HwrTemplate;

extern s32 DecumaWord_IterGetStrokeFlags(HwrTemplate *tpl);
extern HwrSubTpl *DecumaWord_IterGetSubNode(HwrTemplate *tpl);
extern s8 *DecumaWord_IterGetStrokeTemplate(HwrTemplate *tpl, int idx);
extern u32 DecumaWord_ISqrtU32(u32 x);
extern u32 DecumaWord_IterGetCoarseVariance(HwrTemplate *tpl);
extern s16 DecumaWord_CalcCoarseDistance(s32 a, s32 b, u32 c, float d, u32 e);
extern s32 DecumaWord_FixedAtan2(s32 a, s32 b);

#define ABS(v) ((v) >= 0 ? (v) : -(v))

void DecumaWord_ScoreTemplateCoarse(s16 *outScore, s32 *outAngle, HwrStrokeSet *ss, HwrTemplate *tpl, s8 *order) {
    s32 mask = DecumaWord_IterGetStrokeFlags(tpl);
    s32 tplSumX = (tpl->f0e != 0 ? tpl->f18->f1c : 0)
                + (tpl->f10 != 0 ? DecumaWord_IterGetSubNode(tpl)->f1c + tpl->dx * tpl->f10 * 8 : 0);
    s32 tplSumY = (tpl->f0e != 0 ? tpl->f18->f1e : 0)
                + (tpl->f10 != 0 ? DecumaWord_IterGetSubNode(tpl)->f1e + tpl->dy * tpl->f10 * 8 : 0);
    s32 totalRe = 0;
    s32 totalIm = 0;
    u32 totalErr = 0;
    int i;
    s32 re;
    s32 im;

    for (i = 0; i < ss->count; i++) {
        int idx;
        HwrStroke *st;
        s16 *sx;
        s16 *sy;
        s8 *tx;
        s8 *ty;
        int reversed;

        re = 0;
        im = 0;
        idx = (i < 6) ? (ABS(order[i]) - 1) : i;
        st = ss->strokes[idx];
        sx = st->x;
        sy = st->y;
        tx = DecumaWord_IterGetStrokeTemplate(tpl, i);
        ty = tx + 32;
        reversed = (i < 6) ? (order[i] <= 0 ? 1 : 0) : 0;

        if (reversed != 0) {
            re += tx[0] * sx[31] + tx[4] * sx[27] + tx[8] * sx[23] + tx[13] * sx[18]
                + tx[18] * sx[13] + tx[23] * sx[8] + tx[27] * sx[4] + tx[31] * sx[0];
            re += ty[0] * sy[31] + ty[4] * sy[27] + ty[8] * sy[23] + ty[13] * sy[18]
                + ty[18] * sy[13] + ty[23] * sy[8] + ty[27] * sy[4] + ty[31] * sy[0];
            im += ty[0] * sx[31] + ty[4] * sx[27] + ty[8] * sx[23] + ty[13] * sx[18]
                + ty[18] * sx[13] + ty[23] * sx[8] + ty[27] * sx[4] + ty[31] * sx[0];
            im -= tx[0] * sy[31] + tx[4] * sy[27] + tx[8] * sy[23] + tx[13] * sy[18]
                + tx[18] * sy[13] + tx[23] * sy[8] + tx[27] * sy[4] + tx[31] * sy[0];
        } else {
            re += tx[0] * sx[0] + tx[4] * sx[4] + tx[8] * sx[8] + tx[13] * sx[13]
                + tx[18] * sx[18] + tx[23] * sx[23] + tx[27] * sx[27] + tx[31] * sx[31];
            re += ty[0] * sy[0] + ty[4] * sy[4] + ty[8] * sy[8] + ty[13] * sy[13]
                + ty[18] * sy[18] + ty[23] * sy[23] + ty[27] * sy[27] + ty[31] * sy[31];
            im += ty[0] * sx[0] + ty[4] * sx[4] + ty[8] * sx[8] + ty[13] * sx[13]
                + ty[18] * sx[18] + ty[23] * sx[23] + ty[27] * sx[27] + ty[31] * sx[31];
            im -= tx[0] * sy[0] + tx[4] * sy[4] + tx[8] * sy[8] + tx[13] * sy[13]
                + tx[18] * sy[18] + tx[23] * sy[23] + tx[27] * sy[27] + tx[31] * sy[31];
        }

        if (i >= tpl->f0e) {
            re += tpl->dx * (sx[0] + sx[4] + sx[8] + sx[13] + sx[18] + sx[23] + sx[27] + sx[31]);
            im -= tpl->dx * (sy[0] + sy[4] + sy[8] + sy[13] + sy[18] + sy[23] + sy[27] + sy[31]);
            re += tpl->dy * (sy[0] + sy[4] + sy[8] + sy[13] + sy[18] + sy[23] + sy[27] + sy[31]);
            im += tpl->dy * (sx[0] + sx[4] + sx[8] + sx[13] + sx[18] + sx[23] + sx[27] + sx[31]);
        }

        if ((mask >> i) & 1) {
            s32 dotIm;
            int shift;
            s32 dotRe;
            s32 maxV;
            u32 dist;
            s32 sumSX = sx[0] + sx[4] + sx[8] + sx[13] + sx[18] + sx[23] + sx[27] + sx[31];
            s32 sumSY = sy[0] + sy[4] + sy[8] + sy[13] + sy[18] + sy[23] + sy[27] + sy[31];
            s32 sumTX = tx[0] + tx[4] + tx[8] + tx[13] + tx[18] + tx[23] + tx[27] + tx[31];
            s32 sumTY = ty[0] + ty[4] + ty[8] + ty[13] + ty[18] + ty[23] + ty[27] + ty[31];

            shift = 0;
            if (i >= tpl->f0e) {
                sumTX += tpl->dx * 8;
                sumTY += tpl->dy * 8;
            }
            dotRe = sumSX * sumTX + sumSY * sumTY;
            dotIm = sumSX * sumTY - sumSY * sumTX;
            re = re * 8 - dotRe;
            im = im * 8 - dotIm;
            maxV = ABS(re);
            if (maxV <= ABS(im)) {
                maxV = ABS(im);
            }
            while (maxV > 32633) {
                maxV >>= 1;
                shift++;
            }
            re >>= shift;
            im >>= shift;
            dist = DecumaWord_ISqrtU32(re * re + im * im);
            totalErr += (ss->count * dist) << shift;
            totalRe += dotRe / 8;
            totalIm += dotIm / 8;
        } else {
            totalRe += re;
            totalIm += im;
        }
    }

    {
        s32 cnt8 = ((const volatile HwrStrokeSet *)ss)->count * 8;
        totalRe *= cnt8;
        totalRe -= ss->sumX * tplSumX;
        totalRe -= ss->sumY * tplSumY;
        totalIm *= cnt8;
        totalIm -= ss->sumX * tplSumY;
        totalIm += ss->sumY * tplSumX;
    }
    *outScore = DecumaWord_CalcCoarseDistance(totalRe, totalIm, totalErr, ss->variance, DecumaWord_IterGetCoarseVariance(tpl));
    *outAngle = DecumaWord_FixedAtan2(totalRe, totalIm);
}
