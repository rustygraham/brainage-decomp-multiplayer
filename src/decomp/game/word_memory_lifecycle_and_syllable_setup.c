#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/text_engine.h"
#include "game/word_memory.h"
#include "game/recognition.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;


extern const char data_020cc9ec[];
extern const char data_020cca0c[];
extern const char data_020cca24[];
extern const char data_020cca3c[];
extern const char data_020cca54[];
extern const char data_020cca6c[];
extern const char data_020cca80[];

extern int sprintf(char *s, const char *fmt, ...);
extern void *FileLoader_LoadFileAlloc(const char *input, s32 alignment);
extern s32 TextMgr_GetWordBoxes(void *m, s32 is_main, TextWordBox **out);
extern void *TextMgr_Create(void *m, void *a1, void *a2, s32 a3, void *b1, void *b2, s32 b3, s32 c1, s32 c2, const char *path);

static inline void set_pos(SpriteGroup *o, s32 x, s32 y) {
    o->renderX = x;
    o->renderY = y;
}

static inline void set_anim(SpriteGroup *o, u8 v) {
    o->renderAnimFlag = v;
    if (v != 0) {
        NNS_G2dSetCellAnimationCurrentFrame(o->renderInst, 0x1000);
    }
}

static inline void copy_word(TextWordBox *dst, const TextWordBox *src) {
    dst->x = src->x;
    dst->y = src->y;
    dst->w = src->w;
}

void SyllableCount_SetupPhrase(SyllableCountGame *s) {
    s8 tmp[0x100];
    TextWordBox *wp;
    s8 *p;
    s32 i;
    s32 prev_y = -1;
    s32 out_len = 0;
    s32 total_hyphens = 0;
    s32 hyphen_cnt = 0;
    s32 word_idx = 0;
    s8 *p2;

    REG_DISPCNT = (REG_DISPCNT & ~0x1f00u) | 0x1200u;
    for (p = s->lines[s->probIdx]; *p != 0; p++) {
        if (*p == '\n') {
            if (p[1] == 0) {
                *p = 0;
            } else {
                *p = ' ';
            }
        }
    }
    TextMgr_DrawString(s->textMgr, 1, s->lines[s->probIdx], 0xa8, 0, 0, 1, 1, 0x60, 0x80);
    TextMgr_GetWordBoxes(s->textMgr, 1, &wp);
    for (i = 0; i < 30; i++) {
        copy_word(&s->wordPos[i], &wp[i]);
    }
    TextMgr_ClearWindow(s->textMgr, 1, 1);
    REG_DISPCNT = (REG_DISPCNT & ~0x1f00u) | 0x1300u;
    s->answer = 0;
    for (p2 = s->lines[s->probIdx]; *p2 != 0; p2++) {
        if (*p2 == '-') {
            hyphen_cnt++;
        } else if (*p2 != ' ') {
            if (*p2 == '=') {
                tmp[out_len] = '-';
            } else {
                tmp[out_len] = *p2;
            }
            out_len++;
        }
        if (*p2 == '-' || *p2 == '=' || (*p2 == ' ' && p2[1] != '!' && p2[1] != '?')) {
            s->answer++;
        }
        if (*p2 == ' ' || p2[1] == 0) {
            s32 x = s->wordPos[word_idx].x;
            s32 y = s->wordPos[word_idx].y;
            if (prev_y >= y) {
                total_hyphens = 0;
            }
            prev_y = y - total_hyphens * 8;
            tmp[out_len] = 0;
            TextMgr_DrawString(s->textMgr, 1, tmp, x, prev_y, 0, 1, 1, 0x60, 0x80);
            total_hyphens += hyphen_cnt;
            hyphen_cnt = 0;
            out_len = 0;
            word_idx++;
        }
    }
    s->answer++;
    s->inputVal = 0xfffe;
}

void SyllableCount_DrawSprite(SyllableCountGame *s, s32 panel, s32 x, s32 y, s32 idx, s32 a5, u8 anim) {
    SpriteGroup_SelectSprite(s->renderGroup, panel, (panel == 1) ? 1 : 0, idx);
    set_pos(s->renderGroup, x << 12, y << 12);
    s->renderGroup->renderPrio = a5;
    set_anim(s->renderGroup, anim);
    SpriteGroup_SubmitSprite(s->renderGroup);
}

WordMemoryGame *WordMemory_Create(WordMemoryGame *s) {
    char path[0x40];
    void *p;
    s32 i;

    p = AppHeap_AllocObj(0xf8);
    if (p != 0) {
        void *a1 = G2_GetBG1CharPtr();
        void *a2 = G2_GetBG1ScrPtr();
        void *b1 = G2S_GetBG1CharPtr();
        void *b2 = G2S_GetBG1ScrPtr();
        p = TextMgr_Create(p, a1, a2, 0xf, b1, b2, 0xf, 2, 2, data_020cc9ec);
    }
    s->textMgr = p;

    p = AppHeap_AllocObj(0x238);
    if (p != 0) {
        p = HwrMgr_Create(p, 1);
    }
    s->hwrMgr = (struct HwrMgr *)p;

    p = AppHeap_AllocObj(0x101b4);
    if (p != 0) {
        p = Canvas_Create(p);
    }
    s->canvas = (struct CanvasState *)p;

    p = AppHeap_AllocObj(0x290);
    if (p != 0) {
        p = SpriteGroup_Construct(p);
    }
    s->renderGroup = (SpriteGroup *)p;

    SpriteGroup_Init(s->renderGroup);
    SpriteGroup_LoadSlot(s->renderGroup, 0, 0, data_020cca0c, data_020cca24);
    SpriteGroup_LoadSlot(s->renderGroup, 1, 1, data_020cca3c, data_020cca54);
    sprintf(path, data_020cca6c, 0x65);
    s->rawWordFile = FileLoader_LoadFileAlloc(path, 0x10);
    s->wordListBuf = (s8 *)s->rawWordFile + 3;
    s->fontRes = FileLoader_LoadFileAlloc(data_020cca80, 0x10);
    NNS_G2dFontInitAuto(s->rangeCtx, s->fontRes);
    s->utf16Words = (u16 **)AppHeap_AllocArray(0x78);
    for (i = 0; i < 30; i++) {
        s->utf16Words[i] = (u16 *)AppHeap_AllocArray(8);
    }
    return s;
}

WordMemoryGame *WordMemory_Destroy(WordMemoryGame *s) {
    s32 i;
    for (i = 0; i < 30; i++) {
        AppHeap_FreeArray(s->utf16Words[i]);
    }
    AppHeap_FreeArray(s->utf16Words);
    AppHeap_Free(s->fontRes);
    AppHeap_FreeObj(s->rawWordFile);
    SpriteGroup_UnloadSlot(s->renderGroup, 0, 0);
    SpriteGroup_UnloadSlot(s->renderGroup, 1, 1);
    {
        void *p = s->renderGroup;
        if (p != 0) {
            SpriteGroup_Destroy(p);
            AppHeap_FreeObj(p);
        }
    }
    {
        void *p = s->canvas;
        if (p != 0) {
            Canvas_Destroy(p);
            AppHeap_FreeObj(p);
        }
    }
    {
        void *p = s->hwrMgr;
        if (p != 0) {
            HwrMgr_Destroy(p);
            AppHeap_FreeObj(p);
        }
    }
    {
        void *p = s->textMgr;
        if (p != 0) {
            TextMgr_Destroy(p);
            AppHeap_FreeObj(p);
        }
    }
    return s;
}
