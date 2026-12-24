#include "game/engine.h"
#include "sdk/hw_regs.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

#ifdef __cplusplus
extern "C" {
#endif

extern u8 g_HBlankFadeBufIdx;
extern const s16 FX_SinCosTable_[];
extern u8 g_HBlankMainBrightTable[2][192];
extern u8 g_HBlankSubBrightTable[2][192];
extern u8 g_HBlankFadeEnabled;

extern s32 Math_Remap(s32 cur, s32 a1, s32 total, s32 a3, s32 range);
extern void GXx_SetMasterBrightness_(void *reg, s32 val);

void Fade_Update(void) {
    s32 cur = g_FadeTimer;
    s32 total = g_FadeDuration;
    s32 screen = g_FadeScreenMask;
    s32 mode = g_FadeMode;

    switch (mode) {
    case 1: {
        s32 val;
        s32 target;
        if (g_FadeDirection != 0) {
            val = Math_Remap(cur, 0, total, 0, 16) - 16;
        } else {
            val = -Math_Remap(cur, 0, total, 0, 16);
        }
        target = (g_FadeDirection != 0) ? 0 : -16;
        if (screen & 1) {
            GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT, val);
        }
        if (screen & 2) {
            GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT_SUB, val);
        }
        if (val == target) {
            g_FadeNextMode = g_FadeMode;
            g_FadeMode = 0;
        }
        break;
    }
    case 2: {
        s32 val;
        s32 target;
        if (g_FadeDirection != 0) {
            val = Math_Remap(cur, 0, total, 0, -16) + 16;
            target = 0;
        } else {
            val = Math_Remap(cur, 0, total, 0, 16);
            target = 16;
        }
        if (screen & 1) {
            GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT, val);
        }
        if (screen & 2) {
            GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT_SUB, val);
        }
        if (val == target) {
            g_FadeNextMode = g_FadeMode;
            g_FadeMode = 0;
        }
        break;
    }
    case 3:
    case 4: {
        s32 angle = (cur << 14) / total;
        s16 sin_val = FX_SinCosTable_[(angle >> 4) * 2];
        s32 buf_idx = g_HBlankFadeBufIdx ^ 1;
        s32 y0;
        s32 y1;
        s32 span;
        s32 i;
        s32 j;

        if (mode == 3) {
            if (g_FadeDirection != 0) {
                s32 off = (sin_val * 0x200) / 0x1000;
                y0 = 0x200 - off;
                y1 = 0x180 - off;
            } else {
                s32 off = (sin_val * 0x200) / 0x1000;
                y0 = 0x180 - off;
                y1 = 0x200 - off;
            }
        } else {
            if (g_FadeDirection != 0) {
                y1 = (sin_val * 0x200) / 0x1000;
                y0 = y1 - 0x80;
            } else {
                y0 = (sin_val * 0x200) / 0x1000;
                y1 = y0 - 0x80;
            }
        }

        u8 *p_sub;
        u8 *p_main;
        p_main = g_HBlankMainBrightTable[buf_idx];
        p_sub = g_HBlankSubBrightTable[buf_idx];
        {
            u8 *pm = p_main;
            u8 *ps = p_sub;
            for (j = 0; j < 192; j++, pm++, ps++) {
                *pm = 0;
                *ps = 0;
            }
        }

        if (y0 < y1) {
            span = y1 - y0;
            if (g_FadeScreenMask & 1) {
                for (i = 0; i < 192; i++, p_main++) {
                    if (i < y0) {
                        *p_main = 0;
                    } else if (i >= y1) {
                        *p_main = 16;
                    } else {
                        *p_main = (u8)(((i - y0) * 16) / span);
                    }
                }
            }
            if (g_FadeScreenMask & 2) {
                for (i = 0; i < 192; i++, p_sub++) {
                    if (i < y0 - 192) {
                        *p_sub = 0;
                    } else {
                        if (i < y1 - 192) {
                            *p_sub = (u8)(((i - (y0 - 192)) * 16) / span);
                        } else {
                            *p_sub = 16;
                        }
                    }
                }
            }
        } else {
            span = y0 - y1;
            if (g_FadeScreenMask & 1) {
                for (i = 0; i < 192; i++, p_main++) {
                    if (i < y1) {
                        *p_main = 16;
                    } else if (i >= y0) {
                        *p_main = 0;
                    } else {
                        *p_main = (u8)(16 - ((i - y1) * 16) / span);
                    }
                }
            }
            if (g_FadeScreenMask & 2) {
                for (i = 0; i < 192; i++, p_sub++) {
                    if (i < y1 - 192) {
                        *p_sub = 16;
                    } else if (i >= y0 - 192) {
                        *p_sub = 0;
                    } else {
                        *p_sub = (u8)(16 - ((i - (y1 - 192)) * 16) / span);
                    }
                }
            }
        }

        g_HBlankFadeEnabled = 1;
        g_HBlankFadeBufIdx = (g_HBlankFadeBufIdx ^ 1) != 0;
        if (g_FadeTimer == g_FadeDuration) {
            s32 flag = g_FadeDirection;
            g_FadeNextMode = g_FadeMode;
            g_FadeMode = 0;
            g_HBlankFadeEnabled = 0;
            if (flag != 0) {
                if (g_FadeScreenMask & 1) {
                    GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT, 0);
                }
                if (g_FadeScreenMask & 2) {
                    GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT_SUB, 0);
                }
            } else {
                if (g_FadeScreenMask & 1) {
                    GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT, 16);
                }
                if (g_FadeScreenMask & 2) {
                    GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT_SUB, 16);
                }
            }
        }
        break;
    }
    default:
        break;
    }

    g_FadeTimer++;
}

#ifdef __cplusplus
}
#endif
