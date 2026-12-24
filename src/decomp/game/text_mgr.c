#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/text_engine.h"
#include "game/ui_framework.h"
#include "game/engine.h"
#include "portable_types.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;
typedef int BOOL;

typedef struct Obj6B {
    u8 pad0[0x250];
    void *f250;
    s32 f254;
    s32 f258;
    s32 f25c;
    s32 pad260[2];
    s32 f268;
    u8 pad26c[0x24];
    u8 sub_290[0x420];
    s32 f6b0;
    s32 f6b4;
    s32 f6b8;
    s32 f6bc;
    s32 f6c0;
    s32 f6c4;
    s32 pad6c8;
    TextMgr *f6cc;
    s32 f6d0;
    s32 f6d4;
} Obj6B;

extern const char data_020cfa08[];
extern const char data_020cfa24[];
extern const char data_020cfa40[];
extern const char data_020cfa5c[];
extern void FileLoader_ReadToBuffer(const char *path, void *dst, u32 sz, s32 a3);
TextMgr *TextMgr_Create(TextMgr *m, s32 a1, s32 a2, s32 a3, s32 b1, s32 b2, s32 b3, s32 c1, s32 c2, const char *path);
void SpeedCount_RenderSprites(Obj6B *o);
extern TextBox *TextBox_Create(TextBox *w, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8, s32 a9, s32 a10, TextFontContext *f, s32 a12, s32 a13, s32 a14);
extern char data_020cf9ac[];
extern char data_020cf9b0[];
extern char data_020cf9d4[];
extern char data_020cf9ec[];
extern void Str_Snprintf(char *dst, s32 cap, const char *fmt, ...);
extern int MicRec_Destroy(void *p);
extern void *MicRec_Create(void *p, s32 a1);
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

/* --- text_mgr_create_and_speed_count.c --- */
void SpeedCount_Update(Obj6B *o) {
    s32 touch = TouchBtnMgr_Update(o->sub_290);
    SpeedCount_RenderSprites(o);
    switch (o->f6b4) {
    case 0:
        if (o->f6b8 == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = g_FadeNextMode;
                g_FadeDirection = 1;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            if ((g_FadeMode ? 0 : 1) != 0) {
                o->f6b4++;
                o->f6b8 = -1;
                o->f6bc = 0;
                o->f6c0 = 0;
            }
        }
        break;
    case 1:
        if (TouchBtnMgr_IsTriggered(o->sub_290) != 0 && touch == 0 && o->f6b8 > 900) {
            o->f6d0 = o->f6b8;
            o->f6c4 = touch;
            o->f6d4 = 1;
            o->f6b4++;
            o->f6b8 = -1;
            o->f6bc = 0;
            o->f6c0 = 0;
            Audio_PlaySeq(8);
        }
        break;
    case 2:
        if (o->f6b8 >= 110) {
            if (g_FadeMode == 0) {
                g_FadeMode = 3;
                g_FadeDirection = 0;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
            o->f6b4++;
            o->f6b8 = -1;
            o->f6bc = 0;
            o->f6c0 = 0;
        }
        break;
    case 3:
        if ((g_FadeMode ? 0 : 1) != 0) {
            g_LastResultFrames = Math_MinInt(o->f6d0, 0x8c9f);
            g_NextSceneId = SCENE_RESULT;
        }
        break;
    }
    o->f6b8++;
}

void SpeedCount_RenderSprites(Obj6B *o) {
    s32 t, v;
    if (o->f6c4 == 0) {
        t = (o->f6d4 != 0) ? 1 : 2;
    } else {
        t = 0;
    }
    SpriteGroup_SelectSprite(o, 1, 0, t);
    o->f258 = 0x80000;
    o->f25c = 0x60000;
    v = (o->f6c4 == 0);
    o->f268 = v;
    if (v != 0) {
        NNS_G2dSetCellAnimationCurrentFrame(o->f250, 0x1000);
    }
    SpriteGroup_SubmitSprite(o);
    SpriteGroup_FlushPanel(o, 1);
}

TextMgr *TextMgr_Create(TextMgr *m, s32 a1, s32 a2, s32 a3, s32 b1, s32 b2, s32 b3, s32 c1, s32 c2, const char *path) {
    u32 sz;
    m->fontObj0 = (TextFontContext *)AppHeap_AllocObj(0xc);
    sz = (FileLoader_GetUncompressedSize(path) + 3) & ~3;
    m->fontBuf0 = AppHeap_Alloc(sz, 0);
    FileLoader_ReadToBuffer(path, m->fontBuf0, sz, 0);
    NNS_G2dFontInitAuto(m->fontObj0, m->fontBuf0);
    m->fontObj1 = 0;
    m->fontBuf1 = 0;
    m->mainBgWin = 0;
    m->subBgWin = 0;
    m->mainObjWin = 0;
    m->subObjWin = 0;
    if (a2 != 0) {
        TextBox *w = (TextBox *)AppHeap_AllocObj(0xe4);
        if (w != 0) {
            w = TextBox_Create(w, 0, 0, 0, 0x100, 0xc0, c2, c1, a1, a2, a3, m->fontObj0, 0, 0, 0);
        }
        m->mainBgWin = w;
        m->mainBgWin->tagPtrs = (const signed char **)m->tags;
        FileLoader_LoadWithCallback(data_020cfa08, GX_LoadBGPltt, 0, a3 << 5, 0x10);
        FileLoader_LoadWithCallback(data_020cfa24, GX_LoadBGPltt, 0, (a3 << 5) + 0x10, 0x10);
        m->mainBgPal = a3;
        m->hasMainBgWin = 1;
    }
    if (b2 != 0) {
        TextBox *w = (TextBox *)AppHeap_AllocObj(0xe4);
        if (w != 0) {
            w = TextBox_Create(w, 0, 0, 0, 0x100, 0xc0, c2, c1, b1, b2, b3, m->fontObj0, 0, 0, 0);
        }
        m->subBgWin = w;
        m->subBgWin->tagPtrs = (const signed char **)m->tags;
        FileLoader_LoadWithCallback(data_020cfa40, GXS_LoadBGPltt, 0, b3 << 5, 0x10);
        FileLoader_LoadWithCallback(data_020cfa5c, GXS_LoadBGPltt, 0, (b3 << 5) + 0x10, 0x10);
        m->subBgPal = b3;
        m->hasSubBgWin = 1;
    }
    m->hasMainObjWin = 0;
    m->hasSubObjWin = 0;
    m->msgTbl = 0;
    return m;
}

/* --- text_mgr_draw_and_fonts.c --- */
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

TextMgr *TextMgr_Destroy(TextMgr *m) {
    if (m->fontObj0 != 0) AppHeap_FreeObj(m->fontObj0);
    if (m->fontBuf0 != 0) AppHeap_Free(m->fontBuf0);
    if (m->fontObj1 != 0) AppHeap_FreeObj(m->fontObj1);
    if (m->fontBuf1 != 0) AppHeap_Free(m->fontBuf1);
    if (m->mainBgWin != 0) del_84da4(m->mainBgWin);
    if (m->subBgWin != 0) del_84da4(m->subBgWin);
    if (m->mainObjWin != 0) del_84da4(m->mainObjWin);
    if (m->subObjWin != 0) del_84da4(m->subObjWin);
    if (m->msgTbl != 0) del_83648(m->msgTbl);
    return m;
}

void TextMgr_ReplaceFont(TextMgr *m, const char *path) {
    u32 sz;
    AppHeap_Free(m->fontBuf0);
    sz = (FileLoader_GetUncompressedSize(path) + 3) & ~3u;
    m->fontBuf0 = AppHeap_Alloc(sz, 0);
    FileLoader_ReadToBuffer(path, m->fontBuf0, sz, 0);
    NNS_G2dFontInitAuto(m->fontObj0, m->fontBuf0);
    if (m->hasMainBgWin != 0) {
        TextBox_SetFont(m->mainBgWin, m->fontObj0);
    }
    if (m->hasSubBgWin != 0) {
        TextBox_SetFont(m->subBgWin, m->fontObj0);
    }
    if (m->hasMainObjWin != 0) {
        TextBox_SetFont(m->mainObjWin, m->fontObj0);
    }
    if (m->hasSubObjWin != 0) {
        TextBox_SetFont(m->subObjWin, m->fontObj0);
    }
}

void TextMgr_LoadFont(TextMgr *m, s32 is_alt, const char *path) {
    TextFontContext *old_f = (is_alt != 0) ? m->fontObj1 : m->fontObj0;
    void *old_b = (is_alt != 0) ? m->fontBuf1 : m->fontBuf0;
    TextFontContext *new_f;
    u32 sz;
    void *new_b;
    if (old_f != 0) {
        AppHeap_FreeObj(old_f);
    }
    if (old_b != 0) {
        AppHeap_Free(old_b);
    }
    new_f = (TextFontContext *)AppHeap_AllocObj(0xc);
    sz = (FileLoader_GetUncompressedSize(path) + 3) & ~3u;
    new_b = AppHeap_Alloc(sz, -4);
    FileLoader_ReadToBuffer(path, new_b, sz, 0);
    NNS_G2dFontInitAuto(new_f, new_b);
    if (is_alt != 0) {
        m->fontObj1 = new_f;
        m->fontBuf1 = new_b;
    } else {
        m->fontObj0 = new_f;
        m->fontBuf0 = new_b;
    }
}

void TextMgr_SetWindowFont(TextMgr *m, s32 is_main, s32 is_alt, s32 is_bg) {
    TextFontContext *f = (is_alt != 0) ? m->fontObj1 : m->fontObj0;
    TextBox *w;
    if (f == 0) {
        return;
    }
    if (TextMgr_GetWindow(m, &w, is_main, is_bg) != 0) {
        TextBox_SetFont(w, f);
    }
}

void TextMgr_LoadPalette(s32 is_main, s32 pal_idx, s32 has_red, s32 mode, s32 is_bg) {
    if (Math_InRange(pal_idx, 0, 15) == 0) {
        return;
    }
    if (mode == 4) {
        u16 *base;
        if (is_bg != 0) {
            base = (is_main != 0) ? HW_BG_PLTT_U16 : HW_DB_BG_PLTT_U16;
        } else {
            base = (is_main != 0) ? HW_OBJ_PLTT_U16 : HW_DB_OBJ_PLTT_U16;
        }
        base += pal_idx * 16;
        base[5] = 0x56b5;
        base[6] = 0x2d6b;
        base[7] = 0;
        if (has_red != 0) {
            base[13] = 0x56bf;
            base[14] = 0x2d7f;
            base[15] = 0x1f;
        }
    } else {
        const char *path = (mode == 16) ? data_020cf9d4 : data_020cf9ec;
        void (*loader)(const void *, u32, u32);
        if (is_bg != 0) {
            loader = (is_main != 0) ? GX_LoadBGPltt : GXS_LoadBGPltt;
        } else {
            loader = (is_main != 0) ? GX_LoadOBJPltt : GXS_LoadOBJPltt;
        }
        FileLoader_LoadWithCallback(path, loader, 0, pal_idx * 32, 32);
        if (has_red == 0) {
            FileLoader_LoadWithCallback(path, loader, 0, pal_idx * 32 + 16, 16);
        }
    }
}

void TextMgr_InitObjWindow(TextMgr *m, s32 is_main, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6) {
    TextBox *w;
    if (((is_main != 0) ? m->hasMainObjWin : m->hasSubObjWin) != 0) {
        return;
    }
    w = (TextBox *)AppHeap_AllocObj(0xe4);
    if (w != 0) {
        w = TextBox_Create(w, 0, 0, 0, a3 * 8, a4 * 8, a6, a5, a2, 0, 0, m->fontObj0, 0, 0, 0);
    }
    w->tagPtrs = (const signed char **)m->tags;
    if (is_main != 0) {
        m->hasMainObjWin = 1;
        m->mainObjWin = w;
    } else {
        m->hasSubObjWin = 1;
        m->subObjWin = w;
    }
}

void TextMgr_DrawString(TextMgr *m, s32 is_main, const void *str, s32 x, s32 y, s32 a5, s32 is_bg, s32 flags, s32 cx, s32 cy) {
    TextBox *w;
    if (TextMgr_GetWindow(m, &w, is_main, is_bg) == 0) {
        return;
    }
    {
        TextBox *p = w;
        p->start = str;
        p->cursor = str;
    }
    TextBox_SetCursorOffset(w, x, y);
    set_2c(w, a5);
    if (flags & 6) {
        u8 h;
        TextMgr_DrawString(m, is_main, str, x, y, a5, is_bg, 0, 0x60, 0x80);
        h = m->fontObj0->header->glyphs->lineH;
        if (flags & 4) {
            x += cy - (h + (m->lastX + x)) / 2;
        }
        if (flags & 2) {
            y += cx - (y + w->maxY) / 2;
        }
        TextMgr_DrawString(m, is_main, str, x, y, a5, is_bg, 1, 0x60, 0x80);
    } else {
        TextBox_RenderText(w, -1, 1, 1, flags & 1);
    }
    {
        TextBox *p = w;
        m->lastX = p->curX;
        m->lastY = p->curY;
    }
}

void TextMgr_DrawChar(TextMgr *m, s32 is_main, s32 a2, s32 a3, s32 a4, s32 is_bg) {
    TextBox *w;
    if (TextMgr_GetWindow(m, &w, is_main, is_bg) != 0) {
        TextBox_DrawChar(w, a2, a3, a4, 0);
    }
}

const void *TextMgr_DrawMessageById(TextMgr *m, s32 is_main, s32 msg_id, s32 x, s32 y, s32 a5, s32 a6, s32 flags, s32 a8, s32 a9) {
    if (m->msgTbl == 0) {
        void *p = AppHeap_AllocObj(0x14);
        if (p != 0) {
            p = Bmg_Create(p, Locale_FormatAssetPath(data_020cf9b0, -1));
        }
        m->msgTbl = p;
    }
    if (msg_id >= 0) {
        TextMgr_DrawString(m, is_main, Bmg_GetMessage(m->msgTbl, msg_id), x, y, a5, a6, flags, a8, a9);
    }
    return Bmg_GetMessage(m->msgTbl, Math_AbsInt(msg_id));
}

/* --- text_mgr_count_lines.c --- */
s32 TextMgr_CountLines(void *unused, const s8 *s) {
    s32 lines = 0;
    while (1) {
        if (*s == '\n') {
            lines++;
        } else if (*s == 0x1a) {
            s += s[1] - 1;
        } else if (*s == 0) {
            break;
        }
        s++;
    }
    return lines;
}
