#include "game/wireless.h"
#include "game/scene_ids.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
#include "sdk/hw_regs.h"
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef volatile u16 vu16;
typedef volatile u32 vu32;

typedef struct {
    u16 x;
    u16 y;
    u16 touch;
    u16 validity;
} TpData;

typedef struct {
    s32 hour;
    s32 minute;
    s32 second;
} RtcTime;

typedef struct {
    u32 x;
    u32 mul_lo;
    u32 mul_hi;
    u32 mul2;
    u32 add;
    u32 pad;
} RandCtx;

typedef struct {
    s16 sinVal;
    s16 cosVal;
} SinCosEntry;

extern void GXx_SetMasterBrightness_(void *reg, s32 val);
extern s32 Math_Remap(s32 cur, s32 start, s32 end, s32 minVal, s32 maxVal);
extern void OS_Init(void);
extern void OS_InitTick(void);
extern void OS_InitAlarm(void);
extern void OS_InitThread(void);
extern void OS_SetIrqFunction(u32 mask, void (*fn)(void));
extern void App_VBlankIrqHandler(void);
extern void App_HBlankIrqHandler(void);
extern int OS_EnableIrqMask(u32 mask);
extern int OS_DisableIrqMask(u32 mask);
extern void OS_EnableInterrupts(void);
extern void FX_Init(void);
extern void CARD_Init(void);
extern void CARD_SetPulledOutCallback(void (*fn)(void));
extern void App_CardPulledOutCallback(void);
extern void AppHeap_Init(void);
extern void GX_Init(void);
extern void GX_DispOn(void);
extern void GX_VBlankIntr(s32 enable);
extern int GX_HBlankIntr(s32 enable);
extern void GX_SetBankForLCDC(u32 banks);
extern void MIi_CpuClearFast(u32 val, void *dst, u32 size);
extern void G3X_InitMtxStack(void);
extern void FS_Init(s32 arg);
extern int FS_LoadTable(void *buf, u32 size);
extern void TP_Init(void);
extern void TP_GetUserInfo(void *cal);
extern void TP_SetCalibrateParam(void *cal);
extern void TP_RequestSetStabilityAsync(s32 a, s32 b);
extern void TP_WaitBusy(s32 a);
extern void TP_CheckError(s32 a);
extern void MIC_Init(void);
extern void RTC_Init(void);
extern void *Audio_Create(void *p);
extern void Audio_ResetHandleRing(void *p);
extern int RTC_GetTime(RtcTime *t);
extern void *WhComm_Create(void *p);
extern void WhComm_Init(void *p);
extern void Version_LoadBuildInfo(void);
extern void SaveSystem_Init(void);
extern void SceneMgr_ChangeScene(s32 scene);

extern s32 SaveSystem_IsAsyncSaveBusy(void);
extern s32 PM_GetLCDPower(void);
extern s32 PM_SetLCDPower(s32 mode);
extern void PM_GoSleepMode(s32 a, s32 b, s32 c);
extern void TP_RequestSamplingAsync(void);
extern s32 TP_WaitCalibratedResult(TpData *tp);
extern s32 CARD_IsPulledOut(void);
extern void WhComm_Update(WhCommCtx *ctx);
extern void CARD_TerminateForPulledOut(void);
extern void Audio_Update(void *p);
extern void OS_WaitIrq(s32 a, s32 b);

extern void LogoScene_Update(void *p);
extern void KawashimaScene_Update(void *p);
extern void SudokuGuide_Update(void *p);
extern void SudokuLesson_Update(void *p);
extern void SudokuDownload_Update(void *p);
extern void ProfileSelect_Update(void *p);
extern void Calc_Update(void *p);
extern void ReadingAloud_Update(void *p);
extern void HomeMenu_Update(void *p);
extern void Stroop_Update(void *p);
extern void EmptyScene_Update(void *p);
extern void TriangleMath_Update(void *p);
extern void SpeedCount_Update(void *p);
extern void LineConnect_Update(void *p);
extern void WordMemory_Update(void *p);
extern void ResultScene_Update(void *p);
extern void SyllableCount_Update(void *p);
extern void FlashMemory_Update(void *p);
extern void ResultGraphScene_Update(void *p);
extern void RecordGraphScene_Update(void *p);
extern void StampCheck_Update(void *p);
extern void NumberCrunch_Update(void *p);
extern void GameSelect_Update(void *p);
extern void DrawingQuiz_Update(void *p);
extern void TimeConfirm_Update(void *p);
extern void HandSelect_Update(void *p);
extern void SignatureEntry_Update(void *p);
extern void BirthdayEntry_Update(void *p);
extern void ProfileConfirm_Update(void *p);
extern void CountdownScene_Update(void *p);
extern void TimeLapse_Update(void *p);
extern void InterviewScene_Update(void *p);
extern void StampDesign_Update(void *p);
extern void OptionMenu_Update(void *p);
extern void OptionSetup_Update(void *p);
extern void OptionTips_Update(void *p);
extern void OptionEraseData_Update(void *p);
extern void OptionReadSetting_Update(void *p);
extern void OptionSignature_Update(void *p);
extern void DrawingGallery_Update(void *p);
extern void HeadCount_Update(void *p);
extern void DummyScene_Update(void *p);
extern void DebugFillSave_Update(void *p);
extern void RankingScene_Update(void *p);
extern void QuickPlayMenu_Update(void *p);
extern void SudokuScene_Update(void *p);
extern void SudokuMenu_Update(void *p);
extern void SudokuSelect_Update(void *p);

extern u8 g_AppMainLoopReadyFlag;
extern u8 g_FsTableBuf[];
extern TpData g_PrevTouchState;
extern u8 g_TouchTriggered;
extern u8 g_AppSleepEnabledFlag;
extern u16 g_PadHeld;
extern u16 g_PadPrevHeld;
extern u8 g_AppInitCompleteFlag;
extern void *g_AudioMgr;
extern RandCtx g_RngContext;
extern WhCommCtx *g_WhCommCtx;
extern s32 g_WirelessDisconnectNextScene;
extern s32 g_CalendarGlobal;
extern u8 g_HBlankFadeEnabled;
extern u8 g_HBlankFadeBufIdx;
extern s32 g_ReadingPassageIdx;
extern s32 g_AppHeapFreeBytes;
extern u8 g_AppSaveReadyFlag;
extern SinCosEntry FX_SinCosTable_[];
extern u8 g_HBlankMainBrightTable[2][0xc0];
extern u8 g_HBlankSubBrightTable[2][0xc0];
extern s32 g_WhCommDisconnectFlag;

extern void *g_LogoScene;
extern void *g_KawashimaScene;
extern void *g_SudokuGuideScene;
extern void *g_SudokuLessonScene;
extern void *g_SudokuDownloadScene;
extern void *g_ProfileSelectScene;
extern void *g_CalcScene;
extern void *g_ReadingAloudScene;
extern void *g_HomeMenuScene;
extern void *g_StroopScene;
extern void *g_EmptyScene;
extern void *g_TriangleMathScene;
extern void *g_SpeedCountScene;
extern void *g_LineConnectScene;
extern void *g_WordMemoryScene;
extern void *g_ResultScene;
extern void *g_SyllableCountScene;
extern void *g_FlashMemoryScene;
extern void *g_ResultGraphScene;
extern void *g_RecordGraphScene;
extern void *g_StampCheckScene;
extern void *g_NumberCrunchScene;
extern void *g_GameSelectScene;
extern void *g_DrawingQuizScene;
extern void *g_TimeConfirmScene;
extern void *g_HandSelectScene;
extern void *g_SignatureEntryScene;
extern void *g_BirthdayEntryScene;
extern void *g_ProfileConfirmScene;
extern void *g_CountdownScene;
extern void *g_TimeLapseScene;
extern void *g_InterviewScene;
extern void *g_StampDesignScene;
extern void *g_OptionMenuScene;
extern void *g_OptionSetupScene;
extern void *g_OptionTipsScene;
extern void *g_OptionEraseDataScene;
extern void *g_OptionReadSettingScene;
extern void *g_OptionSignatureScene;
extern void *g_DrawingGalleryScene;
extern void *g_HeadCountScene;
extern void *g_DummyScene;
extern void *g_DebugFillSaveScene;
extern void *g_RankingScene;
extern void *g_QuickPlayMenuScene;
extern void *g_SudokuScene;
extern void *g_SudokuMenuScene;
extern void *g_SudokuSelectScene;

extern void Fade_Update(void);
extern int GameQueueUi_HandleInput(u16 *touchX, u16 *touchY, u16 *touchDown, u8 *touchTriggered, u16 *padTriggered);

static inline void mi_cpu_fill_fast(void *dst, u32 val, u32 size) {
    volatile u32 tmp = val;
    MIi_CpuClearFast(tmp, dst, size);
}

static inline void mi_cpu_clear_fast(void *dst, u32 size) {
    mi_cpu_fill_fast(dst, 0, size);
}

void App_Init(void) {
    u16 cal[4];
    u16 pad;
    void *snd;
    void *wh;
    RtcTime rtc;

    g_AppMainLoopReadyFlag = 0;
    OS_Init();
    OS_InitTick();
    OS_InitAlarm();
    OS_InitThread();

    OS_SetIrqFunction(1, App_VBlankIrqHandler);
    OS_SetIrqFunction(2, App_HBlankIrqHandler);
    OS_EnableIrqMask(1);
    OS_DisableIrqMask(2);
    OS_EnableIrqMask(0x40000);

    (void)REG_IME;
    REG_IME = 1;

    OS_EnableInterrupts();
    FX_Init();
    CARD_Init();
    CARD_SetPulledOutCallback(App_CardPulledOutCallback);
    AppHeap_Init();
    GX_Init();

    GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT, -16);
    GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT_SUB, -16);

    REG_POWCNT1 = (REG_POWCNT1 & 0xfffffdf1) | 0x20e;
    REG_POWCNT1 |= 0x8000;

    GX_DispOn();
    REG_DISPCNT_SUB |= 0x10000;
    GX_VBlankIntr(1);
    GX_HBlankIntr(0);
    GX_SetBankForLCDC(0x1ff);

    mi_cpu_clear_fast(HW_LCDC_VRAM, 0xa4000);
    mi_cpu_fill_fast(HW_OAM, 0xc0, 0x400);
    mi_cpu_clear_fast(HW_BG_PLTT, 0x400);
    mi_cpu_fill_fast(HW_DB_OAM, 0xc0, 0x400);
    mi_cpu_clear_fast(HW_DB_BG_PLTT, 0x400);

    NNS_G3dInit();
    G3X_InitMtxStack();
    FS_Init(-1);
    FS_LoadTable(g_FsTableBuf, 0x100);
    TP_Init();
    TP_GetUserInfo(cal);
    TP_SetCalibrateParam(cal);
    TP_RequestSetStabilityAsync(7, 0x1e);
    TP_WaitBusy(8);
    TP_CheckError(8);

    g_TouchState.y = 0;
    g_TouchState.touch = 0;
    g_TouchState.x = 0;
    g_TouchState.validity = 0;
    g_PrevTouchState.x = g_TouchState.x;
    g_PrevTouchState.y = g_TouchState.y;
    g_PrevTouchState.touch = g_TouchState.touch;
    g_PrevTouchState.validity = g_TouchState.validity;
    g_TouchTriggered = 0;
    g_AppSleepEnabledFlag = 1;

    MIC_Init();
    RTC_Init();

    pad = (u16)(((REG_KEYINPUT | HW_BUTTON_XY_BUF) ^ 0x2fff) & 0x2fff);
    g_PadHeld = pad;
    g_PadPrevHeld = pad;
    g_PadTriggered = 0;
    g_AppInitCompleteFlag = 1;

    snd = AppHeap_AllocObj(0x94);
    if (snd != 0) {
        snd = Audio_Create(snd);
    }
    g_AudioMgr = snd;
    Audio_ResetHandleRing(snd);

    RTC_GetTime(&rtc);
    g_RngContext.x = (u32)(rtc.second + (rtc.hour + rtc.minute));
    g_RngContext.mul_lo = 0;
    g_RngContext.mul_hi = 0x6c078965;
    g_RngContext.mul2 = 0x5d588b65;
    g_RngContext.add = 0x00269ec3;
    g_RngContext.pad = 0;

    wh = AppHeap_AllocObj(0x30);
    if (wh != 0) {
        wh = WhComm_Create(wh);
    }
    g_WhCommCtx = (WhCommCtx *)wh;
    WhComm_Init(wh);

    g_WirelessDisconnectNextScene = 0x63;
    g_CalendarGlobal = 0;
    Version_LoadBuildInfo();
    SaveSystem_Init();

    g_IsLeftHanded = 0;
    g_AppMainLoopReadyFlag = 1;
    g_HBlankFadeEnabled = 0;
    g_HBlankFadeBufIdx = 0;
    g_AppMode = APP_MODE_TITLE;
    g_AppSaveReadyFlag = 1;
    g_ReadingPassageIdx = 0;
    g_ReadingTextSetting = 1;
    g_AppHeapFreeBytes = 0;
    g_CurSceneId = SCENE_NONE;
    g_FadeMode = 0;
    g_PlayMode = PLAY_MODE_NONE;

    SceneMgr_ChangeScene(SCENE_LOGO_CAUTION);
}

void App_UpdateFrame(void) {
    u16 pad;
    TpData tp;

    g_PadPrevHeld = g_PadHeld;
    pad = (u16)(((REG_KEYINPUT | HW_BUTTON_XY_BUF) ^ 0x2fff) & 0x2fff);
    g_PadHeld = pad;
    g_PadTriggered = (u16)(pad & ~g_PadPrevHeld);

    if ((u16)(pad & 0x30c) == 0x30c && (u16)(g_PadTriggered & 0x30c) != 0) {
        if (g_WhCommCtx != 0) {
            switch (g_WhCommCtx->mode == 0) {
                case SCENE_NONE:
                    goto skip_reset;
                default:
                    break;
            }
        }
        if (SaveSystem_IsAsyncSaveBusy() == 0 && g_AppSaveReadyFlag != 0) {
            SceneMgr_ChangeScene(SCENE_SOFT_RESET);
        }
    }
skip_reset:

    if ((HW_BUTTON_XY_BUF & 0x8000) >> 15) {
        if (g_WhCommCtx != 0) {
            switch (g_WhCommCtx->mode == 0) {
                case SCENE_NONE:
                    goto sleep_else;
                default:
                    break;
            }
        }
        if (SaveSystem_IsAsyncSaveBusy() == 0 && g_AppSaveReadyFlag != 0) {
            s32 ok = 1;
            if (PM_GetLCDPower() == 0) {
                s32 i = 0;
                for (;;) {
                    ok = PM_SetLCDPower(1);
                    if (ok != 0) {
                        break;
                    }
                    if (i >= 1000) {
                        break;
                    }
                    i++;
                }
            }
            if (ok != 0) {
                NNS_SndPlayerPauseByPlayerNo(7, 1);
                GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT, 0);
                GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT_SUB, 0);
                PM_GoSleepMode(0xc, 0, 0);
            }
        } else {
        sleep_else:
            if (PM_GetLCDPower() == 1) {
                PM_SetLCDPower(0);
            }
        }
    } else {
        if (PM_GetLCDPower() == 0) {
            PM_SetLCDPower(1);
            NNS_SndPlayerPauseByPlayerNo(7, 0);
            GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT, 0);
            GXx_SetMasterBrightness_((void *)&REG_MASTER_BRIGHT_SUB, 0);
        }
    }

    if (g_AppSleepEnabledFlag != 0 && ((HW_BUTTON_XY_BUF & 0x8000) >> 15) == 0) {
        TP_RequestSamplingAsync();
        if (TP_WaitCalibratedResult(&tp) == 0) {
            g_PrevTouchState.x = g_TouchState.x;
            g_PrevTouchState.y = g_TouchState.y;
            g_PrevTouchState.touch = g_TouchState.touch;
            g_PrevTouchState.validity = g_TouchState.validity;
            g_TouchState.validity = tp.validity;
            if (tp.touch != 0) {
                if (tp.validity == 0) {
                    g_TouchState.touch = 1;
                    if (g_IsLeftHanded == 0) {
                        g_TouchState.x = tp.x;
                        g_TouchState.y = tp.y;
                    } else {
                        g_TouchState.x = (u16)(0xff - tp.x);
                        g_TouchState.y = (u16)(0xbf - tp.y);
                    }
                } else if (g_PrevTouchState.touch != 0 && g_PrevTouchState.validity == 0) {
                    g_TouchState.touch = 1;
                    g_TouchState.x = g_PrevTouchState.x;
                    g_TouchState.y = g_PrevTouchState.y;
                } else {
                    g_TouchState.touch = 0;
                }
            } else {
                g_TouchState.touch = 0;
            }
            g_TouchTriggered = (g_TouchState.touch & ~g_PrevTouchState.touch) ? 1 : 0;
        } else {
            g_TouchTriggered = 0;
        }
    } else {
        g_TouchState.touch = 0;
        g_PrevTouchState.touch = 0;
        g_TouchTriggered = 0;
    }

    g_NextSceneId = g_CurSceneId;
    if (GameQueueUi_HandleInput(&g_TouchState.x, &g_TouchState.y, &g_TouchState.touch, &g_TouchTriggered, &g_PadTriggered) == 0) {
    switch (g_CurSceneId) {
        case SCENE_LOGO_NINTENDO: case SCENE_LOGO_COPYRIGHT: case SCENE_LOGO_CAUTION:
            LogoScene_Update(g_LogoScene);
            break;
        case SCENE_TITLE: case SCENE_QUICK_PLAY_INTRO: case SCENE_QUICK_STROOP_CONFIRM: case SCENE_KAWASHIMA_06: case SCENE_QUICK_CALC_CONFIRM: case SCENE_WIRELESS_MENU: case SCENE_WIRELESS_VS_HOST: case SCENE_WIRELESS_VS_WAIT: case SCENE_WIRELESS_VS_LOBBY: case SCENE_WIRELESS_DEMO_HOST: case SCENE_KAWASHIMA_0D: case SCENE_BRAIN_AGE_RESULT: case SCENE_BRAIN_AGE_RESULT_DEMO: case SCENE_GAME_EXPLAIN: case SCENE_DIFFICULTY_SELECT: case SCENE_TRAINING_FEEDBACK: case SCENE_UNLOCK_ANNOUNCE: case SCENE_KAWASHIMA_51: case SCENE_KAWASHIMA_52: case SCENE_KAWASHIMA_53: case SCENE_KAWASHIMA_54: case SCENE_KAWASHIMA_55: case SCENE_KAWASHIMA_56: case SCENE_NEW_PROFILE_INTRO: case SCENE_KAWASHIMA_58: case SCENE_KAWASHIMA_5A: case SCENE_FIRST_CHECK_MIC_PROMPT: case SCENE_CHECK_MIC_PROMPT: case SCENE_PROFILE_CREATED: case SCENE_DAILY_GREETING: case SCENE_KAWASHIMA_63: case SCENE_KAWASHIMA_64: case SCENE_CHECK_VOICE_PROMPT: case SCENE_CHECK_CONTINUE_PROMPT: case SCENE_DAILY_EVENT_HOST: case SCENE_KAWASHIMA_68: case SCENE_TRAINING_QUIET_PROMPT: case SCENE_TRAINING_START_PROMPT: case SCENE_KAWASHIMA_78: case SCENE_SUDOKU_INTRO: case SCENE_SUDOKU_KAWASHIMA_7F: case SCENE_SUDOKU_ASSIST_PROMPT: case SCENE_SUDOKU_RESUME_PROMPT: case SCENE_SUDOKU_SUSPEND_RESUME_MENU: case SCENE_SUDOKU_SUSPEND_OVERWRITE: case SCENE_SUDOKU_OVERWRITE_CONFIRM: case SCENE_SUDOKU_HARD_UNLOCKED: case SCENE_SUDOKU_CONGRATS_A: case SCENE_SUDOKU_CONGRATS_B:
            KawashimaScene_Update(g_KawashimaScene);
            break;
        case SCENE_SUDOKU_GUIDE:
            SudokuGuide_Update(g_SudokuGuideScene);
            break;
        case SCENE_SUDOKU_LESSON: case SCENE_SUDOKU_LESSON_ALT1: case SCENE_SUDOKU_LESSON_ALT2:
            SudokuLesson_Update(g_SudokuLessonScene);
            break;
        case SCENE_SUDOKU_DOWNLOAD:
            SudokuDownload_Update(g_SudokuDownloadScene);
            break;
        case SCENE_PROFILE_SELECT:
            ProfileSelect_Update(g_ProfileSelectScene);
            break;
        case SCENE_CALC_100: case SCENE_CALC_20: case SCENE_CALC_100_HARD: case SCENE_VOICE_CALC: case SCENE_CALC_VARIANT_14: case SCENE_CALC_VARIANT_15: case SCENE_CALC_VARIANT_16: case SCENE_CALC_VARIANT_17:
            Calc_Update(g_CalcScene);
            break;
        case SCENE_READING_ALOUD: case SCENE_READING_ALOUD_ALT:
            ReadingAloud_Update(g_ReadingAloudScene);
            break;
        case SCENE_HOME_MENU:
            HomeMenu_Update(g_HomeMenuScene);
            break;
        case SCENE_STROOP_50_ALT: case SCENE_STROOP_20: case SCENE_STROOP_50:
            Stroop_Update(g_StroopScene);
            break;
        case SCENE_EMPTY:
            EmptyScene_Update(g_EmptyScene);
            break;
        case SCENE_TRIANGLE_MATH_NORMAL: case SCENE_TRIANGLE_MATH_HARD: case SCENE_TRIANGLE_MATH_MODE2: case SCENE_TRIANGLE_MATH_MODE3: case SCENE_TRIANGLE_MATH_MODE4: case SCENE_TRIANGLE_MATH_MODE5:
            TriangleMath_Update(g_TriangleMathScene);
            break;
        case SCENE_SPEED_COUNTING:
            SpeedCount_Update(g_SpeedCountScene);
            break;
        case SCENE_CONNECT_MAZE_0: case SCENE_CONNECT_MAZE_1:
            LineConnect_Update(g_LineConnectScene);
            break;
        case SCENE_WORD_MEMORY:
            WordMemory_Update(g_WordMemoryScene);
            break;
        case SCENE_RESULT:
            ResultScene_Update(g_ResultScene);
            break;
        case SCENE_SYLLABLE_COUNT:
            SyllableCount_Update(g_SyllableCountScene);
            break;
        case SCENE_LOW_TO_HIGH:
            FlashMemory_Update(g_FlashMemoryScene);
            break;
        case SCENE_RESULT_GRAPH:
            ResultGraphScene_Update(g_ResultGraphScene);
            break;
        case SCENE_RECORD_GRAPH:
            RecordGraphScene_Update(g_RecordGraphScene);
            break;
        case SCENE_STAMP_CHECK:
            StampCheck_Update(g_StampCheckScene);
            break;
        case SCENE_NUMBER_CRUNCHER:
            NumberCrunch_Update(g_NumberCrunchScene);
            break;
        case SCENE_GAME_SELECT:
            GameSelect_Update(g_GameSelectScene);
            break;
        case SCENE_DRAWING_QUIZ_NEW: case SCENE_DRAWING_QUIZ_REVIEW: case SCENE_DRAWING_QUIZ_ALT:
            DrawingQuiz_Update(g_DrawingQuizScene);
            break;
        case SCENE_TIME_CONFIRM: case SCENE_TIME_CONFIRM_ALT:
            TimeConfirm_Update(g_TimeConfirmScene);
            break;
        case SCENE_HAND_SELECT: case SCENE_HAND_SELECT_ALT: case SCENE_OPTION_HAND_SELECT:
            HandSelect_Update(g_HandSelectScene);
            break;
        case SCENE_SIGNATURE_ENTRY: case SCENE_SIGNATURE_ENTRY_ALT:
            SignatureEntry_Update(g_SignatureEntryScene);
            break;
        case SCENE_BIRTHDAY_ENTRY_YEAR: case SCENE_BIRTHDAY_ENTRY_YEAR_ALT: case SCENE_BIRTHDAY_ENTRY_MONTH: case SCENE_BIRTHDAY_ENTRY_DAY:
            BirthdayEntry_Update(g_BirthdayEntryScene);
            break;
        case SCENE_PROFILE_CONFIRM:
            ProfileConfirm_Update(g_ProfileConfirmScene);
            break;
        case SCENE_COUNTDOWN:
            CountdownScene_Update(g_CountdownScene);
            break;
        case SCENE_TIME_LAPSE:
            TimeLapse_Update(g_TimeLapseScene);
            break;
        case SCENE_INTERVIEW:
            InterviewScene_Update(g_InterviewScene);
            break;
        case SCENE_STAMP_DESIGN:
            StampDesign_Update(g_StampDesignScene);
            break;
        case SCENE_OPTION_MENU:
            OptionMenu_Update(g_OptionMenuScene);
            break;
        case SCENE_OPTION_SETUP:
            OptionSetup_Update(g_OptionSetupScene);
            break;
        case SCENE_OPTION_TIPS:
            OptionTips_Update(g_OptionTipsScene);
            break;
        case SCENE_OPTION_ERASE_DATA:
            OptionEraseData_Update(g_OptionEraseDataScene);
            break;
        case SCENE_OPTION_READ_SETTING:
            OptionReadSetting_Update(g_OptionReadSettingScene);
            break;
        case SCENE_OPTION_SIGNATURE:
            OptionSignature_Update(g_OptionSignatureScene);
            break;
        case SCENE_DRAWING_GALLERY: case SCENE_DRAWING_GALLERY_ALT1: case SCENE_DRAWING_GALLERY_ALT2:
            DrawingGallery_Update(g_DrawingGalleryScene);
            break;
        case SCENE_HEAD_COUNT_NORMAL: case SCENE_HEAD_COUNT_HARD:
            HeadCount_Update(g_HeadCountScene);
            break;
        case SCENE_DUMMY:
            DummyScene_Update(g_DummyScene);
            break;
        case SCENE_DEBUG_FILL_SAVE:
            DebugFillSave_Update(g_DebugFillSaveScene);
            break;
        case SCENE_READING_CREDITS_0: case SCENE_READING_CREDITS_1: case SCENE_READING_CREDITS_2: case SCENE_READING_CREDITS_3: case SCENE_READING_PREVIEW:
            ReadingAloud_Update(g_ReadingAloudScene);
            break;
        case SCENE_RANKING:
            RankingScene_Update(g_RankingScene);
            break;
        case SCENE_QUICK_PLAY_MENU:
            QuickPlayMenu_Update(g_QuickPlayMenuScene);
            break;
        case SCENE_SUDOKU_PLAY: case SCENE_SUDOKU_QUICK_PLAY:
            SudokuScene_Update(g_SudokuScene);
            break;
        case SCENE_SUDOKU_MENU:
            SudokuMenu_Update(g_SudokuMenuScene);
            break;
        case SCENE_SUDOKU_SELECT:
            SudokuSelect_Update(g_SudokuSelectScene);
            break;
    }
    }

    switch (g_FadeMode == 0) {
        case SCENE_NONE:
            break;
        default:
            if (g_WhCommDisconnectFlag != 0 && g_WirelessDisconnectNextScene != 0) {
                g_NextSceneId = g_WirelessDisconnectNextScene;
            }
            break;
    }

    if (CARD_IsPulledOut() != 0) {
        g_WhCommCtx->abortFlag = 1;
        for (;;) {
            WhComm_Update(g_WhCommCtx);
            switch (g_WhCommCtx->mode != 0) {
                case SCENE_NONE:
                    goto card_done;
                default:
                    break;
            }
        }
    card_done:
        CARD_TerminateForPulledOut();
    }

    if (g_NextSceneId != g_CurSceneId) {
        SceneMgr_ChangeScene(g_NextSceneId);
    }

    if (g_FadeMode != 0) {
        Fade_Update();
    }

    if (g_HBlankFadeEnabled != 0 && (REG_IE & 2) == 0) {
        OS_EnableIrqMask(2);
        GX_HBlankIntr(1);
    } else if (g_HBlankFadeEnabled == 0 && (REG_IE & 2) != 0) {
        OS_DisableIrqMask(2);
        GX_HBlankIntr(0);
    }

    Audio_Update(g_AudioMgr);
    OS_WaitIrq(1, 1);
    WhComm_Update(g_WhCommCtx);
}