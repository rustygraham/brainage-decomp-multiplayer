typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s16 x;
    s16 y;
} StrokePt;

typedef struct {
    StrokePt pts[32];
    int sumX;
    int sumY;
    int weightSum;
    int f8c;
    int id;
    u8 minXIdx;
    u8 maxXIdx;
    u8 minYIdx;
    u8 maxYIdx;
} StrokeBuf;

typedef struct {
    StrokeBuf *strokes[6];
    u8 count;
} CacheEntry;

typedef struct {
    s16 xs[6][4];
    s16 ys[6][4];
    u8 pad60[0x10];
    s8 visited[6];
} BoxSet;

extern int DecumaWord_FixedAtan2(int x, int y);

int DecumaWord_SegmentsIntersect(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) {
    int c0 = (y1 - y0) * (x3 - x0) - (x1 - x0) * (y3 - y0);
    int c1 = (y1 - y0) * (x2 - x0) - (x1 - x0) * (y2 - y0);
    int c2, c3;
    if (c0 != 0 && c1 != 0 && (c0 > 0) == (c1 > 0)) {
        return 0;
    }
    c2 = (y3 - y2) * (x1 - x2) - (x3 - x2) * (y1 - y2);
    c3 = (y3 - y2) * (x0 - x2) - (x3 - x2) * (y0 - y2);
    if (c2 != 0 && c3 != 0 && (c2 > 0) == (c3 > 0)) {
        return 0;
    }
    if ((x0 < x2 && x0 < x3 && x1 < x2 && x1 < x3) ||
        (x0 > x2 && x0 > x3 && x1 > x2 && x1 > x3) ||
        (y0 < y2 && y0 < y3 && y1 < y2 && y1 < y3) ||
        (y0 > y2 && y0 > y3 && y1 > y2 && y1 > y3)) {
        return 0;
    }
    return 1;
}

int DecumaWord_CheckThreeStrokeCross(const CacheEntry *ce, const BoxSet *bs) {
    if (ce->count >= 3 &&
        bs->xs[2][1] < bs->xs[1][1] &&
        bs->xs[2][3] > bs->xs[0][3] &&
        bs->ys[2][0] > bs->ys[0][0] &&
        bs->ys[2][0] > bs->ys[1][0] &&
        bs->ys[2][2] < bs->ys[0][2] &&
        bs->ys[2][2] < bs->ys[1][2]) {
        if (bs->xs[1][3] + bs->xs[1][1] - bs->xs[0][3] - bs->xs[0][1] < (bs->xs[2][1] - bs->xs[2][3]) * 4) {
            return 3;
        }
    }
    return 0;
}

int DecumaWord_CheckVerticalPairAngle(const StrokeBuf *s0, const StrokeBuf *s1) {
    int ang = DecumaWord_FixedAtan2(s0->sumX - s1->sumX, s0->sumY - s1->sumY);
    if (ang < 0) ang = -ang;
    if (ang > 0x75 && ang < 0xc4) {
        return 2;
    }
    return 0;
}
