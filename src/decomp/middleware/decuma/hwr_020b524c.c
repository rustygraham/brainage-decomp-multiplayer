#include "portable_types.h"
typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;

typedef struct {
    s16 x;
    s16 y;
} HwrPoint16;

typedef struct {
    s32 count;
    const HwrPoint16 *pts;
} HwrStroke;

typedef struct {
    u32 count;
    const HwrStroke *strokes;
} HwrInput;

typedef struct {
    u32 pad0[4];
    s32 offX;
    s32 offY;
    s32 shift;
} HwrUserCfg;

typedef struct {
    u8 raw[0x20];
} HwrCfg;

typedef struct {
    u8 raw[0xe4];
} HwrCandItem;

typedef struct {
    HwrPoint16 *ptrs[6];
    u8 count;
    u8 pad19[3];
} CacheEntry;

typedef struct {
    HwrCfg cfg;
    HwrCandItem cands[1];
    CacheEntry blk;
    HwrPoint16 pts[6][32];
    u8 workBuf[0xe70];
} HwrWork;

typedef struct HwrCandList HwrCandList;
typedef struct HwrResultItem HwrResultItem;

extern void SDK_VersionStr_DecumaIso(void);
extern void OSi_ReferSymbol(void (*fn)(void));
extern s32 DecumaIso_ValidateInput(const HwrInput *input, void *outBuf, void *work);
extern void *memset(void *dst, int val, csize n);
extern s32 DecumaIso_InitConfig(const HwrUserCfg *in, HwrCfg *out);
extern void DecumaIso_ResampleStrokeArcLen(const HwrPoint16 *src, s32 srcCount, HwrPoint16 *dst, s32 dstCount, s32 offX, s32 offY, s32 shift);
extern s32 DecumaIso_RecognizeStrokeBlock(HwrCandItem *items, s32 maxItems, const HwrCfg *cfg, const CacheEntry *blk, HwrCandList *prev, void *workBuf);
extern s32 DecumaIso_FormatResults(HwrResultItem *out, s32 maxOut, const HwrCandItem *cands, s32 numCands);

s32 Decuma_RecognizeIsolated(const HwrInput *input, HwrResultItem *out, u32 maxOut, s32 *outCount, const HwrUserCfg *userCfg, void *workBuf) {
    u32 i;
    u32 n;
    s32 err;
    s32 resultCount = 0;
    HwrWork *work = (HwrWork *)workBuf;

    OSi_ReferSymbol(SDK_VersionStr_DecumaIso);
    err = DecumaIso_ValidateInput(input, out, work);
    if (err == 0) {
        memset(work, 0, sizeof(HwrWork));
        err = DecumaIso_InitConfig(userCfg, &work->cfg);
    }
    if (err == 0 && (s32)input->count > 6) {
        if (outCount != 0) {
            *outCount = 0;
        }
        return err;
    }
    if (err == 0) {
        u32 maxCands;
        s32 numCands;

        for (i = 0; i < input->count; i++) {
            const HwrStroke *s = &input->strokes[i];
            DecumaIso_ResampleStrokeArcLen(s->pts, s->count, work->pts[i], 32, userCfg->offX, userCfg->offY, userCfg->shift);
        }
        for (i = 0, n = 0; i < input->count - 1; i++) {
            work->blk.ptrs[n++] = work->pts[i];
        }
        work->blk.ptrs[n++] = work->pts[input->count - 1];
        work->blk.count = (u8)n;

        maxCands = maxOut > 2 ? maxOut : 2;
        if (maxCands >= 3) {
            maxCands = 3;
        }
        numCands = DecumaIso_RecognizeStrokeBlock(work->cands, (s32)maxCands, &work->cfg, &work->blk, 0, work->workBuf);
        resultCount = DecumaIso_FormatResults(out, (s32)maxOut, work->cands, numCands);
    }
    if (outCount != 0) {
        *outCount = resultCount;
    }
    return err;
}
