#include "game/doc_dialog.h"
#include "game/save_system.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "sdk/nitro.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u8 pad0[0x109f4];
    void *f109f4[1];
} Obj7895C;

typedef struct {
    u8 pad0[0x290];
    u8 btn_mgr[0x410];
    u8 pad6a0[0x2c];
    s32 f6cc;
    u8 pad6d0[0x9c];
    void *f76c;
    u8 pad770[0x14];
    DocDialog *f784;
    u8 *f788;
} Obj763A8;

extern void *RecordGraph_Destroy(void *s);
extern void Calendar_FreeGlobal(void);
extern s32 Image_Compress4bppTo1bpp(const void *input, void *output, s32 size, s32 maximum);
extern DrawingSave *DrawingSave_Create(DrawingSave *obj);
extern s32 DrawingSave_Write(DrawingSave *obj, s32 slot, s32 idx);
extern DrawingSave *DrawingSave_Destroy(DrawingSave *obj);

void DrawingQuiz_ClearCanvas(u8 *s) {
    Canvas_Clear(s + 0x6d4, 0);
}

void DrawingQuiz_SaveDrawing(Obj7895C *s, s32 idx) {
    void *buf = AppHeap_AllocArray(0x6000);
    s32 sz = Image_Compress4bppTo1bpp(s->f109f4[idx], buf, 0x6000, 0xbfb);
    if (sz < 0xbfc) {
        DrawingSave *obj = (DrawingSave *)AppHeap_AllocObj(4);
        if (obj != 0) {
            obj = DrawingSave_Create(obj);
        }
        MI_CpuCopy8(buf, obj->buf, (u32)sz);
        DrawingSave_Write(obj, g_ActiveSaveSlot, idx);
        if (obj != 0) {
            DrawingSave_Destroy(obj);
            AppHeap_FreeObj(obj);
        }
    }
    AppHeap_FreeArray(buf);
}

Obj763A8 *GameSelect_Create(Obj763A8 *s) {
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->btn_mgr);
    s->f76c = 0;
    s->f784 = 0;
    s->f788 = 0;
    return s;
}

Obj763A8 *TrainingMenu_Destroy(Obj763A8 *s) {
    if (s->f76c != 0) {
        void *p = s->f76c;
        if (p != 0) {
            RecordGraph_Destroy(p);
            AppHeap_FreeObj(p);
        }
    }
    if (s->f784 != 0) {
        DocDialog *p = s->f784;
        if (p != 0) {
            DocDialog_Destroy(p);
            AppHeap_FreeObj(p);
        }
    }
    if (s->f788 != 0) {
        AppHeap_Free(s->f788);
    }
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    if (s->f6cc != 0x18) {
        Calendar_FreeGlobal();
    }
    TouchBtnMgr_Destroy(s->btn_mgr);
    SpriteGroup_Destroy(s);
    return s;
}
