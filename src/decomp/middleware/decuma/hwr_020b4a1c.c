typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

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
    void *mainDict;
    void *subDict;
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

int DecumaWord_IterGetCoarseVariance(HwrIter *it) {
    HwrMainNode *mn;
    HwrSubNode *sn;
    int sum2, dx, dy;
    if (it->f10 == 0) {
        return it->f18->f18;
    }
    if (it->fe == 0) {
        return DecumaWord_IterGetSubNode(it)->f18;
    }
    mn = it->f18;
    sn = DecumaWord_IterGetSubNode(it);
    sum2 = mn->f14 + sn->f14;
    sum2 += it->f12 * (sn->f1c * 2 + it->f12 * it->f10 * 8);
    sum2 += it->f14 * (sn->f1e * 2 + it->f14 * it->f10 * 8);
    sum2 *= (it->fe + it->f10) * 8;
    dx = mn->f1c + sn->f1c + it->f12 * it->f10 * 8;
    dy = mn->f1e + sn->f1e + it->f14 * it->f10 * 8;
    return sum2 - dx * dx - dy * dy;
}
