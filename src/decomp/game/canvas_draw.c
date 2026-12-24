#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/ui_framework.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

extern u8 g_TouchTriggered;

void Canvas_DrawBrushDot(CanvasState *c, s32 x, s32 y);

void *Canvas_GetPixelBuffer(void *context) {
    u8 *bytes = (u8 *)context;
    DC_FlushRange(bytes + 0xa0, 0x8000);
    return bytes + 0xa0;
}

void Canvas_SetDrawSfxEnabled(void *context, s32 setting) {
    CanvasState *state = (CanvasState *)context;
    state->sfxEnabled = setting;
    if (setting == 0 && state->sfxPlaying != 0) {
        NNS_SndPlayerStopSeqBySeqArcIdx(0, 13, 0);
        state->sfxPlaying = 0;
    }
}

s32 Canvas_DrawLine(CanvasState *self, s32 x1, s32 y1, s32 x2, s32 y2) {
    s32 in_bounds = 0;
    s32 i;
    s32 dx, dy;
    s32 start, end, base;

    for (i = 0; i < self->rectCount; i++) {
        if (self->rectX[i] <= x1 && x1 < self->rectX[i] + self->rectW[i] &&
            self->rectY[i] <= y1 && y1 < self->rectY[i] + self->rectH[i] &&
            self->rectX[i] <= x2 && x2 < self->rectX[i] + self->rectW[i] &&
            self->rectY[i] <= y2 && y2 < self->rectY[i] + self->rectH[i]) {
            in_bounds = 1;
        }
    }

    if (in_bounds != 0) {
        dx = (x1 >= x2) ? (x1 - x2) : (x2 - x1);
        dy = (y1 >= y2) ? (y1 - y2) : (y2 - y1);

        if (dx == 0 && dy == 0) {
            Canvas_DrawBrushDot(self, x1, y1);
        } else if (dx > dy) {
            if (x1 >= x2) {
                start = x2;
                end = x1;
                base = y2;
            } else {
                start = x1;
                end = x2;
                base = y1;
            }
            for (i = start; i <= end; i++) {
                Canvas_DrawBrushDot(self, i, base + ((i - start) * (y2 - y1)) / (x2 - x1));
            }
        } else {
            if (y1 >= y2) {
                start = y2;
                end = y1;
                base = x2;
            } else {
                start = y1;
                end = y2;
                base = x1;
            }
            for (i = start; i <= end; i++) {
                Canvas_DrawBrushDot(self, base + ((i - start) * (x2 - x1)) / (y2 - y1), i);
            }
        }
    }

    return in_bounds;
}

void Canvas_DrawBrushDot(CanvasState *c, s32 x, s32 y) {
    s32 py, px;

    for (py = 0; py < c->brushSize; py++) {
        s32 yy = y + py;
        s32 ty = (yy >> 3) << 5;
        s32 ly = (yy & 7) << 2;
        for (px = 0; px < c->brushSize; px++) {
            s32 xx = x + px;
            s32 off = ly + ((ty + (xx >> 3)) << 5);
            u32 *p = (u32 *)(c->pixelBuf + off - (off & 3));
            s32 shift = (xx & 7) << 2;
            *p = (*p & ~(0xfu << shift)) | ((u32)(*(u8 *)&c->color) << shift);
        }
    }
}

s32 Canvas_AddTouchButton(void *context, s32 x, s32 y, s32 width, s32 height) {
    CanvasState *state = (CanvasState *)context;
    s32 result = -1;
    if (state->btnCount < 12) {
        state->btnX[state->btnCount] = x;
        state->btnY[state->btnCount] = y;
        state->btnW[state->btnCount] = width;
        state->btnH[state->btnCount] = height;
        result = state->btnCount++;
    }
    return result;
}

#pragma opt_strength_reduction off
void Canvas_UpdateTouchButtons(CanvasState *self) {
    int tx = g_TouchState.x;
    int ty = g_TouchState.y;
    int i, j;

    if (g_TouchState.touch != 0) {
        for (i = 0; i < self->rectCount; i++) {
            if (tx >= self->rectX[i] && ty >= self->rectY[i] &&
                tx < self->rectX[i] + self->rectW[i] &&
                ty < self->rectY[i] + self->rectH[i]) {
                for (j = 0; j < self->btnCount; j++) {
                    self->btnTimer[j] = 1;
                }
            }
        }
    } else {
        for (i = 0; i < self->btnCount; i++) {
            self->btnTimer[i] = 0;
        }
    }

    {
    int k;
    for (k = 0; k < self->btnCount; k++) {
        u8 *pTrig = &((CanvasState *)((u8 *)self + k))->btnTrig[0];
        int m;
        self->btnTrig[k] = 0;

        {
        s32 btnX = self->btnX[k];
        if (tx >= btnX && ty >= self->btnY[k] &&
            tx < btnX + self->btnW[k] &&
            ty < self->btnY[k] + self->btnH[k]) {
            m = 0;
            if (self->rectCount > 0) {
                s32 *pBtnY = &((CanvasState *)((s32 *)self + k))->btnY[0];
                s32 *pBtnW = &((CanvasState *)((s32 *)self + k))->btnW[0];
                s32 *pBtnH = &((CanvasState *)((s32 *)self + k))->btnH[0];
                do {
                    if (btnX == self->rectX[m] &&
                        *pBtnY == self->rectY[m] &&
                        *pBtnW == self->rectW[m] &&
                        *pBtnH == self->rectH[m]) {
                        break;
                    }
                    m++;
                } while (m < self->rectCount);
            }
            if (m < self->rectCount) {
                continue;
            }

            if (g_TouchTriggered != 0) {
                *pTrig = 1;
                self->btnHeld[(u32)k] = 1;
            } else if (g_TouchState.touch != 0) {
                s32 *pTimer = &((CanvasState *)((s32 *)self + k))->btnTimer[0];
                if (self->btnTimer[k] > 0) {
                    *pTimer = self->btnTimer[k] + 1;
                }
                if (*pTimer >= 60) {
                    *pTrig = 1;
                    self->btnHeld[(u32)k] = 1;
                    *pTimer = 0;
                } else {
                    *pTrig = 0;
                }
            } else {
                *pTrig = 0;
                self->btnHeld[k] = (g_TouchState.touch != 0 && self->btnHeld[k] != 0) ? 1 : 0;
                self->btnTimer[k] = 0;
            }
        } else {
            if (g_TouchState.touch == 0 || self->btnHeld[k] != 0) {
                self->btnTimer[k] = 0;
            } else {
                s32 *pTimer = &((CanvasState *)((s32 *)self + k))->btnTimer[0];
                if (self->btnTimer[k] > 1) {
                    *pTimer = 1;
                }
            }
            self->btnHeld[k] = 0;
        }
        }
    }
    }
}
