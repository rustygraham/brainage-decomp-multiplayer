#include "portable_types.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u32 u0;
    u8 u4;
    u8 pad_05[7];
    u8 buf_0c[12];
} Local_020c1ac8;

typedef struct {
    u8 b[3];
} Ent3_020c1ac8;

extern u32 data_020c8734;
extern int memcmp(const void *src1, const void *src2, csize n);
extern void MI_CpuFill8(void *dest, u8 data, u32 size);
extern void MI_CpuCopy8(const void *src, void *dest, u32 size);

s32 DlpStation_MatchBeaconGgid(u32 arg0, const u8 *arg1, void *arg2, u8 arg3, const void *arg4) {
    Local_020c1ac8 local;

    if (memcmp(arg1 + 0x44, &data_020c8734, 4) != 0) {
        return 3;
    }

    {
        const Ent3_020c1ac8 *p = (const Ent3_020c1ac8 *)(arg1 + 0x50);
        MI_CpuFill8(&local, 0, sizeof(local));
        local.u0 = arg0;
        local.u4 = arg3;
        if (arg4 != 0) {
            MI_CpuCopy8(arg4, local.buf_0c, 0xc);
        } else {
            MI_CpuFill8(local.buf_0c, 0, 0xc);
        }
        MI_CpuCopy8(&local, arg2, sizeof(local));

        if ((arg0 & 0xff000000) == 0) {
            s32 i;
            for (i = 0; i < 0x21; i++) {
                if (memcmp(&arg0, p, 3) == 0) {
                    return 0;
                }
                p++;
            }
        } else {
            const u8 *q = (const u8 *)(p + 0x21);
            s32 i;
            for (i = 0; i < 2; i++) {
                if (memcmp(&arg0, q, 4) == 0) {
                    return 0;
                }
                q += 4;
            }
        }
    }

    return 2;
}
