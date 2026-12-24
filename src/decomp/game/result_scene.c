#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/doc_dialog.h"
#include "game/scene_ids.h"
#include "sdk/nnsys.h"
#include "game/result_scene.h"
#include "sdk/nitro.h"
#include "game/save_system.h"
#include "game/menus.h"
#include "game/wireless.h"
#include "web_net.h"
#include "web_lobby.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;
typedef int BOOL;

typedef struct {
    u8 base_00[0x290];
    u8 btn_290[0x43c];
    s32 f6cc;
    u8 pad6d0[0x7c];
    void *obj_74c;
    u8 pad750[0x48];
    u8 sub_798[0x710];
    u8 sub_ea8[0x100];
} Scene73;

extern void *ScoreBoard_Destroy(void *m);
extern void ScoreBoard_Construct(void *m);
extern void *SpeedRankAnim_Destroy(void *s);
extern void *SpeedRankAnim_Create(void *s);
extern void ResultScene_RenderSprites(ResultScene *s);
extern void WhComm_SetSendPacket(WhCommCtx *ctx, s32 cmd, void *buf);
extern s32 WhComm_GetRecvPacket(WhCommCtx *ctx, s32 aid, WhPacketHdr *out_hdr, void *out_payload);
extern void WhComm_SetDisconnectFlag(s32 val);
extern void ResultScene_LoadLeftObjGfx(ResultScene *s, void *buf);
extern void ResultScene_FormatVsRankResult(ResultScene *s, u8 *src1, u8 *src2, u8 *src3, u8 *src4);
extern void ScoreBoard_LoadScoreDigitSprites(void *obj, s32 idx);
extern void ScoreBoard_LoadSignatureSprites(void *obj, s32 idx);
extern void ResultScene_ShowSpeedRankAndAdvice(ResultScene *s);
extern void ResultScene_SelectNextScene(ResultScene *s);
extern void Audio_FadeBgmVolume(int value, int duration);
extern WhCommCtx *g_WhCommCtx;

/* --- result_scene_lifecycle.c --- */
static inline void del_7b76c(void *p) {
    if (p != 0) {
        DocDialog_Destroy(p);
        AppHeap_FreeObj(p);
    }
}

Scene73 *ResultScene_Create(Scene73 *s, s32 a1) {
    SpriteGroup_Construct(s);
    TouchBtnMgr_Construct(s->btn_290);
    SpeedRankAnim_Create(s->sub_798);
    ScoreBoard_Construct(s->sub_ea8);
    s->f6cc = a1;
    s->obj_74c = 0;
    return s;
}

Scene73 *ResultScene_Destroy(Scene73 *s) {
    SpriteGroup_UnloadSlot(s, 0, 0);
    SpriteGroup_UnloadSlot(s, 1, 0);
    SpriteGroup_UnloadSlot(s, 1, 1);
    if (s->obj_74c != 0) {
        del_7b76c(s->obj_74c);
    }
    WebNetScoreboard_Destroy();
    ScoreBoard_Destroy(s->sub_ea8);
    SpeedRankAnim_Destroy(s->sub_798);
    TouchBtnMgr_Destroy(s->btn_290);
    SpriteGroup_Destroy(s);
    return s;
}

/* --- result_scene_init.c --- */
typedef struct {
    u8 pad0[0x14];
    u16 f_14;
} Data14;


extern void *DocDialog_Create(void *obj, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
extern s32 Locale_GetLanguage(s32 arg);
extern void Gfx_LoadMainBg0Scr(void);
extern s32 GameId_FromSceneId(s32 id);
extern void ResultScene_FormatTimedPenaltyResult(ResultScene *s, u8 *p1, u8 *p2, u8 *p3, u8 *p4);
extern void ResultScene_FormatCountScoreResult(ResultScene *s, u8 *p1, u8 *p2, u8 *p3, u8 *p4);
extern void ResultScene_FormatStroopResult(ResultScene *s, u8 *p1, u8 *p2, u8 *p3, u8 *p4);
extern void ResultScene_FormatSudokuResult(ResultScene *s, u8 *p1, u8 *p2, u8 *p3, u8 *p4);
extern void ResultScene_FormatCountingResult(ResultScene *s, u8 *p1, u8 *p2, u8 *p3, u8 *p4);
extern void ResultScene_FormatTimeResult(ResultScene *s, u8 *p1, u8 *p2, u8 *p3, u8 *p4);
extern void ResultScene_FormatLineConnectResult(ResultScene *s, u8 *p1, u8 *p2, u8 *p3, u8 *p4);
extern void ResultScene_FormatReadingAloudResult(ResultScene *s, u8 *p1, u8 *p2, u8 *p3, u8 *p4);
extern void ResultScene_FormatFlashMemoryResult(ResultScene *s, u8 *p1, u8 *p2, u8 *p3, u8 *p4);
extern s32 SaveSystem_HasPlayedGameToday(s32 a0, s32 a1);
extern s32 Sudoku_CheckHardModeUnlock(s32 a0);
extern s32 SaveSystem_IsFirstTimePlayingGame(s32 a0, s32 a1);
extern void Training_UpdateAllPlayedFlag(void);
extern s32 SaveSystem_GetLatestGameScore(s32 a0);
extern s32 SaveSystem_RecordGameScore(s32 a0, s32 a1, u16 a2, s32 a3, s32 a4);
extern void ScoreBoard_Init(ScoreBoardMgr *arr, s32 a1, s32 a2, s32 a3);
extern s32 Sudoku_CompareScoreAgainstSlots(s32 a0);

extern s32 *g_SudokuPuzzleList;
extern s32 g_LastResultMistakes;
extern s32 g_IsFirstTimePlayingGame;
extern s32 g_PrevBestGameScore;
extern Data14 **g_ProfileMetaSaves[];
extern u16 g_PrevUnlockFlags;
extern s32 g_LastResultRankValue;

extern const char data_020d01d4[];
extern const char data_020d01fc[];
extern const char data_020d0224[];
extern const char data_020d024c[];
extern const char data_020d0274[];
extern const char data_020d029c[];
extern const char data_020d02c4[];
extern const char data_020d02ec[];
extern const char data_020d0314[];
extern const char data_020d033c[];
extern const char data_020d0364[];
extern const char data_020d038c[];
extern const char data_020d03b4[];
extern const char data_020d03dc[];
extern const char data_020d0404[];
extern const char data_020d042c[];
extern const char data_020d0454[];
extern const char data_020d047c[];
extern const char data_020d04a4[];
extern const char data_020d04c4[];
extern const char data_020d04e8[];
extern const char data_020d0510[];
extern const char data_020d0530[];
extern const char data_020d0554[];
extern const char data_020d0578[];
extern const char data_020d059c[];
extern const char data_020d05bc[];
extern const char data_020d05dc[];
extern const char data_020d05fc[];
extern const char data_020d0618[];
extern const char data_020d0638[];
extern const char data_020d0658[];
extern const char data_020d0674[];
extern const char data_020d0690[];
extern const char data_020d06b0[];
extern const char data_020d06d4[];
extern const char data_020d06f8[];
extern const char data_020d0718[];
extern const char data_020d0738[];
extern const char data_020d0758[];
extern const char data_020d0778[];
extern const char data_020d0798[];
extern const char data_020d07bc[];

void ResultScene_InitScene(ResultScene *s) {
    s32 v_r5;
    s32 flag;
    u8 *buf;
    s32 v_r7;
    s32 v_r6;
    const char *bgPath;
    s32 i;

    flag = 0;
    buf = AppHeap_Alloc(0x8000, 0);

    Fade_SetBlank(0);
    Gfx_ResetDisplayMode(3);
    s->f_748 = 1;

    v_r7 = 0;
    v_r6 = 0;
    switch (s->sceneId) {
    case 0x10:
    case 0x11:
    case 0x12:
        switch (g_AppMode) {
        case APP_MODE_QUICK_PLAY:
            v_r7 = 1;
            break;
        case APP_MODE_WIRELESS:
            v_r7 = 3;
            v_r6 = 4;
            break;
        default:
            switch (s->sceneId) {
            case 0x10:
                v_r6 = 7;
                break;
            case 0x11:
                v_r7 = 1;
                break;
            case 0x12:
                flag = 1;
                v_r6 = 7;
                break;
            }
            break;
        }
        bgPath = data_020d01d4;
        break;
    case 0x6e:
        v_r7 = 1;
        v_r6 = 1;
        bgPath = data_020d01fc;
        break;
    case 0x2c:
        v_r7 = 1;
        v_r6 = 4;
        bgPath = data_020d0224;
        break;
    case 0x47:
    case 0x48:
        v_r7 = 1;
        v_r6 = 5;
        bgPath = data_020d024c;
        if (s->sceneId == 0x48) {
            flag = 1;
        }
        break;
    case 0x2d:
        v_r7 = 1;
        v_r6 = 7;
        bgPath = data_020d0274;
        break;
    case 0x44:
        v_r7 = 1;
        v_r6 = 6;
        bgPath = data_020d029c;
        break;
    case 0x13:
        v_r7 = 1;
        v_r6 = 3;
        bgPath = data_020d02c4;
        break;
    case 0x20:
    case 0x21:
        v_r7 = 1;
        v_r6 = 2;
        bgPath = data_020d02ec;
        if (s->sceneId == 0x21) {
            flag = 1;
        }
        break;
    case 0x2a:
        v_r7 = 2;
        v_r6 = 4;
        bgPath = data_020d0314;
        break;
    case 0x1b:
    case 0x1c:
    case 0x1d:
        v_r7 = 2;
        v_r6 = 3;
        bgPath = data_020d033c;
        break;
    case 0x28:
    case 0x29:
        v_r7 = 2;
        v_r6 = 1;
        bgPath = data_020d0364;
        break;
    case 0x27:
        v_r7 = 2;
        v_r6 = 2;
        bgPath = data_020d038c;
        break;
    case 0x31:
        v_r7 = 2;
        bgPath = data_020d03b4;
        break;
    case 0x7a:
        v_r7 = 5;
        v_r6 = g_LastResultCount + 1;
        if (*g_SudokuPuzzleList != 1 || (*g_SudokuPuzzleList == 1 && g_LastResultMistakes == 5)) {
            bgPath = data_020d03dc;
        } else {
            bgPath = data_020d0404;
        }
        break;
    case 0x7b:
        v_r7 = 5;
        v_r6 = g_LastResultCount + 1;
        if (g_LastResultMistakes == 5) {
            bgPath = data_020d042c;
        } else {
            bgPath = data_020d0454;
        }
        break;
    }

    if (g_AppMode == APP_MODE_WIRELESS && g_PlayMode == PLAY_MODE_VS_CALC) {
        if (WebNet_IsOnlineActive()) {
            s->textMgr = 0;
            WebNetScoreboard_Init();
        } else {
            void *tmp = AppHeap_AllocObj(0x860);
            if (tmp != 0) {
                tmp = DocDialog_Create(tmp, g_AppMode, 0xda, 3, 4, 1, 0, 1, 0);
            }
            s->textMgr = tmp;
            DocDialog_Init(s->textMgr);
        }
        REG_DISPCNT &= ~0x00300010;
        REG_DISPCNT_SUB &= ~0x00300010;
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d047c, -1), (void *)GXS_LoadBG0Char, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020d04a4, (void *)GXS_LoadBGPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020d04c4, (void *)Gfx_LoadSubBg0Scr, 0, 0, 0);
        MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg1Scr, 0, (void *)GXS_LoadBG1Char, 0, 0, 1, (void *)GXS_LoadBGPltt, g_AppMode, 0);
    } else {
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d04e8, -1), (void *)GX_LoadBG0Char, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020d0510, (void *)GX_LoadBGPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(bgPath, (void *)Gfx_LoadMainBg0Scr, 0, 0, 0);
        if (g_AppMode == APP_MODE_QUICK_PLAY) {
            MenuBg_LoadHeaderBelt((void *)Gfx_LoadMainBg1Scr, 0, (void *)GX_LoadBG1Char, 0,
                         (g_PlayMode == PLAY_MODE_QUICK_CALC) ? 3 : 5,
                         (g_PlayMode == PLAY_MODE_QUICK_CALC) ? 0 : 1,
                         (void *)GX_LoadBGPltt, g_AppMode, 0);
        } else {
            MenuBg_LoadHeaderBelt((void *)Gfx_LoadMainBg1Scr, 0, (void *)GX_LoadBG1Char, 0,
                         v_r7, v_r6,
                         (void *)GX_LoadBGPltt, g_AppMode, 0);
        }
        FileLoader_LoadWithCallback(data_020d0530, (void *)GXS_LoadBG0Char, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020d0554, (void *)GXS_LoadBG0Char, Locale_GetLanguage(-1) * 0x800 + 0x800, 0x800, 0x800);
        FileLoader_LoadWithCallback(data_020d0578, (void *)Gfx_LoadSubBg0Scr, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020d059c, (void *)GXS_LoadBGPltt, 0, 0, 0);
        MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg1Scr, 0, (void *)GXS_LoadBG1Char, 0, 0, 1, (void *)GXS_LoadBGPltt, g_AppMode, 0);
    }

    if (g_AppMode == APP_MODE_WIRELESS && g_PlayMode == PLAY_MODE_VS_CALC) {
        ResultScene_LoadLeftObjGfx(s, buf);
        GXS_LoadOBJ(buf, 0, 0x8000);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d05bc, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
        FileLoader_LoadWithCallback(data_020d05dc, (void *)GXS_LoadOBJPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020d05fc, (void *)GXS_LoadOBJPltt, 0x120, 0x120, 0xe0);
        SpriteGroup_Init(s);
        SpriteGroup_LoadSlot(s, 1, 0, data_020d0618, data_020d0638);
        SpriteGroup_LoadSlot(s, 1, 1, data_020d0658, data_020d0674);
        SpriteGroup_SetSlotCharOffset(s, 1, 1, 0x380);
    } else {
        ResultScene_LoadLeftObjGfx(s, buf);
        GX_LoadOBJ(buf, 0, 0x8000);
        FileLoader_LoadWithCallback(data_020d0690, (void *)GX_LoadOBJPltt, 0, 0, 0);
        FileLoader_LoadWithCallback(data_020d06b0, (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
        FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020d06d4, -1), (void *)GXS_LoadOBJ, 0, 0x3000, 0x4000);
        FileLoader_LoadWithCallback(data_020d06f8, (void *)GXS_LoadOBJPltt, 0, 0, 0);
        SpriteGroup_Init(s);
        SpriteGroup_LoadSlot(s, 0, 0, data_020d0718, data_020d0738);
        SpriteGroup_LoadSlot(s, 1, 0, data_020d0758, data_020d0778);
    }

    s->f_6b4 = 0;
    s->f_6b8 = 0;
    s->f_6bc = 0;
    s->f_6c0 = 0;
    s->f_6c4 = -1;
    s->f_6b0 = 0;
    s->f_6d0 = 0;
    s->f_744 = 0;
    s->vsRank = -1;
    s->vsPlayerCount = -1;
    s->showingAdvice = 0;
    s->f_70c = 0;
    s->f_708 = 1;
    s->f_ea4 = 0;
    s->gameId = GameId_FromSceneId(s->sceneId);

    {
        u8 *p1 = buf + 0x6400;
        u8 *p2 = buf + 0x6c00;
        u8 *p3 = buf + 0x7400;
        u8 *p4 = buf + 0x800;

        switch (s->sceneId) {
        case 0x10:
        case 0x11:
        case 0x12:
        case 0x13:
        case 0x20:
        case 0x21:
        case 0x2c:
        case 0x44:
            ResultScene_FormatTimedPenaltyResult(s, p1, p2, p3, p4);
            break;
        case 0x2a:
        case 0x47:
        case 0x48:
            ResultScene_FormatCountScoreResult(s, p1, p2, p3, p4);
            break;
        case 0x1b:
        case 0x1c:
        case 0x1d:
            ResultScene_FormatStroopResult(s, p1, p2, p3, p4);
            break;
        case 0x7a:
        case 0x7b:
            ResultScene_FormatSudokuResult(s, p1, p2, p3, p4);
            break;
        case 0x27:
            ResultScene_FormatCountingResult(s, p1, p2, p3, p4);
            break;
        case 0x28:
        case 0x29:
            ResultScene_FormatTimeResult(s, p1, p2, p3, p4);
            break;
        case 0x31:
            ResultScene_FormatLineConnectResult(s, p1, p2, p3, p4);
            break;
        case 0x6e:
            ResultScene_FormatReadingAloudResult(s, p1, p2, p3, p4);
            break;
        case 0x2d:
            ResultScene_FormatFlashMemoryResult(s, p1, p2, p3, p4);
            break;
        }
    }

    if (Locale_GetLanguage(-1) == 2 || Locale_GetLanguage(-1) == 4) {
        if (s->sceneId != 0x7a && s->sceneId != 0x7b) {
            s->f_6dc += 0x96;
            s->f_6e8 += 0x96;
            s->f_6f0 += 0x96;
        }
        if (g_AppMode != APP_MODE_WIRELESS && s->sceneId != 0x2d) {
            s->f_700 += 0x96;
        }
    }

    AppHeap_Free(buf);

    v_r5 = 0;
    if (g_AppMode == APP_MODE_DAILY_TRAINING) {
        if (g_PlayMode == PLAY_MODE_TRAINING) {
            if (SaveSystem_HasPlayedGameToday(g_ActiveSaveSlot, s->gameId) != 0) {
                v_r5 = 1;
            }
        } else if (g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK) {
            if (SaveSystem_HasPlayedGameToday(g_ActiveSaveSlot, 9) != 0) {
                v_r5 = 1;
            }
        } else if (g_PlayMode == PLAY_MODE_SUDOKU) {
            v_r5 = 1;
            s->f_72c = Sudoku_CheckHardModeUnlock(s->finalScore);
        }
    } else if (g_AppMode == APP_MODE_QUICK_PLAY) {
        v_r5 = 1;
    }

    if (v_r5 != 0) {
        s->f_708 = 0;
    }
    if (g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode == PLAY_MODE_SUDOKU) {
        s->f_708 = 1;
    }

    s->f_704 = 0;
    if (g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode != PLAY_MODE_SUDOKU) {
        g_IsFirstTimePlayingGame = SaveSystem_IsFirstTimePlayingGame(g_ActiveSaveSlot, s->gameId);
        Training_UpdateAllPlayedFlag();
        g_PrevBestGameScore = SaveSystem_GetLatestGameScore(s->gameId);
        g_PrevUnlockFlags = (*g_ProfileMetaSaves[g_ActiveSaveSlot])->f_14;
        if (v_r5 == 0) {
            s32 arg3 = 1;
            if (g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK && g_LastGameSceneId == SCENE_CALC_20) {
                arg3 = 0;
            }
            s->f_704 = (SaveSystem_RecordGameScore(g_ActiveSaveSlot, s->gameId, (u16)s->finalScore, arg3, flag) & 0x10) ? 1 : 0;
            if (s->f_708 == 0) {
                s->f_704 = 0;
            }
        }
    }

    g_LastResultRankValue = s->finalScore;
    for (i = 0; i < 3; i++) {
        s->f_734[i] = 0;
    }
    s->f_740 = 0;
    s->f_728 = -1;
    if (g_AppMode == APP_MODE_DAILY_TRAINING) {
        if (g_PlayMode != PLAY_MODE_SUDOKU) {
            ScoreBoard_Init(&s->scoreBoard, g_ActiveSaveSlot, s->gameId, s->finalScore);
            ScoreBoard_LoadScoreDigitSprites(&s->scoreBoard, s->f_740);
            ScoreBoard_LoadSignatureSprites(&s->scoreBoard, s->f_740);
            s->f_724 = s->scoreBoard.pages[s->f_740].count;
            s->f_728 = s->scoreBoard.pages[s->f_740].placedRank;
        } else {
            s->f_730 = Sudoku_CompareScoreAgainstSlots(s->finalScore);
            if (s->f_730 == 0 && g_LastResultMistakes < 5) {
                s->f_728 = 1;
            }
        }
    }

    if (s->f_708 != 0 && s->f_728 == 1) {
        FileLoader_LoadWithCallback(data_020d0798, (void *)GX_LoadOBJPltt, 0x40, 0x120, 0x40);
        FileLoader_LoadWithCallback(data_020d07bc, (void *)GXS_LoadOBJPltt, 0, 0xe0, 0x40);
        s->f_748 = 9;
    } else {
        s->f_748 = 1;
    }

    TouchBtnMgr_Reset(s->btnMgr);
    TouchBtnMgr_AddButton(s->btnMgr, 0, 0, 0xe0, 0x80, 0x20, 0x40);
    TouchBtnMgr_AddButton(s->btnMgr, 1, 1, 0x9e, 0x60, 0x1a, 0x5c);
    TouchBtnMgr_AddButton(s->btnMgr, 2, 1, 0x62, 0x60, 0x1a, 0x5c);
    TouchBtnMgr_AddButton(s->btnMgr, 3, 1, 0x26, 0x60, 0x1a, 0x5c);
    if (WebNet_IsOnlineActive() && g_AppMode == APP_MODE_WIRELESS && g_PlayMode == PLAY_MODE_VS_CALC) {
        /* Online VS results: bottom < Page 1/2 > (btn 6) + top-left Leave (btn 7) opposite Next (btn 0) */
        TouchBtnMgr_AddButton(s->btnMgr, 6, 0, 0x00, 0x1c, 0x19, 0x88);
        TouchBtnMgr_AddButton(s->btnMgr, 7, 0, 0xe0, 0x02, 0x20, 0x42);
    } else {
        TouchBtnMgr_AddButton(s->btnMgr, 4, 0, 0xe4, 3, 0x1c, 0x2d);
        TouchBtnMgr_AddButton(s->btnMgr, 5, 0, 0xe4, 0x34, 0x1c, 0x2d);
    }

    if (g_AppMode == APP_MODE_WIRELESS && g_PlayMode == PLAY_MODE_VS_CALC) {
        REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1700;
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | (WebNet_IsOnlineActive() ? 0x1f00 : 0x1300);
    } else {
        REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | 0x1300;
        REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1200;
    }

    if (g_AppMode == APP_MODE_DAILY_TRAINING || g_AppMode == APP_MODE_QUICK_PLAY || g_AppMode == APP_MODE_WIRELESS) {
        if (NNS_SndPlayerCountPlayingSeqBySeqNo(5) == 0) {
            Audio_PlaySeq(5);
        }
    }

    if (((g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode == PLAY_MODE_TRAINING) ||
         (g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode == PLAY_MODE_SUDOKU) ||
         (g_AppMode == APP_MODE_QUICK_PLAY && g_PlayMode == PLAY_MODE_QUICK_SUDOKU) ||
         (g_AppMode == APP_MODE_QUICK_PLAY && g_PlayMode == PLAY_MODE_QUICK_CALC)) &&
        v_r5 != 0) {
        ResultScene_ShowSpeedRankAndAdvice(s);
    }

    if ((g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode == PLAY_MODE_TRAINING && v_r5 != 0) ||
        (g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode == PLAY_MODE_SUDOKU) ||
        g_AppMode == APP_MODE_QUICK_PLAY ||
        g_AppMode == APP_MODE_WIRELESS) {
        TouchBtnMgr_RemoveButton(s->btnMgr, 1);
        TouchBtnMgr_RemoveButton(s->btnMgr, 2);
        TouchBtnMgr_RemoveButton(s->btnMgr, 3);
    }

    s->f_ea0 = v_r5;
}

/* --- result_scene_update.c --- */
#define START_FADE(mode, dir, screen, frames) \
    if (g_FadeMode == 0) {                 \
        g_FadeMode = (mode);               \
        g_FadeDirection = (dir);                \
        g_FadeScreenMask = (screen);             \
        g_FadeDuration = (frames);             \
        g_FadeTimer = 0;                    \
    }

#define NEXT_STATE(s)        \
    do {                     \
        (s)->f_6b4++;        \
        (s)->f_6b8 = -1;     \
        (s)->f_6bc = 0;      \
        (s)->f_6c0 = 0;      \
    } while (0)

void ResultScene_Update(ResultScene *s) {
    s32 btn = TouchBtnMgr_Update(s->btnMgr);
    s32 flag = 1;

    ResultScene_RenderSprites(s);

    if (g_AppMode == APP_MODE_WIRELESS && g_PlayMode == PLAY_MODE_VS_CALC) {
        if (s->vsRank == -1) {
            s32 all_ok;
            s32 num_players;
            s32 payload;
            WhPacketHdr hdr;
            s32 count;
            u32 mask = 0;
            s32 has_mask = 0;

            g_WhCommCtx->pktSize = 8;
            all_ok = 1;
            count = 0;
            WhComm_SetSendPacket(g_WhCommCtx, 4, &s->finalScore);

            if (WebNet_IsOnlineActive()) {
                mask = (u32)WebNet_GetActiveMask();
                has_mask = (mask != 0) ? 1 : 0;
            } else if (WhComm_GetRecvPacket(g_WhCommCtx, 0, &hdr, 0) != 0 && hdr.cmd == 4) {
                mask = hdr.flags;
                has_mask = 1;
            }

            if (has_mask != 0) {
                s32 i;
                num_players = MATH_CountPopulation(mask);

                for (i = 0; i < 16; i++) {
                    if ((mask & (1 << i)) != 0) {
                        if (WhComm_GetRecvPacket(g_WhCommCtx, i, &hdr, &payload) != 0) {
                            if (hdr.cmd == 4) {
                                s->vsScores[i] = payload;
                                if (i != g_WhCommCtx->aid) {
                                    if ((u32)s->vsScores[i] < (u32)s->finalScore) {
                                        count++;
                                    }
                                }
                            } else {
                                all_ok = 0;
                                if (!WebNet_IsOnlineActive() && (hdr.cmd == 2 || hdr.cmd == 0)) {
                                    if (g_WhCommCtx->aid == 0) {
                                        g_WhCommCtx->abortFlag = 1;
                                        WhComm_SetDisconnectFlag(1);
                                        return;
                                    }
                                }
                                break;
                            }
                        } else {
                            all_ok = 0;
                            break;
                        }
                    }
                }

                if (all_ok != 0) {
                    u8 *buf = (u8 *)AppHeap_Alloc(0x8000, 0);
                    s->vsRank = count + 1;
                    s->vsPlayerCount = num_players;
                    ResultScene_LoadLeftObjGfx(s, buf);
                    ResultScene_FormatVsRankResult(s, buf + 0x6400, buf + 0x6c00, buf + 0x7400, buf + 0x800);
                    AppHeap_Free(buf);
                }
            }
            flag = 0;
        }
        if (WebNet_IsOnlineActive()) {
            s32 flipTouch = (TouchBtnMgr_IsTriggered(s->btnMgr) != 0 && btn == 6) ? 1 : 0;
            WebNetScoreboard_Update(flipTouch, g_PadTriggered, (s->vsRank != -1) ? 1 : 0);
        } else if (s->textMgr != 0) {
            DocDialog_Update(s->textMgr);
        }
    }

    switch ((int)(s->f_6b4)) {
    case 0:
        if (s->f_6b8 == 0) {
            START_FADE(g_FadeNextMode, 1, 3, 0x10);
        } else {
            switch ((int)(g_FadeMode == 0)) {
            default:
                NEXT_STATE(s);
                break;
            case 0:
                break;
            }
        }
        break;

    case 1:
        if (s->f_6bc == 0) {
            if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0) {
                switch (btn) {
                case 0:
                    if (flag != 0) {
                        s->f_6c4 = btn;
                        NEXT_STATE(s);
                        Audio_PlaySfx(0x13);
                    }
                    break;
                case 1:
                case 2:
                case 3:
                    if (s->f_70c != 0 && btn - 1 < s->f_724) {
                        s->f_6c4 = (s->f_6c4 == btn) ? -1 : btn;
                        s->f_734[btn - 1] ^= 1;
                        if (s->f_734[btn - 1] == 0) {
                            Audio_PlaySfx(0x3d);
                        } else {
                            Audio_PlaySfx(0x1c);
                        }
                    }
                    break;
                case 4:
                case 5:
                    if (s->f_70c != 0 && s->showingAdvice == 0) {
                        if ((btn == 4 && s->f_740 == 0) || (btn == 5 && s->f_740 != 0)) {
                            s32 i;
                            for (i = 0; i < 3; i++) {
                                s->f_734[i] = 0;
                            }
                            s->f_6c4 = -1;
                            s->f_724 = 0;
                            s->f_6bc = 1;
                            Audio_PlaySfx(0x3d);
                        }
                    }
                    break;
                case 7:
                    if (WebNet_IsOnlineActive() && g_AppMode == APP_MODE_WIRELESS && g_PlayMode == PLAY_MODE_VS_CALC) {
                        WebLobby_OnLeaveFromResult();
                        g_PlayMode = PLAY_MODE_NONE;
                        s->f_6c4 = btn;
                        NEXT_STATE(s);
                        Audio_PlaySfx(0);
                    }
                    break;
                }
            }
        } else {
            s->f_740 ^= 1;
            ScoreBoard_LoadScoreDigitSprites(&s->scoreBoard, s->f_740);
            ScoreBoard_LoadSignatureSprites(&s->scoreBoard, s->f_740);
            s->f_724 = s->scoreBoard.pages[s->f_740].count;
            s->f_728 = s->scoreBoard.pages[s->f_740].placedRank;
            s->f_6bc = 0;
        }
        break;

    case 2:
        if ((s->f_744 < 0xaa && s->f_6b8 >= 0x3c) || (s->f_744 >= 0xaa && s->f_6b8 >= 0x1e)) {
            NEXT_STATE(s);
        }
        break;

    case 3:
        switch (g_AppMode) {
        case APP_MODE_DAILY_TRAINING: {
            s32 val = g_PlayMode;
            switch (val) {
            case 1:
                if (s->f_6b8 == 0) {
                    if (s->showingAdvice == 0) {
                        START_FADE(3, 0, 2, 0x10);
                    } else {
                        START_FADE(3, 0, 3, 0x10);
                    }
                } else {
                    switch ((int)(g_FadeMode == 0)) {
                    default:
                        if (s->showingAdvice == 0) {
                            ResultScene_ShowSpeedRankAndAdvice(s);
                        } else {
                            ResultScene_SelectNextScene(s);
                        }
                        NEXT_STATE(s);
                        break;
                    case 0:
                        break;
                    }
                }
                break;
            case 13:
                if (s->f_6b8 == 0) {
                    START_FADE(3, 0, 3, 0x10);
                } else {
                    switch ((int)(g_FadeMode == 0)) {
                    default:
                        ResultScene_SelectNextScene(s);
                        NEXT_STATE(s);
                        break;
                    case 0:
                        break;
                    }
                }
                break;
            default:
                if (s->f_6b8 == 0) {
                    START_FADE(3, 0, 3, 0x10);
                    if (val == 2) {
                        Audio_FadeBgmVolume(0, 0x10);
                    }
                } else {
                    switch ((int)(g_FadeMode == 0)) {
                    default:
                        ResultScene_SelectNextScene(s);
                        break;
                    case 0:
                        break;
                    }
                }
                break;
            }
            break;
        }
        case APP_MODE_QUICK_PLAY:
        case APP_MODE_WIRELESS:
            if (s->f_6b8 == 0) {
                if (s->showingAdvice == 0 && g_AppMode == APP_MODE_QUICK_PLAY && g_PlayMode == PLAY_MODE_QUICK_CALC) {
                    START_FADE(3, 0, 2, 0x10);
                } else {
                    START_FADE(3, 0, 3, 0x10);
                }
                if (g_AppMode == APP_MODE_QUICK_PLAY && g_PlayMode == PLAY_MODE_QUICK_STROOP) {
                    Audio_FadeBgmVolume(0, 0x10);
                }
            } else {
                switch ((int)(g_FadeMode == 0)) {
                default:
                    ResultScene_SelectNextScene(s);
                    break;
                case 0:
                    break;
                }
            }
            break;
        }
        break;

    case 4:
        if (s->f_6b8 == 0) {
            START_FADE(g_FadeNextMode, 1, 2, 0x10);
        } else {
            switch ((int)(g_FadeMode == 0)) {
            default:
                NEXT_STATE(s);
                break;
            case 0:
                break;
            }
        }
        break;

    case 5:
        if (TouchBtnMgr_IsTriggered(s->btnMgr) != 0 && btn == 0) {
            s->f_6c4 = btn;
            NEXT_STATE(s);
            NNS_SndPlayerStopSeqByPlayerNo(4, 0);
            NNS_SndPlayerStopSeqByPlayerNo(5, 0);
            NNS_SndPlayerStopSeqByPlayerNo(6, 0);
            NNS_SndPlayerStopSeqByPlayerNo(7, 0);
            Audio_PlaySfx(0x13);
        }
        break;

    case 6:
        if (s->f_6b8 == 0) {
            START_FADE(3, 0, 3, 0x10);
        } else {
            switch ((int)(g_FadeMode == 0)) {
            default:
                ResultScene_SelectNextScene(s);
                break;
            case 0:
                break;
            }
        }
        break;
    }

    s->f_6b8++;
    s->f_6d0++;
}
