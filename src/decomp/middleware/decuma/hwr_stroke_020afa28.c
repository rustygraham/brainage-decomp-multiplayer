typedef short s16;
typedef int s32;

typedef struct {
    s16 x[32];
    s16 y[32];
    s16 dx[32];
    s16 dy[32];
} HwrStroke;

static inline s16 neg_clamp(s16 v) {
    s32 t = v;
    if (t <= -0x7fff) {
        t = -0x7fff;
    }
    return (s16)-t;
}

void DecumaWord_CopyStrokeFlipY(const HwrStroke *s, s16 *out_x, s16 *out_y, s16 *out_dx, s16 *out_dy, s32 n) {
    s32 i;
    if (s == 0 || out_x == 0 || out_y == 0 || out_dx == 0 || out_dy == 0) {
        return;
    }
#ifndef AVOID_UB
    if (s->x == 0 || s->y == 0 || s->dx == 0 || s->dy == 0) {
        return;
    }
#endif
    for (i = 0; i < n; i++) {
        out_x[i] = s->x[i];
        out_y[i] = neg_clamp(s->y[i]);
        out_dx[i] = s->dx[i];
        out_dy[i] = neg_clamp(s->dy[i]);
    }
}

void DecumaWord_CopyStrokeReversedFlipY(const HwrStroke *s, s16 *out_x, s16 *out_y, s16 *out_dx, s16 *out_dy, s32 n) {
    s32 i;
    if (s == 0 || out_x == 0 || out_y == 0 || out_dx == 0 || out_dy == 0) {
        return;
    }
#ifndef AVOID_UB
    if (s->x == 0 || s->y == 0 || s->dx == 0 || s->dy == 0) {
        return;
    }
#endif
    out_x[n - 1] = s->x[0];
    out_y[n - 1] = neg_clamp(s->y[0]);
    out_dx[n - 1] = neg_clamp(s->dx[0]);
    out_dy[n - 1] = s->dy[0];
    for (i = 1; i < n; i++) {
        s32 dst = n - 1 - i;
        out_x[dst] = s->x[i];
        out_y[dst] = neg_clamp(s->y[i]);
        out_dx[dst] = neg_clamp(s->dx[i - 1]);
        out_dy[dst] = s->dy[i - 1];
    }
}
