#pragma opt_propagation off

typedef int s32;
typedef unsigned int u32;

typedef struct {
    u32 f00;
    s32 f04;
    s32 f08;
    s32 f0c;
    s32 f10;
    s32 f14;
} HwrOut;

typedef struct {
    s32 pad[9];
    s32 f24;
    s32 f28;
} HwrIn;

extern s32 DecumaWord_FixedAtan2(s32, s32);
extern u32 DecumaWord_CalcScaledSqrtRatio(float, float, s32);

void DecumaWord_ComputeMatchTransform(HwrOut *out, const HwrIn *in, s32 a2, s32 a3,
                   s32 a4, s32 a5, float a6, s32 a7, s32 a8, s32 a9) {
    u32 val;
    s32 x, y, d;
    d = a7;
    x = in->f24;
    y = in->f28;

    out->f10 = (x << 5) / d;
    out->f14 = (y << 5) / d;
    out->f08 = (a8 << 5) / a7;
    out->f0c = (a9 << 5) / a7;
    out->f04 = DecumaWord_FixedAtan2(a2, a3);

    if (a4 > 0) {
        val = DecumaWord_CalcScaledSqrtRatio((float)a5, a6, 0x200);
    } else {
        float f2 = (float)a2;
        float f3 = (float)a3;
        val = DecumaWord_CalcScaledSqrtRatio(f2 * f2 + f3 * f3, a6 * a6, 0x200);
    }

    if (val >= 0x8000) {
        val = 0x8000;
    }
    if (val <= 1) {
        val = 1;
    }
    out->f00 = val;
}
