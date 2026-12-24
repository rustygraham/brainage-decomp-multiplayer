typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u32 pad0[9];
    s32 sumX;
    s32 sumY;
} HwrSetSum;

typedef struct {
    u32 f00;
    s32 f04;
    s32 f08;
    s32 f0c;
    s32 f10;
    s32 f14;
} HwrAffine;

extern s16 DecumaWord_ApproxSqrtOneMinusX(float v, s32 scale);
extern u32 DecumaWord_CalcScaledSqrtRatio(float a, float b, s32 scale);
extern s32 DecumaWord_FixedAtan2(s32 a, s32 b);
extern s32 DecumaWord_HypotInt(s32 a, s32 b);
extern u32 DecumaWord_ISqrtU32(u32 v);

s32 DecumaWord_CalcMaxHorizontalWidth(const s16 *xs, const s16 *ys, s32 lo, s32 hi, s32 mid) {
    s32 j;
    s32 best = 0;
    if (xs == 0 || ys == 0) {
        return 0;
    }
    if (lo < 0 || hi >= 32) {
        return 0;
    }
    if (lo > hi) {
        return 0;
    }
    if (hi <= mid || lo >= mid) {
        return 0;
    }
    for (; lo < mid; lo++) {
        s32 bestDy = 0x7fffffff;
        s32 bestJ = 0;
        s32 dx;
        for (j = mid + 1; j <= hi; j++) {
            s32 dy = ys[lo] - ys[j];
            if (dy < 0) dy = -dy;
            if (dy < bestDy) {
                bestDy = dy;
                bestJ = j;
            }
        }
        dx = xs[lo] - xs[bestJ];
        if (dx < 0) dx = -dx;
        if (dx > best) {
            best = dx;
        }
    }
    return best;
}
