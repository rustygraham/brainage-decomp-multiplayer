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
    void *useSub;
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
    void *mainDict;
    void *f04;
    void *subDict;
} HwrDictCtx;

extern void DecumaWord_GetStrokeSetBBox(const HwrStrokeSet *s, s32 n, s16 *outMinX, s16 *outMaxX, s16 *outMinY, s16 *outMaxY);
extern s32 DecumaWord_CalcPruneKeepCount(void *pool);
extern void DecumaWord_RefineCandidates(void *pool2, HwrStrokeSet *ss, void *a2, void *pool1, s32 *pMinY, s32 *pMaxY);
extern void DecumaWord_SearchDictCandidates(HwrDictCtx *dctx, void *pool1, HwrStrokeSet *ss, void *a3, HwrCfg *cfg);
extern void DecumaWord_InitDotCandItem(HwrCandItem *items, HwrStrokeSet *ss, s32 a2, HwrIter *it);
extern void DecumaWord_ResetCandArrayMaxScore(HwrCandItem *items, s32 maxItems);
extern s32 DecumaWord_CompactAndSortCandPool(void *pool2);
extern void DecumaWord_PruneCandPool(void *pool1, s32 a1);
extern void DecumaWord_CandPoolInit(void *pool, void *buf, s32 cap, s32 mode);
extern s32 DecumaWord_IsTinyDotStrokeSet(HwrStrokeSet *ss, s32 minY, s32 maxY);
extern void DecumaWord_ApplyDisambigRule(HwrCandItem *items, s32 count, HwrStrokeSet *ss, void *f08, void *f0c, s32 mode);
extern void DecumaWord_TestCategoryMask(s32 *outA, s32 *outB, HwrIter *it, HwrFilter filter);
extern void *DecumaWord_GetMainDict(void *dict);
extern void *DecumaWord_GetSubDict(void *dict);
extern void *DecumaWord_MainDictGetMaskTable(void *mainDict);
extern s32 DecumaWord_InitDotCandidateIter(void *dict, s16 maxY, s32 minY, s32 maxYCfg, HwrIter *it, void *subDict);
extern void *DecumaWord_UserDictGetMainDict(void *p);

s32 DecumaWord_RecognizeStrokeSet(HwrCandItem *items, s32 maxItems, HwrStrokeSet *ss, void *a3, HwrCfg *cfg, HwrWork *work) {
    s32 count;
    s16 bMinY, bMaxY, bMinX, bMaxX;
    s32 minY = cfg->minY;
    s32 maxY = cfg->maxY;
    s32 outA, outB;
    HwrDictCtx dctx;
    HwrIter it;
    s32 cap;
    s32 *pMinY;
    s32 *pMaxY;
    void *mainDict;
    void *subDict;

    mainDict = DecumaWord_GetMainDict(cfg->dict);
    switch (ss->count) {
    case 1:
    case 2:
        cap = 15;
        break;
    default:
        cap = 5;
        break;
    }
    if (minY == maxY) {
        pMaxY = 0;
        pMinY = 0;
    } else {
        pMinY = &minY;
        pMaxY = &maxY;
    }
    subDict = cfg->subDict;
    if (subDict == 0) {
        subDict = DecumaWord_MainDictGetMaskTable(mainDict);
    }

    count = 0;
    DecumaWord_ResetCandArrayMaxScore(items, maxItems);
    if (DecumaWord_IsTinyDotStrokeSet(ss, minY, maxY) != 0) {
        DecumaWord_GetStrokeSetBBox(ss, ss->count, &bMinX, &bMaxX, &bMinY, &bMaxY);
        if (DecumaWord_InitDotCandidateIter(cfg->dict, bMaxY, minY, maxY, &it, subDict) != 0) {
            DecumaWord_TestCategoryMask(&outA, &outB, &it, cfg->filter);
            if (outA != 0 || outB != 0) {
                DecumaWord_InitDotCandItem(items, ss, 200, &it);
                if (outA != 0 && outB != 0) {
                    if (minY != maxY) {
                        if ((bMinY + bMaxY) / 2 > maxY) {
                            items->mode = 0;
                        } else {
                            items->mode = 1;
                        }
                    } else {
                        items->mode = 2;
                    }
                } else {
                    if (outB != 0) {
                        items->mode = 1;
                    } else {
                        items->mode = 0;
                    }
                }
                return 1;
            }
        }
    }

    DecumaWord_CandPoolInit(work->pool1, work->buf_83c, cap, 2);
    dctx.subDict = subDict;
    dctx.mainDict = DecumaWord_GetMainDict(cfg->dict);
    dctx.f04 = DecumaWord_GetSubDict(cfg->dict);
    DecumaWord_SearchDictCandidates(&dctx, work->pool1, ss, a3, cfg);
    if (cfg->useSub != 0) {
        dctx.mainDict = DecumaWord_UserDictGetMainDict(cfg->useSub);
        dctx.subDict = DecumaWord_MainDictGetMaskTable(dctx.mainDict);
        dctx.f04 = DecumaWord_GetSubDict(cfg->dict);
        DecumaWord_SearchDictCandidates(&dctx, work->pool1, ss, a3, cfg);
    }

    if (work->pool1_count > 0) {
        s32 i;
        DecumaWord_PruneCandPool(work->pool1, DecumaWord_CalcPruneKeepCount(work->pool1));
        DecumaWord_CandPoolInit(work->pool2, items, maxItems, 1);
        DecumaWord_RefineCandidates(work->pool2, ss, a3, work->pool1, pMinY, pMaxY);
        count = DecumaWord_CompactAndSortCandPool(work->pool2);
        DecumaWord_ApplyDisambigRule(items, count, ss, cfg->f08, cfg->f0c, 4);
        for (i = count - 1; i >= 0; i--) {
            items[i].penalty -= items[0].penalty / 2;
        }
    }

    return count;
}
