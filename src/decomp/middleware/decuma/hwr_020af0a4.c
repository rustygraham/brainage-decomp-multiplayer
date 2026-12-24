typedef short s16;
extern double _s2d(int v);
extern double _dmul(double a, double b);

double DecumaWord_CalcTriangleArea(const s16 *xs, const s16 *ys, int i0, int i1, int i2, int *outErr) {
    int area2;
    int x0, x1, x2;
    *outErr = 1;
    if (xs == 0 || ys == 0) return 0.0;
    if (i0 < 0 || i1 < 0 || i2 < 0) return 0.0;
    if (i0 >= 32 || i1 >= 32 || i2 >= 32) return 0.0;
    *outErr = 0;
    x2 = xs[i2];
    x1 = xs[i1];
    x0 = xs[i0];
    area2 = ys[i0] * (x2 - x1) + ys[i1] * (x0 - x2);
    area2 += ys[i2] * (x1 - x0);
    if (area2 < 0) area2 = -area2;
    return _dmul(0.5, _s2d(area2));
}
