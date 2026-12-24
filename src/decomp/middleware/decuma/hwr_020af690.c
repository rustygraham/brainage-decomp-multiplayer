typedef short s16;

extern s16 DecumaWord_SignInt(int x);
extern int DecumaWord_HasSameSign(int a, int b);
extern int DecumaWord_IsUniformSign(const s16 *arr, int n);
extern int DecumaWord_IsOutsideRect(int x, int y, int x0, int x1, int y0, int y1);

int DecumaWord_TraceMonotonicSegment(int idx, const s16 *xs, const s16 *ys, const s16 *d1, const s16 *d2,
                  int x0, int x1, int y0, int y1, int flag, int dir) {
    int valid = 1;
    if (xs == 0 || ys == 0 || d1 == 0 || d2 == 0) {
        valid = 0;
    }
    if (idx < 0) {
        return 0;
    }
    while (valid != 0) {
        int inBox;
        int ok;
        if (idx >= 31) {
            break;
        }
        inBox = (DecumaWord_IsOutsideRect(xs[idx], ys[idx], x0, x1, y0, y1) == 0);
        if (!inBox) {
            break;
        }
        ok = (dir * d1[idx] >= 0);
        if (!ok && flag != 0) {
            int cond2, cond1;
            if (idx <= 0 || idx >= 30) {
                break;
            }
            ok = 0;
            cond2 = 0;
            cond1 = 0;
            if (DecumaWord_HasSameSign(d1[idx - 1], d1[idx + 1]) != 0) {
                if (DecumaWord_HasSameSign(d1[idx - 1], d1[idx]) == 0) {
                    cond1 = 1;
                }
            }
            if (cond1 != 0) {
                if (DecumaWord_IsUniformSign(&d2[idx - 1], 3) != 0) {
                    cond2 = 1;
                }
            }
            if (cond2 != 0) {
                if (DecumaWord_SignInt(d1[idx - 1]) != 0) {
                    ok = 1;
                }
            }
            if (idx < 29) {
                int cond3 = 0;
                if (DecumaWord_HasSameSign(d1[idx - 1], d1[idx + 2]) != 0 &&
                    DecumaWord_HasSameSign(d1[idx - 1], d1[idx]) == 0 &&
                    DecumaWord_IsUniformSign(&d2[idx - 1], 4) != 0 &&
                    DecumaWord_SignInt(d1[idx - 1]) != 0) {
                    cond3 = 1;
                }
                ok |= cond3;
            }
        }
        if (!ok) {
            break;
        }
        idx++;
    }
    if (idx >= 31) {
        idx = 31;
    }
    return idx;
}
