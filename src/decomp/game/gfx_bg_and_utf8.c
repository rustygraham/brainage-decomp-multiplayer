#include "game/ui_framework.h"
#include "portable_types.h"
#include "game/save_system.h"
#include "game/doc_dialog.h"
#include "sdk/hw_regs.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;
typedef int BOOL;
#ifdef NON_MATCHING
typedef __builtin_va_list va_list;
#else
typedef char *va_list;
#endif

typedef struct {
    u8 pad0[0x28];
    u8 sub28[0x290];
    u8 sub2b8[0x420];
    void *f6d8;
} SceneObj4c;

typedef struct {
    u16 v[32];
} U16_32;

typedef struct {
    int v[9];
} Int9;

typedef struct {
    u16 priority : 2;
    u16 charBase : 4;
    u16 mosaic : 1;
    u16 colorMode : 1;
    u16 screenBase : 5;
    u16 bgExtPltt : 1;
    u16 screenSize : 2;
} GXBgCntText;

typedef struct {
    u32 pad0[2];
    int f8;
} Obj4ce;

extern const U16_32 data_020c6710;
extern const U16_32 data_020c66d0;
extern const int g_BgScrSizeTileCounts[];
extern const int g_BgScrWidthTable[];
extern const int g_BgScrHeightTable[];
extern const Int9 g_DailyTrainingGameIds;
extern void *GXi_DmaId;
extern u8 g_HBlankFadeBufIdx;
extern u8 g_IsLeftHanded;
extern u8 g_HBlankFadeEnabled;
extern int g_BrainAgeCheckStep;
extern int g_CheckSessionStateFlag;
extern Obj4ce *g_WhCommCtx;
extern int g_CheckSessionSubFlag;
extern int g_BrainAgeCheckTests[];
extern int g_BrainAgeCheckScores[];
extern s8 g_HBlankMainBrightTable[2][0xc0];
extern s8 g_HBlankSubBrightTable[2][0xc0];
extern u16 g_BgScrFlipScratchBuf[];

extern void GXx_SetMasterBrightness_(volatile u16 *reg, int bright);
extern void GXS_LoadBG3Scr(const void *src, u32 off, u32 size);
extern void GX_LoadBG3Scr(const void *src, u32 off, u32 size);
extern void GXS_LoadBG2Scr(const void *src, u32 off, u32 size);
extern void GX_LoadBG2Scr(const void *src, u32 off, u32 size);
extern void GXS_LoadBG1Scr(const void *src, u32 off, u32 size);
extern void GX_LoadBG1Scr(const void *src, u32 off, u32 size);
extern void GXS_LoadBG0Scr(const void *src, u32 off, u32 size);
extern void GX_LoadBG0Scr(const void *src, u32 off, u32 size);
extern void DC_FlushRange(void *buf, u32 size);
extern void MI_DmaCopy32(void *dma, const void *src, void *dst, u32 size);
extern int vsnprintf(char *a, csize b, const char *fmt, va_list va);
extern int SaveSystem_IsFirstTimePlayingGame(void *p, int id);
extern void AppHeap_FreeObj(void *p);

typedef struct {
    u8 pad[0x3ff8];
    volatile u32 irqCheckFlag;
} DtcmRegs;

extern u16 Text_ConvertCharUtf16ToUtf8(u16 c);
extern void Gfx_FlipRectIfLeftHanded(int *x1, int *y1, int *x2, int *y2);
extern void Gfx_FlipBgOffsetIfLeftHanded(int screenSize, int *x, int *y);
extern GXBgCntText Gfx_GetSubBg3Control(void);
extern GXBgCntText Gfx_GetMainBg3Control(void);
extern void Gfx_FlipBgScrIfLeftHanded(const void **src, u32 *off, u32 size, int screenSize);

static inline GXBgCntText ReadBgCntCast(u32 addr) {
    GXBgCntText r;
    *(u16 *)&r = NDS_REG16(addr);
    return r;
}

static inline GXBgCntText ReadBgCntSigned(u32 addr) {
    u16 v = NDS_REG16(addr);
    volatile s16 s = v;
    (void)s;
    return *(GXBgCntText *)&s;
}

static inline void SetWnd0Pos(u32 regH, u32 regV, int x1, int y1, int x2, int y2) {
    NDS_REG16(regH) = (u16)(((x1 << 8) & 0xff00) | (x2 & 0xff));
    NDS_REG16(regV) = (u16)(((y1 << 8) & 0xff00) | (y2 & 0xff));
}

static inline void SetIrqCheckFlag(u32 flag) {
    volatile u32 *p = HW_DTCM_VU32;
    p[0xffe] |= flag;
}

void Gfx_FlipBgScrIfLeftHanded(const void **src, u32 *off, u32 size, int screenSize) {
    if (g_IsLeftHanded != 0) {
        const u16 *p = (const u16 *)((const u8 *)*src + (*off & ~1u));
        u32 count = size >> 1;
        u32 i;
        for (i = 0; i < count; i++) {
            g_BgScrFlipScratchBuf[count - 1 - i] = (u16)(p[i] ^ 0xc00);
        }
        DC_FlushRange(g_BgScrFlipScratchBuf, size);
        *off = g_BgScrSizeTileCounts[screenSize] * 2 - size;
        *src = g_BgScrFlipScratchBuf;
    }
}

GXBgCntText Gfx_GetMainBg3Control(void) {
    return *(volatile GXBgCntText *)&REG_BG3CNT;
}

GXBgCntText Gfx_GetSubBg3Control(void) {
    return *(volatile GXBgCntText *)&REG_BG3CNT_SUB;
}

void Gfx_LoadMainBg0Scr(const void *src, u32 off, u32 size) {
    GXBgCntText cnt = ReadBgCntSigned(REG_BG0CNT_ADDR);
    Gfx_FlipBgScrIfLeftHanded(&src, &off, size, cnt.screenSize);
    GX_LoadBG0Scr(src, off, size);
}

void Gfx_CopyBgScrDma(int screenSize, const void *src, u8 *dst, u32 off, u32 size) {
    Gfx_FlipBgScrIfLeftHanded(&src, &off, size, screenSize);
    MI_DmaCopy32(GXi_DmaId, src, dst + off, size);
}

void Gfx_LoadMainBg1Scr(const void *src, u32 off, u32 size) {
    GXBgCntText cnt = ReadBgCntCast(REG_BG1CNT_ADDR);
    Gfx_FlipBgScrIfLeftHanded(&src, &off, size, cnt.screenSize);
    GX_LoadBG1Scr(src, off, size);
}

void Gfx_LoadMainBg2Scr(const void *src, u32 off, u32 size) {
    GXBgCntText cnt = ReadBgCntSigned(REG_BG2CNT_ADDR);
    Gfx_FlipBgScrIfLeftHanded(&src, &off, size, cnt.screenSize);
    GX_LoadBG2Scr(src, off, size);
}

void Gfx_LoadMainBg3Scr(const void *src, u32 off, u32 size) {
    GXBgCntText cnt = Gfx_GetMainBg3Control();
    Gfx_FlipBgScrIfLeftHanded(&src, &off, size, cnt.screenSize);
    GX_LoadBG3Scr(src, off, size);
}

void Gfx_LoadSubBg0Scr(const void *src, u32 off, u32 size) {
    GXBgCntText cnt = ReadBgCntCast(REG_BG0CNT_SUB_ADDR);
    Gfx_FlipBgScrIfLeftHanded(&src, &off, size, cnt.screenSize);
    GXS_LoadBG0Scr(src, off, size);
}

void Gfx_LoadSubBg1Scr(const void *src, u32 off, u32 size) {
    GXBgCntText cnt = ReadBgCntCast(REG_BG1CNT_SUB_ADDR);
    Gfx_FlipBgScrIfLeftHanded(&src, &off, size, cnt.screenSize);
    GXS_LoadBG1Scr(src, off, size);
}

void Gfx_LoadSubBg2Scr(const void *src, u32 off, u32 size) {
    GXBgCntText cnt = ReadBgCntSigned(REG_BG2CNT_SUB_ADDR);
    Gfx_FlipBgScrIfLeftHanded(&src, &off, size, cnt.screenSize);
    GXS_LoadBG2Scr(src, off, size);
}

void Gfx_LoadSubBg3Scr(const void *src, u32 off, u32 size) {
    GXBgCntText cnt = Gfx_GetSubBg3Control();
    Gfx_FlipBgScrIfLeftHanded(&src, &off, size, cnt.screenSize);
    GXS_LoadBG3Scr(src, off, size);
}

void Gfx_FlipBgOffsetIfLeftHanded(int screenSize, int *x, int *y) {
    if (g_IsLeftHanded != 0) {
        *x = (g_BgScrWidthTable[screenSize] * 2 - 0x100) - *x;
        *y = g_BgScrHeightTable[screenSize] - *y;
    }
}

void Gfx_SetMainBg0Offset(int x, int y) {
    GXBgCntText cnt = ReadBgCntSigned(REG_BG0CNT_ADDR);
    Gfx_FlipBgOffsetIfLeftHanded(cnt.screenSize, &x, &y);
    REG_BG0OFS = (x & 0x1ff) | ((y << 16) & 0x01ff0000);
}

void Gfx_SetMainBg1Offset(int x, int y) {
    GXBgCntText cnt = ReadBgCntCast(REG_BG1CNT_ADDR);
    Gfx_FlipBgOffsetIfLeftHanded(cnt.screenSize, &x, &y);
    REG_BG1OFS = (x & 0x1ff) | ((y << 16) & 0x01ff0000);
}

void Gfx_SetMainBg2Offset(int x, int y) {
    GXBgCntText cnt = ReadBgCntSigned(REG_BG2CNT_ADDR);
    Gfx_FlipBgOffsetIfLeftHanded(cnt.screenSize, &x, &y);
    REG_BG2OFS = (x & 0x1ff) | ((y << 16) & 0x01ff0000);
}

void Gfx_SetMainBg3Offset(int x, int y) {
    GXBgCntText cnt = Gfx_GetMainBg3Control();
    Gfx_FlipBgOffsetIfLeftHanded(cnt.screenSize, &x, &y);
    REG_BG3OFS = (x & 0x1ff) | ((y << 16) & 0x01ff0000);
}

void Gfx_SetSubBg0Offset(int x, int y) {
    GXBgCntText cnt = ReadBgCntCast(REG_BG0CNT_SUB_ADDR);
    Gfx_FlipBgOffsetIfLeftHanded(cnt.screenSize, &x, &y);
    REG_BG0OFS_SUB = (x & 0x1ff) | ((y << 16) & 0x01ff0000);
}

void Gfx_SetSubBg1Offset(int x, int y) {
    GXBgCntText cnt = ReadBgCntCast(REG_BG1CNT_SUB_ADDR);
    Gfx_FlipBgOffsetIfLeftHanded(cnt.screenSize, &x, &y);
    REG_BG1OFS_SUB = (x & 0x1ff) | ((y << 16) & 0x01ff0000);
}

void Gfx_SetSubBg2Offset(int x, int y) {
    GXBgCntText cnt = ReadBgCntSigned(REG_BG2CNT_SUB_ADDR);
    Gfx_FlipBgOffsetIfLeftHanded(cnt.screenSize, &x, &y);
    REG_BG2OFS_SUB = (x & 0x1ff) | ((y << 16) & 0x01ff0000);
}

void Gfx_SetSubBg3Offset(int x, int y) {
    GXBgCntText cnt = Gfx_GetSubBg3Control();
    Gfx_FlipBgOffsetIfLeftHanded(cnt.screenSize, &x, &y);
    REG_BG3OFS_SUB = (x & 0x1ff) | ((y << 16) & 0x01ff0000);
}

void Gfx_FlipRectIfLeftHanded(int *x1, int *y1, int *x2, int *y2) {
    if (g_IsLeftHanded != 0) {
        int tx1 = *x1;
        int ty1 = *y1;
        *x1 = 0x100 - *x2;
        *y1 = 0xc0 - *y2;
        *x2 = 0x100 - tx1;
        *y2 = 0xc0 - ty1;
    }
}

void Gfx_SetMainWnd0Pos(int x1, int y1, int x2, int y2) {
    Gfx_FlipRectIfLeftHanded(&x1, &y1, &x2, &y2);
    SetWnd0Pos(REG_WIN0H_ADDR, REG_WIN0V_ADDR, x1, y1, x2, y2);
}

void Gfx_SetSubWnd0Pos(int x1, int y1, int x2, int y2) {
    Gfx_FlipRectIfLeftHanded(&x1, &y1, &x2, &y2);
    SetWnd0Pos(REG_WIN0H_SUB_ADDR, REG_WIN0V_SUB_ADDR, x1, y1, x2, y2);
}

void Str_Snprintf(char *a, int b, const char *fmt, ...) {
    va_list va;
#ifdef NON_MATCHING
    __builtin_va_start(va, fmt);
    vsnprintf(a, (csize)b, fmt, va);
    __builtin_va_end(va);
#else
    va = (char *)(uptr)((u32)(uptr)&fmt & ~3u) + 4;
    vsnprintf(a, b, fmt, va);
#endif
}

u16 Text_ConvertCharUtf16ToUtf8(u16 c) {
    u16 res = 0x3f;
    if (c <= 0x7e || (c >= 0xa1 && c <= 0xa3) || (c >= 0xa8 && c <= 0xa9) ||
        c == 0xae || (c >= 0xb0 && c <= 0xb1) || c == 0xb4 || c == 0xb7) {
        res = c;
    } else if (c >= 0xbf && c <= 0xfd && c != 0xd7) {
        res = (u16)((c - 0x40) | 0xc300);
    } else {
        U16_32 srcTbl = data_020c6710;
        U16_32 dstTbl = data_020c66d0;
        int i;
        for (i = 0; i < 0x20; i++) {
            if (c == srcTbl.v[i]) {
                res = dstTbl.v[i];
                break;
            }
        }
    }
    return res;
}

void Text_ConvertUtf16ToUtf8(const u16 *src, int len, u8 *dst) {
    int i;
    for (i = 0; i < len; i++) {
        u16 ch = Text_ConvertCharUtf16ToUtf8(src[i]);
        if ((ch & 0xff00) != 0) {
            dst[0] = (u8)(ch >> 8);
            dst[1] = (u8)ch;
            dst += 2;
        } else {
            *dst++ = (u8)ch;
        }
    }
    *dst = 0;
}

SceneObj4c *SudokuGuide_Create(SceneObj4c *s) {
    SpriteGroup_Construct(s->sub28);
    TouchBtnMgr_Construct(s->sub2b8);
    return s;
}

SceneObj4c *SudokuGuide_Destroy(SceneObj4c *s) {
    void *p = s->f6d8;
    if (p != 0) {
        DocDialog_Destroy(p);
        AppHeap_FreeObj(p);
    }
    SpriteGroup_UnloadSlot(s->sub28, 1, 0);
    SpriteGroup_UnloadSlot(s->sub28, 1, 1);
    TouchBtnMgr_Destroy(s->sub2b8);
    SpriteGroup_Destroy(s->sub28);
    return s;
}
