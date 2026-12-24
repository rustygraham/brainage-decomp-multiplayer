typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    void *strokes[6];
    s32 count;
    s16 f1c;
    u16 pad1e;
    s32 f20;
    s32 sumX;
    s32 sumY;
    s32 totalCount;
    s32 variance;
} HwrStrokeSet;

typedef struct {
    u8 pad0[0x3a];
    u8 scale;
} HwrSubDict;

typedef struct {
    void *mainDict;
    HwrSubDict *subDict;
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

extern s32 _flt(s32 a, s32 b);
extern s32 _s2f(s32 a);
extern s32 _fmul(s32 a, s32 b);
extern void DecumaWord_GetStrokeSetBBox(const HwrStrokeSet *s, s32 n, s16 *outMinX, s16 *outMaxX, s16 *outMinY, s16 *outMaxY);
extern const s16 *DecumaWord_IterGetSubNode(HwrIter *it);
extern s32 DecumaWord_CheckDotBaselineRule(s16 minX, s16 maxX, s16 minY, s16 maxY, HwrIter *it, s32 minYCfg, s32 maxYCfg);
extern s32 DecumaWord_IterGetTemplateNormSq(HwrIter *it);

static inline s32 hwr_sub_y(HwrIter *it) {
    return (it->f10 != 0) ? (DecumaWord_IterGetSubNode(it)[5] + (it->f14 * it->f10) * 32) : 0;
}
static inline s32 hwr_main_y(HwrIter *it) {
    return (it->fe != 0) ? it->f18[3] : 0;
}
static inline s32 hwr_sub_x(HwrIter *it) {
    return (it->f10 != 0) ? (DecumaWord_IterGetSubNode(it)[4] + (it->f12 * it->f10) * 32) : 0;
}
static inline s32 hwr_main_x(HwrIter *it) {
    return (it->fe != 0) ? it->f18[2] : 0;
}
static inline s32 hwr_get_scale(HwrIter *it) {
    return it->subDict->scale;
}

s32 DecumaWord_CheckSmallSymbolBonus(void *a0, HwrStrokeSet *ss, HwrIter *it, s32 minY, s32 maxY) {
    s16 minXOut, maxXOut, minYOut, maxYOut;
    s32 var = ss->totalCount * DecumaWord_IterGetTemplateNormSq(it)
            - (hwr_main_x(it) + hwr_sub_x(it)) * (hwr_main_x(it) + hwr_sub_x(it))
            - (hwr_main_y(it) + hwr_sub_y(it)) * (hwr_main_y(it) + hwr_sub_y(it));
    s32 thr1 = ss->totalCount * (ss->totalCount * (hwr_get_scale(it) * hwr_get_scale(it)));
    s32 thr2 = ss->totalCount * (ss->totalCount * ((minY - maxY) * (minY - maxY)));
    if (var * 32 < thr1) {
#ifdef WEB_PORT
        float v;
        __builtin_memcpy(&v, &ss->variance, sizeof(v));
        if (32.0f * v < (float)thr2) {
            return 1;
        }
#else
        s32 f0 = _fmul(0x42000000, ss->variance);
        if (_flt(f0, _s2f(thr2)) != 0) {
            return 1;
        }
#endif
    }
    DecumaWord_GetStrokeSetBBox(ss, ss->count, &minXOut, &maxXOut, &minYOut, &maxYOut);
    return DecumaWord_CheckDotBaselineRule(minXOut, maxXOut, minYOut, maxYOut, it, minY, maxY);
}
