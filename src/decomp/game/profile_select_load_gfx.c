#include "game/scene_ids.h"
#include "game/engine.h"
#include "sdk/nitro.h"
#include "game/save_system.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned long u32;
typedef signed long s32;

typedef struct {
    u8 pad0[0x20];
    u8 f20;
} SaveHeader;

extern void Image_ScaleTiled4bpp(void *src, s32 sw, s32 sh, void *dst, s32 dw, s32 dh);
extern s32 SaveSystem_GetSudokuCompletionPercent(s32 slot);

extern void **g_SignatureSaves[];
extern SaveHeader **g_ProfileMetaSaves[];

void ProfileSelect_LoadSlotGraphics(void *self, s32 slot, u32 tex) {
    s32 val;

    (void)self;

    if (g_ProfileSlotExists[slot] != 0) {
        u32 buf1 = (u32)AppHeap_AllocArray(0x6000);
        u32 buf2 = (u32)AppHeap_AllocArray(0x6000);
        s32 i1;
        s32 i2;

        MI_DmaFill32(GXi_DmaId, (void *)buf2, 0, 0x6000);
        Image_Decompress1bppTo4bpp(*g_SignatureSaves[slot], (void *)buf1, 0x6000);

        for (i1 = 0; i1 < 22; i1++) {
            MI_CpuCopy8((void *)(buf1 + 0x5a0 + i1 * 0x400), (void *)(buf2 + i1 * 0x400), 0x100);
        }

        Image_ScaleTiled4bpp((void *)buf2, 0x100, 0xc0, (void *)buf1, 0xa0, 0x78);

        for (i2 = 0; i2 < 14; i2++) {
#ifdef WEB_PORT
            MI_CpuCopy8((void *)(buf1 + i2 * 0x400), (void *)(HW_DB_OBJ_VRAM_U8 + (u32)(i2 * 0x400) + slot * 0xa0), 0xa0);
#else
            MI_CpuCopy8((void *)(buf1 + i2 * 0x400), (void *)((u32)(i2 * 0x400) + HW_DB_OBJ_VRAM_ADDR + slot * 0xa0), 0xa0);
#endif
        }

        AppHeap_FreeArray((void *)buf1);
        AppHeap_FreeArray((void *)buf2);
    }

    if (g_PlayMode == PLAY_MODE_SUDOKU) {
        val = SaveSystem_GetSudokuCompletionPercent(slot);
    } else {
        val = (*g_ProfileMetaSaves[slot])->f20;
    }

    {
        s32 i = 0;
        s32 srcOff = 0;
        s32 dstOff = 0;
        s32 digitOff = ((val / 100) % 100) * 0x400;
        for (; i < 2; i++) {
            void *src = (void *)((u8 *)((u32)tex + srcOff) + digitOff);
#ifdef WEB_PORT
            void *dst = (void *)(HW_DB_OBJ_VRAM_U8 + (u32)dstOff + slot * 0x800 + 0x41e0);
#else
            void *dst = (void *)((u8 *)((u32)dstOff + HW_DB_OBJ_VRAM_ADDR + slot * 0x800) + 0x41e0);
#endif
            if (val / 100 > 0) {
                MI_CpuCopy8(src, dst, 0x80);
            } else {
                MI_CpuFill8(dst, 0, 0x80);
            }
            srcOff += 0x80;
            dstOff += 0x400;
        }
    }

    {
        s32 i;
        for (i = 0; i < 2; i++) {
            void *src = (void *)(tex + i * 0x80 + ((val / 10) % 10) * 0x400);
#ifdef WEB_PORT
            void *dst = (void *)(HW_DB_OBJ_VRAM_U8 + (u32)(i * 0x400) + slot * 0x1000 + 0x280);
#else
            void *dst = (void *)((u8 *)((u32)(i * 0x400) + HW_DB_OBJ_VRAM_ADDR + slot * 0x1000) + 0x280);
#endif
            if (val / 10 > 0) {
                MI_CpuCopy8(src, dst, 0x80);
            } else {
                MI_CpuFill8(dst, 0, 0x80);
            }
        }
    }

    {
        s32 i = 0;
        s32 srcOff = 0;
        s32 dstOff = 0;
        for (; i < 2; i++) {
            void *src = (void *)(tex + srcOff + (val % 10) * 0x400);
#ifdef WEB_PORT
            void *dst = (void *)(HW_DB_OBJ_VRAM_U8 + (u32)dstOff + slot * 0x1000 + 0xa80);
#else
            void *dst = (void *)((u8 *)((u32)dstOff + HW_DB_OBJ_VRAM_ADDR + slot * 0x1000) + 0xa80);
#endif
            MI_CpuCopy8(src, dst, 0x80);
            srcOff += 0x80;
            dstOff += 0x400;
        }
    }
}
