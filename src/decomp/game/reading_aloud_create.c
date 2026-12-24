#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/text_engine.h"
#include "game/minigame_scenes.h"
#include "game/engine.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;
typedef enum { SCROLL_DIR_0 = 0, SCROLL_DIR_1 = 1 } ScrollDir;


#ifdef __cplusplus
extern "C" {
#endif

extern void *Bmg_Create(void *bmg, const char *path);
extern void FileLoader_ReadToBuffer(const void *input, void *destination, u32 count, s32 offset);
extern u8 *Bmg_GetMessage(void *bmg, u32 id);
extern TextBox *TextBox_Create(TextBox *s, u8 *text, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6, u32 a7, void *a8, void *a9, u32 a10, void *a11, u32 a12, u32 a13, u32 a14);
extern s32 TextBox_RenderText(TextBox *tb, s32 maxChars, s32 skipLeadingNewlines, s32 advanceOnNewline, s32 drawFlag);

extern u32 data_020d1e94;
extern s32 g_ReadingPassageIdx;
extern u32 data_020d1eb4;
extern u32 data_020d1ecc;
extern u32 data_020d1ee4;

ReadingAloudScene *ReadingAloud_Create(ReadingAloudScene *self, s32 msgId, s32 mode, s32 arg3, s32 arg4, s32 arg5) {
    const void *fontPath;
    u32 fontSize;
    void *tmp;
    s32 i;

    SpriteGroup_Construct(self);
    TouchBtnMgr_Construct(self->btnMgr);
    Gfx_ResetDisplayMode(3);

    {
        void *bmg = AppHeap_AllocObj(0x14);
        if (bmg != 0) {
            bmg = Bmg_Create(bmg, Locale_FormatAssetPath(&data_020d1e94, -1));
        }
        self->bmg = bmg;
    }

    if (g_CurSceneId == SCENE_READING_ALOUD_ALT || g_CurSceneId == SCENE_READING_PREVIEW) {
        mode = 1;
        arg4 = 0;
        self->hasBgm = 1;
        msgId = 0x78;
    } else {
        msgId = g_ReadingPassageIdx * 2;
        if (mode == 0) {
            msgId += 1;
        }
        self->hasBgm = 0;
    }

    fontPath = (mode == 1) ? (const void *)&data_020d1eb4 : (const void *)&data_020d1ecc;
    self->fontObj = AppHeap_AllocObj(0xc);
    fontSize = (FileLoader_GetUncompressedSize(fontPath) + 3) & ~3;
    self->fontBuf = AppHeap_Alloc(fontSize, 4);
    FileLoader_ReadToBuffer(fontPath, self->fontBuf, fontSize, 0);
    NNS_G2dFontInitAuto(self->fontObj, self->fontBuf);

    {
        void *canvas = AppHeap_AllocObj(0x101b4);
        if (canvas != 0) {
            canvas = Canvas_Create(canvas);
        }
        self->canvasMain = canvas;
    }
    Canvas_Init(self->canvasMain, 1, 1, 0);
    Canvas_AddDrawRect(self->canvasMain, 0, 0, 0x100, 0xc0);

    {
        void *canvas = AppHeap_AllocObj(0x101b4);
        if (canvas != 0) {
            canvas = Canvas_Create(canvas);
        }
        self->canvasSub = canvas;
    }
    Canvas_Init(self->canvasSub, 1, 1, 0);
    Canvas_AddDrawRect(self->canvasSub, 0, 0, 0x100, 0xc0);

    tmp = AppHeap_Alloc(0x800, 0);
    NNS_G2dMapScrToCharText(tmp, 0x20, 0x20, 0, 0, 0x20, 0, 2);
    DC_FlushRange(tmp, 0x800);
    Gfx_LoadMainBg1Scr(tmp, 0, 0x800);
    Gfx_LoadSubBg1Scr(tmp, 0, 0x800);
    AppHeap_Free(tmp);

    self->curPage = 0;
    self->lastPage = -1;
    self->pages[self->curPage] = Bmg_GetMessage(self->bmg, msgId);

    {
        TextBox *scroll = (TextBox *)AppHeap_AllocObj(0xe4);
        if (scroll != 0) {
            scroll = TextBox_Create(
                scroll,
                self->pages[self->curPage],
                0,
                8,
                0xdc,
                (msgId == 0x78) ? 0xb4 : 0xb0,
                1,
                6,
                G2_GetBG0CharPtr(),
                G2_GetBG0ScrPtr(),
                1,
                self->fontObj,
                (arg3 != 0) ? SCROLL_DIR_0 : SCROLL_DIR_1,
                0,
                1
            );
        }
        self->scrollMain = scroll;
    }
    self->scrollMain->underlineCanvas = self->canvasMain;
    if (TextBox_RenderText(self->scrollMain, -1, 1, self->hasBgm, 1) == 2) {
        self->lastPage = self->curPage;
    }

    {
        TextBox *scroll = (TextBox *)AppHeap_AllocObj(0xe4);
        if (scroll != 0) {
            u8 *curText = (u8 *)self->scrollMain->cursor;
            scroll = TextBox_Create(
                scroll,
                curText,
                0,
                8,
                0xdc,
                (msgId == 0x78) ? 0xb4 : 0xb0,
                1,
                6,
                G2S_GetBG0CharPtr(),
                G2S_GetBG0ScrPtr(),
                1,
                self->fontObj,
                (arg3 != 0) ? SCROLL_DIR_0 : SCROLL_DIR_1,
                0,
                1
            );
        }
        self->scrollSub = scroll;
    }
    self->scrollSub->underlineCanvas = self->canvasSub;
    if (self->lastPage != self->curPage) {
        if (TextBox_RenderText(self->scrollSub, -1, 1, self->hasBgm, 1) == 2) {
            self->lastPage = self->curPage;
        }
    }

    if (msgId < 0x78) {
        s32 *tbl = (s32 *)AppHeap_Alloc(0x1e0, 0);
        FileLoader_ReadToBuffer(&data_020d1ee4, tbl, 0x1e0, 0);
        self->totalChars = tbl[msgId];
        AppHeap_Free(tbl);
    }

    self->pageChars[self->curPage] = self->scrollMain->charCount + self->scrollSub->charCount;

    for (i = 0; i < 100; i++) {
        self->pageFrames[i] = 0;
    }

    self->checkSpeedCheat = arg4;
    self->isCredits = arg5;

    if (self->hasBgm != 0) {
        Audio_PlaySeq(6);
    }

    return self;
}

#ifdef __cplusplus
}
#endif
