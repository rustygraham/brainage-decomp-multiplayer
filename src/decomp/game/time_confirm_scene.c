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

typedef struct {
    s32 v[4];
} Date4;


extern void TimeConfirm_RenderFrame(TimeConfirmScene *s);
extern DocDialog *DocDialog_Create(DocDialog *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern void FileLoader_ReadSlice(const void *input, s32 offset, void *destination, u32 count);
extern void Gfx_SetSubBg2Offset(s32 x, s32 y);

extern u8 g_AppSaveReadyFlag;
extern ProfileHeaderBlock **g_ProfileHeaderSaves[];
extern Date4 g_CurrentDate;
extern u32 data_020caf28;
extern u32 data_020caf44;
extern u32 data_020caf60;
extern u32 data_020caf84;
extern u32 data_020cafa8;
extern u32 data_020cafcc;
extern u32 data_020cafe8;
extern u32 data_020cb008;
extern u32 data_020cb024;
extern u32 data_020cb048;
extern u32 data_020cb06c;
extern u32 data_020cb08c;
extern u32 data_020cb0a8;
extern u32 data_020cb0c4;
extern u32 data_020cb0e8;
extern u32 data_020cb110;
extern u32 data_020cb130;
extern u32 data_020cb158;
extern u32 data_020cb1a0;
extern u32 data_020cb180;
extern u32 data_020cb1dc;
extern u32 data_020cb1c0;
extern u32 data_020cb214;
extern u32 data_020cb1f8;
extern s32 g_ProfileCreatePendingFlag;

TimeConfirmScene *TimeConfirm_Destroy(TimeConfirmScene *s) {
    {
        DocDialog *d = s->docDialog;
        if (d != 0) {
            DocDialog_Destroy(d);
            AppHeap_FreeObj(d);
        }
    }
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    SpriteGroup_UnloadSlot(s, 1, 2);
    TouchBtnMgr_Destroy(s->btnMgr);
    SpriteGroup_Destroy(s);
    return s;
}

void TimeConfirm_InitScene(TimeConfirmScene *s) {
    g_PlayMode = PLAY_MODE_FIRST_CHECK;

    if (g_CurSceneId == SCENE_TIME_CONFIRM) {
        DocDialog *d = (DocDialog *)AppHeap_AllocObj(0x860);
        if (d != 0) {
            d = DocDialog_Create(d, g_AppMode, 0, 0, 4, 1, 0, 1, 0);
        }
        s->docDialog = d;
    } else {
        DocDialog *d = (DocDialog *)AppHeap_AllocObj(0x860);
        if (d != 0) {
            d = DocDialog_Create(d, g_AppMode, 0x12, 0, 4, 1, 0, 1, 0);
        }
        s->docDialog = d;
    }

    DocDialog_Init(s->docDialog);
    REG_DISPCNT_SUB &= 0xffcfffef;
    Fade_SetBlank(0);

    MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg1Scr, 0, (void *)GXS_LoadBG1Char, 0, 0, 2, (void *)GXS_LoadBGPltt, g_AppMode, 0);
    FileLoader_LoadWithCallback(&data_020cafa8, (void *)GXS_LoadBG0Char, 0, 0, 0);

    if (g_CurSceneId == SCENE_TIME_CONFIRM) {
        FileLoader_LoadWithCallback(&data_020cafcc, (void *)GXS_LoadOBJ, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cafe8, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
        FileLoader_LoadWithCallback(&data_020cb008, (void *)GXS_LoadOBJPltt, 0, 0, 0);
    } else {
        FileLoader_LoadWithCallback(&data_020cb024, (void *)GXS_LoadOBJ, 0, 0, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cb048, -1), (void *)GXS_LoadOBJ, 0, 0x2800, 0);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cb06c, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
        FileLoader_LoadWithCallback(&data_020cb08c, (void *)GXS_LoadOBJPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(&data_020cb0a8, (void *)GXS_LoadOBJPltt, 0x1a0, 0x1a0, 0x40);
    }

    FileLoader_LoadWithCallback(&data_020cb0c4, (void *)Gfx_LoadSubBg0Scr, 0, 0, 0);
    FileLoader_ReadSlice(&data_020cb0e8, 0x2800, s->buf_6cc, 0x2800);
    FileLoader_LoadWithCallback(&data_020cb110, (void *)GXS_LoadBGPltt, 0xc0, 0xc0, 0x20);

    HW_DB_BG_PLTT_VU16[0x62] = 0x7fff;
    MI_DmaFill32(GXi_DmaId, G2S_GetBG2CharPtr(), 0, 0x4000);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cb130, -1), (void *)GXS_LoadBG2Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020cb158, -1), (void *)Gfx_LoadSubBg2Scr, 0, 0, 0);
    Gfx_SetSubBg2Offset(0, 4);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, &data_020cb180, &data_020cb1a0);
    SpriteGroup_LoadSlot(s, 1, 1, &data_020cb1c0, &data_020cb1dc);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);
    SpriteGroup_LoadSlot(s, 1, 2, &data_020cb1f8, &data_020cb214);
    HW_DB_BG_PLTT_VU16[0] = 0x7fff;

    TouchBtnMgr_Reset(s->btnMgr);
    TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0xe0, 8, 0x20, 0x40);
    TouchBtnMgr_AddButton(s->btnMgr, 3, 0, 0xe0, 0x80, 0x20, 0x40);
    s->btnKeyMask = 0xcf3;
    s->btnKeyId = 3;

    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->sel = -1;
    s->field_6b0 = 0;
    g_ProfileCreatePendingFlag = 0;
    s->field_2ecc = 0;
    s->field_2ed0 = 0;
    s->field_2ed4 = 0;
    s->field_2ee8 = 0;
    s->field_2eec = 0;

    if (g_CurSceneId == SCENE_TIME_CONFIRM) {
        s->field_2ed8 = 0;
        g_AppSaveReadyFlag = 0;
    } else {
        s->field_2ed8 = 1;
        TouchBtnMgr_AddButton(s->btnMgr, 1, 1, 0x18, 0x90, 0x14, 0x28);
        TouchBtnMgr_AddButton(s->btnMgr, 2, 1, 0x18, 0x30, 0x14, 0x28);
    }

    s->field_2ee0 = 0;
    if (g_ActiveSaveSlot >= 4) {
        g_ActiveSaveSlot = 0;
    }
    s->field_2edc = g_ActiveSaveSlot;

    if (NNS_SndPlayerCountPlayingSeqBySeqNo(3) == 0) {
        Audio_PlaySeq(3);
    }

    if (g_CurSceneId == SCENE_TIME_CONFIRM) {
        REG_BG0CNT_SUB = (REG_BG0CNT_SUB & ~3) | 1;
        REG_BG1CNT_SUB = (REG_BG1CNT_SUB & ~3) | 2;
        REG_BG2CNT_SUB &= ~3;
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1200;
    } else {
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
    }
}

static inline s32 count_active(void) {
    s32 i = 0;
    s32 cnt = 0;
    for (; i < 4; i++) {
        if ((*g_ProfileHeaderSaves[i])->isUsed == 1) {
            cnt = cnt + 1;
        }
    }
    return cnt;
}

void TimeConfirm_Update(TimeConfirmScene *s) {
    s32 touch;
    s32 i;

    touch = TouchBtnMgr_Update(s->btnMgr);
    if (s->docDialog != 0) {
        s->btnKeyEnabled = (s->docDialog->textState == 1);
    }
    TimeConfirm_RenderFrame(s);
    DocDialog_Update(s->docDialog);

    if (s->field_2ed8 == 0 && s->field_2ee0 <= 0x20) {
        SaveSystem_ClearSlotStep(s->field_2edc, s->field_2ee0);
        s->field_2ee0++;
        if (s->field_2ee0 > 0x20) {
            g_AppSaveReadyFlag = 1;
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
            s->sel = -1;
            if (g_CurSceneId == SCENE_TIME_CONFIRM_ALT) {
                s->field_6bc = 1;
            }
        }
        s->field_2ee8 = 0;
        s->field_2eec = 0;
        if (g_CurSceneId == SCENE_TIME_CONFIRM && s->field_6bc == 0) {
            switch (s->docDialog->textState == 1) {
            case 0:
                break;
            default:
                if (s->docDialog->pageIdx == 0) {
                    s->field_2ee8 = 1;
                }
                break;
            }
        }
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
            s->sel = touch;
            switch (touch) {
            case 0:
                {
                    s->field_2ecc = 1;
                    s->state++;
                    s->timer = -1;
                    s->field_6bc = 0;
                    s->field_6c0 = 0;
                    s->field_2ed0 = 1;
                    s->field_2ed4 = 1;
                    for (i = 0; i < 3; i++) {
                        if (i != touch) {
                            TouchBtnMgr_RemoveButton(s->btnMgr, i);
                        }
                    }
                    Audio_PlaySfx(0);
                    Audio_StopBgm(0x28);
                    if (count_active() == 0) {
                        s->nextScene = 3;
                    } else {
                        s->nextScene = 0x19;
                    }
                    s->field_2eec = 0;
                }
                break;
            case 1:
                {
                    Date4 d;
                    s->field_2ecc = 1;
                    s->state++;
                    s->timer = -1;
                    s->field_6bc = 0;
                    s->field_6c0 = 0;
                    s->field_2ed0 = 1;
                    for (i = 0; i < 3; i++) {
                        if (i != touch) {
                            TouchBtnMgr_RemoveButton(s->btnMgr, i);
                        }
                    }
                    RTC_GetDate(&d);
                    g_CurrentDate.v[0] = d.v[0];
                    g_CurrentDate.v[1] = d.v[1];
                    g_CurrentDate.v[2] = d.v[2];
                    g_CurrentDate.v[3] = d.v[3];
                    SaveSystem_LoadCurrentSlotHistory(s->field_2edc);
                    Audio_PlaySeq(0x11);
                    s->nextScene = 0x38;
                }
                break;
            case 2:
                s->field_2ecc = 1;
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                s->field_2ed0 = 1;
                for (i = 0; i < 3; i++) {
                    if (i != touch) {
                        TouchBtnMgr_RemoveButton(s->btnMgr, i);
                    }
                }
                Audio_PlaySeq(0x11);
                s->nextScene = 0x5a;
                break;
            case 3:
                switch (s->docDialog->textState == 1) {
                case 0:
                    break;
                default:
                    DocDialog_AdvancePage(s->docDialog);
                    s->field_6c0 = 0x14;
                    Audio_PlaySfx(0x13);
                    if (s->field_6bc == 1 && s->docDialog->pageIdx == 1) {
                        FileLoader_LoadWithCallback(&data_020caf28, (void *)GXS_LoadOBJPltt, 0, 0, 0);
                        FileLoader_LoadWithCallback(&data_020caf44, (void *)GXS_LoadOBJPltt, 0x1a0, 0x1a0, 0x40);
                        FileLoader_LoadWithCallback(&data_020caf60, (void *)GXS_LoadOBJ, 0, 0, 0);
                        FileLoader_LoadWithCallback(Locale_FormatAssetPath(&data_020caf84, -1), (void *)GXS_LoadOBJ, 0, 0x2800, 0);
                        TouchBtnMgr_AddButton(s->btnMgr, 1, 1, 0x18, 0x90, 0x14, 0x28);
                        TouchBtnMgr_AddButton(s->btnMgr, 2, 1, 0x18, 0x30, 0x14, 0x28);
                        s->field_2ed8 = 1;
                        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
                    }
                    break;
                }
                break;
            }
        }
        switch (s->docDialog->textState == 4) {
        case 0:
            break;
        default:
            if (s->field_6bc == 0) {
                DocDialog_EnqueueMessage(s->docDialog, 1);
                s->field_6bc++;
            }
            break;
        }
        s->field_6c0 = Math_MaxInt(s->field_6c0 - 1, 0);
        break;
    case 2:
        if (s->timer > 0xf) {
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 3:
        if (s->timer == 0) {
            if (s->field_2ed4 != 0) {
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
                g_NextSceneId = s->nextScene;
                break;
            }
        }
        break;
    }

    s->timer++;
}