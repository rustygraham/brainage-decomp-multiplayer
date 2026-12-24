#include "portable_types.h"
#ifdef NON_MATCHING
#define __builtin__clear(dst, len) __builtin_memset((dst), 0, (len))
#endif
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u32 lo;
    u32 hi;
} Mask64;

typedef struct {
    u8 pad0[1];
    u8 maxStrokes;
} HwrMainDict;

typedef struct {
    u16 maxSubStrokes;
    u8 pad2[0x38];
    u8 scale;
} HwrSubDict;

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
    HwrMainDict *mainDict;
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
    void *f18;
    void *f1c;
} HwrIter;

typedef struct {
    s32 v[6];
} HwrMat6;

typedef struct {
    HwrIter it;
    s16 score;
    s16 penalty;
    s32 f24;
    HwrMat6 mat;
    s8 f40;
    s8 f41;
    u8 perm[6];
    s32 mode;
} HwrCandItem;

typedef struct HwrCandNode {
    struct HwrCandNode *next;
    s32 score;
    HwrCandItem *item;
} HwrCandNode;

typedef struct {
    HwrCandItem *items;
    HwrCandNode nodes[15];
    HwrCandNode *freeList;
    u32 padbc[2];
    HwrCandNode *head;
    u32 padc8[2];
    s32 maxCap;
    s32 dupLimit;
    s32 count;
    HwrCandNode *cursor;
} HwrCandPool;

typedef struct {
    u8 *arr;
    s32 count;
} HwrCandList;

typedef struct {
    HwrIter it;
    s32 f20;
    s32 f24;
    s32 f28;
    s32 f2c;
    HwrCandList *f30;
    s32 f34;
} HwrMainIter;

typedef struct {
    u32 mask;
    s32 count;
    HwrIter it;
} HwrSubIter;

typedef struct {
    Mask64 mask;
    s32 f08;
    s32 f0c;
} HwrCfg2;

typedef struct {
    s32 x;
    s32 y;
} Vec2i;

typedef struct {
    s32 v[2];
} Offsets2;

extern const Offsets2 data_020d2b54;

extern void *memcpy(void *dst, const void *src, csize n);
extern void DecumaIso_ResampleStrokeSubrange(HwrStroke *dst, const HwrStroke *src, s32 a2, s32 a3);
extern void DecumaIso_GetStrokeSetCentroid(const HwrStrokeSet *s, s32 lo, s32 hi, s16 *outX, s16 *outY);
extern void DecumaIso_GetStrokeSetBBox(const HwrStrokeSet *s, s32 n, s16 *outMinX, s16 *outMaxX, s16 *outMinY, s16 *outMaxY);
extern void DecumaIso_ComputeStrokeDerivsAndStats(HwrStroke *st, s16 a1, const s16 *buf);
extern void DecumaIso_CopyStrokeSet(HwrStrokeSet *dst, const HwrStrokeSet *src);
extern void DecumaIso_ScoreCombinedCandidate(HwrCandItem *item, const HwrStrokeSet *ss, s32 a2, s32 a3, HwrCfg2 *cfg);
extern void DecumaIso_ExtractSubStrokeSet(const HwrStrokeSet *src, s32 off, s32 cnt, HwrStrokeSet *dst);
extern s32 DecumaIso_MatchDiacriticPerms(HwrIter *it, HwrStrokeSet *ss, HwrCandItem *best, HwrCandItem *ref, s32 off, s32 cnt, HwrCfg2 *cfg);
extern void DecumaIso_MatchMainPermsGrid(HwrIter *it, HwrStrokeSet *sets, s32 gridN, const s32 *offsets, HwrCandItem *best, HwrCfg2 *cfg);
extern void DecumaIso_SetCandCaseMode(HwrCandItem *item, s32 a, s32 b);
extern s32 DecumaIso_PoolContainsSubNode(HwrCandPool *pool, s32 target);
extern void DecumaIso_TransformSubCentroid(Vec2i *out, const void *mat, const HwrStrokeSet *s, s32 n);
extern int DecumaIso_CompactAndSortCandPool(HwrCandPool *pool);
extern void DecumaIso_CandPoolInsert(HwrCandPool *pool, s32 score, HwrCandItem *item, s32 a3);
extern void DecumaIso_CandPoolInit(HwrCandPool *pool, HwrCandItem *items, s32 cap, s32 dupLimit);
extern void DecumaIso_ComputeCoarseStrokeStats(HwrStrokeSet *ss);
extern void *DecumaIso_MainIterGetCurrentCand(HwrMainIter *m);
extern s32 DecumaIso_SubIterNext(HwrSubIter *s);
extern void DecumaIso_SubIterInit(HwrSubIter *s, HwrIter *src, s32 b);
extern s32 DecumaIso_MainIterNext(HwrMainIter *m);
extern void DecumaIso_MainIterInit(HwrMainIter *m, s32 a, s32 b, HwrIter *src, HwrCandList *list);
extern void DecumaIso_TestCategoryMask(s32 *out0, s32 *out1, HwrIter *it, Mask64 m);
extern u8 *DecumaIso_IterGetSubNode(HwrIter *it);
extern u16 DecumaIso_IterGetAnglePeriod(HwrIter *it);
extern void DecumaIso_IterGetTemplateYBounds(HwrIter *it, s8 *outMinY, s8 *outMaxY);
extern void DecumaIso_IterGetTemplateXBounds(HwrIter *it, s8 *outMinX, s8 *outMaxX);

static inline s16 hwr_get_scale(HwrIter *it) {
    return it->subDict->scale;
}

void DecumaIso_SearchDictCandidates(HwrIter *dict, HwrCandPool *outPool, HwrStrokeSet *ss, HwrCandList *candLists, HwrCfg2 *cfg) {
    s32 maxSub;

    maxSub = dict->subDict->maxSubStrokes;
    if (maxSub >= ss->count - 1) {
        maxSub = ss->count - 1;
    }
    if (ss->count > dict->mainDict->maxStrokes) {
        return;
    }

    {
        Offsets2 offsets = data_020d2b54;
        HwrStrokeSet sets[4] = { 0 };
        HwrStroke strokes[4] = { 0 };
        HwrCandList emptyList;
        HwrMainIter mainIter0;
        s32 i, j, k;
        s32 subCount;

        for (i = 0; i < 2; i++) {
            s32 x0 = (offsets.v[i] * 128) / 32;
            for (j = 0; j < 2; j++) {
                s32 idx = i * 2 + j;
                HwrStrokeSet *dstSet = &sets[idx];
                HwrStroke *dstStroke = &strokes[idx];
                for (k = 1; k < ss->count; k++) {
                    dstSet->strokes[k] = ss->strokes[k];
                }
                dstSet->strokes[0] = dstStroke;
                DecumaIso_CopyStrokeSet(dstSet, ss);
                DecumaIso_ResampleStrokeSubrange(dstStroke, ss->strokes[0], x0, ((32 - offsets.v[j]) * 128) / 32);
                DecumaIso_ComputeStrokeDerivsAndStats(dstSet->strokes[0], ss->f1c, 0);
                DecumaIso_ComputeCoarseStrokeStats(dstSet);
            }
        }

        emptyList.count = -1;
        DecumaIso_MainIterInit(&mainIter0, ss->count, 0, dict, &emptyList);
        while (DecumaIso_MainIterNext(&mainIter0) != 0) {
            s32 f0, f1;
            DecumaIso_TestCategoryMask(&f0, &f1, &mainIter0.it, cfg->mask);
            if (f0 != 0 || f1 != 0) {
                HwrCandItem cand0;
                DecumaIso_MatchMainPermsGrid(&mainIter0.it, sets, 2, offsets.v, &cand0, cfg);
                DecumaIso_SetCandCaseMode(&cand0, f0, f1);
                DecumaIso_CandPoolInsert(outPool, cand0.score + cand0.penalty, &cand0, 0);
            }
        }

        for (subCount = 1; subCount <= maxSub; subCount++) {
            s32 mainCount = ss->count - subCount;
            HwrCandItem poolItems[4];
            HwrCandPool tmpPool;
            HwrMainIter mainIter1;

            DecumaIso_CandPoolInit(&tmpPool, poolItems, 4, 2);
            __builtin__clear(poolItems, sizeof(poolItems));

            if (candLists != 0) {
                DecumaIso_MainIterInit(&mainIter1, mainCount, subCount, dict, &candLists[subCount - 1]);
                while (DecumaIso_MainIterNext(&mainIter1) != 0) {
                    HwrCandItem tmpCand1 = *(HwrCandItem *)DecumaIso_MainIterGetCurrentCand(&mainIter1);
                    DecumaIso_CandPoolInsert(&tmpPool, 0, &tmpCand1, 0);
                }
            } else {
                s32 a, b;
                emptyList.count = -1;
                DecumaIso_MainIterInit(&mainIter1, mainCount, subCount, dict, &emptyList);
                for (a = 0; a < 2; a++) {
                    for (b = 0; b < 2; b++) {
                        sets[a * 2 + b].count = mainCount;
                        DecumaIso_ComputeCoarseStrokeStats(&sets[a * 2 + b]);
                    }
                }
                while (DecumaIso_MainIterNext(&mainIter1) != 0) {
                    HwrCandItem tmpCand2;
                    DecumaIso_MatchMainPermsGrid(&mainIter1.it, sets, 2, offsets.v, &tmpCand2, cfg);
                    DecumaIso_CandPoolInsert(&tmpPool, tmpCand2.score + tmpCand2.penalty, &tmpCand2, 0);
                }
            }

            {
                s16 poolCount = (s16)tmpPool.count;
                if (tmpPool.count > 0) {
                    HwrCandList tmpList;
                    HwrStrokeSet subStrokeSet;
                    s16 mainMinX, mainMaxX, mainMinY, mainMaxY;
                    s16 subMinX, subMaxX, subCx, subCy, subMinY, subMaxY;

                    DecumaIso_CompactAndSortCandPool(&tmpPool);
                    tmpList.arr = (u8 *)poolItems;
                    tmpList.count = poolCount;
                    DecumaIso_ExtractSubStrokeSet(ss, mainCount, subCount, &subStrokeSet);
                    DecumaIso_GetStrokeSetBBox(ss, mainCount, &mainMinX, &mainMaxX, &mainMinY, &mainMaxY);
                    DecumaIso_GetStrokeSetBBox(&subStrokeSet, subCount, &subMinX, &subMaxX, &subMinY, &subMaxY);
                    DecumaIso_GetStrokeSetCentroid(&subStrokeSet, 0, subCount - 1, &subCx, &subCy);
                    subCx -= mainMinX;
                    subCy -= mainMaxY;

                    DecumaIso_MainIterInit(&mainIter1, mainCount, subCount, dict, &tmpList);
                    while (DecumaIso_MainIterNext(&mainIter1) != 0) {
                        HwrCandItem *ref = (HwrCandItem *)DecumaIso_MainIterGetCurrentCand(&mainIter1);
                        HwrCandItem bestSubCand;
                        s8 minX_d, maxX_d, minY_d, maxY_d;
                        HwrSubIter subIter;

                        bestSubCand.score = 10000;
                        bestSubCand.penalty = 0;
                        memcpy(bestSubCand.perm, ref->perm, mainIter1.it.fe);
                        DecumaIso_IterGetTemplateXBounds(&mainIter1.it, &minX_d, &maxX_d);
                        DecumaIso_IterGetTemplateYBounds(&mainIter1.it, &minY_d, &maxY_d);
                        DecumaIso_SubIterInit(&subIter, &mainIter1.it, subCount);

                        while (DecumaIso_SubIterNext(&subIter) != 0) {
                            s32 subFlag0, subFlag1;
                            s32 updated;
                            if (candLists != 0) {
                                s8 subId = (subIter.it.f10 == 0) ? -1 : *DecumaIso_IterGetSubNode(&subIter.it);
                                if (DecumaIso_PoolContainsSubNode(outPool, subId) != 0) {
                                    continue;
                                }
                            }
                            DecumaIso_TestCategoryMask(&subFlag0, &subFlag1, &subIter.it, cfg->mask);
                            if (subFlag0 == 0 && subFlag1 == 0) {
                                continue;
                            }
                            if (subCount == 1 && subIter.it.ff == 8 &&
                                (subMaxX - subMinX) <= (mainMaxY - mainMinY) / 8 &&
                                (subMaxY - subMinY) <= (mainMaxY - mainMinY) / 8 &&
                                ((subIter.mask >> 8) & 1) != 0) {
                                bestSubCand.score = 1;
                                updated = 1;
                                bestSubCand.it = subIter.it;
                                bestSubCand.f40 = ref->f40;
                                bestSubCand.f41 = ref->f41;
                                bestSubCand.perm[mainCount] = (u8)(mainCount + 1);
                            } else {
                                updated = DecumaIso_MatchDiacriticPerms(&subIter.it, &subStrokeSet, &bestSubCand, ref, mainCount, subCount, cfg);
                            }
                            if (updated != 0) {
                                DecumaIso_SetCandCaseMode(&bestSubCand, subFlag0, subFlag1);
                            }
                        }

                        if (bestSubCand.score != 10000 && mainMaxY - mainMinY > 0) {
                            s16 scale = (s16)(s32)bestSubCand.it.subDict->scale;
                            s16 clampHi = -scale;
                            s16 clampLo = -(scale * 5) / 2;
                            s16 dy;
                            s32 dx;
                            if (candLists != 0) {
                                Vec2i vec;
                                bestSubCand.it.fe = (u8)mainCount;
                                if (DecumaIso_IterGetAnglePeriod(&ref->it) == 0) {
                                    HwrMat6 mat = ref->mat;
                                    mat.v[1] = 0;
                                    DecumaIso_TransformSubCentroid(&vec, &mat, ss, subCount);
                                } else {
                                    DecumaIso_TransformSubCentroid(&vec, &ref->mat, ss, subCount);
                                }
                                dy = (s16)vec.y;
                            } else {
                                dy = (s16)((subCy * (maxY_d - minY_d)) / (mainMaxY - mainMinY));
                            }
                            bestSubCand.it.fe = (u8)mainCount;
                            dx = (s16)((maxX_d + minX_d) / 2);
                            dy = (dy < clampHi) ? dy : clampHi;
                            dy = (dy > clampLo) ? dy : clampLo;
                            dx = (s16)((dx < maxX_d) ? dx : maxX_d);
                            dx = (s16)((dx > minX_d) ? dx : minX_d);
                            DecumaIso_ScoreCombinedCandidate(&bestSubCand, ss, dx, dy, cfg);
                            DecumaIso_CandPoolInsert(outPool, bestSubCand.score + bestSubCand.penalty, &bestSubCand, 0);
                        }
                    }
                }
            }
        }
    }
}
