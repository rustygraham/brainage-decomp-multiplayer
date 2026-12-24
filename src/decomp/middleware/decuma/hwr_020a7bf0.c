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

extern int DecumaWord_CheckDotTouchRule(const StrokeBuf *s0, const StrokeBuf *s1);
extern int DecumaWord_CheckVerticalPairAngle(const StrokeBuf *s0, const StrokeBuf *s1);
extern int DecumaWord_CheckThreeStrokeCross(const CacheEntry *ce, const BoxSet *bs);
extern int DecumaWord_SegmentsIntersect(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3);
extern void DecumaWord_BuildStrokeQuad(const StrokeBuf *s, s16 *outX, s16 *outY, int expand);

void DecumaWord_BuildBlockQuads(const CacheEntry *ce, int expand, BoxSet *bs);
int DecumaWord_QuadsOverlapOrStack(const s16 *x0, const s16 *y0, const s16 *x1, const s16 *y1, int mode);
int DecumaWord_CountConnectedStrokes(int cur, const CacheEntry *ce, int limit, BoxSet *bs);

int DecumaWord_HasDisconnectedStrokes(const CacheEntry *ce) {
    BoxSet bs;
    int limit, i;
    if (ce->count == 1) {
        return 0;
    }
    DecumaWord_BuildBlockQuads(ce, 1, &bs);
    limit = DecumaWord_CheckDotTouchRule(ce->strokes[0], ce->strokes[1]);
    if (limit == ce->count) {
        return 0;
    }
    limit = DecumaWord_CheckVerticalPairAngle(ce->strokes[0], ce->strokes[1]);
    if (limit == ce->count) {
        return 0;
    }
    limit = DecumaWord_CheckThreeStrokeCross(ce, &bs);
    if (limit == ce->count) {
        return 0;
    }
    for (i = 0; i < ce->count; i++) {
        bs.visited[i] = 0;
    }
    return (DecumaWord_CountConnectedStrokes(0, ce, limit, &bs) < ce->count) ? 1 : 0;
}

int DecumaWord_CountConnectedStrokes(int cur, const CacheEntry *ce, int limit, BoxSet *bs) {
    int i;
    int total = 1;
    bs->visited[cur] = 1;
    for (i = 0; i < ce->count; i++) {
        if (bs->visited[i] == 0 && cur < limit && i < limit) {
            total += DecumaWord_CountConnectedStrokes(i, ce, limit, bs);
        } else if (bs->visited[i] == 0 &&
                   DecumaWord_QuadsOverlapOrStack(bs->xs[cur], bs->ys[cur], bs->xs[i], bs->ys[i], (cur < i) ? 1 : 0) != 0) {
            total += DecumaWord_CountConnectedStrokes(i, ce, limit, bs);
        }
    }
    return total;
}

int DecumaWord_QuadsOverlapOrStack(const s16 *x0, const s16 *y0, const s16 *x1, const s16 *y1, int mode) {
    int i, j;
    int mid0, mid1;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            if (DecumaWord_SegmentsIntersect(x0[i], y0[i], x0[(i + 1) & 3], y0[(i + 1) & 3],
                              x1[j], y1[j], x1[(j + 1) & 3], y1[(j + 1) & 3]) != 0) {
                return 1;
            }
        }
    }
    mid0 = (x0[3] + x0[1]) / 2;
    mid1 = (x1[3] + x1[1]) / 2;
    if ((x0[3] < mid1 && mid1 < x0[1]) || (x1[3] < mid0 && mid0 < x1[1])) {
        return 1;
    }
    if ((x0[1] <= x1[1] && x1[3] <= x0[3]) || (x1[1] <= x0[1] && x0[3] <= x1[3])) {
        return 1;
    }
    switch (mode) {
    case 0:
        if (y1[0] * 4 - (y1[0] - y1[2]) > y0[2] * 4) {
            int d = mid0 - mid1;
            if (d < 0) d = -d;
            if (y1[2] - y0[2] > d * 2) {
                return 1;
            }
        }
        break;
    case 1:
        if (y0[0] * 4 - (y0[0] - y0[2]) > y1[2] * 4) {
            int d = mid0 - mid1;
            if (d < 0) d = -d;
            if (y0[2] - y1[2] > d * 2) {
                return 1;
            }
        }
        break;
    }
    return 0;
}

void DecumaWord_BuildBlockQuads(const CacheEntry *ce, int expand, BoxSet *bs) {
    int i;
    for (i = 0; i < ce->count; i++) {
        DecumaWord_BuildStrokeQuad(ce->strokes[i], bs->xs[i], bs->ys[i], expand);
    }
}
