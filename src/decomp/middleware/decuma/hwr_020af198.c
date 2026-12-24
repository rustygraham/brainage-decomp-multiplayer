typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

extern u32 DecumaWord_ISqrtU32(u32 x);
extern double DecumaWord_SignDouble(double x);
extern u32 _d2u(double x);

double DecumaWord_CalcSignedCurveArea(const s16 *xs, const s16 *ys, s32 start, s32 end, s32 signFlag, s32 *outErr) {
    double dProj;
    double sum = 0.0;
    double dx;
    double dy;
    double prevH;
    double prevProj;
    double sgn;
    double px;
    double py;
    double qx;
    double qy;
    double avgH;
    double halfH;
    double area;
    double len;
    double proj;
    s32 i;

    *outErr = 1;
    if (xs == 0 || ys == 0) {
        return 0.0;
    }
    if (start < 0 || end >= 32) {
        return 0.0;
    }

    dx = (double)(xs[end] - xs[start]);
    dy = (double)(ys[end] - ys[start]);
    if (0.0 == dx && 0.0 == dy) {
        return 0.0;
    }

    *outErr = 0;
    len = (double)DecumaWord_ISqrtU32(_d2u(dx * dx + dy * dy));
    prevProj = 0.0;
    prevH = 0.0;

    for (i = start + 1; i <= end; i++) {
        px = (double)(xs[i] - xs[start]);
        py = (double)(ys[i] - ys[start]);
        proj = (px * dx + py * dy) / len;

        if (proj < 0.0 || proj > len) {
            area = 0.0;
            proj = prevProj;
        } else {
            double oldH = prevH;
            qx = (dx * proj) / len;
            qy = (dy * proj) / len;
            prevH = (qx * (py - qy) - qy * (px - qx)) / proj;
            avgH = prevH + oldH;
            sgn = DecumaWord_SignDouble(avgH);
            dProj = proj - prevProj;
            dProj = (dProj >= 0.0) ? dProj : -dProj;
            avgH = (avgH >= 0.0) ? avgH : -avgH;
            halfH = avgH / 2.0;
            if (signFlag == 0) {
                sgn = -sgn;
            }
            area = dProj * (sgn * halfH);
        }

        sum += area;
        prevProj = proj;
    }

    return sum;
}
