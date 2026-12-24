typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x20];
} HwrIter;

typedef struct {
    s16 minVal;
    s16 minSlope;
    s16 maxVal;
    s16 maxSlope;
} HwrRange;

extern s16 data_020c84ec;
extern u16 DecumaWord_IterGetAnglePeriod(HwrIter *it);
extern int DecumaWord_WrapSignedMod(int a, int m);
extern const HwrRange *DecumaWord_IterGetAngleRange(HwrIter *it);

int DecumaWord_CalcAnglePenalty(int a0, HwrIter *it, int a2, int a3) {
    int limit = (data_020c84ec * 3) / 4;
    int d = DecumaWord_WrapSignedMod(a0 - a2, DecumaWord_IterGetAnglePeriod(it));
    int pen = 0;
    const HwrRange *rng = DecumaWord_IterGetAngleRange(it);
    int diff = rng->minVal - d;
    if (diff > 0) {
        pen += (diff * rng->minSlope * a3) / 1024;
    }
    diff = d - rng->maxVal;
    if (diff > 0) {
        pen += (diff * rng->maxSlope * a3) / 1024;
    }
    if (pen > limit) {
        pen = limit;
    }
    return pen;
}
