typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s16 x[32];
    s16 y[32];
    s16 dx[32];
    s16 dy[32];
    s32 sumX;
    s32 sumY;
    u32 sumSq;
    s32 count;
    u32 pad110[2];
    u8 minXIdx;
    u8 maxXIdx;
    u8 minYIdx;
    u8 maxYIdx;
} HwrStroke;

extern void DecumaWord_ComputeForwardDiff(const s16 *src, s16 *dst, int n);

void DecumaWord_ComputeStrokeDerivsAndStats(HwrStroke *st, int a1, const s16 *buf) {
    u32 i;
    int count = 0;
    int sumX = 0;
    int sumY = 0;
    u32 sumSq = 0;
    int minX = 0x7fff;
    int maxX = -0x8000;
    int minY = 0x7fff;
    int maxY = -0x8000;

    DecumaWord_ComputeForwardDiff(st->x, st->dx, 32);
    DecumaWord_ComputeForwardDiff(st->y, st->dy, 32);

    for (i = 0; i < 32; i++) {
        int d;
        if (buf != 0) {
            if (*buf == 0) {
                buf++;
                continue;
            }
            count += *buf;
            buf++;
        } else {
            count++;
        }
        d = st->dx[i];
        st->dx[i] *= a1;
        sumSq += d * st->dx[i];
        d = st->dy[i];
        st->dy[i] *= a1;
        sumSq += d * st->dy[i];
        sumX += st->x[i];
        sumY += st->y[i];
        sumSq = sumSq + st->x[i] * st->x[i] + st->y[i] * st->y[i];
        if (st->x[i] < minX) {
            minX = st->x[i];
            st->minXIdx = i;
        }
        if (st->x[i] > maxX) {
            maxX = st->x[i];
            st->maxXIdx = i;
        }
        if (st->y[i] < minY) {
            minY = st->y[i];
            st->minYIdx = i;
        }
        if (st->y[i] > maxY) {
            maxY = st->y[i];
            st->maxYIdx = i;
        }
    }
    st->sumX = sumX;
    if (sumSq == 0) {
        sumSq = 1;
    }
    st->sumY = sumY;
    st->sumSq = sumSq;
    st->count = count;
}
