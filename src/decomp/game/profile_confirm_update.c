#include "sdk/nitro.h"
#include "game/doc_dialog.h"
#include "game/profile_scenes.h"
#include "game/engine.h"
#include "game/ui_framework.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;


typedef struct {
    u8 pad0[0x6fc];
    u16 f6fc;
} Img3417C;

typedef struct {
    u8 pad0[0x10];
    Img3417C **f10;
} Data720C;

extern void ProfileConfirm_RenderFrame(ProfileConfirmScene *s);
extern void ProfileConfirm_SaveNewProfile(ProfileConfirmScene *s);
extern void Image_ScaleTiled4bpp(void *a0, s32 a1, s32 a2, void *a3, s32 a4, s32 a5);

extern Data720C g_SignatureSaves;

extern u32 data_020c97b0;
extern u32 data_020c97d4;
extern u32 data_020c97f8;
extern u32 data_020c981c;
extern u32 data_020c983c;
extern u32 data_020c985c;
extern u32 data_020c9878;

void ProfileConfirm_InitScene(ProfileConfirmScene *s) {
    u16 *scr;
    void *buf1;
    void *buf2;
    Img3417C *img;
    s32 y, x;
    u16 pal;

    DocDialog_Init(s->docDialog);

    REG_DISPCNT_SUB &= ~0x00300010;
    Fade_SetBlank(0);
    Gfx_SetSubBg1Offset(0xa0, 0xbb);

    FileLoader_LoadWithCallback(&data_020c97b0, (void *)Gfx_LoadSubBg0Scr, 0, 0, 0);

    scr = (u16 *)AppHeap_AllocArray(0x800);
    for (y = 0; y < 0x20; y++) {
        for (x = 0; x < 0x20; x++) {
            scr[y * 0x20 + x] = (u16)((y * 0x20 + x) | 0xf000);
        }
    }
    DC_FlushRange(scr, 0x800);
    Gfx_LoadSubBg1Scr(scr, 0, 0x800);
    AppHeap_FreeArray(scr);

    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020c97d4, -1), (void *)GXS_LoadBG3Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020c97f8, -1), (void *)Gfx_LoadSubBg3Scr, 0, 0, 0);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, &data_020c981c, &data_020c983c);
    SpriteGroup_LoadSlot(s, 1, 1, &data_020c985c, &data_020c9878);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);

    TouchBtnMgr_Reset(&s->btnMgr);
    TouchBtnMgr_AddButton(&s->btnMgr, 0, 0, 0xe0, 0x80, 0x20, 0x40);
    TouchBtnMgr_AddButton(&s->btnMgr, 1, 0, 0xe0, 4, 0x20, 0x40);

    s->btnKeyMask = 0xcf3;
    s->btnKeyId = 0;
    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->field_6c4 = -1;
    s->field_6b0 = 0;
    s->field_6cc = 0;
    s->field_6d0 = 0;
    buf1 = AppHeap_AllocArray(0x6000);
    buf2 = AppHeap_AllocArray(0x6000);
    MI_DmaFill32(GXi_DmaId, buf2, 0, 0x6000);
    img = *g_SignatureSaves.f10;
    if (img->f6fc != 0) {
        Image_Decompress1bppTo4bpp(img, buf1, 0x6000);
        Image_ScaleTiled4bpp(buf1, 0x100, 0xc0, buf2, 0xa0, 0x78);
    }
    DC_FlushRange(buf2, 0x6000);
    GXS_LoadBG1Char(buf2, 0, 0x6000);
    AppHeap_FreeArray(buf1);
    AppHeap_FreeArray(buf2);

    pal = 0x7fff;
    GXS_LoadBGPltt(&pal, 0, 2);

    REG_BG3CNT_SUB = (REG_BG3CNT_SUB & ~3) | 0;
    REG_BG0CNT_SUB = (REG_BG0CNT_SUB & ~3) | 1;
    REG_BG1CNT_SUB = (REG_BG1CNT_SUB & ~3) | 2;
    REG_BG2CNT_SUB = (REG_BG2CNT_SUB & ~3) | 3;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1700;
}

void ProfileConfirm_Update(ProfileConfirmScene *s) {
    s32 btn;
    s32 prev;

    btn = TouchBtnMgr_Update(&s->btnMgr);
    if (s->docDialog != 0) {
        s->btnKeyEnabled = (s->docDialog->textState == 1);
    }
    ProfileConfirm_RenderFrame(s);
    DocDialog_Update(s->docDialog);

    switch (s->state) {
    case 0:
        if (s->timer == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = g_FadeNextMode;
                g_FadeDirection = 1;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            switch (g_FadeMode == 0) {
            case 0:
                break;
            default:
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                break;
            }
        }
        break;
    case 1:
        if (s->field_6c0 == 0) {
            s->field_6c4 = -1;
        }
        s->field_6c0 = Math_Approach(s->field_6c0, 0, 1);
        if (TouchBtnMgr_IsTriggered(&s->btnMgr) != 0) {
            s->field_6c4 = btn;
            s->field_6cc = 1;
            if (btn == 0) {
                switch (s->docDialog->textState == 4) {
                case 0:
                    goto not_ready;
                default:
                    s->field_6c8 = 0xe;
                    Audio_PlaySeq(0x11);
                    Audio_StopBgm(0x28);
                    s->field_6d0 = 1;
                    s->state++;
                    s->timer = -1;
                    s->field_6bc = 0;
                    s->field_6c0 = 0;
                    break;
                }
                break;
            not_ready:
                DocDialog_AdvancePage(s->docDialog);
                Audio_PlaySfx(0x13);
                s->field_6c0 = 0x14;
            } else {
                s->field_6c8 = 0x3b;
                Audio_PlaySfx(0);
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
            }
        }
        break;
    case 2:
        if (s->field_6d0 != 0) {
            ProfileConfirm_SaveNewProfile(s);
            s->field_6d0 = 0;
        }
        prev = s->field_6cc;
        s->field_6cc = (btn != -1);
        if (prev != s->field_6cc) {
            SpriteGroup_ResetSlotAnims(s, 1, 0);
        }
        if (s->timer > 0xf) {
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 3:
        if (s->timer == 0) {
            if (g_FadeMode == 0) {
                g_FadeMode = 3;
                g_FadeDirection = 0;
                g_FadeScreenMask = 3;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            switch (g_FadeMode == 0) {
            case 0:
                break;
            default:
                g_NextSceneId = s->field_6c8;
                break;
            }
        }
        break;
    }

    s->timer++;
}
