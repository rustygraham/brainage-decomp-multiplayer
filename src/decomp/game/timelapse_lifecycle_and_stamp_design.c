#include "game/save_system.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/recognition.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    ProfileHeaderBlock *data;
} SaveSlotWrap;

typedef struct {
    u8 buf[0x6fc];
    u16 size;
} StampSaveBuf;

typedef struct {
    StampSaveBuf *buf;
} StampSaveObj;

typedef struct {
    u8 pad0[0xf8];
    u8 base_f8[0x158];
    void *obj_250;
    u32 pad_254;
    s32 pos_x;
    s32 pos_y;
    u8 pad_260[8];
    s32 field_268;
    u8 pad_26c[0x11c];
    u8 btn_388[0x33c];
    s32 sel;
    u32 pad_6c8;
    u8 img_6cc[0xdc];
    void *obj_7a8;
    void *obj_7ac;
    u8 pad_7b0[0x5f24];
    s32 can_save;
    u32 pad_66d8;
    void *canvas_66dc;
} StampScene;

extern SaveSlotWrap * volatile g_ProfileHeaderSaves[];

extern s32 StampSave_Write(StampSaveObj *obj, s32 slot);
extern s32 StampSave_Load(StampSaveObj *obj, s32 slot);
extern int StampSave_Destroy(StampSaveObj *obj);
extern StampSaveObj *StampSave_Create(StampSaveObj *obj);
extern int ProfileHeaderSave_Write(SaveSlotWrap *w, s32 slot);
extern void TimeLapse_ResetSession(StampScene *s);
extern void TimeLapse_LoadGraphics(StampScene *s);
extern s32 Image_Compress4bppTo1bpp(const void *src, void *dst, u32 sz, u32 max_sz);

static inline void del_67078(void *p) {
    if (p != 0) {
        Canvas_Destroy(p);
        AppHeap_FreeObj(p);
    }
}
static inline void del_530b4(void *p) {
    if (p != 0) {
        HwrMgr_Destroy(p);
        AppHeap_FreeObj(p);
    }
}
static inline void del_stamp_save(StampSaveObj *p) {
    if (p != 0) {
        StampSave_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

void StampDesign_RenderSprites(StampScene *s) {
    SpriteGroup_SelectSprite(s, 1, 0, (s->sel == 0) ? 5 : 4);
    s->pos_x = 0x100000;
    s->pos_y = 0;
    SpriteGroup_SubmitSprite(s);

    if (s->can_save == 0) {
        SpriteGroup_SelectSprite(s, 1, 0, 0xe);
    } else {
        SpriteGroup_SelectSprite(s, 1, 0, (s->sel == 1) ? 7 : 6);
    }
    s->field_268 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->obj_250, 0x1000);
    s->pos_x = 0x100000;
    s->pos_y = 0xc0000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, (s->sel == 2) ? 9 : 8);
    s->pos_x = 0x80000;
    s->pos_y = 0x60000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, (s->sel == 3) ? 0xb : 0xa);
    s->pos_x = 0x80000;
    s->pos_y = 0x60000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, (s->sel == 4) ? 0xd : 0xc);
    s->pos_x = 0x80000;
    s->pos_y = 0x60000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, (s->sel == 5) ? 3 : 2);
    s->pos_x = 0x80000;
    s->pos_y = 0x60000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_FlushPanel(s, 1);
}

void StampDesign_ApplyPresetTemplate(StampScene *s, s32 kind) {
    u8 *src = s->img_6cc;
    u8 *dst = (u8 *)Canvas_GetPixelBuffer(s->canvas_66dc) + 0x19a0;
    s32 i;
    if (kind == 3) {
        src += 0x180;
    } else if (kind == 4) {
        src += 0x3000;
    }
    for (i = 0; i < 12; i++) {
        MI_DmaCopy32(GXi_DmaId, src, dst, 0x180);
        src += 0x400;
        dst += 0x400;
    }
}

void StampDesign_SaveCustomStamp(StampScene *s) {
    void *tmp = AppHeap_AllocArray(0x6000);
    s32 sz = Image_Compress4bppTo1bpp(Canvas_GetPixelBuffer(s->canvas_66dc), tmp, 0x6000, 0x6fb);
    s32 slot = g_ActiveSaveSlot;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00u) | 0x1b00u;
    if (sz < 0x6fc) {
        s32 res;
        StampSaveObj *obj = (StampSaveObj *)AppHeap_AllocObj(4);
        if (obj != 0) {
            obj = StampSave_Create(obj);
        }
        MI_CpuCopy8(tmp, obj->buf, (u32)sz);
        obj->buf->size = (u16)sz;
        res = StampSave_Write(obj, slot);
        del_stamp_save(obj);
        if (res == 3) {
            ProfileHeaderBlock *d = g_ProfileHeaderSaves[slot]->data;
            if (d->hasCustomStamp != 1) {
                d->hasCustomStamp = 1;
                ProfileHeaderSave_Write(g_ProfileHeaderSaves[slot], slot);
            }
        }
    }
    AppHeap_FreeArray(tmp);
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00u) | 0x1300u;
}

void StampDesign_LoadCustomStamp(StampScene *s) {
    s32 slot = g_ActiveSaveSlot;
    if (g_ProfileHeaderSaves[slot]->data->hasCustomStamp == 1) {
        StampSaveObj *obj = (StampSaveObj *)AppHeap_AllocObj(4);
        if (obj != 0) {
            obj = StampSave_Create(obj);
        }
        if (StampSave_Load(obj, slot) == 0) {
            void *src = obj->buf;
            Image_Decompress1bppTo4bpp(src, Canvas_GetPixelBuffer(s->canvas_66dc), 0x6000);
        }
        del_stamp_save(obj);
    }
}

StampScene *TimeLapse_Create(StampScene *s) {
    void *p;
    SpriteGroup_Construct(s->base_f8);
    TouchBtnMgr_Construct(s->btn_388);
    p = AppHeap_AllocObj(0x101b4);
    if (p != 0) {
        p = Canvas_Create(p);
    }
    s->obj_7a8 = p;
    p = AppHeap_AllocObj(0x238);
    if (p != 0) {
        p = HwrMgr_Create(p, 2);
    }
    s->obj_7ac = p;
    return s;
}

StampScene *TimeLapse_Destroy(StampScene *s) {
    SpriteGroup_UnloadSlot(s->base_f8, 0, 0);
    SpriteGroup_UnloadSlot(s->base_f8, 1, 1);
    del_67078(s->obj_7a8);
    del_530b4(s->obj_7ac);
    TouchBtnMgr_Destroy(s->btn_388);
    SpriteGroup_Destroy(s->base_f8);
    return s;
}

void TimeLapse_InitScene(StampScene *s) {
    Gfx_ResetDisplayMode(3);
    Fade_SetBlank(0);
    REG_DISPCNT &= 0xffcfffefu;
    REG_DISPCNT_SUB &= 0xffcfffefu;
    TimeLapse_LoadGraphics(s);
    TimeLapse_ResetSession(s);
    g_LastResultFrames = Math_MinInt(0, 35999);
    g_LastResultScore = Math_MinInt(0, 65535);
    g_LastResultCount = Math_MinInt(10, 65535);
}
