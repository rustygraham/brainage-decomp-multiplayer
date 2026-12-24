#include "portable_types.h"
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
    u32 pad0[2];
    s32 f08;
    s32 f0c;
} HwrCfg2;

typedef struct {
    u8 pad0[3];
    u8 kind;
} HwrGlyphInfo;

extern void *memcpy(void *dst, const void *src, csize n);
extern s32 DecumaWord_CalcAnglePenalty(s32 a0, HwrIter *it, s32 a2, s32 a3);
extern void DecumaWord_ResampleStrokeSubrange(HwrStroke *dst, const HwrStroke *src, s32 a2, s32 a3);
extern void DecumaWord_GetStrokeSetBBox(const HwrStrokeSet *s, s32 n, s16 *outMinX, s16 *outMaxX, s16 *outMinY, s16 *outMaxY);
extern void DecumaWord_ComputeStrokeDerivsAndStats(HwrStroke *st, s16 a1, const s16 *buf);
extern void DecumaWord_CopyStrokeSet(HwrStrokeSet *dst, const HwrStrokeSet *src);
extern s32 DecumaWord_CheckSmallSymbolBonus(void *a0, HwrStrokeSet *ss, HwrIter *it, s32 minY, s32 maxY);
extern s32 DecumaWord_CalcMidYPenalty(s32 a, s32 b, s32 c);
extern s32 DecumaWord_CalcHeightRatioPenalty(s32 a, s32 b, s32 c);
extern void DecumaWord_ApplyBaselineConstraints(HwrCandItem *item, HwrStrokeSet *ss, HwrIter *it, s32 minY, s32 maxY);
extern s32 DecumaWord_CalcTrimOffsetPenalty(s8 a, s8 b);
extern int DecumaWord_OptimizeStrokeTrim(HwrCandItem *item, s32 a1, s32 a2, s32 a3, HwrStrokeSet *ss, HwrStrokeSet *ss2, void *a6, s32 a7, s32 a8, s32 a9, s32 a10);
extern void DecumaWord_AddTrimPenalty(HwrCandItem *item, s32 a1);
extern void DecumaWord_CalcTrimParamsFromBest(s32 best, s32 *outA, s32 *outB);
extern HwrCandItem *DecumaWord_CandPoolNext(void *pool, s32 a1);
extern HwrCandItem *DecumaWord_CandPoolFirst(void *pool, s32 a1);
extern void DecumaWord_CandPoolInsert(void *pool, s32 score, HwrCandItem *item, s32 a3);
extern void DecumaWord_ComputeCoarseStrokeStats(HwrStrokeSet *ss);
extern void DecumaWord_ScoreTemplateCoarse(s16 *outScore, s32 *outF2c, HwrStrokeSet *ss, HwrIter *it, const void *perm);
extern void DecumaWord_ScoreTemplateFine(s16 *outScore, s32 *outF28, HwrStrokeSet *ss, HwrIter *it, u8 *perm);
extern void DecumaWord_IterSetSubOffset(HwrCandItem *item, s32 a1, s32 a2);
extern u8 DecumaWord_OffsetPermIndex(s8 a0, s32 a1);
extern const s16 *DecumaWord_IterGetSubNode(HwrIter *it);
extern s32 DecumaWord_SubDictGetNodeCount(void *subDict, s32 a1);
extern s32 DecumaWord_IterGetPermutations(HwrIter *it, const s8 **outPerms, s32 maxPerms);
extern const HwrGlyphInfo *DecumaWord_IterGetMainRec(HwrIter *it);
extern s32 DecumaWord_MainDictGetNodeCount(void *mainDict, s32 a1);
extern s32 DecumaWord_CheckDotBaselineRule(s16 minX, s16 maxX, s16 minY, s16 maxY, HwrIter *it, s32 minYCfg, s32 maxYCfg);
extern s32 DecumaWord_IterGetPosConstraint(HwrIter *it);
extern s32 DecumaWord_IterGetSizeConstraint(HwrIter *it);
extern s32 DecumaWord_IterGetTemplateNormSq(HwrIter *it);
extern void DecumaWord_IterGetTemplateYBounds(HwrIter *it, s8 *outMinY, s8 *outMaxY);
extern s32 DecumaWord_IterGetSymbolStr(HwrIter *it);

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
static inline s32 hwr_iter_valid(HwrIter *it) {
    if (it->mainDict == 0) return 0;
    if (it->subDict == 0) return 0;
    if (it->f8 == 0) return 0;
    if (it->fc < 0 || it->fc >= DecumaWord_MainDictGetNodeCount(it->mainDict, it->fe)) return 0;
    if (it->f10 != 0) {
        if (it->ff < 0 || it->ff >= DecumaWord_SubDictGetNodeCount(it->subDict, it->f10)) return 0;
    }
    return 1;
}

void DecumaWord_MatchMainPermsGrid(HwrIter *it, HwrStrokeSet *sets, s32 gridN, const s32 *offsets, HwrCandItem *best, HwrCfg2 *cfg) {
    HwrCandItem cand;
    const s8 *perms[8];
    s32 i;
    s32 nPerms;

    cand.it = *it;
    cand.f24 = DecumaWord_IterGetSymbolStr(it);
    cand.penalty = 0;
    best->score = 10000;
    nPerms = DecumaWord_IterGetPermutations(it, perms, 8);
    for (i = 0; i < nPerms; i++) {
        s32 r, c;
        memcpy(cand.perm, perms[i], it->fe);
        for (r = 0; r < gridN; r++) {
            for (c = 0; c < gridN; c++) {
                cand.f40 = (s8)offsets[r];
                cand.f41 = (s8)offsets[c];
                DecumaWord_ScoreTemplateCoarse(&cand.score, &cand.f2c, &sets[r * gridN + c], it, cand.perm);
                cand.score += DecumaWord_CalcTrimOffsetPenalty(cand.f40, cand.f41);
                cand.score += DecumaWord_CalcAnglePenalty(cand.f2c, it, cfg->f08, cfg->f0c);
                if (cand.score < best->score) {
                    *best = cand;
                }
            }
        }
    }
}

s32 DecumaWord_MatchDiacriticPerms(HwrIter *it, HwrStrokeSet *ss, HwrCandItem *best, HwrCandItem *ref, s32 off, s32 cnt, HwrCfg2 *cfg) {
    const s8 *perms[8];
    u8 savedFe = it->fe;
    s32 updated = 0;
    s32 nPerms;
    s32 i;
    it->fe = 0;
    nPerms = DecumaWord_IterGetPermutations(it, perms, 8);
    for (i = 0; i < nPerms; i++) {
        s16 score;
        s32 f2c;
        DecumaWord_ScoreTemplateCoarse(&score, &f2c, ss, it, perms[i]);
        score += DecumaWord_CalcAnglePenalty(f2c, it, cfg->f08, cfg->f0c);
        if (score < best->score) {
            s32 j;
            best->score = score;
            updated = 1;
            best->it = *it;
            best->f40 = ref->f40;
            best->f41 = ref->f41;
            for (j = 0; j < cnt; j++) {
                best->perm[off + j] = DecumaWord_OffsetPermIndex(perms[i][j], off);
            }
        }
    }
    it->fe = savedFe;
    return updated;
}

void DecumaWord_ExtractSubStrokeSet(const HwrStrokeSet *src, s32 off, s32 cnt, HwrStrokeSet *dst) {
    s32 i;
    dst->count = cnt;
    dst->f1c = 8;
    dst->f20 = 0;
    for (i = 0; i < cnt; i++) {
        dst->strokes[i] = src->strokes[off + i];
    }
    DecumaWord_ComputeCoarseStrokeStats(dst);
}

void DecumaWord_ScoreCombinedCandidate(HwrCandItem *item, const HwrStrokeSet *ss, s32 a2, s32 a3, HwrCfg2 *cfg) {
    HwrStroke tmpStroke;
    HwrStrokeSet tmpSet;
    tmpSet = *ss;
    tmpSet.strokes[0] = &tmpStroke;
    item->f24 = DecumaWord_IterGetSymbolStr(&item->it);
    DecumaWord_IterSetSubOffset(item, a2, a3);
    DecumaWord_ResampleStrokeSubrange(tmpSet.strokes[0], ss->strokes[0], (item->f40 * 128) / 32, ((32 - item->f41) * 128) / 32);
    DecumaWord_ComputeStrokeDerivsAndStats(tmpSet.strokes[0], ss->f1c, 0);
    DecumaWord_ComputeCoarseStrokeStats(&tmpSet);
    DecumaWord_ScoreTemplateCoarse(&item->score, &item->f2c, &tmpSet, &item->it, item->perm);
    item->score += DecumaWord_CalcTrimOffsetPenalty(item->f40, item->f41);
    item->score += DecumaWord_CalcAnglePenalty(item->f2c, &item->it, cfg->f08, cfg->f0c);
}
