#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/drawing_quiz.h"
#include "game/ui_framework.h"
#include "game/save_system.h"
#include "game/doc_dialog.h"
extern "C" {
typedef unsigned char u8;
typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;


typedef void (*LoaderCb)(const void *, u32, u32);

extern void Gfx_ResetDisplayMode(s32 a);
extern void Fade_SetBlank(s32 screens);
extern void *AppHeap_AllocObj(u32 sz);
extern DocDialog *DocDialog_Create(DocDialog *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern TextMgr *TextMgr_Create(TextMgr *m, void *a1, void *a2, s32 a3, s32 b1, s32 b2, s32 b3, s32 c1, s32 c2, const char *path);
extern void *AppHeap_AllocArray(u32 sz);
extern void Gfx_LoadSubBg0Scr(const void *src, u32 off, u32 size);
extern void AppHeap_FreeArray(void *p);
extern void FileLoader_LoadWithCallback(const char *input, LoaderCb callback, u32 offset, u32 argument, u32 count);
extern const char *Locale_FormatAssetPath(const char *format, s32 arg);
extern void MenuBg_LoadHeaderBelt(LoaderCb cb0, u32 off0, LoaderCb cb1, u32 off1, int idx, int col, LoaderCb cb2, int mode, int flag);
extern void *AppHeap_Alloc(u32 size, int alignment);
extern void Gfx_LoadMainBg3Scr(const void *src, u32 off, u32 size);
extern void AppHeap_Free(void *p);
extern void Rng_Init(u32 seed);
extern int Math_ClampInt(int value, int low, int high);
extern void Str_Snprintf(char *buf, int len, const char *fmt, ...);
extern void FileLoader_ReadToBuffer(const char *input, void *destination, u32 count, s32 arg);
extern void DrawingQuiz_ClearCanvas(DrawingQuizScene *s);
extern void Gfx_SetMainBg3Offset(int x, int y);

extern void Gfx_LoadSubBg1Scr(const void *src, u32 off, u32 size);
extern void Gfx_LoadSubBg2Scr(const void *src, u32 off, u32 size);
extern void Gfx_LoadSubBg3Scr(const void *src, u32 off, u32 size);

extern s32 g_AppMode;
extern const char data_020d1080[];
extern const char data_020d10a0[];
extern const char data_020d10bc[];
extern const char data_020d10dc[];
extern const char data_020d10fc[];
extern const char data_020d1118[];
extern const char data_020d113c[];
extern u32 GXi_DmaId;
extern const char data_020d1160[];
extern const char data_020d117c[];
extern const char data_020d1198[];
extern const char data_020d11b8[];
extern const char data_020d11d8[];
extern const char data_020d11f8[];
extern s32 g_PlayMode;
extern const char data_020d1214[];
extern const char data_020d124c[];
extern const char data_020d1230[];
extern const char data_020d1284[];
extern const char data_020d1268[];
extern const s32 data_020c7944[];
extern const char data_020d12a0[];

void DrawingQuiz_InitScene(DrawingQuizScene *s, s32 mode) {
    DocDialog *dlg;
    TextMgr *tm;
    void *buf;
    s32 i;
    char path[0x40];

    s->isPractice = mode;
    Gfx_ResetDisplayMode(3);
    Fade_SetBlank(0);

    if (mode != 0) {
        dlg = (DocDialog *)AppHeap_AllocObj(0x860);
        if (dlg != 0) {
            dlg = DocDialog_Create(dlg, g_AppMode, 0x44, 0, 5, 1, 0, 1, 1);
        }
        s->dialog = dlg;
    } else {
        dlg = (DocDialog *)AppHeap_AllocObj(0x860);
        if (dlg != 0) {
            dlg = DocDialog_Create(dlg, g_AppMode, 0x46, 0, 5, 1, 0, 1, 1);
        }
        s->dialog = dlg;
    }
    DocDialog_Init(s->dialog);

    tm = (TextMgr *)AppHeap_AllocObj(0xf8);
    if (tm != 0) {
        void *p1 = G2_GetBG0CharPtr();
        void *p2 = G2_GetBG0ScrPtr();
        tm = TextMgr_Create(tm, p1, p2, 7, 0, 0, 0, 2, 1, data_020d1080);
    }
    s->textMgr = tm;

    TouchBtnMgr_Reset(s->btnMgr);
    TouchBtnMgr_AddButton(s->btnMgr, 0, 1, 0x18, 0x60, 0x18, 0x60);
    TouchBtnMgr_AddButton(s->btnMgr, 1, 0, 0xe0, 0x80, 0x20, 0x40);
    TouchBtnMgr_AddButton(s->btnMgr, 2, 0, 0xe0, 8, 0x20, 0x40);

    s->nextBtnId = 1;
    s->field_109e4 = 2;
    {
        s32 tmp = s->nextBtnId;
        s->field_6a4 = 0xcf3;
        s->field_6a0 = tmp;
    }
    Canvas_Init(&s->canvas, 2, 1, 0);

    buf = AppHeap_AllocArray(0x800);
    NNS_G2dMapScrToCharText(buf, 0x20, 0x20, 0, 0, 0x20, 0, 0);
    DC_FlushRange(buf, 0x800);
    Gfx_LoadSubBg0Scr(buf, 0, 0x800);
    AppHeap_FreeArray(buf);

    FileLoader_LoadWithCallback(data_020d10a0, GXS_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d10bc, -1), GXS_LoadBG1Char, 0, 0x5000, 0);
    FileLoader_LoadWithCallback(data_020d10dc, Gfx_LoadSubBg1Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020d10fc, GXS_LoadBGPltt, 0, 0, 0);

    MenuBg_LoadHeaderBelt(Gfx_LoadSubBg2Scr, 0, GXS_LoadBG2Char, 0, 0, 1, GXS_LoadBGPltt, g_AppMode, 0);

    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d1118, -1), GXS_LoadBG3Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d113c, -1), Gfx_LoadSubBg3Scr, 0, 0, 0);

    REG_BG0CNT_SUB = (REG_BG0CNT_SUB & ~3) | 1;
    REG_BG1CNT_SUB = (REG_BG1CNT_SUB & ~3) | 2;
    REG_BG2CNT_SUB = (REG_BG2CNT_SUB & ~3) | 3;
    REG_BG3CNT_SUB = (REG_BG3CNT_SUB & ~3);

    buf = AppHeap_Alloc(0x800, 0);
    NNS_G2dMapScrToCharText(buf, 0x20, 0x10, 0, 0, 0x20, 0, 0xf);
    MI_DmaFill32(GXi_DmaId, G2_GetBG3ScrPtr(), 0, 0x800);
    DC_FlushRange(buf, 0x400);
    Gfx_LoadMainBg3Scr(buf, 0, 0x400);
    AppHeap_Free(buf);

    buf = AppHeap_Alloc(0x6000, 0);
    if (SaveSystem_RenderSignatureThumbnail(g_ActiveSaveSlot, buf) == 0) {
        MI_DmaFill32(GXi_DmaId, buf, 0, 0x6000);
    }
    MI_DmaFill32(GXi_DmaId, G2_GetBG3CharPtr(), 0, 0x4000);
    DC_FlushRange(buf, 0x6000);
    GX_LoadBG3Char(buf, 0, 0x4000);
    AppHeap_Free(buf);

    FileLoader_LoadWithCallback(data_020d1160, GX_LoadBGPltt, 0x1e0, 0x1e0, 0x20);
    FileLoader_LoadWithCallback(data_020d117c, GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d1198, -1), GXS_LoadOBJ, 0, 0x5000, 0);
    if (mode != 0) {
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d11b8, -1), GXS_LoadOBJ, 0x1000, 0x7000, 0x1000);
    } else {
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d11d8, -1), GXS_LoadOBJ, 0, 0x7000, 0x1000);
    }
    FileLoader_LoadWithCallback(data_020d11f8, GXS_LoadOBJPltt, 0, 0, 0);
    if (g_PlayMode == PLAY_MODE_SUDOKU) {
        FileLoader_LoadWithCallback(data_020d1214, GXS_LoadOBJPltt, 0x100, 0x180, 0x20);
    }

    SpriteGroup_LoadSlot(s->renderGroup, 1, 0, data_020d1230, data_020d124c);
    SpriteGroup_LoadSlot(s->renderGroup, 1, 1, data_020d1268, data_020d1284);
    SpriteGroup_SetSlotCharOffset(s->renderGroup, 1, 1, 0x380);
    TouchBtnMgr_AttachCanvas(s->btnMgr, &s->canvas);

    s->state = 0;
    s->subTimer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->selBtn = -1;
    s->field_6b0 = 0;
    s->drawIdx = 0;
    s->reviewIdx = 0;
    s->drawTimer = 0;
    s->showClearBtn = 0;
    s->themeOffset = g_DrawingQuizTopicIdx * 3;
    Rng_Init(0x74f);

    for (i = 0; i < 0x51; i++) {
        s->themeIds[i] = -1;
    }
    for (i = 0; i < 0x51; i++) {
        s->themeIds[i] = data_020c7944[i] - 1;
    }
    for (i = 0; i < 3; i++) {
        s->selectedIds[i] = s->themeIds[s->themeOffset + i];
    }

    for (i = 0; i < 3; i++) {
        s->drawBufs[i] = AppHeap_Alloc(0x8000, 0);
        s->refBufs[i] = AppHeap_Alloc(0x8000, 0);
        Str_Snprintf(path, 0x40, data_020d12a0, Math_ClampInt(s->selectedIds[i] + 1, 1, 0x51));
        FileLoader_ReadToBuffer(path, s->refBufs[i], 0x2800, 0);
    }

    DrawingQuiz_ClearCanvas(s);
    Gfx_SetMainBg3Offset(0x29, 0xd8);
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1400;
}
}
