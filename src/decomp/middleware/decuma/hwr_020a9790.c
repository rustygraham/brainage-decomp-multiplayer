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

typedef struct {
    HwrIter it;
    s16 score;
    s16 penalty;
    s32 f24;
    s32 f28;
    s32 f2c;
    u32 pad30[4];
    s8 f40;
    s8 f41;
    u8 perm[6];
    s32 mode;
} HwrCandItem;

typedef struct {
    u8 pad0[3];
    u8 kind;
} HwrGlyphInfo;

extern s32 DecumaWord_CalcAnglePenalty(s32 a0, HwrIter *it, s32 a2, s32 a3);
extern void DecumaWord_GetStrokeSetBBox(const HwrStrokeSet *s, s32 n, s16 *outMinX, s16 *outMaxX, s16 *outMinY, s16 *outMaxY);
extern void DecumaWord_CopyStrokeSet(HwrStrokeSet *dst, const HwrStrokeSet *src);
extern s32 DecumaWord_CheckSmallSymbolBonus(void *a0, HwrStrokeSet *ss, HwrIter *it, s32 minY, s32 maxY);
extern s32 DecumaWord_CalcMidYPenalty(s32 a, s32 b, s32 c);
extern s32 DecumaWord_CalcHeightRatioPenalty(s32 a, s32 b, s32 c);
extern void DecumaWord_ApplyBaselineConstraints(HwrCandItem *item, HwrStrokeSet *ss, HwrIter *it, s32 minY, s32 maxY);
extern int DecumaWord_OptimizeStrokeTrim(HwrCandItem *item, s32 a1, s32 a2, s32 a3, HwrStrokeSet *ss, HwrStrokeSet *ss2, void *a6, s32 a7, s32 a8, s32 a9, s32 a10);
extern void DecumaWord_AddTrimPenalty(HwrCandItem *item, s32 a1);
extern void DecumaWord_CalcTrimParamsFromBest(s32 best, s32 *outA, s32 *outB);
extern HwrCandItem *DecumaWord_CandPoolNext(void *pool, s32 a1);
extern HwrCandItem *DecumaWord_CandPoolFirst(void *pool, s32 a1);
extern void DecumaWord_CandPoolInsert(void *pool, s32 score, HwrCandItem *item, s32 a3);
extern void DecumaWord_ScoreTemplateFine(s16 *outScore, s32 *outF28, HwrStrokeSet *ss, HwrIter *it, u8 *perm);
extern s32 DecumaWord_SubDictGetNodeCount(void *subDict, s32 a1);
extern const HwrGlyphInfo *DecumaWord_IterGetMainRec(HwrIter *it);
extern s32 DecumaWord_MainDictGetNodeCount(void *mainDict, s32 a1);
extern s32 DecumaWord_IterGetPosConstraint(HwrIter *it);
extern s32 DecumaWord_IterGetSizeConstraint(HwrIter *it);
extern void DecumaWord_IterGetTemplateYBounds(HwrIter *it, s8 *outMinY, s8 *outMaxY);

static inline s32 hwr_get_scale(HwrIter *it) {
    return it->subDict->scale;
}

#define HWR_ITER_VALID(it) \
    ((it)->mainDict != 0 && \
     (it)->subDict != 0 && \
     (it)->f8 != 0 && \
     (it)->fc >= 0 && (it)->fc < DecumaWord_MainDictGetNodeCount((it)->mainDict, (it)->fe) && \
     ((it)->f10 == 0 || ((it)->ff >= 0 && (it)->ff < DecumaWord_SubDictGetNodeCount((it)->subDict, (it)->f10))))

void DecumaWord_RefineCandidates(void *pool2, HwrStrokeSet *ss, void *a2, void *pool1, s32 *pMinY, s32 *pMaxY) {
    s32 best = 2000;
    HwrCandItem *item;
    HwrStroke tmpStroke = {0};
    HwrStrokeSet tmpSet = {0};
    s32 i;
    s32 outA, outB;
    HwrIter it;
    HwrCandItem cand;

    tmpSet.strokes[0] = &tmpStroke;
    for (i = 1; i < ss->count; i++) {
        tmpSet.strokes[i] = ss->strokes[i];
    }
    DecumaWord_CopyStrokeSet(&tmpSet, ss);
    tmpSet.f1c = 8;

    item = DecumaWord_CandPoolFirst(pool1, 0);
    while (item != 0) {
        DecumaWord_ScoreTemplateFine(&item->score, &item->f28, ss, &item->it, item->perm);
        item->penalty = DecumaWord_CalcAnglePenalty(item->f2c, &item->it, 0, 1000);
        if (best >= item->score + item->penalty) {
            best = item->score + item->penalty;
        }
        item = DecumaWord_CandPoolNext(pool1, 0);
    }

    DecumaWord_CalcTrimParamsFromBest(best, &outA, &outB);
    item = DecumaWord_CandPoolFirst(pool1, 0);
    while (item != 0) {
        it = item->it;
        if (HWR_ITER_VALID(&it)) {
            cand = *item;
            cand.penalty = 0;
            DecumaWord_OptimizeStrokeTrim(&cand, 0, 8, 0, ss, &tmpSet, a2, 0, 0, 0, outB);
            if (cand.f40 != 0 || cand.f41 != 0) {
                DecumaWord_ScoreTemplateFine(&cand.score, &cand.f28, &tmpSet, &it, cand.perm);
                DecumaWord_AddTrimPenalty(&cand, outA);
                cand.penalty += DecumaWord_CalcAnglePenalty(cand.f2c, &it, 0, 1000);
                if (cand.score + cand.penalty > item->score + item->penalty) {
                    cand = *item;
                }
            } else {
                cand = *item;
            }
            if (pMinY != 0 && pMaxY != 0) {
                if (DecumaWord_CheckSmallSymbolBonus(&cand, &tmpSet, &it, *pMinY, *pMaxY) != 0) {
                    cand.score /= 2;
                }
                DecumaWord_ApplyBaselineConstraints(&cand, &tmpSet, &it, *pMinY, *pMaxY);
            }
            DecumaWord_CandPoolInsert(pool2, cand.score + cand.penalty, &cand, 1);
        }
        item = DecumaWord_CandPoolNext(pool1, 0);
    }
}

void DecumaWord_ApplyBaselineConstraints(HwrCandItem *item, HwrStrokeSet *ss, HwrIter *it, s32 minY, s32 maxY) {
    s16 bMaxY, bMinY;
    s8 gMaxY, gMinY;
    s32 sMid, sH;
    s16 gMid, gH;
    const HwrGlyphInfo *info = DecumaWord_IterGetMainRec(it);
    s16 scale = hwr_get_scale(it);

    if (minY == maxY) {
        return;
    }
    DecumaWord_IterGetTemplateYBounds(it, &gMinY, &gMaxY);
    DecumaWord_GetStrokeSetBBox(ss, it->fe, 0, 0, &bMinY, &bMaxY);
    sMid = (((bMaxY + bMinY) / 2 - minY) * scale) / (minY - maxY);
    sH = ((bMaxY - bMinY) * scale) / (minY - maxY);
    gMid = (gMaxY + gMinY) / 2;
    gH = gMaxY - gMinY;

    if (item->mode == 2) {
        if (info->kind == 2) {
            if (-((sMid - gMid) * 2) > scale) {
                gMid -= scale;
                item->mode = 1;
            } else {
                item->mode = 0;
            }
        } else {
            s16 newH = gH * 2;
            s32 dH = newH - gH;
            if ((sH - gH) * 2 > (dH >= 0 ? dH : -dH)) {
                gMid -= (newH - gH) / 2;
                gH = newH;
                item->mode = 1;
            } else {
                item->mode = 0;
            }
        }
    } else if (item->mode == 1) {
        if (info->kind == 2) {
            gMid -= scale;
        } else {
            s16 newH = gH * 2;
            gMid -= (newH - gH) / 2;
            gH = newH;
        }
    }

    if (DecumaWord_IterGetSizeConstraint(it) < 3) {
        item->penalty += (s16)DecumaWord_CalcHeightRatioPenalty(gH, sH, scale);
    }
    if (DecumaWord_IterGetPosConstraint(it) < 3) {
        item->penalty += (s16)DecumaWord_CalcMidYPenalty(gMid, sMid, scale);
    }
}
