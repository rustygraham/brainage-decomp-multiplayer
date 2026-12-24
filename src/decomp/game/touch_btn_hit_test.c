#include "game/ui_framework.h"
#include "sdk/nitro.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;
typedef signed long long s64;

typedef struct {
    u16 x;
    u16 y;
} Touch_020da4e4;

extern Touch_020da4e4 g_TouchState;

static inline s32 fx_mul(s32 a, s32 b) {
    return (s32)(((s64)a * b + 0x800) >> 12);
}

s32 TouchBtnMgr_HitTest(TouchBtnMgr *ctx, TouchBtn *rect) {
    s32 tx = g_TouchState.x;
    s32 ty = g_TouchState.y;
    s32 x = rect->x;
    s32 y = rect->y;
    s32 w = rect->w;
    s32 h = rect->h;

    switch (rect->shape) {
    case 0:
        if (x <= tx && tx < x + w && y <= ty && ty < y + h) {
            ctx->hitRelX = tx - x;
            ctx->hitRelY = ty - y;
            return 1;
        }
        break;
    case 1:
        if (x - w <= tx && tx < x + w && y - h <= ty && ty < y + h) {
            ctx->hitRelX = tx - x;
            ctx->hitRelY = ty - y;
            return 1;
        }
        break;
    case 2: {
        s32 dx;
        s32 dy;
        s32 rx;
        s32 ry;
        rx = w << 12;
        dx = (s32)((u32)tx << 12) - (x << 12);
        ry = h << 12;
        dy = (s32)((u32)ty << 12) - (y << 12);
        if (FX_Div(fx_mul(dx, dx), fx_mul(rx, rx)) + FX_Div(fx_mul(dy, dy), fx_mul(ry, ry)) <= 0x1000) {
            ctx->hitRelX = dx / 0x1000;
            ctx->hitRelY = dy / 0x1000;
            return 1;
        }
        break;
    }
    }
    return 0;
}
