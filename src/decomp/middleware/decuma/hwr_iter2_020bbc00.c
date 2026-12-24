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

int DecumaIso_IsOutsideRect(int x, int y, int x0, int x1, s16 y0, s16 y1) {
    int ok = 1;
    ok &= (x > x0);
    ok &= (x < x1);
    ok &= (y > y0);
    ok &= (y < y1);
    return !ok;
}

int DecumaIso_IsUniformSign(const s16 *arr, int n) {
    int i;
    int ok = 1;
    if (arr == 0) {
        return 0;
    }
    for (i = 1; i < n; i++) {
        ok &= (DecumaIso_SignInt(arr[i]) == DecumaIso_SignInt(arr[i - 1]));
        if (ok == 0) {
            break;
        }
    }
    return ok;
}

int DecumaIso_HasSameSign(int a, int b) {
    return DecumaIso_SignInt(a) == DecumaIso_SignInt(b);
}

double DecumaIso_SignDouble(double x) {
    if (x <= 0.0) {
        return -1.0;
    }
    if (x > 0.0) {
        return 1.0;
    }
    return 0.0;
}

s16 DecumaIso_SignInt(int x) {
    if (x < 0) return -1;
    if (x > 0) return 1;
    return 0;
}

void DecumaIso_MainIterInit(HwrMainIter *m, u8 a, int b, HwrIter *src, HwrCandList *list) {
    m->it.f18 = 0;
    m->it.f1c = 0;
    m->it.fe = a;
    m->it.f10 = 0;
    m->it.ff = 0;
    m->it.mainDict = src->mainDict;
    m->it.subDict = src->subDict;
    m->it.f8 = src->f8;
    m->it.fc = -1;
    m->it.f12 = 0;
    m->it.f14 = 0;
    m->f28 = (b > 0 && list->count > -1) ? 1 : 0;
    m->f2c = (b > 0 && list->count == -2) ? 1 : 0;
    m->f30 = list;
    m->f34 = -1;
    m->f20 = b;
    if ((int)a > ((u8 *)src->mainDict)[2] || b > *(u16 *)src->subDict) {
        m->f24 = 0;
        return;
    }
    if (m->f28 != 0) {
        m->f24 = list->count;
        return;
    }
    m->f24 = DecumaIso_MainDictGetNodeCount(src->mainDict, a);
}
