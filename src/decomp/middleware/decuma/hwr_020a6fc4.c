typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    int x;
    int y;
} Vec2i;

typedef struct {
    u32 lo;
    u32 hi;
} Mask64;

typedef struct {
    int f0;
    int f4;
    int f8;
    int fc;
    Vec2i pos;
} Metrics24;

typedef struct {
    s16 x;
    s16 y;
} Pt16;

typedef struct {
    Pt16 pts[37];
    u8 minIdx;
    u8 maxIdx;
} Stroke;

typedef struct {
    u8 data[0x4c];
} CandSlot;

typedef struct {
    Stroke *strokes[6];
    u8 count;
    u8 pad19[0x17];
    CandSlot cands[2];
} CharBlock;

typedef struct {
    u32 pad0[3];
    CharBlock *block;   /* 0x0c */
    u8 slotIdx;         /* 0x10 */
    u8 pad11[3];
    Vec2i pos;          /* 0x14 */
    s16 angle;          /* 0x1c */
    s16 scale;          /* 0x1e */
    s16 nodeFlags;      /* 0x20 */
    s16 penalty;        /* 0x22 */
    s16 spaceType;      /* 0x24 */
    u16 pad26;
    u8 flags;           /* 0x28 */
    u8 pad29[3];
} RecogNode;

typedef struct {
    u8 pad0[0x94bc];
    Mask64 mask;        /* 0x94bc */
    u8 pad94c4[8];
    s16 boxRight;       /* 0x94cc */
    s16 boxLeft;        /* 0x94ce */
    u8 pad94d0[8];
    int flag94d8;       /* 0x94d8 */
} HwrContext;

extern int DecumaWord_NodeGetSizeConstraint(const RecogNode *n);
extern CandSlot *DecumaWord_NodeGetCandSlot(const RecogNode *n);
extern int DecumaWord_NodeGetStrokeOrder(const RecogNode *n);
extern int DecumaWord_NodeGetAnglePeriod(const RecogNode *n);
extern void DecumaWord_NodeGetTransform(Metrics24 *out, const RecogNode *n);
extern const void *DecumaWord_NodeGetSymbolStr(const RecogNode *n);
extern int DecumaWord_NodeFormatSymbolRaw(u16 *dst, const RecogNode *n, int maxLen);
extern void DecumaWord_GetBlockBBox(const CharBlock *blk, int count, s16 *x0, s16 *x1, s16 *y0, s16 *y1);
extern int DecumaWord_CheckAdjacentOverlapRule(const u16 *sPrev, const CharBlock *bPrev, const u16 *sCurr, const CharBlock *bCurr, int a4);
extern int DecumaWord_WrapAngleNearest(int ang, int step);
extern void DecumaWord_BlendNodeAngle(s16 *outVal, u32 *outFlags, int a2, int a3, int a4, u32 f1, u32 f2);
extern void DecumaWord_BlendNodeScale(s16 *outVal, u32 *outFlags, int a2, int a3, u32 f1, u32 f2);
extern void DecumaWord_ResolveNodeAnchorPos(Vec2i *out, u32 *outFlags, const Metrics24 *m, const RecogNode *n, Vec2i v, int a4, int a5, u32 flags);
extern int DecumaWord_EstimatePairAngle(Vec2i p, int ang, const Metrics24 *m, const RecogNode *n, u32 flags);
extern int DecumaWord_CalcBaselineDevPenalty(Vec2i v, u32 flags, int x0);
extern int DecumaWord_CalcMinSpacingPenalty(Vec2i v, int x0, u32 flags, int minDx);
extern int DecumaWord_CalcScaleRatioPenalty(int a0, int a1, u32 f1, const RecogNode *n, u32 f2);
extern int DecumaWord_CalcAngleDiffPenalty(int a, int b, u32 flags);
extern int DecumaWord_CalcAbsAnglePenalty(int a, int b);
extern int DecumaWord_CheckHorizontalGapFlags(const CharBlock *b1, const CharBlock *b2, int u1, int u2, int limit);
extern int DecumaWord_CheckRelativePosFlags(Vec2i v, u32 flags, int x0);
extern Vec2i DecumaWord_TransformRelPoint(Vec2i origin, Vec2i pt, int scale, int ang);
extern Vec2i DecumaWord_ResolveNodeOrigin(const RecogNode *n, const Metrics24 *src, int f0, int f4, int a4, int a5, u32 *outFlags);
extern int DecumaWord_CalcOffsetAngle(Vec2i a, Vec2i b, int offset);
extern int DecumaWord_NodeGetScaledAdvance(const RecogNode *n);
extern void DecumaWord_ApplyCaseTransform(Metrics24 *m, const RecogNode *n);
extern int DecumaWord_CandGetRefScale(const CandSlot *slot);
extern int DecumaWord_StrLenU16(const void *s);
extern int DecumaWord_GetDefaultPairPenalty(void);
extern int DecumaWord_GetCharPairRulePenalty(const u16 *sPrev, const u16 *sCurr, Mask64 mask);
extern int DecumaWord_IsPunctuationChar(const u16 *sCurr);

void DecumaWord_ScoreNodeTransition(const RecogNode *prev, RecogNode *curr, const HwrContext *ctx) {
    int hasFixedAngle = 0;
    u32 currFlags = 0;
    Vec2i currPos;
    Vec2i prevPos;
    Vec2i relPos = { 0, 0 };
    u16 currStr[2] = { 0, 0 };
    u16 prevStr[2] = { 0, 0 };
    u32 outFlagsPos;
    u32 outFlagsScale;
    u32 outFlagsAngle;
    Metrics24 currMetrics;
    Metrics24 prevMetrics;
    int penAngle2;
    int penScale;
    int penSpacing;
    int penY;
    int hasBoxWidth;
    int fixedAngle;
    int fixedScale;
    int prevAngle;
    int prevScale;
    int currAngle;
    int currScale;
    int origScale;
    int pairAngle;
    int prevX;
    int rawSpacing;
    int extraPen;
    u32 prevFlags;
    int penAngle;
    int hasPrev;
    int currStep;
    int minDx;

    penSpacing = 200;
    fixedAngle = 0;
    fixedScale = 0;
    pairAngle = 0;
    prevX = 0;
    penY = 0;
    rawSpacing = 0;
    penAngle2 = 0;
    extraPen = 0;
    prevFlags = 0;
    hasPrev = (prev->block != 0);

    if (DecumaWord_StrLenU16(DecumaWord_NodeGetSymbolStr(curr)) > 1) {
        currStr[0] = 0;
    } else {
        DecumaWord_NodeFormatSymbolRaw(currStr, curr, 2);
    }

    currStep = DecumaWord_NodeGetAnglePeriod(curr);
    DecumaWord_NodeGetTransform(&currMetrics, curr);
    DecumaWord_ApplyCaseTransform(&currMetrics, curr);

    hasBoxWidth = (ctx->boxRight != ctx->boxLeft);

    if (hasBoxWidth) {
        fixedAngle = 0;
        hasFixedAngle = 1;
        fixedScale = (DecumaWord_CandGetRefScale(DecumaWord_NodeGetCandSlot(curr)) << 9) / (ctx->boxRight - ctx->boxLeft);
    }

    if (hasPrev) {
        if (DecumaWord_StrLenU16(DecumaWord_NodeGetSymbolStr(prev)) > 1) {
            prevStr[0] = 0;
        } else {
            DecumaWord_NodeFormatSymbolRaw(prevStr, prev, 2);
        }
        prevX = DecumaWord_NodeGetScaledAdvance(prev);
        if (DecumaWord_CheckAdjacentOverlapRule(prevStr, prev->block, currStr, curr->block, DecumaWord_NodeGetStrokeOrder(prev)) != 0) {
            extraPen += 300;
        }
    }

    if (hasFixedAngle) {
        prevAngle = fixedAngle;
        prevFlags |= 4;
    } else if (hasPrev) {
        DecumaWord_NodeGetTransform(&prevMetrics, prev);
        prevAngle = DecumaWord_EstimatePairAngle(prevMetrics.pos, prev->angle, &currMetrics, curr, prev->nodeFlags);
        prevFlags |= 4;
    } else {
        prevAngle = 0;
    }

    penAngle = (prevFlags & 4) ? 628 : (prevFlags & 2) ? 314 : (prevFlags & 1) ? 157 : 0;

    if (penAngle <= currStep) {
        penAngle = currStep;
    }

    currAngle = prevAngle;
    if (currStep != 0) {
        currAngle = prevAngle + DecumaWord_WrapAngleNearest(currMetrics.f4 - prevAngle, currStep);
    }

    if (penAngle == 628) {
        currFlags |= 4;
    } else if (penAngle == 314) {
        currFlags |= 2;
    } else if (penAngle == 157) {
        currFlags |= 1;
    }

    penAngle = DecumaWord_CalcAbsAnglePenalty(prevAngle, currAngle);

    if (fixedScale != 0) {
        prevScale = fixedScale;
        prevFlags |= 8;
    } else if (hasPrev && (prev->nodeFlags & 8)) {
        prevScale = prev->scale;
        prevFlags |= 8;
    } else {
        prevScale = 32;
    }

    origScale = currMetrics.f0;
    if (DecumaWord_NodeGetSizeConstraint(curr) >= 2) {
        if (prevFlags & 8) {
            currScale = prevScale;
            currFlags |= 8;
        } else {
            currScale = currMetrics.f0;
        }
    } else {
        currScale = origScale;
        currFlags |= 8;
        if (hasPrev && !(prevFlags & 8)) {
            prevScale = origScale;
            prevFlags |= 8;
        }
    }

    penScale = DecumaWord_CalcScaleRatioPenalty(prevScale, currScale, prevFlags, curr, currFlags);
    currPos = DecumaWord_ResolveNodeOrigin(curr, &currMetrics, currScale, currAngle, hasFixedAngle, fixedAngle, &currFlags);

    if (hasPrev && (prev->nodeFlags & 0x10)) {
        prevPos = prev->pos;
        prevFlags |= 0x10;
        if (currFlags & 0x10) {
            int spaceType;
            relPos = DecumaWord_TransformRelPoint(prevPos, currPos, prevScale, prevAngle);
            currFlags |= 0x20;

            if (hasBoxWidth) {
                spaceType = DecumaWord_CheckHorizontalGapFlags(prev->block, curr->block, (int)ctx->mask.lo, (int)ctx->mask.hi, ctx->boxRight - ctx->boxLeft);
            } else {
                spaceType = DecumaWord_CheckRelativePosFlags(relPos, currFlags, prevX);
            }

            if (spaceType == 10) {
                u32 bit = ctx->flag94d8 ? 0x40000000u : 2u;
                if (ctx->mask.lo & bit) {
                    curr->spaceType = 10;
                }
                extraPen += 100;
                if (!hasFixedAngle) {
                    penAngle /= 2;
                }
                if (fixedScale == 0) {
                    penScale /= 2;
                }
                currFlags &= ~0x20u;
            } else {
                u32 bit;
                s16 x1, x0;
                minDx = DecumaWord_GetCharPairRulePenalty(prevStr, currStr, ctx->mask);
                bit = ctx->flag94d8 ? 0x80000000u : 1u;
                if (spaceType == 32) {
                    if (ctx->mask.lo & bit) {
                        curr->spaceType = 32;
                    }
                }
                DecumaWord_GetBlockBBox(curr->block, curr->block->count, &x0, &x1, 0, 0);
                pairAngle = DecumaWord_CalcOffsetAngle(prevPos, currPos, x1 - x0);
                if (!hasBoxWidth) {
                    penY = DecumaWord_CalcBaselineDevPenalty(relPos, currFlags, prevX);
                }
                penAngle2 = DecumaWord_CalcAngleDiffPenalty(prevAngle, pairAngle, currFlags);
                rawSpacing = DecumaWord_CalcMinSpacingPenalty(relPos, prevX, currFlags, minDx);
                if (minDx > DecumaWord_GetDefaultPairPenalty()) {
                    penSpacing = 700;
                }
            }
        }
    }

    penY = (penY <= 200) ? penY : 200;
    penSpacing = (penSpacing < rawSpacing) ? penSpacing : rawSpacing;
    penScale = (penScale <= 300) ? penScale : 300;
    penAngle = (penAngle <= 300) ? penAngle : 300;
    penAngle2 = (penAngle2 <= 300) ? penAngle2 : 300;

    if (ctx->boxRight != ctx->boxLeft) {
        penY = 0;
        penScale = 0;
        penAngle /= 2;
    }

    curr->penalty = (s16)(penY + penSpacing + penScale + penAngle + penAngle2 + extraPen);

    if (DecumaWord_IsPunctuationChar(currStr) != 0) {
        if (currFlags & 0x20) {
            int dx = relPos.x / 32 - prevX;
            if (hasPrev) {
                if (dx > DecumaWord_CandGetRefScale(DecumaWord_NodeGetCandSlot(curr))) {
                    curr->penalty = 0;
                }
            }
        }
        if (ctx->boxRight == ctx->boxLeft) {
            if ((currFlags & 8) && (prevFlags & 8)) {
                if ((origScale << 5) / prevScale <= 16) {
                    curr->penalty = 0;
                }
            }
        }
        if (ctx->boxRight != ctx->boxLeft) {
            int boxW = ctx->boxRight - ctx->boxLeft;
            Stroke *s = curr->block->strokes[0];
            if (s->pts[s->maxIdx].x - s->pts[s->minIdx].x > (boxW << 1)) {
                curr->penalty = 0;
            }
        }
    }

    outFlagsPos = 0;
    outFlagsScale = 0;
    outFlagsAngle = 0;
    DecumaWord_ResolveNodeAnchorPos(&curr->pos, &outFlagsPos, &currMetrics, curr, currPos, hasFixedAngle, fixedAngle, currFlags);
    if (fixedScale == 0) {
        DecumaWord_BlendNodeScale(&curr->scale, &outFlagsScale, prevScale, currScale, prevFlags, currFlags);
    }
    if (hasFixedAngle) {
        outFlagsScale = 4;
    } else {
        DecumaWord_BlendNodeAngle(&curr->angle, &outFlagsAngle, prevAngle, pairAngle, currAngle, prevFlags, currFlags);
    }
    curr->nodeFlags = (s16)(outFlagsPos | outFlagsScale | outFlagsAngle);
}
