typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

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
    HwrIter it;
    u8 pad20[0x28];
    int f48;
} HwrCand76;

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

extern void *DecumaWord_MainIterGetCurrentCand(HwrMainIter *m);
extern int DecumaWord_MainIterSyncCurrent(HwrMainIter *m);
extern u16 DecumaWord_SubDictGetAttachMask(void *sub, int idx, int b);
extern u8 *DecumaWord_IterGetSymbolEntry(HwrIter *it);
extern u16 *DecumaWord_IterGetSymbolStr(HwrIter *it);
extern void DecumaWord_IterLoadMainNode(HwrIter *it);

int DecumaWord_MainIterNext(HwrMainIter *m) {
    if (m->f28 != 0) {
        HwrCand76 *cand;
        int *p34 = &m->f34;
        while (1) {
            int idx;
            (*p34)++;
            if (m->f34 >= m->f24) {
                return DecumaWord_MainIterSyncCurrent(m);
            }
            cand = (HwrCand76 *)DecumaWord_MainIterGetCurrentCand(m);
            if (m->f20 > 0 && m->it.fe > 1 && *DecumaWord_IterGetSymbolStr(&cand->it) == 0x69 && cand->f48 == 0) {
                continue;
            }
            if (cand->it.f10 != 0) {
                idx = -1;
            } else {
                idx = *(s8 *)(DecumaWord_IterGetSymbolEntry(&cand->it) + 4);
            }
            if (idx == -1) {
                continue;
            }
            if (DecumaWord_SubDictGetAttachMask(m->it.subDict, idx, m->f20) == 0) {
                continue;
            }
            return DecumaWord_MainIterSyncCurrent(m);
        }
    } else if (m->f20 == 0) {
        m->f34++;
        m->it.fc++;
        m->it.f18 = 0;
        return DecumaWord_MainIterSyncCurrent(m);
    } else {
        while (1) {
            s8 idx;
            m->f34++;
            if (m->f34 >= m->f24) {
                return DecumaWord_MainIterSyncCurrent(m);
            }
            m->it.fc = (s16)m->f34;
            DecumaWord_IterLoadMainNode(&m->it);
            idx = (m->it.f10 != 0) ? -1 : *(s8 *)(DecumaWord_IterGetSymbolEntry(&m->it) + 4);
            if (idx == -1) {
                continue;
            }
            if (DecumaWord_SubDictGetAttachMask(m->it.subDict, idx, m->f20) == 0) {
                continue;
            }
            return DecumaWord_MainIterSyncCurrent(m);
        }
    }
}
