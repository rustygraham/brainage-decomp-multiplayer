typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s16 x[32];
    s16 y[32];
    u32 pad80[32];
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
    u32 a;
    u32 b;
} HwrFilter;

typedef struct {
    HwrFilter filter;
    void *f08;
    void *f0c;
    s16 minY;
    s16 maxY;
    void *dict;
    s32 useSub;
    void *subDict;
} HwrCfg;

typedef struct {
    u8 pad0[0x20];
} HwrIter;

typedef struct {
    HwrIter it;
    s16 score;
    s16 penalty;
    u32 pad24[7];
    s8 f40;
    s8 f41;
    u16 pad42;
    u32 pad44;
    s32 mode;
} HwrCandItem;

typedef struct {
    u8 pad0[0x83c];
    u8 buf_83c[0x474];
    u8 pool1[0xd8];
    s32 pool1_count;
    u32 pad_d8c;
    u8 pool2[0x100];
} HwrWork;

typedef struct {
    s16 minVal;
    s16 minSlope;
    s16 maxVal;
    s16 maxSlope;
} HwrRange;

typedef struct {
    void *mainDict;
    void *f04;
    void *subDict;
} HwrDictCtx;

extern s16 data_020c84ec;

extern void DecumaWord_ComputeStrokeSetStats(HwrStrokeSet *ss, s32 a1, s16 a2);
extern void DecumaWord_GetStrokeSetBBox(const HwrStrokeSet *s, s32 n, s16 *outMinX, s16 *outMaxX, s16 *outMinY, s16 *outMaxY);
extern void DecumaWord_ComputeStrokeDerivsAndStats(HwrStroke *st, s16 a1, const s16 *buf);
extern s32 DecumaWord_GetStrokeSetPointCount(const HwrStrokeSet *ss);
extern s32 DecumaWord_CalcPruneKeepCount(void *pool);
extern void DecumaWord_RefineCandidates(void *pool2, HwrStrokeSet *ss, void *a2, void *pool1, s32 *pMinY, s32 *pMaxY);
extern void DecumaWord_SearchDictCandidates(HwrDictCtx *dctx, void *pool1, HwrStrokeSet *ss, void *a3, HwrCfg *cfg);
extern int DecumaWord_FillPointWeightMask(s32 a0, s16 *buf, s32 k, s32 off, s32 len);
extern void DecumaWord_InitDotCandItem(HwrCandItem *items, HwrStrokeSet *ss, s32 a2, HwrIter *it);
extern void DecumaWord_ResetCandArrayMaxScore(HwrCandItem *items, s32 maxItems);
extern s32 DecumaWord_CompactAndSortCandPool(void *pool2);
extern void DecumaWord_PruneCandPool(void *pool1, s32 a1);
extern void DecumaWord_CandPoolInit(void *pool, void *buf, s32 cap, s32 mode);
extern s32 DecumaWord_IsTinyDotStrokeSet(HwrStrokeSet *ss, s32 minY, s32 maxY);
extern void DecumaWord_ApplyDisambigRule(HwrCandItem *items, s32 count, HwrStrokeSet *ss, void *f08, void *f0c, s32 mode);
extern s32 DecumaWord_WrapSignedMod(s32 a0, s32 a1);
extern void DecumaWord_TestCategoryMask(s32 *outA, s32 *outB, HwrIter *it, HwrFilter filter);
extern void *DecumaWord_GetMainDict(void *dict);
extern void *DecumaWord_GetSubDict(void *dict);
extern const HwrRange *DecumaWord_IterGetAngleRange(void *a0);
extern s32 DecumaWord_IterGetAnglePeriod(void *a0);
extern void *DecumaWord_MainDictGetMaskTable(void);
extern s32 DecumaWord_InitDotCandidateIter(void *dict, s16 maxY, s32 minY, s32 maxYCfg, HwrIter *it, void *subDict);
extern void *DecumaWord_UserDictGetMainDict(void);

void DecumaWord_ComputeStrokeSetStats(HwrStrokeSet *ss, s32 a1, s16 a2) {
    s32 i;
    u32 sumSq = 0;
    s32 shift = 0;
    ss->f1c = a2;
    ss->f20 = a1;
    ss->sumX = 0;
    ss->sumY = 0;
    ss->variance = 0.0f;
    ss->totalCount = 0;
    for (i = 0; i < ss->count; i++) {
        HwrStroke *st = ss->strokes[i];
        ss->sumX += st->sumX;
        ss->sumY += st->sumY;
        while (sumSq > sumSq + (st->sumSq >> shift)) {
            shift++;
            sumSq >>= 1;
        }
        sumSq += st->sumSq >> shift;
        ss->totalCount += st->count;
    }
    ss->variance = (float)(1 << shift);
    ss->variance *= (float)sumSq;
    ss->variance *= (float)ss->totalCount;
    ss->variance -= (float)ss->sumX * (float)ss->sumX;
    ss->variance -= (float)ss->sumY * (float)ss->sumY;
    if (ss->variance < 1.0) {
        ss->variance = 1.0f;
    }
}
