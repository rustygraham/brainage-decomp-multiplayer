typedef short s16;
typedef unsigned int u32;

extern u32 DecumaWord_ISqrtU32(u32 v);

int DecumaWord_IsSharpCorner(const s16 *xs, const s16 *ys, int idx, u32 thr) {
    u32 d0, d1, dd;
    u32 mul1 = 0x1000;
    u32 limit = 0x40000;
    u32 mul2 = 0x40;
    int x0, x1, y0, y1;

    if (xs == 0 || ys == 0) return 0;
    if (idx < 0 || idx >= 32) return 0;
    if (idx == 0 || idx == 31) return 0;
    x0 = xs[idx - 1];
    x1 = xs[idx];
    y0 = ys[idx - 1];
    y1 = ys[idx];
    d0 = x0 * x0 + y0 * y0;
    d1 = x1 * x1 + y1 * y1;
    dd = (x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0);
    while (d0 > limit || d1 > limit || dd > limit) {
        mul2 >>= 1;
        mul1 >>= 2;
        limit <<= 2;
        if (mul2 == 0) return 0;
    }
    d0 = DecumaWord_ISqrtU32(mul1 * d0);
    d1 = d0 + DecumaWord_ISqrtU32(mul1 * d1);
    dd = DecumaWord_ISqrtU32(mul1 * dd);
    if (d1 == 0) return 0;
    return ((mul2 * dd) / d1 > thr) ? 1 : 0;
}
