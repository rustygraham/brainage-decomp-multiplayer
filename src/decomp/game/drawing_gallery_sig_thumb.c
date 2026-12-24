#include "portable_types.h"
#include "sdk/hw_regs.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

extern void *GXi_DmaId;
extern void **g_SignatureSaves[];

extern u8 *AppHeap_AllocArray(u32 size);
extern void AppHeap_FreeArray(void *ptr);
extern void MI_DmaFill32(void *src, void *dst, u32 offset, u32 size);
extern void Image_Decompress1bppTo4bpp(void *src, void *dst, u32 size);
extern void MI_CpuCopy8(void *src, void *dst, u32 size);
extern void Image_ScaleTiled4bpp(void *src, s32 sw, s32 sh, void *dst, s32 dw, s32 dh);

void DrawingGallery_LoadSignatureThumbnail(void *unused, s32 idx, s32 screen, s32 slot, s32 mode) {
    u8 *buf1;
    u8 *buf2;
    u8 *src1;
    u8 *dst1;
    s32 i;
    u32 j;
    u8 *dst2;
    u32 copySize;
    u32 count;
    u8 *src2;

    (void)unused;

    buf1 = AppHeap_AllocArray(0x6000);
    buf2 = AppHeap_AllocArray(0x6000);

    MI_DmaFill32(GXi_DmaId, buf2, 0, 0x6000);
    Image_Decompress1bppTo4bpp(*g_SignatureSaves[idx], buf1, 0x6000);

    src1 = buf1 + 0x5a0;
    dst1 = buf2;
    for (i = 0; i < 0x16; i++) {
        MI_CpuCopy8(src1, dst1, 0x100);
        src1 += 0x400;
        dst1 += 0x400;
    }

    if (mode == 0) {
        Image_ScaleTiled4bpp(buf2, 0x100, 0xc0, buf1, 0xa0, 0x78);
        copySize = 0xa0;
        count = 0xe;
    } else {
        Image_ScaleTiled4bpp(buf2, 0x100, 0xc0, buf1, 0x80, 0x60);
        copySize = 0x80;
        count = 0xc;
    }

    src2 = buf1;
    if (screen == 0) {
        dst2 = (HW_OBJ_VRAM_U8 + slot * 0xa0);
    } else {
        dst2 = (HW_DB_OBJ_VRAM_U8 + slot * 0xa0);
    }

    for (j = 0; j < count; j++) {
        MI_CpuCopy8(src2, dst2, copySize);
        src2 += 0x400;
        dst2 += 0x400;
    }

    AppHeap_FreeArray(buf1);
    AppHeap_FreeArray(buf2);
}
