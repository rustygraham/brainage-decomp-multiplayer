#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "game/menu_scenes.h"
#include "game/ui_framework.h"
#include "game/engine.h"
#include "game/save_system.h"
#include "game/doc_dialog.h"
#include "game/menus.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    s32 year;
    s32 month;
    s32 day;
    s32 weekday;
} DateStruct;

typedef struct {
    u8 pad0[0x1c];
    s32 f_1c;
} CalObj;


typedef void (*LoaderCb)(const void *src, u32 offset, u32 szByte);

extern u32 SaveSystem_GetEarliestPlayedDate(int idx);
extern void *RecordGraph_Create(void *s);
extern void RecordGraph_Setup(void *s, s32 mode, s32 kind, s32 yr_arg, s32 mo_arg);
extern void Calendar_AllocGlobal(void);
extern void Calendar_Init(CalObj *s, s32 screen);
extern void Calendar_LoadStampGraphics(CalObj *a0, int flag);
extern s32 Calendar_SetMonth(CalObj *s, s32 year, s32 month, s32 flag);
extern void *DocDialog_Create(void *s, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern void FileLoader_ReadToBuffer(const void *input, void *destination, u32 count, u32 offset);
extern s32 SaveSystem_IsFeatureUnlocked(s32 slot, s32 bit);
extern s32 SaveSystem_HasPlayedGameToday(s32 slot, s32 idx);
extern s32 BrainAgeCheck_HasCompletedTest(int val);


extern CalObj *g_CalendarGlobal;
extern s32 g_BrainAgeCheckMenuDoneFlag;
extern s32 g_GameSelectSavedCursorB;
extern s32 g_GameSelectGraphIdx;
extern s32 g_GameSelectSavedCursorA;
extern DateStruct g_CurrentDate;
extern s32 data_020c78a4[];
extern s32 data_020c791c[];
extern s32 g_AppMode;
extern const char data_020d0b9c[];
extern const char data_020d0bc4[];
extern const char data_020d0bec[];
extern const char data_020d0c18[];
extern const char data_020d0c3c[];
extern const char data_020d0c68[];
extern const char data_020d0c94[];
extern const char data_020d0cc0[];
extern const char data_020d0cf0[];
extern const char data_020d0d1c[];
extern const char data_020d0d48[];
extern const char data_020d0d74[];
extern const char data_020d0d9c[];
extern const char data_020d0dc8[];
extern const char data_020d0de8[];
extern const char data_020d0e14[];
extern const char data_020d0e34[];
extern const char data_020d0e58[];
extern const char data_020d0e88[];
extern const char data_020d0ecc[];
extern const char data_020d0ea4[];
extern const char data_020d0f18[];
extern const char data_020d0ef4[];
extern const char data_020d0f58[];
extern const char data_020d0f3c[];
extern s32 data_020c7880[];
extern s32 data_020c77fc[];
extern s32 data_020c77a4[];
extern s32 data_020c785c[];
extern s32 data_020c77b4[];

void TrainingMenu_InitScene(GameSelectScene *s) {
    s32 no_cal;
    u32 latest;
    s32 month;
    DateStruct date;
    const s32 *tbl;
    s32 i;

    no_cal = (g_CalendarGlobal == 0);
    s->field_748 = no_cal ? 3 : 2;
    month = s->field_748;
    s->field_6f4 = (g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK && g_BrainAgeCheckMenuDoneFlag == 0) ? 1 : 0;

    Gfx_ResetDisplayMode(month);
    Fade_SetBlank(month);

    if (g_PlayMode == PLAY_MODE_GRAPH_CHECK) {
        s->field_770 = 1;
    } else {
        s->field_770 = 0;
    }

    if (g_LastGameSceneId == SCENE_NONE) {
        switch (g_PlayMode) {
        case PLAY_MODE_GRAPH_CHECK:
        case PLAY_MODE_GRAPH_TRAINING:
        case PLAY_MODE_GRAPH_ALL:
            g_GameSelectSavedCursorB = 0;
            g_GameSelectGraphIdx = 0;
            break;
        default:
            g_GameSelectSavedCursorA = 0;
            break;
        }
    }

    latest = SaveSystem_GetEarliestPlayedDate(-1);
    date = g_CurrentDate;
    month = date.month;
    if (s->field_770 != 0) {
            void *g = AppHeap_AllocObj(0xa70);
            if (g != 0) {
                g = RecordGraph_Create(g);
            }
            s->recordGraph = g;
            s->field_764 = date.year;
            s->field_768 = month;
            RecordGraph_Setup(s->recordGraph, 0, data_020c791c[data_020c78a4[g_GameSelectGraphIdx]], date.year, month);
        } else if (g_PlayMode == PLAY_MODE_TRAINING) {
            if (no_cal != 0) {
                Calendar_AllocGlobal();
                Calendar_Init(g_CalendarGlobal, 0);
                g_CalendarGlobal->f_1c = 1;
                Calendar_LoadStampGraphics(g_CalendarGlobal, 0);
                Calendar_SetMonth(g_CalendarGlobal, date.year + 2000, month, 1);
            }
        } else {
            s32 msg_id, a3, a4;
            void *dlg;
            switch (g_PlayMode) {
            case PLAY_MODE_GRAPH_TRAINING:
                msg_id = 0xe4;
                a3 = 3;
                a4 = 6;
                break;
            case PLAY_MODE_GRAPH_ALL:
                msg_id = 0xe3;
                a3 = 2;
                a4 = 6;
                break;
            default:
                switch (g_BrainAgeCheckStep) {
                case 0:
                    msg_id = 0xdf;
                    break;
                case 1:
                    msg_id = 0xe0;
                    break;
                default:
                    msg_id = 0xe1;
                    break;
                }
                a3 = 2;
                a4 = 6;
                break;
            }
            dlg = AppHeap_AllocObj(0x860);
            if (dlg != 0) {
                dlg = DocDialog_Create(dlg, g_AppMode, msg_id, a3, a4, 1, 0, 1, 0);
            }
            s->docDialog = dlg;
            DocDialog_Init(s->docDialog);
        }

        s->field_75c = date.year;
        s->field_760 = month;
    if (latest > (u32)((s->field_75c << 16) | (s->field_760 << 8))) {
        s->field_754 = s->field_75c;
        s->field_758 = s->field_760;
    } else {
        s->field_754 = (latest >> 16) & 0xff;
        s->field_758 = (latest >> 8) & 0xff;
    }

    FileLoader_LoadWithCallback(data_020d0b9c, GXS_LoadBG0Char, 0, 0, 0);
    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d0bc4, -1), GXS_LoadBG0Char, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020d0bec, Gfx_LoadSubBg0Scr, 0, 0, 0);
    FileLoader_LoadWithCallback(data_020d0c18, GXS_LoadBGPltt, 0, 0, 0);
    MenuBg_LoadHeaderBelt(Gfx_LoadSubBg1Scr, 0, GXS_LoadBG1Char, 0, 0, 0, GXS_LoadBGPltt, g_AppMode, 0);

    switch (g_PlayMode) {
    case PLAY_MODE_TRAINING:
    case PLAY_MODE_GRAPH_CHECK:
    case PLAY_MODE_GRAPH_TRAINING:
        FileLoader_LoadWithCallback(data_020d0c3c, GXS_LoadOBJ, 0x6000, 0x6000, 0x1000);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d0c68, -1), GXS_LoadOBJ, 0, 0, 0);
        s->iconBuf = (u8 *)AppHeap_Alloc(0x8000, 0);
        FileLoader_ReadToBuffer(Locale_FormatAssetPath(data_020d0c94, -1), s->iconBuf, 0x4000, 0);
        FileLoader_ReadToBuffer(Locale_FormatAssetPath(data_020d0cc0, -1), s->iconBuf + 0x4000, 0x4000, 0);
        break;
    case PLAY_MODE_BRAIN_AGE_CHECK:
    case PLAY_MODE_GRAPH_ALL:
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d0cf0, -1), GXS_LoadOBJ, 0, 0, 0x4000);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d0d1c, -1), GXS_LoadOBJ, 0x4000, 0x4000, 0x2000);
        FileLoader_LoadWithCallback(data_020d0d48, GXS_LoadOBJ, 0x6000, 0x6000, 0x1000);
        break;
    }

    switch (g_PlayMode) {
    case PLAY_MODE_GRAPH_CHECK:
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d0d74, -1), GXS_LoadOBJ, 0, 0x7000, 0);
        FileLoader_LoadWithCallback(data_020d0d9c, GXS_LoadOBJPltt, 0, 0, 0);
        break;
    case PLAY_MODE_GRAPH_TRAINING:
    case PLAY_MODE_GRAPH_ALL:
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d0dc8, -1), GXS_LoadOBJ, 0, 0x7000, 0x1000);
        FileLoader_LoadWithCallback(data_020d0de8, GXS_LoadOBJPltt, 0, 0, 0);
        break;
    default:
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d0e14, -1), GXS_LoadOBJ, 0, 0x7000, 0x1000);
        FileLoader_LoadWithCallback(data_020d0e34, GXS_LoadOBJPltt, 0, 0, 0);
        if (g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK) {
            FileLoader_LoadWithCallback(data_020d0e58, GXS_LoadOBJPltt, 0, 0, 0);
            FileLoader_LoadWithCallback(data_020d0e88, GXS_LoadOBJPltt, 0x1a0, 0x1a0, 0x40);
        }
        break;
    }

    SpriteGroup_Init(s);
    SpriteGroup_LoadSlot(s, 1, 0, data_020d0ea4, data_020d0ecc);
    if (s->field_770 != 0) {
        SpriteGroup_LoadSlot(s, 1, 1, data_020d0ef4, data_020d0f18);
        SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x80);
    } else {
        SpriteGroup_LoadSlot(s, 1, 1, data_020d0f3c, data_020d0f58);
        SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);
    }

    TouchBtnMgr_Reset(s->btnMgr);
    TouchBtnMgr_AddButton(s->btnMgr, 1, 1, 0x10, 0x60, 0x10, 0x18);
    TouchBtnMgr_AddButton(s->btnMgr, 0, 1, 0xd0, 0x60, 0x10, 0x18);
    TouchBtnMgr_AddButton(s->btnMgr, 2, 1, 0xac, 0xa8, 0x14, 0x18);
    TouchBtnMgr_AddButton(s->btnMgr, 3, 1, 0x74, 0xa8, 0x14, 0x18);
    TouchBtnMgr_AddButton(s->btnMgr, 4, 1, 0x3c, 0xa8, 0x14, 0x18);
    TouchBtnMgr_AddButton(s->btnMgr, 5, 1, 0xac, 0x64, 0x14, 0x5c);
    TouchBtnMgr_AddButton(s->btnMgr, 6, 1, 0x74, 0x64, 0x14, 0x5c);
    TouchBtnMgr_AddButton(s->btnMgr, 7, 1, 0x3c, 0x64, 0x14, 0x5c);
    TouchBtnMgr_AddButton(s->btnMgr, 11, 0, 0xe0, 8, 0x20, 0x40);
    if (g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK) {
        TouchBtnMgr_AddButton(s->btnMgr, 12, 0, 0xe0, 0x80, 0x20, 0x40);
    } else {
        TouchBtnMgr_AddButton(s->btnMgr, 8, 0, 0xe4, 0x5c, 0x18, 0x1e);
        TouchBtnMgr_AddButton(s->btnMgr, 9, 0, 0xe4, 0x98, 0x18, 0x1e);
    }

    s->state = 0;
    s->timer = 0;
    s->field_6bc = 0;
    s->field_6c0 = 0;
    s->sel = -1;
    s->field_6b0 = 0;

    switch (g_PlayMode) {
    case PLAY_MODE_TRAINING:
    case PLAY_MODE_GRAPH_TRAINING:
        s->field_6d0 = 9;
        break;
    case PLAY_MODE_BRAIN_AGE_CHECK:
    case PLAY_MODE_GRAPH_ALL:
        if (s->field_6f4 != 0) {
            s->field_6d0 = 4;
        } else {
            s->field_6d0 = 6;
        }
        break;
    case PLAY_MODE_GRAPH_CHECK:
        s->field_6d0 = 10;
        break;
    }

    switch (g_PlayMode) {
    case PLAY_MODE_GRAPH_CHECK:
    case PLAY_MODE_GRAPH_TRAINING:
    case PLAY_MODE_GRAPH_ALL:
        s->field_6d4 = g_GameSelectSavedCursorB;
        break;
    default:
        s->field_6d4 = g_GameSelectSavedCursorA;
        break;
    }

    s->field_6d8 = -1;
    s->field_6e4 = 0;
    s->field_6e8 = 0;
    s->field_6dc = 0;
    s->field_6e0 = -1;
    s->field_774 = g_GameSelectGraphIdx;
    s->field_778 = g_GameSelectGraphIdx;
    s->field_6ec = 0;
    s->field_6f0 = 0;
    s->field_77c = 0;
    s->field_780 = 0;

    {
        s32 is_1_5 = (g_PlayMode == PLAY_MODE_TRAINING || g_PlayMode == PLAY_MODE_GRAPH_TRAINING);
        if (is_1_5) {
            tbl = data_020c7880;
        } else if (g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK || g_PlayMode == PLAY_MODE_GRAPH_ALL) {
            tbl = data_020c77fc;
        } else {
            tbl = data_020c78a4;
        }
    }
    if (s->field_6f4 != 0 && g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK) {
        tbl = data_020c77a4;
    }

    for (i = 0; i < s->field_6d0; i++) {
        switch (g_PlayMode) {
        case PLAY_MODE_TRAINING:
        case PLAY_MODE_GRAPH_TRAINING:
            switch (tbl[i]) {
            case 5: s->unlocked[i] = SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 0); break;
            case 3: s->unlocked[i] = SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 1); break;
            case 4: s->unlocked[i] = SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 2); break;
            case 8: s->unlocked[i] = SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 5); break;
            case 6: s->unlocked[i] = SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 6); break;
            case 7: s->unlocked[i] = SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 8); break;
            default: s->unlocked[i] = 1; break;
            }
            s->played[i] = SaveSystem_HasPlayedGameToday(g_ActiveSaveSlot, data_020c785c[tbl[i]]);
            break;
        case PLAY_MODE_GRAPH_CHECK:
            switch (tbl[i]) {
            case 6: s->unlocked[i] = SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 0); break;
            case 4: s->unlocked[i] = SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 1); break;
            case 5: s->unlocked[i] = SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 2); break;
            case 9: s->unlocked[i] = SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 5); break;
            case 7: s->unlocked[i] = SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 6); break;
            case 8: s->unlocked[i] = SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 8); break;
            default: s->unlocked[i] = 1; break;
            }
            s->played[i] = 0;
            break;
        case PLAY_MODE_BRAIN_AGE_CHECK:
        case PLAY_MODE_GRAPH_ALL:
            s->unlocked[i] = 1;
            s->played[i] = BrainAgeCheck_HasCompletedTest(data_020c77b4[tbl[i]]);
            break;
        }
    }

    if (NNS_SndPlayerCountPlayingSeqBySeqNo(2) == 0) {
        Audio_PlaySeq(2);
    }
    if (s->field_770 != 0) {
        REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1f00;
    }
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
}