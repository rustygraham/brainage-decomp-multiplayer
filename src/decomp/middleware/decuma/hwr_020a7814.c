typedef unsigned char u8;
typedef short s16;
typedef int s32;

typedef struct {
    s16 x;
    s16 y;
} Point16;

typedef struct {
    Point16 pts[37];
    u8 pad_94[2];
    u8 idx1;
    u8 idx2;
} HwrStroke;

#pragma opt_propagation off

s32 DecumaWord_CheckDotTouchRule(const HwrStroke *a, const Point16 *b) {
    u8 idx1 = a->idx1;
    if (idx1 < 4) {
        s32 dy = a->pts[idx1].y - b->y;
        s32 dx = a->pts[idx1].x - b->x;
        s32 h = a->pts[a->idx2].y - a->pts[idx1].y + 1;
        s32 hh = h * h;
        if ((dx * dx + dy * dy) * 64 <= hh) {
            return 2;
        }
    }
    return 0;
}
