#include "game/scene_ids.h"
#include "sdk/nnsys.h"
#include "game/doc_dialog.h"
#include "game/save_system.h"
#include "game/profile_scenes.h"
#include "game/ui_framework.h"
#include "sdk/nitro.h"
#include "game/engine.h"
#include "game/menus.h"
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef volatile u32 vu32;



typedef struct {
    s32 a;
    s32 b;
    s32 c;
    s32 d;
} RtcDate;

typedef struct {
    s32 a;
    s32 b;
    s32 c;
} RtcTime;


typedef void (*LoaderCb)(const void *src, u32 offset, u32 szByte);

extern void ProfileSelect_RenderFrame(ProfileSelectScene *s);
extern DocDialog *DocDialog_Create(DocDialog *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern void FileLoader_ReadSlice(const void *input, s32 offset, void *destination, u32 count);
extern void ProfileSelect_LoadSlotGraphics(ProfileSelectScene *s, s32 slot, void *buf);

extern RtcDate g_CurrentDate;
extern RtcTime g_ProfileSelectRtcTime;
extern s32 g_ReadingPassageIdx;
extern ProfileHeaderSave *g_ProfileHeaderSaves[4];
extern u8 g_SlotDayRecordHistory[];
extern s32 g_AppMode;
extern u8 data_020c8e38[];
extern u8 data_020c8e5c[];
extern u8 data_020c8e84[];
extern u8 data_020c8ea4[];
extern u8 data_020c8ec0[];
extern u8 data_020c8efc[];
extern u8 data_020c8edc[];
extern u8 data_020c8f38[];
extern u8 data_020c8f1c[];
extern u8 data_020c8f54[];

void ProfileSelect_InitScene(ProfileSelectScene *s) {
    DocDialog *dlg;
    s32 cnt;
    void *buf;
    s32 i;

    if (g_PlayMode == PLAY_MODE_SUDOKU) {
        dlg = (DocDialog *)AppHeap_AllocObj(0x860);
        if (dlg != 0) {
            dlg = DocDialog_Create(dlg, g_AppMode, 0xec, 5, 0, 1, 0, 1, 0);
        }
        s->docDialog = dlg;
    } else {
        dlg = (DocDialog *)AppHeap_AllocObj(0x860);
        if (dlg != 0) {
            dlg = DocDialog_Create(dlg, g_AppMode, 0x17, 0, 4, 1, 0, 1, 0);
        }
        s->docDialog = dlg;
    }
    DocDialog_Init(s->docDialog);

    REG_DISPCNT_SUB &= ~0x00300010;
    Fade_SetBlank(0);

    MenuBg_LoadHeaderBelt(Gfx_LoadSubBg0Scr, 0, GXS_LoadBG0Char, 0, 0, 2, GXS_LoadBGPltt, g_AppMode, 0);
    MenuBg_LoadHeaderBelt(Gfx_LoadSubBg1Scr, 0, GXS_LoadBG1Char, 0, 0, 2, 0, 0, 0);

    FileLoader_LoadWithCallback(data_020c8e38, GXS_LoadOBJ, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020c8e5c, -1), GXS_LoadOBJ, 0, 0x4000, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020c8e84, -1), GXS_LoadOBJ, 0, 0x7000, 0x1000);
    FileLoader_LoadWithCallback(data_020c8ea4, GXS_LoadOBJPltt, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020c8ec0, GXS_LoadOBJPltt, 0x1a0, 0x1a0, 0x40);

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, data_020c8edc, data_020c8efc);
    SpriteGroup_LoadSlot(s, 1, 1, data_020c8f1c, data_020c8f38);
    SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);

    cnt = 0;
    buf = AppHeap_AllocArray(0x6000);
    FileLoader_ReadSlice(data_020c8f54, 0, buf, 0x4000);
    for (i = 0; i < 4; i++) {
        if (g_ProfileHeaderSaves[i]->buf->isUsed == 1) {
            ProfileSelect_LoadSlotGraphics(s, i, buf);
            s->slotMap[cnt] = i;
            cnt++;
        }
    }
    s->usedCount = cnt;
    AppHeap_FreeArray(buf);

    for (i = 0; i < 4; i++) {
        if (g_ProfileHeaderSaves[i]->buf->isUsed != 1) {
            s->slotMap[cnt] = i;
            cnt++;
        }
    }

    if (s->usedCount == 0) {
        s->btnY[0] = 0xd4;
        s->btnY[1] = 0xa0;
        s->btnY[2] = 0x6c;
        s->btnY[3] = 0x38;
        s->btnY2[0] = 0x180;
        s->btnY2[1] = 0x180;
        s->btnY2[2] = 0x180;
        s->btnY2[3] = 0x180;
    } else if (s->usedCount == 1) {
        s->btnY[0] = 0xd8;
        s->btnY[1] = 0x9c;
        s->btnY[2] = 0x68;
        s->btnY[3] = 0x34;
        s->btnY2[0] = 0xd8;
        s->btnY2[1] = 0x180;
        s->btnY2[2] = 0x180;
        s->btnY2[3] = 0x180;
    } else if (s->usedCount == 2) {
        s->btnY[0] = 0xd8;
        s->btnY[1] = 0x9e;
        s->btnY[2] = 0x64;
        s->btnY[3] = 0x32;
        s->btnY2[0] = 0xd8;
        s->btnY2[1] = 0x9e;
        s->btnY2[2] = 0x180;
        s->btnY2[3] = 0x180;
    } else if (s->usedCount == 3) {
        s->btnY[0] = 0xdb;
        s->btnY[1] = 0xa2;
        s->btnY[2] = 0x69;
        s->btnY[3] = 0x30;
        s->btnY2[0] = 0xdb;
        s->btnY2[1] = 0xa2;
        s->btnY2[2] = 0x69;
        s->btnY2[3] = 0x180;
    } else {
        s->btnY[0] = 0xdc;
        s->btnY[1] = 0xa5;
        s->btnY[2] = 0x6e;
        s->btnY[3] = 0x37;
        s->btnY2[0] = 0xdc;
        s->btnY2[1] = 0xa5;
        s->btnY2[2] = 0x6e;
        s->btnY2[3] = 0x37;
    }

    for (i = 0; i < 3; i++) {
        s->animY[i] = 0x60;
    }

    TouchBtnMgr_Reset(s->btnMgr);
    TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0xe0, 8, 0x20, 0x40);
    TouchBtnMgr_AddButton(s->btnMgr, 0x64, 0, 0xe0, 0x80, 0x20, 0x40);
    s->btnKeyMask = 0x0cf3;
    s->btnKeyId = 0x64;

    for (i = 0; i < 4; i++) {
        if (g_PlayMode != PLAY_MODE_SUDOKU || i < s->usedCount) {
            TouchBtnMgr_AddButton(s->btnMgr, i + 1, 1, s->btnY[i] - 0x18, 0x60, 0x18, 0x5a);
        }
    }

    s->state = 0;
    s->subTimer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->selBtn = -1;
    s->field_6b0 = 0;
    s->field_6cc = 0;
    s->isBack = 0;
    s->field_6d4 = 0;
    s->selectedSlot = -1;

    if (NNS_SndPlayerCountPlayingSeqBySeqNo(1) == 0 && NNS_SndPlayerCountPlayingSeqBySeqNo(0) == 0 && NNS_SndPlayerCountPlayingSeqBySeqNo(2) == 0) {
        Audio_PlaySeq(1);
    }

    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
}

void ProfileSelect_Update(ProfileSelectScene *s) {
    s32 btn;

    btn = TouchBtnMgr_Update(s->btnMgr);
    if (s->docDialog != 0) {
        s->btnKeyEnabled = (s->docDialog->textState == 1) ? 1 : 0;
    }

    ProfileSelect_RenderFrame(s);
    DocDialog_Update(s->docDialog);

    switch (s->state) {
    case 0:
        if (s->subTimer == 0) {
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
                s->subTimer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                break;
            }
        }
        break;
    case 1:
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
            s->selBtn = btn;
            if (btn == 0x64) {
                switch (s->docDialog->textState == 1) {
                case 0:
                    break;
                default:
                    DocDialog_AdvancePage(s->docDialog);
                    s->field_6c0 = 0x14;
                    Audio_PlaySfx(0x13);
                    break;
                }
            } else {
                s32 i;
                s->field_6cc = 1;
                s->state++;
                s->subTimer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                for (i = 0; i < 5; i++) {
                    if (i != btn) {
                        TouchBtnMgr_RemoveButton(s->btnMgr, i);
                    }
                }
                if (btn == 0) {
                    s->nextScene = 3;
                    Audio_PlaySfx(0);
                    if (NNS_SndPlayerCountPlayingSeqBySeqNo(2) != 0) {
                        Audio_StopBgm(0x28);
                    }
                    s->isBack = 1;
                } else {
                    RtcDate date;
                    RtcTime time;
                    s32 slot;
                    RTC_GetDate(&date);
                    RTC_GetTime(&time);
                    g_CurrentDate.a = date.a;
                    g_CurrentDate.b = date.b;
                    g_CurrentDate.c = date.c;
                    g_CurrentDate.d = date.d;
                    g_ProfileSelectRtcTime.a = time.a;
                    g_ProfileSelectRtcTime.b = time.b;
                    g_ProfileSelectRtcTime.c = time.c;
                    g_ReadingPassageIdx = SaveSystem_DateToDayNumber(0) % 60;
                    s->selectedSlot = s->slotMap[btn - 1];
                    slot = s->selectedSlot;
                    g_ActiveSaveSlot = slot;
                    g_ReadingTextSetting = g_ProfileHeaderSaves[slot]->buf->readSetting;
                    SaveSystem_LoadSudokuData(slot);
                    if (g_SaveBackupReady == 0) {
                        MI_CpuFill8(g_SlotDayRecordHistory, 0, 0x3000);
                        if (g_PlayMode == PLAY_MODE_SUDOKU) {
                            s->nextScene = 0x7c;
                        } else {
                            s->nextScene = 0x18;
                        }
                        Audio_StopBgm(0x28);
                    } else if (btn < s->usedCount + 1) {
                        SaveSystem_LoadCurrentSlotHistory(g_ActiveSaveSlot);
                        s->nextScene = 0x67;
                        if (g_PlayMode != PLAY_MODE_SUDOKU && g_ProfileDaysPlayed[g_ActiveSaveSlot] >= 0x16e) {
                            s->state = 0x64;
                            s->subTimer = -1;
                            REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
                            TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0xe0, 8, 0x20, 0x40);
                            TouchBtnMgr_AddButton(s->btnMgr, 0x64, 0, 0xe0, 0x80, 0x20, 0x40);
                        }
                        s->field_6d4 = 1;
                    } else {
                        s->nextScene = 0x36;
                        Audio_StopBgm(0x28);
                    }
                    Audio_PlaySeq(0x11);
                }
            }
        }
        break;
    case 2:
        if (s->subTimer > 0xf) {
            s->state++;
            s->subTimer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 3:
    case 0x67:
    case 0x68:
        if (s->subTimer == 0) {
            if (s->isBack != 0) {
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
                if (s->selectedSlot >= 0) {
                    ProfileHeaderSave *p = g_ProfileHeaderSaves[g_ActiveSaveSlot];
                    g_IsLeftHanded = (p->buf->isLeftHanded != 0) ? 1 : 0;
                    g_ReadingTextSetting = p->buf->readSetting;
                }
                if (g_PlayMode != PLAY_MODE_SUDOKU && s->nextScene == 0x67) {
                    if (SaveSystem_HasFutureDateRecord() != 0) {
                        s->nextScene = 0x64;
                    }
                }
                if (s->field_6d4 != 0 && s->isBack == 0) {
                    s32 i;
                    for (i = 0; i < 4; i++) {
                        if (i != g_ActiveSaveSlot && g_ProfileHeaderSaves[i]->buf->isUsed == 1) {
                            SaveSystem_LoadSlotTodayRecord(i);
                        }
                    }
                }
                g_NextSceneId = s->nextScene;
                break;
            }
        }
        break;
    case 0x64: {
        DocDialog *d = s->docDialog;
        s32 st = d->textState;
        switch (st == 1) {
        case 0:
            switch (st == 4) {
            case 0:
                break;
            default:
                goto do_64;
            }
            break;
        default:
        do_64:
            DocDialog_EnqueueMessage(d, 0xa5);
            DocDialog_AdvancePage(s->docDialog);
            s->state++;
            s->subTimer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
            break;
        }
        break;
    }
    case 0x65:
        switch (s->docDialog->textState == 4) {
        case 0:
            break;
        default:
            s->state++;
            s->subTimer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
            break;
        }
        break;
    case 0x66:
        break;
    }

    s->field_6c0 = Math_Approach(s->field_6c0, 0, 1);

    if (s->state == 0x64 || s->state == 0x65 || s->state == 0x66) {
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
            if (btn == 0) {
                s->nextScene = 3;
                Audio_PlaySfx(0);
                if (NNS_SndPlayerCountPlayingSeqBySeqNo(2) != 0) {
                    Audio_StopBgm(0x28);
                }
                s->isBack = 1;
                if (s->state == 0x66) {
                    s->state = 0x67;
                    s->subTimer = -1;
                } else {
                    s->state = 0x68;
                    s->subTimer = -1;
                }
            } else if (btn == 0x64) {
                if (s->state == 0x65) {
                    switch (s->docDialog->textState == 1) {
                    case 0:
                        break;
                    default:
                        DocDialog_AdvancePage(s->docDialog);
                        s->field_6c0 = 0x14;
                        Audio_PlaySfx(0x13);
                        break;
                    }
                } else if (s->state == 0x66) {
                    s->state++;
                    s->subTimer = -1;
                    s->field_6bc = 0;
                    s->field_6c0 = 0;
                    s->field_6c0 = 0x3e8;
                    s->nextScene = 0x67;
                    Audio_PlaySfx(0x13);
                }
            }
        }
    }

    if (s->state > 1 && s->selBtn > 0) {
        if (s->animY[0] < 0x118) {
            s->animY[0] += 8;
        }
        if (s->animY[1] < 0xd8) {
            s->animY[1] += 8;
        }
        if (s->animY[2] < 0xa0) {
            s->animY[2] += 8;
        }
    }

    s->subTimer++;
}
