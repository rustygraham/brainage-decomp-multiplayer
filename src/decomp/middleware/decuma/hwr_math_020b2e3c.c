typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s8 v[64];
} Tbl64;

extern const s8 data_020c84fc[];
extern const s16 data_020c8520[];
extern const Tbl64 data_020d2b14;

extern int DecumaWord_HypotInitGuess(int a, int b);
extern int DecumaWord_BitLengthU32(u32 x);

int DecumaWord_RoundFloatToInt(float x) {
    if (x >= 0.0f) {
        x += 0.5f;
        return (int)x;
    }
    return (int)(x - 0.5f);
}

int DecumaWord_FixedAtan2(int x, int y) {
    int ax, ay, q, idx, ang;
    if (y == 0 && x == 0) {
        return 0;
    }
    ay = (y >= 0) ? y : -y;
    ax = (x >= 0) ? x : -x;
    if (ax >= ay) {
        q = (y << 6) / x;
        if (q < 0) q = -q;
        idx = q / 2;
        if (q == idx * 2) {
            ang = data_020c84fc[idx];
        } else {
            ang = (data_020c84fc[idx] + data_020c84fc[idx + 1] + 1) / 2;
        }
    } else {
        q = (x << 6) / y;
        if (q < 0) q = -q;
        idx = q / 2;
        if (q == idx * 2) {
            ang = 157 - data_020c84fc[idx];
        } else {
            ang = 157 - (data_020c84fc[idx] + data_020c84fc[idx + 1] + 1) / 2;
        }
    }
    if (y < 0 && x > 0) {
        return ang;
    }
    if (y < 0 && x <= 0) {
        return 314 - ang;
    }
    if (y >= 0 && x < 0) {
        return ang - 314;
    }
    return -ang;
}

int DecumaWord_ApproxHypotInt(int x, int y) {
    if (x < 0) x = -x;
    if (y < 0) y = -y;
    if (x == 0) return y;
    if (y == 0) return x;
    if (x > y) {
        return x + (y * y + x) / (x * 2);
    } else {
        return y + (x * x + y) / (y * 2);
    }
}

int DecumaWord_WrapSignedMod(int a, int m) {
    int half = m >> 1;
    int r;
    if (m == 0) {
        return 0;
    }
    r = a % m;
    if (r > half) {
        return r - m;
    }
    if (r <= -half) {
        r += m;
    }
    return r;
}

int DecumaWord_ArrayArgMinS16(const s16 *arr, int n) {
    s16 mn = *arr++;
    int idx = 0;
    int i;
    for (i = 1; i < n; i++, arr++) {
        if (*arr < mn) {
            mn = *arr;
            idx = i;
        }
    }
    return idx;
}

int DecumaWord_ArrayArgMaxS16(const s16 *arr, int n) {
    s16 mx = *arr++;
    int idx = 0;
    int i;
    for (i = 1; i < n; i++, arr++) {
        if (*arr > mx) {
            mx = *arr;
            idx = i;
        }
    }
    return idx;
}

s16 DecumaWord_ArrayMinS16(const s16 *arr, int n) {
    s16 mn = *arr++;
    int i;
    for (i = 1; i < n; i++, arr++) {
        if (*arr < mn) {
            mn = *arr;
        }
    }
    return mn;
}

s16 DecumaWord_ArrayMaxS16(const s16 *arr, int n) {
    s16 mx = *arr++;
    int i;
    for (i = 1; i < n; i++, arr++) {
        if (*arr > mx) {
            mx = *arr;
        }
    }
    return mx;
}

u32 DecumaWord_CalcScaledSqrtRatio(float a, float b, int scale) {
    int i;
    if (0.0 == b) return 0xffffffffu;
    a = a / b;
    b = (1.0f + a) / 2.0f;
    for (i = 0; i < 4; i++) {
        b = (b + a / b) / 2.0f;
    }
    return (u32)(b * (float)scale);
}

s16 DecumaWord_ApproxSqrtOneMinusX(float x, s16 scale) {
    int i;
    int idx = (int)(25.0f * x + 0.5f);
    int r;
    if (x <= 0.0) return scale;
    if (x >= 1.0) return 0;
    r = data_020c8520[idx];
    if (r != 0) {
        idx = scale * (int)((float)scale * (1.0f - x));
        for (i = 0; i < 2; i++) {
            r = (r + idx / r + 1) / 2;
        }
    }
    return (s16)r;
}

void DecumaWord_ComputeForwardDiff(const s16 *src, s16 *dst, int n) {
    int i;
    for (i = 0; i < n - 1; i++) {
        *dst = -(*src);
        src++;
        *dst += *src;
        dst++;
    }
    *dst = *(dst - 1);
}
