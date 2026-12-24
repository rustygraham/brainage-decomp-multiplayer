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

typedef struct {
    HwrStroke *strokes[6];
    int count;
    s16 f1c;
    u16 pad1e;
    int f20;
    int sumX;
    int sumY;
    int totalCount;
    float variance;
} HwrStrokeSet;

void DecumaWord_ComputeCoarseStrokeStats(HwrStrokeSet *ss) {
    int i;
    u32 j;
    int count = 0;
    u32 sumSq = 0;
    int sumX = 0;
    int sumY = 0;

    for (i = 0; i < ss->count; i++) {
        HwrStroke *st = ss->strokes[i];
        s16 *px = st->x;
        s16 *py = st->y;
        for (j = 0; j < 32; j++, px++, py++) {
            if (j == 0 || j == 4 || j == 8 || j == 13 || j == 18 || j == 23 || j == 27 || j == 31) {
                count++;
                sumSq += *px * *px + *py * *py;
                sumX += *px;
                sumY += *py;
            }
        }
    }
    ss->variance = (float)sumSq * (float)count - (float)(sumX * sumX) - (float)(sumY * sumY);
    ss->sumX = sumX;
    ss->sumY = sumY;
    ss->f20 = -1;
}
