#include "portable_types.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s16 x;
    s16 y;
} StrokePt;

typedef struct {
    StrokePt pts[32];
    int sumX;
    int sumY;
    int weightSum;
    int f8c;
    int id;
    u8 minXIdx;
    u8 maxXIdx;
    u8 minYIdx;
    u8 maxYIdx;
} StrokeBuf;

typedef struct {
    void *mainDict;
    u8 *subDict;
    u8 *f8;
    s16 fc;
    u8 fe;
    s8 ff;
    u8 f10;
    u8 pad11;
    s16 f12;
    s16 f14;
    u16 pad16;
    u8 *f18;
    void *f1c;
} HwrIter;

typedef struct {
    HwrIter it;
    s16 score;
    s16 penalty;
    const u16 *str;
    u8 metrics[0x1a];
    u8 f42[6];
    int mode;
} CandSlot;

typedef struct {
    StrokeBuf *strokes[6];
    u8 count;
    u8 pad19[0xf];
    u8 numCands;
    u8 pad29[7];
    CandSlot cands[2];
} CacheEntry;

typedef struct {
    CacheEntry entries[18][6];
    u32 ids[18][6];
} CacheTable;

typedef struct RecogNode {
    struct RecogNode *children[3];
    CacheEntry *block;
    u8 slotIdx;
    u8 pad11[0xd];
    s16 f1e;
    s16 f20;
    s16 f22;
    u16 f24;
    u8 numChildren;
    u8 bestChild;
    u8 flags;
    u8 depth;
    u16 pad2a;
} RecogNode;

typedef struct {
    u8 pad0[0x3390];
    int ids3390[18];
    u8 pad33d8[0x3e90 - 0x33d8];
    CacheTable cache;
    RecogNode *freeList;
    RecogNode *curNode;
    s16 f94a8;
    s16 f94aa;
    u8 pad94ac[0x20];
    s16 f94cc;
    s16 f94ce;
} RecogCtx;

typedef struct {
    u8 pad0[0x10];
    s16 f10;
    s16 f12;
    void *dict;
    const u32 *extra18;
    const u32 *extra1c;
} HwrConfig;

typedef struct {
    u8 f0;
    u8 pad1;
    u16 f2;
} SubEntry4;

extern void *memset(void *dst, int val, csize size);
extern CandSlot *DecumaWord_NodeGetCandSlot(const RecogNode *n);
extern const char *DecumaWord_NodeGetStrokeOrder(const RecogNode *n);
extern const u16 *DecumaWord_NodeGetSymbolStr(const RecogNode *n);
extern int DecumaWord_NodeGetTotalScore(const RecogNode *n);
extern void DecumaWord_FreeRecogNode(RecogNode **pp, RecogNode *node);
extern RecogNode *DecumaWord_AllocRecogNode(RecogNode **pp);
extern void DecumaWord_RecognizeBlock(RecogCtx *ctx, CacheEntry *entry, u32 id, int n);
extern int DecumaWord_CacheHasEntry(const RecogCtx *ctx, u32 id, int n);
extern void DecumaWord_GetBlockBBox(const CacheEntry *blk, int count, s16 *outMinX, s16 *outMaxX, s16 *outMinY, s16 *outMaxY);
extern void DecumaWord_FreeNodeSubtree(RecogCtx *ctx, RecogNode *node);
extern int DecumaWord_FindWorstChildIdx(const RecogNode *node);
extern void DecumaWord_ScoreNodeTransition(RecogNode *parent, RecogNode *child, RecogCtx *ctx);
extern int DecumaWord_DoesStrokeOverlapBlock(CacheEntry *parentBlk, StrokeBuf *firstStroke, const char *s1, const u16 *s2);
extern int DecumaWord_CandGetRefScale(const CandSlot *slot);
extern int DecumaWord_ApproxHypotInt(int dx, int dy);
extern void DecumaWord_InitIdentityTransform(void *p);
extern int DecumaWord_ValidateDict(const void *dict);
extern u8 *DecumaWord_GetSubDict(const void *dict);
extern u16 DecumaWord_IterGetAnglePeriod(const CandSlot *slot);
extern SubEntry4 *DecumaWord_SubDictGetDotStartTable(const u8 *sub);
extern u8 *DecumaWord_IterGetMainRec(const CandSlot *slot);
extern int DecumaWord_IterGetSizeConstraint(const CandSlot *slot);
extern void DecumaWord_IterGetTemplateYBounds(const CandSlot *slot, signed char *outMin, signed char *outMax);
extern void DecumaWord_IterInitDefault(const void *dict, CandSlot *slot);
extern int DecumaWord_IsValidCategoryTable(const u32 *p);
extern int DecumaWord_IsValidUserDict(const u32 *p);

int DecumaWord_ValidateConfig(const HwrConfig *cfg) {
    if (cfg == 0) {
        return 1;
    }
    if (cfg->dict == 0) {
        return 2;
    }
    if (DecumaWord_ValidateDict(cfg->dict) != 0) {
        return 3;
    }
    if (cfg->extra1c != 0 && DecumaWord_IsValidCategoryTable(cfg->extra1c) == 0) {
        return 6;
    }
    if (cfg->f10 < cfg->f12) {
        return 7;
    }
    if (cfg->extra18 != 0 && DecumaWord_IsValidUserDict(cfg->extra18) == 0) {
        return 5;
    }
    return 0;
}

const u16 *DecumaWord_CandGetSymbolStr(const CandSlot *slot) {
    return slot->str;
}

s16 DecumaWord_CandGetAnglePeriod(const CandSlot *slot) {
    return (s16)DecumaWord_IterGetAnglePeriod(slot);
}

u16 DecumaWord_CandGetAdvanceWidth(const CandSlot *slot) {
    return *(u16 *)(slot->it.f18 + 0x10);
}

s16 DecumaWord_CandGetTotalScore(const CandSlot *slot) {
    return (s16)(slot->score + slot->penalty);
}

int DecumaWord_CandIsLowerCase(const CandSlot *slot) {
    return slot->mode == 0;
}

int DecumaWord_CandIsUpperCase(const CandSlot *slot) {
    return slot->mode == 1;
}

int DecumaWord_CandIsDualCase(const CandSlot *slot) {
    return slot->mode == 2;
}

void DecumaWord_CandGetCaseYOffset(const CandSlot *slot, s8 *out) {
    if (DecumaWord_IterGetMainRec(slot)[3] == 2) {
        *out = -1;
    } else {
        *out = 0;
    }
}

void DecumaWord_CandGetCaseScaleRatio(const CandSlot *slot, u8 *outA, u8 *outB) {
    if (DecumaWord_IterGetMainRec(slot)[3] == 1) {
        *outA = 2;
        *outB = 1;
    } else {
        *outA = 1;
        *outB = 1;
    }
}

u8 *DecumaWord_CandGetTransform(CandSlot *slot) {
    return slot->metrics;
}

u8 *DecumaWord_CandGetStrokeOrder(CandSlot *slot) {
    return slot->f42;
}

int DecumaWord_CandIsDotSymbol(const CandSlot *slot, const HwrConfig *cfg) {
    HwrIter it = slot->it;
    u8 *sub = DecumaWord_GetSubDict(cfg->dict);
    SubEntry4 *ent = DecumaWord_SubDictGetDotStartTable(sub);
    int i;
    for (i = 0; i < *(volatile u16 *)(sub + 0x32); i++, ent++) {
        if (*(u8 *)it.mainDict == 0 && it.fe == ent->f0 && it.fc == ent->f2) {
            return 1;
        }
    }
    return 0;
}

void DecumaWord_CandGetTemplateYBounds(const CandSlot *slot, signed char *outMin, signed char *outMax) {
    DecumaWord_IterGetTemplateYBounds(slot, outMin, outMax);
}

int DecumaWord_CandGetSizeConstraint(const CandSlot *slot) {
    return DecumaWord_IterGetSizeConstraint(slot);
}

void DecumaWord_InitFallbackCand(const HwrConfig *cfg, CandSlot *slot, const u16 *str) {
    memset(slot, 0, sizeof(CandSlot));
    DecumaWord_IterInitDefault(cfg->dict, slot);
    slot->str = str;
    slot->mode = 0;
    slot->score = 1000;
    slot->penalty = 1000;
    DecumaWord_InitIdentityTransform(slot->metrics);
    slot->f42[0] = 1;
}

int DecumaWord_CandGetRefScale(const CandSlot *slot) {
    return slot->it.subDict[0x3a];
}

void DecumaWord_InitCandSlotOrder(int a0, int a1, int a2, u8 *arr1, int *arr2) {
    int i;
    for (i = 0; i < 2; i++) {
        arr1[i] = (u8)i;
        arr2[i] = 0;
    }
}
