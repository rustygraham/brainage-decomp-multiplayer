#include "sdk/nitro.h"
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed long s32;
typedef unsigned long u32;

typedef struct {
    u8 pad00[8];
    s8 v0;
    s8 v1;
} UnkSub;

typedef struct {
    u8 pad00000[0x11058];
    UnkSub *sub;
    u8 pad1105c[0xc94];
    u8 *dst;
    void *src;
} UnkObj;

#ifdef __cplusplus
extern "C" {
#endif
void SudokuScene_UpdateZoomGridBg(UnkObj *obj);
#ifdef __cplusplus
}
#endif

void SudokuScene_UpdateZoomGridBg(UnkObj *obj) {
    s32 pos0;
    s32 pos1;
    s32 row;
    s32 col;
    s32 k;
    s8 v0;

    MIi_CpuCopyFast(obj->src, obj->dst, 0x1000);

    {
        s8 v1;
        v0 = obj->sub->v0;
        v1 = obj->sub->v1;

        switch (v0 % 3) {
        case 0:
            {
                s32 i;
                for (i = 0; i < 64; i++) {
                    obj->dst[(u32)(i + 0x100)] = 0x10;
                }
            }
            break;
        case 1:
            {
                s32 i;
                for (i = 0; i < 64; i++) {
                    obj->dst[(u32)(i + 0x880)] = 0x10;
                }
            }
            {
                s32 i;
                for (i = 0; i < 64; i++) {
                    obj->dst[(u32)(i + 0xd40)] = 0x10;
                }
            }
            break;
        case 2:
            {
                s32 i;
                for (i = 0; i < 64; i++) {
                    obj->dst[(u32)(i + 0x4c0)] = 0x10;
                }
            }
            break;
        }

        switch (v1 % 3) {
        case 0:
            {
                s32 i;
                for (i = 0; i < 64; i++) {
                    obj->dst[(u32)(i * 64 + 0x17)] = 0x10;
                }
            }
            break;
        case 1:
            {
                s32 i;
                for (i = 0; i < 64; i++) {
                    obj->dst[(u32)(i * 64 + 0x26)] = 0x10;
                }
            }
            {
                s32 i;
                for (i = 0; i < 64; i++) {
                    obj->dst[(u32)(i * 64 + 0x39)] = 0x10;
                }
            }
            break;
        case 2:
            {
                s32 i;
                for (i = 0; i < 64; i++) {
                    obj->dst[(u32)(i * 64 + 8)] = 0x10;
                }
            }
            break;
        }

        pos0 = -1;
        switch (v0) {
        case 0:
            pos0 = 1;
            break;
        case 1:
            pos0 = 0x32;
            break;
        case 7:
            pos0 = 0x23;
            break;
        case 8:
            pos0 = 0x14;
            break;
        }
        if (pos0 >= 0) {
            for (k = 0; k < 3; k++) {
                row = (pos0 + k) << 6;
                obj->dst[(u32)(row + 8)] = 0xa;
                obj->dst[(u32)(row + 0x17)] = 0xa;
                obj->dst[(u32)(row + 0x26)] = 0xa;
                obj->dst[(u32)(row + 0x39)] = 0xa;
            }
        }

        pos1 = -1;
        switch (v1) {
        case 0:
            pos1 = 0x18;
            break;
        case 1:
            pos1 = 0x27;
            break;
        case 7:
            pos1 = 0x36;
            break;
        case 8:
            pos1 = 5;
            break;
        }
        if (pos1 >= 0) {
            for (k = 0; k < 3; k++) {
                col = pos1 + k;
                obj->dst[(u32)(col + 0x100)] = 0xa;
                obj->dst[(u32)(col + 0x4c0)] = 0xa;
                obj->dst[(u32)(col + 0x880)] = 0xa;
                obj->dst[(u32)(col + 0xd40)] = 0xa;
            }
        }
    }

    GX_LoadBG3Scr(obj->dst, 0, 0x1000);
}
