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

extern s16 data_020c8644;
extern u16 DecumaIso_IterGetAnglePeriod(HwrIter *it);
extern int DecumaIso_WrapSignedMod(int a, int m);
extern const HwrRange *DecumaIso_IterGetAngleRange(HwrIter *it);

int DecumaIso_CalcAnglePenalty(int a0, HwrIter *it, int a2, int a3) {
    int limit = (data_020c8644 * 3) / 4;
    int d = DecumaIso_WrapSignedMod(a0 - a2, DecumaIso_IterGetAnglePeriod(it));
    int pen = 0;
    const HwrRange *rng = DecumaIso_IterGetAngleRange(it);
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
