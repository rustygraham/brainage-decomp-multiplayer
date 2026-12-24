typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;
typedef int BOOL;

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

extern u16 *DecumaWord_IterGetSymbolStr(HwrIter *it);

HwrPair12 *DecumaWord_FindDisambigRule(HwrIter *it0, HwrIter *it1, u8 *outFlag) {
    u16 c0 = *DecumaWord_IterGetSymbolStr(it0);
    u16 c1 = *DecumaWord_IterGetSymbolStr(it1);
    HwrDictHdr *sub = it0->subDict;
    int swapped = 0;
    int idx;
    HwrTbl8 *tbl;
    HwrPair12 *p;
    int count;
    int i;

    if (it0->mainDict->f0 != 0 || it1->mainDict->f0 != 0) {
        return 0;
    }

    if (c0 > c1) {
        u16 tmp = c0;
        c0 = c1;
        c1 = tmp;
        swapped = 1;
    }

    idx = it0->fe + it0->f10 - 1;
    tbl = (HwrTbl8 *)((u8 *)sub + sub->f2c);
    p = (HwrPair12 *)((u8 *)sub + tbl[idx].f4);
    count = tbl[idx].f0;

    for (i = 0; i < count; i++, p++) {
        if (p->f0 == c0 && p->f2 == c1) {
            if ((p->f4 == 0 && swapped != 0) || (p->f4 == 1 && swapped == 0)) {
                *outFlag = 1;
                return p;
            } else {
                *outFlag = 0;
                return p;
            }
        }
    }
    return 0;
}
