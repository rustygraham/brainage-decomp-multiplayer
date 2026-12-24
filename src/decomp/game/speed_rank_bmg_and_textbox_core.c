#include "game/game_ids.h"
#include "portable_types.h"
#include "game/text_engine.h"
#include "game/ui_framework.h"
#include "sdk/nnsys.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x290];
    u8 sub290[0x420];
    int f6b0;
    int f6b4;
    int f6b8;
    int f6bc;
    int f6c0;
    int f6c4;
    int f6c8;
    int f6cc;
    int f6d0;
    int f6d4;
    int f6d8;
    int f6dc;
    int f6e0;
    int f6e4;
} SceneObj;


typedef struct {
    int v[4];
} Int4;

extern const Int4 data_020c7c9c;
extern const Int4 data_020c7c8c;
extern void *GXi_DmaId;

extern void DC_FlushRange(void *buf, u32 size);
extern void MI_DmaFill32(void *src, void *dst, u32 pad, u32 size);
extern void Gfx_CopyBgScrDma(int bg, void *src, void *dst, int off, u32 size);
extern void AppHeap_FreeArray(void *p);
extern void *AppHeap_AllocArray(u32 size);
extern void AppHeap_Free(void *p);
extern void *AppHeap_Alloc(u32 size, int align);
extern void FileLoader_ReadToBuffer(const char *path, void *dst, u32 size, int arg);
extern u32 FileLoader_GetUncompressedSize(const char *path);
extern int Math_ClampInt(int v, int lo, int hi);
extern void SpeedRankAnim_ResetPositions(SceneObj *s);
extern void SpeedRankAnim_UpdateHitbox(SceneObj *s);
extern void SpeedRankAnim_UpdateRocket(SceneObj *s);
extern void SpeedRankAnim_UpdatePlane(SceneObj *s);
extern void SpeedRankAnim_UpdateTrain(SceneObj *s);
extern void SpeedRankAnim_UpdateCar(SceneObj *s);
extern void SpeedRankAnim_UpdateBicycle(SceneObj *s);
extern void SpeedRankAnim_UpdateWalking(SceneObj *s);
extern int TextBox_ReadU16BE(TextBox *tb, int pos);
extern void NNS_G2dCharCanvasInitForOBJ1D(void *canvas, void *charBase, int w, int h, int bpp);

void TextBox_Clear(TextBox *tb) {
    tb->canvas.clearFn(tb->canvas.data, 0);
    tb->curX = (tb->font != 0) ? (tb->rectX + tb->rectW - tb->font->header->glyphs->lineH) : 0;
    tb->curY = tb->originY;
    tb->lineCount = 0;
    tb->charCount = 0;
    tb->wordBoxCount = 0;
    tb->wrapPtr = 0;
    tb->f24 = tb->f20;
    tb->fa8 = 0;
    tb->fa4 = 0;
    tb->fac = 0;
    tb->fb0 = 0;
    tb->fb4 = 0;
    if (tb->underlineCanvas != 0) {
        Canvas_Clear(tb->underlineCanvas, 0);
    }
}

void TextBox_InitSurface(TextBox *tb, u8 *charBase, void *scrDst) {
    if (scrDst != 0) {
        void *tmp;
        Int4 sizes;
        NNS_G2dCharCanvasInitForBG(tb->canvas.data, charBase + 0x20, 0x20, 0x18, 4);
        tmp = AppHeap_Alloc(0x800, 0);
        sizes = data_020c7c8c;
        MI_DmaFill32(GXi_DmaId, scrDst, 0, sizes.v[tb->f3c]);
        NNS_G2dMapScrToCharText(tmp, 0x20, 0x18, 0, 0, 0x20, 1, tb->f28);
        DC_FlushRange(tmp, 0x800);
        Gfx_CopyBgScrDma(tb->f3c, tmp, scrDst, 0, 0x800);
        AppHeap_Free(tmp);
    } else {
        NNS_G2dCharCanvasInitForOBJ1D(tb->canvas.data, charBase, ((tb->rectW + 7) & ~7) / 8, ((tb->rectH + 7) & ~7) / 8, 4);
    }
}

void TextBox_SetRect(TextBox *tb, int x, int y, int w, int h) {
    tb->originX = x;
    tb->rectX = tb->originX;
    tb->originY = y;
    tb->rectY = tb->originY;
    tb->rectW = w;
    tb->rectH = h;
    tb->curX = tb->rectX + tb->rectW - ((tb->font != 0) ? tb->font->header->glyphs->lineH : 0);
    tb->curY = tb->originY;
}

void TextBox_SetCursorOffset(TextBox *tb, int dx, int dy) {
    tb->originX = tb->rectX + dx;
    tb->curX = tb->originX;
    tb->maxY = tb->rectY + dy;
    tb->originY = tb->maxY;
    tb->curY = tb->originY;
}

void TextBox_SetFont(TextBox *tb, TextFontContext *font) {
    Int4 tbl = data_020c7c9c;
    tb->font = font;
    if (font == 0) {
        return;
    }
    tb->f34 = tbl.v[Math_ClampInt(font->header->glyphs->bpp - 1, 0, 3)];
}

void TextBox_AllocWordBoxes(TextBox *tb, int count) {
    if (tb->wordBoxes != 0) {
        AppHeap_FreeArray(tb->wordBoxes);
    }
    tb->wordBoxes = AppHeap_AllocArray(count * 0xc);
    tb->maxWordBoxes = count;
    tb->wordBoxCount = 0;
}

void TextBox_SaveMeasureState(TextBox *tb) {
    tb->savedFa4 = tb->fa4;
    tb->savedFa8 = tb->fa8;
    tb->savedFac = tb->fac;
    tb->savedFb0 = tb->fb0;
    tb->savedFb4 = tb->fb4;
    tb->f30 = tb->f2c;
    if (tb->highlightOut != 0) {
        tb->savedHighlight = *tb->highlightOut;
    }
    tb->savedCurY = tb->curY;
}

void TextBox_RestoreMeasureState(TextBox *tb) {
    tb->fa4 = tb->savedFa4;
    tb->fa8 = tb->savedFa8;
    tb->fac = tb->savedFac;
    tb->fb0 = tb->savedFb0;
    tb->fb4 = tb->savedFb4;
    tb->f2c = tb->f30;
    if (tb->highlightOut != 0) {
        *tb->highlightOut = tb->savedHighlight;
    }
    tb->curY = tb->savedCurY;
}

int TextBox_SkipToPageBreak(TextBox *tb) {
    int ch = TextBox_ReadU16BE(tb, (int)(uptr)tb->cursor);
    while (ch != 9) {
        if ((ch >> 8) == 0) {
            break;
        }
        tb->cursor++;
        ch = TextBox_ReadU16BE(tb, (int)(uptr)tb->cursor);
    }
    if (ch == 9) {
        tb->cursor -= 2;
        return 1;
    }
    return 2;
}

int TextBox_MapTagCmdToArgIndex(void *self, int idx) {
    (void)self;
    switch (idx) {
    case 0: return 0;
    case 1: return 1;
    case 2: return 2;
    case 3: return 3;
    case 4: return 4;
    case 5: return 5;
    case 11: return 6;
    case 12: return 7;
    case 13: return 8;
    default: return 0;
    }
}

BmgFile *Bmg_Create(BmgFile *bmg, const char *path) {
    u32 size = FileLoader_GetUncompressedSize(path);
    BmgChunk *chunk;
    u32 i;
    u32 num;

    bmg->raw = (BmgHeader *)AppHeap_Alloc(size, 4);
    FileLoader_ReadToBuffer(path, bmg->raw, size, 0);

    num = bmg->raw->numChunks;
    chunk = (BmgChunk *)((u8 *)bmg->raw + 0x20);
    for (i = 0; i < num; i++) {
        switch (chunk->magic) {
        case 0x31464e49:
            bmg->inf1 = chunk;
            bmg->offsets = (u32 *)((u8 *)chunk + 0x10);
            break;
        case 0x31544144:
            bmg->dat1 = chunk;
            bmg->dat1Body = (u8 *)chunk + 8;
            break;
        }
        chunk = (BmgChunk *)((u8 *)chunk + chunk->size);
    }
    return bmg;
}

BmgFile *Bmg_Destroy(BmgFile *bmg) {
    AppHeap_Free(bmg->raw);
    return bmg;
}

u8 *Bmg_GetMessage(BmgFile *bmg, u32 id) {
    return bmg->dat1Body + bmg->offsets[id & 0xffff];
}

void *DummyScene_Create(void *self) { return self; }

void DummyScene_Destroy(void *self) { (void)self; }

void DummyScene_Init(void *self) { (void)self; }

void DummyScene_Update(void *self) { (void)self; }

SceneObj *SpeedRankAnim_Create(SceneObj *s) {
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->sub290);
    return s;
}

SceneObj *SpeedRankAnim_Destroy(SceneObj *s) {
    TouchBtnMgr_Destroy(s->sub290);
    SpriteGroup_Destroy(s);
    return s;
}

void SpeedRankAnim_Init(SceneObj *s, int a1, int a2, int a3, int a4) {
    s->f6b4 = 0;
    s->f6b8 = 0;
    s->f6bc = 0;
    s->f6c0 = 0;
    s->f6c4 = -1;
    s->f6b0 = 0;
    s->f6d0 = a1;
    s->f6cc = a2;
    s->f6d4 = a3;
    s->f6d8 = a4;
    s->f6e0 = 0;
    s->f6dc = 0;
    TouchBtnMgr_Reset(s->sub290);
    TouchBtnMgr_AddButton(s->sub290, 0, 1, 0, 0, 0, 0);
    SpeedRankAnim_ResetPositions(s);
}

void SpeedRankAnim_Update(SceneObj *s) {
    TouchBtnMgr_Update(s->sub290);
    s->f6e4 = 0;
    if (TouchBtnMgr_IsTriggered(s->sub290) != 0) {
        s->f6e4 = 1;
    }
    switch (s->f6d0) {
    case SPEED_RANK_WALKING:
        SpeedRankAnim_UpdateWalking(s);
        break;
    case SPEED_RANK_BICYCLE:
        SpeedRankAnim_UpdateBicycle(s);
        break;
    case SPEED_RANK_CAR:
        SpeedRankAnim_UpdateCar(s);
        break;
    case SPEED_RANK_TRAIN:
        SpeedRankAnim_UpdateTrain(s);
        break;
    case SPEED_RANK_PLANE:
        SpeedRankAnim_UpdatePlane(s);
        break;
    case SPEED_RANK_ROCKET:
        SpeedRankAnim_UpdateRocket(s);
        break;
    }
    SpeedRankAnim_UpdateHitbox(s);
    s->f6b8++;
}
