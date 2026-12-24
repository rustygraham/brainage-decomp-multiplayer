typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s16 x[32];
    s16 y[32];
} HwrStroke;

void DecumaWord_ResampleStrokeSubrange(HwrStroke *dst, const HwrStroke *src, int a2, int a3) {
    int i;
    int pos = a2 * 31;
    int step = a3 - a2;
    for (i = 0; i < 32; i++) {
        int idx = pos / 128;
        if (idx < 0) {
            dst->x[i] = src->x[0];
            dst->y[i] = src->y[0];
        } else if (idx < 31) {
            int lo = idx * 128;
            if (lo < pos) {
                int next = idx + 1;
                dst->x[i] = (src->x[next] * (pos - lo) + src->x[idx] * (next * 128 - pos)) / 128;
                dst->y[i] = (src->y[next] * (pos - lo) + src->y[idx] * (next * 128 - pos)) / 128;
            } else {
                dst->x[i] = src->x[idx];
                dst->y[i] = src->y[idx];
            }
        } else {
            dst->x[i] = src->x[31];
            dst->y[i] = src->y[31];
        }
        pos += step;
    }
}
