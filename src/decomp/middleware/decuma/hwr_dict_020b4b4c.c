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

u8 *DecumaWord_UserDictGetMainDict(const u8 *p) {
    return (u8 *)p + *(const u32 *)(p + 0xc);
}

BOOL DecumaWord_IsValidUserDict(const u32 *p) {
    if (p != 0 && p[0] == 1 && p[2] == 2) {
        return 1;
    }
    return 0;
}

const char *DecumaWord_GetDefaultDotStr(void) {
    return data_020c85dc;
}

const char *DecumaWord_GetDefaultDotOrder(void) {
    return data_020c85e0;
}

int DecumaWord_IsPunctuationChar(const u16 *s) {
    if (DecumaWord_StrLenU16(s) == 1) {
        u32 i;
        for (i = 1; i < 9; i++) {
            if (s[0] == data_020c85e8[i]) {
                return 1;
            }
        }
    }
    return 0;
}

int DecumaWord_GetCharPairRulePenalty(const u16 *a, const u16 *b, Mask64 flags) {
    if (DecumaWord_IsPunctuationChar(b) != 0) {
        return 0x10;
    }
    if (DecumaWord_StrLenU16(a) == 1 && DecumaWord_StrLenU16(b) == 1) {
        u32 i;
        for (i = 0; i < 4; i++) {
            const HwrRule12 *r = &data_020c85fc[i];
            if ((r->c0 == a[0] || r->c0 == 0) &&
                (r->c1 == b[0] || r->c1 == 0) &&
                ((r->flags & flags.lo) != 0 || r->flags == 0)) {
                return r->score;
            }
        }
    }
    return 0;
}

int DecumaWord_GetDefaultPairPenalty(void) {
    return 0;
}

BOOL DecumaWord_IsValidCategoryTable(const u32 *p) {
    if (p == 0) return 0;
    return *p == 2;
}

HwrMaskEntry *DecumaWord_GetMainMaskEntries(const u8 *p) {
    return (HwrMaskEntry *)DecumaWord_MaskTableGetMainMasks(p);
}

HwrMaskEntry *DecumaWord_GetSubMaskEntries(const u8 *p) {
    return (HwrMaskEntry *)DecumaWord_MaskTableGetSubMasks(p);
}

u8 *DecumaWord_MaskTableGetMainMasks(const u8 *p) {
    return (u8 *)p + *(const u32 *)(p + 4);
}

u8 *DecumaWord_MaskTableGetSubMasks(const u8 *p) {
    return (u8 *)p + *(const u32 *)(p + 8);
}

void DecumaWord_IterInitDefault(const HwrDictHdr *d, HwrIter *it) {
    memset(it, 0, 0x20);
    it->mainDict = DecumaWord_GetMainDict(d);
    it->subDict = DecumaWord_GetSubDict(d);
    it->f8 = DecumaWord_MainDictGetMaskTable(it->mainDict);
    it->fc = 0;
    it->fe = 1;
    DecumaWord_IterLoadMainNode(it);
}

void DecumaWord_IterLoadMainNode(HwrIter *it) {
    HwrMainDict *md = it->mainDict;
    HwrTbl8 *tbl = (HwrTbl8 *)((u8 *)md + md->f4);
    it->f18 = (HwrMainNode *)((u8 *)md + tbl[it->fe - 1].f4) + it->fc;
}

void DecumaWord_IterLoadSubNode(HwrIter *it) {
    HwrDictHdr *sub = it->subDict;
    HwrTbl8 *tbl = (HwrTbl8 *)((u8 *)sub + sub->f4);
    it->f1c = (HwrSubNode *)((u8 *)sub + tbl[it->f10 - 1].f4) + it->ff;
}

u16 *DecumaWord_IterGetSymbolStr(HwrIter *it) {
    if (it->f10 != 0) {
        return (u16 *)((u8 *)it->mainDict + *DecumaWord_IterGetDiacriticStrOffset(it));
    } else {
        return (u16 *)((u8 *)it->mainDict + *DecumaWord_IterGetSymbolEntry(it));
    }
}
