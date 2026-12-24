typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

typedef struct {
    s32 x;
    s32 y;
} HwrPoint32;

typedef struct {
    u32 scale;
    s32 angle;
    HwrPoint32 dst;
    HwrPoint32 src;
} HwrTransform;

typedef struct {
    s16 x;
    s16 y;
} HwrPoint16;

extern s32 DecumaWord_FixedCos(s32 x);
extern s32 DecumaWord_FixedSin(s32 x);
extern int DecumaWord_HypotInt(int x, int y);

void DecumaWord_ResampleStrokeArcLen(const HwrPoint16 *src, s32 srcCount, HwrPoint16 *dst, s32 dstCount, s32 offX, s32 offY, s32 shift) {
    s32 i;
    s32 j;
    s32 idx;
    s32 target;
    s32 totalLen;
    s32 acc;
    s32 prevLen;
    s32 curLen;

    if (srcCount == 1) {
        s16 x = (s16)((src[0].x + offX) >> shift);
        s16 y = (s16)((src[0].y + offY) >> shift);
        for (i = 0; i < dstCount; i++) {
            dst[i].x = x;
            dst[i].y = y;
        }
    } else {
        curLen = 0;
        prevLen = 0;
        totalLen = 0;
        acc = 0;
        for (i = 0; i < srcCount - 1; i++) {
            totalLen += DecumaWord_HypotInt((src[i + 1].x - src[i].x) * 100, (src[i + 1].y - src[i].y) * 100);
        }

        idx = 0;
        for (j = 0; j < dstCount; j++, acc += totalLen) {
            s32 diff;
            target = acc / (dstCount - 1);
            while (curLen <= target && idx < srcCount - 1) {
                s32 seg = DecumaWord_HypotInt((src[idx].x - src[idx + 1].x) * 100, (src[idx].y - src[idx + 1].y) * 100);
                prevLen = curLen;
                curLen += seg;
                idx++;
            }
            diff = (prevLen - curLen) >> shift;
            if (diff < 0) {
                diff = -diff;
            }
            if (diff < 1) {
                dst[j].x = (s16)((src[idx - 1].x + offX) >> shift);
                dst[j].y = (s16)((src[idx - 1].y + offY) >> shift);
            } else {
                dst[j].x = (s16)((((src[idx - 1].x + offX) >> shift) * (curLen - target) + ((src[idx].x + offX) >> shift) * (target - prevLen) + (curLen - prevLen) / 2) / (curLen - prevLen));
                dst[j].y = (s16)((((src[idx - 1].y + offY) >> shift) * (curLen - target) + ((src[idx].y + offY) >> shift) * (target - prevLen) + (curLen - prevLen) / 2) / (curLen - prevLen));
            }
        }

        dst[dstCount - 1].x = (s16)((src[srcCount - 1].x + offX) >> shift);
        dst[dstCount - 1].y = (s16)((src[srcCount - 1].y + offY) >> shift);
    }
}

void DecumaWord_ScaleTransform(HwrTransform *t, s32 mul, s32 div) {
    s32 factor;
    t->scale = (t->scale * (u32)mul) / (u32)div;
    factor = mul / div;
    t->dst.x *= factor;
    t->dst.y *= factor;
}

void DecumaWord_ApplyTransform(HwrPoint32 *dst, const HwrPoint32 *src, const HwrTransform *t) {
    s32 angle = t->angle;
    float c = (float)t->scale * (float)DecumaWord_FixedCos(angle) / 512.0f;
    float s = (float)t->scale * (float)DecumaWord_FixedSin(angle) / 512.0f;
    s32 dx = src->x - t->src.x;
    s32 dy = src->y - t->src.y;
    dst->x = t->dst.x + (s32)(c * (float)dx + s * (float)dy) / 256;
    dst->y = t->dst.y + (s32)((0.0f - s) * (float)dx + c * (float)dy) / 256;
}

void DecumaWord_InvertTransform(HwrTransform *dst, const HwrTransform *src) {
    if (src->scale == 0) {
        dst->scale = 0x8000;
    } else {
        dst->scale = 0x40000U / src->scale;
        dst->scale = (dst->scale <= 1) ? 1 : dst->scale;
    }
    dst->angle = -src->angle;
    dst->src = src->dst;
    dst->dst = src->src;
}
