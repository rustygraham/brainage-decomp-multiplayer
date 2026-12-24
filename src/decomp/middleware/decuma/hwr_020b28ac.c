typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s16 x[32];
    s16 y[32];
    u32 pad80[32];
    s32 sumX;
    s32 sumY;
    u32 sumSq;
    s32 count;
    u32 pad110[2];
    u8 minXIdx;
    u8 maxXIdx;
    u8 minYIdx;
    u8 maxYIdx;
} HwrStroke;

typedef struct {
    HwrStroke *strokes[6];
    s32 count;
    s16 f1c;
    u16 pad1e;
    s32 f20;
    s32 sumX;
    s32 sumY;
    s32 totalCount;
    float variance;
} HwrStrokeSet;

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
    const s16 *f18;
    void *f1c;
} HwrIter;

typedef struct {
    HwrIter it;
    s16 score;
    s16 penalty;
    s32 f24;
    s32 f28;
    s32 f2c;
    u32 pad30[4];
    s8 f40;
    s8 f41;
    u8 perm[6];
    s32 mode;
} HwrCandItem;

typedef struct {
    u8 pad00[5];
    u8 fn_id;
    u8 f06;
    u8 pad07;
    void *f08;
} HwrRule;

typedef struct {
    void *f00;
    u8 f04;
    u8 pad05[3];
    s32 f08;
    void *f0c;
    HwrCandItem *cands;
    void *strokes;
    void *f18;
} HwrCtx;

typedef struct {
    s32 win;
    s32 f04;
} HwrRes;

typedef void (*HwrEvalFn)(HwrCtx *ctx, HwrRes *res);

extern void DecumaWord_CopyStrokeSet(HwrStrokeSet *dst, const HwrStrokeSet *src);
extern s32 DecumaWord_FilterListContains(const void *list, const HwrIter *it);
extern void *DecumaWord_FindCandFilterList(const HwrIter *it);
extern HwrEvalFn DecumaWord_GetDisambigRuleFn(s32 id);
extern HwrRule *DecumaWord_FindDisambigRule(HwrIter *it0, HwrIter *it1, s8 *out_flag);
extern s32 DecumaWord_SubDictGetNodeCount(void *subDict, s32 a1);
extern s32 DecumaWord_MainDictGetNodeCount(void *mainDict, s32 a1);

#define HWR_ITER_VALID(it) \
    ((it)->mainDict != 0 && \
     (it)->subDict != 0 && \
     (it)->f8 != 0 && \
     (it)->fc >= 0 && (it)->fc < DecumaWord_MainDictGetNodeCount((it)->mainDict, (it)->fe) && \
     ((it)->f10 == 0 || ((it)->ff >= 0 && (it)->ff < DecumaWord_SubDictGetNodeCount((it)->subDict, (it)->f10))))

void DecumaWord_ApplyDisambigRule(HwrCandItem *items, s32 count, HwrStrokeSet *ss, s32 f08, s32 f0c, void *f18) {
    s8 flag;
    HwrRes res;
    HwrCtx ctx;
    HwrRule *rule;
    HwrEvalFn fn;
    s32 i;

    if (count < 2) {
        return;
    }
    if (!HWR_ITER_VALID(&items[0].it) || !HWR_ITER_VALID(&items[1].it)) {
        return;
    }
    if (f08 != 0 || f0c <= 0) {
        return;
    }
    if (DecumaWord_FilterListContains(DecumaWord_FindCandFilterList(&items[1].it), &items[0].it) != 0) {
        return;
    }
    rule = DecumaWord_FindDisambigRule(&items[0].it, &items[1].it, &flag);
    if (rule == 0) {
        return;
    }
    fn = DecumaWord_GetDisambigRuleFn(rule->fn_id);
    if (fn == 0) {
        return;
    }
    {
        HwrStroke tmpStrokes[6] = {0};
        HwrStrokeSet tmpSet = {0};
        HwrCandItem tmp;

        for (i = 0; i < 6; i++) {
            tmpSet.strokes[i] = &tmpStrokes[i];
        }
        DecumaWord_CopyStrokeSet(&tmpSet, ss);
        tmpSet.f1c = 8;
        ctx.f08 = flag;
        ctx.f00 = rule->f08;
        ctx.f04 = rule->f06;
        ctx.f0c = ss;
        ctx.strokes = &tmpSet;
        ctx.f18 = f18;
        ctx.cands = items;
        fn(&ctx, &res);
        if (res.win == 1) {
            tmp = items[0];
            items[0] = items[1];
            items[1] = tmp;
            items[1].score = items[0].score;
            items[1].penalty = items[0].penalty;
            items[0].score = tmp.score;
            items[0].penalty = tmp.penalty;
        }
    }
}
