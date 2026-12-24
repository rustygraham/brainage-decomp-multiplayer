typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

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

extern HwrSubNode *DecumaWord_IterGetSubNode(HwrIter *it);
extern HwrRec8 *DecumaWord_IterGetMainRec(HwrIter *it);

int DecumaWord_IterGetPermutations(HwrIter *it, s8 **outPerms, int maxPerms) {
    HwrMainDict *md = it->mainDict;
    HwrDictHdr *sub = it->subDict;
    HwrTbl8 *tbl = (HwrTbl8 *)((u8 *)sub + sub->f1c);
    s8 *idxArr;
    s8 *permBase;
    int i;

    tbl += (it->f10 != 0) ? DecumaWord_IterGetSubNode(it)->f2 : DecumaWord_IterGetMainRec(it)->f6;
    idxArr = (s8 *)sub + tbl->f4;
    permBase = (s8 *)sub + sub->f18;

    for (i = 0; i < tbl->f0 && i < maxPerms; i++) {
        outPerms[i] = permBase + md->f1 * idxArr[i];
    }
    return i;
}
