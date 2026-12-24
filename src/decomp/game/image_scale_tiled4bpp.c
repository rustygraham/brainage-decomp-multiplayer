typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;
typedef long long s64;

static inline s32 fx_mul(s32 a, s32 b) {
    return (s32)(((s64)a * b + 0x800) >> 12);
}

void Image_ScaleTiled4bpp(u8 *src, s32 sw, s32 sh, u8 *dst, s32 dw, s32 dh) {
    s32 dw_v = *(volatile s32 *)&dw;
    s32 dh_v = *(volatile s32 *)&dh;
    s32 dw_fx = dw_v << 12;
    s32 dh_fx = dh_v << 12;
    s32 stepX = dw_fx / sw;
    s32 stepY = dh_fx / sh;
    s32 invStepX = (sw << 12) / dw_v;
    s32 invStepY = (sh << 12) / dh_v;
    s32 dy_fx;
    s32 sy_start;
    s32 sy;
    s32 sx_start;
    s32 dx_fx;
    s32 sx;
    s32 acc;
    s32 srcY;
    s32 wy;
    s32 srcX;
    s32 srcOff;
    s32 wx;
    u32 dstX;
    s32 dstY;
    s32 dstOff;
    u8 px;
    u8 val;

    for (dy_fx = 0, sy_start = 0; dy_fx < dh_fx; dy_fx += 0x1000) {
        for (dx_fx = 0, sx_start = 0; dx_fx < dw_fx; dx_fx += 0x1000) {
            dstX = dx_fx >> 12;
            acc = 0;

            for (sy = sy_start; sy < dy_fx + 0x1000; sy += stepY) {
                srcY = (fx_mul(sy, invStepY) + 0x800) >> 12;

                if (sy < dy_fx) {
                    wy = (sy + stepY) - dy_fx;
                } else if (sy + stepY <= dy_fx + 0x1000) {
                    wy = stepY;
                } else {
                    wy = (dy_fx + 0x1000) - sy;
                }

                for (sx = sx_start; sx < dx_fx + 0x1000; sx += stepX) {
                    srcX = (fx_mul(sx, invStepX) + 0x800) >> 12;
                    srcOff = ((srcX & 6) >> 1) | ((srcX & 0xf8) << 2) | ((srcY & 7) << 2) | ((srcY & 0xf8) << 7);
                    px = src[srcOff];
                    if (srcX & 1) {
                        px &= 0xf0;
                    } else {
                        px &= 0x0f;
                    }

                    if (px != 0) {
                        if (sx < dx_fx) {
                            wx = (sx + stepX) - dx_fx;
                        } else if (sx + stepX <= dx_fx + 0x1000) {
                            wx = stepX;
                        } else {
                            wx = (dx_fx + 0x1000) - sx;
                        }
                        acc += fx_mul(wx, wy);
                    }
                }
            }

            if (sx > dx_fx + 0x1000) {
                sx_start = sx - stepX;
            } else {
                sx_start = sx;
            }

            dstY = dy_fx >> 12;
            dstOff = (((s32)(dstX & 6)) >> 1) | ((dstX & 0xf8) << 2) | ((dstY & 7) << 2) | ((dstY & 0xf8) << 7);

            if (acc == 0) {
                if (dstX & 1) {
                    dst[dstOff] &= 0x0f;
                } else {
                    dst[dstOff] &= 0xf0;
                }
            } else {
                val = (u8)(acc >> 8);
                if (val > 0xf) {
                    val = 0xf;
                }
                if (dstX & 1) {
                    dst[dstOff] |= (val << 4);
                } else {
                    dst[dstOff] |= val;
                }
            }
        }

        if (sy > dy_fx + 0x1000) {
            sy_start = sy - stepY;
        } else {
            sy_start = sy;
        }
    }
}
