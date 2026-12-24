#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "sdk/nitro.h"
#include "game/save_system.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x250];
    void *obj_250;
    s32 pad254;
    s32 pos_x;
    s32 pos_y;
    u8 pad260[8];
    s32 field_268;
    u8 pad26c[0x24];
    u8 sub_290[0x434];
    s32 mode_6c4;
    s32 pad6c8;
    s32 slot_6cc;
    s32 state_6d0;
    s32 pad6d4;
    s32 flag_6d8;
    u8 pad6dc[0xc];
    void *canvas_6e8;
} Obj80FB4;


extern int InterviewSave_Write(SaveDataBuf *p, s32 slot);
extern int InterviewSave_Destroy(SaveDataBuf *p);
extern SaveDataBuf *InterviewSave_Create(void *p);
extern s32 Image_Compress4bppTo1bpp(void *src, void *dst, s32 src_sz, s32 max_sz);

static inline void del_2e600(SaveDataBuf *p) {
    if (p != 0) {
        InterviewSave_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

static inline void GXS_SetVisiblePlane(s32 plane) {
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00U) | (u32)(plane << 8);
}

void InterviewScene_SaveAnswer(Obj80FB4 *s) {
    void *tmp = AppHeap_AllocArray(0x6000);
    s32 len;
    GXS_SetVisiblePlane(0x1d);
    len = Image_Compress4bppTo1bpp(Canvas_GetPixelBuffer(s->canvas_6e8), tmp, 0x6000, 0x6fb);
    if (len < 0x6fc) {
        SaveDataBuf *sb = (SaveDataBuf *)AppHeap_AllocObj(4);
        if (sb != 0) {
            sb = InterviewSave_Create(sb);
        }
        MI_CpuCopy8(tmp, sb->buf, len);
        InterviewSave_Write(sb, s->slot_6cc);
        del_2e600(sb);
    }
    GXS_SetVisiblePlane(0x15);
    AppHeap_FreeArray(tmp);
}

void InterviewScene_RenderSprites(Obj80FB4 *s) {
    if (s->state_6d0 < 2) {
        if (s->flag_6d8 != 0) {
            SpriteGroup_SelectSprite(s, 1, 0, (s->mode_6c4 == 2) ? 5 : 4);
        } else {
            SpriteGroup_SelectSprite(s, 1, 0, 6);
        }
    } else {
        SpriteGroup_SelectSprite(s, 1, 0, (s->mode_6c4 == 2) ? 0xe : 0xd);
    }
    s->field_268 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->obj_250, 0x1000);
    s->pos_x = 0x100000;
    s->pos_y = 0xc0000;
    SpriteGroup_SubmitSprite(s);
    if (s->state_6d0 < 2) {
        SpriteGroup_SelectSprite(s, 1, 0, (s->mode_6c4 == 1) ? 3 : 2);
        s->pos_x = 0x80000;
        s->pos_y = 0x60000;
        SpriteGroup_SubmitSprite(s);
        SpriteGroup_SelectSprite(s, 1, 0, 0);
        s->pos_x = 0x80000;
        s->pos_y = 0x60000;
        SpriteGroup_SubmitSprite(s);
    } else {
        SpriteGroup_SelectSprite(s, 1, 0, 1);
        s->pos_x = 0x80000;
        s->pos_y = 0x60000;
        SpriteGroup_SubmitSprite(s);
    }
    SpriteGroup_FlushPanel(s, 1);
}

Obj80FB4 *DrawingGallery_Create(Obj80FB4 *s) {
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->sub_290);
    s->slot_6cc = g_ActiveSaveSlot;
    return s;
}

Obj80FB4 *DrawingGallery_Destroy(Obj80FB4 *s) {
    SpriteGroup_UnloadSlot(s, 0, 0);
    SpriteGroup_UnloadSlot(s, 1, 0);
    TouchBtnMgr_Destroy(s->sub_290);
    SpriteGroup_Destroy(s);
    return s;
}
