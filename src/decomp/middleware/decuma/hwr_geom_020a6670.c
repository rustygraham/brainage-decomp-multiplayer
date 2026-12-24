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
    int f0;
    int f4;
    int f8;
    int fc;
    Vec2i pos;
} Metrics24;

typedef struct {
    u8 data[0x4c];
} CandSlot;

typedef struct {
    void *strokes[6];
    u8 count;
    u8 pad19[0x17];
    CandSlot cands[2];
} CharBlock;

typedef struct {
    u32 pad0[3];
    CharBlock *block;
    u8 slotIdx;
    u8 pad11[0x17];
    u8 flags;
    u8 pad29[3];
} RecogNode;

extern int DecumaWord_NodeGetSizeConstraint(const RecogNode *n);
extern CandSlot *DecumaWord_NodeGetCandSlot(const RecogNode *n);
extern int DecumaWord_NodeGetAdvanceWidth(const RecogNode *n);
extern int DecumaWord_NodeGetAnglePeriod(const RecogNode *n);
extern void DecumaWord_GetBlockBBox(const CharBlock *blk, int count, s16 *x0, s16 *x1, s16 *y0, s16 *y1);
extern int DecumaWord_WrapAngleNearest(int ang, int step);
extern int DecumaWord_CandGetRefScale(const CandSlot *slot);
extern void DecumaWord_CandGetCaseScaleRatio(const CandSlot *slot, s8 *outA, s8 *outB);
extern void DecumaWord_CandGetCaseYOffset(const CandSlot *slot, s8 *out);
extern int DecumaWord_FixedAtan2(int dx, int dy);
extern void DecumaWord_InvertTransform(Metrics24 *dst, const Metrics24 *src);
extern void DecumaWord_ApplyTransform(Vec2i *dst, const Vec2i *src, const Metrics24 *mat);
extern void DecumaWord_ScaleTransform(Metrics24 *m, int num, int den);

void DecumaWord_ApplyCaseTransform(Metrics24 *m, const RecogNode *n) {
    s8 a = 1;
    s8 b = 1;
    s8 c = 0;
    if (n->flags & 2) {
        CandSlot *slot = &n->block->cands[n->slotIdx];
        DecumaWord_CandGetCaseScaleRatio(slot, &a, &b);
        DecumaWord_CandGetCaseYOffset(slot, &c);
    }
    if (a != b) {
        DecumaWord_ScaleTransform(m, a, b);
    }
    m->fc += (c * DecumaWord_CandGetRefScale(DecumaWord_NodeGetCandSlot(n))) << 5;
}

int DecumaWord_NodeGetScaledAdvance(const RecogNode *n) {
    if (n->block != 0) {
        CandSlot *slot = &n->block->cands[n->slotIdx];
        int v = DecumaWord_NodeGetAdvanceWidth(n);
        if (n->flags & 2) {
            s8 a = 1;
            s8 b = 1;
            DecumaWord_CandGetCaseScaleRatio(slot, &a, &b);
            return (v * a) / b;
        }
        return v;
    }
    return -1;
}

int DecumaWord_CalcOffsetAngle(Vec2i a, Vec2i b, int offset) {
    return DecumaWord_FixedAtan2((b.x + (offset << 5)) - a.x, b.y - a.y);
}

Vec2i DecumaWord_ResolveNodeOrigin(const RecogNode *n, const Metrics24 *src, int f0, int f4, int a4, int a5, u32 *outFlags) {
    Metrics24 inv;
    Metrics24 mat;
    Vec2i res;
    Vec2i zero;
    zero.x = 0;
    zero.y = 0;
    mat = *src;
    mat.f4 = f4;
    mat.f0 = f0;
    if ((*outFlags & 8) && (*outFlags & 4)) {
        DecumaWord_InvertTransform(&inv, &mat);
        DecumaWord_ApplyTransform(&res, &zero, &inv);
        *outFlags |= 0x10;
    } else if (a4 != 0 && a5 == 0) {
        s16 x0, x1, y0, y1;
        DecumaWord_GetBlockBBox(n->block, n->block->count, &x0, &x1, &y0, &y1);
        res.x = x0 << 5;
        res.y = y1 << 5;
        *outFlags |= 0x10;
    } else {
        res = mat.pos;
    }
    return res;
}

Vec2i DecumaWord_TransformRelPoint(Vec2i origin, Vec2i pt, int scale, int ang) {
    Vec2i out = {0, 0};
    Metrics24 mat;
    mat.pos = origin;
    mat.f8 = 0;
    mat.fc = 0;
    mat.f0 = scale;
    mat.f4 = ang;
    DecumaWord_ApplyTransform(&out, &pt, &mat);
    return out;
}

int DecumaWord_CheckRelativePosFlags(Vec2i v, u32 flags, int x0) {
    int dx = v.x / 32 - x0;
    int dy = v.y / 32;
    if (flags & 0x20) {
        if (dx < -200 || ((dy >= 0) ? dy : -dy) >= 200 || (dx <= -30 && dy >= 120)) {
            return 10;
        }
    }
    if (flags & 0x20) {
        if (dx >= 80) {
            return 32;
        }
    }
    return 0;
}

int DecumaWord_CheckHorizontalGapFlags(const CharBlock *b1, const CharBlock *b2, int u1, int u2, int limit) {
    s16 a0, a1, c0, c1;
    DecumaWord_GetBlockBBox(b1, b1->count, &a0, &a1, 0, 0);
    DecumaWord_GetBlockBBox(b2, b2->count, &c0, &c1, 0, 0);
    if (c0 - a1 > limit) {
        return 32;
    }
    if (a0 - c1 > limit) {
        return 10;
    }
    return 0;
}

int DecumaWord_CalcAbsAnglePenalty(int a, int b) {
    int pen = 0;
    int d = b - a;
    if (d < 0) d = -d;
    if (d > 38) {
        pen = (d - 38) * 14;
    }
    return pen;
}

int DecumaWord_CalcAngleDiffPenalty(int a, int b, u32 flags) {
    int pen = 0;
    if (flags & 0x20) {
        int d = b - a;
        if (d < 0) d = -d;
        if (d > 60) {
            pen = (d - 60) * 20;
        }
    }
    return pen;
}

int DecumaWord_CalcScaleRatioPenalty(int a0, int a1, u32 f1, const RecogNode *n, u32 f2) {
    int pen = 0;
    if ((f1 & 8) && (f2 & 8)) {
        int ratio = (a1 << 5) / a0;
        if (ratio > 40) {
            pen = (ratio - 40) * 20;
        } else if (ratio < 25) {
            pen = (25 - ratio) * 45;
        }
        if (DecumaWord_NodeGetSizeConstraint(n) >= 1) {
            pen /= 4;
        }
    }
    return pen;
}

int DecumaWord_CalcMinSpacingPenalty(Vec2i v, int x0, u32 flags, int minDx) {
    int dx = v.x / 32 - x0;
    int pen = 0;
    if (flags & 0x20) {
        if (dx < minDx) {
            pen = (minDx - dx) * 12;
        }
    }
    return pen;
}

int DecumaWord_CalcBaselineDevPenalty(Vec2i v, u32 flags, int x0) {
    int dy = v.y / 32;
    int dx = v.x / 32 - x0;
    int thr = dx / 8 + 10;
    int pen = 0;
    int excess = 0;
    int ady;
    if (thr <= 5) {
        thr = 5;
    }
    ady = (dy >= 0) ? dy : -dy;
    if (ady > thr) {
        excess = ((dy >= 0) ? dy : -dy) - thr;
    }
    if (flags & 0x20) {
        int aex = (excess >= 0) ? excess : -excess;
        if (aex > 0) {
            pen = excess * 8;
        }
    }
    return pen;
}

int DecumaWord_EstimatePairAngle(Vec2i p, int ang, const Metrics24 *m, const RecogNode *n, u32 flags) {
    int py = p.y;
    int step;
    int nodeStep = DecumaWord_NodeGetAnglePeriod(n);
    if (flags & 1) {
        step = 157;
    } else if (flags & 2) {
        step = 314;
    } else if (flags & 4) {
        step = 628;
    } else {
        step = 0;
    }
    if (step != 628) {
        int a = DecumaWord_FixedAtan2(m->pos.x - p.x, m->pos.y - py);
        if (step == 0) {
            if (nodeStep == 0) {
                ang = a;
            } else {
                ang = a + DecumaWord_WrapAngleNearest(m->f4 - a, nodeStep);
            }
        } else {
            if (nodeStep > step) {
                step = nodeStep;
            }
            if (nodeStep == 0) {
                ang = a + DecumaWord_WrapAngleNearest(ang - a, step);
            } else {
                int d1 = DecumaWord_WrapAngleNearest(ang - a, step);
                ang = (m->f4 + ((a + d1) + DecumaWord_WrapAngleNearest(ang - m->f4, step))) / 2;
            }
        }
    }
    return ang;
}

void DecumaWord_ResolveNodeAnchorPos(Vec2i *out, u32 *outFlags, const Metrics24 *m, const RecogNode *n, Vec2i v, int a4, int a5, u32 flags) {
    if (flags & 0x10) {
        *out = v;
        *outFlags |= 0x10;
        return;
    }
    if (a4 != 0 && a5 == 0) {
        Vec2i res;
        s16 x0, x1, y0, y1;
        DecumaWord_GetBlockBBox(n->block, n->block->count, &x0, &x1, &y0, &y1);
        res.x = x0 << 5;
        res.y = y1 << 5;
        *out = res;
        *outFlags |= 0x10;
        return;
    }
    *out = m->pos;
}

void DecumaWord_BlendNodeScale(s16 *outVal, u32 *outFlags, int a2, int a3, u32 f1, u32 f2) {
    if (!(f2 & 8)) {
        if (f1 & 8) {
            *outVal = (s16)a2;
            *outFlags |= 8;
        } else {
            *outVal = 0;
        }
    } else {
        if (f1 & 8) {
            *outVal = (s16)((a2 + a3) / 2);
        } else {
            *outVal = (s16)a3;
        }
        *outFlags |= 8;
    }
}

void DecumaWord_BlendNodeAngle(s16 *outVal, u32 *outFlags, int a2, int a3, int a4, u32 f1, u32 f2) {
    if ((f1 & 4) && (f2 & 0x20) && (f2 & 4)) {
        *outVal = (s16)((a2 * 4 + a4 + a3 * 3) / 8);
        *outFlags |= 4;
        return;
    }
    if ((f1 & 4) && (f2 & 4)) {
        *outVal = (s16)((a2 * 3 + a4) / 4);
        *outFlags |= 4;
        return;
    }
    if (f2 & 4) {
        *outFlags |= 4;
    }
    if (f2 & 2) {
        *outFlags |= 2;
    }
    if (f2 & 1) {
        *outFlags |= 1;
    }
    *outVal = (s16)a4;
}

int DecumaWord_WrapAngleNearest(int ang, int step) {
    int best = ang;
    int d;
    for (d = -628; d <= 628; d += step) {
        int cand = ang + d;
        int ac = (cand >= 0) ? cand : -cand;
        int ab = (best >= 0) ? best : -best;
        if (ac < ab) {
            best = cand;
        }
    }
    return best;
}
