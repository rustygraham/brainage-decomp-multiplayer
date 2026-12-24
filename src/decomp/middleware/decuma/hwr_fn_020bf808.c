typedef int s32;

typedef void (*HwrEvalFn)(void *ctx, void *res);

extern void DecumaIso_DisambigRule12_HookCurve(void *ctx, void *res);
extern void DecumaIso_DisambigRule03_BottomCurveRatio(void *ctx, void *res);
extern void DecumaIso_DisambigRule02_TailCurveRatio(void *ctx, void *res);
extern void DecumaIso_DisambigRule01_LoopClosure60(void *ctx, void *res);
extern void DecumaIso_DisambigRule00_LoopClosure55(void *ctx, void *res);
extern void DecumaIso_DisambigRule09_ZigzagHeightRatio(void *ctx, void *res);
extern void DecumaIso_DisambigRule11_ZigzagSlopeDiff(void *ctx, void *res);
extern void DecumaIso_DisambigRule10_ArchAreaRatio(void *ctx, void *res);
extern void DecumaIso_DisambigRule08_CommonTrimScore(void *ctx, void *res);
extern void DecumaIso_DisambigRule05_ForceWinner(void *ctx, void *res);
extern void DecumaIso_DisambigRule07_SubrangeScore(void *ctx, void *res);
extern void DecumaIso_DisambigRule04_SubrangeDipRatio(void *ctx, void *res);
extern void DecumaIso_DisambigRule06_MaskedRescore(void *ctx, void *res);

HwrEvalFn DecumaIso_GetDisambigRuleFn(s32 id) {
    switch (id) {
    case 0: return DecumaIso_DisambigRule00_LoopClosure55;
    case 1: return DecumaIso_DisambigRule01_LoopClosure60;
    case 2: return DecumaIso_DisambigRule02_TailCurveRatio;
    case 3: return DecumaIso_DisambigRule03_BottomCurveRatio;
    case 4: return DecumaIso_DisambigRule04_SubrangeDipRatio;
    case 5: return DecumaIso_DisambigRule05_ForceWinner;
    case 6: return DecumaIso_DisambigRule06_MaskedRescore;
    case 7: return DecumaIso_DisambigRule07_SubrangeScore;
    case 8: return DecumaIso_DisambigRule08_CommonTrimScore;
    case 9: return DecumaIso_DisambigRule09_ZigzagHeightRatio;
    case 10: return DecumaIso_DisambigRule10_ArchAreaRatio;
    case 11: return DecumaIso_DisambigRule11_ZigzagSlopeDiff;
    case 12: return DecumaIso_DisambigRule12_HookCurve;
    default: return 0;
    }
}
