#include "game/save_system.h"
#include "game/scene_ids.h"
#include "game/ui_framework.h"
#include "game/doc_dialog.h"
#include "sdk/hw_regs.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x100a0];
    u8 color_a0;
} Canvas36;

typedef struct {
    u8 pad0[0x290];
    u8 sub_290[0x448];
    void *obj_6d8;
    void *obj_6dc;
    union {
        void *obj_6e0;
        s32 mode_6e0;
    } u;
    void *buf_6e4;
    s32 pad6e8;
    s32 flag_6ec;
    u32 max_date_6f0;
    u16 scores_6f4[0x3e];
    u8 year0_770;
    u8 year1_771;
    u8 month0_772;
    u8 month1_773;
    s32 ypos_774[0x3e];
    s32 pad86c;
    s32 game_idx_870;
    s32 scale_type_874;
    u8 pad878[0x1f0];
    Canvas36 *canvas_a68;
    Canvas36 *canvas_a6c;
} GraphObj;

extern s32 GXi_DmaId;
extern SaveDataBuf *g_ProfileMetaSaves[4];
extern SaveDataBuf *g_SignatureSaves[4];
extern void *g_AppMode;
extern s32 g_CurSceneId;

extern void GXS_LoadBG1Char(void *src, s32 dst, s32 sz);
extern void GX_LoadBG1Char(void *src, s32 dst, s32 sz);
extern void MI_DmaFill32(s32 a0, void *dst, s32 val, s32 sz);
extern void MI_CpuCopy8(void *src, void *dst, s32 sz);
extern void SaveSystem_LoadSlotHistory(s32 slot, void *buf);
extern s32 RecordGraph_CollectMonthlyScores(GraphObj *g, s32 count, DayRecordBlock *entries);
extern s32 RecordGraph_ScoreToY(GraphObj *g, s32 score);
extern void RecordGraph_DrawCurve(GraphObj *g, s32 count, s32 count2);
extern void Gfx_SetSubBg1Offset(s32 a0, s32 a1);
extern void AppHeap_FreeArray(void *p);
extern void AppHeap_FreeObj(void *p);
extern void *AppHeap_AllocArray(u32 sz);
extern void *AppHeap_AllocObj(u32 sz);
extern void Image_ScaleTiled4bpp(void *src, s32 sw, s32 sh, void *dst, s32 dw, s32 dh);
extern void Image_Decompress1bppTo4bpp(void *src, void *dst, s32 sz);
extern int JobWorker_Destroy(void *p);
extern void *JobWorker_Create(void *p);
extern void *DocDialog_Create(void *p, void *a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);

static inline void del_7b76c(void *p) {
    if (p != 0) {
        DocDialog_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

static inline void del_67078(void *p) {
    if (p != 0) {
        Canvas_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

static inline void del_54830(void *p) {
    if (p != 0) {
        JobWorker_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

void RecordGraph_LoadPlayerNameTag(GraphObj *g, s32 slot, s32 idx) {
    u8 *b1 = (u8 *)AppHeap_AllocArray(0x6000);
    u8 *b2 = (u8 *)AppHeap_AllocArray(0x6000);
    if (g_ProfileSlotExists[slot] != 0) {
        s32 i;
        MI_DmaFill32(GXi_DmaId, b2, 0, 0x6000);
        Image_Decompress1bppTo4bpp(g_SignatureSaves[slot]->buf, b1, 0x6000);
        for (i = 0; i < 0x16; i++) {
            MI_CpuCopy8(b1 + 0x5a0 + i * 0x400, b2 + i * 0x400, 0x100);
        }
        Image_ScaleTiled4bpp(b2, 0x100, 0xc0, b1, 0x80, 0x60);
        { s32 off = idx * 0xa0; s32 j; for (j = 0; j < 0xc; j++) { void *src = b1 + j * 0x400; void *dst = (g->u.mode_6e0 == 2) ? (void *)(HW_DB_OBJ_VRAM_U8 + j * 0x400 + off) : (void *)(HW_OBJ_VRAM_U8 + j * 0x400 + off); MI_CpuCopy8(src, dst, 0x80); } }
    }
    AppHeap_FreeArray(b1);
    AppHeap_FreeArray(b2);
}

GraphObj *SignatureEntry_Create(GraphObj *g) {
    void *p;
    SpriteGroup_Construct(g);
    TouchBtnMgr_Construct(g->sub_290);
    p = AppHeap_AllocObj(0x101b4);
    if (p != 0) {
        p = Canvas_Create(p);
    }
    g->obj_6dc = p;
    p = AppHeap_AllocObj(0xd8);
    if (p != 0) {
        p = JobWorker_Create(p);
    }
    g->u.obj_6e0 = p;
    if (g_CurSceneId == SCENE_SIGNATURE_ENTRY) {
        p = AppHeap_AllocObj(0x860);
        if (p != 0) {
            p = DocDialog_Create(p, g_AppMode, 0xb, 0, 4, 1, 0, 1, 1);
        }
        g->obj_6d8 = p;
    } else {
        p = AppHeap_AllocObj(0x860);
        if (p != 0) {
            p = DocDialog_Create(p, g_AppMode, 0x15, 0, 4, 1, 0, 1, 1);
        }
        g->obj_6d8 = p;
    }
    g->buf_6e4 = AppHeap_AllocArray(0x6000);
    return g;
}

GraphObj *SignatureEntry_Destroy(GraphObj *g) {
    del_7b76c(g->obj_6d8);
    del_67078(g->obj_6dc);
    AppHeap_FreeArray(g->buf_6e4);
    if (g->u.obj_6e0 != 0) {
        del_54830(g->u.obj_6e0);
    }
    SpriteGroup_UnloadSlot(g, 1, 0);
    SpriteGroup_UnloadSlot(g, 1, 1);
    TouchBtnMgr_Destroy(g->sub_290);
    SpriteGroup_Destroy(g);
    return g;
}