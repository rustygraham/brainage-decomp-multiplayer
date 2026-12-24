#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "sdk/msl.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/text_engine.h"
#include "game/recognition.h"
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
    u8 pad26c[0x10];
    s32 field_27c;
    s32 pad280;
    s32 field_284;
} SpriteMgr57;

typedef struct {
    void *obj_00;
    void *obj_04;
    void *canvas_08;
    SpriteMgr57 *spr_0c;
    void *buf_10;
    s32 pad14;
    void *res_18;
    u8 pad1c[0x78];
    s32 count_94;
    u8 pad98[0xc8];
    u32 field_160;
    u32 field_164;
} Scene57;

typedef struct {
    s32 x;
    s32 y;
} PosPair;

extern const s32 data_020c6a0c[][18];
extern const char data_020ccc38[];
extern const char data_020ccc58[];
extern const char data_020ccc70[];
extern const char data_020ccc88[];
extern const char data_020cccac[];
extern const char data_020cccd0[];

extern void HeadCount_DrawSprite(Scene57 *s, s32 a1, s32 x, s32 y, s32 a4, s32 a5, u8 a6, s32 a7);
extern void *FileLoader_LoadFileAlloc(const char *path, s32 align);
extern void TextMgr_AllocWordBoxes(void *p, s32 a1, s32 a2);
extern void TextMgr_SetDrawRect(void *p, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6);
extern void *TextMgr_Create(void *p, void *a1, void *a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8, const char *a9);

static inline void del_67f28(SpriteMgr57 *p) { if (p != 0) { SpriteGroup_Destroy(p); AppHeap_FreeObj(p); } }
static inline void del_67078(void *p) { if (p != 0) { Canvas_Destroy(p); AppHeap_FreeObj(p); } }
static inline void del_530b4(void *p) { if (p != 0) { HwrMgr_Destroy(p); AppHeap_FreeObj(p); } }
static inline void del_6b078(void *p) { if (p != 0) { TextMgr_Destroy(p); AppHeap_FreeObj(p); } }
static inline void spr_set_pos(SpriteMgr57 *spr, s32 x, s32 y) {
    spr->pos_x = x;
    spr->pos_y = y;
}
static inline void spr_set_anim(SpriteMgr57 *spr, u8 a6) {
    spr->field_268 = a6;
    if (a6 != 0) {
        NNS_G2dSetCellAnimationCurrentFrame(spr->obj_250, 0x1000);
    }
}

void HeadCount_DrawPeopleInHouse(Scene57 *s, s32 filled) {
    s32 i;
    for (i = 0; i < s->count_94; i++) {
        HeadCount_DrawSprite(s, 0, data_020c6a0c[s->count_94 - 1][i * 2], data_020c6a0c[s->count_94 - 1][i * 2 + 1], 0x18, 0, 0, (i < filled) ? 5 : 0);
    }
}

void HeadCount_DrawSprite(Scene57 *s, s32 a1, s32 x, s32 y, s32 a4, s32 a5, u8 a6, s32 a7) {
    SpriteGroup_SelectSprite(s->spr_0c, a1, (a1 == 1) ? 1 : 0, a4);
    spr_set_pos(s->spr_0c, x << 12, y << 12);
    s->spr_0c->field_284 = a5 + 2;
    s->spr_0c->field_27c = a7;
    spr_set_anim(s->spr_0c, a6);
    SpriteGroup_SubmitSprite(s->spr_0c);
}

void HeadCount_ClearInput(Scene57 *s) {
    Canvas_Clear(s->canvas_08, 0);
    HwrMgr_ClearAllSlots(s->obj_04);
    s->field_160 = 0xfffe;
    s->field_164 = 0;
    DC_FlushRange(Canvas_GetPixelBuffer(s->canvas_08), 0x6000);
    GXS_LoadBG0Char(Canvas_GetPixelBuffer(s->canvas_08), 0, 0x6000);
}

Scene57 *SyllableCount_Create(Scene57 *s) {
    char path[64];
    void *p = AppHeap_AllocObj(0xf8);
    if (p != 0) {
        void *v0 = G2_GetBG0CharPtr();
        void *v1 = G2_GetBG0ScrPtr();
        p = TextMgr_Create(p, v0, v1, 0xf, 0, 0, 0, 9, 2, data_020ccc38);
    }
    s->obj_00 = p;
    TextMgr_AllocWordBoxes(s->obj_00, 1, 0x1e);
    TextMgr_SetDrawRect(s->obj_00, 1, 0x36, 0xa, 0xc4, 0xac, 1);
    s->buf_10 = AppHeap_AllocArray(0x168);
    p = AppHeap_AllocObj(0x238);
    if (p != 0) {
        p = HwrMgr_Create(p, 1);
    }
    s->obj_04 = p;
    p = AppHeap_AllocObj(0x101b4);
    if (p != 0) {
        p = Canvas_Create(p);
    }
    s->canvas_08 = p;
    p = AppHeap_AllocObj(0x290);
    if (p != 0) {
        p = SpriteGroup_Construct(p);
    }
    s->spr_0c = (SpriteMgr57 *)p;
    SpriteGroup_Init(s->spr_0c);
    SpriteGroup_LoadSlot(s->spr_0c, 0, 0, data_020ccc58, data_020ccc70);
    SpriteGroup_LoadSlot(s->spr_0c, 1, 1, data_020ccc88, data_020cccac);
    sprintf(path, data_020cccd0, 0x65);
    s->res_18 = FileLoader_LoadFileAlloc(path, 0x10);
    return s;
}

Scene57 *SyllableCount_Destroy(Scene57 *s) {
    AppHeap_FreeObj(s->res_18);
    SpriteGroup_UnloadSlot(s->spr_0c, 0, 0);
    SpriteGroup_UnloadSlot(s->spr_0c, 1, 1);
    del_67f28(s->spr_0c);
    del_67078(s->canvas_08);
    del_530b4(s->obj_04);
    AppHeap_FreeArray(s->buf_10);
    del_6b078(s->obj_00);
    return s;
}
