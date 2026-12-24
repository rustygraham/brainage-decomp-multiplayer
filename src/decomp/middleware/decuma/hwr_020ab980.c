typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

typedef struct HwrStroke HwrStroke;

typedef struct {
    u8 pad0[0x10];
    u8 field_10;
    u8 pad1[0x2f];
    s8 field_40;
    s8 field_41;
    s8 field_42[6];
} HwrIter;

extern int DecumaWord_FindStrokeInPerm(const s8 *arr, int target);
extern u16 DecumaWord_IterGetAnglePeriod(HwrIter *it);
extern void DecumaWord_ResampleStrokeSubrange(HwrStroke *dst, const HwrStroke *src, int a2, int a3);
extern int DecumaWord_FitStrokeTrimStep(HwrStroke **arg5, HwrIter *it, int arg1, int idx, float *out1, float *out2, s8 *field42, int arg7, int arg8, int arg9);
extern int DecumaWord_RoundFloatToInt(float x);
extern void DecumaWord_WeightStrokeSet(HwrStroke **ss, s32 a1, s32 a2);
extern int _flt(float a, float b);
extern int _fgt(float a, float b);

int DecumaWord_OptimizeStrokeTrim(HwrIter *it, int arg1, int arg2, int arg3, const HwrStroke **arg4, HwrStroke **arg5, int arg6, int arg7, int arg8, int arg9, u32 arg10) {
    int v1;
    int v2;
    int flag;
    int idx;
    float scale;
    int i;
    int maxVal;

    maxVal = (int)arg10;
    v1 = (it->field_40 * 128 + 15) / 31;
    v2 = (it->field_41 * 128 + 15) / 31;
    idx = DecumaWord_FindStrokeInPerm(it->field_42, arg3);

    if (idx < 6) {
        flag = (it->field_42[idx] <= 0) ? 1 : 0;
    } else {
        flag = 0;
    }

    if (it->field_10 == 0 || arg6 == 0 || DecumaWord_IterGetAnglePeriod(it) == 0) {
        float f8;
        float f7;
        float f6 = (float)it->field_40;
        scale = 1.0f - (float)(it->field_41 + it->field_40) / 31.0f;

        for (i = 0; i < 2; i++) {
            float out1, out2;

            if (flag != 0) {
                DecumaWord_ResampleStrokeSubrange(arg5[arg3], arg4[arg3], v2, 128 - v1);
            } else {
                DecumaWord_ResampleStrokeSubrange(arg5[arg3], arg4[arg3], v1, 128 - v2);
            }

            DecumaWord_FitStrokeTrimStep(arg5, it, arg1, idx, &out1, &out2, it->field_42, arg7, arg8, arg9);

            f6 = f6 + scale * out2;
            scale = scale * out1;
            f8 = (31.0f - 31.0f * scale) - f6;

            if (arg7 != 0) {
                if (_flt(f6, -4.0f)) {
                    f7 = -4.0f;
                } else if (_fgt(f6, 16.0f)) {
                    f7 = 16.0f;
                } else {
                    f7 = f6;
                }
                if (_flt(f8, -4.0f)) {
                    f8 = -4.0f;
                } else if (_fgt(f8, 16.0f)) {
                    f8 = 16.0f;
                }
            } else {
                if (_flt(f6, -4.0f)) {
                    f7 = -4.0f;
                } else if (_fgt(f6, 16.0f)) {
                    f7 = 16.0f;
                } else {
                    f7 = f6;
                }
                if (_flt(f8, -4.0f)) {
                    f8 = -4.0f;
                } else if (_fgt(f8, 16.0f)) {
                    f8 = 16.0f;
                }
            }

            v1 = (int)(15.0f + 128.0f * f7) / 31;
            v2 = (int)(15.0f + 128.0f * f8) / 31;
        }

        it->field_40 = (s8)DecumaWord_RoundFloatToInt(f7);
        it->field_41 = (s8)DecumaWord_RoundFloatToInt(f8);
        it->field_40 = (s8)(it->field_40 >= maxVal ? maxVal : it->field_40);
        it->field_41 = (s8)(it->field_41 >= maxVal ? maxVal : it->field_41);
    }

    if (flag != 0) {
        int limit = (maxVal * 128) / 32;
        if (v1 >= limit) {
            v1 = limit;
        }
        if (v2 >= limit) {
            v2 = limit;
        }
        DecumaWord_ResampleStrokeSubrange(arg5[arg3], arg4[arg3], v2, 128 - v1);
    } else {
        int limit = (maxVal * 128) / 32;
        if (v2 >= limit) {
            v2 = limit;
        }
        if (v1 >= limit) {
            v1 = limit;
        }
        DecumaWord_ResampleStrokeSubrange(arg5[arg3], arg4[arg3], v1, 128 - v2);
    }

    if (arg7 == 0) {
        DecumaWord_WeightStrokeSet(arg5, arg1, arg2);
    }

    return 1;
}
