#include "sdk/nitro.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/save_system.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 *data;
} SaveWrapper;

typedef struct {
    u8 pad0[0x6cc];
    s32 slot;
    u8 pad1[0x14];
    void *ctx;
} Unk0203f28c;

extern int Image_Compress4bppTo1bpp(const void *input, void *output, int size, int maximum);
extern SaveWrapper *SignatureSave_Create(SaveWrapper *w);
extern int SignatureSave_Write(SaveWrapper *w, int slot);
extern int ProfileHeaderSave_Write(SaveWrapper *w, int slot);
extern SaveWrapper *SignatureSave_Destroy(SaveWrapper *w);

extern SaveWrapper *g_ProfileHeaderSaves[];
extern SaveWrapper *g_SignatureSaves[];

void OptionSignature_SaveSignature(Unk0203f28c *self) {
    void *buf;
    int size;
    int res;
    SaveWrapper *w;

    buf = AppHeap_AllocArray(0x6000);
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00U) | 0x1700U;
    size = Image_Compress4bppTo1bpp(Canvas_GetPixelBuffer(self->ctx), buf, 0x6000, 0x6fb);
    if (size < 0x6fc) {

        w = (SaveWrapper *)AppHeap_AllocObj(4);
        if (w != 0) {
            w = SignatureSave_Create(w);
        }
        MI_CpuCopy8(buf, w->data, (u32)size);
        *(u16 *)(w->data + 0x6fc) = (u16)size;
        res = SignatureSave_Write(w, self->slot);
        if (g_ProfileHeaderSaves[self->slot]->data[8] != 1) {
            g_ProfileHeaderSaves[self->slot]->data[8] = 1;
            ProfileHeaderSave_Write(g_ProfileHeaderSaves[self->slot], self->slot);
        }
        if (res == 3) {
            g_ProfileSlotExists[self->slot] = 1;
            MI_CpuCopy8(w->data, g_SignatureSaves[self->slot]->data, 0x700);
        }
        if (w != 0) {
            SignatureSave_Destroy(w);
            AppHeap_FreeObj(w);
        }
    }
    AppHeap_FreeArray(buf);
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00U) | 0x1600U;
}
