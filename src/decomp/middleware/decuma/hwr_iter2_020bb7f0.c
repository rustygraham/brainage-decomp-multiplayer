typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u32 pad0[6];
    int f18;
} StrokeBox;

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
    void *f18;
    void *f1c;
} HwrIter;

typedef struct {
    u32 mask;
    int count;
    HwrIter it;
} HwrSubIter;

typedef struct {
    u8 *arr;
    int count;
} HwrCandList;

typedef struct {
    HwrIter it;
    int f20;
    int f24;
    int f28;
    int f2c;
    HwrCandList *f30;
    int f34;
} HwrMainIter;

extern void DecumaIso_GetStrokeSetBBox(StrokeBox *s, int x, s16 *x0, s16 *x1, s16 *y0, s16 *y1);
extern int DecumaIso_ApproxHypotInt(int dx, int dy);
extern u32 DecumaIso_SubDictGetAttachMask(void *sub, int idx, int b);
extern int DecumaIso_SubDictGetNodeCount(void *sub, int b);
extern u8 *DecumaIso_IterGetSymbolEntry(HwrIter *it);
extern int DecumaIso_MainDictGetNodeCount(void *mainDict, int a);
extern void DecumaIso_IterLoadSubNode(HwrIter *it);
extern void DecumaIso_IterLoadMainNode(HwrIter *it);
extern s16 DecumaIso_SignInt(int x);

int DecumaIso_MainIterSyncCurrent(HwrMainIter *m) {
    int ok;
    if (m->f28 != 0) {
        if (m->f34 < m->f24) {
            m->it = *(HwrIter *)(m->f30->arr + m->f34 * 0x4c);
            ok = 1;
        } else {
            ok = 0;
        }
    } else {
        if (m->f34 >= m->f24) {
            ok = 0;
        } else {
            ok = 1;
        }
    }
    if (ok != 0 && m->it.f18 == 0) {
        DecumaIso_IterLoadMainNode(&m->it);
    }
    return ok;
}

void DecumaIso_SubIterInit(HwrSubIter *s, HwrIter *src, u8 b) {
    int idx;
    s->it = *src;
    s->it.f10 = b;
    if (src->f10 != 0) {
        idx = -1;
    } else {
        idx = *(s8 *)(DecumaIso_IterGetSymbolEntry(src) + 4);
    }
    s->mask = DecumaIso_SubDictGetAttachMask(src->subDict, idx, b);
    s->count = DecumaIso_SubDictGetNodeCount(s->it.subDict, b);
    s->it.ff--;
}

int DecumaIso_SubIterNext(HwrSubIter *s) {
    HwrIter *it = &s->it;
    s8 *p = &it->ff;
    int found = 0;
    while (1) {
        (*p)++;
        it->f1c = 0;
        if (it->ff >= s->count) {
            break;
        }
        if ((s->mask >> it->ff) & 1) {
            found = 1;
            break;
        }
    }
    if (found != 0 && it->f1c == 0) {
        DecumaIso_IterLoadSubNode(it);
    }
    return found;
}

void *DecumaIso_MainIterGetCurrentCand(HwrMainIter *m) {
    if (m != 0 && m->f28 != 0) {
        return m->f30->arr + m->f34 * 0x4c;
    }
    return 0;
}

void DecumaIso_IterSetSubOffset(HwrIter *it, s16 a, s16 b) {
    it->f12 = a;
    it->f14 = b;
}

int DecumaIso_IsTinyDotStrokeSet(StrokeBox *s, int a, int b) {
    s16 y0, y1, x0, x1;
    int thr;
    if (s->f18 == 1) {
        DecumaIso_GetStrokeSetBBox(s, s->f18, &x0, &x1, &y0, &y1);
        if (a != b) {
            thr = (a - b) / 3;
            if (thr < 5) {
                thr = 5;
            }
        } else {
            thr = 5;
        }
        if (DecumaIso_ApproxHypotInt(x1 - x0 + 1, y1 - y0 + 1) <= thr) {
            return 1;
        }
    }
    return 0;
}
