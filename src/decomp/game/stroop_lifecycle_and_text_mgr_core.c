#include "sdk/nitro.h"
#include "game/text_engine.h"
#include "game/ui_framework.h"
#include "portable_types.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;


extern char data_020cf9ac[];
extern char data_020cf9b0[];
extern char data_020cf9d4[];
extern char data_020cf9ec[];

extern void Str_Snprintf(char *dst, s32 cap, const char *fmt, ...);
extern int MicRec_Destroy(void *p);
extern void *MicRec_Create(void *p, s32 a1);
extern void FileLoader_ReadToBuffer(const char *path, void *dst, u32 sz, s32 a3);
extern s32 Math_InRange(s32 v, s32 lo, s32 hi);
extern s32 Math_AbsInt(s32 id);
extern s32 TextMgr_GetWindow(TextMgr *m, TextBox **out, s32 a2, s32 a3);
extern const void *Bmg_GetMessage(void *tbl, s32 id);
extern int Bmg_Destroy(void *tbl);
extern void *Bmg_Create(void *tbl, void *data);
extern void TextBox_AllocWordBoxes(TextBox *w, s32 a1);
extern void TextBox_SetFont(TextBox *w, TextFontContext *f);
extern void TextBox_SetCursorOffset(TextBox *w, s32 x, s32 y);
extern void TextBox_SetRect(TextBox *w, s32 a1, s32 a2, s32 a3, s32 a4);
extern void TextBox_Clear(TextBox *w);
extern int TextBox_DrawChar(TextBox *w, s32 a1, s32 a2, s32 a3, s32 a4);
extern int TextBox_RenderText(TextBox *w, s32 a1, s32 a2, s32 a3, s32 a4);
extern int TextBox_Destroy(TextBox *w);
extern TextBox *TextBox_Create(TextBox *w, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8, s32 a9, s32 a10, TextFontContext *f, s32 a12, s32 a13, s32 a14);

static inline void del_5383c(void *p) {
    if (p != 0) {
        MicRec_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

static inline void del_84da4(TextBox *p) {
    if (p != 0) {
        TextBox_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

static inline void set_2c(TextBox *w, s32 a) {
    w->f2c = a ? 8 : 0;
}

static inline void del_83648(void *p) {
    if (p != 0) {
        Bmg_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

void TextMgr_ClearWindow(TextMgr *m, s32 is_main, s32 is_bg) {
    TextBox *w;
    if (TextMgr_GetWindow(m, &w, is_main, is_bg) != 0) {
        TextBox_Clear(w);
    }
}

void TextMgr_ClearRect(TextMgr *m, s32 is_main, s32 a2, s32 a3, s32 a4, s32 a5, s32 is_bg) {
    TextBox *w;
    if (TextMgr_GetWindow(m, &w, is_main, is_bg) != 0) {
        TextCharCanvas *sub = &w->canvas;
        sub->clearAreaFn(sub, 0, a2, a3, a4, a5);
    }
}

void TextMgr_SetDrawRect(TextMgr *m, s32 is_main, s32 a2, s32 a3, s32 a4, s32 a5, s32 is_bg) {
    TextBox *w;
    if (TextMgr_GetWindow(m, &w, is_main, is_bg) != 0) {
        TextBox_SetRect(w, a2, a3, a4, a5);
    }
}

void TextMgr_SetLineSpacing(TextMgr *m, s32 is_main, s32 val, s32 is_bg) {
    TextBox *w;
    if (TextMgr_GetWindow(m, &w, is_main, is_bg) != 0) {
        w->lineSpacing = val;
    }
}

void TextMgr_SetStringTag(TextMgr *m, s32 idx, const char *str) {
    if (str != 0) {
        m->tags[idx] = str;
    }
}

void TextMgr_SetIntTag(TextMgr *m, s32 idx, s32 val) {
    s32 i;
    for (i = 0; i < 16; i++) {
        m->tagBufs[idx][i] = 0;
    }
    Str_Snprintf(m->tagBufs[idx], 16, data_020cf9ac, val);
    m->tags[idx] = m->tagBufs[idx];
}

s32 TextMgr_GetRenderedLineCount(TextMgr *m, s32 is_main) {
    TextBox *w;
    if (TextMgr_GetWindow(m, &w, is_main, 1) != 0) {
        return w->lineCount;
    }
    return 0;
}

void TextMgr_AllocWordBoxes(TextMgr *m, s32 is_main, s32 a2) {
    TextBox *w;
    if (TextMgr_GetWindow(m, &w, is_main, 1) != 0) {
        TextBox_AllocWordBoxes(w, a2);
    }
}

s32 TextMgr_GetWordBoxes(TextMgr *m, s32 is_main, s32 *out) {
    TextBox *w;
    if (TextMgr_GetWindow(m, &w, is_main, 1) != 0) {
        TextBox *p = w;
        *out = (s32)(uptr)p->wordBoxes;
        return p->wordBoxCount;
    }
    return 0;
}

s32 TextMgr_GetWindow(TextMgr *m, TextBox **out, s32 is_main, s32 is_bg) {
    if (is_bg != 0) {
        *out = (is_main != 0) ? m->mainBgWin : m->subBgWin;
        return (is_main != 0) ? m->hasMainBgWin : m->hasSubBgWin;
    } else {
        *out = (is_main != 0) ? m->mainObjWin : m->subObjWin;
        return (is_main != 0) ? m->hasMainObjWin : m->hasSubObjWin;
    }
}

AppUiObj *Stroop_Create(AppUiObj *self) {
    void *p;
    SpriteGroup_Construct(self);
    TouchBtnMgr_Construct(self->sub_290);
    p = AppHeap_AllocObj(0x44);
    if (p != 0) {
        p = MicRec_Create(p, 0);
    }
    self->obj_72c = p;
    return self;
}

AppUiObj *Stroop_Destroy(AppUiObj *self) {
    if (self->obj_72c != 0) {
        del_5383c(self->obj_72c);
        self->obj_72c = 0;
    }
    SpriteGroup_UnloadSlot(self, 0, 0);
    SpriteGroup_UnloadSlot(self, 1, 0);
    TouchBtnMgr_Destroy(self->sub_290);
    SpriteGroup_Destroy(self);
    return self;
}
