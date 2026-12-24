/* HLE NitroSDK FX (20.12 fixed-point), MTX, VEC, and MATH routines. */

#include <math.h>
#include <stdint.h>

typedef int32_t fx32;

typedef struct {
    fx32 x, y, z;
} VecFx32;

typedef struct {
    fx32 m[4]; /* _00, _01, _10, _11 */
} MtxFx22;

typedef struct {
    fx32 m[9]; /* row-major 3x3 */
} MtxFx33;

static inline fx32 fx_mul(fx32 a, fx32 b) {
    return (fx32)(((int64_t)a * (int64_t)b + 0x800LL) >> 12);
}

void FX_Init(void) {
}

fx32 FX_Div(fx32 numer, fx32 denom) {
    if (denom == 0) {
        return (numer >= 0) ? 0x7FFFFFFF : (int32_t)0x80000000;
    }
    return (fx32)(((int64_t)numer << 12) / (int64_t)denom);
}

int32_t FX_DivS32(int32_t numer, int32_t denom) {
    if (denom == 0) {
        return 0;
    }
    if (numer == INT32_MIN && denom == -1) {
        return INT32_MIN;
    }
    return numer / denom;
}

fx32 FX_Inv(fx32 denom) {
    if (denom == 0) {
        return 0x7FFFFFFF;
    }
    return (fx32)((1LL << 24) / (int64_t)denom);
}

int32_t MATH_CountPopulation(uint32_t x) {
    return __builtin_popcount(x);
}

void MTX_Identity22_(void *dst) {
    MtxFx22 *m = (MtxFx22 *)dst;
    if (!m) {
        return;
    }
    m->m[0] = 0x1000;
    m->m[1] = 0;
    m->m[2] = 0;
    m->m[3] = 0x1000;
}

void MTX_Rot22_(MtxFx22 *m, fx32 sinVal, fx32 cosVal) {
    if (!m) {
        return;
    }
    m->m[0] = cosVal;
    m->m[1] = sinVal;
    m->m[2] = -sinVal;
    m->m[3] = cosVal;
}

void MTX_Concat22(const MtxFx22 *a, const MtxFx22 *b, MtxFx22 *ab) {
    MtxFx22 tmp;
    if (!a || !b || !ab) {
        return;
    }
    tmp.m[0] = (fx32)((((int64_t)a->m[0] * b->m[0]) + ((int64_t)a->m[1] * b->m[2])) >> 12);
    tmp.m[1] = (fx32)((((int64_t)a->m[0] * b->m[1]) + ((int64_t)a->m[1] * b->m[3])) >> 12);
    tmp.m[2] = (fx32)((((int64_t)a->m[2] * b->m[0]) + ((int64_t)a->m[3] * b->m[2])) >> 12);
    tmp.m[3] = (fx32)((((int64_t)a->m[2] * b->m[1]) + ((int64_t)a->m[3] * b->m[3])) >> 12);
    *ab = tmp;
}

void MTX_Concat33(const MtxFx33 *a, const MtxFx33 *b, MtxFx33 *ab) {
    MtxFx33 tmp;
    int r, c;
    if (!a || !b || !ab) {
        return;
    }
    for (r = 0; r < 3; r++) {
        for (c = 0; c < 3; c++) {
            int64_t acc = (int64_t)a->m[r * 3 + 0] * b->m[0 * 3 + c]
                        + (int64_t)a->m[r * 3 + 1] * b->m[1 * 3 + c]
                        + (int64_t)a->m[r * 3 + 2] * b->m[2 * 3 + c];
            tmp.m[r * 3 + c] = (fx32)((acc + 0x800LL) >> 12);
        }
    }
    *ab = tmp;
}

void MTX_RotX33_(MtxFx33 *pDst, fx32 sinVal, fx32 cosVal) {
    if (!pDst) {
        return;
    }
    pDst->m[0] = 0x1000; pDst->m[1] = 0;       pDst->m[2] = 0;
    pDst->m[3] = 0;      pDst->m[4] = cosVal;  pDst->m[5] = sinVal;
    pDst->m[6] = 0;      pDst->m[7] = -sinVal; pDst->m[8] = cosVal;
}

void MTX_RotY33_(MtxFx33 *pDst, fx32 sinVal, fx32 cosVal) {
    if (!pDst) {
        return;
    }
    pDst->m[0] = cosVal; pDst->m[1] = 0;      pDst->m[2] = -sinVal;
    pDst->m[3] = 0;      pDst->m[4] = 0x1000; pDst->m[5] = 0;
    pDst->m[6] = sinVal; pDst->m[7] = 0;      pDst->m[8] = cosVal;
}

void MTX_RotZ33_(MtxFx33 *pDst, fx32 sinVal, fx32 cosVal) {
    if (!pDst) {
        return;
    }
    pDst->m[0] = cosVal;  pDst->m[1] = sinVal; pDst->m[2] = 0;
    pDst->m[3] = -sinVal; pDst->m[4] = cosVal; pDst->m[5] = 0;
    pDst->m[6] = 0;       pDst->m[7] = 0;      pDst->m[8] = 0x1000;
}

void VEC_Normalize(const VecFx32 *pSrc, VecFx32 *pDst) {
    double dx, dy, dz, len;
    if (!pSrc || !pDst) {
        return;
    }
    dx = (double)pSrc->x;
    dy = (double)pSrc->y;
    dz = (double)pSrc->z;
    len = sqrt(dx * dx + dy * dy + dz * dz);
    if (len <= 0.0) {
        pDst->x = 0;
        pDst->y = 0;
        pDst->z = 0;
        return;
    }
    pDst->x = (fx32)((dx * 4096.0) / len);
    pDst->y = (fx32)((dy * 4096.0) / len);
    pDst->z = (fx32)((dz * 4096.0) / len);
    (void)fx_mul;
}
