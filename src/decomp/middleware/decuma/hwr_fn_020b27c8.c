typedef int s32;

typedef void (*HwrEvalFn)(void *ctx, void *res);

extern void DecumaWord_DisambigRule12_HookCurve(void *ctx, void *res);
extern void DecumaWord_DisambigRule03_BottomCurveRatio(void *ctx, void *res);
extern void DecumaWord_DisambigRule02_TailCurveRatio(void *ctx, void *res);
extern void DecumaWord_DisambigRule01_LoopClosure60(void *ctx, void *res);
extern void DecumaWord_DisambigRule00_LoopClosure55(void *ctx, void *res);
extern void DecumaWord_DisambigRule09_ZigzagHeightRatio(void *ctx, void *res);
extern void DecumaWord_DisambigRule11_ZigzagSlopeDiff(void *ctx, void *res);
extern void DecumaWord_DisambigRule10_ArchAreaRatio(void *ctx, void *res);
extern void DecumaWord_DisambigRule08_CommonTrimScore(void *ctx, void *res);
extern void DecumaWord_DisambigRule05_ForceWinner(void *ctx, void *res);
extern void DecumaWord_DisambigRule07_SubrangeScore(void *ctx, void *res);
extern void DecumaWord_DisambigRule04_SubrangeDipRatio(void *ctx, void *res);
extern void DecumaWord_DisambigRule06_MaskedRescore(void *ctx, void *res);

HwrEvalFn DecumaWord_GetDisambigRuleFn(s32 id) {
    switch (id) {
    case 0: return DecumaWord_DisambigRule00_LoopClosure55;
    case 1: return DecumaWord_DisambigRule01_LoopClosure60;
    case 2: return DecumaWord_DisambigRule02_TailCurveRatio;
    case 3: return DecumaWord_DisambigRule03_BottomCurveRatio;
    case 4: return DecumaWord_DisambigRule04_SubrangeDipRatio;
    case 5: return DecumaWord_DisambigRule05_ForceWinner;
    case 6: return DecumaWord_DisambigRule06_MaskedRescore;
    case 7: return DecumaWord_DisambigRule07_SubrangeScore;
    case 8: return DecumaWord_DisambigRule08_CommonTrimScore;
    case 9: return DecumaWord_DisambigRule09_ZigzagHeightRatio;
    case 10: return DecumaWord_DisambigRule10_ArchAreaRatio;
    case 11: return DecumaWord_DisambigRule11_ZigzagSlopeDiff;
    case 12: return DecumaWord_DisambigRule12_HookCurve;
    default: return 0;
    }
}
