#include "portable_types.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;
typedef int BOOL;

typedef struct {
    u32 m0;
    u32 m1;
    u32 m2;
    u32 m3;
} HwrMaskEntry;

typedef struct {
    u32 lo;
    u32 hi;
} Mask64;

typedef struct {
    u16 f0;
    u16 f2;
    u32 f4;
    u32 f8;
    u32 fc;
    u32 f10;
    u32 f14;
    u32 f18;
    u32 f1c;
    u32 f20;
    u32 f24;
    u32 f28;
    u32 f2c;
    u16 f30;
    u16 f32;
    u32 f34;
    u8 pad38[3];
    u8 f3b;
    u8 f3c;
    u8 f3d;
    s8 f3e;
    s8 f3f;
} HwrDictHdr;

typedef struct {
    u8 f0;
    u8 f1;
    u8 f2;
    u8 f3;
    u32 f4;
    u32 f8;
    u8 padc[2];
    u8 fe;
    u8 ff;
    u32 f10;
    u32 f14;
    u32 f18;
    u32 f1c;
    u16 f20;
    u8 f22;
    u8 f23;
} HwrMainDict;

typedef struct {
    u16 f0;
    u16 f2;
    u8 f4;
    u8 f5;
    u8 f6;
    u8 f7;
} HwrRec8;

typedef struct {
    u16 f0;
    u16 f2;
    u32 f4;
} HwrTbl8;

typedef struct {
    u16 f0;
    u16 f2;
    u8 f4;
    u8 pad5[7];
} HwrPair12;

typedef struct {
    u8 f0;
    u8 f1;
    u8 f2;
    u8 f3;
    u16 f4;
    u16 pad6;
    s16 f8;
    s16 fa;
    s32 fc;
    u32 pad10;
    s32 f14;
    s32 f18;
    s16 f1c;
    s16 f1e;
} HwrSubNode;

typedef struct {
    u16 f0;
    u16 f2;
    u32 pad4;
    s32 f8;
    u32 padc[2];
    s32 f14;
    s32 f18;
    s16 f1c;
    s16 f1e;
} HwrMainNode;

typedef struct {
    u8 f0;
    u8 pad1;
    u16 f2;
} HwrStart4;

typedef struct {
    HwrMainDict *mainDict;
    HwrDictHdr *subDict;
    u8 *f8;
    s16 fc;
    u8 fe;
    s8 ff;
    u8 f10;
    u8 pad11;
    s16 f12;
    s16 f14;
    u16 pad16;
    HwrMainNode *f18;
    HwrSubNode *f1c;
} HwrIter;

typedef struct {
    u16 c0;
    u16 c1;
    s16 score;
    u16 pad6;
    u32 flags;
} HwrRule12;

extern const u16 data_020c85d8[];
extern const char data_020c85dc[];
extern const char data_020c85e0[];
extern const u16 data_020c85e8[];
extern const HwrRule12 data_020c85fc[];

extern void *memset(void *dst, int val, csize size);
extern u16 DecumaWord_ToUpperCharU16(u16 c);

extern int DecumaWord_StrLenU16(const u16 *s);
extern int DecumaWord_StrCmpU16(const u16 *a, const u16 *b);
extern int DecumaWord_ValidateSubDict(const HwrDictHdr *d);
extern int DecumaWord_ValidateMainDict(const HwrMainDict *d);
extern HwrMaskEntry *DecumaWord_GetMaskEntry(HwrIter *it);
extern HwrMainDict *DecumaWord_GetMainDict(const HwrDictHdr *d);
extern HwrDictHdr *DecumaWord_GetSubDict(const HwrDictHdr *d);
extern HwrSubNode *DecumaWord_IterGetSubNode(HwrIter *it);
extern u8 *DecumaWord_SubDictGetStrOffsets(const HwrDictHdr *d);
extern u8 *DecumaWord_SubDictGetDotStartTable(const HwrDictHdr *d);
extern u16 DecumaWord_SubDictGetAnglePeriod(const HwrDictHdr *d, int idx);
extern HwrTbl8 *DecumaWord_SubDictGetAngleRange(const HwrDictHdr *d, int idx);
extern u32 *DecumaWord_IterGetSymbolEntry(HwrIter *it);
extern HwrRec8 *DecumaWord_IterGetMainRec(HwrIter *it);
extern HwrRec8 *DecumaWord_MainDictGetRecTable(const HwrMainDict *d);
extern u8 *DecumaWord_MainDictGetMaskTable(const HwrMainDict *d);
extern s8 *DecumaWord_IterGetStrokeTemplate(HwrIter *it, int idx);
extern u32 *DecumaWord_IterGetDiacriticStrOffset(HwrIter *it);
extern u16 *DecumaWord_IterGetSymbolStr(HwrIter *it);
extern void DecumaWord_IterLoadMainNode(HwrIter *it);
extern u8 *DecumaWord_MaskTableGetSubMasks(const u8 *p);
extern u8 *DecumaWord_MaskTableGetMainMasks(const u8 *p);
extern HwrMaskEntry *DecumaWord_GetSubMaskEntries(const u8 *p);
extern HwrMaskEntry *DecumaWord_GetMainMaskEntries(const u8 *p);
extern int DecumaWord_IsPunctuationChar(const u16 *s);

int DecumaWord_IterGetSizeConstraint(HwrIter *it) {
    return ((u8 *)DecumaWord_IterGetSymbolEntry(it))[6] & 3;
}

int DecumaWord_IterGetPosConstraint(HwrIter *it) {
    return ((u8 *)DecumaWord_IterGetSymbolEntry(it))[6] & 0x30;
}

u8 DecumaWord_IterGetStrokeFlags(HwrIter *it) {
    u8 res;
    if (it->fe == 0) {
        return DecumaWord_IterGetSubNode(it)->f3;
    }
    res = DecumaWord_IterGetMainRec(it)->f7;
    if (it->f10 != 0) {
        HwrSubNode *sn = DecumaWord_IterGetSubNode(it);
        u8 hi = sn->f3;
        if (it->f10 == 1) {
            if (DecumaWord_SubDictGetAnglePeriod(it->subDict, sn->f1) == 0) {
                hi = 1;
            }
        }
        if (it->fe == 1) {
            if (DecumaWord_SubDictGetAnglePeriod(it->subDict, DecumaWord_IterGetMainRec(it)->f5) == 0) {
                res = 1;
            }
        }
        res = (u8)(res | (hi << it->fe));
    }
    return res;
}

HwrIter *DecumaWord_InitDotCandidateIter(const HwrDictHdr *d, int a1, int a2, int a3, HwrIter *it, u8 *f8) {
    HwrStart4 *st = 0;
    u16 n = DecumaWord_GetSubDict(d)->f32;
    if (n != 0) {
        if (a2 == a3 || a1 > a3 || n == 1) {
            st = (HwrStart4 *)DecumaWord_SubDictGetDotStartTable(DecumaWord_GetSubDict(d));
        } else {
            st = (HwrStart4 *)DecumaWord_SubDictGetDotStartTable(DecumaWord_GetSubDict(d)) + 1;
        }
    }
    if (st == 0) {
        return 0;
    }
    it->mainDict = DecumaWord_GetMainDict(d);
    it->subDict = DecumaWord_GetSubDict(d);
    it->f8 = f8;
    it->f10 = 0;
    it->ff = -1;
    it->f12 = 0;
    it->f14 = 0;
    it->f1c = 0;
    it->fe = st->f0;
    it->fc = (s16)st->f2;
    DecumaWord_IterLoadMainNode(it);
    return it;
}

int DecumaWord_CheckDotBaselineRule(int x0, int x1, int y0, int y1, HwrIter *it, int by0, int by1) {
    if (DecumaWord_StrCmpU16(DecumaWord_IterGetSymbolStr(it), data_020c85d8) == 0) {
        if (y1 < (by0 + by1) / 2) {
            int bh = by0 - by1;
            if (y1 - y0 < bh && x1 - x0 < bh / 2) {
                return 1;
            }
        }
    }
    return 0;
}

u8 *DecumaWord_MainDictGetMaskTable(const HwrMainDict *d) {
    return (u8 *)d + d->f1c;
}

u16 DecumaWord_MainDictGetNodeCount(const HwrMainDict *d, int idx) {
    idx -= 1;
    if (idx < 0 || idx >= d->f2) {
        return 0;
    }
    return ((const HwrTbl8 *)((const u8 *)d + d->f4))[idx].f0;
}

HwrRec8 *DecumaWord_MainDictGetRecTable(const HwrMainDict *d) {
    return (HwrRec8 *)((const u8 *)d + d->f8);
}

HwrRec8 *DecumaWord_IterGetMainRec(HwrIter *it) {
    s16 idx = (s16)it->f18->f0;
    return DecumaWord_MainDictGetRecTable(it->mainDict) + idx;
}

u32 *DecumaWord_IterGetSymbolEntry(HwrIter *it) {
    HwrRec8 *rec = DecumaWord_IterGetMainRec(it);
    HwrMainDict *md = it->mainDict;
    return (u32 *)((u8 *)md + md->f10) + rec->f0 * 2;
}
