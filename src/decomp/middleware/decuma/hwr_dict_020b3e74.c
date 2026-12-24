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

u16 DecumaWord_IterGetAnglePeriod(HwrIter *it) {
    if (it->f10 == 0) {
        return DecumaWord_SubDictGetAnglePeriod(it->subDict, DecumaWord_IterGetMainRec(it)->f5);
    }
    if (it->fe == 0) {
        return DecumaWord_SubDictGetAnglePeriod(it->subDict, DecumaWord_IterGetSubNode(it)->f1);
    }
    return DecumaWord_SubDictGetAnglePeriod(it->subDict, 0);
}

HwrTbl8 *DecumaWord_IterGetAngleRange(HwrIter *it) {
    if (it->f10 != 0) {
        return DecumaWord_SubDictGetAngleRange(it->subDict, 0);
    }
    return DecumaWord_SubDictGetAngleRange(it->subDict, DecumaWord_IterGetMainRec(it)->f4);
}

HwrSubNode *DecumaWord_IterGetSubNode(HwrIter *it) {
    return it->f1c;
}

HwrDictHdr *DecumaWord_GetSubDict(const HwrDictHdr *d) {
    return (HwrDictHdr *)((const u8 *)d + d->f8);
}

HwrMainDict *DecumaWord_GetMainDict(const HwrDictHdr *d) {
    return (HwrMainDict *)((const u8 *)d + d->f4);
}

s8 DecumaWord_OffsetPermIndex(s8 a, int b) {
    if (a < 0) {
        return (s8)(a - b);
    }
    return (s8)(a + b);
}

int DecumaWord_FindStrokeInPerm(const s8 *arr, int target) {
    int i;
    for (i = 0; i < 6; i++) {
        int v = (i < 6) ? ((arr[i] < 0 ? -arr[i] : arr[i]) - 1) : i;
        if (target == v) {
            return i;
        }
    }
    return -1;
}

HwrMaskEntry *DecumaWord_GetMaskEntry(HwrIter *it) {
    if (it->f10 == 0) {
        u16 idx = it->f18->f0;
        return DecumaWord_GetMainMaskEntries(it->f8) + idx;
    } else {
        int idx = ((int)(uptr)DecumaWord_IterGetDiacriticStrOffset(it) - (int)(uptr)DecumaWord_SubDictGetStrOffsets(it->subDict)) / 4;
        return DecumaWord_GetSubMaskEntries(it->f8) + idx;
    }
}

void DecumaWord_TestCategoryMask(int *out0, int *out1, HwrIter *it, Mask64 m) {
    HwrMaskEntry *e = DecumaWord_GetMaskEntry(it);
    *out0 = ((e->m0 & m.lo) != 0 && (e->m1 & m.hi) != 0) ? 1 : 0;
    *out1 = ((e->m2 & m.lo) != 0 && (e->m3 & m.hi) != 0) ? 1 : 0;
}

int DecumaWord_ValidateDict(const HwrDictHdr *d) {
    if (d->f0 != 2) return 1;
    if (DecumaWord_ValidateMainDict(DecumaWord_GetMainDict(d)) != 0) return 1;
    if (DecumaWord_ValidateSubDict(DecumaWord_GetSubDict(d)) != 0) return 1;
    return 0;
}

int DecumaWord_ValidateMainDict(const HwrMainDict *d) {
    if (d->f20 != 0x20) return 1;
    if (d->f22 != 8) return 1;
    if (d->f1 > 6) return 1;
    if (d->f23 > 8) return 1;
    if (d->f3 != 0x50 || d->fe != 0x50 || d->ff != 0x50) {
        return 1;
    }
    return 0;
}

int DecumaWord_ValidateSubDict(const HwrDictHdr *d) {
    if (d->f0 > 2) return 1;
    if (d->f3c != 2 || d->f3d != 1 || d->f3e != 2 || d->f3f != -1) {
        return 1;
    }
    return 0;
}

int DecumaWord_StrCmpU16(const u16 *a, const u16 *b) {
    while (*a != 0 && *b != 0) {
        if (*a > *b) return 1;
        if (*a < *b) return -1;
        a++;
        b++;
    }
    if (*a == *b) return 0;
    return (*a == 0) ? -1 : 1;
}

int DecumaWord_StrLenU16(const u16 *s) {
    int n = 0;
    while (*s++ != 0) {
        n++;
    }
    return n;
}

int DecumaWord_CopyStrU16Alt(u16 *dst, const u16 *src, int max) {
    int n = 0;
    while (*src != 0 && n < max) {
        *dst++ = *src;
        src++;
        n++;
    }
    if (n < max) {
        *dst = 0;
    }
    return n;
}

int DecumaWord_CopyStrUpperU16Alt(u16 *dst, const u16 *src, int max) {
    int n = 0;
    while (*src != 0 && n < max) {
        *dst++ = DecumaWord_ToUpperCharU16(*src);
        src++;
        n++;
    }
    if (n < max) {
        *dst = 0;
    }
    return n;
}
