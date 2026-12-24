#include "sdk/nitro.h"
#include "game/ui_framework.h"
#include "game/doc_dialog.h"
#include "game/text_engine.h"
#include "game/menus.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u8 pad0[0x290];
    u8 btnMgr[0x410];
    s32 f_6a0;
    s32 f_6a4;
    s32 f_6a8;
    s32 f_6ac;
    s32 f_6b0;
    s32 f_6b4;
    s32 f_6b8;
    s32 f_6bc;
    s32 f_6c0;
    s32 f_6c4;
    s32 f_6c8;
    void *f_6cc;
    void *f_6d0;
    void *f_6d4;
    s32 f_6d8;
    s32 f_6dc;
    s32 f_6e0;
    s32 f_6e4;
    s32 f_6e8;
} Obj88;

typedef void (*LoaderCb)(const void *src, u32 off, u32 size);

extern void Fade_SetBlank(s32 screens);
extern void Gfx_ResetDisplayMode(s32 a0);
extern void *AppHeap_AllocObj(u32 sz);
extern void *DocDialog_Create(void *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern void *TextMgr_Create(void *m, s32 a1, s32 a2, s32 a3, void *b1, void *b2, s32 b3, s32 c1, s32 c2, const s8 *path);
extern const s8 *Locale_FormatAssetPath(const s8 *format, s32 arg);
extern void FileLoader_LoadWithCallback(const s8 *input, LoaderCb callback, u32 offset, void *argument, u32 count);
extern void Gfx_SetSubBg2Offset(s32 x, s32 y);
extern void Gfx_SetSubBg3Offset(s32 x, s32 y);
extern void *AppHeap_Alloc(u32 size, s32 align);

extern void Gfx_LoadSubBg1Scr(const void *src, u32 off, u32 size);
extern void Gfx_LoadSubBg2Scr(const void *src, u32 off, u32 size);
extern void Gfx_LoadSubBg3Scr(const void *src, u32 off, u32 size);

extern s32 g_AppMode;
extern const s8 data_020d1f08[];
extern const s8 data_020d1f28[];
extern const s8 data_020d1f58[];
extern const s8 data_020d1f78[];
extern const s8 data_020d1fa8[];
extern const s8 data_020d1ff0[];
extern const s8 data_020d1fc4[];
extern const s8 g_SudokuDlSprPath1[];
extern const s8 g_SudokuDlSprPath0[];
extern const s8 g_SudokuDlSubBg2CharPath[];
extern const s8 g_SudokuDlSubBg2ScrPath[];
extern const s8 g_SudokuDlSubBg3CharPath[];
extern const s8 g_SudokuDlSubBg3ScrPath[];
extern const s8 g_SudokuDlSubBgPlttPath[];

static inline void G2S_SetBG0Priority(int priority) {
    REG_BG0CNT_SUB = (u16)((REG_BG0CNT_SUB & ~3) | priority);
}
static inline void G2S_SetBG1Priority(int priority) {
    REG_BG1CNT_SUB = (u16)((REG_BG1CNT_SUB & ~3) | priority);
}
static inline void G2S_SetBG2Priority(int priority) {
    REG_BG2CNT_SUB = (u16)((REG_BG2CNT_SUB & ~3) | priority);
}
static inline void G2S_SetBG3Priority(int priority) {
    REG_BG3CNT_SUB = (u16)((REG_BG3CNT_SUB & ~3) | priority);
}

void SudokuDownload_InitScene(Obj88 *s) {
    void *p;

    Fade_SetBlank(0);
    Gfx_ResetDisplayMode(3);

    p = AppHeap_AllocObj(0x860);
    if (p != 0) {
        p = DocDialog_Create(p, g_AppMode, 0x102, 5, 5, 1, 0, 1, 0);
    }
    s->f_6cc = p;
    DocDialog_Init(s->f_6cc);

    p = AppHeap_AllocObj(0xf8);
    if (p != 0) {
        void *b1 = G2S_GetBG0CharPtr();
        void *b2 = G2S_GetBG0ScrPtr();
        p = TextMgr_Create(p, 0, 0, 0, b1, b2, 0xf, 2, 1, data_020d1f08);
    }
    s->f_6d0 = p;

    TextMgr_LoadPalette(0, 0xf, 1, 8, 1);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d1f28, -1), GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d1f58, -1), GXS_LoadOBJ, 0, (void *)0x7000, 0);
    FileLoader_LoadWithCallback(data_020d1f78, GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020d1fa8, GXS_LoadOBJPltt, 0x120, (void *)0x120, 0xe0);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, data_020d1fc4, data_020d1ff0);
    SpriteGroup_LoadSlot(s, 1, 1, g_SudokuDlSprPath0, g_SudokuDlSprPath1);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);

    MenuBg_LoadHeaderBelt(Gfx_LoadSubBg1Scr, 0, GXS_LoadBG1Char, 0, 0, 2, GXS_LoadBGPltt, g_AppMode, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(g_SudokuDlSubBg2CharPath, -1), GXS_LoadBG2Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(g_SudokuDlSubBg2ScrPath, -1), Gfx_LoadSubBg2Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(g_SudokuDlSubBg3CharPath, -1), GXS_LoadBG3Char, 0, 0, 0);
    FileLoader_LoadWithCallback(g_SudokuDlSubBg3ScrPath, Gfx_LoadSubBg3Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(g_SudokuDlSubBgPlttPath, GXS_LoadBGPltt, 0, 0, 0x20);

    G2S_SetBG0Priority(1);
    G2S_SetBG1Priority(3);
    G2S_SetBG2Priority(0);
    G2S_SetBG3Priority(2);

    Gfx_SetSubBg2Offset(0x10, 0);
    Gfx_SetSubBg3Offset(0x10, 0);

    TouchBtnMgr_Reset(s->btnMgr);
    TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0xe0, 8, 0x20, 0x40);
    TouchBtnMgr_AddButton(s->btnMgr, 1, 0, 0xe0, 0x80, 0x20, 0x40);
    TouchBtnMgr_AddButton(s->btnMgr, 2, 1, 0x58, 0x60, 0x20, 0x54);

    s->f_6a4 = 0xcf3;
    s->f_6a0 = 1;
    s->f_6b4 = 0;
    s->f_6b8 = 0;
    s->f_6bc = 0;
    s->f_6c0 = 0;
    s->f_6c4 = -1;
    s->f_6b0 = 0;

    s->f_6d4 = AppHeap_Alloc(0x800, 0);
    s->f_6e0 = 0;
    s->f_6e4 = 0;
    s->f_6e8 = 0;
    s->f_6d8 = 0;
    s->f_6dc = 0;

    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1200;
}
