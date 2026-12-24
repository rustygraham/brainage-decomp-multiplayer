#include "game/scene_ids.h"
#include "sdk/nnsys.h"
#include "game/game_ids.h"
#include "game/engine.h"
#include "portable_types.h"
#include "sdk/nitro.h"
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef volatile u16 vu16;
typedef volatile u32 vu32;

extern void GX_ResetBankForBG(void);
extern void GX_ResetBankForOBJ(void);
extern void GX_ResetBankForTex(void);
extern void GX_ResetBankForTexPltt(void);
extern void Gfx_SetMainBg0Offset(s32 a, s32 b);
extern void Gfx_SetMainBg1Offset(s32 a, s32 b);
extern void Gfx_SetMainBg2Offset(s32 a, s32 b);
extern void Gfx_SetMainBg3Offset(s32 a, s32 b);
extern void GX_ResetBankForSubBG(void);
extern void GX_ResetBankForSubOBJ(void);
extern void Gfx_SetSubBg0Offset(s32 a, s32 b);
extern void Gfx_SetSubBg2Offset(s32 a, s32 b);
extern void Gfx_SetSubBg3Offset(s32 a, s32 b);

extern void Calc_InitScene(void *p);
extern int Calc_Destroy(void *p);
extern void * Calc_Create(void *p, s32 a0, s32 a1, s32 a2, s32 a3);
extern void ProfileSelect_InitScene(void *p);
extern int ProfileSelect_Destroy(void *p);
extern void * ProfileSelect_Create(void *p);
extern void TriangleMath_InitScene(void *p);
extern int TriangleMath_Destroy(void *p);
extern void * TriangleMath_Create(void *p, s32 a0);
extern void ResultGraphScene_InitScene(void *p);
extern int ResultGraphScene_Destroy(void *p);
extern void * ResultGraphScene_Create(void *p);
extern void RecordGraphScene_InitScene(void *p);
extern int RecordGraphScene_Destroy(void *p);
extern void * RecordGraphScene_Create(void *p);
extern void StampCheck_InitScene(void *p);
extern int StampCheck_Destroy(void *p);
extern void * StampCheck_Create(void *p);
extern void HandSelect_InitScene(void *p);
extern int HandSelect_Destroy(void *p);
extern void * HandSelect_Create(void *p);
extern void ProfileConfirm_InitScene(void *p);
extern int ProfileConfirm_Destroy(void *p);
extern void * ProfileConfirm_Create(void *p);
extern void BirthdayEntry_InitScene(void *p);
extern int BirthdayEntry_Destroy(void *p);
extern void * BirthdayEntry_Create(void *p, s32 a0);
extern void SignatureEntry_InitScene(void *p);
extern int SignatureEntry_Destroy(void *p);
extern void * SignatureEntry_Create(void *p);
extern void TimeLapse_InitScene(void *p);
extern int TimeLapse_Destroy(void *p);
extern void * TimeLapse_Create(void *p);
extern void StampDesign_InitScene(void *p);
extern int StampDesign_Destroy(void *p);
extern void * StampDesign_Create(void *p);
extern void OptionMenu_InitScene(void *p);
extern int OptionMenu_Destroy(void *p);
extern void * OptionMenu_Create(void *p);
extern void OptionReadSetting_InitScene(void *p);
extern int OptionReadSetting_Destroy(void *p);
extern void * OptionReadSetting_Create(void *p);
extern void OptionEraseData_InitScene(void *p);
extern int OptionEraseData_Destroy(void *p);
extern void * OptionEraseData_Create(void *p);
extern void OptionSetup_InitScene(void *p);
extern int OptionSetup_Destroy(void *p);
extern void * OptionSetup_Create(void *p);
extern void OptionTips_InitScene(void *p);
extern int OptionTips_Destroy(void *p);
extern void * OptionTips_Create(void *p);
extern void OptionSignature_InitScene(void *p);
extern int OptionSignature_Destroy(void *p);
extern void * OptionSignature_Create(void *p);
extern void DebugFillSave_InitScene(void *p);
extern int DebugFillSave_Destroy(void *p);
extern void * DebugFillSave_Create(void *p);
extern void TimeConfirm_InitScene(void *p);
extern int TimeConfirm_Destroy(void *p);
extern void * TimeConfirm_Create(void *p);
extern void QuickPlayMenu_InitScene(void *p);
extern int QuickPlayMenu_Destroy(void *p);
extern void * QuickPlayMenu_Create(void *p);
extern void RankingScene_InitScene(void *p);
extern int RankingScene_Destroy(void *p);
extern void * RankingScene_Create(void *p);
extern void SudokuPuzzleList_LoadDifficulty(void *p, s32 a);
extern void SudokuPuzzleList_FreeGlobal(void);
extern void SudokuPuzzleList_AllocGlobal(void);
extern void SudokuScene_InitScene(void *p, s32 a);
extern void * SudokuScene_Create(void *p);
extern void SudokuSelect_InitScene(void *p);
extern int SudokuSelect_Destroy(void *p);
extern void * SudokuSelect_Create(void *p);
extern void SudokuMenu_InitScene(void *p);
extern int SudokuMenu_Destroy(void *p);
extern void * SudokuMenu_Create(void *p);
extern void SudokuLesson_InitScene(void *p);
extern int SudokuLesson_Destroy(void *p);
extern void * SudokuLesson_Create(void *p);
extern void SudokuGuide_InitScene(void *p);
extern int SudokuGuide_Destroy(void *p);
extern void * SudokuGuide_Create(void *p);
extern s32 AppHeap_GetFreeSize(void);
extern void EmptyScene_Init(void *p);
extern void EmptyScene_Destroy(void *p);
extern void * EmptyScene_Create(void *p);
extern void WordMemory_InitScene(void *p);
extern int WordMemory_Destroy(void *p);
extern void * WordMemory_Create(void *p);
extern void SyllableCount_InitScene(void *p);
extern int SyllableCount_Destroy(void *p);
extern void * SyllableCount_Create(void *p);
extern void HeadCount_InitScene(void *p, s32 a0);
extern int BrainAgeResult_Destroy(void *p);
extern void * HeadCount_Create(void *p);
extern void LogoScene_InitScene(void *p);
extern void LogoScene_Destroy(void *p);
extern void * LogoScene_Create(void *p);
extern void KawashimaScene_InitScene(void *p, s32 a0);
extern int KawashimaScene_Destroy(void *p);
extern void * KawashimaScene_Create(void *p);
extern void HomeMenu_InitScene(void *p);
extern int HomeMenu_Destroy(void *p);
extern void * HomeMenu_Create(void *p);
extern void Stroop_InitScene(void *p, s32 a0, s32 a1);
extern int Stroop_Destroy(void *p);
extern void * Stroop_Create(void *p);
extern void Counting_InitScene(void *p);
extern int SpeedCount_Destroy(void *p);
extern void * SpeedCount_Create(void *p);
extern void LineConnect_InitScene(void *p);
extern int ConnectMaze_Destroy(void *p);
extern void * ConnectMaze_Create(void *p, s32 a0);
extern void ResultScene_InitScene(void *p);
extern int ResultScene_Destroy(void *p);
extern void * ResultScene_Create(void *p, s32 a0);
extern void FlashMemory_InitScene(void *p);
extern int FlashMemory_Destroy(void *p);
extern void * FlashMemory_Create(void *p);
extern void NumberCrunch_InitScene(void *p);
extern int NumberCrunch_Destroy(void *p);
extern void * NumberCrunch_Create(void *p);
extern void TrainingMenu_InitScene(void *p);
extern int TrainingMenu_Destroy(void *p);
extern void * GameSelect_Create(void *p);
extern void DrawingQuiz_InitScene(void *p, s32 a0);
extern int DrawingQuiz_Destroy(void *p);
extern void * DrawingQuiz_Create(void *p);
extern void CountdownScene_InitScene(void *p);
extern int CountdownScene_Destroy(void *p);
extern void * CountdownScene_Create(void *p);
extern void DrawingGallery_InitScene(void *p, s32 a0);
extern int DrawingGallery_Destroy(void *p);
extern void * DrawingGallery_Create(void *p);
extern void InterviewScene_InitScene(void *p);
extern int InterviewScene_Destroy(void *p);
extern void * InterviewScene_Create(void *p);
extern void DummyScene_Init(void *p);
extern void DummyScene_Destroy(void *p);
extern void * DummyScene_Create(void *p);
extern void ReadingAloud_InitScene(void *p);
extern int ReadingAloud_Destroy(void *p);
extern void * ReadingAloud_Create(void *p, s32 a0, s32 a1, s32 a2, s32 a3, s32 a4);
extern void SudokuDownload_InitScene(void *p);
extern void SudokuDownload_Destroy(void *p);
extern void * SudokuDownload_Create(void *p);

extern u8 g_HBlankMainBrightTable[2][0xc0];
extern u8 g_HBlankSubBrightTable[2][0xc0];
extern s32 g_AppHeapFreeBytes;
extern s32 g_ReadingPassageIdx;
extern u8 g_AppSleepEnabledFlag;
extern void *g_SudokuPuzzleList;

extern void *g_LogoScene;
extern void *g_KawashimaScene;
extern void *g_ProfileSelectScene;
extern void *g_SudokuMenuScene;
extern void *g_ProfileConfirmScene;
extern void *g_DrawingQuizScene;
extern void *g_NumberCrunchScene;
extern void *g_RecordGraphScene;
extern void *g_FlashMemoryScene;
extern void *g_ResultScene;
extern void *g_TriangleMathScene;
extern void *g_SudokuDownloadScene;
extern void *g_SudokuLessonScene;
extern void *g_SudokuGuideScene;
extern void *g_SudokuSelectScene;
extern void *g_SudokuScene;
extern void *g_QuickPlayMenuScene;
extern void *g_RankingScene;
extern void *g_ReadingAloudScene;
extern void *g_DebugFillSaveScene;
extern void *g_DrawingGalleryScene;
extern void *g_CountdownScene;
extern void *g_DummyScene;
extern void *g_HeadCountScene;
extern void *g_OptionSignatureScene;
extern void *g_StampDesignScene;
extern void *g_OptionMenuScene;
extern void *g_InterviewScene;
extern void *g_TimeLapseScene;
extern void *g_OptionSetupScene;
extern void *g_OptionTipsScene;
extern void *g_BirthdayEntryScene;
extern void *g_SignatureEntryScene;
extern void *g_HandSelectScene;
extern void *g_TimeConfirmScene;
extern void *g_GameSelectScene;
extern void *g_OptionEraseDataScene;
extern void *g_StampCheckScene;
extern void *g_OptionReadSettingScene;
extern void *g_ResultGraphScene;
extern void *g_SyllableCountScene;
extern void *g_WordMemoryScene;
extern void *g_LineConnectScene;
extern void *g_SpeedCountScene;
extern void *g_EmptyScene;
extern void *g_StroopScene;
extern void *g_HomeMenuScene;
extern void *g_CalcScene;


static inline void mi_cpu_fill_fast(void *dst, u32 val, u32 size) {
    volatile u32 tmp = val;
    MIi_CpuClearFast(tmp, dst, size);
}

static inline void mi_cpu_clear_fast(void *dst, u32 size) {
    mi_cpu_fill_fast(dst, 0, size);
}

void Fade_SetBlank(s32 screens) {
    s32 mode = g_FadeMode;
    if (mode == 0) {
        mode = g_FadeNextMode;
    }
    if (screens == 0) {
        screens = g_FadeScreenMask;
    }
    switch (mode) {
        case FADE_MODE_NONE:
        case FADE_MODE_BLACK:
            if (screens & 1) {
                GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT, -16);
            }
            if (screens & 2) {
                GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT_SUB, -16);
            }
            break;

        case FADE_MODE_WHITE:
            if (screens & 1) {
                GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT, 16);
            }
            if (screens & 2) {
                GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT_SUB, 16);
            }
            break;

        case FADE_MODE_WHITE_SCANLINE:
            if (screens & 1) {
                s32 i;
                GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT, 16);
                for (i = 0; i < 0xc0; i++) {
                    g_HBlankMainBrightTable[0][i] = 16;
                    g_HBlankMainBrightTable[1][i] = 16;
                }
            }
            if (screens & 2) {
                s32 i;
                GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT_SUB, 16);
                for (i = 0; i < 0xc0; i++) {
                    g_HBlankSubBrightTable[0][i] = 16;
                    g_HBlankSubBrightTable[1][i] = 16;
                }
            }
            break;
    }
}

void SceneMgr_ChangeScene(s32 scene) {
    switch (g_CurSceneId) {

        case SCENE_LOGO_NINTENDO: case SCENE_LOGO_COPYRIGHT: case SCENE_LOGO_CAUTION:
            {
                void *p = g_LogoScene;
                if (p != 0) {
                    LogoScene_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_LogoScene = 0;
            }
            break;
        case SCENE_TITLE: case SCENE_QUICK_PLAY_INTRO: case SCENE_QUICK_STROOP_CONFIRM: case SCENE_KAWASHIMA_06: case SCENE_QUICK_CALC_CONFIRM: case SCENE_WIRELESS_MENU: case SCENE_WIRELESS_VS_HOST: case SCENE_WIRELESS_VS_WAIT: case SCENE_WIRELESS_VS_LOBBY: case SCENE_WIRELESS_DEMO_HOST: case SCENE_KAWASHIMA_0D: case SCENE_BRAIN_AGE_RESULT: case SCENE_BRAIN_AGE_RESULT_DEMO: case SCENE_GAME_EXPLAIN: case SCENE_DIFFICULTY_SELECT: case SCENE_TRAINING_FEEDBACK: case SCENE_UNLOCK_ANNOUNCE: case SCENE_KAWASHIMA_51: case SCENE_KAWASHIMA_52: case SCENE_KAWASHIMA_53: case SCENE_KAWASHIMA_54: case SCENE_KAWASHIMA_55: case SCENE_KAWASHIMA_56: case SCENE_NEW_PROFILE_INTRO: case SCENE_KAWASHIMA_58: case SCENE_KAWASHIMA_5A: case SCENE_FIRST_CHECK_MIC_PROMPT: case SCENE_CHECK_MIC_PROMPT: case SCENE_PROFILE_CREATED: case SCENE_DAILY_GREETING: case SCENE_KAWASHIMA_63: case SCENE_KAWASHIMA_64: case SCENE_CHECK_VOICE_PROMPT: case SCENE_CHECK_CONTINUE_PROMPT: case SCENE_DAILY_EVENT_HOST: case SCENE_KAWASHIMA_68: case SCENE_TRAINING_QUIET_PROMPT: case SCENE_TRAINING_START_PROMPT: case SCENE_KAWASHIMA_78: case SCENE_SUDOKU_INTRO: case SCENE_SUDOKU_KAWASHIMA_7F: case SCENE_SUDOKU_ASSIST_PROMPT: case SCENE_SUDOKU_RESUME_PROMPT: case SCENE_SUDOKU_SUSPEND_RESUME_MENU: case SCENE_SUDOKU_SUSPEND_OVERWRITE: case SCENE_SUDOKU_OVERWRITE_CONFIRM: case SCENE_SUDOKU_HARD_UNLOCKED: case SCENE_SUDOKU_CONGRATS_A: case SCENE_SUDOKU_CONGRATS_B:
            {
                void *p = g_KawashimaScene;
                if (p != 0) {
                    KawashimaScene_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_KawashimaScene = 0;
            }
            break;
        case SCENE_SUDOKU_GUIDE:
            {
                void *p = g_SudokuGuideScene;
                if (p != 0) {
                    SudokuGuide_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_SudokuGuideScene = 0;
            }
            break;
        case SCENE_SUDOKU_LESSON: case SCENE_SUDOKU_LESSON_ALT1: case SCENE_SUDOKU_LESSON_ALT2:
            {
                void *p = g_SudokuLessonScene;
                if (p != 0) {
                    SudokuLesson_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_SudokuLessonScene = 0;
            }
            break;
        case SCENE_SUDOKU_DOWNLOAD:
            {
                void *p = g_SudokuDownloadScene;
                if (p != 0) {
                    SudokuDownload_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_SudokuDownloadScene = 0;
            }
            break;
        case SCENE_PROFILE_SELECT:
            {
                void *p = g_ProfileSelectScene;
                if (p != 0) {
                    ProfileSelect_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_ProfileSelectScene = 0;
            }
            break;
        case SCENE_CALC_100: case SCENE_CALC_20: case SCENE_CALC_100_HARD: case SCENE_VOICE_CALC: case SCENE_CALC_VARIANT_14: case SCENE_CALC_VARIANT_15: case SCENE_CALC_VARIANT_16: case SCENE_CALC_VARIANT_17:
            {
                void *p = g_CalcScene;
                if (p != 0) {
                    Calc_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_CalcScene = 0;
            }
            break;
        case SCENE_READING_ALOUD: case SCENE_READING_ALOUD_ALT:
            {
                void *p = g_ReadingAloudScene;
                if (p != 0) {
                    ReadingAloud_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_ReadingAloudScene = 0;
            }
            break;
        case SCENE_HOME_MENU:
            {
                void *p = g_HomeMenuScene;
                if (p != 0) {
                    HomeMenu_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_HomeMenuScene = 0;
            }
            break;
        case SCENE_STROOP_50_ALT: case SCENE_STROOP_20: case SCENE_STROOP_50:
            {
                void *p = g_StroopScene;
                if (p != 0) {
                    Stroop_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_StroopScene = 0;
            }
            break;
        case SCENE_EMPTY:
            {
                void *p = g_EmptyScene;
                if (p != 0) {
                    EmptyScene_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_EmptyScene = 0;
            }
            break;
        case SCENE_TRIANGLE_MATH_NORMAL: case SCENE_TRIANGLE_MATH_HARD: case SCENE_TRIANGLE_MATH_MODE2: case SCENE_TRIANGLE_MATH_MODE3: case SCENE_TRIANGLE_MATH_MODE4: case SCENE_TRIANGLE_MATH_MODE5:
            {
                void *p = g_TriangleMathScene;
                if (p != 0) {
                    TriangleMath_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_TriangleMathScene = 0;
            }
            break;
        case SCENE_SPEED_COUNTING:
            {
                void *p = g_SpeedCountScene;
                if (p != 0) {
                    SpeedCount_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_SpeedCountScene = 0;
            }
            break;
        case SCENE_CONNECT_MAZE_0: case SCENE_CONNECT_MAZE_1:
            {
                void *p = g_LineConnectScene;
                if (p != 0) {
                    ConnectMaze_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_LineConnectScene = 0;
            }
            break;
        case SCENE_WORD_MEMORY:
            {
                void *p = g_WordMemoryScene;
                if (p != 0) {
                    WordMemory_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_WordMemoryScene = 0;
            }
            break;
        case SCENE_RESULT:
            {
                void *p = g_ResultScene;
                if (p != 0) {
                    ResultScene_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_ResultScene = 0;
            }
            break;
        case SCENE_SYLLABLE_COUNT:
            {
                void *p = g_SyllableCountScene;
                if (p != 0) {
                    SyllableCount_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_SyllableCountScene = 0;
            }
            break;
        case SCENE_LOW_TO_HIGH:
            {
                void *p = g_FlashMemoryScene;
                if (p != 0) {
                    FlashMemory_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_FlashMemoryScene = 0;
            }
            break;
        case SCENE_RESULT_GRAPH:
            {
                void *p = g_ResultGraphScene;
                if (p != 0) {
                    ResultGraphScene_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_ResultGraphScene = 0;
            }
            break;
        case SCENE_RECORD_GRAPH:
            {
                void *p = g_RecordGraphScene;
                if (p != 0) {
                    RecordGraphScene_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_RecordGraphScene = 0;
            }
            break;
        case SCENE_STAMP_CHECK:
            {
                void *p = g_StampCheckScene;
                if (p != 0) {
                    StampCheck_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_StampCheckScene = 0;
            }
            break;
        case SCENE_NUMBER_CRUNCHER:
            {
                void *p = g_NumberCrunchScene;
                if (p != 0) {
                    NumberCrunch_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_NumberCrunchScene = 0;
            }
            break;
        case SCENE_GAME_SELECT:
            {
                void *p = g_GameSelectScene;
                if (p != 0) {
                    TrainingMenu_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_GameSelectScene = 0;
            }
            break;
        case SCENE_DRAWING_QUIZ_NEW: case SCENE_DRAWING_QUIZ_REVIEW: case SCENE_DRAWING_QUIZ_ALT:
            {
                void *p = g_DrawingQuizScene;
                if (p != 0) {
                    DrawingQuiz_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_DrawingQuizScene = 0;
            }
            break;
        case SCENE_TIME_CONFIRM: case SCENE_TIME_CONFIRM_ALT:
            {
                void *p = g_TimeConfirmScene;
                if (p != 0) {
                    TimeConfirm_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_TimeConfirmScene = 0;
            }
        case SCENE_HAND_SELECT: case SCENE_HAND_SELECT_ALT: case SCENE_OPTION_HAND_SELECT:
            {
                void *p = g_HandSelectScene;
                if (p != 0) {
                    HandSelect_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_HandSelectScene = 0;
            }
        case SCENE_SIGNATURE_ENTRY: case SCENE_SIGNATURE_ENTRY_ALT:
            {
                void *p = g_SignatureEntryScene;
                if (p != 0) {
                    SignatureEntry_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_SignatureEntryScene = 0;
            }
        case SCENE_BIRTHDAY_ENTRY_YEAR: case SCENE_BIRTHDAY_ENTRY_YEAR_ALT: case SCENE_BIRTHDAY_ENTRY_MONTH: case SCENE_BIRTHDAY_ENTRY_DAY:
            {
                void *p = g_BirthdayEntryScene;
                if (p != 0) {
                    BirthdayEntry_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_BirthdayEntryScene = 0;
            }
            break;
        case SCENE_PROFILE_CONFIRM:
            {
                void *p = g_ProfileConfirmScene;
                if (p != 0) {
                    ProfileConfirm_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_ProfileConfirmScene = 0;
            }
            break;
        case SCENE_COUNTDOWN:
            {
                void *p = g_CountdownScene;
                if (p != 0) {
                    CountdownScene_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_CountdownScene = 0;
            }
            break;
        case SCENE_TIME_LAPSE:
            {
                void *p = g_TimeLapseScene;
                if (p != 0) {
                    TimeLapse_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_TimeLapseScene = 0;
            }
            break;
        case SCENE_INTERVIEW:
            {
                void *p = g_InterviewScene;
                if (p != 0) {
                    InterviewScene_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_InterviewScene = 0;
            }
            break;
        case SCENE_STAMP_DESIGN:
            {
                void *p = g_StampDesignScene;
                if (p != 0) {
                    StampDesign_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_StampDesignScene = 0;
            }
            break;
        case SCENE_OPTION_MENU:
            {
                void *p = g_OptionMenuScene;
                if (p != 0) {
                    OptionMenu_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_OptionMenuScene = 0;
            }
            break;
        case SCENE_OPTION_SETUP:
            {
                void *p = g_OptionSetupScene;
                if (p != 0) {
                    OptionSetup_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_OptionSetupScene = 0;
            }
            break;
        case SCENE_OPTION_TIPS:
            {
                void *p = g_OptionTipsScene;
                if (p != 0) {
                    OptionTips_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_OptionTipsScene = 0;
            }
            break;
        case SCENE_OPTION_ERASE_DATA:
            {
                void *p = g_OptionEraseDataScene;
                if (p != 0) {
                    OptionEraseData_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_OptionEraseDataScene = 0;
            }
            break;
        case SCENE_OPTION_READ_SETTING:
            {
                void *p = g_OptionReadSettingScene;
                if (p != 0) {
                    OptionReadSetting_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_OptionReadSettingScene = 0;
            }
            break;
        case SCENE_OPTION_SIGNATURE:
            {
                void *p = g_OptionSignatureScene;
                if (p != 0) {
                    OptionSignature_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_OptionSignatureScene = 0;
            }
            break;
        case SCENE_DRAWING_GALLERY: case SCENE_DRAWING_GALLERY_ALT1: case SCENE_DRAWING_GALLERY_ALT2:
            {
                void *p = g_DrawingGalleryScene;
                if (p != 0) {
                    DrawingGallery_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_DrawingGalleryScene = 0;
            }
            break;
        case SCENE_HEAD_COUNT_NORMAL: case SCENE_HEAD_COUNT_HARD:
            {
                void *p = g_HeadCountScene;
                if (p != 0) {
                    BrainAgeResult_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_HeadCountScene = 0;
            }
            break;
        case SCENE_DUMMY:
            {
                void *p = g_DummyScene;
                if (p != 0) {
                    DummyScene_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_DummyScene = 0;
            }
            break;
        case SCENE_DEBUG_FILL_SAVE:
            {
                void *p = g_DebugFillSaveScene;
                if (p != 0) {
                    DebugFillSave_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_DebugFillSaveScene = 0;
            }
            break;
        case SCENE_READING_CREDITS_0: case SCENE_READING_CREDITS_1: case SCENE_READING_CREDITS_2: case SCENE_READING_CREDITS_3: case SCENE_READING_PREVIEW:
            {
                void *p = g_ReadingAloudScene;
                if (p != 0) {
                    ReadingAloud_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_ReadingAloudScene = 0;
            }
            break;
        case SCENE_RANKING:
            {
                void *p = g_RankingScene;
                if (p != 0) {
                    RankingScene_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_RankingScene = 0;
            }
            break;
        case SCENE_QUICK_PLAY_MENU:
            {
                void *p = g_QuickPlayMenuScene;
                if (p != 0) {
                    QuickPlayMenu_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_QuickPlayMenuScene = 0;
            }
            break;
        case SCENE_SUDOKU_PLAY:
            if (g_SudokuScene != 0) {
                (*(void (**)(void *))(uptr)(*(u32 *)g_SudokuScene + 4))(g_SudokuScene);
            }
            g_SudokuScene = 0;
            break;
        case SCENE_SUDOKU_QUICK_PLAY:
            if (g_SudokuScene != 0) {
                (*(void (**)(void *))(uptr)(*(u32 *)g_SudokuScene + 4))(g_SudokuScene);
            }
            g_SudokuScene = 0;
            SudokuPuzzleList_FreeGlobal();
            break;
        case SCENE_SUDOKU_MENU:
            {
                void *p = g_SudokuMenuScene;
                if (p != 0) {
                    SudokuMenu_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_SudokuMenuScene = 0;
            }
            break;
        case SCENE_SUDOKU_SELECT:
            {
                void *p = g_SudokuSelectScene;
                if (p != 0) {
                    SudokuSelect_Destroy(p);
                    AppHeap_FreeObj(p);
                }
                g_SudokuSelectScene = 0;
            }
            break;
    }

    AppHeap_GetFreeSize();
    g_CurSceneId = scene;
    g_AppHeapFreeBytes = AppHeap_GetFreeSize();

    switch (g_CurSceneId) {

        case SCENE_LOGO_NINTENDO: case SCENE_LOGO_COPYRIGHT: case SCENE_LOGO_CAUTION:
            {
                void *p = AppHeap_AllocObj(8);
                if (p != 0) {
                    p = LogoScene_Create(p);
                }
                g_LogoScene = p;
                LogoScene_InitScene(p);
            }
            break;
        case SCENE_TITLE: case SCENE_QUICK_PLAY_INTRO: case SCENE_QUICK_STROOP_CONFIRM: case SCENE_QUICK_CALC_CONFIRM: case SCENE_WIRELESS_MENU: case SCENE_WIRELESS_VS_HOST: case SCENE_WIRELESS_VS_WAIT: case SCENE_WIRELESS_VS_LOBBY: case SCENE_WIRELESS_DEMO_HOST: case SCENE_KAWASHIMA_0D: case SCENE_BRAIN_AGE_RESULT: case SCENE_BRAIN_AGE_RESULT_DEMO: case SCENE_GAME_EXPLAIN: case SCENE_DIFFICULTY_SELECT: case SCENE_TRAINING_FEEDBACK: case SCENE_UNLOCK_ANNOUNCE: case SCENE_KAWASHIMA_51: case SCENE_KAWASHIMA_52: case SCENE_KAWASHIMA_53: case SCENE_KAWASHIMA_54: case SCENE_KAWASHIMA_55: case SCENE_KAWASHIMA_56: case SCENE_NEW_PROFILE_INTRO: case SCENE_KAWASHIMA_58: case SCENE_KAWASHIMA_5A: case SCENE_FIRST_CHECK_MIC_PROMPT: case SCENE_CHECK_MIC_PROMPT: case SCENE_PROFILE_CREATED: case SCENE_DAILY_GREETING: case SCENE_KAWASHIMA_63: case SCENE_KAWASHIMA_64: case SCENE_CHECK_VOICE_PROMPT: case SCENE_CHECK_CONTINUE_PROMPT: case SCENE_DAILY_EVENT_HOST: case SCENE_KAWASHIMA_68: case SCENE_TRAINING_QUIET_PROMPT: case SCENE_TRAINING_START_PROMPT: case SCENE_KAWASHIMA_78: case SCENE_SUDOKU_INTRO: case SCENE_SUDOKU_KAWASHIMA_7F: case SCENE_SUDOKU_ASSIST_PROMPT: case SCENE_SUDOKU_RESUME_PROMPT: case SCENE_SUDOKU_SUSPEND_RESUME_MENU: case SCENE_SUDOKU_SUSPEND_OVERWRITE: case SCENE_SUDOKU_OVERWRITE_CONFIRM: case SCENE_SUDOKU_HARD_UNLOCKED: case SCENE_SUDOKU_CONGRATS_A: case SCENE_SUDOKU_CONGRATS_B:
            {
                void *p = AppHeap_AllocObj(0x00000ea4);
                if (p != 0) {
                    p = KawashimaScene_Create(p);
                }
                g_KawashimaScene = p;
                KawashimaScene_InitScene(p, g_CurSceneId);
            }
            break;
        case SCENE_SUDOKU_GUIDE:
            {
                void *p = AppHeap_AllocObj(0x6e0);
                if (p != 0) {
                    p = SudokuGuide_Create(p);
                }
                g_SudokuGuideScene = p;
                SudokuGuide_InitScene(p);
            }
            break;
        case SCENE_SUDOKU_LESSON: case SCENE_SUDOKU_LESSON_ALT1: case SCENE_SUDOKU_LESSON_ALT2:
            {
                void *p = AppHeap_AllocObj(0x000007a8);
                if (p != 0) {
                    p = SudokuLesson_Create(p);
                }
                g_SudokuLessonScene = p;
                SudokuLesson_InitScene(p);
            }
            break;
        case SCENE_SUDOKU_DOWNLOAD:
            {
                void *p = AppHeap_AllocObj(0x000006ec);
                if (p != 0) {
                    p = SudokuDownload_Create(p);
                }
                g_SudokuDownloadScene = p;
                SudokuDownload_InitScene(p);
            }
            break;
        case SCENE_PROFILE_SELECT:
            {
                void *p = AppHeap_AllocObj(0x00000724);
                if (p != 0) {
                    p = ProfileSelect_Create(p);
                }
                g_ProfileSelectScene = p;
                ProfileSelect_InitScene(p);
            }
            break;
        case SCENE_CALC_100: case SCENE_CALC_20: case SCENE_CALC_100_HARD:
            {
                void *p = AppHeap_AllocObj(0x00000c34);
                if (p != 0) {
                    p = Calc_Create(p, g_CurSceneId - 0x10, 0, 0, 0);
                }
                g_CalcScene = p;
                Calc_InitScene(p);
            }
            break;
        case SCENE_VOICE_CALC:
            {
                void *p = AppHeap_AllocObj(0x00000c34);
                if (p != 0) {
                    p = Calc_Create(p, 0, 0, 0, 1);
                }
                g_CalcScene = p;
                Calc_InitScene(p);
            }
            break;
        case SCENE_CALC_VARIANT_14:
            {
                void *p = AppHeap_AllocObj(0x00000c34);
                if (p != 0) {
                    p = Calc_Create(p, 0, 1, 0, 0);
                }
                g_CalcScene = p;
                Calc_InitScene(p);
            }
            break;
        case SCENE_CALC_VARIANT_15:
            {
                void *p = AppHeap_AllocObj(0x00000c34);
                if (p != 0) {
                    p = Calc_Create(p, 0, 0, 1, 0);
                }
                g_CalcScene = p;
                Calc_InitScene(p);
            }
            break;
        case SCENE_CALC_VARIANT_16:
            {
                void *p = AppHeap_AllocObj(0x00000c34);
                if (p != 0) {
                    p = Calc_Create(p, 0, 0, 2, 0);
                }
                g_CalcScene = p;
                Calc_InitScene(p);
            }
            break;
        case SCENE_CALC_VARIANT_17:
            {
                void *p = AppHeap_AllocObj(0x00000c34);
                if (p != 0) {
                    p = Calc_Create(p, 0, 0, 3, 0);
                }
                g_CalcScene = p;
                Calc_InitScene(p);
            }
            break;
        case SCENE_READING_ALOUD: case SCENE_READING_ALOUD_ALT:
            {
                void *p = AppHeap_AllocObj(0x00000bb8);
                if (p != 0) {
                    p = ReadingAloud_Create(p, g_ReadingPassageIdx, g_ReadingTextSetting, 1, 1, 0);
                }
                g_ReadingAloudScene = p;
                ReadingAloud_InitScene(p);
            }
            break;
        case SCENE_READING_PREVIEW:
            {
                void *p = AppHeap_AllocObj(0x00000bb8);
                if (p != 0) {
                    p = ReadingAloud_Create(p, g_ReadingPassageIdx, g_ReadingTextSetting, 1, 0, 1);
                }
                g_ReadingAloudScene = p;
                ReadingAloud_InitScene(p);
            }
            break;
        case SCENE_HOME_MENU:
            {
                void *p = AppHeap_AllocObj(0x000006f4);
                if (p != 0) {
                    p = HomeMenu_Create(p);
                }
                g_HomeMenuScene = p;
                HomeMenu_InitScene(p);
            }
            break;
        case SCENE_STROOP_50_ALT:
            {
                void *p = AppHeap_AllocObj(0x00000734);
                if (p != 0) {
                    p = Stroop_Create(p);
                }
                g_StroopScene = p;
                Stroop_InitScene(p, 0, 0x32);
            }
            break;
        case SCENE_STROOP_20:
            {
                void *p = AppHeap_AllocObj(0x00000734);
                if (p != 0) {
                    p = Stroop_Create(p);
                }
                g_StroopScene = p;
                Stroop_InitScene(p, 1, 0x14);
            }
            break;
        case SCENE_STROOP_50:
            {
                void *p = AppHeap_AllocObj(0x00000734);
                if (p != 0) {
                    p = Stroop_Create(p);
                }
                g_StroopScene = p;
                Stroop_InitScene(p, 1, 0x32);
            }
            break;
        case SCENE_TOGGLE_HANDEDNESS:
            g_IsLeftHanded = (g_IsLeftHanded ^ 1) ? 1 : 0;
            g_CurSceneId = SCENE_DEBUG_LAUNCHER_1E;
            break;
        case SCENE_EMPTY:
            {
                void *p = AppHeap_AllocObj(0x10);
                if (p != 0) {
                    p = EmptyScene_Create(p);
                }
                g_EmptyScene = p;
                EmptyScene_Init(p);
            }
            break;
        case SCENE_TRIANGLE_MATH_NORMAL:
            {
                void *p = AppHeap_AllocObj(0x000008bc);
                if (p != 0) {
                    p = TriangleMath_Create(p, 0);
                }
                g_TriangleMathScene = p;
                TriangleMath_InitScene(p);
            }
            break;
        case SCENE_TRIANGLE_MATH_HARD:
            {
                void *p = AppHeap_AllocObj(0x000008bc);
                if (p != 0) {
                    p = TriangleMath_Create(p, 1);
                }
                g_TriangleMathScene = p;
                TriangleMath_InitScene(p);
            }
            break;
        case SCENE_TRIANGLE_MATH_MODE2:
            {
                void *p = AppHeap_AllocObj(0x000008bc);
                if (p != 0) {
                    p = TriangleMath_Create(p, 2);
                }
                g_TriangleMathScene = p;
                TriangleMath_InitScene(p);
            }
            break;
        case SCENE_TRIANGLE_MATH_MODE3:
            {
                void *p = AppHeap_AllocObj(0x000008bc);
                if (p != 0) {
                    p = TriangleMath_Create(p, 3);
                }
                g_TriangleMathScene = p;
                TriangleMath_InitScene(p);
            }
            break;
        case SCENE_TRIANGLE_MATH_MODE4:
            {
                void *p = AppHeap_AllocObj(0x000008bc);
                if (p != 0) {
                    p = TriangleMath_Create(p, 4);
                }
                g_TriangleMathScene = p;
                TriangleMath_InitScene(p);
            }
            break;
        case SCENE_TRIANGLE_MATH_MODE5:
            {
                void *p = AppHeap_AllocObj(0x000008bc);
                if (p != 0) {
                    p = TriangleMath_Create(p, 5);
                }
                g_TriangleMathScene = p;
                TriangleMath_InitScene(p);
            }
            break;
        case SCENE_SPEED_COUNTING:
            {
                void *p = AppHeap_AllocObj(0x000006d8);
                if (p != 0) {
                    p = SpeedCount_Create(p);
                }
                g_SpeedCountScene = p;
                Counting_InitScene(p);
            }
            break;
        case SCENE_CONNECT_MAZE_0:
            {
                void *p = AppHeap_AllocObj(0x0001099c);
                if (p != 0) {
                    p = ConnectMaze_Create(p, 0);
                }
                g_LineConnectScene = p;
                LineConnect_InitScene(p);
            }
            break;
        case SCENE_CONNECT_MAZE_1:
            {
                void *p = AppHeap_AllocObj(0x0001099c);
                if (p != 0) {
                    p = ConnectMaze_Create(p, 1);
                }
                g_LineConnectScene = p;
                LineConnect_InitScene(p);
            }
            break;
        case SCENE_WORD_MEMORY:
            {
                void *p = AppHeap_AllocObj(0x180);
                if (p != 0) {
                    p = WordMemory_Create(p);
                }
                g_WordMemoryScene = p;
                WordMemory_InitScene(p);
            }
            break;
        case SCENE_RESULT:
            {
                void *p = AppHeap_AllocObj(0xfa0);
                if (p != 0) {
                    p = ResultScene_Create(p, g_LastGameSceneId);
                }
                g_ResultScene = p;
                ResultScene_InitScene(p);
            }
            break;
        case SCENE_SYLLABLE_COUNT:
            {
                void *p = AppHeap_AllocObj(0x74);
                if (p != 0) {
                    p = SyllableCount_Create(p);
                }
                g_SyllableCountScene = p;
                SyllableCount_InitScene(p);
            }
            break;
        case SCENE_LOW_TO_HIGH:
            {
                void *p = AppHeap_AllocObj(0x00000808);
                if (p != 0) {
                    p = FlashMemory_Create(p);
                }
                g_FlashMemoryScene = p;
                FlashMemory_InitScene(p);
            }
            break;
        case SCENE_RESULT_GRAPH:
            {
                void *p = AppHeap_AllocObj(0x6d0);
                if (p != 0) {
                    p = ResultGraphScene_Create(p);
                }
                g_ResultGraphScene = p;
                ResultGraphScene_InitScene(p);
            }
            break;
        case SCENE_RECORD_GRAPH:
            {
                void *p = AppHeap_AllocObj(0x6e0);
                if (p != 0) {
                    p = RecordGraphScene_Create(p);
                }
                g_RecordGraphScene = p;
                RecordGraphScene_InitScene(p);
            }
            break;
        case SCENE_STAMP_CHECK:
            {
                void *p = AppHeap_AllocObj(0x00000b6c);
                if (p != 0) {
                    p = StampCheck_Create(p);
                }
                g_StampCheckScene = p;
                StampCheck_InitScene(p);
            }
            break;
        case SCENE_NUMBER_CRUNCHER:
            {
                void *p = AppHeap_AllocObj(0x00010bc8);
                if (p != 0) {
                    p = NumberCrunch_Create(p);
                }
                g_NumberCrunchScene = p;
                NumberCrunch_InitScene(p);
            }
            break;
        case SCENE_GAME_SELECT:
            {
                void *p = AppHeap_AllocObj(0x0000078c);
                if (p != 0) {
                    p = GameSelect_Create(p);
                }
                g_GameSelectScene = p;
                TrainingMenu_InitScene(p);
            }
            break;
        case SCENE_DRAWING_QUIZ_NEW: case SCENE_DRAWING_QUIZ_ALT:
            {
                void *p = AppHeap_AllocObj(0x00010a10);
                if (p != 0) {
                    p = DrawingQuiz_Create(p);
                }
                g_DrawingQuizScene = p;
                DrawingQuiz_InitScene(p, 1);
            }
            break;
        case SCENE_DRAWING_QUIZ_REVIEW:
            {
                void *p = AppHeap_AllocObj(0x00010a10);
                if (p != 0) {
                    p = DrawingQuiz_Create(p);
                }
                g_DrawingQuizScene = p;
                DrawingQuiz_InitScene(p, 0);
            }
            break;
        case SCENE_TIME_CONFIRM: case SCENE_TIME_CONFIRM_ALT:
            {
                void *p = AppHeap_AllocObj(0x00002ef0);
                if (p != 0) {
                    p = TimeConfirm_Create(p);
                }
                g_TimeConfirmScene = p;
                TimeConfirm_InitScene(p);
            }
            break;
        case SCENE_HAND_SELECT: case SCENE_HAND_SELECT_ALT: case SCENE_OPTION_HAND_SELECT:
            {
                void *p = AppHeap_AllocObj(0x000006e8);
                if (p != 0) {
                    p = HandSelect_Create(p);
                }
                g_HandSelectScene = p;
                HandSelect_InitScene(p);
            }
            break;
        case SCENE_SIGNATURE_ENTRY: case SCENE_SIGNATURE_ENTRY_ALT:
            {
                void *p = AppHeap_AllocObj(0x000006e8);
                if (p != 0) {
                    p = SignatureEntry_Create(p);
                }
                g_SignatureEntryScene = p;
                SignatureEntry_InitScene(p);
            }
            break;
        case SCENE_BIRTHDAY_ENTRY_YEAR: case SCENE_BIRTHDAY_ENTRY_YEAR_ALT:
            {
                void *p = AppHeap_AllocObj(0x000006fc);
                if (p != 0) {
                    p = BirthdayEntry_Create(p, 0);
                }
                g_BirthdayEntryScene = p;
                BirthdayEntry_InitScene(p);
            }
            break;
        case SCENE_BIRTHDAY_ENTRY_MONTH:
            {
                void *p = AppHeap_AllocObj(0x000006fc);
                if (p != 0) {
                    p = BirthdayEntry_Create(p, 1);
                }
                g_BirthdayEntryScene = p;
                BirthdayEntry_InitScene(p);
            }
            break;
        case SCENE_BIRTHDAY_ENTRY_DAY:
            {
                void *p = AppHeap_AllocObj(0x000006fc);
                if (p != 0) {
                    p = BirthdayEntry_Create(p, 2);
                }
                g_BirthdayEntryScene = p;
                BirthdayEntry_InitScene(p);
            }
            break;
        case SCENE_PROFILE_CONFIRM:
            {
                void *p = AppHeap_AllocObj(0x000006d8);
                if (p != 0) {
                    p = ProfileConfirm_Create(p);
                }
                g_ProfileConfirmScene = p;
                ProfileConfirm_InitScene(p);
            }
            break;
        case SCENE_COUNTDOWN:
            {
                void *p = AppHeap_AllocObj(0x000006d4);
                if (p != 0) {
                    p = CountdownScene_Create(p);
                }
                g_CountdownScene = p;
                CountdownScene_InitScene(p);
            }
            break;
        case SCENE_TIME_LAPSE:
            {
                void *p = AppHeap_AllocObj(0x000007b8);
                if (p != 0) {
                    p = TimeLapse_Create(p);
                }
                g_TimeLapseScene = p;
                TimeLapse_InitScene(p);
            }
            break;
        case SCENE_INTERVIEW:
            {
                void *p = AppHeap_AllocObj(0x000006ec);
                if (p != 0) {
                    p = InterviewScene_Create(p);
                }
                g_InterviewScene = p;
                InterviewScene_InitScene(p);
            }
            break;
        case SCENE_STAMP_DESIGN:
            {
                void *p = AppHeap_AllocObj(0x000066e0);
                if (p != 0) {
                    p = StampDesign_Create(p);
                }
                g_StampDesignScene = p;
                StampDesign_InitScene(p);
            }
            break;
        case SCENE_OPTION_MENU:
            {
                void *p = AppHeap_AllocObj(0x6e0);
                if (p != 0) {
                    p = OptionMenu_Create(p);
                }
                g_OptionMenuScene = p;
                OptionMenu_InitScene(p);
            }
            break;
        case SCENE_OPTION_SETUP:
            {
                void *p = AppHeap_AllocObj(0x6e0);
                if (p != 0) {
                    p = OptionSetup_Create(p);
                }
                g_OptionSetupScene = p;
                OptionSetup_InitScene(p);
            }
            break;
        case SCENE_OPTION_TIPS:
            {
                void *p = AppHeap_AllocObj(0x6e0);
                if (p != 0) {
                    p = OptionTips_Create(p);
                }
                g_OptionTipsScene = p;
                OptionTips_InitScene(p);
            }
            break;
        case SCENE_OPTION_ERASE_DATA:
            {
                void *p = AppHeap_AllocObj(0x000006dc);
                if (p != 0) {
                    p = OptionEraseData_Create(p);
                }
                g_OptionEraseDataScene = p;
                OptionEraseData_InitScene(p);
            }
            break;
        case SCENE_OPTION_READ_SETTING:
            {
                void *p = AppHeap_AllocObj(0x000006dc);
                if (p != 0) {
                    p = OptionReadSetting_Create(p);
                }
                g_OptionReadSettingScene = p;
                OptionReadSetting_InitScene(p);
            }
            break;
        case SCENE_OPTION_SIGNATURE:
            {
                void *p = AppHeap_AllocObj(0x6f0);
                if (p != 0) {
                    p = OptionSignature_Create(p);
                }
                g_OptionSignatureScene = p;
                OptionSignature_InitScene(p);
            }
            break;
        case SCENE_DRAWING_GALLERY: case SCENE_DRAWING_GALLERY_ALT1: case SCENE_DRAWING_GALLERY_ALT2:
            {
                void *p = AppHeap_AllocObj(0x6f0);
                if (p != 0) {
                    p = DrawingGallery_Create(p);
                }
                g_DrawingGalleryScene = p;
                DrawingGallery_InitScene(p, g_CurSceneId - 0x5f);
            }
            break;
        case SCENE_HEAD_COUNT_NORMAL:
            {
                void *p = AppHeap_AllocObj(0x188);
                if (p != 0) {
                    p = HeadCount_Create(p);
                }
                g_HeadCountScene = p;
                HeadCount_InitScene(p, 0);
            }
            break;
        case SCENE_HEAD_COUNT_HARD:
            {
                void *p = AppHeap_AllocObj(0x188);
                if (p != 0) {
                    p = HeadCount_Create(p);
                }
                g_HeadCountScene = p;
                HeadCount_InitScene(p, 1);
            }
            break;
        case SCENE_DUMMY:
            {
                void *p = AppHeap_AllocObj(0x18);
                if (p != 0) {
                    p = DummyScene_Create(p);
                }
                g_DummyScene = p;
                DummyScene_Init(p);
            }
            break;
        case SCENE_DEBUG_FILL_SAVE:
            {
                void *p = AppHeap_AllocObj(0x000036d4);
                if (p != 0) {
                    p = DebugFillSave_Create(p);
                }
                g_DebugFillSaveScene = p;
                DebugFillSave_InitScene(p);
            }
            break;
        case SCENE_READING_CREDITS_0:
            {
                void *p = AppHeap_AllocObj(0x00000bb8);
                if (p != 0) {
                    p = ReadingAloud_Create(p, -1, 0, 1, 0, 1);
                }
                g_ReadingAloudScene = p;
                ReadingAloud_InitScene(p);
            }
            break;
        case SCENE_READING_CREDITS_1:
            {
                void *p = AppHeap_AllocObj(0x00000bb8);
                if (p != 0) {
                    p = ReadingAloud_Create(p, -1, 1, 1, 0, 1);
                }
                g_ReadingAloudScene = p;
                ReadingAloud_InitScene(p);
            }
            break;
        case SCENE_READING_CREDITS_2:
            {
                void *p = AppHeap_AllocObj(0x00000bb8);
                if (p != 0) {
                    p = ReadingAloud_Create(p, -1, 0, 0, 0, 1);
                }
                g_ReadingAloudScene = p;
                ReadingAloud_InitScene(p);
            }
            break;
        case SCENE_READING_CREDITS_3:
            {
                void *p = AppHeap_AllocObj(0x00000bb8);
                if (p != 0) {
                    p = ReadingAloud_Create(p, -1, 1, 0, 0, 1);
                }
                g_ReadingAloudScene = p;
                ReadingAloud_InitScene(p);
            }
            break;
        case SCENE_RANKING:
            {
                void *p = AppHeap_AllocObj(0x000007dc);
                if (p != 0) {
                    p = RankingScene_Create(p);
                }
                g_RankingScene = p;
                RankingScene_InitScene(p);
            }
            break;
        case SCENE_QUICK_PLAY_MENU:
            {
                void *p = AppHeap_AllocObj(0x000006dc);
                if (p != 0) {
                    p = QuickPlayMenu_Create(p);
                }
                g_QuickPlayMenuScene = p;
                QuickPlayMenu_InitScene(p);
            }
            break;
        case SCENE_SOFT_RESET:
            MIC_StopAutoSampling();
            NNS_SndStopSoundAll();
            GX_DispOff();
            REG_DISPCNT_SUB &= ~0x10000;
            OS_ResetSystem(1);
            break;
        case SCENE_SUDOKU_PLAY:
            {
                void *p = AppHeap_AllocObj(0x00011d24);
                if (p != 0) {
                    p = SudokuScene_Create(p);
                }
                g_SudokuScene = p;
                SudokuScene_InitScene(p, 1);
            }
            break;
        case SCENE_SUDOKU_QUICK_PLAY:
            SudokuPuzzleList_AllocGlobal();
            SudokuPuzzleList_LoadDifficulty(g_SudokuPuzzleList, 0);
            {
                void *p = AppHeap_AllocObj(0x00011d24);
                if (p != 0) {
                    p = SudokuScene_Create(p);
                }
                g_SudokuScene = p;
                SudokuScene_InitScene(p, 0);
            }
            break;
        case SCENE_SUDOKU_MENU:
            {
                void *p = AppHeap_AllocObj(0x000006dc);
                if (p != 0) {
                    p = SudokuMenu_Create(p);
                }
                g_SudokuMenuScene = p;
                SudokuMenu_InitScene(p);
            }
            break;
        case SCENE_SUDOKU_SELECT:
            {
                void *p = AppHeap_AllocObj(0x00000754);
                if (p != 0) {
                    p = SudokuSelect_Create(p);
                }
                g_SudokuSelectScene = p;
                SudokuSelect_InitScene(p);
            }
            break;
    }

    g_AppSleepEnabledFlag = 1;
}