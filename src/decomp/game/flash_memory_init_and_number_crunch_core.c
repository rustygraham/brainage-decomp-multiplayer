#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/flash_memory.h"
#include "game/ui_framework.h"
#include "game/engine.h"
#include "game/text_engine.h"
#include "game/recognition.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    s16 sin;
    s16 cos;
} SinCosEntry;

typedef struct {
    s32 a[4];
} Int4;


extern const SinCosEntry FX_SinCosTable_[];
extern const Int4 data_020c7768;
extern const Int4 data_020c7778;
extern const Int4 data_020c7788;
extern const char data_020d07e4[];
extern const s8 data_020d0804[];
extern const s8 data_020d0820[];
extern const s8 data_020d083c[];
extern const s8 data_020d0858[];
extern const s8 data_020d0874[];
extern const s8 data_020d0890[];
extern const s8 data_020d08ac[];
extern const s8 data_020d08c8[];
extern const s8 data_020d08e4[];
extern const s8 data_020d0900[];
extern const s8 data_020d091c[];
extern const s8 data_020d0934[];
extern const s8 data_020d094c[];
extern const s8 data_020d0964[];

extern void HwrMgr_SetExpectedAnswer(void *m, s32 idx, s32 mode, s32 f224);
extern int Math_WrapInt(int value, int low, int high);
extern int Math_AbsInt(int value);
extern void TextMgr_SetIntTag(void *m, s32 idx, s32 val);
extern void *TextMgr_Create(void *m, void *a1, void *a2, s32 a3, s32 b1, s32 b2, s32 b3, s32 c1, s32 c2, const char *path);
extern void FlashMemory_GenerateBoard(void *s);
extern int NumberCrunch_GenerateItems(NumberCrunchScene *s);

static inline void set_pos(NumberCrunchScene *s, s32 x, s32 y) {
    s->renderX = x;
    s->renderY = y;
}

void NumberCrunch_RenderFrame(NumberCrunchScene *s) {
    Int4 pal_tbl = data_020c7778;
    u16 rot;
    int scale;
    int i;
    GXS_LoadBG0Char(Canvas_GetPixelBuffer(s->canvas), 0, 0x6000);
    for (i = 0; i < s->itemCount; i++) {
        scale = 0x1000;
        rot = Math_WrapInt((s->roundTimer + i * 8) << 8, 0, 0xffff) * ((i % 2) + 1);
        SpriteGroup_SelectSprite(s, 0, 0, s->items[i].type);
        s->renderPal = pal_tbl.a[s->items[i].color];
        if (s->items[i].f_08 == 0) {
            scale = 0x1000;
        }
        if (s->items[i].mode == 1) {
            if (rot == 0) {
                rot += 0x10;
            }
            s->renderRot = rot;
        } else if (s->items[i].mode == 2) {
            int idx = Math_WrapInt((s->roundTimer + i * 8) << 10, 0, 0xffff) >> 4;
            scale += FX_SinCosTable_[idx].sin / 4;
            if (scale == 0x1000) {
                scale += 0x10;
            }
        } else if (s->items[i].mode == 3) {
            s->items[i].x = Math_ClampInt(s->items[i].x + s->items[i].vx, 0x14000, 0xb0000);
            if (s->items[i].x == 0x14000 || s->items[i].x == 0xb0000) {
                s->items[i].vx *= -1;
            }
            s->items[i].y = Math_ClampInt(s->items[i].y + s->items[i].vy, 0xc000, 0xb4000);
            if (s->items[i].y == 0xc000 || s->items[i].y == 0xb4000) {
                s->items[i].vy *= -1;
            }
        }
        s->scaleX = scale;
        s->scaleY = scale;
        s->f_270 = 1;
        set_pos(s, s->items[i].x, s->items[i].y);
        s->f_26c = 1;
        SpriteGroup_SubmitSprite(s);
    }
    if (s->hwrErr != 0) {
        SpriteGroup_SelectSprite(s, 0, 0, 0x14);
        s->renderX = 0xe0000;
        s->renderY = 0x9f000;
        SpriteGroup_SubmitSprite(s);
    } else {
        if (s->fa00 > 0) {
            if (s->f9f4 != 0) {
                SpriteGroup_SelectSprite(s, 0, 0, 0x20);
            } else {
                SpriteGroup_SelectSprite(s, 0, 0, 0x21);
            }
            s->renderX = 0xe0000;
            s->renderY = 0x9e000;
            s->renderAnimFlag = 1;
            NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
            SpriteGroup_SubmitSprite(s);
        }
        if (s->displayNum >= 10 && s->displayNum < 100) {
            SpriteGroup_SelectSprite(s, 0, 0, (s->displayNum / 10) + 0x15);
            s->renderX = 0xe0000;
            s->renderY = 0x94000;
            SpriteGroup_SubmitSprite(s);
            SpriteGroup_SelectSprite(s, 0, 0, (s->displayNum % 10) + 0x15);
            s->renderX = 0xe0000;
            s->renderY = 0xac000;
            SpriteGroup_SubmitSprite(s);
        } else if (s->displayNum >= 0 && s->displayNum < 10) {
            SpriteGroup_SelectSprite(s, 0, 0, s->displayNum + 10);
            s->renderX = 0xe0000;
            s->renderY = 0x9e000;
            SpriteGroup_SubmitSprite(s);
        }
    }
    SpriteGroup_SelectSprite(s, 1, 0, s->field_6c4 == 0);
    s->renderX = 0x2d000;
    s->renderY = 0x60000;
    SpriteGroup_SubmitSprite(s);
    SpriteGroup_FlushPanel(s, 0);
    SpriteGroup_FlushPanel(s, 1);
}

void NumberCrunch_StartRound(NumberCrunchScene *s, int round_idx) {
    int target = s->rounds[round_idx].target;
    while (NumberCrunch_GenerateItems(s) == 0) {
    }
    TextMgr_ClearWindow(s->textMgr, 1, 1);
    Canvas_Clear(s->canvas, 0);
    switch (s->rounds[round_idx].kind) {
    case 0:
        TextMgr_SetIntTag(s->textMgr, 0, target);
        TextMgr_DrawMessageById(s->textMgr, 1, 0x24, 0xe0, 8, 0, 1, 1, 0x60, 0x80);
        break;
    case 1: {
        Int4 tbl1 = data_020c7768;
        TextMgr_DrawMessageById(s->textMgr, 1, tbl1.a[target], 0xe0, 8, 0, 1, 1, 0x60, 0x80);
        break;
    }
    case 2: {
        Int4 tbl2 = data_020c7788;
        TextMgr_DrawMessageById(s->textMgr, 1, tbl2.a[target], 0xe0, 8, 0, 1, 1, 0x60, 0x80);
        break;
    }
    }
    HwrMgr_ClearAllSlots(s->hwrMgr);
    HwrMgr_SetExpectedAnswer(s->hwrMgr, s->hwrSlotId, 2, s->answer);
}

void NumberCrunch_GenerateRounds(NumberCrunchScene *s) {
    int i;
    for (i = 0; i < 25; i++) {
        if (i == 14 || i == 19 || i == 24) {
            s->rounds[i].kind = 2;
        } else if (i == 12 || i == 17) {
            s->rounds[i].kind = 0;
        } else {
            s->rounds[i].kind = 1;
        }
        switch (s->rounds[i].kind) {
        case 0:
            s->rounds[i].target = Rng_Next(10);
            break;
        case 1:
            s->rounds[i].target = Rng_Next(4);
            break;
        case 2:
            if (i == 14) {
                s->rounds[i].target = 1;
            } else if (i == 19) {
                s->rounds[i].target = 2;
            } else {
                s->rounds[i].target = 3;
            }
            break;
        }
    }
}

int NumberCrunch_GenerateItems(NumberCrunchScene *s) {
    int target = s->rounds[s->roundIdx].target;
    int count_match = 0;
    int cap0;
    int cap1;
    int i;
    if (s->rounds[s->roundIdx].kind == 0) {
        cap0 = Rng_Next(9) + 1;
    } else {
        cap0 = -1;
    }
    if (s->rounds[s->roundIdx].kind == 1) {
        cap1 = Rng_Next(Math_MinInt(s->itemCount - 1, 9)) + 1;
    } else {
        cap1 = -1;
    }
    for (i = 0; i < s->itemCount; i++) {
        int ok;
        int total_tries = 0;
        int rem3 = i % 3;
        do {
            int rmode;
            int pos_tries;
            int rx;
            int ry;
            int overlap;
            ok = 1;
            if (cap0 != -1) {
                if (i < cap0) {
                    s->items[i].type = target;
                } else {
                    do {
                        s->items[i].type = Rng_Next(10);
                    } while (target == s->items[i].type);
                }
            } else {
                s->items[i].type = Rng_Next(10);
            }
            if (cap1 != -1) {
                if (i < cap1) {
                    s->items[i].color = target;
                } else {
                    do {
                        s->items[i].color = Rng_Next(4);
                    } while (target == s->items[i].color);
                }
            } else {
                s->items[i].color = Rng_Next(4);
            }
            s->items[i].f_08 = Rng_Next(2);
            if (s->roundIdx < 12) {
                rmode = 0;
            } else if (s->roundIdx < 17) {
                rmode = Rng_Next(2);
            } else if (s->roundIdx < 22) {
                rmode = Rng_Next(3);
            } else {
                rmode = Rng_Next(4);
            }
            switch (rmode) {
            case 0:
                s->items[i].mode = 0;
                break;
            case 1:
                if (s->items[i].type != 6 && s->items[i].type != 9) {
                    s->items[i].mode = 1;
                } else {
                    s->items[i].mode = 0;
                }
                break;
            case 2:
                s->items[i].mode = 2;
                break;
            case 3:
                s->items[i].mode = 3;
                s->items[i].vx = (rem3 == 0) ? 0 : (s32)((Rng_Next(0x400) + 0x700) * (1 - (s32)(Rng_Next(2) << 1)));
                s->items[i].vy = (rem3 == 1) ? 0 : (s32)((Rng_Next(0x400) + 0x700) * (1 - (s32)(Rng_Next(2) << 1)));
                break;
            }
            pos_tries = 0;
            do {
                overlap = 0;
                rx = (Rng_Next(0xa0) + 0x10) << 12;
                ry = (Rng_Next(0xac) + 0x0a) << 12;
                if (i > 0) {
                    int j;
                    for (j = 0; j < i; j++) {
                        if (Math_AbsInt(s->items[j].x - rx) < 0x24000 &&
                            Math_AbsInt(s->items[j].y - ry) < 0x20000) {
                            overlap = 1;
                            break;
                        }
                    }
                }
                pos_tries++;
                if (pos_tries >= 1000) {
                    return 0;
                }
            } while (overlap != 0);
            s->items[i].x = rx;
            s->items[i].y = ry;
            switch (s->rounds[s->roundIdx].kind) {
            case 0:
                if (target == s->items[i].type) {
                    count_match++;
                }
                break;
            case 1:
                if (target == s->items[i].color) {
                    count_match++;
                }
                break;
            case 2:
                if (target == s->items[i].mode) {
                    count_match++;
                }
                break;
            }
            if (count_match >= 10) {
                count_match--;
                ok = 0;
            }
            total_tries++;
            if (total_tries >= 1000) {
                return 0;
            }
        } while (ok == 0);
    }
    s->answer = count_match;
    return 1;
}

FlashMemoryGame *FlashMemory_Create(FlashMemoryGame *s) {
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->btnMgr);
    s->textMgr = 0;
    return s;
}

FlashMemoryGame *FlashMemory_Destroy(FlashMemoryGame *s) {
    SpriteGroup_UnloadSlot(s, 0, 0);
    SpriteGroup_UnloadSlot(s, 1, 0);
    if (s->textMgr != 0) {
        void *p = s->textMgr;
        if (p != 0) {
            TextMgr_Destroy(p);
            AppHeap_FreeObj(p);
        }
        s->textMgr = 0;
    }
    TouchBtnMgr_Destroy(s->btnMgr);
    SpriteGroup_Destroy(s);
    return s;
}

void FlashMemory_InitScene(FlashMemoryGame *s) {
    void *tm;
    int i;
    Gfx_ResetDisplayMode(3);
    Fade_SetBlank(0);
    REG_DISPCNT &= 0xffcfffef;
    REG_DISPCNT_SUB &= 0xffcfffef;
    tm = AppHeap_AllocObj(0xf8);
    if (tm != 0) {
        void *a1 = G2_GetBG0CharPtr();
        void *a2 = G2_GetBG0ScrPtr();
        tm = TextMgr_Create(tm, a1, a2, 0xf, 0, 0, 0, 2, 1, data_020d07e4);
    }
    s->textMgr = tm;
    FileLoader_LoadWithCallback(data_020d0804, GX_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020d0820, Gfx_LoadMainBg1Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020d083c, GX_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020d0858, GXS_LoadBG0Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020d0874, Gfx_LoadSubBg0Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020d0890, GXS_LoadBGPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020d08ac, GX_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020d08c8, GX_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020d08e4, GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020d0900, GXS_LoadOBJPltt, 0, 0, 0);
    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 0, 0, data_020d091c, data_020d0934);
    SpriteGroup_LoadSlot(s, 1, 0, data_020d094c, data_020d0964);
    TouchBtnMgr_Reset(s->btnMgr);
    for (i = 0; i < 16; i++) {
        TouchBtnMgr_AddButton(s->btnMgr, i, 1, i + 300, 300, 25, 25);
    }
    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->field_6c4 = -1;
    s->field_6b0 = 0;
    s->field_7d4 = 10;
    s->field_7d8 = 0;
    s->level = 0;
    s->score = 0;
    s->field_7e4 = 0;
    s->field_7f0 = 0;
    s->flag_7fc = 0;
    s->mark = 0;
    FlashMemory_GenerateBoard(s);
    REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1300;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
}
