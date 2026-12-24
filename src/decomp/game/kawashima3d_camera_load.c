#include "game/engine.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;
typedef long long s64;
typedef volatile u32 vu32;

typedef struct {
    s32 x;
    s32 y;
    s32 z;
} VecFx32;

typedef struct {
    s32 m[9];
} MtxFx33;

typedef struct {
    u8 pad_00[0x20];
    u32 top;
    u32 bottom;
    u8 pad_28[0x1c];
} FSFile;

typedef struct {
    u8 pad_00[0xf0];
    VecFx32 cam_pos_f0;
    VecFx32 cam_up_fc;
    VecFx32 cam_target_108;
    u8 pad_114[0x14];
    s32 cam_dist_128;
    u16 rot_x_12c;
    u16 rot_y_12e;
    u16 rot_z_130;
} CamObj;

extern const s16 FX_SinCosTable_[];

extern void FS_InitFile(void *context);
extern u32 FS_OpenFile(void *context, const u8 *input);
extern u32 FS_ReadFile(void *context, void *destination, u32 count);
extern void DC_FlushRange(void *addr, u32 size);
extern u32 FS_CloseFile(void *context);

void *Kawashima3D_LoadFile(void *unused, const u8 *path) {
    FSFile file;
    void *buf = 0;
    (void)unused;

    FS_InitFile(&file);
    if (FS_OpenFile(&file, path)) {
        u32 size = file.bottom - file.top;
        buf = AppHeap_Alloc(size, 16);
        if (buf != 0) {
            if (size != FS_ReadFile(&file, buf, size)) {
                AppHeap_Free(buf);
                buf = 0;
            }
            DC_FlushRange(buf, size);
        }
        FS_CloseFile(&file);
    }
    return buf;
}

void Kawashima3D_UpdateCamera(CamObj *c) {
    s16 sin_x = FX_SinCosTable_[(c->rot_x_12c >> 4) * 2];
    s16 cos_x = FX_SinCosTable_[(c->rot_x_12c >> 4) * 2 + 1];
    s16 sin_y = FX_SinCosTable_[(c->rot_y_12e >> 4) * 2];
    s16 cos_y = FX_SinCosTable_[(c->rot_y_12e >> 4) * 2 + 1];
    s16 sin_z = FX_SinCosTable_[(c->rot_z_130 >> 4) * 2];
    s16 cos_z = FX_SinCosTable_[(c->rot_z_130 >> 4) * 2 + 1];

    c->cam_pos_f0.x = (cos_x * c->cam_dist_128) >> 12;
    c->cam_pos_f0.y = (sin_x * c->cam_dist_128) >> 12;
    c->cam_pos_f0.z = (cos_x * c->cam_dist_128) >> 12;

    c->cam_pos_f0.x = ((c->cam_pos_f0.x * sin_y) >> 12) + c->cam_target_108.x;
    c->cam_pos_f0.y = c->cam_pos_f0.y + c->cam_target_108.y;
    c->cam_pos_f0.z = ((c->cam_pos_f0.z * cos_y) >> 12) + c->cam_target_108.z;

    c->cam_up_fc.x = (s32)(((s64)sin_z * cos_y + 0x800) >> 12);
    c->cam_up_fc.y = cos_z;
    c->cam_up_fc.z = -(s32)(((s64)sin_z * sin_y + 0x800) >> 12);

    if (g_IsLeftHanded != 0) {
        c->cam_up_fc.x = -c->cam_up_fc.x;
        c->cam_up_fc.y = -c->cam_up_fc.y;
        c->cam_up_fc.z = -c->cam_up_fc.z;
    }
}
