#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/doc_dialog.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u8 pad0[0x290];
    u8 btn_mgr[0x420];
    s32 f6b0;
    s32 state;
    s32 timer;
    s32 f6bc;
    s32 f6c0;
    s32 f6c4;
    s32 f6c8;
    u8 buf_6cc[0x6000];
    s32 f66cc;
    s32 f66d0;
    s32 f66d4;
    void *f66d8;
    void *f66dc;
} StampScene;

typedef struct {
    u8 pad0[0x250];
    void *f250;
    s32 f254;
    s32 f258;
    s32 f25c;
    u8 pad260[8];
    s32 f268;
    u8 pad26c[0x24];
    u8 btn_mgr[0x420];
    s32 f6b0;
    s32 state;
    s32 timer;
    s32 f6bc;
    s32 f6c0;
    s32 f6c4;
    s32 f6c8;
    void *f6cc;
    s32 f6d0;
    s32 f6d4;
    s32 f6d8;
    s32 f6dc;
} MenuScene;

void OptionMenu_RenderFrame(MenuScene *s);
extern void StampDesign_RenderSprites(StampScene *s);
extern void StampDesign_ApplyPresetTemplate(StampScene *s, s32 kind);
extern void StampDesign_SaveCustomStamp(StampScene *s);
extern void *DocDialog_Create(void *p, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern void FileLoader_ReadSlice(const void *input, s32 offset, void *dest, u32 count);
extern void StampDesign_LoadCustomStamp(StampScene *s);
extern void DocDialog_StartTextFadeOut(void *p);
extern void DocDialog_SetKawashimaAnim(void *p, s32 a1);


extern u32 data_020ca538;
extern u32 data_020ca558;
extern u32 data_020ca57c;
extern u32 data_020ca5a0;
extern u32 data_020ca5c0;
extern u32 data_020ca5e4;
extern u32 data_020ca608;
extern u32 data_020ca628;
extern u32 data_020ca64c;
extern u32 data_020ca66c;
extern u32 data_020ca68c;
extern u32 data_020ca6ac;

void OptionMenu_Update(MenuScene *s) {
    s32 btn;
    s32 i;

    btn = TouchBtnMgr_Update(&s->btn_mgr);
    OptionMenu_RenderFrame(s);
    DocDialog_Update(s->f6cc);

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
                s->f6bc = 0;
                s->f6c0 = 0;
                break;
            }
        }
        break;
    case 1:
        if (TouchBtnMgr_IsTriggered(&s->btn_mgr) != 0) {
            s->f6c4 = btn;
            s->f6d0 = 1;
            for (i = 0; i < 5; i++) {
                if (i != btn) {
                    TouchBtnMgr_RemoveButton(&s->btn_mgr, i);
                }
            }
            switch (btn) {
            case 0:
                s->state++;
                s->timer = -1;
                s->f6bc = 0;
                s->f6c0 = 0;
                s->f6dc = 1;
                s->f6c8 = 0x18;
                Audio_PlaySfx(0);
                Audio_StopBgm(0x28);
                break;
            case 1:
                s->state = 4;
                s->timer = -1;
                s->f6c8 = 0x4a;
                Audio_PlaySeq(0x11);
                break;
            case 2:
                s->state = 4;
                s->timer = -1;
                s->f6c8 = 0x4e;
                Audio_PlaySeq(0x11);
                break;
            case 3:
                s->state = 4;
                s->timer = -1;
                s->f6c8 = 0x46;
                Audio_PlaySeq(0x11);
                break;
            case 4:
                s->state = 4;
                s->timer = -1;
                s->f6c8 = 0x4b;
                Audio_PlaySeq(0x11);
                break;
            case 5:
                s->state = 4;
                s->timer = -1;
                s->f6c8 = 0x6f;
                Audio_PlaySeq(0x11);
                Audio_StopBgm(0x28);
                break;
            }
        }
        break;
    case 2:
        if (s->timer > 0xf) {
            s->state++;
            s->timer = -1;
            s->f6bc = 0;
            s->f6c0 = 0;
        }
        break;
    case 3:
        if (s->timer == 0) {
            if (s->f6dc != 0) {
                if (g_FadeMode == 0) {
                    g_FadeMode = 4;
                    g_FadeDirection = 0;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x10;
                    g_FadeTimer = 0;
                }
            } else {
                if (g_FadeMode == 0) {
                    g_FadeMode = 3;
                    g_FadeDirection = 0;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x10;
                    g_FadeTimer = 0;
                }
            }
        } else {
            switch (g_FadeMode == 0) {
            case 0:
                break;
            default:
                g_NextSceneId = s->f6c8;
                break;
            }
        }
        break;
    case 4:
        s->state = 2;
        s->timer = -1;
        DocDialog_StartTextFadeOut(s->f6cc);
        DocDialog_SetKawashimaAnim(s->f6cc, 0xa);
        break;
    }

    s->timer++;
}

void OptionMenu_RenderFrame(MenuScene *s) {
    SpriteGroup_SelectSprite(s, 1, 1, s->f6c4 == 0);
    s->f258 = 0x100000;
    s->f25c = 0;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, s->f6c4 == 1);
    s->f268 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->f250, 0x1000);
    s->f258 = 0xd4000;
    s->f25c = 0x60000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, (s->f6c4 == 2) ? 3 : 2);
    s->f268 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->f250, 0x1000);
    s->f258 = 0xa0000;
    s->f25c = 0x60000;
    SpriteGroup_SubmitSprite(s);

    if (s->f6d4 != 0) {
        SpriteGroup_SelectSprite(s, 1, 0, (s->f6c4 == 3) ? 5 : 4);
    } else {
        SpriteGroup_SelectSprite(s, 1, 0, 0xa);
    }
    s->f268 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->f250, 0x1000);
    s->f258 = 0x6c000;
    s->f25c = 0x60000;
    SpriteGroup_SubmitSprite(s);

    if (s->f6d8 != 0) {
        SpriteGroup_SelectSprite(s, 1, 0, (s->f6c4 == 4) ? 7 : 6);
    } else {
        SpriteGroup_SelectSprite(s, 1, 0, 0xb);
    }
    s->f268 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->f250, 0x1000);
    s->f258 = 0x38000;
    s->f25c = 0x48000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_SelectSprite(s, 1, 0, (s->f6c4 == 5) ? 9 : 8);
    s->f268 = 1;
    NNS_G2dSetCellAnimationCurrentFrame(s->f250, 0x1000);
    s->f258 = 0x38000;
    s->f25c = 0xa4000;
    SpriteGroup_SubmitSprite(s);

    SpriteGroup_FlushPanel(s, 1);
}

StampScene *StampDesign_Create(StampScene *s) {
    void *p;

    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(&s->btn_mgr);
    p = AppHeap_AllocObj(0x101b4);
    if (p != 0) {
        p = Canvas_Create(p);
    }
    s->f66dc = p;
    return s;
}

StampScene *StampDesign_Destroy(StampScene *s) {
    void *p;

    p = s->f66dc;
    if (p != 0) {
        Canvas_Destroy(p);
        AppHeap_FreeObj(p);
    }
    p = s->f66d8;
    if (p != 0) {
        DocDialog_Destroy(p);
        AppHeap_FreeObj(p);
    }
    SpriteGroup_UnloadSlot(s, 1, 0);
    TouchBtnMgr_Destroy(&s->btn_mgr);
    SpriteGroup_Destroy(s);
    return s;
}

void StampDesign_InitScene(StampScene *s) {
    void *p;
    u16 *scr;
    s32 y, x;

    p = AppHeap_AllocObj(0x860);
    if (p != 0) {
        p = DocDialog_Create(p, g_AppMode, 0xcd, 4, 2, 1, 0, 1, 0);
    }
    s->f66d8 = p;
    DocDialog_Init(s->f66d8);

    REG_DISPCNT_SUB &= ~0x00300010;
    Fade_SetBlank(0);

    FileLoader_LoadWithCallback(&data_020ca538, (void *)GXS_LoadBG1Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020ca558, -1), (void *)GXS_LoadBG1Char, 0, 0x6000, 0);
    FileLoader_LoadWithCallback(&data_020ca57c, (void *)Gfx_LoadSubBg1Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020ca5a0, (void *)GXS_LoadBGPltt, 0, 0, 0);

    MI_DmaFill32(GXi_DmaId, G2S_GetBG0CharPtr(), 0, 0x8000);

    scr = (u16 *)AppHeap_AllocArray(0x800);
    for (y = 0; y < 0x20; y++) {
        for (x = 0; x < 0x20; x++) {
            scr[y * 0x20 + x] = (u16)((y * 0x20 + x) | 0x8000);
        }
    }
    DC_FlushRange(scr, 0x800);
    Gfx_LoadSubBg0Scr(scr, 0, 0x800);
    AppHeap_FreeArray(scr);

    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020ca5c0, -1), (void *)GXS_LoadBG3Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020ca5e4, -1), (void *)Gfx_LoadSubBg3Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(&data_020ca608, (void *)GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020ca628, -1), (void *)GXS_LoadOBJ, 0, 0x6000, 0);
    FileLoader_LoadWithCallback(&data_020ca64c, (void *)GXS_LoadOBJPltt, 0, 0, 0);

    FileLoader_ReadSlice(&data_020ca66c, 0, s->buf_6cc, 0x6000);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, &data_020ca68c, &data_020ca6ac);

    Canvas_Init(s->f66dc, 2, 1, 0);
    Canvas_AddDrawRect(s->f66dc, 0x68, 0x30, 0x5f, 0x5f);

    TouchBtnMgr_Reset(&s->btn_mgr);
    TouchBtnMgr_AddButton(&s->btn_mgr, 0, 0, 0xe0, 8, 0x20, 0x40);
    TouchBtnMgr_AddButton(&s->btn_mgr, 2, 1, 0x48, 0x30, 0x10, 0x10);
    TouchBtnMgr_AddButton(&s->btn_mgr, 3, 1, 0x48, 0x60, 0x10, 0x10);
    TouchBtnMgr_AddButton(&s->btn_mgr, 4, 1, 0x48, 0x90, 0x10, 0x10);
    TouchBtnMgr_AddButton(&s->btn_mgr, 5, 1, 0x18, 0x60, 0x18, 0x60);
    TouchBtnMgr_AddButton(&s->btn_mgr, 0xa, 0, 0x68, 0x30, 0x5f, 0x5f);
    TouchBtnMgr_AttachCanvas(&s->btn_mgr, s->f66dc);

    s->state = 0;
    s->timer = 0;
    s->f6bc = 0;
    s->f6c0 = 0;
    s->f6c4 = -1;
    s->f6b0 = 0;
    s->f66cc = 0;
    s->f66d0 = 0;
    s->f66d4 = 0;
    StampDesign_LoadCustomStamp(s);

    REG_BG3CNT_SUB = (REG_BG3CNT_SUB & ~3) | 0;
    REG_BG0CNT_SUB = (REG_BG0CNT_SUB & ~3) | 1;
    REG_BG1CNT_SUB = (REG_BG1CNT_SUB & ~3) | 2;
    REG_BG2CNT_SUB = (REG_BG2CNT_SUB & ~3) | 3;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
}

void StampDesign_Update(StampScene *s) {
    s32 btn;
    s32 prev;
    void *src;

    btn = TouchBtnMgr_Update(&s->btn_mgr);
    StampDesign_RenderSprites(s);
    DocDialog_Update(s->f66d8);
    Canvas_Update(s->f66dc);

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
                s->f6bc = 0;
                s->f6c0 = 0;
                break;
            }
        }
        break;
    case 1:
        if (TouchBtnMgr_IsHeld(&s->btn_mgr) != 0 && btn == 0xa) {
            s->f66d4 = 1;
            TouchBtnMgr_AddButton(&s->btn_mgr, 1, 0, 0xe0, 0x78, 0x20, 0x40);
        }
        if (TouchBtnMgr_IsTriggered(&s->btn_mgr) != 0) {
            s->f6c4 = btn;
            s->f66cc = 1;
            switch (btn) {
            case 0:
                s->state++;
                s->timer = -1;
                s->f6bc = 0;
                s->f6c0 = 0;
                s->f6c8 = 0x49;
                Audio_PlaySfx(0);
                break;
            case 1:
                s->state++;
                s->timer = -1;
                s->f6bc = 0;
                s->f6c0 = 0;
                s->f6c8 = 0x49;
                Audio_PlaySeq(0x11);
                s->f66d0 = 1;
                break;
            case 2:
            case 3:
            case 4:
                s->state = 4;
                Canvas_Clear(s->f66dc, 0);
                StampDesign_ApplyPresetTemplate(s, btn);
                s->f66d4 = 1;
                TouchBtnMgr_AddButton(&s->btn_mgr, 1, 0, 0xe0, 0x78, 0x20, 0x40);
                Audio_PlaySfx(0x3c);
                break;
            case 5:
                s->state = 4;
                Canvas_Clear(s->f66dc, 0);
                s->f66d4 = 0;
                TouchBtnMgr_RemoveButton(&s->btn_mgr, 1);
                Audio_PlaySeq(0x16);
                break;
            }
        }
        break;
    case 2:
        if (s->f66d0 != 0) {
            StampDesign_SaveCustomStamp(s);
            s->f66d0 = 0;
        }
        prev = s->f66cc;
        s->f66cc = (btn != -1);
        if (prev != s->f66cc) {
            SpriteGroup_ResetSlotAnims(s, 1, 0);
        }
        if (s->timer > 0xf) {
            s->state++;
            s->timer = -1;
            s->f6bc = 0;
            s->f6c0 = 0;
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
                g_NextSceneId = s->f6c8;
                break;
            }
        }
        break;
    case 4:
        prev = s->f66cc;
        s->f66cc = (btn != -1);
        if (prev != s->f66cc) {
            s->state = 1;
            s->f6c4 = btn;
        }
        break;
    }

    s->timer++;
    src = Canvas_GetPixelBuffer(s->f66dc);
    MI_DmaCopy32(GXi_DmaId, src, G2S_GetBG0CharPtr(), 0x6000);
}
