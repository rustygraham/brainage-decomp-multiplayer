#include "game/save_system.h"
#include "sdk/nitro.h"
#include "game/engine.h"
#include "portable_types.h"
typedef unsigned char u8;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x6d4];
    s32 unk_6d4;
} Unk0207fe14;

extern DrawingSave *DrawingSave_Create(DrawingSave *obj);
extern s32 DrawingSave_Load(DrawingSave *obj, s32 slot, s32 idx);
extern DrawingSave *DrawingSave_Destroy(DrawingSave *obj);
extern void Image_ScaleTiled4bpp(const void *src, int srcW, int srcH, void *dst, int dstW, int dstH);

void DrawingGallery_LoadDrawingThumbnail(Unk0207fe14 *self, s32 slot, s32 screen, s32 arg3, s32 arg4) {
    u8 *buf1;
    u8 *buf2;
    u8 *pSrc;
    u8 *pDst;
    s32 i;
    DrawingSave *obj;

    obj = (DrawingSave *)AppHeap_AllocObj(4);
    if (obj != 0) {
        obj = DrawingSave_Create(obj);
    }
    buf1 = (u8 *)AppHeap_AllocArray(0x6000);
    buf2 = (u8 *)AppHeap_AllocArray(0x6000);
    MI_DmaFill32(GXi_DmaId, buf2, 0, 0x6000);
    if (DrawingSave_Load(obj, slot, self->unk_6d4) == 0) {
        Image_Decompress1bppTo4bpp(obj->buf, buf1, 0x6000);
        if (arg4 != 0) {
            if (screen == 0) {
                GX_LoadBG0Char(buf1, 0, 0x6000);
            } else {
                GXS_LoadBG0Char(buf1, 0, 0x6000);
            }
            if (obj != 0) {
                DrawingSave_Destroy(obj);
                AppHeap_FreeObj(obj);
            }
            AppHeap_FreeArray(buf1);
            AppHeap_FreeArray(buf2);
            return;
        }
        pDst = buf2;
        pSrc = buf1 + 0x8e0;
        for (i = 0; i < 0x14; i++) {
            MI_CpuCopy8(pSrc, pDst, 0x260);
            pSrc += 0x400;
            pDst += 0x400;
        }
        Image_ScaleTiled4bpp(buf2, 0x100, 0xc0, buf1, 0x80, 0x60);
        {
            s32 j;
            u8 *pSrc2;
            u8 *pDst2;
            pSrc2 = buf1;
#ifdef WEB_PORT
            if (screen == 0) {
                pDst2 = HW_OBJ_VRAM_U8 + arg3 * 0x140 + 0x140;
            } else {
                pDst2 = HW_DB_OBJ_VRAM_U8 + arg3 * 0x140 + 0x140;
            }
#else
            if (screen == 0) {
                pDst2 = (u8 *)(uptr)(HW_OBJ_VRAM_ADDR + arg3 * 0x140) + 0x140;
            } else {
                pDst2 = (u8 *)(uptr)(HW_DB_OBJ_VRAM_ADDR + arg3 * 0x140) + 0x140;
            }
#endif
            for (j = 0; j < 10; j++) {
                MI_CpuCopy8(pSrc2, pDst2, 0x140);
                pSrc2 += 0x400;
                pDst2 += 0x400;
            }
        }
    }
    if (obj != 0) {
        DrawingSave_Destroy(obj);
        AppHeap_FreeObj(obj);
    }
    AppHeap_FreeArray(buf1);
    AppHeap_FreeArray(buf2);
}
