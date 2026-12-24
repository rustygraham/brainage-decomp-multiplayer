#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/text_engine.h"
#include "game/doc_dialog.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/save_system.h"
#include "game/menus.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u8 pad0[0x144];
    s32 f144;
    s32 f148;
    u8 pad14c[0xc];
    s32 f158;
    s32 f15c;
    s32 f160;
    s16 f164;
    s16 f166;
    s16 f168;
    s16 pad16a;
    s32 f16c;
} Head3D;


typedef struct {
    u8 pad0[0x290];
    u8 btnMgr[0x43c];
    DocDialog *f6cc;
    void *f6d0;
    u8 sub_6d4[0x10320];
    void *ptrs1[3];
    void *ptrs2[3];
} Scene7A;

typedef struct {
    s32 f00;
    s32 f04;
    s32 f08;
} DataA428;

extern void Str_Snprintf(char *dst, s32 len, const char *fmt, ...);
extern void Kawashima3D_SetAnimGroup(Head3D *c, s32 grp);
extern s32 WhComm_GetLinkLevel(void);
extern void SpriteGroup_ResetAnim(void *group, s32 panel, s32 slot, s32 index);
extern s32 TextBox_RenderText(TextBox *rs, s32 a1, s32 a2, s32 a3, s32 a4);
extern void Kawashima3D_SetTalkingAnim(Head3D *h, s32 v);
extern void TextBox_Clear(TextBox *tb);
extern s32 Math_WrapInt(s32 value, s32 low, s32 high);
extern void Kawashima3D_UpdateAndRender(Head3D *h);
extern void *Bmg_GetMessage(void *bmg, u32 id);
extern const char *MenuPatch_GetWirelessMenuMsg(void);
extern const char *WebLobby_GetModeSelectMsg(void);
extern Head3D *Kawashima3D_Create(Head3D *h, s32 mode);
extern void Kawashima3D_ResetState(Head3D *h);
extern void *Bmg_Create(void *bmg, const void *path);
extern TextBox *TextBox_Create(TextBox *s, void *a1, u32 a2, u32 a3, u32 a4, u32 a5, u32 a6, u32 a7, void *a8, void *a9, u32 a10, void *a11, u32 a12, u32 a13, u32 a14);
extern void Gfx_SetMainBg1Offset(s32 x, s32 y);
extern void Gfx_LoadMainBg2Scr(const void *src, u32 off, u32 size);
extern Head3D *Kawashima3D_Destroy(Head3D *h);
extern void *Bmg_Destroy(void *bmg);
extern TextBox *TextBox_Destroy(TextBox *s);
extern void FileLoader_ReadToBuffer(const void *input, void *destination, u32 count, u32 zero);

extern const char data_020d12c0[];
extern const char data_020d12c8[];
extern DataA428 *g_WhCommCtx;
extern s32 g_DocDialogToggleCount;
extern u32 data_020d12cc;
extern u32 data_020d12e8;
extern u32 data_020d1304;
extern u32 data_020d1328;
extern u32 data_020d134c;
extern u32 data_020d1368;
extern u32 data_020d138c;
extern u32 data_020d13a8;
extern u32 data_020d13c4;
extern u32 data_020d13e0;
extern u32 data_020d1404;
extern u32 data_020d1420;
extern u32 data_020d1450;
extern u32 data_020d149c;
extern u32 data_020d1480;
extern u32 data_020d14d8;
extern u32 data_020d14b8;
extern u32 data_020d1524;
extern u32 data_020d14f8;
extern u32 data_020d1550;

static inline void head_set_pos(Head3D *h, s32 x, s32 y) {
    h->f144 = x;
    h->f148 = y;
}

static inline void head_set_rot(Head3D *h, s16 x, s16 y, s16 z) {
    h->f164 = x;
    h->f166 = y;
    h->f168 = z;
}

static inline void head_set_scale(Head3D *h, s32 x, s32 y, s32 z) {
    h->f158 = x;
    h->f15c = y;
    h->f160 = z;
}

static inline void dlg_set_pos(DocDialog *s, s32 x, s32 y) {
    s->renderX = x;
    s->renderY = y;
}

static inline void rs_set_msg(TextBox *rs, void *msg) {
    rs->start = msg;
    rs->cursor = msg;
}

s32 DocDialog_UpdateTextScroll(DocDialog *s);
void DocDialog_RenderSprites(DocDialog *s);

DocDialog *DocDialog_Create(DocDialog *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8) {
    u32 sz;
    const void *path;

    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->btnMgr);
    s->f838 = 0;
    s->f83c = AppHeap_AllocObj(0xc);
    path = &data_020d1550;
    sz = (FileLoader_GetUncompressedSize(path) + 3) & ~3;
    s->f838 = AppHeap_Alloc(sz, 0);
    FileLoader_ReadToBuffer(path, s->f838, sz, 0);
    NNS_G2dFontInitAuto(s->f83c, s->f838);
    s->f6cc = a2;
    s->bmg = 0;
    s->textScroll = 0;
    s->kawashima3D = 0;
    s->kawashimaLight = 0;
    s->f6fc = a1;
    s->f700 = a3;
    s->f704 = a4;
    s->f824 = a5;
    s->f828 = a6;
    s->showBubble = a7;
    s->showBirthdayPreview = a8;
    return s;
}

DocDialog *DocDialog_Destroy(DocDialog *s) {
    SpriteGroup_UnloadSlot(s, 0, 0);
    SpriteGroup_UnloadSlot(s, 0, 1);
    SpriteGroup_UnloadSlot(s, 0, 2);
    if (s->f838 != 0) {
        AppHeap_Free(s->f838);
    }
    if (s->showBubble != 0) {
        Head3D *h = s->kawashima3D;
        if (h != 0) {
            if (h != 0) {
                Kawashima3D_Destroy(h);
                AppHeap_FreeObj(h);
            }
        }
    }
    if (s->f83c != 0) {
        AppHeap_FreeObj(s->f83c);
    }
    {
        void *bmg = s->bmg;
        if (bmg != 0) {
            if (bmg != 0) {
                Bmg_Destroy(bmg);
                AppHeap_FreeObj(bmg);
            }
        }
    }
    {
        TextBox *rs = s->textScroll;
        if (rs != 0) {
            if (rs != 0) {
                TextBox_Destroy(rs);
                AppHeap_FreeObj(rs);
            }
        }
    }
    TouchBtnMgr_Destroy(s->btnMgr);
    SpriteGroup_Destroy(s);
    return s;
}

void DocDialog_Init(DocDialog *s) {
    s32 i;

    REG_DISPCNT &= ~0x1f00;

    if (s->showBubble != 0) {
        Head3D *h = (Head3D *)AppHeap_AllocObj(0x170);
        if (h != 0) {
            h = Kawashima3D_Create(h, 0);
        }
        s->kawashima3D = h;
        Kawashima3D_ResetState(s->kawashima3D);
        s->kawashimaAnim = -1;
        s->f744 = s->kawashimaAnim;
        s->highlightPos = -1;
        s->diagramStep = -1;
        Kawashima3D_SetAnimGroup(s->kawashima3D, 1);
        Kawashima3D_SetTalkingAnim(s->kawashima3D, 0);
        ((Head3D *)s->kawashima3D)->f16c = s->kawashimaLight;
    } else {
        Fade_SetBlank(0);
        Gfx_ResetDisplayMode(3);
    }

    s->birthdayMode = 0;
    s->birthdayDigits[0] = -1;
    s->birthdayDigits[1] = 0xff;
    s->birthdayDigits[2] = 0xff;
    s->birthdayDigits[3] = 0xff;
    s->birthdayDigits[4] = 0xff;
    s->birthdayDigits[5] = 0xff;
    s->birthdayDigits[6] = 0xff;

    REG_BG1CNT = (REG_BG1CNT & 0x43) | 0x1e10;
    REG_BG2CNT = (REG_BG2CNT & 0x43) | 0x1f18;

    {
        void *bmg = AppHeap_AllocObj(0x14);
        if (bmg != 0) {
            bmg = Bmg_Create(bmg, &data_020d12cc);
        }
        s->bmg = bmg;
    }
    {
        TextBox *rs = (TextBox *)AppHeap_AllocObj(0xe4);
        if (rs != 0) {
            void *msg = (s->f6cc == 0xcf) ? (void *)MenuPatch_GetWirelessMenuMsg()
                      : (s->f6cc == 0xd7) ? (void *)WebLobby_GetModeSelectMsg()
                      : Bmg_GetMessage(s->bmg, s->f6cc);
            void *scr = G2_GetBG1CharPtr();
            void *chr = G2_GetBG1ScrPtr();
            rs = TextBox_Create(rs, msg, 0x6a, 0xc, 0x5c, 0xab, 1, 4, scr, chr, 8, s->f83c, 0, 0, 0);
        }
        s->textScroll = rs;
    }

    s->textScroll->tagPtrs = (const signed char **)s->strArgs;
    s->textScroll->animOut = &s->kawashimaAnim;
    s->textScroll->highlightOut = &s->highlightPos;
    s->textScroll->diagramOut = &s->diagramStep;

    if (s->showBirthdayPreview != 0) {
        FileLoader_LoadWithCallback(&data_020d12e8, (void *)GX_LoadBGPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(&data_020d1304, (void *)GX_LoadBG2Char, 0, 0, 0);
        FileLoader_LoadWithCallback(&data_020d1328, (void *)Gfx_LoadMainBg2Scr, 0, 0, 0);
        if (g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode == PLAY_MODE_SUDOKU) {
            FileLoader_LoadWithCallback(&data_020d134c, (void *)GX_LoadBGPltt, 0x100, 0x180, 0x20);
        }
        HW_BG_PLTT_VU16[0] = 0x7fff;
    } else {
        FileLoader_LoadWithCallback(&data_020d1368, (void *)GX_LoadBGPltt, 0, 0, 0);
        MenuBg_LoadHeaderBelt((void *)Gfx_LoadMainBg2Scr, 0, (void *)GX_LoadBG2Char, 0, s->f700, s->f704, (void *)GX_LoadBGPltt, s->f6fc, 0);
    }

    FileLoader_LoadWithCallback(&data_020d138c, (void *)GX_LoadBGPltt, 0, 0x100, 0x20);
    FileLoader_LoadWithCallback(&data_020d13a8, (void *)GX_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d13c4, (void *)GX_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020d13e0, (void *)GX_LoadOBJ, 0, 0, 0x4000);
    FileLoader_LoadWithCallback(&data_020d1404, (void *)GX_LoadOBJPltt, 0, 0, 0x20);
    FileLoader_LoadWithCallback(&data_020d1420, (void *)GX_LoadOBJ, 0, 0x6c00, 0x1400);
    FileLoader_LoadWithCallback(&data_020d1450, (void *)GX_LoadOBJPltt, 0x40, 0x40, 0x20);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 0, 0, &data_020d1480, &data_020d149c);
    SpriteGroup_LoadSlot(s, 0, 1, &data_020d14b8, &data_020d14d8);
    SpriteGroup_LoadSlot(s, 0, 2, &data_020d14f8, &data_020d1524);
    SpriteGroup_SetSlotCharOffset(s, 0, 2, 0x360);

    s->state = 0;
    s->f6b8 = 0;
    s->f6bc = 0;
    s->f6c0 = 0;
    s->f6c4 = -1;
    s->f6b0 = 0;
    s->f720 = 0x1e;
    s->textState = 0;
    s->f6f0 = 0;
    s->f6f4 = 0;
    s->f6f8 = 0;
    s->f70c = 0;
    s->f710 = 0;
    s->f714 = 0;
    s->f71c = 0;
    s->f834 = 0;
    s->f724 = 1;
    s->f730 = 0x16;
    s->f734 = 0x12;
    s->f728 = 0xea;
    s->f72c = 0;
    s->f73c = 0;
    s->f840 = 0;
    s->f844 = 0;
    s->f848 = 0;
    s->f84c = 0;
    s->pageIdx = 0;

    for (i = 0; i < 9; i++) {
        s->strArgs[i] = 0;
    }

    if (s->showBubble != 0) {
        REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1f00;
    } else {
        while (DocDialog_UpdateTextScroll(s) != 0) {
        }
        Gfx_SetMainBg1Offset(Math_WrapInt(s->f840 + 0x38, 0, 0xff), -12);
        REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1600;
    }
}

void DocDialog_Update(DocDialog *s) {
    s->f744 = s->kawashimaAnim;
    if (s->showBubble != 0) {
        DocDialog_UpdateTextScroll(s);
        DocDialog_RenderSprites(s);
    }
    if (s->showBubble != 0) {
        if (s->kawashimaAnim != s->f744 && s->kawashimaAnim != -1) {
            Kawashima3D_SetAnimGroup(s->kawashima3D, s->kawashimaAnim);
        }
        head_set_pos(s->kawashima3D, 0x4e, 0x33);
        head_set_rot(s->kawashima3D, 0, 0, 0);
        head_set_scale(s->kawashima3D, 0x1400, 0x1400, 0x1400);
        Kawashima3D_UpdateAndRender(s->kawashima3D);
    }
    if (s->f6f0 > 0 && (s->textState == 1 || s->textState == 4)) {
        s->f6cc = s->msgQueue[s->f6f4];
        s->textScroll->f2c = 0;
        rs_set_msg(s->textScroll,
                   (s->f6cc == 0xcf) ? (void *)MenuPatch_GetWirelessMenuMsg()
                 : (s->f6cc == 0xd7) ? (void *)WebLobby_GetModeSelectMsg()
                 : Bmg_GetMessage(s->bmg, s->f6cc));
        s->textState = 1;
        s->f6f4 = Math_WrapInt(s->f6f4 + 1, 0, 7);
        s->f6f0--;
        s->f834 = 0;
    }
    if (s->f70c > 0 && s->textState == 1) {
        rs_set_msg(s->textScroll, (void *)s->textScroll->cursor);
        s->textState = 2;
        s->f70c--;
        s->highlightPos = -1;
    }
}

void DocDialog_EnqueueMessage(DocDialog *s, s32 id) {
    s->msgQueue[s->f6f8] = id;
    s->f6f8 = Math_WrapInt(s->f6f8 + 1, 0, 7);
    s->f6f0 = Math_MinInt(s->f6f0 + 1, 7);
    s->pageIdx = -1;
    if (s->textState == 4) {
        s->textState = 1;
    }
}

void DocDialog_SetImmediateMsg(void *dialog, const char *msg) {
    DocDialog *s = (DocDialog *)dialog;
    if (!s || !s->textScroll || !msg) return;
    s->textScroll->f2c = 0;
    rs_set_msg(s->textScroll, (void *)msg);
    s->textState = 2;
    s->f70c = 0;
    s->f834 = 0;
    s->highlightPos = -1;
}

void DocDialog_AdvancePage(DocDialog *s) {
    if (s->textState == 1) {
        s->f70c++;
        s->pageIdx++;
        s->f834 = 1;
    }
}

void DocDialog_StartTextFadeOut(DocDialog *s) {
    s->textState = 3;
}

s32 DocDialog_UpdateTextScroll(DocDialog *s) {
    s32 ret = 1;

    s->f718 = s->f714;
    switch (s->textState) {
    case 0:
        if (s->f720 == 0 && s->f710 == 0) {
            s32 res = TextBox_RenderText(s->textScroll, 2, 1, 1, 1);
            if (res == 1) {
                s->textState = 1;
                s->f834 = 0;
            } else if (res == 2) {
                s->textState = 4;
            }
            if ((g_DocDialogToggleCount % 2) == 0) {
                Audio_PlaySfx(0x1f);
            }
            g_DocDialogToggleCount++;
            if (s->showBubble != 0) {
                Kawashima3D_SetTalkingAnim(s->kawashima3D, 1);
            }
        }
        s->f720 = Math_MaxInt(s->f720 - 1, 0);
        break;
    case 1:
        ret = 0;
        if (s->showBubble != 0) {
            Kawashima3D_SetTalkingAnim(s->kawashima3D, 0);
        }
        break;
    case 2:
        if (s->f824 != 0) {
            s->f84c = 0x10;
            s->f848 = Math_ClampInt(Math_Approach(s->f848, s->f84c, 2), 0, s->f84c);
            G2x_SetBlendBrightness_(&REG_BLDCNT, 2, s->f848);
            if (s->f848 == s->f84c) {
                s->f728 = 0xea;
                s->f848 = 0;
                TextBox_Clear(s->textScroll);
                G2x_SetBlendBrightness_(&REG_BLDCNT, 2, 0);
                s->textState = 0;
            }
        } else {
            s->textState = 0;
        }
        if (s->showBubble != 0) {
            Kawashima3D_SetTalkingAnim(s->kawashima3D, 0);
        }
        break;
    case 3:
        s->f84c = 0x10;
        s->f848 = Math_ClampInt(Math_Approach(s->f848, s->f84c, 3), 0, s->f84c);
        G2x_SetBlendBrightness_(&REG_BLDCNT, 2, s->f848);
        if (s->f848 == s->f84c) {
            s->f728 = 0xea;
            s->f848 = 0;
            TextBox_Clear(s->textScroll);
            G2x_SetBlendBrightness_(&REG_BLDCNT, 2, 0);
        }
        break;
    case 4:
        ret = 0;
        if (s->showBubble != 0) {
            Kawashima3D_SetTalkingAnim(s->kawashima3D, 0);
        }
        break;
    }
    return ret;
}

void DocDialog_RenderSprites(DocDialog *s) {
    if (s->showBirthdayPreview != 0) {
        if (s->birthdayMode == 1) {
            if (s->birthdayDigits[0] != -1) {
                if (s->birthdayDigits[0] != 0) {
                    SpriteGroup_SelectSprite(s, 0, 1, 1);
                } else {
                    SpriteGroup_SelectSprite(s, 0, 1, 0);
                }
                s->renderX = 0x80000;
                s->renderY = 0x60000;
                SpriteGroup_SubmitSprite(s);
            }
            if (s->birthdayDigits[1] != 0xff) {
                if (s->birthdayDigits[1] == 0xffff) {
                    SpriteGroup_SelectSprite(s, 0, 1, 0xc);
                } else {
                    SpriteGroup_SelectSprite(s, 0, 1, (s->birthdayDigits[1] % 10) + 2);
                }
                s->renderX = 0xdc000;
                s->renderY = 0x5d000;
                SpriteGroup_SubmitSprite(s);
            }
            if (s->birthdayDigits[2] != 0xff) {
                if (s->birthdayDigits[2] == 0xffff) {
                    SpriteGroup_SelectSprite(s, 0, 1, 0xc);
                } else {
                    SpriteGroup_SelectSprite(s, 0, 1, (s->birthdayDigits[2] % 10) + 2);
                }
                s->renderX = 0xdc000;
                s->renderY = 0x73000;
                SpriteGroup_SubmitSprite(s);
            }
        } else if (s->birthdayMode == 2) {
            if (s->birthdayDigits[3] != 0xff) {
                if (s->birthdayDigits[3] == 0xffff) {
                    SpriteGroup_SelectSprite(s, 0, 1, 0xc);
                } else {
                    SpriteGroup_SelectSprite(s, 0, 1, (s->birthdayDigits[3] % 10) + 2);
                }
                s->renderX = 0xdc000;
                s->renderY = 0x4a000;
                SpriteGroup_SubmitSprite(s);
            }
            if (s->birthdayDigits[4] != 0xff) {
                if (s->birthdayDigits[4] == 0xffff) {
                    SpriteGroup_SelectSprite(s, 0, 1, 0xc);
                } else {
                    SpriteGroup_SelectSprite(s, 0, 1, (s->birthdayDigits[4] % 10) + 2);
                }
                if (s->birthdayDigits[3] != 0xff) {
                    s->renderX = 0xdc000;
                    s->renderY = 0x60000;
                } else {
                    s->renderX = 0xdc000;
                    s->renderY = 0x56000;
                }
                SpriteGroup_SubmitSprite(s);
            }
        } else if (s->birthdayMode == 3) {
            if (s->birthdayDigits[5] != 0xff) {
                if (s->birthdayDigits[5] == 0xffff) {
                    SpriteGroup_SelectSprite(s, 0, 1, 0xc);
                } else {
                    SpriteGroup_SelectSprite(s, 0, 1, (s->birthdayDigits[5] % 10) + 2);
                }
                s->renderX = 0xdc000;
                s->renderY = 0x4a000;
                SpriteGroup_SubmitSprite(s);
            }
            if (s->birthdayDigits[6] != 0xff) {
                if (s->birthdayDigits[6] == 0xffff) {
                    SpriteGroup_SelectSprite(s, 0, 1, 0xc);
                } else {
                    SpriteGroup_SelectSprite(s, 0, 1, (s->birthdayDigits[6] % 10) + 2);
                }
                if (s->birthdayDigits[5] != 0xff) {
                    s->renderX = 0xdc000;
                    s->renderY = 0x60000;
                } else {
                    s->renderX = 0xdc000;
                    s->renderY = 0x56000;
                }
                SpriteGroup_SubmitSprite(s);
            }
        }
    }

    if (s->highlightPos != -1) {
        SpriteGroup_SelectSprite(s, 0, 1, 0x17);
        dlg_set_pos(s, (((s->highlightPos >> 8) & 0xff) - 0x38) << 12, ((s->highlightPos & 0xff) + 0x18) << 12);
        s->renderPal = 0xf;
        SpriteGroup_SubmitSprite(s);
    }

    switch (g_WhCommCtx->f08 != 0) {
    case 0:
        break;
    default:
        SpriteGroup_SelectSprite(s, 0, 2, WhComm_GetLinkLevel() + 0x11);
        s->renderX = 0x10000;
        s->renderY = 0xb0000;
        SpriteGroup_SubmitSprite(s);
        break;
    }

    if (s->showBubble != 0) {
        SpriteGroup_SelectSprite(s, 0, 0, 8);
        s->renderX = 0x94000;
        s->renderY = 0x60000;
        s->renderAnimFlag = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
        s->renderPrio = 1;
        SpriteGroup_SubmitSprite(s);

        switch (s->textState == 1) {
        case 0:
            goto else_cursor;
        default:
            if (s->f834 == 0) {
                s32 n;
                SpriteGroup_SelectSprite(s, 0, 0, 0x16);
                n = Math_ClampInt(s->textScroll->lineCount, 0, 4);
                s->renderX = ((4 - n) * 0x14 + 0x66) << 12;
                s->renderY = 0xa0000;
                s->renderPrio = 1;
                s->renderAnimFlag = 1;
                NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
                SpriteGroup_SubmitSprite(s);
            } else {
        else_cursor:
                SpriteGroup_ResetAnim(s, 0, 0, 0x16);
            }
            break;
        }
    }

    SpriteGroup_FlushPanel(s, 0);
}

void DocDialog_SetKawashimaLight(DocDialog *s, s32 v) {
    if (s->kawashima3D != 0) {
        ((Head3D *)s->kawashima3D)->f16c = v;
    }
}

void DocDialog_SetKawashimaAnim(DocDialog *s, s32 v) {
    s->kawashimaAnim = v;
    Kawashima3D_SetAnimGroup(s->kawashima3D, s->kawashimaAnim);
}

void DocDialog_LoadPlayerNameTag(DocDialog *s, s32 slot) {
    u8 *buf;
    s32 i;

    buf = (u8 *)AppHeap_Alloc(0x4000, 0);
    MI_DmaFill32(GXi_DmaId, buf, 0, 0x4000);
    if (SaveSystem_RenderSignatureThumbnail(slot, buf) != 0) {
        DC_FlushRange(buf, 0x4000);
        for (i = 0; i < 14; i++) {
            GX_LoadOBJ(buf + i * 0x400, (i % 8) * 0x400 + 0x18c0 + (i / 8) * 0xa0, 0xa0);
        }
    }
    AppHeap_Free(buf);
}

void DocDialog_SetStringArg(DocDialog *s, s32 idx, const char *str) {
    if (str != 0) {
        s->strArgs[idx] = str;
    }
}

void DocDialog_SetIntArg(DocDialog *s, s32 idx, s32 val, s32 pad) {
    s32 i;

    for (i = 0; i < 16; i++) {
        s->numBufs[idx][i] = 0;
    }
    if (pad != 0) {
        Str_Snprintf(s->numBufs[idx], 16, data_020d12c0, val);
    } else {
        Str_Snprintf(s->numBufs[idx], 16, data_020d12c8, val);
    }
    s->strArgs[idx] = s->numBufs[idx];
}

Scene7A *DrawingQuiz_Create(Scene7A *s) {
    s32 i;

    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->btnMgr);
    Canvas_Create(s->sub_6d4);
    s->f6cc = 0;
    s->f6d0 = 0;
    for (i = 0; i < 3; i++) {
        s->ptrs1[i] = 0;
        s->ptrs2[i] = 0;
    }
    return s;
}

Scene7A *DrawingQuiz_Destroy(Scene7A *s) {
    s32 i;

    {
        DocDialog *d = s->f6cc;
        if (d != 0) {
            if (d != 0) {
                DocDialog_Destroy(d);
                AppHeap_FreeObj(d);
            }
        }
    }
    {
        void *m = s->f6d0;
        if (m != 0) {
            if (m != 0) {
                TextMgr_Destroy(m);
                AppHeap_FreeObj(m);
            }
        }
    }
    for (i = 0; i < 3; i++) {
        if (s->ptrs1[i] != 0) {
            AppHeap_Free(s->ptrs1[i]);
        }
        if (s->ptrs2[i] != 0) {
            AppHeap_Free(s->ptrs2[i]);
        }
    }
    SpriteGroup_UnloadSlot(s, 0, 0);
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    Canvas_Destroy(s->sub_6d4);
    TouchBtnMgr_Destroy(s->btnMgr);
    SpriteGroup_Destroy(s);
    return s;
}
