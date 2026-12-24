typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad[0x84];
    s32 field_84;
} StrokeBuf;

typedef struct {
    const StrokeBuf *strokes[6];
    u8 count;
} CacheEntry;

typedef struct {
    s16 x[6][4];
    s16 y[6][4];
    s16 sx[4];
    s16 sy[4];
    s32 pad[2];
} BoxSet;

extern void DecumaWord_BuildBlockQuads(const CacheEntry *ce, int expand, BoxSet *bs);
extern void DecumaWord_BuildStrokeQuad(const StrokeBuf *sb, s16 *x, s16 *y, int mode);
extern int DecumaWord_CheckDotTouchRule(const StrokeBuf *s0, const StrokeBuf *s1);
extern int DecumaWord_CheckVerticalPairAngle(const StrokeBuf *s0, const StrokeBuf *s1);
extern int DecumaWord_StrCmpU16(const u16 *a, const u16 *b);
extern int DecumaWord_QuadsOverlapOrStack(const s16 *x0, const s16 *y0, const s16 *x1, const s16 *y1, int mode);
extern const u16 data_020d2b08[2];

int DecumaWord_DoesStrokeOverlapBlock(const CacheEntry *ce, const StrokeBuf *sb, const s8 *order, const u16 *str) {
    u16 pat[2];
    BoxSet bs;
    s32 i;

    pat[0] = data_020d2b08[0];
    pat[1] = data_020d2b08[1];

    DecumaWord_BuildBlockQuads(ce, 0, &bs);
    DecumaWord_BuildStrokeQuad(sb, bs.sx, bs.sy, 0);

    if (ce->count == 1) {
        if (DecumaWord_CheckDotTouchRule(ce->strokes[0], sb) != 0) {
            return 1;
        }
        if (DecumaWord_CheckVerticalPairAngle(ce->strokes[0], sb) != 0) {
            return 1;
        }
    } else if (ce->count == 2) {
        if (str != 0 && DecumaWord_StrCmpU16(str, pat) == 0) {
            s32 idx;
            s32 a = order[0];
            s32 b = order[1];
            if (ce->strokes[(a < 0 ? -a : a) - 1]->field_84 > ce->strokes[(b < 0 ? -b : b) - 1]->field_84) {
                idx = 0;
            } else {
                idx = 1;
            }
            return DecumaWord_QuadsOverlapOrStack(bs.x[idx], bs.y[idx], bs.sx, bs.sy, 1);
        }
    }

    for (i = 0; i < ce->count; i++) {
        if (DecumaWord_QuadsOverlapOrStack(bs.x[i], bs.y[i], bs.sx, bs.sy, 1) != 0) {
            return 1;
        }
    }

    return 0;
}
