#include "game/scene_ids.h"
#include "game/engine.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u8 pad0[0x72c];
    s32 f72c;
    u8 pad730[0xea0 - 0x730];
    s32 fea0;
} Scene71;

extern s32 g_CheckSessionStateFlag;
extern s32 g_LastResultRankValue;

extern void BrainAgeCheck_RecordTestScore(int val);
extern int BrainAgeCheck_GetCurrentTest(void);
extern int BrainAgeCheck_ScoreNumberCrunch(int frames);
extern int BrainAgeCheck_ScoreConnectMaze(int frames);
extern int BrainAgeCheck_ScoreWordMemory(int score);
extern int BrainAgeCheck_ScoreSpeedCount(int frames);
extern int BrainAgeCheck_ScoreStroop(int frames);
extern int BrainAgeCheck_ScoreCalc20(int frames);

extern int WebNet_IsOnlineActive(void);
extern void WebLobby_OnPlayAgainFromResult(void);

void ResultScene_SelectNextScene(Scene71 *s) {
    switch (g_AppMode) {
    case APP_MODE_DAILY_TRAINING:
    default:
        if (g_PlayMode == PLAY_MODE_TRAINING) {
            if (s->fea0 == 0) {
                g_NextSceneId = SCENE_TRAINING_FEEDBACK;
            } else {
                Audio_StopBgm(0x28);
                g_NextSceneId = SCENE_GAME_SELECT;
            }
        } else if (g_PlayMode == PLAY_MODE_SUDOKU) {
            switch (s->f72c) {
            case 0:
            default:
                g_NextSceneId = SCENE_SUDOKU_SELECT;
                Audio_StopBgm(0x28);
                break;
            case 1:
                g_NextSceneId = SCENE_SUDOKU_HARD_UNLOCKED;
                break;
            case 2:
                g_NextSceneId = SCENE_SUDOKU_CONGRATS_A;
                break;
            case 3:
                g_NextSceneId = SCENE_SUDOKU_CONGRATS_B;
                break;
            }
        } else {
            int score;
            switch (g_LastGameSceneId) {
            case 0x11:
                score = BrainAgeCheck_ScoreCalc20(g_LastResultRankValue);
                break;
            case 0x2a:
                score = BrainAgeCheck_ScoreWordMemory(g_LastResultRankValue);
                break;
            case 0x1d:
                score = BrainAgeCheck_ScoreStroop(g_LastResultRankValue);
                break;
            case 0x1c:
                score = BrainAgeCheck_ScoreStroop((g_LastResultRankValue * 5) / 2);
                break;
            case 0x27:
                score = BrainAgeCheck_ScoreSpeedCount(g_LastResultRankValue);
                break;
            case 0x28:
            case 0x29:
                score = BrainAgeCheck_ScoreConnectMaze(g_LastResultRankValue);
                break;
            case 0x31:
                score = BrainAgeCheck_ScoreNumberCrunch(g_LastResultRankValue);
                break;
            }
            BrainAgeCheck_RecordTestScore(score);
            if (g_CheckSessionStateFlag != 0) {
                if (g_BrainAgeCheckStep == 3) {
                    g_NextSceneId = SCENE_BRAIN_AGE_RESULT;
                } else {
                    g_NextSceneId = SCENE_GAME_SELECT;
                }
                Audio_StopBgm(0x28);
            } else {
                int next = BrainAgeCheck_GetCurrentTest();
                if (next == 0xe) {
                    g_NextSceneId = SCENE_BRAIN_AGE_RESULT;
                    Audio_StopBgm(0x28);
                } else {
                    g_LastGameSceneId = next;
                    g_NextSceneId = SCENE_GAME_EXPLAIN;
                    Audio_StopBgm(0x28);
                }
            }
        }
        break;
    case APP_MODE_QUICK_PLAY:
        g_NextSceneId = SCENE_KAWASHIMA_68;
        break;
    case APP_MODE_WIRELESS:
        if (g_PlayMode == PLAY_MODE_VS_CALC) {
            if (WebNet_IsOnlineActive()) {
                WebLobby_OnPlayAgainFromResult();
                g_NextSceneId = SCENE_WIRELESS_VS_HOST;
            } else {
                g_NextSceneId = SCENE_WIRELESS_VS_LOBBY;
            }
        } else {
            g_NextSceneId = SCENE_WIRELESS_MENU;
        }
        break;
    }
}