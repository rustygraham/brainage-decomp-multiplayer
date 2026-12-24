typedef signed short s16;
typedef unsigned char u8;

typedef struct {
    s16 x;
    s16 y;
} Point16;

typedef struct {
    Point16 pts[37];
    u8 idx0;
    u8 idx1;
    u8 idx2;
    u8 idx3;
} HwrBox;

#ifdef __cplusplus
extern "C"
#endif
void DecumaWord_BuildStrokeQuad(const HwrBox *src, s16 *outX, s16 *outY, int adjust) {
    const Point16 *p;
    int dx;
    int dy;

    p = &src->pts[src->idx2];
    outX[0] = p->x;
    outY[0] = p->y;

    p = &src->pts[src->idx1];
    outX[1] = p->x;
    outY[1] = p->y;

    p = &src->pts[src->idx3];
    outX[2] = p->x;
    outY[2] = p->y;

    p = &src->pts[src->idx0];
    outX[3] = p->x;
    outY[3] = p->y;

    dx = outX[1] - outX[3];
    dy = outY[2] - outY[0];

    if (adjust != 0 && dy > dx * 4) {
        outX[0] = (s16)(outX[3] + dy / 4);
        outY[3] = outY[0];
        outX[2] = outX[3];
        outY[1] = outY[2];
        outX[1] = (s16)(outX[3] + dy / 4);
    }
}
