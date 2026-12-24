#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/save_system.h"
#include "game/doc_dialog.h"
#include "game/profile_scenes.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/menus.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

extern s32 JobWorker_PollBusy(void *worker);
extern s32 JobWorker_Enqueue(void *worker, void *a, s32 b, s32 c, void *d, s32 e, s32 f);
extern void *JobWorker_Destroy(void *worker);
extern s32 Image_Compress4bppTo1bpp(const void *input, void *output, s32 size, s32 maximum);
extern void Gfx_SetMainBg3Offset(s32 x, s32 y);
extern void Gfx_SetSubBg2Offset(s32 x, s32 y);
extern void Gfx_LoadMainBg3Scr(const void *src, u32 off, u32 size);
extern void JobWorker_Reset(void *worker);

extern TouchState g_TouchState;
extern TouchState g_PrevTouchState;
extern s32 g_ProfileCreatePendingFlag;
extern u32 data_020c9954;
extern SignatureBlock **g_SignatureSaves[];
extern u32 data_020c9978;
extern u32 data_020c9994;
extern u32 data_020c99b8;
extern u32 data_020c99dc;
extern u32 data_020c99fc;
extern u32 data_020c9a18;
extern u32 data_020c9a34;
extern u32 data_020c9a58;
extern u32 data_020c9a7c;
extern u32 data_020c9ab8;
extern u32 data_020c9a98;
extern u32 data_020c9af4;
extern u32 data_020c9ad8;

void SignatureEntry_RenderFrame(SignatureEntryScene *s);

void SignatureEntry_InitScene(SignatureEntryScene *s) {
    u16 *scr;
    s32 y;
    s32 x;
    u16 c0;
    u16 c1;

    DocDialog_Init(s->docDialog);
    REG_DISPCNT_SUB &= 0xffcfffef;
    Fade_SetBlank(0);

    MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg2Scr, 0, (void *)GXS_LoadBG2Char, 0, 0, 0, (void *)GXS_LoadBGPltt, g_AppMode, 0);
    REG_BG3CNT = (REG_BG3CNT & 0x43) | 0x1c00;

    MI_DmaFill32(GXi_DmaId, G2_GetBG3CharPtr(), 0, 0x8000);
    MI_DmaFill32(GXi_DmaId, G2S_GetBG1CharPtr(), 0, 0x8000);
    MI_DmaFill32(GXi_DmaId, s->field_6e4, 0, 0x6000);

    Gfx_SetMainBg3Offset(0x6a, 0xdc);
    Gfx_SetSubBg2Offset(0, 0);

    scr = (u16 *)AppHeap_AllocArray(0x800);
    for (y = 0; y < 0x20; y++) {
        for (x = 0; x < 0x20; x++) {
            scr[y * 0x20 + x] = (y * 0x20 + x) | 0xf000;
        }
    }
    DC_FlushRange(scr, 0x800);
    Gfx_LoadMainBg3Scr(scr, 0, 0x800);
    Gfx_LoadSubBg1Scr(scr, 0, 0x800);
    AppHeap_FreeArray(scr);

    FileLoader_LoadWithCallback(&data_020c9978, (void *)GX_LoadBGPltt, 0x1e0, 0x1e0, 0x20);
    FileLoader_LoadWithCallback(&data_020c9994, (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020c99b8, -1), (void *)GXS_LoadOBJ, 0, 0x3800, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020c99dc, -1), (void *)GXS_LoadOBJ, 0x1000, 0x7000, 0x1000);
    FileLoader_LoadWithCallback(&data_020c99fc, (void *)GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020c9a18, (void *)GXS_LoadOBJPltt, 0x1a0, 0x1a0, 0x40);
    FileLoader_LoadWithCallback(&data_020c9a34, (void *)GXS_LoadBG0Char, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020c9a58, (void *)Gfx_LoadSubBg0Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020c9a7c, (void *)GXS_LoadBGPltt, 0, 0, 0);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, &data_020c9a98, &data_020c9ab8);
    SpriteGroup_LoadSlot(s, 1, 1, &data_020c9ad8, &data_020c9af4);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);

    Canvas_Init(s->field_6dc, 2, 1, 0);

    TouchBtnMgr_Reset(s->btnMgr);
    TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0x68, 8, 0x40, 0xb0);
    TouchBtnMgr_AddButton(s->btnMgr, 1, 1, 0x18, 0x60, 0x18, 0x60);
    TouchBtnMgr_AttachCanvas(s->btnMgr, s->field_6dc);

    JobWorker_Reset(s->field_6e0);

    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->field_6c4 = -1;
    s->field_6b0 = 0;
    s->field_6cc = 0;
    s->field_6d0 = 0;
    s->field_6d4 = 0;

    if (g_ProfileCreatePendingFlag != 0) {
        void *src = *g_SignatureSaves[4];
        Image_Decompress1bppTo4bpp(src, Canvas_GetPixelBuffer(s->field_6dc), 0x6000);
        JobWorker_Enqueue(s->field_6e0, Canvas_GetPixelBuffer(s->field_6dc), 0x100, 0xc0, s->field_6e4, 0xa0, 0x78);
    }

    c0 = 0x7fff;
    c1 = 0;
    GXS_LoadBGPltt(&c0, 0, 2);
    GXS_LoadBGPltt(&c1, 0x1e2, 2);

    REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1f00;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1700;

    if (NNS_SndPlayerCountPlayingSeqBySeqNo(3) == 0) {
        Audio_PlaySeq(3);
    }
}

void SignatureEntry_Update(SignatureEntryScene *s) {
    s32 touch;

    touch = TouchBtnMgr_Update(s->btnMgr);
    if (s->docDialog != 0) {
        s->btnKeyEnabled = (s->docDialog->textState == 1);
    }
    SignatureEntry_RenderFrame(s);
    DocDialog_Update(s->docDialog);

    if (s->field_6e0 != 0) {
        Canvas_Update(s->field_6dc);
        JobWorker_PollBusy(s->field_6e0);
        if (g_TouchState.touch == 0 && g_PrevTouchState.touch != 0) {
            JobWorker_Enqueue(s->field_6e0, Canvas_GetPixelBuffer(s->field_6dc), 0x100, 0xc0, s->field_6e4, 0xa0, 0x78);
        }
    }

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
                s->state = 0x64;
                s->timer = -1;
                TouchBtnMgr_AddButton(s->btnMgr, 2, 0, 0xe0, 0x80, 0x20, 0x40);
                s->btnKeyMask = 0xcf3;
                s->btnKeyId = 2;
                break;
            }
        }
        break;
    case 0x64:
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0 && touch == 2) {
            switch (s->docDialog->textState == 1) {
            case 0:
                break;
            default:
                DocDialog_AdvancePage(s->docDialog);
                s->field_6c4 = touch;
                s->field_6c0 = 0x14;
                Audio_PlaySfx(0x13);
                break;
            }
        }
        switch (s->docDialog->textState == 4) {
        case 0:
            break;
        default:
            s->field_6c4 = -1;
            s->field_6d4 = 1;
            TouchBtnMgr_RemoveButton(s->btnMgr, 2);
            Canvas_AddDrawRect(s->field_6dc, 0x68, 8, 0x40, 0xb0);
            if (g_ProfileCreatePendingFlag != 0) {
                s->field_6d0 = 1;
                TouchBtnMgr_AddButton(s->btnMgr, 2, 0, 0xe0, 0x80, 0x20, 0x40);
                s->btnKeyMask = 0xcf3;
                s->btnKeyId = 2;
                g_ProfileCreatePendingFlag = 0;
            }
            s->state = 1;
            s->timer = -1;
            FileLoader_LoadWithCallback(&data_020c9954, (void *)Gfx_LoadSubBg0Scr, 0, 0, 0);
            break;
        }
        if (s->field_6c0 == 0) {
            s->field_6c4 = -1;
        }
        s->field_6c0 = Math_MaxInt(s->field_6c0 - 1, 0);
        break;
    case 1:
        if (TouchBtnMgr_IsHeld(s->btnMgr) != 0 && touch == 0) {
            s->field_6d0 = 1;
            TouchBtnMgr_AddButton(s->btnMgr, 2, 0, 0xe0, 0x80, 0x20, 0x40);
        }
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
            s->field_6c4 = touch;
            s->field_6cc = 1;
            if (touch == 1) {
                s->state = 4;
                Canvas_Clear(s->field_6dc, 0);
                s->field_6d0 = 0;
                TouchBtnMgr_RemoveButton(s->btnMgr, 2);
                Audio_PlaySeq(0x16);
            } else if (touch == 2) {
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                if (g_CurSceneId == SCENE_SIGNATURE_ENTRY) {
                    s->field_6c8 = 0x3c;
                } else {
                    s->field_6c8 = 0x3d;
                }
                Audio_PlaySeq(0x11);
            }
        }
        break;
    case 2:
        {
            s32 prev = s->field_6cc;
            s->field_6cc = (touch != -1) ? 1 : 0;
            if (prev != s->field_6cc) {
                SpriteGroup_ResetSlotAnims(s, 1, 0);
            }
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
            void *w = s->field_6e0;
            if (w != 0) {
                JobWorker_Destroy(w);
                AppHeap_FreeObj(w);
            }
            s->field_6e0 = 0;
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
                {
                    void *buf = AppHeap_AllocArray(0x6000);
                    s32 sz = Image_Compress4bppTo1bpp(Canvas_GetPixelBuffer(s->field_6dc), buf, 0x6000, 0x6fb);
                    if (sz < 0x6fc) {
                        MI_CpuCopy8(buf, *g_SignatureSaves[4], sz);
                        (*g_SignatureSaves[4])->size = sz;
                        g_ProfileCreatePendingFlag = 1;
                    }
                    AppHeap_FreeArray(buf);
                    g_NextSceneId = s->field_6c8;
                }
                break;
            }
        }
        break;
    case 4:
        {
            s32 prev = s->field_6cc;
            s->field_6cc = (touch != -1) ? 1 : 0;
            if (prev != s->field_6cc) {
                s->state = 1;
                s->field_6c4 = touch;
            }
        }
        break;
    }

    s->timer++;
    if (s->field_6e0 != 0) {
        void *src;
        MI_DmaCopy32(GXi_DmaId, s->field_6e4, G2_GetBG3CharPtr(), 0x6000);
        src = Canvas_GetPixelBuffer(s->field_6dc);
        MI_DmaCopy32(GXi_DmaId, src, G2S_GetBG1CharPtr(), 0x6000);
    }
}

void SignatureEntry_RenderFrame(SignatureEntryScene *s) {
    if (s->state == 0 || s->state == 0x64) {
        switch (s->docDialog->textState == 1) {
        default:
            goto draw_btn;
        case 0:
            if (s->field_6c0 != 0) {
            draw_btn:
                SpriteGroup_SelectSprite(s, 1, 1, (s->field_6c4 == 2) ? 5 : 4);
            } else {
                SpriteGroup_SelectSprite(s, 1, 1, 0xb);
            }
            break;
        }
    } else {
        if (s->field_6d0 != 0) {
            SpriteGroup_SelectSprite(s, 1, 1, (s->field_6c4 == 2) ? 3 : 2);
        } else {
            SpriteGroup_SelectSprite(s, 1, 1, 0xa);
        }
    }

    s->renderAnimFlag = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
    s->renderX = 0x100000;
    s->renderY = 0xc0000;
    SpriteGroup_SubmitSprite(s);

    if (s->field_6d4 != 0) {
        SpriteGroup_SelectSprite(s, 1, 0, (s->field_6c4 == 1) ? 0x11 : 0x10);
        s->renderX = 0x80000;
        s->renderY = 0x60000;
        SpriteGroup_SubmitSprite(s);

        SpriteGroup_SelectSprite(s, 1, 0, 0xf);
        s->renderX = 0x80000;
        s->renderY = 0x60000;
        SpriteGroup_SubmitSprite(s);
    }

    SpriteGroup_FlushPanel(s, 1);
}