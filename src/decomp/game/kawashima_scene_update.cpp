#include "game/scene_ids.h"
#include "sdk/nitro.h"
#include "sdk/nnsys.h"
#include "sdk/msl.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/save_system.h"
#include "game/menus.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u32 year;
    u32 month;
    u32 day;
    u32 week;
} RTCDate;

typedef struct {
    u16 f0;
    u8 f2;
    u8 f3;
    u8 f4;
    u8 f5;
    u8 f6;
    u8 f7;
} SaveProf;

typedef struct {
    u8 pad0[0x17];
    u8 f17;
} SaveData1;

typedef struct {
    u8 pad0[0x14];
    u16 f14;
    u8 pad16[0x27 - 0x16];
    u8 f27;
} SaveData2;

typedef struct {
    u8 pad0[4];
    u8 f4;
    u8 f5;
    u16 f6;
} SaveHeader;

typedef struct {
    SaveHeader *f0;
} SaveHeaderWrap;

typedef union {
    u32 raw;
    u8 b[4];
} RecvPacket;

struct Head3D {
    u8 pad0[0x144];
    s32 f144;
    s32 f148;
    u8 pad14c[0x158 - 0x14c];
    s32 f158;
    s32 f15c;
    s32 f160;
    u16 f164;
    u16 f166;
    u16 f168;

    inline void SetPos(s32 x, s32 y) {
        f144 = x;
        f148 = y;
    }
    inline void SetRot(u16 x, u16 y, u16 z) {
        f164 = x;
        f166 = y;
        f168 = z;
    }
    inline void SetScale(s32 x, s32 y, s32 z) {
        f158 = x;
        f15c = y;
        f160 = z;
    }
};

struct Sub6E8 {
    u8 pad0[0x708];
    s32 f708;
    u8 pad70c[0x738 - 0x70c];
    s32 f738;

    inline s32 IsWait() const {
        if (f708 == 1) return 1;
        return 0;
    }
    inline s32 IsEnd() const {
        if (f708 == 4) return 1;
        return 0;
    }
};

struct Sub428 {
    u8 pad0[8];
    s32 f08;
    u8 pad0c[4];
    s32 f10;
    u8 pad14[0xc];
    s32 f20;
    s32 f24;

    inline s32 IsIdle() const {
        if (f08 == 0) return 1;
        return 0;
    }
};

typedef struct {
    u8 pad0[0x24c];
    u8 f24c;
    u8 f24d;
} Sub378;

typedef struct {
    u8 pad0[0x7e4];
    s32 f7e4;
    s32 f7e8;
} Scene39C10;

typedef struct {
    s32 a[5];
} Arr5;

typedef struct {
    u8 pad0[0x290];
    u8 f290[0x6a8 - 0x290];
    s32 f6a8;
    u8 pad6ac[0x6b4 - 0x6ac];
    s32 f6b4;
    s32 f6b8;
    s32 f6bc;
    s32 f6c0;
    s32 f6c4;
    u8 pad6c8[4];
    s32 f6cc;
    s32 f6d0;
    s32 f6d4;
    s32 f6d8;
    s32 f6dc;
    s32 f6e0;
    Head3D *f6e4;
    Sub6E8 *f6e8;
    void *f6ec;
    s32 f6f0;
    s32 f6f4;
    s32 f6f8;
    s32 f6fc;
    s32 f700;
    s32 f704;
    s32 f708;
    s32 f70c;
    s32 f710;
    s32 f714;
    s32 f718;
    s32 f71c;
    s32 f720;
    s32 f724;
    s32 f728;
    s32 f72c[17];
    s32 f770;
    s32 f774;
    s32 f778;
    s32 f77c;
    s32 f780;
    s32 f784;
    s32 f788;
    void *f78c;
    s32 f790;
    u8 f794[0xe98 - 0x794];
    void *fe98;
    Scene39C10 *fe9c;
    s32 fea0;
} GameScene5AFEC;

extern "C" {
extern void KawashimaScene_RenderSprites(GameScene5AFEC *self);
extern int  WebLobby_Update(void *docDialogPtr);
extern int  WebLobby_GetSubState(void);
extern void WebNet_SetVsQuestionCount(int count);
extern s32 Math_WrapInt(s32 value, s32 low, s32 high);
extern s32 Math_Remap(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4);
extern void Kawashima3D_SetAnimGroup(void *c, s32 grp);
extern void Kawashima3D_SetTalkingAnim(void *c, s32 arg);
extern void Kawashima3D_UpdateAndRender(void *c);
extern void DocDialog_Update(void *s);
extern void WhComm_Init(void *p);
extern void WhComm_SetMode(void *p, s32 arg);
extern int MicRec_Start(void *s, s32 arg);
extern s32 MicRec_PollResult(void *s);
extern void DocDialog_AdvancePage(void *s);
extern void WhComm_RequestDownloadBoot(void *p);
extern void DocDialog_EnqueueMessage(void *s, s32 msg);
extern u32 WhComm_GetConnectedBitmap(void *p);
extern void TextMgr_ClearWindow(void *m, s32 is_main, s32 is_bg);
extern s32 WhComm_GetChildNameUtf8(void *p, s32 idx, void *buf, s32 max_len);
extern void TextMgr_SetStringTag(void *m, s32 idx, const void *str);
extern const void *TextMgr_DrawMessageById(void *m, s32 is_main, s32 msg_id, s32 x, s32 y, s32 a5, s32 a6, s32 flags, s32 a8, s32 a9);
extern void WhComm_SetSendPacket(void *p, s32 a, void *b);
extern s32 WhComm_GetRecvPacket(void *p, s32 idx, void *out0, void *out1);
extern void Rng_Init(u32 a);
extern void WhComm_SetDisconnectFlag(s32 a);
extern char *Text_PopUnlockMessage(void *self, s32 *flags, s32 *out_msg, s32 *out_days);
extern void DocDialog_SetStringArg(void *s, s32 idx, const char *str);
extern void DocDialog_SetIntArg(void *s, s32 idx, s32 val, s32 pad);
extern void Audio_FadeBgmVolume(s32 a0, s32 a1);
extern s32 BrainAgeResult_GetAgeDiffMsgId(void *self, s32 arg);
extern s32 SaveSystem_GetPlayerAge(s32 slot);
extern s32 Math_AbsInt(s32 val);
extern void KawashimaScene_LoadBrainAgeDigits(void *self, s32 a1, s32 a2);
extern Scene39C10 *ResultGraph_Create(Scene39C10 *s);
extern void ResultGraph_InitScene(Scene39C10 *s);
extern s32 SaveSystem_GetLatestPlayedDate(s32 a);
extern s32 SaveSystem_GetDaysSinceDate(s32 a);
extern s32 Text_GetDaysAwayMsgId(s32 a);
extern s32 Locale_GetLanguage(s32 arg);
extern void BrainAgeCheck_SelectTests(s32 a);
extern s32 BrainAgeCheck_GetCurrentTest(void);
extern s32 GameId_FromSceneId(s32 a);
extern s32 SaveSystem_HasPlayedGameToday(s32 slot, s32 idx);
extern void SudokuPuzzleList_SetAssistMode(void *p, s32 a);
extern void SudokuPuzzleList_AllocGlobal(void);
extern void SudokuPuzzleList_LoadDifficulty(void *p, s32 a);
extern int SudokuPuzzleList_SelectById(void *p, s32 a);
extern s32 SaveSystem_IsFeatureUnlocked(s32 slot, s32 bit);
extern s32 KawashimaScene_GetGuideMsgId(s32 id);
extern s32 SaveSystem_IsFirstTimePlayingGame(s32 slot, s32 arg);
extern void Gfx_SetSubWnd0Pos(s32 a0, s32 a1, s32 a2, s32 a3);
extern void KawashimaScene_GetGuideGfxPaths(s32 id, const char **outA, const char **outB);
extern void KawashimaScene_PatchGuideEraseTiles(void *self);
extern s32 TextMgr_CountLines(void *m, const void *str);
extern void BrainAgeCheck_SetCurrentTest(s32 a);
extern int ProfileHeaderSave_Write(void *p, s32 slot);
extern void Gfx_SetSubBg3Offset(s32 x, s32 y);
extern int MicRec_Destroy(void *p);

extern const s16 FX_SinCosTable_[];
extern Sub428 *g_WhCommCtx;
extern SaveProf **g_ProfileHeaderSaves[];
extern s32 g_KawashimaPendingGuideId;
extern s32 g_AppMode;
extern u16 g_PadHeld;
extern s32 g_KawashimaHostSpecialFlag;
extern SaveHeaderWrap *g_SudokuSuspendSave;
extern SaveData2 **g_ProfileMetaSaves[];
extern SaveData1 **g_TodayRecordSaves[];
extern u16 g_PrevUnlockFlags;
extern char g_TextFormatScratchBuf[];
extern const char data_020cdc60[];
extern const char data_020cdc68[];
extern const Arr5 data_020c6ccc;
extern s32 g_CheckSessionStateFlag;
extern s32 g_BrainAgeCheckMenuDoneFlag;
extern Sub378 *g_SudokuPuzzleList;
extern const char data_020cdc70[];
extern const char data_020cdc98[];
extern const char data_020cdcbc[];
extern const char data_020cdce4[];
extern const char data_020cdd08[];
extern const char data_020cdd2c[];
extern const char data_020cdd50[];
extern const char data_020cdd78[];
extern const char data_020cdd98[];
extern const char data_020cddb8[];
extern const char data_020cddd4[];
extern const char data_020cddf0[];
extern const char data_020cde10[];
extern const char data_020cde34[];
extern const char data_020cde54[];
extern const Arr5 data_020c6ca4;
extern const char data_020cde74[];
extern const char data_020cde9c[];
extern const char data_020cdec4[];
extern const char data_020cdeec[];
extern const char data_020cdf10[];
extern const char data_020cdf38[];
extern const char data_020cdf58[];
extern const char data_020cdf7c[];
extern const char data_020cdfa8[];
extern const char data_020cdfd4[];
extern const char data_020cdff4[];
extern const Arr5 data_020c6cb8;
}

static inline s32 IsFadeIdle(void) {
    if (g_FadeMode == 0) return 1;
    return 0;
}

static inline void StartFadeIn(s32 dir, s32 screens, s32 speed) {
    if (g_FadeMode == 0) {
        g_FadeMode = g_FadeNextMode;
        g_FadeDirection = dir;
        g_FadeScreenMask = screens;
        g_FadeDuration = speed;
        g_FadeTimer = 0;
    }
}

static inline void StartFade(s32 type, s32 dir, s32 screens, s32 speed) {
    if (g_FadeMode == 0) {
        g_FadeMode = type;
        g_FadeDirection = dir;
        g_FadeScreenMask = screens;
        g_FadeDuration = speed;
        g_FadeTimer = 0;
    }
}

static inline s32 CheckCleared(s32 slot, s32 game) {
    return SaveSystem_HasPlayedGameToday(slot, GameId_FromSceneId(game));
}

static inline void SetSubPlane(u32 plane) {
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | (plane << 8);
}

static inline void SetSubWnd(u32 wnd) {
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0xe000) | (wnd << 13);
}

static inline void SetWndPlane(volatile u16 *reg, u32 plane, s32 effect) {
    u32 tmp = (*reg & ~0x3f) | plane;
    if (effect) {
        tmp |= 0x20;
    }
    *reg = (u16)tmp;
}

extern "C" void KawashimaScene_Update(GameScene5AFEC *self) {
    s32 btn;
    s32 i;

    btn = TouchBtnMgr_Update(self->f290);
    if (self->f6e8 != 0) {
        self->f6a8 = self->f6e8->IsWait();
    }
    KawashimaScene_RenderSprites(self);

    if (self->fea0 == 3) {
        s32 ang;
        ang = Math_WrapInt(self->f6d0 << 7, 0, 0xffff);
        ang = Math_Remap(FX_SinCosTable_[(ang >> 4) * 2] + 0x1000, 0, 0x2000, 0, 0x3c000) / 0x1000 - 0x1e;
        Kawashima3D_SetAnimGroup(self->f6e4, self->f6dc);
        Kawashima3D_SetTalkingAnim(self->f6e4, 0);
        self->f6e4->SetPos(0x44, 0);
        self->f6e4->SetRot(0, (u16)((ang * 0xffff) / 360), 0);
        self->f6e4->SetScale(0x1400, 0x1400, 0x1400);
        Kawashima3D_UpdateAndRender(self->f6e4);
    } else if (self->fea0 != 9 || WebLobby_GetSubState() == 0) {
        DocDialog_Update(self->f6e8);
    }

    switch (self->f6b4) {
    case 0:
        if (self->f6b8 == 0) {
            StartFadeIn(1, 3, 0x10);
        } else if (IsFadeIdle()) {
            self->f6b4++;
            self->f6b8 = -1;
            switch (self->fea0) {
            case 9:
                /* V2-M3: Online Lobby does not use DS Download Play beacon */
                break;
            case 12:
                WhComm_Init(g_WhCommCtx);
                WhComm_SetMode(g_WhCommCtx, 2);
                break;
            }
            if (self->fe98 != 0) {
                MicRec_Start(self->fe98, -1);
            }
        }
        break;

    case 1:
        self->f6e0 = 0;
        switch (self->fea0) {
        case 3: {
            s32 mic;
            if (self->fe98 != 0) {
                mic = MicRec_PollResult(self->fe98);
            } else {
                mic = -1;
            }
            if (mic >= 1 && mic <= 2) {
                self->f6dc = 2;
                self->f6c0 = 0x3c;
            } else if (mic == 3) {
                self->f6dc = 0xc;
                self->f6c0 = 0x3c;
            } else if (mic == 4) {
                self->f6dc = 0x10;
                self->f6c0 = 0x60;
            }
            self->f6c0 = Math_Approach(self->f6c0, 0, 1);
            if (self->f6c0 == 0) {
                self->f6dc = 0;
            }
            if (TouchBtnMgr_IsTriggered(self->f290) != 0) {
                switch (btn) {
                case 0:
                case 3: {
                    s32 cnt;
                    i = 0;
                    cnt = 0;
                    for (; i < 4; i++) {
                        if ((*g_ProfileHeaderSaves[i])->f7 == 1) {
                            cnt++;
                        }
                    }
                    if (cnt == 0) {
                        self->f6e0 = 0x36;
                        Audio_StopBgm(0x28);
                        if (btn == 3) {
                            self->f6e0 = 0x7e;
                        }
                    } else {
                        self->f6e0 = 0x19;
                    }
                    if (btn != 3) {
                        g_PlayMode = PLAY_MODE_NONE;
                    } else {
                        g_LastGameSceneId = SCENE_SUDOKU_PLAY;
                        g_KawashimaPendingGuideId = 0;
                        g_PlayMode = PLAY_MODE_SUDOKU;
                    }
                    g_AppMode = APP_MODE_DAILY_TRAINING;
                    break;
                }
                case 1:
                    self->f6e0 = 4;
                    g_AppMode = APP_MODE_QUICK_PLAY;
                    break;
                case 2:
                    self->f6e0 = 8;
                    g_KawashimaHostSpecialFlag = 0;
                    g_AppMode = APP_MODE_WIRELESS;
                    break;
                }
                if (self->f6e0 != 0) {
                    self->f6dc = 3;
                    Kawashima3D_SetTalkingAnim(self->f6e4, 0);
                    Audio_PlaySeq(0x11);
                }
            }
            break;
        }

        case 4:
        case 8:
            if (TouchBtnMgr_IsTriggered(self->f290) != 0) {
                switch (btn) {
                case 0:
                    if (self->fea0 == 4) {
                        g_PlayMode = PLAY_MODE_QUICK_STROOP;
                        self->f6e0 = 0x41;
                        g_LastGameSceneId = SCENE_STROOP_20;
                    } else {
                        WebNet_SetVsQuestionCount(30);
                        g_PlayMode = PLAY_MODE_VS_CALC;
                        self->f6e0 = 9;
                        Audio_StopBgm(0x28);
                    }
                    Audio_PlaySeq(0x10);
                    break;
                case 1:
                    if (self->fea0 == 4) {
                        g_PlayMode = PLAY_MODE_QUICK_CALC;
                        self->f6e0 = 0x38;
                        Audio_PlaySeq(0x10);
                    } else {
                        WebNet_SetVsQuestionCount(50);
                        g_PlayMode = PLAY_MODE_VS_CALC;
                        self->f6e0 = 9;
                        Audio_StopBgm(0x28);
                        Audio_PlaySeq(0x10);
                    }
                    break;
                case 2:
                    if (self->fea0 == 4) {
                        g_PlayMode = PLAY_MODE_QUICK_SUDOKU;
                        g_LastGameSceneId = SCENE_SUDOKU_QUICK_PLAY;
                        self->f6e0 = 0x38;
                        Audio_PlaySeq(0x10);
                    } else {
                        WebNet_SetVsQuestionCount(100);
                        g_PlayMode = PLAY_MODE_VS_CALC;
                        self->f6e0 = 9;
                        Audio_StopBgm(0x28);
                        Audio_PlaySeq(0x10);
                    }
                    break;
                }
                if (btn == self->f708) {
                    self->f6e0 = 3;
                    g_AppMode = APP_MODE_TITLE;
                    Audio_PlaySfx(0);
                    self->f718 = 1;
                } else if (btn == self->f70c) {
                    if (self->f6e8->IsWait()) {
                        DocDialog_AdvancePage(self->f6e8);
                        self->f6c4 = btn;
                        self->f6c0 = 0x14;
                        Audio_PlaySfx(0x13);
                    }
                }
            }
            if (self->f6c0 == 0) {
                self->f6c4 = -1;
            }
            self->f6c0 = Math_Approach(self->f6c0, 0, 1);
            break;

        case 5:
            if (TouchBtnMgr_IsTriggered(self->f290) != 0) {
                switch (btn) {
                case 0:
                    self->f6e0 = 0x1c;
                    g_LastGameSceneId = self->f6e0;
                    Audio_PlaySeq(0x11);
                    Audio_StopBgm(0x28);
                    break;
                case SCENE_LOGO_NINTENDO:
                    self->f6e0 = 4;
                    Audio_PlaySfx(0);
                    break;
                }
            }
            break;

        case 7:
            if (TouchBtnMgr_IsTriggered(self->f290) != 0) {
                switch (btn) {
                case 0:
                    self->f6e0 = 0x10;
                    g_LastGameSceneId = self->f6e0;
                    Audio_PlaySeq(0x10);
                    Audio_StopBgm(0x28);
                    break;
                case SCENE_LOGO_NINTENDO:
                    self->f6e0 = 4;
                    Audio_PlaySfx(0);
                    break;
                }
            }
            break;

        case 9: {
            int nextScene = WebLobby_Update(self->f6e8);
            if (nextScene != 0) {
                self->f6e0 = nextScene;
            }
            break;
        }

        case 12:
            self->f6c0 = Math_MaxInt(self->f6c0 - 1, 0);
            switch (self->f6bc) {
            case 0:
            case 1:
            case 2: {
                s32 prev_cnt;
                if (TouchBtnMgr_IsTriggered(self->f290) != 0) {
                    switch (btn) {
                    case 0:
                        if (self->f6e8->IsEnd()) {
                            if (self->f6bc == 2) {
                                WhComm_RequestDownloadBoot(g_WhCommCtx);
                                Audio_PlaySeq(0x10);
                                Audio_StopBgm(0x28);
                                DocDialog_EnqueueMessage(self->f6e8, 0xd8);
                                DocDialog_AdvancePage(self->f6e8);
                                self->f6c4 = btn;
                                self->f6c0 = 0x14;
                                self->f6bc++;
                            }
                        } else if (self->f6e8->IsWait()) {
                            DocDialog_AdvancePage(self->f6e8);
                            self->f6c4 = btn;
                            self->f6c0 = 0x14;
                            Audio_PlaySfx(0x13);
                        }
                        break;
                    case 1:
                        if (self->f6b8 > 0x10) {
                            g_WhCommCtx->f20 = 1;
                            self->f6e0 = 8;
                            Audio_PlaySfx(0);
                            self->f790 = 1;
                        }
                        break;
                    }
                }
                prev_cnt = self->f788;
                self->f788 = MATH_CountPopulation(WhComm_GetConnectedBitmap(g_WhCommCtx)) + 1;
                if (prev_cnt < self->f788) {
                    Audio_PlaySfx(0x27);
                }
                if (self->f6bc < 3) {
                    if (self->f788 > 1) {
                        if ((u32)self->f6bc <= 1 && self->fea0 == 12) {
                            s32 aid = -1;
                            TextMgr_ClearWindow(self->f6ec, 0, 1);
                            for (i = 0; i < 0x10; i++) {
                                if ((1 << i) & WhComm_GetConnectedBitmap(g_WhCommCtx)) {
                                    aid = i;
                                    break;
                                }
                            }
                            if (aid != -1) {
                                u8 name_buf[0x40];
                                if (WhComm_GetChildNameUtf8(g_WhCommCtx, aid, name_buf, 0xa) >= 0) {
                                    TextMgr_SetStringTag(self->f6ec, 0, name_buf);
                                    TextMgr_DrawMessageById(self->f6ec, 0, 4, 0x80, 0x10, 0, 1, 7, 0x60, 0x80);
                                } else {
                                    break;
                                }
                            } else {
                                break;
                            }
                        }
                        self->f6bc = 2;
                        self->f6c4 = -1;
                    } else if (prev_cnt > 1) {
                        TextMgr_ClearWindow(self->f6ec, 0, 1);
                        TextMgr_DrawMessageById(self->f6ec, 0, 3, 0x7f, 0x11, 0, 1, 7, 0x60, 0x80);
                        self->f6bc = 1;
                    }
                }
                break;
            }
            case 3:
                if (g_WhCommCtx->f24 != 0) {
                    if (self->fea0 == 9) {
                        self->f6e0 = 0xa;
                    } else {
                        self->f6e0 = 8;
                        self->f790 = 1;
                    }
                    Audio_PlaySeq(0x10);
                }
                if (TouchBtnMgr_IsTriggered(self->f290) != 0 && btn == 1) {
                    g_WhCommCtx->f20 = 1;
                    self->f6e0 = 8;
                    Audio_PlaySfx(0);
                    self->f790 = 1;
                }
                break;
            }
            break;

        case 11: {
            s32 all_ok = 1;
            s32 can_cancel = 1;
            if (self->f6bc == 0) {
                RecvPacket recv0;
                u32 recv1;
                s32 ret;
                u32 mask;
                g_WhCommCtx->f10 = 8;
                WhComm_SetSendPacket(g_WhCommCtx, 2, &self->f784);
                ret = WhComm_GetRecvPacket(g_WhCommCtx, 0, &recv0, &recv1);
                mask = recv0.raw >> 8;
                Rng_Init(recv1);
                if (ret != 0) {
                    if (recv0.b[0] == 2) {
                        s32 i;
                        for (i = 0; i < 0x10; i++) {
                            if (mask & (1 << i)) {
                                if (WhComm_GetRecvPacket(g_WhCommCtx, i, &recv0, 0) == 0) {
                                    all_ok = 0;
                                    break;
                                }
                                if (recv0.b[0] != 2) {
                                    all_ok = 0;
                                    break;
                                }
                            }
                        }
                        if (all_ok != 0) {
                            g_LastGameSceneId = SCENE_CALC_100;
                            self->f6e0 = 0x43;
                            can_cancel = 0;
                            Audio_StopBgm(0x28);
                        }
                    } else if (recv0.b[0] == 3) {
                        g_WhCommCtx->f20 = 1;
                        WhComm_SetDisconnectFlag(1);
                        break;
                    }
                }
                if (can_cancel != 0) {
                    if (TouchBtnMgr_IsTriggered(self->f290) != 0 && btn == 1) {
                        g_WhCommCtx->f10 = 4;
                        WhComm_SetSendPacket(g_WhCommCtx, 0, 0);
                        self->f6e0 = 0x38;
                        Audio_PlaySfx(0);
                    }
                }
            }
            break;
        }

        case 10:
            g_WhCommCtx->f10 = 4;
            WhComm_SetSendPacket(g_WhCommCtx, 0, 0);
            if (self->f6b8 > 0x12c) {
                self->f6e0 = 0x38;
                Audio_PlaySeq(0x10);
            }
            break;

        case 0x62:
            if (self->f6c0 == 0) {
                self->f6c4 = -1;
            }
            self->f6c0 = Math_Approach(self->f6c0, 0, 1);
            if (TouchBtnMgr_IsTriggered(self->f290) != 0 && btn == self->f70c) {
                if (self->f6e8->IsWait()) {
                    if (self->f6e8->f738 == 2 && g_PlayMode != PLAY_MODE_SUDOKU && g_ProfileDaysPlayed[g_ActiveSaveSlot] >= 0x16e) {
                        DocDialog_EnqueueMessage(self->f6e8, 0xa6);
                    }
                    DocDialog_AdvancePage(self->f6e8);
                    self->f6c4 = btn;
                    self->f6c0 = 0x14;
                    Audio_PlaySfx(0x13);
                } else if (self->f6e8->IsEnd()) {
                    if (g_PlayMode == PLAY_MODE_SUDOKU) {
                        if (g_SudokuSuspendSave->f0->f6 != 0xffff) {
                            self->f6e0 = 0x82;
                        } else if ((*g_ProfileMetaSaves[g_ActiveSaveSlot])->f27 == 0) {
                            self->f6e0 = 0x85;
                        } else {
                            self->f6e0 = 0x7c;
                        }
                    } else {
                        self->f6e0 = 0x18;
                    }
                    Audio_PlaySfx(0x13);
                    Audio_StopBgm(0x28);
                }
            }
            break;

        case 0x4f:
        case 0x50:
            if (TouchBtnMgr_IsTriggered(self->f290) != 0 && btn == self->f70c) {
                if (self->f6e8->IsWait()) {
                    DocDialog_AdvancePage(self->f6e8);
                    self->f6c4 = btn;
                    self->f6c0 = 0x14;
                    Audio_PlaySfx(0x13);
                    if (self->fea0 == 0x50) {
                        s32 msg = self->f72c[self->f778];
                        if (msg == 0x9e || msg == 0x9f || msg == 0xa0 || msg == 0xa7 || msg == 0xa8 || (u32)(msg - 0xa1) <= 3) {
                            if (self->f6e8->f738 == 1 && self->f6fc != 0) {
                                Audio_StopBgm(8);
                                Audio_PlaySeq(0xa);
                                self->f6fc = 0;
                            }
                        }
                    }
                } else if (self->f6e8->IsEnd()) {
                    if (self->f6bc == 2) {
                        switch (self->fea0) {
                        case 0x4f:
                            if ((*g_TodayRecordSaves[g_ActiveSaveSlot])->f17 == 0) {
                                self->f6e0 = 0x30;
                            } else if ((s32)(*g_ProfileMetaSaves[g_ActiveSaveSlot])->f14 - (s32)g_PrevUnlockFlags != 0) {
                                self->f6e0 = 0x50;
                            } else {
                                Audio_StopBgm(0x28);
                                self->f6e0 = 0x32;
                            }
                            self->f6c0 = 0x3e8;
                            self->fe9c->f7e8 = 2;
                            break;
                        case 0x50:
                            Audio_StopBgm(0x28);
                            self->f6e0 = 0x32;
                            break;
                        }
                        self->f6c4 = btn;
                        Audio_PlaySfx(0x13);
                    }
                }
            }
            if (self->f6e8->IsEnd()) {
                self->f778++;
                if (self->f778 < self->f770) {
                    s32 msg;
                    s32 days;
                    msg = self->f72c[self->f778];
                    if (msg == 0x9e) {
                        DocDialog_SetStringArg(self->f6e8, 0, Text_PopUnlockMessage(self, &self->f774, &msg, &days));
                        DocDialog_SetIntArg(self->f6e8, 2, days, 0);
                    }
                    DocDialog_EnqueueMessage(self->f6e8, msg);
                } else {
                    switch (self->fea0) {
                    case 0x4f:
                        self->f6bc = 2;
                        self->fe9c->f7e4 = 1;
                        break;
                    case 0x50:
                        if (self->f6bc == 0) {
                            if ((((*g_ProfileMetaSaves[g_ActiveSaveSlot])->f14 - g_PrevUnlockFlags) & 0x100) == 0) {
                                self->f6bc = 2;
                            } else {
                                DocDialog_EnqueueMessage(self->f6e8, 0xa9);
                                self->f6bc = 1;
                            }
                        } else if (self->f6bc == 1) {
                            self->f6bc = 2;
                        }
                        break;
                    }
                }
            }
            if (self->f6c0 == 0) {
                self->f6c4 = -1;
                if (self->fea0 == 0x4f) {
                    if (self->f6e8->IsWait() || self->f6e8->IsEnd()) {
                        self->fe9c->f7e8 = 1;
                    } else {
                        self->fe9c->f7e8 = 0;
                    }
                }
            } else if (self->fea0 == 0x4f) {
                self->fe9c->f7e8 = 2;
            }
            if (self->f704 != -100 && self->fea0 == 0x50 && self->f6fc == 0 && NNS_SndPlayerCountPlayingSeqBySeqNo(0xa) == 0 && self->f6e0 == 0) {
                Audio_PlaySeq(5);
                Audio_FadeBgmVolume(0x7f, 0x1e);
                self->f704 = -100;
            }
            self->f6c0 = Math_MaxInt(self->f6c0 - 1, 0);
            break;

        case 14:
            switch (self->f6bc) {
            case 0:
                if (TouchBtnMgr_IsTriggered(self->f290) != 0 && btn == self->f70c) {
                    if (self->f6e8->IsEnd()) {
                        s32 msg;
                        if (self->f728 != -1) {
                            msg = 0xe8;
                        } else {
                            msg = BrainAgeResult_GetAgeDiffMsgId(self, self->f724);
                        }
                        self->f6c4 = btn;
                        self->f6c0 = 0x14;
                        DocDialog_EnqueueMessage(self->f6e8, msg);
                        DocDialog_AdvancePage(self->f6e8);
                        self->f6bc++;
                        Audio_PlaySfx(0x13);
                    } else if (self->f6e8->IsWait()) {
                        DocDialog_AdvancePage(self->f6e8);
                        self->f6c4 = btn;
                        self->f6c0 = 0x14;
                        Audio_PlaySfx(0x13);
                    }
                }
                break;
            case 100:
                if (TouchBtnMgr_IsTriggered(self->f290) != 0 && btn == self->f70c) {
                    if (self->f6e8->IsEnd()) {
                        self->f6c4 = btn;
                        self->f6c0 = 0x14;
                        self->f6bc = 2;
                        Audio_PlaySfx(0x13);
                        StartFade(3, 0, 2, 0x10);
                    } else if (self->f6e8->IsWait()) {
                        DocDialog_AdvancePage(self->f6e8);
                        self->f6c4 = btn;
                        self->f6c0 = 0x14;
                        Audio_PlaySfx(0x13);
                    }
                }
                break;
            case 1:
                if (self->f6e8->IsEnd() && g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK) {
                    s32 age = SaveSystem_GetPlayerAge(g_ActiveSaveSlot);
                    if (self->f728 == -1 && age >= 0x14 && self->f720 != 0) {
                        s32 diff = self->f724 - age;
                        if (diff == 0) {
                            sprintf(g_TextFormatScratchBuf, data_020cdc60, Math_AbsInt(diff));
                        } else {
                            sprintf(g_TextFormatScratchBuf, data_020cdc68, diff > 0 ? '+' : '-', Math_AbsInt(diff));
                        }
                        DocDialog_SetStringArg(self->f6e8, 6, g_TextFormatScratchBuf);
                        if (diff == 0) {
                            DocDialog_EnqueueMessage(self->f6e8, 0xea);
                        } else {
                            DocDialog_EnqueueMessage(self->f6e8, 0xe9);
                        }
                        self->f6bc = 100;
                    }
                }
                if (TouchBtnMgr_IsTriggered(self->f290) != 0 && btn == self->f70c) {
                    if (self->f6e8->IsEnd()) {
                        if (g_PlayMode == PLAY_MODE_FIRST_CHECK) {
                            self->f6e0 = 0x5d;
                        } else {
                            self->f6c4 = btn;
                            self->f6c0 = 0x14;
                            if (self->f728 == -1) {
                                self->f6bc++;
                                StartFade(3, 0, 2, 0x10);
                            } else {
                                KawashimaScene_LoadBrainAgeDigits(self, self->f724, 0);
                                self->f728 = -1;
                                DocDialog_EnqueueMessage(self->f6e8, BrainAgeResult_GetAgeDiffMsgId(self, self->f724));
                                DocDialog_AdvancePage(self->f6e8);
                                self->f6d0 = 0x78;
                                self->f6f8 = 1;
                                self->f71c = 0;
                                self->f704 = -1;
                            }
                        }
                        Audio_PlaySfx(0x13);
                    } else if (self->f6e8->IsWait()) {
                        DocDialog_AdvancePage(self->f6e8);
                        self->f6c4 = btn;
                        self->f6c0 = 0x14;
                        Audio_PlaySfx(0x13);
                        if (self->f728 != -1 && self->f6e8->f738 == 3) {
                            self->f6f8 = 0;
                        }
                    }
                }
                break;
            case 2:
                if (IsFadeIdle()) {
                    Scene39C10 *p = (Scene39C10 *)AppHeap_AllocObj(0x9d4);
                    if (p != 0) {
                        p = ResultGraph_Create(p);
                    }
                    self->fe9c = p;
                    ResultGraph_InitScene(self->fe9c);
                    self->fe9c->f7e4 = 1;
                    self->fe9c->f7e8 = 1;
                    self->f6f0 = 1;
                    self->f6c0 = 0;
                    StartFadeIn(1, 2, 0x10);
                    self->f6bc++;
                }
                break;
            case 3:
                if (IsFadeIdle()) {
                    self->f6bc++;
                }
                break;
            case 4:
                if (TouchBtnMgr_IsTriggered(self->f290) != 0 && btn == self->f70c) {
                    self->fe9c->f7e8 = 2;
                    self->f6e0 = 0x18;
                    Audio_PlaySfx(0x13);
                    Audio_StopBgm(0x28);
                }
                break;
            }
            if (self->f704 == -1 && (self->f6d0 == 0x78 || self->f6e0 != 0)) {
                Arr5 tbl = data_020c6ccc;
                s32 age = (self->f728 == -1) ? self->f724 : self->f728;
                s32 diff = Math_ClampInt(age - Math_MaxInt(SaveSystem_GetPlayerAge(g_ActiveSaveSlot), 0x14), -99, 99);
#ifdef AVOID_UB
                s32 idx = 0;
#else
                s32 idx;
#endif
                if (diff >= 16) {
                    idx = 0;
                } else if (diff >= 6 && diff <= 15) {
                    idx = 1;
                } else if (diff >= -4 && diff <= 5) {
                    idx = 2;
                } else if (diff >= -14 && diff <= -5) {
                    idx = 3;
                } else if (diff <= -15) {
                    idx = 4;
                }
                self->f704 = tbl.a[idx];
                Audio_PlaySeq(self->f704);
            }
            if (self->f704 != -100 && self->f728 == -1) {
                if ((self->f704 == -1 && self->f6d0 == 0x12c) || (self->f704 != -1 && NNS_SndPlayerCountPlayingSeqBySeqNo(self->f704) == 0)) {
                    if (self->f6e0 == 0) {
                        if (g_PlayMode == PLAY_MODE_FIRST_CHECK) {
                            Audio_PlaySeq(3);
                        } else {
                            Audio_PlaySeq(5);
                        }
                        Audio_FadeBgmVolume(0x7f, 0x1e);
                        self->f704 = -100;
                    }
                }
            }
            if (self->f6c0 == 0) {
                self->f6c4 = -1;
            }
            self->f6c0 = Math_MaxInt(self->f6c0 - 1, 0);
            break;

        case 0x78:
            if (TouchBtnMgr_IsTriggered(self->f290) != 0) {
                if (btn == self->f70c) {
                    if (self->f6e8->IsEnd()) {
                        DocDialog_EnqueueMessage(self->f6e8, 0);
                        DocDialog_AdvancePage(self->f6e8);
                    } else if (self->f6e8->IsWait()) {
                        DocDialog_AdvancePage(self->f6e8);
                        self->f6c4 = btn;
                        self->f6c0 = 0x14;
                        Audio_PlaySfx(0x13);
                    }
                }
                if (btn == self->f708) {
                    self->f6c4 = btn;
                    self->f6c0 = 0x50;
                    self->f6e0 = 0x1e;
                }
            }
            if (self->f6c0 == 0) {
                self->f6c4 = -1;
            }
            self->f6c0 = Math_MaxInt(self->f6c0 - 1, 0);
            break;

        case 0x51:
        case 0x52:
        case 0x53:
        case 0x54:
        case 0x55:
        case 0x56:
        case 0x57:
        case 0x5a:
        case 0x64:
        case 0x67:
        case 0x7e:
        case 0x89:
        case 0x8a:
        case 0x8b:
            switch (self->f6bc) {
            case -4:
            case -3:
            case -2:
            case -1:
            case 0:
                if (self->f6e8->IsEnd() && self->fea0 == 0x67) {
                    if (self->f6bc == -1) {
                        RTCDate date;
                        s32 msg = -1;
                        if (RTC_GetDate(&date) == 0) {
                            if ((s32)date.month >= 3 && (s32)date.month <= 4) {
                                self->f6bc = -3;
                                msg = 0x20;
                            } else if ((s32)date.month >= 7 && (s32)date.month <= 8) {
                                msg = 0x21;
                            } else if (date.month == 11) {
                                msg = 0x22;
                            } else if ((s32)date.month >= 12 || (s32)date.month <= 2) {
                                msg = 0x23;
                            }
                        }
                        if (msg == -1) {
                            self->f6bc = 0;
                        } else {
                            DocDialog_EnqueueMessage(self->f6e8, msg);
                        }
                    } else if (self->f6bc == -2) {
                        DocDialog_EnqueueMessage(self->f6e8, 0x1f);
                        self->f6bc = -5;
                    }
                    if (self->f6bc == 0 || self->f6bc == -4) {
                        if (g_PlayMode != PLAY_MODE_SUDOKU) {
                            DocDialog_EnqueueMessage(self->f6e8, Text_GetDaysAwayMsgId(SaveSystem_GetDaysSinceDate(SaveSystem_GetLatestPlayedDate(-1))));
                        }
                        if (self->f6bc == -4) {
                            self->f6bc = 0;
                        }
                    }
                    self->f6bc++;
                }
                if (TouchBtnMgr_IsTriggered(self->f290) != 0) {
                    if (btn == self->f70c) {
                        if (self->f6e8->IsEnd()) {
                            switch (self->fea0) {
                            case 0x51:
                            case 0x52:
                            case 0x53:
                            case 0x54:
                            case 0x55:
                            case 0x56:
                                self->f6e0 = 0x1e;
                                break;
                            case 0x57:
                                self->f6e0 = 0x5b;
                                break;
                            case 0x64:
                                self->f6e0 = 0x67;
                                break;
                            case 0x89:
                            case 0x8a:
                            case 0x8b:
                                self->f6e0 = 0x7d;
                                Audio_StopBgm(0x28);
                                break;
                            }
                            if (self->fea0 != 0x5a && self->fea0 != 0x7e) {
                                Audio_PlaySfx(0x13);
                            }
                        } else if (self->f6e8->IsWait()) {
                            DocDialog_AdvancePage(self->f6e8);
                            self->f6c4 = btn;
                            self->f6c0 = 0x14;
                            Audio_PlaySfx(0x13);
                            switch (self->fea0) {
                            case 0x57:
                                if (self->f6e8->f738 == 5) {
                                    SetSubPlane(0x13);
                                } else if ((Locale_GetLanguage(-1) != 4 && self->f6e8->f738 == 0xa) ||
                                           (Locale_GetLanguage(-1) == 4 && self->f6e8->f738 == 0xb)) {
                                    SetSubPlane(0x15);
                                }
                                break;
                            case 0x89:
                            case 0x8a:
                            case 0x8b:
                                if (self->f6e8->f738 == 1 && self->f6fc != 0) {
                                    Audio_StopBgm(8);
                                    Audio_PlaySeq(0xa);
                                    self->f6fc = 0;
                                }
                                break;
                            }
                        }
                    } else if (btn == self->f708) {
                        switch (self->fea0) {
                        case 0x57:
                            self->f6e0 = 0x38;
                            break;
                        case 0x5a:
                            self->f6e0 = 3;
                            Audio_StopBgm(0x28);
                            break;
                        case 0x64:
                            self->f6e0 = 0x19;
                            break;
                        case 0x67:
                            self->f6e0 = 0x19;
                            break;
                        case 0x7e:
                            self->f6e0 = 3;
                            break;
                        }
                        if (self->f6e0 != 0) {
                            Audio_PlaySfx(0);
                            self->f718 = 1;
                        }
                    }
                }
                break;
            case 1:
            case 2:
            case 3:
                if (self->f6e8->IsEnd() && self->fea0 == 0x67) {
                    s32 is_2 = (self->f700 == 2);
                    if ((self->f6bc == 1 || self->f6bc == 2) && is_2) {
                        DocDialog_EnqueueMessage(self->f6e8, 0x47);
                        self->f6bc = 3;
                    }
                }
                if (TouchBtnMgr_IsTriggered(self->f290) != 0) {
                    if (btn == self->f70c) {
                        if (self->f6e8->IsEnd()) {
                            if (self->fea0 == 0x67) {
                                self->f6e0 = 0x18;
                                if (g_ProfileDaysPlayed[g_ActiveSaveSlot] >= 0x16e) {
                                    self->f6e0 = 0x18;
                                }
                                switch (self->f700) {
                                case 1:
                                    self->f6e0 = 0x33;
                                    break;
                                case 2:
                                    self->f6e0 = 0x5f;
                                    break;
                                case 3:
                                    self->f6e0 = 0x45;
                                    break;
                                }
                                if (self->f6e0 == 0x18) {
                                    if (NNS_SndPlayerCountPlayingSeqBySeqNo(2) == 0) {
                                        Audio_StopBgm(0x28);
                                    }
                                    if (g_PlayMode == PLAY_MODE_SUDOKU) {
                                        if (g_SudokuSuspendSave->f0->f6 != 0xffff) {
                                            self->f6e0 = 0x82;
                                        } else if ((*g_ProfileMetaSaves[g_ActiveSaveSlot])->f27 == 0) {
                                            self->f6e0 = 0x85;
                                        } else {
                                            self->f6e0 = 0x7c;
                                        }
                                    }
                                }
                                Audio_PlaySfx(0x13);
                            }
                        } else if (self->f6e8->IsWait()) {
                            DocDialog_AdvancePage(self->f6e8);
                            self->f6c4 = btn;
                            self->f6c0 = 0x14;
                            Audio_PlaySfx(0x13);
                        }
                    } else if (btn == self->f708) {
                        if (self->fea0 == 0x67) {
                            self->f6e0 = 0x19;
                            Audio_PlaySfx(0);
                            self->f718 = 1;
                        }
                    }
                }
                break;
            }
            if (self->f704 != -100 && (u32)(self->fea0 - 0x89) <= 2 && self->f6fc == 0 && NNS_SndPlayerCountPlayingSeqBySeqNo(0xa) == 0 && self->f6e0 == 0) {
                Audio_PlaySeq(5);
                Audio_FadeBgmVolume(0x7f, 0x1e);
                self->f704 = -100;
            }
            if (self->f6c0 == 0) {
                self->f6c4 = -1;
            }
            self->f6c0 = Math_MaxInt(self->f6c0 - 1, 0);
            break;

        case 0x42:
        case 0x5b:
        case 0x5c:
        case 0x65:
        case 0x80:
        case 0x81:
        case 0x82:
        case 0x83:
        case 0x84:
            if (TouchBtnMgr_IsTriggered(self->f290) != 0) {
                switch (btn) {
                case 0:
                    if (self->f6bc == 1) {
                        switch (self->fea0) {
                        case 0x5b:
                        case 0x5c:
                            g_LastGameSceneId = SCENE_STROOP_50;
                            self->f6e0 = 0x41;
                            Audio_PlaySeq(0x10);
                            break;
                        case SCENE_CHECK_VOICE_PROMPT:
                            if (g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK) {
                                if (g_CheckSessionStateFlag != 0) {
                                    g_BrainAgeCheckMenuDoneFlag = 1;
                                    self->f6e0 = 0x32;
                                } else {
                                    BrainAgeCheck_SelectTests(1);
                                    g_LastGameSceneId = BrainAgeCheck_GetCurrentTest();
                                    self->f6e0 = 0x41;
                                }
                                Audio_PlaySeq(0x10);
                            } else if (g_PlayMode == PLAY_MODE_TRAINING) {
                                if (CheckCleared(g_ActiveSaveSlot, g_LastGameSceneId) == 0) {
                                    self->f6e0 = 0x43;
                                    Audio_PlaySeq(0x11);
                                    Audio_StopBgm(0x28);
                                } else {
                                    self->f6e0 = 0x69;
                                    Audio_PlaySeq(0x10);
                                }
                            }
                            break;
                        case SCENE_DIFFICULTY_SELECT:
                            self->f6e0 = 0x43;
                            Audio_PlaySeq(0x11);
                            Audio_StopBgm(0x28);
                            break;
                        case SCENE_SUDOKU_ASSIST_PROMPT:
                        case SCENE_SUDOKU_RESUME_PROMPT:
                        case SCENE_SUDOKU_SUSPEND_RESUME_MENU:
                        case SCENE_SUDOKU_SUSPEND_OVERWRITE:
                        case SCENE_SUDOKU_OVERWRITE_CONFIRM: {
                            Sub378 *p378 = g_SudokuPuzzleList;
                            s32 do_fade = 1;
                            switch (self->fea0) {
                            case 0x80:
                                SudokuPuzzleList_SetAssistMode(p378, 1);
                                self->f6e0 = 0x43;
                                Audio_PlaySeq(0x10);
                                break;
                            case 0x81:
                                p378->f24d = 1;
                                self->f6e0 = 0x43;
                                Audio_PlaySeq(0x10);
                                break;
                            case 0x82:
                            case 0x83: {
                                Sub378 *q;
                                SudokuPuzzleList_AllocGlobal();
                                q = g_SudokuPuzzleList;
                                SudokuPuzzleList_LoadDifficulty(q, g_SudokuSuspendSave->f0->f5);
                                SudokuPuzzleList_SelectById(q, g_SudokuSuspendSave->f0->f6);
                                switch (g_SudokuSuspendSave->f0->f4) {
                                case 0:
                                    SudokuPuzzleList_SetAssistMode(q, 0);
                                    break;
                                case 1:
                                    SudokuPuzzleList_SetAssistMode(q, 1);
                                    break;
                                }
                                q->f24c = 1;
                                self->f6e0 = 0x43;
                                Audio_PlaySeq(0x11);
                                break;
                            }
                            case 0x84:
                                self->f6e0 = g_KawashimaPendingGuideId;
                                if (self->f6e0 == 0x7a || self->f6e0 == 0x43) {
                                    Audio_StopBgm(0x28);
                                    Audio_PlaySeq(0x10);
                                } else {
                                    Audio_PlaySeq(0x11);
                                }
                                if (self->f6e0 != 0x43) {
                                    do_fade = 0;
                                }
                                break;
                            }
                            if (do_fade != 0) {
                                Audio_StopBgm(0x28);
                            }
                            break;
                        }
                        }
                    }
                    break;
                case 1:
                    if (self->f6bc == 1) {
                        switch (self->fea0) {
                        case 0x5b:
                        case 0x5c:
                            g_LastGameSceneId = SCENE_CALC_20;
                            self->f6e0 = 0x41;
                            Audio_PlaySeq(0x11);
                            break;
                        case SCENE_CHECK_VOICE_PROMPT:
                            if (g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK) {
                                if (g_CheckSessionStateFlag != 0) {
                                    g_BrainAgeCheckMenuDoneFlag = 0;
                                    self->f6e0 = 0x32;
                                } else {
                                    BrainAgeCheck_SelectTests(0);
                                    g_LastGameSceneId = BrainAgeCheck_GetCurrentTest();
                                    self->f6e0 = 0x41;
                                }
                                Audio_PlaySeq(0x10);
                            } else {
                                self->f6e0 = 0x32;
                                Audio_PlaySeq(0x11);
                            }
                            break;
                        case SCENE_DIFFICULTY_SELECT:
                            switch (g_LastGameSceneId) {
                            case 0x10:
                                g_LastGameSceneId = SCENE_CALC_100_HARD;
                                break;
                            case 0x20:
                                g_LastGameSceneId = SCENE_TRIANGLE_MATH_HARD;
                                break;
                            case 0x47:
                                g_LastGameSceneId = SCENE_HEAD_COUNT_HARD;
                                break;
                            }
                            self->f6e0 = 0x43;
                            Audio_PlaySeq(0x11);
                            Audio_StopBgm(0x28);
                            break;
                        case SCENE_SUDOKU_ASSIST_PROMPT:
                        case SCENE_SUDOKU_RESUME_PROMPT:
                        case SCENE_SUDOKU_SUSPEND_RESUME_MENU:
                        case SCENE_SUDOKU_SUSPEND_OVERWRITE:
                        case SCENE_SUDOKU_OVERWRITE_CONFIRM: {
                            Sub378 *p378 = g_SudokuPuzzleList;
                            switch (self->fea0) {
                            case 0x80:
                                SudokuPuzzleList_SetAssistMode(p378, 0);
                                self->f6e0 = 0x43;
                                Audio_PlaySeq(0x10);
                                Audio_StopBgm(0x28);
                                break;
                            case 0x81:
                                p378->f24d = 0;
                                self->f6e0 = 0x43;
                                Audio_PlaySeq(0x10);
                                Audio_StopBgm(0x28);
                                break;
                            case 0x82:
                                self->f6e0 = 0x7c;
                                Audio_PlaySeq(0x11);
                                break;
                            case 0x83:
                                self->f6e0 = g_KawashimaPendingGuideId;
                                if (self->f6e0 == 0x7a || self->f6e0 == 0x43) {
                                    Audio_StopBgm(0x28);
                                    Audio_PlaySeq(0x10);
                                } else {
                                    Audio_PlaySeq(0x11);
                                }
                                break;
                            case 0x84:
                                self->f6e0 = 0x7d;
                                Audio_PlaySeq(0x11);
                                break;
                            }
                            break;
                        }
                        }
                    }
                    break;
                case 2:
                    if (self->f6e8->IsWait()) {
                        DocDialog_AdvancePage(self->f6e8);
                        self->f6c0 = 0x14;
                        Audio_PlaySfx(0x13);
                    }
                    self->f6c4 = btn;
                    break;
                case 3:
                    switch (self->fea0) {
                    case 0x5b:
                    case 0x5c:
                        self->f6e0 = 0x39;
                        break;
                    case 0x65:
                        if (g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK) {
                            self->f6e0 = 0x18;
                        } else {
                            self->f6e0 = 0x32;
                        }
                        break;
                    case 0x42:
                        self->f6e0 = 0x32;
                        break;
                    case 0x80:
                    case 0x81:
                    case 0x83:
                    case 0x84:
                        self->f6e0 = 0x7d;
                        break;
                    case 0x82:
                        self->f6e0 = 0x19;
                        break;
                    }
                    Audio_PlaySfx(0);
                    break;
                }
            }
            if (self->f6e8->IsEnd()) {
                self->f6bc = 1;
            }
            self->f6c0 = Math_MaxInt(self->f6c0 - 1, 0);
            if (self->f6c4 == 2 && self->f6c0 == 0) {
                self->f6c4 = -1;
            }
            break;

        case 0x66:
        case 0x6a:
            self->f6c0 = Math_MaxInt(self->f6c0 - 1, 0);
            if (self->f6c0 == 0) {
                self->f6c4 = -1;
            }
            if (TouchBtnMgr_IsTriggered(self->f290) != 0) {
                if (btn == self->f708) {
                } else if (btn == self->f70c) {
                    if (self->f6e8->IsWait()) {
                        DocDialog_AdvancePage(self->f6e8);
                        self->f6c0 = 0x14;
                        self->f6c4 = btn;
                        Audio_PlaySfx(0x13);
                    } else if (self->f6e8->IsEnd()) {
                        switch (self->fea0) {
                        case 0x66:
                            switch (g_AppMode) {
                            case APP_MODE_DAILY_TRAINING:
                                switch (g_PlayMode) {
                                case PLAY_MODE_FIRST_CHECK:
                                    g_LastGameSceneId = SCENE_CALC_20;
                                    self->f6e0 = 0x41;
                                    break;
                                case SCENE_LOGO_COPYRIGHT:
                                    self->f6e0 = 0x65;
                                    break;
                                case SCENE_LOGO_NINTENDO:
                                    self->f6e0 = 0x32;
                                    break;
                                }
                                break;
                            case APP_MODE_QUICK_PLAY:
                                self->f6e0 = 4;
                                break;
                            }
                            break;
                        case 0x6a:
                            self->f6e0 = 0x32;
                            break;
                        }
                        Audio_PlaySfx(0x13);
                    }
                }
            }
            if (self->f6e8->IsEnd()) {
                self->f6bc = 1;
            }
            break;

        case 0x68:
            if (TouchBtnMgr_IsTriggered(self->f290) != 0 && btn == self->f70c) {
                if (self->f6e8->IsWait()) {
                    DocDialog_AdvancePage(self->f6e8);
                    self->f6c0 = 0x14;
                    self->f6c4 = btn;
                    Audio_PlaySfx(0x13);
                } else if (self->f6e8->IsEnd()) {
                    self->f6e0 = 4;
                    Audio_PlaySfx(0);
                    Audio_StopBgm(0x28);
                    self->f718 = 1;
                }
            }
            if (!self->f6e8->IsEnd()) {
                if (TouchBtnMgr_IsHeld(self->f290) != 0 && btn == 1000) {
                    self->f710 = 0x96;
                }
            }
            if (self->f710 > 0) {
                REG_BLDALPHA_SUB = 0x20e;
            } else {
                REG_BLDALPHA_SUB = 0x1000;
            }
            self->f710 = Math_Approach(self->f710, 0, 1);
            self->f6c0 = Math_Approach(self->f6c0, 0, 1);
            if (self->f6c0 == 0) {
                self->f6c4 = -1;
            }
            break;

        case 0x5d:
        case 0x69:
            if (TouchBtnMgr_IsTriggered(self->f290) != 0) {
                if (btn == 0) {
                    if (self->f6bc == 1) {
                        switch (self->fea0) {
                        case 0x5d:
                            self->f6e0 = 0x19;
                            Audio_PlaySeq(0x11);
                            Audio_StopBgm(0x28);
                            break;
                        case 0x69: {
                            s32 has_flag = 0;
                            switch (g_LastGameSceneId) {
                            case 0x10:
                                if (SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 4) != 0) {
                                    has_flag = 1;
                                }
                                break;
                            case 0x47:
                                if (SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 3) != 0) {
                                    has_flag = 1;
                                }
                                break;
                            case 0x20:
                                if (SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 7) != 0) {
                                    has_flag = 1;
                                }
                                break;
                            }
                            if (has_flag != 0) {
                                self->f6e0 = 0x42;
                                Audio_PlaySeq(0x10);
                            } else {
                                self->f6e0 = 0x43;
                                Audio_PlaySeq(0x11);
                                Audio_StopBgm(0x28);
                            }
                            break;
                        }
                        }
                    }
                } else if (btn == self->f70c) {
                    if (self->f6e8->IsWait()) {
                        DocDialog_AdvancePage(self->f6e8);
                        self->f6c0 = 0x14;
                        Audio_PlaySfx(0x13);
                    }
                    self->f6c4 = btn;
                } else if (btn == self->f708) {
                    if (self->fea0 == 0x69) {
                        self->f6e0 = 0x32;
                        Audio_PlaySfx(0);
                        self->f718 = 1;
                    }
                }
            }
            if (self->f6e8->IsEnd()) {
                switch (self->f6bc) {
                case -1:
                    if (self->fea0 == 0x5d) {
                        DocDialog_EnqueueMessage(self->f6e8, 0x11);
                    }
                    self->f6bc = 0;
                    break;
                case 0:
                    self->f6bc = 1;
                    break;
                }
            }
            self->f6c0 = Math_MaxInt(self->f6c0 - 1, 0);
            if (self->f6c4 == 1 && self->f6c0 == 0) {
                self->f6c4 = -1;
            }
            break;

        case 0x41:
            SetSubWnd(0);
            if (self->f6f4 == 0) {
                if (self->f714 >= 0x1e) {
                    if (self->f6bc < 2) {
                        if (self->fe98 != 0 && MicRec_PollResult(self->fe98) != -1) {
                            self->f710 = 0x96;
                        }
                        if (TouchBtnMgr_IsHeld(self->f290) != 0 && btn == 1000) {
                            self->f710 = 0x96;
                        }
                        if (self->f710 > 0) {
                            REG_BLDALPHA_SUB = 0x20e;
                        } else {
                            REG_BLDALPHA_SUB = 0x1000;
                        }
                        self->f710 = Math_Approach(self->f710, 0, 1);
                    } else {
                        TouchBtnMgr_RemoveButton(self->f290, 1000);
                    }
                    if (self->f710 > 0) {
                        REG_BLDALPHA_SUB = 0x20e;
                    } else {
                        REG_BLDALPHA_SUB = 0x1000;
                    }
                    self->f710 = Math_Approach(self->f710, 0, 1);
                }
                self->f714++;
            }
            switch (self->f6bc) {
            case -1:
                if (TouchBtnMgr_IsTriggered(self->f290) != 0 && btn == self->f70c) {
                    if (self->f6e8->IsEnd()) {
                    } else if (self->f6e8->IsWait()) {
                        DocDialog_AdvancePage(self->f6e8);
                        self->f6c4 = btn;
                        self->f6c0 = 0x14;
                        Audio_PlaySfx(0x13);
                    }
                }
                if (self->f6e8->IsEnd()) {
                    DocDialog_EnqueueMessage(self->f6e8, KawashimaScene_GetGuideMsgId(g_LastGameSceneId));
                    self->f6bc++;
                }
                break;

            case 0:
            case 1:
                if (TouchBtnMgr_IsTriggered(self->f290) != 0 && btn == self->f70c) {
                    if (self->f6e8->IsEnd()) {
                        if (g_AppMode == APP_MODE_QUICK_PLAY) {
                            SetSubPlane(0x12);
                            TouchBtnMgr_AddButton(self->f290, self->f6cc++, 1, 0x78, 0x60, 0x20, 0x54);
                            self->f6bc = 2;
                            self->f6c4 = btn;
                        } else if ((g_AppMode == APP_MODE_QUICK_PLAY ? 0 : SaveSystem_IsFirstTimePlayingGame(g_ActiveSaveSlot, 4)) != 0 && g_LastGameSceneId == SCENE_READING_ALOUD) {
                            SetSubPlane(0x12);
                            TouchBtnMgr_AddButton(self->f290, self->f6cc++, 1, 0x90, 0x60, 0x18, 0x40);
                            TouchBtnMgr_AddButton(self->f290, self->f6cc++, 1, 0x50, 0x60, 0x18, 0x40);
                            FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cdc70, -1), (void *)GXS_LoadBG0Char, 0, 0, 0);
                            FileLoader_LoadWithCallback(data_020cdc98, (void *)Gfx_LoadSubBg0Scr, 0, 0, 0);
                            SetWndPlane(&REG_WININ_SUB, 2, 1);
                            SetWndPlane(&REG_WINOUT_SUB, 0x12, 1);
                            Gfx_SetSubWnd0Pos(0, 0, 0xe0, 0xbf);
                            SetSubWnd(1);
                            FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cdcbc, -1), (void *)GXS_LoadOBJ, 0, 0, 0);
                            SpriteGroup_LoadSlot(self, 1, 2, data_020cdce4, data_020cdd08);
                            self->f6bc = 3;
                            KawashimaScene_RenderSprites(self);
                            SetSubWnd(0);
                            SetSubPlane(0x13);
                            DocDialog_EnqueueMessage(self->f6e8, 0x6c);
                            DocDialog_AdvancePage(self->f6e8);
                            self->f6c4 = btn;
                        } else {
                            SetSubPlane(0x12);
                            TouchBtnMgr_AddButton(self->f290, self->f6cc++, 1, 0x78, 0x60, 0x20, 0x54);
                            self->f6bc = 2;
                            self->f6c4 = btn;
                        }
                        self->f6c0 = 0x14;
                        self->f6c4 = btn;
                        Audio_PlaySfx(0x13);
                    } else if (self->f6e8->IsWait()) {
                        DocDialog_AdvancePage(self->f6e8);
                        self->f6c4 = btn;
                        self->f6c0 = 0x14;
                        if (self->f6e8->f738 == 0 && self->f6f4 != 0) {
                            const char *s0;
                            const char *s1;
                            s32 game_id;
                            self->f6f4 = 0;
                            SetSubPlane(0x12);
                            SetWndPlane(&REG_WININ_SUB, 0xf, 1);
                            SetWndPlane(&REG_WINOUT_SUB, 0x1f, 1);
                            Gfx_SetSubWnd0Pos(0, 0, 0xe0, 0xbf);
                            SetSubWnd(1);
                            game_id = g_LastGameSceneId;
                            KawashimaScene_GetGuideGfxPaths(game_id, &s0, &s1);
                            FileLoader_LoadWithCallback(s0, (void *)GXS_LoadBG0Char, 0, 0, 0);
                            FileLoader_LoadWithCallback(data_020cdd2c, (void *)GXS_LoadBG0Char, 0, 0x6000, 0x1000);
                            if ((u32)(game_id - 0x10) <= 2) {
                                KawashimaScene_PatchGuideEraseTiles(self);
                            }
                            FileLoader_LoadWithCallback(s1, (void *)Gfx_LoadSubBg0Scr, 0, 0, 0);
                            FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cdd50, -1), (void *)Gfx_LoadSubBg3Scr, 0, 0, 0);
                            FileLoader_LoadWithCallback(data_020cdd78, (void *)GXS_LoadBGPltt, 2, 2, 0x1e);
                            FileLoader_LoadWithCallback(data_020cdd98, (void *)GXS_LoadBGPltt, 0x20, 0x20, 0x160);
                            SpriteGroup_UnloadSlot(self, 1, 0);
                            SpriteGroup_LoadSlot(self, 1, 0, data_020cddb8, data_020cddd4);
                            KawashimaScene_RenderSprites(self);
                            FileLoader_LoadWithCallback(data_020cddf0, (void *)GXS_LoadOBJ, 0, 0, 0);
                            FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cde10, -1), (void *)GXS_LoadOBJ, 0, 0x3000, 0);
                            FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cde34, -1), (void *)GXS_LoadOBJ, 0, 0x7000, 0x1000);
                            FileLoader_LoadWithCallback(data_020cde54, (void *)GXS_LoadOBJPltt, 0, 0, 0);
                            SetSubPlane(0x1f);
                        }
                        switch (g_LastGameSceneId) {
                        case 0x1c:
                        case 0x1d:
                        case 0x2a:
                        case 0x2d: {
                            s32 matched;
                            const char *pal_path;
                            s32 page = self->f6e8->f738;
                            s32 lang;
                            matched = 0;
                            lang = Locale_GetLanguage(-1);
                            switch (g_LastGameSceneId) {
                            case 0x2d:
                                if (page == 1) {
                                    matched = 1;
                                }
                                break;
                            case 0x2a: {
                                Arr5 pages = data_020c6ca4;
                                if (page == pages.a[lang]) {
                                    matched = 1;
                                }
                                break;
                            }
                            case 0x1c:
                            case 0x1d:
                                if (page == 1) {
                                    matched = 1;
                                }
                                break;
                            }
                            if (matched != 0) {
                                s32 msg0 = -1;
                                s32 msg1 = -1;
                                switch (g_LastGameSceneId) {
                                case 0x2d:
                                    msg1 = 0xe;
                                    if (g_IsLeftHanded != 0) {
                                        pal_path = data_020cde74;
                                    } else {
                                        pal_path = data_020cde9c;
                                    }
                                    break;
                                case 0x2a:
                                    msg0 = 0x14;
                                    msg1 = 0x15;
                                    if (g_IsLeftHanded != 0) {
                                        pal_path = data_020cdec4;
                                    } else {
                                        pal_path = data_020cdeec;
                                    }
                                    break;
                                case 0x1c:
                                case 0x1d:
                                    pal_path = data_020cdf10;
                                    msg0 = 0x17;
                                    break;
                                }
                                FileLoader_LoadWithCallback(pal_path, (void *)Gfx_LoadSubBg0Scr, 0, 0, 0);
                                TextMgr_ClearWindow(self->f6ec, 0, 1);
                                if (msg0 != -1) {
                                    s32 w = TextMgr_CountLines(self->f6ec, TextMgr_DrawMessageById(self->f6ec, 0, -msg0, 0, 0, 0, 1, 1, 0x60, 0x80));
                                    TextMgr_DrawMessageById(self->f6ec, 0, msg0, w > 0 ? 0xc7 : 0xbe, 0x10, 0, 1, 1, 0x60, 0x80);
                                    self->f77c = w > 0 ? 0 : -0x9000;
                                }
                                if (msg1 != -1) {
                                    s32 w = TextMgr_CountLines(self->f6ec, TextMgr_DrawMessageById(self->f6ec, 0, -msg1, 0, 0, 0, 1, 1, 0x60, 0x80));
                                    TextMgr_DrawMessageById(self->f6ec, 0, msg1, w > 0 ? 0x17 : 0xe, 0x10, 0, 1, 1, 0x60, 0x80);
                                    self->f780 = w > 0 ? 0 : -0x9000;
                                }
                                self->f6bc++;
                            }
                            break;
                        }
                        }
                        Audio_PlaySfx(0x13);
                    }
                }
                break;

            case 2:
                if (TouchBtnMgr_IsTriggered(self->f290) != 0) {
                    if (btn == 2 || btn == 200) {
                        if (g_AppMode == APP_MODE_QUICK_PLAY || (g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode == PLAY_MODE_FIRST_CHECK)) {
                            self->f6e0 = 0x43;
                            Audio_PlaySeq(0x11);
                            Audio_StopBgm(0x28);
                        } else if (g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK) {
                            self->f6e0 = 0x43;
                            Audio_PlaySeq(0x11);
                            Audio_StopBgm(0x28);
                            if (g_CheckSessionStateFlag != 0) {
                                BrainAgeCheck_SetCurrentTest(g_LastGameSceneId);
                            }
                        } else if (g_LastGameSceneId == SCENE_STROOP_50 || g_LastGameSceneId == SCENE_VOICE_CALC) {
                            self->f6e0 = 0x65;
                            Audio_PlaySeq(0x10);
                        } else {
                            s32 has_flag = 0;
                            switch (g_LastGameSceneId) {
                            case 0x10:
                                if (SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 4) != 0) {
                                    has_flag = 1;
                                }
                                break;
                            case 0x47:
                                if (SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 3) != 0) {
                                    has_flag = 1;
                                }
                                break;
                            case 0x20:
                                if (SaveSystem_IsFeatureUnlocked(g_ActiveSaveSlot, 7) != 0) {
                                    has_flag = 1;
                                }
                                break;
                            }
                            if (has_flag != 0) {
                                if (CheckCleared(g_ActiveSaveSlot, g_LastGameSceneId) == 0) {
                                    self->f6e0 = 0x42;
                                    Audio_PlaySeq(0x10);
                                } else {
                                    self->f6e0 = 0x69;
                                    Audio_PlaySeq(0x10);
                                }
                            } else {
                                if (CheckCleared(g_ActiveSaveSlot, g_LastGameSceneId) == 0) {
                                    self->f6e0 = 0x43;
                                    Audio_PlaySeq(0x11);
                                    Audio_StopBgm(0x28);
                                } else {
                                    self->f6e0 = 0x69;
                                    Audio_PlaySeq(0x10);
                                }
                            }
                        }
                    } else if (btn == self->f70c) {
                        if (self->f6e8->IsWait()) {
                            DocDialog_AdvancePage(self->f6e8);
                            self->f6c4 = btn;
                            self->f6c0 = 0x14;
                            Audio_PlaySfx(0x13);
                        }
                    }
                }
                break;

            case 3:
                if (self->f6c4 == -1 || self->f6c4 == self->f70c) {
                    if (TouchBtnMgr_IsTriggered(self->f290) != 0) {
                        if (btn == 2 || btn == 3) {
                            self->f6c4 = btn;
                            self->f6d4 = 1;
                            TouchBtnMgr_RemoveButton(self->f290, self->f6cc - 2);
                            TouchBtnMgr_RemoveButton(self->f290, self->f6cc - 1);
                            self->f6c0 = 0x3c;
                            enum { HAND_RIGHT = 0, HAND_LEFT = 1 };
                            g_ReadingTextSetting = (btn == 2) ? HAND_RIGHT : HAND_LEFT;
                            Audio_PlaySfx((btn == 2) ? 0x1d : 0x1e);
                            (*g_ProfileHeaderSaves[g_ActiveSaveSlot])->f5 = (u8)g_ReadingTextSetting;
                            ProfileHeaderSave_Write(g_ProfileHeaderSaves[g_ActiveSaveSlot], g_ActiveSaveSlot);
                        } else if (btn == self->f70c) {
                            if (self->f6e8->IsWait()) {
                                DocDialog_AdvancePage(self->f6e8);
                                self->f6c4 = btn;
                                self->f6c0 = 0x14;
                                Audio_PlaySfx(0x13);
                            }
                        }
                    }
                } else if (self->f6c0 == 1) {
                    SetSubPlane(0x12);
                    SetSubWnd(1);
                    FileLoader_LoadWithCallback(data_020cdf38, (void *)GXS_LoadOBJ, 0, 0, 0);
                    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cdf58, -1), (void *)GXS_LoadOBJ, 0, 0x3000, 0x1000);
                    self->f6bc = 2;
                    self->f6d4 = 0;
                    KawashimaScene_RenderSprites(self);
                    SetSubWnd(0);
                    TouchBtnMgr_AddButton(self->f290, 200, 1, 0x78, 0x60, 0x20, 0x54);
                }
                break;
            }
            if (TouchBtnMgr_IsTriggered(self->f290) != 0 && btn == self->f708) {
                if (g_AppMode == APP_MODE_QUICK_PLAY) {
                    self->f6e0 = 4;
                } else {
                    switch (g_PlayMode) {
                    case PLAY_MODE_FIRST_CHECK:
                        self->f6e0 = 0x5c;
                        break;
                    case PLAY_MODE_BRAIN_AGE_CHECK:
                        if (g_CheckSessionStateFlag != 0) {
                            self->f6e0 = 0x32;
                        } else if (g_BrainAgeCheckStep == 0) {
                            self->f6e0 = 0x65;
                        } else {
                            self->f6e0 = 0x18;
                        }
                        break;
                    case PLAY_MODE_TRAINING:
                        self->f6e0 = 0x32;
                        break;
                    }
                }
                self->f718 = 1;
                Audio_PlaySfx(0);
            }
            if (self->f6c0 == 0) {
                self->f6c4 = -1;
            }
            self->f6c0 = Math_MaxInt(self->f6c0 - 1, 0);
            break;

        case 15:
            switch (self->f6bc) {
            case 0:
                if (TouchBtnMgr_IsTriggered(self->f290) != 0 && btn == self->f70c) {
                    if (self->f6e8->IsEnd()) {
                        DocDialog_EnqueueMessage(self->f6e8, 0xd6);
                        StartFade(3, 0, 2, 0x10);
                        self->f6c4 = btn;
                        self->f6c0 = 0x14;
                        self->f6bc++;
                        Audio_PlaySfx(0x13);
                    } else if (self->f6e8->IsWait()) {
                        DocDialog_AdvancePage(self->f6e8);
                        self->f6c4 = btn;
                        self->f6c0 = 0x14;
                        Audio_PlaySfx(0x13);
                    }
                }
                break;
            case 1:
                if (IsFadeIdle()) {
                    FileLoader_LoadWithCallback(Locale_FormatAssetPath(data_020cdf7c, -1), (void *)GXS_LoadBG1Char, 0, 0, 0);
                    FileLoader_LoadWithCallback(data_020cdfa8, (void *)Gfx_LoadSubBg1Scr, 0, 0, 0);
                    FileLoader_LoadWithCallback(data_020cdfd4, (void *)GXS_LoadOBJ, 0, 0x1000, 0x7000);
                    FileLoader_LoadWithCallback(data_020cdff4, (void *)GXS_LoadOBJPltt, 0, 0, 0x180);
                    Gfx_SetSubBg3Offset(0, 4);
                    G2x_SetBlendAlpha_((volatile u32 *)&REG_BLDCNT_SUB, 8, 0x13, 0, 0x10);
                    self->f6f4 = 1;
                    TouchBtnMgr_AddButton(self->f290, 1000, 0, 0, 0, 0xe0, 0xc0);
                    self->f6cc++;
                    MenuBg_LoadHeaderBelt((void *)Gfx_LoadSubBg0Scr, 0, (void *)GXS_LoadBG0Char, 0, 0, 1, (void *)GXS_LoadBGPltt, g_AppMode, 0);
                    REG_BG0CNT_SUB = (u16)((REG_BG0CNT_SUB & ~3) | 2);
                    REG_BG1CNT_SUB = (u16)((REG_BG1CNT_SUB & ~3) | 1);
                    REG_BG3CNT_SUB = (u16)((REG_BG3CNT_SUB & ~3) | 0);
                    SetSubPlane(0x1b);
                    StartFade(3, 1, 2, 0x10);
                    self->f6bc++;
                    DocDialog_AdvancePage(self->f6e8);
                }
                break;
            case 2:
                if (TouchBtnMgr_IsTriggered(self->f290) != 0 && btn == self->f70c) {
                    if (self->f6e8->IsWait()) {
                        DocDialog_AdvancePage(self->f6e8);
                        self->f6c4 = btn;
                        self->f6c0 = 0x14;
                        Audio_PlaySfx(0x13);
                    } else if (self->f6e8->IsEnd()) {
                        self->f6e0 = 4;
                        Audio_PlaySfx(0);
                        Audio_StopBgm(0x28);
                        self->f718 = 1;
                    }
                }
                if (!self->f6e8->IsEnd()) {
                    if (TouchBtnMgr_IsHeld(self->f290) != 0 && btn == 1000) {
                        self->f710 = 0x96;
                    }
                }
                if (self->f710 > 0) {
                    REG_BLDALPHA_SUB = 0x20e;
                } else {
                    REG_BLDALPHA_SUB = 0x1000;
                }
                self->f710 = Math_Approach(self->f710, 0, 1);
                break;
            }
            if (self->f6d0 == 0x78) {
                Arr5 tbl = data_020c6cb8;
                s32 idx = 4 - Math_Remap(self->f724 - 0x14, 0, 0x4f, 0, 4);
                self->f704 = tbl.a[idx];
                Audio_PlaySeq(self->f704);
            }
            if (self->f704 != -100) {
                if ((self->f704 == -1 && self->f6d0 == 0x12c) || (self->f704 != -1 && NNS_SndPlayerCountPlayingSeqBySeqNo(self->f704) == 0)) {
                    if (self->f6e0 == 0) {
                        Audio_PlaySeq(5);
                        Audio_FadeBgmVolume(0x7f, 0x10);
                        self->f704 = -100;
                    }
                }
            }
            if (self->f6c0 == 0) {
                self->f6c4 = -1;
            }
            self->f6c0 = Math_Approach(self->f6c0, 0, 1);
            break;
        }
        if (self->f6e0 != 0) {
            self->f6c4 = btn;
            self->f6d4 = 1;
            self->f6b8 = -1;
            self->f6b4++;
            for (i = 0; i < self->f6cc; i++) {
                if (i != btn) {
                    TouchBtnMgr_RemoveButton(self->f290, i);
                }
            }
        }
        break;

    case 2:
        if (self->f6b8 >= 0x10) {
            Sub428 *p = g_WhCommCtx;
            if (p->IsIdle() || p->f20 == 0) {
                self->f6b4++;
                self->f6b8 = -1;
            }
        }
        break;

    case 3:
        if (self->f6b8 == 0) {
            if (self->f718 != 0) {
                if (self->fe98 != 0) {
                    void *p = self->fe98;
                    if (p != 0) {
                        MicRec_Destroy(p);
                        AppHeap_FreeObj(p);
                    }
                    self->fe98 = 0;
                }
                StartFade(4, 0, 3, 0x10);
            } else {
                StartFade(3, 0, 3, 0x10);
            }
        } else if (IsFadeIdle()) {
            g_NextSceneId = self->f6e0;
        }
        break;
    }

    if (self->f6b4 == 2 || self->f6b4 == 3) {
        self->f6d8 += 8;
    }
    self->f6b8++;
    self->f6d0++;
}
