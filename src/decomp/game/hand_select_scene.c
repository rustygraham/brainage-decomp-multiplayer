#include "game/scene_ids.h"
#include "sdk/nnsys.h"
#include "game/doc_dialog.h"
#include "game/wireless.h"
#include "game/profile_scenes.h"
#include "game/ui_framework.h"
#include "sdk/nitro.h"
#include "game/menus.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;


extern s32 g_AppMode;
extern WhCommCtx *g_WhCommCtx;
extern s32 g_WirelessHandSelectCount;
extern s32 g_FadeMode;
extern s32 g_FadeNextMode;
extern s32 g_FadeDirection;
extern s32 g_FadeScreenMask;
extern s32 g_FadeDuration;
extern s32 g_FadeTimer;
extern u8 g_IsLeftHanded;
extern s32 g_CurSceneId;
extern s32 g_PlayMode;
extern s32 g_LastGameSceneId;
extern s32 g_NextSceneId;
extern s32 g_WhCommDisconnectFlag;

extern const s8 data_020c9698[];
extern const s8 data_020c96bc[];
extern const s8 data_020c96e0[];
extern const s8 data_020c9700[];
extern const s8 data_020c971c[];
extern const s8 data_020c9738[];
extern const s8 data_020c9758[];
extern const s8 data_020c9778[];
extern const s8 data_020c9794[];

extern void WhComm_SetSendPacket(void *ctx, s32 a1, s32 a2);
extern s32 WhComm_GetRecvPacket(void *ctx, s32 aid, void *out_hdr, void *out_payload);
extern void *Audio_PlaySfx(s32 arg);
extern s32 Math_MaxInt(s32 value, s32 floor);
extern void *Audio_PlaySeq(s32 arg);
extern void *AppHeap_AllocObj(u32 sz);
extern DocDialog *DocDialog_Create(void *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern void Fade_SetBlank(s32 a0);
extern void FileLoader_LoadWithCallback(const void *input, void *callback, u32 offset, void *argument, u32 count);
extern const void *Locale_FormatAssetPath(const void *format, s32 arg);
extern void Gfx_LoadSubBg0Scr(const void *src, u32 off, u32 size);
extern void AppHeap_FreeObj(void *p);

void HandSelect_RenderFrame(HandSelectScene *s);
void WhComm_SetDisconnectFlag(s32 val);

HandSelectScene *HandSelect_Destroy(HandSelectScene *s) {
    DocDialog *p = s->docDialog;
    if (p != 0) {
        DocDialog_Destroy(p);
        AppHeap_FreeObj(p);
    }
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    TouchBtnMgr_Destroy(s->btnMgr);
    SpriteGroup_Destroy(s);
    return s;
}

void HandSelect_InitScene(HandSelectScene *s) {
    DocDialog *p;

    switch (g_AppMode) {
    case APP_MODE_DAILY_TRAINING:
        if (g_CurSceneId == SCENE_OPTION_HAND_SELECT) {
            p = (DocDialog *)AppHeap_AllocObj(0x860);
            if (p != 0) {
                p = DocDialog_Create(p, g_AppMode, 3, 4, 6, 1, 0, 1, 0);
            }
            s->docDialog = p;
            MenuBg_LoadHeaderBelt(Gfx_LoadSubBg0Scr, 0, GXS_LoadBG0Char, 0, 0, 0, GXS_LoadBGPltt, g_AppMode, 0);
        } else {
            p = (DocDialog *)AppHeap_AllocObj(0x860);
            if (p != 0) {
                p = DocDialog_Create(p, g_AppMode, 3, 0, 4, 1, 0, 1, 0);
            }
            s->docDialog = p;
            MenuBg_LoadHeaderBelt(Gfx_LoadSubBg0Scr, 0, GXS_LoadBG0Char, 0, 0, 2, GXS_LoadBGPltt, g_AppMode, 0);
        }
        break;
    case APP_MODE_QUICK_PLAY:
        if (g_PlayMode == PLAY_MODE_QUICK_CALC) {
            p = (DocDialog *)AppHeap_AllocObj(0x860);
            if (p != 0) {
                p = DocDialog_Create(p, g_AppMode, 3, 3, 0, 1, 0, 1, 0);
            }
            s->docDialog = p;
        } else {
            p = (DocDialog *)AppHeap_AllocObj(0x860);
            if (p != 0) {
                p = DocDialog_Create(p, g_AppMode, 3, 5, 1, 1, 0, 1, 0);
            }
            s->docDialog = p;
        }
        MenuBg_LoadHeaderBelt(Gfx_LoadSubBg0Scr, 0, GXS_LoadBG0Char, 0, 0, 0, GXS_LoadBGPltt, g_AppMode, 0);
        break;
    case APP_MODE_WIRELESS:
        p = (DocDialog *)AppHeap_AllocObj(0x860);
        if (p != 0) {
            p = DocDialog_Create(p, g_AppMode, 3, 3, 4, 1, 0, 1, 0);
        }
        s->docDialog = p;
        MenuBg_LoadHeaderBelt(Gfx_LoadSubBg0Scr, 0, GXS_LoadBG0Char, 0, 0, 3, GXS_LoadBGPltt, g_AppMode, 0);
        break;
    }

    DocDialog_Init(s->docDialog);
    REG_DISPCNT_SUB &= 0xffcfffef;
    Fade_SetBlank(0);
    FileLoader_LoadWithCallback(data_020c9698, GXS_LoadOBJ, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020c96bc, -1), GXS_LoadOBJ, 0, (void *)0x2000, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020c96e0, -1), GXS_LoadOBJ, 0, (void *)0x7000, 0x1000);
    FileLoader_LoadWithCallback(data_020c9700, GXS_LoadOBJPltt, 0, (void *)0, 0);
    FileLoader_LoadWithCallback(data_020c971c, GXS_LoadOBJPltt, 0x1a0, (void *)0x1a0, 0x40);
    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, data_020c9738, data_020c9758);
    SpriteGroup_LoadSlot(s, 1, 1, data_020c9778, data_020c9794);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);
    TouchBtnMgr_Reset(s->btnMgr);
    if (g_AppMode != APP_MODE_WIRELESS) {
        TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0xe0, 8, 0x20, 0x40);
    }
    TouchBtnMgr_AddButton(s->btnMgr, 1, 1, 0x78, 0x30, 0x28, 0x2c);
    TouchBtnMgr_AddButton(s->btnMgr, 2, 1, 0x78, 0x90, 0x28, 0x2c);
    TouchBtnMgr_AddButton(s->btnMgr, 0x64, 0, 0xe0, 0x80, 0x20, 0x40);
    s->btnKeyMask = 0xcf3;
    s->btnKeyId = 0x64;
    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->field_6c4 = -1;
    s->field_6b0 = 0;
    s->field_6cc = 0;
    s->field_6e4 = 0;
    s->field_6e6 = 8;
    s->field_6d0 = g_IsLeftHanded;
    s->field_6d4 = 0;
    s->field_6d8 = 0;
    s->field_6dc = 0;
    if (g_AppMode == APP_MODE_WIRELESS) {
        s->state = -1;
    }
    if (g_AppMode == APP_MODE_WIRELESS && NNS_SndPlayerCountPlayingSeqBySeqNo(5) == 0) {
        Audio_PlaySeq(5);
    }
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
}

void WhComm_SetDisconnectFlag(s32 val) {
    g_WhCommDisconnectFlag = val;
}

void HandSelect_Update(HandSelectScene *s) {
    s32 btn;
    s32 i;

    btn = TouchBtnMgr_Update(s->btnMgr);
    if (s->docDialog != 0) {
        s->btnKeyEnabled = (s->docDialog->textState == 1);
    }
    HandSelect_RenderFrame(s);
    DocDialog_Update(s->docDialog);

    if (g_AppMode == APP_MODE_WIRELESS) {
        WhPacketHdr hdr;
        s32 ok;
        u32 mask;
        s32 j;
        g_WhCommCtx->pktSize = 4;
        WhComm_SetSendPacket(g_WhCommCtx, 0, 0);
        ok = WhComm_GetRecvPacket(g_WhCommCtx, 0, &hdr, 0);
        mask = hdr.flags;
        if (ok != 0) {
            for (j = 0; j < 16; j++) {
                if ((mask & (1 << j)) != 0) {
                    if (WhComm_GetRecvPacket(g_WhCommCtx, j, &hdr, 0) != 0) {
                        if (hdr.cmd == 3) {
                            g_WhCommCtx->abortFlag = 1;
                            WhComm_SetDisconnectFlag(1);
                            break;
                        }
                    }
                }
            }
        }
    }

    if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
        switch (s->docDialog->textState == 1) {
        default:
            if (btn == 0x64) {
                DocDialog_AdvancePage(s->docDialog);
                s->field_6c0 = 0x14;
                s->field_6c4 = btn;
                Audio_PlaySfx(0x13);
            }
            break;
        case 0:
            break;
        }
    }

    if (s->field_6c0 == 0 && s->field_6c4 == 0x64) {
        s->field_6c4 = -1;
    }
    s->field_6c0 = Math_MaxInt(s->field_6c0 - 1, 0);

    switch (s->state) {
    case -1:
        if (s->timer >= 0x1e) {
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 0:
        if (s->timer == 0) {
            if (g_AppMode == APP_MODE_WIRELESS && g_WirelessHandSelectCount == 0) {
                if (g_FadeMode == 0) {
                    g_FadeMode = g_FadeNextMode;
                    g_FadeDirection = 1;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x1e;
                    g_FadeTimer = 0;
                }
                g_WirelessHandSelectCount++;
            } else {
                if (g_FadeMode == 0) {
                    g_FadeMode = g_FadeNextMode;
                    g_FadeDirection = 1;
                    g_FadeScreenMask = 3;
                    g_FadeDuration = 0x10;
                    g_FadeTimer = 0;
                }
            }
        } else {
            switch (g_FadeMode == 0) {
            default:
                s->state = -10;
                s->timer = -1;
                break;
            case 0:
                break;
            }
        }
        break;
    case -10:
        switch (s->docDialog->textState == 4) {
        default:
            s->state = 1;
            s->timer = -1;
            break;
        case 0:
            break;
        }
        break;
    case 1:
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0 && btn != 0x64) {
            s->field_6c4 = btn;
            s->field_6cc = 1;
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
            for (i = 0; i < 3; i++) {
                if (i != btn) {
                    TouchBtnMgr_RemoveButton(s->btnMgr, i);
                }
            }
            if (g_AppMode != APP_MODE_WIRELESS) {
                TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0xe0, 8, 0x20, 0x40);
            }
            if (btn == 0) {
                Audio_PlaySfx(0);
                s->field_6c8 = 0x37;
                s->field_6dc = 1;
            } else if (g_IsLeftHanded != 0) {
                Audio_PlaySeq(0x11);
                if (btn == 1) {
                    s->field_6c8 = 0x57;
                    s->field_6d4 = 1;
                } else if (btn == 2) {
                    s->state = 4;
                    s->field_6d8 = 1;
                    DocDialog_EnqueueMessage(s->docDialog, 0xc6);
                    DocDialog_AdvancePage(s->docDialog);
                }
            } else {
                Audio_PlaySeq(0x11);
                if (btn == 1) {
                    s->state = 4;
                    s->field_6d4 = 1;
                    if (g_CurSceneId == SCENE_OPTION_HAND_SELECT) {
                        DocDialog_EnqueueMessage(s->docDialog, 0xc6);
                    } else if (g_AppMode == APP_MODE_DAILY_TRAINING) {
                        DocDialog_EnqueueMessage(s->docDialog, 4);
                    } else {
                        DocDialog_EnqueueMessage(s->docDialog, 0xc6);
                    }
                    DocDialog_AdvancePage(s->docDialog);
                } else if (btn == 2) {
                    s->field_6c8 = 0x57;
                    s->field_6d8 = 1;
                }
            }
        }
        break;
    case 4:
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0 && btn == 0) {
            s->field_6c4 = btn;
            s->field_6dc = 1;
            s->field_6c8 = 0x37;
            s->state = 3;
            s->timer = -1;
            Audio_PlaySfx(0);
            break;
        }
    case 2:
        switch (s->docDialog->textState == 4) {
        default:
            if (s->timer > 0xf) {
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                if (s->state == 5) {
                    TouchBtnMgr_Reset(s->btnMgr);
                    if (g_AppMode != APP_MODE_WIRELESS) {
                        TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0xe0, 8, 0x20, 0x40);
                    }
                    s->field_6e4 = 1;
                }
            }
            break;
        case 0:
            break;
        }
        break;
    case 5:
    case 6:
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0 && btn != 0x64) {
            s->field_6c4 = btn;
            s->field_6cc = 1;
            s->state = 2;
            s->timer = -1;
            for (i = 0; i < 2; i++) {
                if (i != btn) {
                    TouchBtnMgr_RemoveButton(s->btnMgr, i);
                }
            }
            if (btn == 0) {
                s->field_6dc = 1;
                s->field_6c8 = 0x37;
                Audio_PlaySfx(0);
            } else if (btn == 1) {
                Audio_PlaySeq(0x11);
                s->field_6c8 = 0x57;
                s->field_6d0 = g_IsLeftHanded ^ 1;
            }
        }
        if (s->state <= 5) {
            if (s->timer > 0x14) {
                if (s->timer == 0x15) {
                    Audio_PlaySfx(0x2a);
                }
                s->field_6e6 += 0x180;
                if (s->field_6e6 >= 0x8000) {
                    s->field_6e6 = 0x8000;
                }
            }
            if (s->timer > 0xb4) {
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                s->field_6c4 = -1;
                TouchBtnMgr_AddButton(s->btnMgr, 1, 1, 0x78, 0x60, 0x20, 0x50);
                s->field_6e4 = 2;
            }
        }
        break;
    case 3:
        if (s->timer == 0) {
            if (s->field_6dc != 0) {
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
            default:
                if (g_AppMode == APP_MODE_WIRELESS) {
                    if (g_PlayMode == PLAY_MODE_VS_CALC) {
                        s->state = 0x64;
                        s->timer = -1;
                        g_IsLeftHanded = (s->field_6d0 != 0);
                        break;
                    }
                } else if (g_AppMode == APP_MODE_QUICK_PLAY) {
                    if (s->field_6c4 == 0) {
                        s->field_6c8 = 4;
                    } else if (g_PlayMode == PLAY_MODE_QUICK_CALC) {
                        s->field_6c8 = 0x41;
                        g_LastGameSceneId = SCENE_CALC_20;
                    } else {
                        s->field_6c8 = 0x85;
                    }
                }
                g_IsLeftHanded = (s->field_6d0 != 0);
                if (g_CurSceneId == SCENE_OPTION_HAND_SELECT) {
                    s->field_6c8 = 0x4a;
                }
                if (s->field_6c8 == 0x57 && g_CurSceneId == SCENE_HAND_SELECT_ALT) {
                    s->field_6c8 = 0x5c;
                }
                g_NextSceneId = s->field_6c8;
                break;
            case 0:
                break;
            }
        }
        break;
    case 0x64:
        if (s->timer >= 0x1e) {
            s->field_6c8 = 0xb;
            g_NextSceneId = s->field_6c8;
        }
        break;
    }

    s->timer++;
}

void HandSelect_RenderFrame(HandSelectScene *s) {
    if (g_AppMode != APP_MODE_WIRELESS) {
        SpriteGroup_SelectSprite(s, 1, 1, (s->field_6c4 == 0) ? 1 : 0);
        s->renderX = 0x100000;
        s->renderY = 0;
        SpriteGroup_SubmitSprite(s);
    }

    if (g_AppMode == APP_MODE_DAILY_TRAINING && g_CurSceneId != SCENE_OPTION_HAND_SELECT) {
        s32 idx;
        switch (s->docDialog->textState == 1) {
        default:
            goto use_btn;
        case 0:
            if (s->field_6c0 != 0) {
            use_btn:
                idx = (s->field_6c4 == 0x64) ? 5 : 4;
            } else {
                idx = 0xb;
            }
            break;
        }
        SpriteGroup_SelectSprite(s, 1, 1, idx);
        s->renderAnimFlag = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
        s->renderX = 0x100000;
        s->renderY = 0xc0000;
        SpriteGroup_SubmitSprite(s);
    }

    if (s->field_6e4 == 0) {
        if (s->state >= 1) {
            s32 v;
            SpriteGroup_SelectSprite(s, 1, 0, (s->field_6d4 != 0) ? 1 : 0);
            v = (s->field_6c4 == 1);
            s->renderAnimFlag = v;
            if (v != 0) {
                NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
            }
            s->renderX = 0x80000;
            s->renderY = 0x60000;
            SpriteGroup_SubmitSprite(s);

            SpriteGroup_SelectSprite(s, 1, 0, (s->field_6d8 != 0) ? 4 : 3);
            v = (s->field_6c4 == 2);
            s->renderAnimFlag = v;
            if (v != 0) {
                NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
            }
            s->renderX = 0x80000;
            s->renderY = 0x60000;
            SpriteGroup_SubmitSprite(s);
        }
    } else if (s->field_6e4 == 1) {
        SpriteGroup_SelectSprite(s, 1, 0, 6);
        s->renderX = 0x80000;
        s->renderY = 0x60000;
        s->renderField270 = 1;
        s->renderRot = s->field_6e6;
        SpriteGroup_SubmitSprite(s);
    } else {
        s32 v;
        SpriteGroup_SelectSprite(s, 1, 0, (s->field_6c4 == 1) ? 8 : 7);
        v = (s->field_6c4 == 1);
        s->renderAnimFlag = v;
        if (v != 0) {
            NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
        }
        s->renderX = 0x40000;
        s->renderY = 0x60000;
        SpriteGroup_SubmitSprite(s);
    }

    SpriteGroup_FlushPanel(s, 1);
}