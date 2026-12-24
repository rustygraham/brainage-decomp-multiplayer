#include "game/save_system.h"
#include "game/scene_ids.h"
#include "sdk/nnsys.h"
#include "game/doc_dialog.h"
#include "game/menu_scenes.h"
#include "game/ui_framework.h"
#include "sdk/nitro.h"
#include "game/engine.h"
#include "game/menus.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    s32 a[3];
} Tbl763A8;

typedef struct {
    u8 pad0[0x1c];
    s32 f1c;
    s32 year;
    s32 month;
} CalObj;


typedef struct {
    u8 pad0[0x109f4];
    void *f109f4[1];
} Obj7895C;


extern const Tbl763A8 data_020c7798;
extern const s32 data_020c7880[];
extern const s32 data_020c77a4[];
extern const s32 data_020c77fc[];
extern const s32 data_020c78a4[];
extern const s32 data_020c7838[];
extern const s32 data_020c77cc[];
extern const s32 data_020c78f4[];
extern CalObj *g_CalendarGlobal;
extern const s32 data_020c791c[];
extern const s32 data_020c78cc[];
extern s32 g_GameSelectSavedCursorB;
extern s32 g_GameSelectGraphIdx;
extern const s32 data_020c7814[];
extern const s32 data_020c77b4[];
extern s32 g_GameSelectSavedCursorA;
extern const s32 data_020c785c[];
extern const s32 data_020c77e4[];
extern s32 g_BrainAgeCheckMenuDoneFlag;
extern SaveDate g_CurrentDate;
extern s32 g_AppMode;

extern const s8 data_020d0b9c[];
extern const s8 data_020d0bc4[];
extern const s8 data_020d0bec[];
extern const s8 data_020d0c18[];
extern const s8 data_020d0c3c[];
extern const s8 data_020d0c68[];
extern const s8 data_020d0c94[];
extern const s8 data_020d0cc0[];
extern const s8 data_020d0cf0[];
extern const s8 data_020d0d1c[];
extern const s8 data_020d0d48[];
extern const s8 data_020d0d74[];
extern const s8 data_020d0d9c[];
extern const s8 data_020d0dc8[];
extern const s8 data_020d0de8[];
extern const s8 data_020d0e14[];
extern const s8 data_020d0e34[];
extern const s8 data_020d0e58[];
extern const s8 data_020d0e88[];
extern const s8 data_020d0ea4[];
extern const s8 data_020d0ecc[];
extern const s8 data_020d0ef4[];
extern const s8 data_020d0f18[];
extern const s8 data_020d0f3c[];
extern const s8 data_020d0f58[];

extern s32 Math_WrapInt(s32 value, s32 low, s32 high);
extern void RecordGraph_RenderSprites(void *s);
extern void Calendar_UpdateAndRender(CalObj *s, s32 a1, s32 a2);
extern void RecordGraph_Setup(void *s, s32 mode, s32 kind, s32 yr_arg, s32 mo_arg);
extern s32 SaveSystem_IsFirstTimePlayingGame(s32 slot, s32 bit);
extern s32 SaveSystem_IsFeatureUnlocked(s32 slot, s32 bit);
extern s32 SaveSystem_HasPlayedGameToday(s32 slot, s32 idx);
extern void BrainAgeCheck_SetCurrentTest(s32 val);
extern void Calendar_ShiftMonth(CalObj *cal, s32 delta);
extern u32 SaveSystem_GetEarliestPlayedDate(s32 idx);
extern void *RecordGraph_Create(void *s);
extern void Calendar_AllocGlobal(void);
extern void Calendar_Init(CalObj *s, s32 screen);
extern void Calendar_LoadStampGraphics(void *a0, s32 flag);
extern s32 Calendar_SetMonth(CalObj *s, s32 y, s32 m, s32 a3);
extern DocDialog *DocDialog_Create(void *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern void FileLoader_ReadToBuffer(const void *input, void *destination, u32 count, s32 a3);
extern s32 BrainAgeCheck_HasCompletedTest(s32 val);
extern void *RecordGraph_Destroy(void *s);
extern void Calendar_FreeGlobal(void);
extern s32 Image_Compress4bppTo1bpp(const void *input, void *output, s32 size, s32 maximum);
extern DrawingSave *DrawingSave_Create(DrawingSave *obj);
extern s32 DrawingSave_Write(DrawingSave *obj, s32 slot, s32 idx);
extern DrawingSave *DrawingSave_Destroy(DrawingSave *obj);

extern void GameSelect_RenderSprites(GameSelectScene *s);

void GameSelect_Update(GameSelectScene *s) {
    s32 btn;

    s->field_6e0 = TouchBtnMgr_Update(s->btnMgr);
    btn = s->field_6e0;
    if (s->docDialog != 0) {
        s->btnKeyEnabled = (s->docDialog->textState == 1);
    }
    GameSelect_RenderSprites(s);

    switch (s->state) {
    case 0:
        if (s->timer == 0) {
            s32 mask = s->field_748;
            if (g_FadeMode == 0) {
                g_FadeMode = g_FadeNextMode;
                g_FadeDirection = 1;
                g_FadeScreenMask = mask;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            switch (g_FadeMode == 0) {
            default:
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                break;
            case 0:
                break;
            }
        }
        break;
    case 1:
        if (s->field_6d4 == 0) {
            if (btn != 0) {
                s->field_6ec = 1;
            }
        } else {
            s->field_6ec = 0;
        }
        if (s->field_6d4 == s->field_6d0 - 3) {
            if (btn != 1) {
                s->field_6f0 = 1;
            }
        } else {
            s->field_6f0 = 0;
        }
        if (s->field_6e4 != 0) {
            break;
        }
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
            if (btn == 0) {
                s->field_77c = 1;
            } else if (btn == 1) {
                s->field_780 = 1;
            }
        }
        if (btn != 0) {
            s->field_77c = 0;
        }
        if (btn != 1) {
            s->field_780 = 0;
        }
        if (TouchBtnMgr_IsHeld(s->btnMgr) != 0) {
            switch (btn) {
            case 0:
                if (s->field_77c != 0 && s->field_6d4 != 0) {
                    s->sel = 0x64;
                    s->field_6d4 = Math_ClampInt(s->field_6d4 - 1, 0, s->field_6d0 - 1);
                    s->field_6e4 = 0x38000;
                    if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
                        Audio_PlaySfx(0x1a);
                    }
                }
                break;
            case 1:
                if (s->field_780 != 0 && s->field_6d4 != s->field_6d0 - 3) {
                    s->sel = 0x65;
                    s->field_6d4 = Math_ClampInt(s->field_6d4 + 1, 0, s->field_6d0 - 1);
                    s->field_6e4 = -0x38000;
                    if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
                        Audio_PlaySfx(0x1a);
                    }
                }
                break;
            }
        }
        s->field_6c0 = Math_Approach(s->field_6c0, 0, 1);
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
            s32 disable_others = 0;
            s->field_74c = 3;
            s->field_750 = 3;
            switch (btn) {
            case 5:
            case 6:
            case 7:
                switch (g_PlayMode) {
                case PLAY_MODE_GRAPH_CHECK:
                    s->field_778 = s->field_774;
                    s->field_774 = Math_WrapInt(s->field_6d4 + (btn - 5), 0, s->field_6d0 - 1);
                    if (s->field_778 != s->field_774) {
                        if (s->unlocked[s->field_774] == 0) {
                            s->field_774 = s->field_778;
                        } else {
                            s->field_6dc = 1;
                            RecordGraph_Setup(s->recordGraph, 0, data_020c791c[data_020c78a4[s->field_774]], s->field_764, s->field_768);
                            g_LastGameSceneId = data_020c78cc[data_020c78a4[s->field_774]];
                            Audio_PlaySeq(0x10);
                        }
                    }
                    break;
                case PLAY_MODE_GRAPH_TRAINING:
                case PLAY_MODE_GRAPH_ALL:
                    g_GameSelectSavedCursorB = s->field_6d4;
                    g_GameSelectGraphIdx = s->sel;
                    s->sel = Math_WrapInt(s->field_6d4 + (btn - 5), 0, s->field_6d0 - 1);
                    if (s->unlocked[s->sel] != 0) {
                        disable_others = 1;
                        s->field_6dc = 1;
                        if (g_PlayMode == PLAY_MODE_GRAPH_TRAINING) {
                            s->nextScene = data_020c7814[data_020c7880[s->sel]];
                        } else {
                            s->nextScene = data_020c77b4[data_020c77fc[s->sel]];
                        }
                        g_LastGameSceneId = s->nextScene;
                        s->nextScene = 0x76;
                        s->state++;
                        s->timer = -1;
                        s->field_6bc = 0;
                        s->field_6c0 = 0;
                        Audio_PlaySeq(0x11);
                    } else {
                        s->sel = -1;
                    }
                    break;
                default:
                    {
                        const s32 *id_tbl;
                        const s32 *idx_tbl;
                        s->sel = Math_WrapInt(s->field_6d4 + (btn - 5), 0, s->field_6d0 - 1);
                        id_tbl = (g_PlayMode == PLAY_MODE_TRAINING) ? data_020c7814 : data_020c77b4;
                        if (g_PlayMode == PLAY_MODE_TRAINING) {
                            idx_tbl = data_020c7880;
                        } else {
                            idx_tbl = (s->field_6f4 != 0) ? data_020c77a4 : data_020c77fc;
                        }
                        if ((s->unlocked[s->sel] != 0 && g_PlayMode == PLAY_MODE_TRAINING) ||
                            (g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK && s->played[s->sel] == 0)) {
                            s32 id = id_tbl[idx_tbl[s->sel]];
                            const s32 *save_tbl;
                            disable_others = 1;
                            s->field_6dc = 1;
                            g_GameSelectSavedCursorA = s->field_6d4;
                            g_LastGameSceneId = id;
                            save_tbl = (g_PlayMode == PLAY_MODE_TRAINING) ? data_020c785c : data_020c77e4;
                            if (SaveSystem_IsFirstTimePlayingGame(g_ActiveSaveSlot, save_tbl[idx_tbl[s->sel]]) != 0) {
                                s->nextScene = 0x41;
                                Audio_PlaySeq(0x10);
                            } else if (id == 0x13) {
                                s->nextScene = 0x65;
                                Audio_PlaySeq(0x10);
                            } else {
                                s32 locked = 0;
                                switch (id) {
                                case 0x10:
                                    if (SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 4) != 0) {
                                        locked = 1;
                                    }
                                    break;
                                case 0x47:
                                    if (SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 3) != 0) {
                                        locked = 1;
                                    }
                                    break;
                                case 0x20:
                                    if (SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 7) != 0) {
                                        locked = 1;
                                    }
                                    break;
                                }
                                if (locked != 0) {
                                    if (SaveSystem_HasPlayedGameToday(g_ActiveSaveSlot, save_tbl[idx_tbl[s->sel]]) == 0) {
                                        s->nextScene = 0x42;
                                    } else {
                                        s->nextScene = 0x69;
                                    }
                                    Audio_PlaySeq(0x10);
                                } else if ((g_PlayMode == PLAY_MODE_TRAINING && SaveSystem_HasPlayedGameToday(g_ActiveSaveSlot, save_tbl[idx_tbl[s->sel]]) == 0) ||
                                           g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK) {
                                    s->nextScene = 0x43;
                                    Audio_PlaySeq(0x11);
                                    Audio_StopBgm(0x28);
                                    if (g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK) {
                                        BrainAgeCheck_SetCurrentTest(g_LastGameSceneId);
                                    }
                                } else {
                                    s->nextScene = 0x69;
                                    Audio_PlaySeq(0x10);
                                }
                            }
                            s->state++;
                            s->timer = -1;
                            s->field_6bc = 0;
                            s->field_6c0 = 0;
                        } else {
                            s->sel = -1;
                        }
                    }
                    break;
                }
                break;
            case 2:
            case 3:
            case 4:
                s->sel = Math_WrapInt(s->field_6d4 + (btn - 2), 0, s->field_6d0 - 1) + 500;
                switch (g_PlayMode) {
                case PLAY_MODE_GRAPH_CHECK:
                    if (s->unlocked[s->sel - 500] != 0) {
                        g_GameSelectSavedCursorB = s->field_6d4;
                        g_GameSelectGraphIdx = s->sel - 500;
                        disable_others = 1;
                        s->field_6dc = 1;
                        s->nextScene = data_020c78cc[data_020c78a4[s->sel - 500]];
                        s->field_774 = -1;
                        g_LastGameSceneId = s->nextScene;
                        s->nextScene = 0x2f;
                        s->state++;
                        s->timer = -1;
                        s->field_6bc = 0;
                        s->field_6c0 = 0;
                        Audio_PlaySeq(0x11);
                    }
                    break;
                case PLAY_MODE_GRAPH_TRAINING:
                case PLAY_MODE_GRAPH_ALL:
                    s->sel = -1;
                    break;
                default:
                    {
                        const s32 *id_tbl = (g_PlayMode == PLAY_MODE_TRAINING) ? data_020c7814 : data_020c77b4;
                        const s32 *idx_tbl;
                        if (g_PlayMode == PLAY_MODE_TRAINING) {
                            idx_tbl = data_020c7880;
                        } else {
                            idx_tbl = (s->field_6f4 != 0) ? data_020c77a4 : data_020c77fc;
                        }
                        if ((s->unlocked[s->sel - 500] != 0 && g_PlayMode == PLAY_MODE_TRAINING) ||
                            (g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK && s->played[s->sel - 500] == 0)) {
                            g_GameSelectSavedCursorA = s->field_6d4;
                            disable_others = 1;
                            s->field_6dc = 1;
                            s->nextScene = id_tbl[idx_tbl[s->sel - 500]];
                            g_LastGameSceneId = s->nextScene;
                            s->nextScene = 0x41;
                            s->state++;
                            s->timer = -1;
                            s->field_6bc = 0;
                            s->field_6c0 = 0;
                            Audio_PlaySeq(0x10);
                        } else {
                            s->sel = -1;
                        }
                    }
                    break;
                }
                break;
            case 0xc:
                switch (s->docDialog->textState == 1) {
                default:
                    DocDialog_AdvancePage(s->docDialog);
                    s->sel = 0x67;
                    s->field_6c0 = 0x14;
                    Audio_PlaySfx(0x13);
                    break;
                case 0:
                    break;
                }
                break;
            case 0xb:
                s->sel = 0x66;
                s->field_6dc = 1;
                if (s->field_770 != 0) {
                    s->field_74c = 3;
                } else if (g_PlayMode == PLAY_MODE_TRAINING) {
                    s->field_74c = 2;
                } else {
                    s->field_74c = 3;
                }
                s->field_750 = 4;
                switch (g_PlayMode) {
                case PLAY_MODE_GRAPH_TRAINING:
                case PLAY_MODE_GRAPH_ALL:
                    s->nextScene = 0x77;
                    break;
                default:
                    s->nextScene = 0x18;
                    break;
                }
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                disable_others = 1;
                Audio_PlaySfx(0);
                break;
            case 8:
                if (s->field_770 != 0) {
                    if (s->field_764 != s->field_754 || s->field_768 != s->field_758) {
                        s->field_768 = Math_WrapInt(s->field_768 - 1, 1, 12);
                        if (s->field_768 == 12) {
                            s->field_764--;
                        }
                        s->field_6c0 = -0x14;
                        RecordGraph_Setup(s->recordGraph, 0, data_020c791c[data_020c78a4[s->field_774]], s->field_764, s->field_768);
                        Audio_PlaySfx(0x22);
                    }
                } else if (g_PlayMode == PLAY_MODE_TRAINING) {
                    if (s->field_754 != g_CalendarGlobal->year || s->field_758 != g_CalendarGlobal->month) {
                        s->field_6c0 = -0x14;
                        Calendar_ShiftMonth(g_CalendarGlobal, -1);
                        Audio_PlaySfx(0x22);
                    }
                }
                s->nextScene = 0;
                break;
            case 9:
                if (s->field_770 != 0) {
                    if (s->field_764 != s->field_75c || s->field_768 != s->field_760) {
                        s->field_768 = Math_WrapInt(s->field_768 + 1, 1, 12);
                        if (s->field_768 == 1) {
                            s->field_764++;
                        }
                        s->field_6c0 = 0x14;
                        RecordGraph_Setup(s->recordGraph, 0, data_020c791c[data_020c78a4[s->field_774]], s->field_764, s->field_768);
                        Audio_PlaySfx(0x21);
                    }
                } else if (g_PlayMode == PLAY_MODE_TRAINING) {
                    if (s->field_75c != g_CalendarGlobal->year || s->field_760 != g_CalendarGlobal->month) {
                        s->field_6c0 = 0x14;
                        Calendar_ShiftMonth(g_CalendarGlobal, 1);
                        Audio_PlaySfx(0x21);
                    }
                }
                s->nextScene = 0;
                break;
            }
            if (disable_others != 0) {
                s32 i;
                for (i = 5; i < 13; i++) {
                    if (i != btn) {
                        TouchBtnMgr_RemoveButton(s->btnMgr, i);
                    }
                }
            }
        }
        break;
    case 2:
        if (s->timer >= 0x10) {
            s->state++;
            s->timer = -1;
            s->field_6bc = 0;
            s->field_6c0 = 0;
        }
        break;
    case 3:
        if (s->timer == 0) {
            s32 mask = s->field_74c;
            s32 type = s->field_750;
            if (g_FadeMode == 0) {
                g_FadeMode = type;
                g_FadeDirection = 0;
                g_FadeScreenMask = mask;
                g_FadeDuration = 0x10;
                g_FadeTimer = 0;
            }
        } else {
            switch (g_FadeMode == 0) {
            default:
                g_NextSceneId = s->nextScene;
                s->state++;
                s->timer = -1;
                s->field_6bc = 0;
                s->field_6c0 = 0;
                break;
            case 0:
                break;
            }
        }
        break;
    }

    s->field_6e4 = Math_Approach(s->field_6e4, 0, 0x4000);
    s->timer++;
}