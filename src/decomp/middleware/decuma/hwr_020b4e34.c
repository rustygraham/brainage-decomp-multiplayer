#include "portable_types.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s32 count;
    void *pts;
} HwrInputStroke;

typedef struct {
    s32 count;
    HwrInputStroke *strokes;
} HwrInput;

typedef struct {
    u32 a;
    u32 b;
} HwrFilter;

typedef struct {
    HwrFilter filter;
    s32 angle;
    s32 f0c;
    s32 f10;
    s32 f14;
    s32 f18;
    s32 minY;
    s32 maxY;
    void *dict;
    void *extra18;
    void *extra1c;
} HwrUserCfg;

typedef struct {
    HwrFilter filter;
    s32 f08;
    s32 f0c;
    s16 minY;
    s16 maxY;
    void *dict;
    void *extra18;
    void *extra1c;
} HwrCfg;

typedef struct {
    u8 pad0[0x20];
    s16 score;
    s16 penalty;
    const u16 *str;
    u8 pad28[0x20];
    s32 mode;
} HwrCandItem;

typedef struct {
    u16 *buf;
    s32 cap;
    s32 score;
} HwrResultItem;

typedef struct {
    void *strokes[6];
    u8 count;
    u8 pad19[3];
} HwrBlk;

typedef struct {
    u8 data[0x80];
} HwrResampledStroke;

typedef struct {
    HwrCfg cfg;
    HwrCandItem cands[3];
    HwrBlk blk;
    HwrResampledStroke strokes[6];
    u8 workBuf[0xe70];
} HwrSessionWork;

extern void OSi_ReferSymbol(void *p);
extern void *memset(void *dst, int val, csize n);
extern s32 DecumaIso_ValidateConfig(const HwrCfg *cfg);
extern s32 DecumaIso_RecognizeStrokeBlock(HwrCandItem *cands, s32 cap, const HwrCfg *cfg, const HwrBlk *blk, void *prev, void *workBuf);
extern void DecumaIso_ResampleStrokeArcLen(const void *pts, s32 count, void *dst, s32 dstCount, s32 a4, s32 a5, s32 a6);
extern s32 DecumaIso_CopyStrUpperU16(u16 *dst, const u16 *src, s32 max);
extern s32 DecumaIso_CopyStrU16(u16 *dst, const u16 *src, s32 max);
extern s32 DecumaIso_IsValidCategoryTable(const void *p);

s32 DecumaIso_InitConfig(const HwrUserCfg *in, HwrCfg *out);
s32 DecumaIso_ValidateInput(const HwrInput *input, void *outBuf, void *work);
s32 DecumaIso_FormatResults(HwrResultItem *out, s32 maxOut, const HwrCandItem *cands, s32 numCands);

s32 DecumaIso_FormatResults(HwrResultItem *out, s32 maxOut, const HwrCandItem *cands, s32 numCands) {
    s32 score;
    s32 i;
    s32 outCount = 0;
    if (out == 0 || cands == 0) {
        return 0;
    }
    for (i = 0; i < numCands && outCount < maxOut; i++, cands++) {
        score = cands->score + cands->penalty;
        outCount++;
        if (score > 1000) {
            score = 1000;
        }
        out->score = score;
        if (cands->mode == 1) {
            if (out->buf != 0) {
                DecumaIso_CopyStrUpperU16(out->buf, cands->str, out->cap);
            }
            out++;
        } else if (cands->mode == 2) {
            if (out->buf != 0) {
                DecumaIso_CopyStrU16(out->buf, cands->str, out->cap);
            }
            out++;
            if (outCount < maxOut) {
                if (out->buf != 0) {
                    DecumaIso_CopyStrUpperU16(out->buf, cands->str, out->cap);
                }
                out->score = score;
                outCount++;
                out++;
            }
        } else {
            if (out->buf != 0) {
                DecumaIso_CopyStrU16(out->buf, cands->str, out->cap);
            }
            out++;
        }
    }
    return outCount;
}

s32 DecumaIso_ValidateInput(const HwrInput *input, void *outBuf, void *work) {
    s32 i;
    const HwrInputStroke *st;
    if (input == 0) {
        return 6;
    }
    st = input->strokes;
    if (st == 0) {
        return 7;
    }
    for (i = 0; i < input->count; i++, st++) {
        if (st->pts == 0) {
            return 8;
        }
        if (st->count == 0) {
            return 0xe;
        }
    }
    if (input->count == 0) {
        return 0x10;
    }
    if (outBuf == 0) {
        return 5;
    }
    if (work == 0) {
        return 0x18;
    }
    return 0;
}

s32 DecumaIso_InitConfig(const HwrUserCfg *in, HwrCfg *out) {
    if (in == 0) {
        return 4;
    }
    if (in->extra1c != 0 && DecumaIso_IsValidCategoryTable(in->extra1c) == 0) {
        return 0xcb;
    }
    if (in->angle < 0 || in->angle >= 360) {
        return 0xc8;
    }
    if (in->f0c < 0 || in->f0c > 0x400) {
        return 0xc9;
    }
    if (in->angle != 0) {
        if (in->minY != 0 || in->maxY != 0) {
            return 0xca;
        }
    } else if (in->minY < in->maxY) {
        return 0xca;
    }
    memset(out, 0, sizeof(HwrCfg));
    out->minY = (s16)((in->minY + in->f14) >> in->f18);
    out->filter = in->filter;
    out->maxY = (s16)((in->maxY + in->f14) >> in->f18);
    out->f08 = (s16)((in->angle * 628) / 360);
    out->f0c = in->f0c;
    out->extra18 = in->extra18;
    out->extra1c = in->extra1c;
    out->dict = in->dict;
    switch (DecumaIso_ValidateConfig(out)) {
    case 2:
        return 3;
    case 3:
        return 0xb;
    case 6:
        return 0xcb;
    case 7:
        return 0xc;
    case 4:
        return 0xc;
    case 5:
        return 0xc;
    case 0:
        return 0;
    default:
        return 0;
    }
}
