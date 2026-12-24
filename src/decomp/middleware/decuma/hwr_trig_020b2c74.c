typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    void *f00;          /* +0x00 */
    void *f04;          /* +0x04 */
    void *f08;          /* +0x08 */
    s16 code_0c;        /* +0x0c */
    u8 f0e;             /* +0x0e */
    s8 f0f;             /* +0x0f */
    u8 f10;             /* +0x10 */
    u8 pad11[0x0f];
    s16 score0;         /* +0x20 */
    s16 score1;         /* +0x22 */
    u8 pad24[0x28];
} HwrCand;              /* size = 0x4c */

typedef struct {
    u8 pad00[5];
    u8 fn_id;           /* +0x05 */
    u8 f06;             /* +0x06 */
    u8 pad07;
    void *f08;          /* +0x08 */
} HwrRule;

typedef struct {
    void *f00;          /* +0x00 */
    u8 f04;             /* +0x04 */
    u8 pad05[3];
    s32 f08;            /* +0x08 */
    void *f0c;          /* +0x0c */
    HwrCand *cands;     /* +0x10 */
    void *strokes;      /* +0x14 */
    void *f18;          /* +0x18 */
} HwrCtx;

typedef struct {
    s32 win;
    s32 f04;
} HwrRes;

typedef struct {
    void *ptrs[6];      /* +0x00 .. +0x18 */
    u16 f18;            /* +0x18 */
    u16 f1a;            /* +0x1a */
    s16 f1c;            /* +0x1c (+0x44 on stack) */
    u16 pad1e;
    u32 pad20[5];       /* total = 0x34 bytes (13 words = 6*2 + 1) */
} StrokePool;

typedef void (*HwrEvalFn)(HwrCtx *ctx, HwrRes *res);

extern const s32 data_020c8554[];

extern void DecumaWord_CopyStrokeSet(StrokePool *pool, void *a1);
extern s32 DecumaWord_FilterListContains(s32 a0, HwrCand *c);
extern s32 DecumaWord_FindCandFilterList(HwrCand *c);
extern void DecumaWord_DisambigRule12_HookCurve(HwrCtx *ctx, HwrRes *res);
extern void DecumaWord_DisambigRule03_BottomCurveRatio(HwrCtx *ctx, HwrRes *res);
extern void DecumaWord_DisambigRule02_TailCurveRatio(HwrCtx *ctx, HwrRes *res);
extern void DecumaWord_DisambigRule01_LoopClosure60(HwrCtx *ctx, HwrRes *res);
extern void DecumaWord_DisambigRule00_LoopClosure55(HwrCtx *ctx, HwrRes *res);
extern void DecumaWord_DisambigRule09_ZigzagHeightRatio(HwrCtx *ctx, HwrRes *res);
extern void DecumaWord_DisambigRule11_ZigzagSlopeDiff(HwrCtx *ctx, HwrRes *res);
extern void DecumaWord_DisambigRule10_ArchAreaRatio(HwrCtx *ctx, HwrRes *res);
extern void DecumaWord_DisambigRule08_CommonTrimScore(HwrCtx *ctx, HwrRes *res);
extern void DecumaWord_DisambigRule05_ForceWinner(HwrCtx *ctx, HwrRes *res);
extern void DecumaWord_DisambigRule07_SubrangeScore(HwrCtx *ctx, HwrRes *res);
extern void DecumaWord_DisambigRule04_SubrangeDipRatio(HwrCtx *ctx, HwrRes *res);
extern void DecumaWord_DisambigRule06_MaskedRescore(HwrCtx *ctx, HwrRes *res);
extern s32 DecumaWord_WrapSignedMod(s32 a, s32 b);
extern HwrRule *DecumaWord_FindDisambigRule(HwrCand *c0, HwrCand *c1, s8 *out_flag);
extern s32 DecumaWord_SubDictGetNodeCount(void *p);
extern s32 DecumaWord_MainDictGetNodeCount(void *p, u8 f0e);

HwrEvalFn DecumaWord_GetDisambigRuleFn(s32 id);

s32 DecumaWord_FixedSin(s32 x) {
    x = DecumaWord_WrapSignedMod(x, 628);
    if (x >= 0) {
        s32 idx = (x * 64 + 157) / 314;
        if (idx < 33) {
            return data_020c8554[idx] + (data_020c8554[32 - idx] * (x - (idx * 314) / 64)) / 100;
        } else {
            return data_020c8554[64 - idx] - (data_020c8554[idx - 32] * (x - (idx * 314) / 64)) / 100;
        }
    } else {
        s32 idx = (x * 64 - 157) / 314;
        if (idx > -33) {
            return (data_020c8554[idx + 32] * (x - (idx * 314) / 64)) / 100 - data_020c8554[-idx];
        } else {
            return -(data_020c8554[idx + 64] + (data_020c8554[-32 - idx] * (x - (idx * 314) / 64)) / 100);
        }
    }
}

s32 DecumaWord_FixedCos(s32 x) {
    return DecumaWord_FixedSin(x + 157);
}
