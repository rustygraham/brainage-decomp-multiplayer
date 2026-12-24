#include "sdk/nitro.h"
#include "portable_types.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;

extern void FileLoader_LoadWithCallback(const s8 *input, void (*callback)(const void *, u32, u32), u32 offset, void *argument, u32 count);
extern const s8 data_020cd260[];
extern const s8 data_020cd288[];
extern u32 GXi_DmaId;

static inline u8 *GetSubObjCharPtr(void) {
    return HW_DB_OBJ_VRAM_U8;
}

void KawashimaScene_LoadBrainAgeDigits(void *a0, s32 num, s32 flag) {
    s32 tens = num / 10;
    s32 ones = num % 10;

    if (flag != 0) {
        ones = 0;
    }

    if (tens > 0) {
        s32 i;
        for (i = 0; i < 5; i++) {
            FileLoader_LoadWithCallback(data_020cd260, GXS_LoadOBJ, (tens << 10) + 0x5000 + i * 0xc0, (void *)(uptr)(0x1000 + i * 0x400), 0xc0);
        }
    } else {
        s32 i;
        for (i = 0; i < 5; i++) {
            MI_DmaFill32(GXi_DmaId, GetSubObjCharPtr() + 0x1000 + i * 0x400, 0, 0xc0);
        }
    }

    {
        s32 i;
        for (i = 0; i < 5; i++) {
            FileLoader_LoadWithCallback(data_020cd288, GXS_LoadOBJ, (ones << 10) + 0x5000 + i * 0xc0, (void *)(uptr)(0x10c0 + i * 0x400), 0xc0);
        }
    }
}
